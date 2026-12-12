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
#ifndef AODVETX_RTABLE_H
#define AODVETX_RTABLE_H

#include "ns3/ipv4-route.h"
#include "ns3/ipv4.h"
#include "ns3/net-device.h"
#include "ns3/output-stream-wrapper.h"
#include "ns3/timer.h"

#include <cassert>
#include <limits>
#include <map>
#include <stdint.h>
#include <sys/types.h>

namespace ns3
{
namespace aodvetx
{

/**
 * \ingroup aodv-etx
 * \brief Status entri rute
 */
enum RouteFlags
{
    VALID = 0,     //!< VALID
    INVALID = 1,   //!< INVALID
    IN_SEARCH = 2, //!< IN_SEARCH
};

/**
 * \ingroup aodv-etx
 * \brief Asal entri rute.
 *
 * Tambahan penelitian untuk pencatatan Route Lifetime: hanya entri hasil
 * route discovery yang dicatat. Nilai ini tidak dipakai dalam pemilihan rute.
 */
enum RouteOrigin
{
    ORIGIN_ROUTE_DISCOVERY = 0, //!< dibentuk dari RREQ atau RREP
    ORIGIN_HELLO_ONLY = 1       //!< dibentuk dari Hello (rute tetangga)
};

/**
 * \ingroup aodv-etx
 * \brief Entri tabel routing
 */
class RoutingTableEntry
{
  public:
    /**
     * Konstruktor
     *
     * \param dev perangkat
     * \param dst alamat IP tujuan
     * \param vSeqNo flag validitas sequence number
     * \param seqNo sequence number
     * \param iface antarmuka
     * \param hops jumlah hop
     * \param nextHop alamat IP next-hop
     * \param lifetime lifetime entri
     */
    RoutingTableEntry(Ptr<NetDevice> dev = nullptr,
                      Ipv4Address dst = Ipv4Address(),
                      bool vSeqNo = false,
                      uint32_t seqNo = 0,
                      Ipv4InterfaceAddress iface = Ipv4InterfaceAddress(),
                      uint16_t hops = 0,
                      Ipv4Address nextHop = Ipv4Address(),
                      Time lifetime = Simulator::Now());

    ~RoutingTableEntry();

    ///\name Pengelolaan precursor
    //\{
    /**
     * Tambahkan precursor ke daftar bila belum ada
     * \param id alamat precursor
     * \return true bila berhasil
     */
    bool InsertPrecursor(Ipv4Address id);
    /**
     * Cari precursor berdasarkan alamat
     * \param id alamat precursor
     * \return true bila berhasil
     */
    bool LookupPrecursor(Ipv4Address id);
    /**
     * Periksa apakah daftar precursor kosong
     * \return true bila daftar precursor kosong
     */
    bool IsPrecursorListEmpty() const;
    /**
     * Salin precursor ke parameter keluaran prec bila belum ada di vektor
     * \param prec vektor alamat precursor
     */
    void GetPrecursors(std::vector<Ipv4Address>& prec) const;
    //\}

    /**
     * Tandai entri sebagai tidak aktif
     * \param badLinkLifetime durasi entri ditandai tidak valid
     */
    void Invalidate(Time badLinkLifetime);

    // Field
    /**
     * Mengembalikan alamat tujuan
     * \returns alamat IPv4 tujuan
     */
    Ipv4Address GetDestination() const
    {
        return m_ipv4Route->GetDestination();
    }

    /**
     * Mengembalikan objek rute
     * \returns rute IPv4
     */
    Ptr<Ipv4Route> GetRoute() const
    {
        return m_ipv4Route;
    }

    /**
     * Mengatur alamat next-hop
     * \param nextHop alamat IPv4 next-hop
     */
    void SetNextHop(Ipv4Address nextHop)
    {
        m_ipv4Route->SetGateway(nextHop);
    }

    /**
     * Mengembalikan alamat next-hop
     * \returns alamat next-hop
     */
    Ipv4Address GetNextHop() const
    {
        return m_ipv4Route->GetGateway();
    }

