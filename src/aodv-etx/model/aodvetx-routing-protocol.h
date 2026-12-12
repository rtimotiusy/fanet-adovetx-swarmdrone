/*
 * Copyright (c) 2009 IITP RAS
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Based on
 *      NS-2 AODV model developed by the CMU/MONARCH group and optimized and
 *      tuned by Samir Das and Mahesh Marina, University of Cincinnati;
 *
 *      AODV-UU implementation by Erik Nordström of Uppsala University
 *      https://web.archive.org/web/20100527072022/http://core.it.uu.se/core/index.php/AODV-UU
 *
 * Authors: Elena Buchatskaia <borovkovaes@iitp.ru>
 *          Pavel Boyko <boyko@iitp.ru>
 */
#ifndef AODVETX_ROUTING_PROTOCOL_H
#define AODVETX_ROUTING_PROTOCOL_H

#include "aodvetx-dpd.h"
#include "aodvetx-neighbor.h"
#include "aodvetx-packet.h"
#include "aodvetx-rqueue.h"
#include "aodvetx-rreq-cache.h"
#include "aodvetx-rtable.h"
#include "aodvetx-neighbor-etx-table.h"

#include "ns3/ipv4-interface.h"
#include "ns3/ipv4-l3-protocol.h"
#include "ns3/ipv4-routing-protocol.h"
#include "ns3/node.h"
#include "ns3/output-stream-wrapper.h"
#include "ns3/random-variable-stream.h"

#include <map>

namespace ns3
{

class WifiMpdu;
enum WifiMacDropReason : uint8_t; // opaque enum declaration

namespace aodvetx
{
/**
 * \ingroup aodv-etx
 *
 * \brief AODV-ETX routing protocol
 */
class RoutingProtocol : public Ipv4RoutingProtocol
{
  public:
    /**
     * \brief Mengembalikan TypeId kelas ini.
     * \return TypeId objek
     */
    static TypeId GetTypeId();
    static const uint32_t AODV_PORT;

    /// Konstruktor
    RoutingProtocol();
    ~RoutingProtocol() override;
    void DoDispose() override;

    // Diwarisi dari Ipv4RoutingProtocol
    Ptr<Ipv4Route> RouteOutput(Ptr<Packet> p,
                               const Ipv4Header& header,
                               Ptr<NetDevice> oif,
                               Socket::SocketErrno& sockerr) override;
    bool RouteInput(Ptr<const Packet> p,
                    const Ipv4Header& header,
                    Ptr<const NetDevice> idev,
                    UnicastForwardCallback ucb,
                    MulticastForwardCallback mcb,
                    LocalDeliverCallback lcb,
                    ErrorCallback ecb) override;
    void NotifyInterfaceUp(uint32_t interface) override;
    void NotifyInterfaceDown(uint32_t interface) override;
    void NotifyAddAddress(uint32_t interface, Ipv4InterfaceAddress address) override;
    void NotifyRemoveAddress(uint32_t interface, Ipv4InterfaceAddress address) override;
    void SetIpv4(Ptr<Ipv4> ipv4) override;
    void PrintRoutingTable(Ptr<OutputStreamWrapper> stream,
                           Time::Unit unit = Time::S) const override;

    // Parameter protokol
    /**
     * \brief Mengembalikan batas waktu antrean maksimum.
     * \returns batas waktu antrean maksimum
     */
    Time GetMaxQueueTime() const
    {
        return m_maxQueueTime;
    }

    /**
     * \brief Mengatur batas waktu antrean maksimum.
     * \param t batas waktu antrean maksimum
     */
    void SetMaxQueueTime(Time t);

    /**
     * \brief Mengembalikan panjang antrean maksimum.
     * \returns panjang antrean maksimum
     */
    uint32_t GetMaxQueueLen() const
    {
        return m_maxQueueLen;
    }

    /**
     * \brief Mengatur panjang antrean maksimum.
     * \param len panjang antrean maksimum
     */
    void SetMaxQueueLen(uint32_t len);

    /**
     * \brief Mengembalikan flag destination-only.
     * \returns flag destination-only
     */
    bool GetDestinationOnlyFlag() const
    {
        return m_destinationOnly;
    }

    /**
     * \brief Mengatur flag destination-only.
     * \param f flag destination-only
     */
    void SetDestinationOnlyFlag(bool f)
    {
        m_destinationOnly = f;
    }

    /**
     * \brief Mengembalikan flag gratuitous-reply.
     * \returns flag gratuitous-reply
     */
    bool GetGratuitousReplyFlag() const
    {
        return m_gratuitousReply;
    }