    /**
     * Mengatur perangkat keluaran
     * \param dev perangkat keluaran
     */
    void SetOutputDevice(Ptr<NetDevice> dev)
    {
        m_ipv4Route->SetOutputDevice(dev);
    }

    /**
     * Mengembalikan perangkat keluaran
     * \returns perangkat keluaran
     */
    Ptr<NetDevice> GetOutputDevice() const
    {
        return m_ipv4Route->GetOutputDevice();
    }

    /**
     * Mengembalikan Ipv4InterfaceAddress
     * \returns Ipv4InterfaceAddress
     */
    Ipv4InterfaceAddress GetInterface() const
    {
        return m_iface;
    }

    /**
     * Mengatur Ipv4InterfaceAddress
     * \param iface Ipv4InterfaceAddress
     */
    void SetInterface(Ipv4InterfaceAddress iface)
    {
        m_iface = iface;
    }

    /**
     * Mengatur validitas sequence number
     * \param s penanda validitas sequence number
     */
    void SetValidSeqNo(bool s)
    {
        m_validSeqNo = s;
    }

    /**
     * Mengembalikan validitas sequence number
     * \returns penanda validitas sequence number
     */
    bool GetValidSeqNo() const
    {
        return m_validSeqNo;
    }

    /**
     * Mengatur sequence number
     * \param sn sequence number
     */
    void SetSeqNo(uint32_t sn)
    {
        m_seqNo = sn;
    }

    /**
     * Mengembalikan sequence number
     * \returns sequence number
     */
    uint32_t GetSeqNo() const
    {
        return m_seqNo;
    }

    /**
     * Mengatur jumlah hop
     * \param hop jumlah hop
     */
    void SetHop(uint16_t hop)
    {
        m_hops = hop;
    }

    /**
     * Mengembalikan jumlah hop
     * \returns jumlah hop
     */
    uint16_t GetHop() const
    {
        return m_hops;
    }

    /**
     * Mengatur nilai ETX kumulatif rute ini
     * \param etx nilai ETX
     */
    void SetEtx(double etx)
    {
        m_etx = etx;
    }

    /**
     * Mengembalikan nilai ETX rute ini
     * \returns nilai ETX
     */
    double GetEtx() const
    {
        return m_etx;
    }

    /**
     * Mengatur penanda grace (ETX rute memakai tautan belum terukur)
     * \param g true bila grace
     */
    void SetEtxGrace(bool g)
    {
        m_etxGrace = g;
    }

    /**
     * Penanda grace pada ETX rute
     * \returns true bila ETX rute memakai grace
     */
    bool GetEtxGrace() const
    {
        return m_etxGrace;
    }

    /**
     * Mengatur asal entri rute.
     * \param origin ORIGIN_ROUTE_DISCOVERY atau ORIGIN_HELLO_ONLY
     */
    void SetRouteOrigin(RouteOrigin origin)
    {
        m_routeOrigin = origin;
    }

    /**
     * Mengembalikan asal entri rute.
     * \returns asal entri rute
     */
    RouteOrigin GetRouteOrigin() const
    {
        return m_routeOrigin;
    }

    /**
     * Mengembalikan waktu awal episode rute, yaitu titik awal Route Lifetime.
     * \returns waktu awal episode
     */
    Time GetRouteCreationTime() const
    {
        return m_routeCreationTime;
    }

    /**
     * Mengatur waktu awal episode. Dipakai untuk mempertahankan waktu lama
     * ketika rute hanya disegarkan lewat next-hop yang sama.
     * \param t waktu awal episode
     */
    void SetRouteCreationTime(Time t)
    {
        m_routeCreationTime = t;
    }

    /**
     * Memulai episode baru: waktu awal diisi waktu sekarang dan next-hop
     * saat ini disimpan sebagai next-hop awal episode.
     */
    void ResetRouteCreationTime()
    {
        m_routeCreationTime = Simulator::Now();
        m_episodeNextHop = m_ipv4Route->GetGateway();
    }

    /**
     * Mengembalikan next-hop pada awal episode. Nilai ini disimpan terpisah
     * karena salinan entri berbagi objek Ipv4Route dengan entri di tabel:
     * SetNextHop() pada salinan ikut mengubah entri tabel, sehingga
     * GetNextHop() tidak dapat dipakai untuk mendeteksi pergantian next-hop.
     * \returns next-hop pada awal episode
     */
    Ipv4Address GetEpisodeNextHop() const
    {
        return m_episodeNextHop;
    }

    /**
     * Mengatur lifetime
     * \param lt lifetime
     */
    void SetLifeTime(Time lt)
    {
        m_lifeTime = lt + Simulator::Now();
    }

    /**
     * Mengembalikan lifetime
     * \returns lifetime
     */
    Time GetLifeTime() const
    {
        return m_lifeTime - Simulator::Now();
    }

    /**
     * Mengatur flag rute
     * \param flag flag rute
     */
    void SetFlag(RouteFlags flag)
    {
        m_flag = flag;
    }

    /**
     * Mengembalikan flag rute
     * \returns flag rute
     */
    RouteFlags GetFlag() const
    {
        return m_flag;
    }

    /**
     * Mengatur jumlah RREQ
     * \param n jumlah RREQ
     */
    void SetRreqCnt(uint8_t n)
    {
        m_reqCount = n;
    }

    /**
     * Mengembalikan jumlah RREQ
     * \returns jumlah RREQ
     */
    uint8_t GetRreqCnt() const
    {
        return m_reqCount;
    }

    /**
     * Naikkan jumlah RREQ
     */
    void IncrementRreqCnt()
    {
        m_reqCount++;
    }

    /**
     * Mengatur flag unidirectional
     * \param u flag unidirectional
     */
    void SetUnidirectional(bool u)
    {
        m_blackListState = u;
    }

    /**
     * Mengembalikan flag unidirectional
     * \returns flag unidirectional
     */
    bool IsUnidirectional() const
    {
        return m_blackListState;
    }

    /**
     * Mengatur batas waktu blacklist
     * \param t batas waktu blacklist
     */
    void SetBlacklistTimeout(Time t)
    {
        m_blackListTimeout = t;
    }

    /// Timer RREP_ACK
    Timer m_ackTimer;

    /**
     * \brief Bandingkan alamat tujuan
     * \param dst alamat IP pembanding
     * \return true bila sama
     */
    bool operator==(const Ipv4Address dst) const
    {
        return (m_ipv4Route->GetDestination() == dst);
    }

    /**
     * Cetak isi ke berkas trace
     * \param stream stream keluaran
     * \param unit satuan waktu (default Time::S)
     */
    void Print(Ptr<OutputStreamWrapper> stream, Time::Unit unit = Time::S) const;

  private:
    /// Penanda validitas sequence number tujuan
    bool m_validSeqNo;
    /// Sequence number tujuan, bila m_validSeqNo = true
    uint32_t m_seqNo;
    /// Hop count (jumlah hop menuju tujuan)
    uint16_t m_hops;
    /// ETX kumulatif rute ini; infinity sampai diisi dari RREQ/RREP
    double m_etx = std::numeric_limits<double>::infinity();
    /// true bila ETX rute memakai grace (tautan belum terukur)
    bool m_etxGrace = false;
    /// Asal entri rute (lihat RouteOrigin)
    RouteOrigin m_routeOrigin = ORIGIN_HELLO_ONLY;
    /// Waktu awal episode rute untuk Route Lifetime
    Time m_routeCreationTime = Simulator::Now();
    /// Next-hop pada awal episode (lihat GetEpisodeNextHop())
    Ipv4Address m_episodeNextHop;
    /**
     * \brief Waktu kedaluwarsa atau penghapusan rute
     * Field lifetime pada tabel routing memiliki dua peran:
     * untuk rute aktif berarti waktu kedaluwarsa, sedangkan untuk rute tidak valid
     * berarti waktu penghapusan.
     */
    Time m_lifeTime;
    /** Rute IP, terdiri atas:
     * - alamat tujuan
     * - alamat sumber
     * - alamat next-hop (gateway)
     * - perangkat keluaran
     */
    Ptr<Ipv4Route> m_ipv4Route;
    /// Alamat antarmuka keluaran
    Ipv4InterfaceAddress m_iface;
    /// Flag routing: valid, invalid, atau in search
    RouteFlags m_flag;