    /**
     * \brief Mengatur flag gratuitous-reply.
     * \param f flag gratuitous-reply
     */
    void SetGratuitousReplyFlag(bool f)
    {
        m_gratuitousReply = f;
    }

    /**
     * \brief Aktif/nonaktifkan pesan Hello.
     * \param f flag pengaktif Hello
     */
    void SetHelloEnable(bool f)
    {
        m_enableHello = f;
    }

    /**
     * \brief Mengembalikan flag pengaktif Hello.
     * \returns flag pengaktif Hello
     */
    bool GetHelloEnable() const
    {
        return m_enableHello;
    }

    /**
     * \brief Aktif/nonaktifkan forward broadcast.
     * \param f flag pengaktif broadcast
     */
    void SetBroadcastEnable(bool f)
    {
        m_enableBroadcast = f;
    }

    /**
     * \brief Mengembalikan flag pengaktif broadcast.
     * \returns flag pengaktif broadcast
     */
    bool GetBroadcastEnable() const
    {
        return m_enableBroadcast;
    }

    /**
     * \brief Alokasikan nomor stream RNG untuk model ini.
     * \param stream indeks stream pertama yang dipakai
     * \return jumlah indeks stream yang dialokasikan model ini
     */
    int64_t AssignStreams(int64_t stream);

  protected:
    void DoInitialize() override;

  private:
    /**
     * \brief Catat MPDU yang gugur di MAC.
     * \param reason alasan pengguguran
     * \param mpdu MPDU yang gugur
     */
    void NotifyTxError(WifiMacDropReason reason, Ptr<const WifiMpdu> mpdu);

    // Parameter protokol.
    uint32_t m_rreqRetries; ///< Jumlah maksimum transmisi ulang RREQ dengan TTL = NetDiameter
                            ///< untuk menemukan rute
    uint16_t m_ttlStart;    ///< Nilai TTL awal RREQ.
    uint16_t m_ttlIncrement; ///< Kenaikan TTL tiap percobaan expanding-ring search penyebaran RREQ.
    uint16_t m_ttlThreshold; ///< TTL maksimum expanding-ring search; di atas nilai ini dipakai
                             ///< TTL = NetDiameter.
    uint16_t m_timeoutBuffer;  ///< Buffer tambahan untuk timeout.
    uint16_t m_rreqRateLimit;  ///< Jumlah maksimum RREQ per detik.
    uint16_t m_rerrRateLimit;  ///< Jumlah maksimum RERR per detik.
    Time m_activeRouteTimeout; ///< Durasi rute dianggap valid.
    uint32_t m_netDiameter; ///< Diameter net: jumlah hop maksimum antar dua node dalam jaringan
    /**
     * Estimasi konservatif waktu tempuh rata-rata satu hop, mencakup
     * antrean, interupsi, dan transmisi.
     */
    Time m_nodeTraversalTime;
    Time m_netTraversalTime;  ///< Estimasi waktu tempuh rata-rata seluruh net.
    Time m_pathDiscoveryTime; ///< Estimasi waktu maksimum pencarian rute dalam jaringan.
    Time m_myRouteTimeout;    ///< Nilai field lifetime pada RREP yang dibuat node ini.
    /**
     * Interval pengiriman Hello. Pada AODV-ETX Hello selalu dikirim setiap
     * interval ini (tanpa supresi) karena berfungsi sebagai probe ETX.
     */
    Time m_helloInterval;
    uint32_t m_allowedHelloLoss; ///< Jumlah Hello yang boleh hilang agar tautan tetap valid
    /**
     * Batas atas durasi node hulu A memakai tetangga B sebagai next-hop
     * aktif tujuan D sementara B sudah menginvalidasi rute ke D.
     */
    Time m_deletePeriod;
    Time m_nextHopWait;      ///< Durasi tunggu RREP_ACK tetangga
    Time m_blackListTimeout; ///< Durasi node masuk blacklist
    uint32_t m_maxQueueLen;  ///< Jumlah maksimum paket yang boleh di-buffer protokol routing.
    Time m_maxQueueTime;     ///< Durasi maksimum paket boleh di-buffer protokol routing.
    bool m_destinationOnly;  ///< Hanya tujuan yang boleh membalas RREQ ini.
    bool m_gratuitousReply;  ///< RREP gratuitous di-unicast ke pemrakarsa route discovery.
    bool m_enableHello;      ///< Pesan Hello aktif.
    bool m_enableBroadcast;  ///< Forward paket data broadcast aktif.

    /// Protokol IP
    Ptr<Ipv4> m_ipv4;
    /// Socket unicast per interface IP, peta socket -> alamat iface (IP + mask)
    std::map<Ptr<Socket>, Ipv4InterfaceAddress> m_socketAddresses;
    /// Socket broadcast subnet-directed per interface IP, peta socket -> alamat iface (IP + mask)
    std::map<Ptr<Socket>, Ipv4InterfaceAddress> m_socketSubnetBroadcastAddresses;
    /// Loopback untuk menunda RREQ sampai paket terbentuk penuh
    Ptr<NetDevice> m_lo;