    /// Daftar precursor
    std::vector<Ipv4Address> m_precursorList;
    /// Jumlah permintaan rute
    uint8_t m_reqCount;
    /// Penanda entri sedang berada di blacklist
    bool m_blackListState;
    /// Durasi node berada di blacklist
    Time m_blackListTimeout;
};

/**
 * \ingroup aodv-etx
 * \brief Tabel routing protokol AODV
 */
class RoutingTable
{
  public:
    /**
     * Konstruktor
     * \param t lifetime entri tabel routing
     */
    RoutingTable(Time t);

    /**
     * Tambahkan entri tabel routing bila belum ada
     * \param r entri tabel routing
     * \return true bila berhasil
     */
    bool AddRoute(RoutingTableEntry& r);
    /**
     * Hapus entri tabel routing dengan alamat tujuan dst bila ada.
     * \param dst alamat tujuan
     * \return true bila berhasil
     */
    bool DeleteRoute(Ipv4Address dst);
    /**
     * Cari entri tabel routing dengan alamat tujuan dst
     * \param dst alamat tujuan
     * \param rt entri dengan alamat tujuan dst, bila ada
     * \return true bila berhasil
     */
    bool LookupRoute(Ipv4Address dst, RoutingTableEntry& rt);
    /**
     * Cari rute berstatus VALID
     * \param dst alamat tujuan
     * \param rt entri dengan alamat tujuan dst, bila ada
     * \return true bila berhasil
     */
    bool LookupValidRoute(Ipv4Address dst, RoutingTableEntry& rt);
    /**
     * Perbarui tabel routing
     * \param rt entri dengan alamat tujuan dst, bila ada
     * \return true bila berhasil
     */
    bool Update(RoutingTableEntry& rt);
    /**
     * Cari entri routing dengan next-hop dst dan daftar precursor tidak kosong.
     *
     * \param nextHop alamat IP next-hop
     * \param unreachable
     */
    void GetListOfDestinationWithNextHop(Ipv4Address nextHop,
                                         std::map<Ipv4Address, uint32_t>& unreachable);
    /**
     * Perbarui entri routing dengan tujuan ini sebagai berikut:
     * 1. Sequence number tujuan pada entri routing ini, bila ada
     * dan valid, dinaikkan satu.
     * 2. Entri ditandai tidak valid
     * 3. Field lifetime diperbarui menjadi waktu sekarang ditambah DELETE_PERIOD.
     * \param unreachable rute yang diinvalidasi
     */
    void InvalidateRoutesWithDst(const std::map<Ipv4Address, uint32_t>& unreachable);
    /**
     * Hapus semua rute pada antarmuka beralamat iface
     * \param iface alamat IP antarmuka
     */
    void DeleteAllRoutesFromInterface(Ipv4InterfaceAddress iface);

    /// Hapus semua entri tabel routing
    void Clear()
    {
        m_ipv4AddressEntry.clear();
    }

    /// Hapus entri usang dan invalidasi entri valid yang lifetime-nya habis
    void Purge();
    /** Tandai entri sebagai unidirectional (masukkan tetangga ke blacklist selama blacklistTimeout)
     * \param neighbor alamat tetangga yang tautannya diduga unidirectional
     * \param blacklistTimeout durasi tetangga berada di blacklist
     * \return true bila berhasil
     */
    bool MarkLinkAsUnidirectional(Ipv4Address neighbor, Time blacklistTimeout);
    /**
     * Cetak tabel routing
     * \param stream stream keluaran
     * \param unit satuan waktu (default Time::S)
     */
    void Print(Ptr<OutputStreamWrapper> stream, Time::Unit unit = Time::S) const;

  private:
    /// Tabel routing
    std::map<Ipv4Address, RoutingTableEntry> m_ipv4AddressEntry;
    /// Waktu penghapusan rute tidak valid
    Time m_badLinkLifetime;
    /**
     * Versi const Purge, dipakai oleh Print()
     * \param table tabel routing yang dibersihkan
     */
    void Purge(std::map<Ipv4Address, RoutingTableEntry>& table) const;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_RTABLE_H */