    /// Tabel routing
    RoutingTable m_routingTable;
    /// Antre drop-front untuk paket yang belum punya rute.
    RequestQueue m_queue;
    /// ID broadcast
    uint32_t m_requestId;
    /// Nomor sequence permintaan
    uint32_t m_seqNo;
    /// Cache riwayat RREQ per discovery untuk deteksi duplikat & tie-breaking ETX (Algoritma 2)
    RreqCache m_rreqCache;
    /// Penanganan paket broadcast/multicast duplikat
    DuplicatePacketDetection m_dpd;
    /// Pengelola tetangga
    Neighbors m_nb;
    /// Estimasi ETX_lokal tiap tetangga (df/dr dari Hello bermuatan-df)
    NeighborEtxTable m_nbEtxTable;
    /// Jumlah RREQ untuk pengendalian laju RREQ
    uint16_t m_rreqCount;
    /// Jumlah RERR untuk pengendalian laju RERR
    uint16_t m_rerrCount;
  private:
    /// Mulai operasi protokol
    void Start();
    /**
     * \brief Antrekan paket lalu kirim RREQ.
     * \param p paket yang di-routing
     * \param header header IP
     * \param ucb callback penerusan unicast
     * \param ecb callback galat
     */
    void DeferredRouteOutput(Ptr<const Packet> p,
                             const Ipv4Header& header,
                             UnicastForwardCallback ucb,
                             ErrorCallback ecb);
    /**
     * \brief Teruskan paket bila rute ada dan valid.
     * \param p paket yang di-routing
     * \param header header IP
     * \param ucb callback penerusan unicast
     * \param ecb callback galat
     * \returns true bila diteruskan
     */
    bool Forwarding(Ptr<const Packet> p,
                    const Ipv4Header& header,
                    UnicastForwardCallback ucb,
                    ErrorCallback ecb);
    /**
     * \brief Percobaan ulang discovery satu tujuan via expanding-ring search.
     * \param dst alamat IP tujuan
     */
    void ScheduleRreqRetry(Ipv4Address dst);
    /**
     * \brief Mengatur lifetime entri rute ke maksimum lifetime lama dan usulan.
     * \param addr alamat tujuan
     * \param lt usulan lifetime untuk entri tujuan addr
     * \return true bila rute ke addr ada
     */
    bool UpdateRouteLifeTime(Ipv4Address addr, Time lt);
    /**
     * \brief Perbarui catatan tetangga.
     * \param receiver interface milik node ini
     * \param sender alamat IP tetangga
     */
    void UpdateRouteToNeighbor(Ipv4Address sender, Ipv4Address receiver);
    /**
     * \brief Uji apakah alamat milik interface node ini.
     * \param src alamat IP sumber
     * \returns true bila alamat adalah milik node ini
     */
    bool IsMyOwnAddress(Ipv4Address src);
    /**
     * \brief Cari socket unicast untuk alamat interface iface.
     * \param iface interface tujuan
     * \returns socket untuk interface tersebut
     */
    Ptr<Socket> FindSocketWithInterfaceAddress(Ipv4InterfaceAddress iface) const;
    /**
     * \brief Cari socket broadcast subnet-directed untuk alamat interface iface.
     * \param iface interface tujuan
     * \returns socket untuk interface tersebut
     */
    Ptr<Socket> FindSubnetBroadcastSocketWithInterfaceAddress(Ipv4InterfaceAddress iface) const;
    /**
     * \brief Proses pesan Hello (catat probe df + rute tetangga).
     * \param rrepHeader header RREP
     * \param receiverIfaceAddr alamat IP interface penerima
     */
    void ProcessHello(const RrepHeader& rrepHeader, Ipv4Address receiverIfaceAddr);
    /**
     * \brief Buat rute loopback untuk header tertentu.
     * \param header header IP
     * \param oif net device interface keluar
     * \returns rute loopback
     */
    Ptr<Ipv4Route> LoopbackRoute(const Ipv4Header& header, Ptr<NetDevice> oif) const;

    /**
     * \name Terima paket kontrol
     * @{
     */
    /**
     * \brief Terima dan proses paket kontrol.
     * \param socket socket masukan
     */
    void RecvAodv(Ptr<Socket> socket);
    /**
     * \brief Terima RREQ (Algoritma 2).
     * \param p paket
     * \param receiver alamat penerima
     * \param src alamat pengirim
     */
    void RecvRequest(Ptr<Packet> p, Ipv4Address receiver, Ipv4Address src);
    /**
     * \brief Terima RREP (Algoritma 3).
     * \param p paket
     * \param my alamat tujuan paket
     * \param src alamat pengirim
     */
    void RecvReply(Ptr<Packet> p, Ipv4Address my, Ipv4Address src);
    /**
     * \brief Terima RREP_ACK.
     * \param neighbor alamat tetangga
     */
    void RecvReplyAck(Ipv4Address neighbor);
    /**
     * \brief Terima RERR dari node beralamat src.
     * \param p paket
     * \param src alamat pengirim
     */
    void RecvError(Ptr<Packet> p, Ipv4Address src);
    /** @} */

    /**
     * \name Kirim
     * @{
     */
    /** \brief Keluarkan paket dari antrean permintaan rute.
     * \param dst alamat tujuan
     * \param route rute yang dipakai
     */
    void SendPacketFromQueue(Ipv4Address dst, Ptr<Ipv4Route> route);
    /// Kirim Hello (membawa muatan df piggyback bila ada tetangga dikenal)
    void SendHello();
    /** \brief Kirim RREQ (ETX awal 0).
     * \param dst alamat tujuan
     */
    void SendRequest(Ipv4Address dst);
    /** \brief Kirim RREP tujuan (ETX awal 0).
     * \param rreqHeader header RREQ
     * \param toOrigin entri tabel routing ke originator
     */
    void SendReply(const RreqHeader& rreqHeader, const RoutingTableEntry& toOrigin);
    /** \brief Kirim RREP perantara (ETX awal = ETX rute tersimpan).
     * \param toDst entri tabel routing ke tujuan
     * \param toOrigin entri tabel routing ke originator
     * \param gratRep unicast RREP gratuitous ke tujuan bila true
     */
    void SendReplyByIntermediateNode(RoutingTableEntry& toDst,
                                     RoutingTableEntry& toOrigin,
                                     bool gratRep);
    /** \brief Kirim RREP_ACK.
     * \param neighbor alamat tetangga
     */
    void SendReplyAck(Ipv4Address neighbor);
    /** \brief Bangkitkan RERR saat tautan ke next-hop putus.
     * \param nextHop alamat next-hop
     */
    void SendRerrWhenBreaksLinkToNextHop(Ipv4Address nextHop);
    /** \brief Teruskan RERR.
     * \param packet paket RERR
     * \param precursors daftar precursor (node hulu yang memakai rute)
     */
    void SendRerrMessage(Ptr<Packet> packet, std::vector<Ipv4Address> precursors);
    /**
     * \brief Kirim RERR saat tidak ada rute untuk paket masukan. Unicast bila
     * ada reverse route ke originator, broadcast bila tidak.
     * \param dst alamat IP node tujuan
     * \param dstSeqNo nomor sequence node tujuan
     * \param origin alamat IP node originator
     */
    void SendRerrWhenNoRouteToForward(Ipv4Address dst, uint32_t dstSeqNo, Ipv4Address origin);
    /** @} */

    /**
     * \brief Kirim paket ke socket tujuan.
     * \param socket socket tujuan
     * \param packet paket yang dikirim
     * \param destination alamat IP tujuan
     */
    void SendTo(Ptr<Socket> socket, Ptr<Packet> packet, Ipv4Address destination);

    /// Timer Hello
    Timer m_htimer;
    /// Jadwalkan pengiriman Hello berikutnya
    void HelloTimerExpire();
    /// Timer batas laju RREQ
    Timer m_rreqRateLimitTimer;
    /// Nolkan counter RREQ dan jadwalkan ulang timer batas laju (tiap 1 detik).
    void RreqRateLimitTimerExpire();
    /// Timer batas laju RERR
    Timer m_rerrRateLimitTimer;
    /// Nolkan counter RERR dan jadwalkan ulang timer batas laju (tiap 1 detik).
    void RerrRateLimitTimerExpire();
    /// Peta alamat IP + timer RREQ.
    std::map<Ipv4Address, Timer> m_addressReqTimer;
    /**
     * \brief Tangani proses route discovery.
     * \param dst alamat IP tujuan
     */
    void RouteRequestTimerExpire(Ipv4Address dst);
    /**
     * \brief Tandai tautan ke tetangga sebagai unidirectional selama blacklistTimeout.
     * \param neighbor alamat IP tetangga
     * \param blacklistTimeout durasi blacklist
     */
    void AckTimerExpire(Ipv4Address neighbor, Time blacklistTimeout);

    /// Provides uniform random variables.
    Ptr<UniformRandomVariable> m_uniformRandomVariable;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_ROUTING_PROTOCOL_H */
