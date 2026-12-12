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
#ifndef AODVETX_PACKET_H
#define AODVETX_PACKET_H

#include "ns3/enum.h"
#include "ns3/header.h"
#include "ns3/ipv4-address.h"
#include "ns3/nstime.h"

#include <iostream>
#include <map>

namespace ns3
{
namespace aodvetx
{

/**
 * \ingroup aodv-etx
 * \brief MessageType enumeration
 */
enum MessageType
{
    AODVTYPE_RREQ = 1,     //!< AODVTYPE_RREQ
    AODVTYPE_RREP = 2,     //!< AODVTYPE_RREP
    AODVTYPE_RERR = 3,     //!< AODVTYPE_RERR
    AODVTYPE_RREP_ACK = 4 //!< AODVTYPE_RREP_ACK
};

/**
 * \ingroup aodv-etx
 * \brief AODV types
 */
class TypeHeader : public Header
{
  public:
    /**
     * Konstruktor
     * \param t tipe pesan AODV
     */
    TypeHeader(MessageType t = AODVTYPE_RREQ);

    /**
     * \brief Mengembalikan TypeId kelas ini.
     * \return TypeId objek
     */
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

    /**
     * \returns tipe pesan
     */
    MessageType Get() const
    {
        return m_type;
    }

    /**
     * Periksa apakah tipe valid
     * \returns true bila tipe valid
     */
    bool IsValid() const
    {
        return m_valid;
    }

    /**
     * \brief Comparison operator
     * \param o header pembanding
     * \return true bila kedua header sama
     */
    bool operator==(const TypeHeader& o) const;

  private:
    MessageType m_type; ///< Tipe pesan
    bool m_valid;       ///< Penanda pesan valid
};

/**
 * \brief Stream output operator
 * \param os output stream
 * \param h TypeHeader pembanding
 * \return stream yang telah diperbarui
 */
std::ostream& operator<<(std::ostream& os, const TypeHeader& h);

/**
* \ingroup aodv-etx
* \brief   Format pesan Route Request (RREQ)
  \verbatim
  0                   1                   2                   3
  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |     Type      |J|R|G|D|U|   Reserved          |   Hop Count   |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                            RREQ ID                            |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                    Destination IP Address                     |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                  Destination Sequence Number                  |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                    Originator IP Address                      |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                  Originator Sequence Number                   |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                        ETX Kumulatif (x1000)                  |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  \endverbatim
*/
class RreqHeader : public Header
{
  public:
    /**
     * Konstruktor
     *
     * \param flags flag pesan (0)
     * \param reserved bit cadangan (0)
     * \param hopCount hop count
     * \param requestID ID permintaan
     * \param dst alamat IP tujuan
     * \param dstSeqNo sequence number tujuan
     * \param origin alamat IP originator
     * \param originSeqNo sequence number originator
     */
    RreqHeader(uint8_t flags = 0,
               uint8_t reserved = 0,
               uint8_t hopCount = 0,
               uint32_t requestID = 0,
               Ipv4Address dst = Ipv4Address(),
               uint32_t dstSeqNo = 0,
               Ipv4Address origin = Ipv4Address(),
               uint32_t originSeqNo = 0);

    /**
     * \brief Mengembalikan TypeId kelas ini.
     * \return TypeId objek
     */
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

    // Field
    /**
     * \brief Mengatur hop count
     * \param count hop count
     */
    void SetHopCount(uint8_t count)
    {
        m_hopCount = count;
    }

    /**
     * \brief Mengembalikan hop count
     * \return hop count
     */
    uint8_t GetHopCount() const
    {
        return m_hopCount;
    }

    /**
     * \brief Mengatur ID permintaan
     * \param id ID permintaan
     */
    void SetId(uint32_t id)
    {
        m_requestID = id;
    }

    /**
     * \brief Mengembalikan ID permintaan
     * \return ID permintaan
     */
    uint32_t GetId() const
    {
        return m_requestID;
    }

    /**
     * \brief Mengatur alamat tujuan
     * \param a alamat tujuan
     */
    void SetDst(Ipv4Address a)
    {
        m_dst = a;
    }

    /**
     * \brief Mengembalikan alamat tujuan
     * \return alamat tujuan
     */
    Ipv4Address GetDst() const
    {
        return m_dst;
    }

    /**
     * \brief Mengatur sequence number tujuan
     * \param s sequence number tujuan
     */
    void SetDstSeqno(uint32_t s)
    {
        m_dstSeqNo = s;
    }

    /**
     * \brief Mengembalikan sequence number tujuan
     * \return sequence number tujuan
     */
    uint32_t GetDstSeqno() const
    {
        return m_dstSeqNo;
    }

    /**
     * \brief Mengatur alamat originator
     * \param a alamat originator
     */
    void SetOrigin(Ipv4Address a)
    {
        m_origin = a;
    }

    /**
     * \brief Mengembalikan alamat originator
     * \return alamat originator
     */
    Ipv4Address GetOrigin() const
    {
        return m_origin;
    }

    /**
     * \brief Mengatur sequence number originator
     * \param s sequence number originator
     */
    void SetOriginSeqno(uint32_t s)
    {
        m_originSeqNo = s;
    }

    /**
     * \brief Mengembalikan sequence number originator
     * \return sequence number originator
     */
    uint32_t GetOriginSeqno() const
    {
        return m_originSeqNo;
    }

    /**
     * \brief Mengatur nilai ETX kumulatif sepanjang jalur RREQ ini (field tambahan AODV-ETX)
     * \param etx nilai ETX kumulatif
     */
    void SetEtx(double etx)
    {
        m_etx = etx;
    }

    /**
     * \brief Mengembalikan nilai ETX kumulatif sepanjang jalur RREQ ini
     * \return nilai ETX kumulatif
     */
    double GetEtx() const
    {
        return m_etx;
    }

    // Flags
    /**
     * \brief Mengatur flag gratuitous RREP
     * \param f flag gratuitous RREP
     */
    void SetGratuitousRrep(bool f);
    /**
     * \brief Mengembalikan flag gratuitous RREP
     * \return flag gratuitous RREP
     */
    bool GetGratuitousRrep() const;
    /**
     * \brief Mengatur flag destination-only
     * \param f flag destination-only
     */
    void SetDestinationOnly(bool f);
    /**
     * \brief Mengembalikan flag destination-only
     * \return flag destination-only
     */
    bool GetDestinationOnly() const;
    /**
     * \brief Mengatur flag unknown sequence number
     * \param f flag unknown sequence number
     */
    void SetUnknownSeqno(bool f);
    /**
     * \brief Mengembalikan flag unknown sequence number
     * \return flag unknown sequence number
     */
    bool GetUnknownSeqno() const;

    /**
     * \brief Comparison operator
     * \param o header RREQ pembanding
     * \return true bila kedua header RREQ sama
     */
    bool operator==(const RreqHeader& o) const;

  private:
    uint8_t m_flags;        ///< |J|R|G|D|U| bit flags, see RFC
    uint8_t m_reserved;     ///< Tidak dipakai (harus 0)
    uint8_t m_hopCount;     ///< Hop Count
    uint32_t m_requestID;   ///< RREQ ID
    Ipv4Address m_dst;      ///< Alamat IP tujuan
    uint32_t m_dstSeqNo;    ///< Sequence number tujuan
    Ipv4Address m_origin;   ///< Alamat IP originator
    uint32_t m_originSeqNo; ///< Sequence number sumber
    double m_etx;           ///< ETX kumulatif sepanjang jalur RREQ (field tambahan AODV-ETX)
};

/**
 * \brief Stream output operator
 * \param os output stream
 * \return stream yang telah diperbarui
 */
std::ostream& operator<<(std::ostream& os, const RreqHeader&);

/**
* \ingroup aodv-etx
* \brief Format pesan Route Reply (RREP)
  \verbatim
  0                   1                   2                   3
  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |     Type      |R|A|    Reserved     |Prefix Sz|   Hop Count   |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                     Destination IP address                    |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                  Destination Sequence Number                  |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                    Originator IP address                      |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                           Lifetime                            |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |                        ETX Kumulatif (x1000)                  |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  \endverbatim
*/
class RrepHeader : public Header
{
  public:
    /**
     * Konstruktor
     *
     * \param prefixSize ukuran prefix (0)
     * \param hopCount hop count (0)
     * \param dst alamat IP tujuan
     * \param dstSeqNo sequence number tujuan
     * \param origin alamat IP originator
     * \param lifetime lifetime
     */
    RrepHeader(uint8_t prefixSize = 0,
               uint8_t hopCount = 0,
               Ipv4Address dst = Ipv4Address(),
               uint32_t dstSeqNo = 0,
               Ipv4Address origin = Ipv4Address(),
               Time lifetime = MilliSeconds(0));
    /**
     * \brief Mengembalikan TypeId kelas ini.
     * \return TypeId objek
     */
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

    // Field
    /**
     * \brief Mengatur hop count
     * \param count hop count
     */
    void SetHopCount(uint8_t count)
    {
        m_hopCount = count;
    }

    /**
     * \brief Mengembalikan hop count
     * \return hop count
     */
    uint8_t GetHopCount() const
    {
        return m_hopCount;
    }

    /**
     * \brief Mengatur alamat tujuan
     * \param a alamat tujuan
     */
    void SetDst(Ipv4Address a)
    {
        m_dst = a;
    }

    /**
     * \brief Mengembalikan alamat tujuan
     * \return alamat tujuan
     */
    Ipv4Address GetDst() const
    {
        return m_dst;
    }

    /**
     * \brief Mengatur sequence number tujuan
     * \param s sequence number tujuan
     */
    void SetDstSeqno(uint32_t s)
    {
        m_dstSeqNo = s;
    }

    /**
     * \brief Mengembalikan sequence number tujuan
     * \return sequence number tujuan
     */
    uint32_t GetDstSeqno() const
    {
        return m_dstSeqNo;
    }

    /**
     * \brief Mengatur alamat originator
     * \param a alamat originator
     */
    void SetOrigin(Ipv4Address a)
    {
        m_origin = a;
    }

    /**
     * \brief Mengembalikan alamat originator
     * \return alamat originator
     */
    Ipv4Address GetOrigin() const
    {
        return m_origin;
    }

    /**
     * \brief Mengatur nilai ETX kumulatif sepanjang jalur RREP ini (field tambahan AODV-ETX)
     * \param etx nilai ETX kumulatif
     */
    void SetEtx(double etx)
    {
        m_etx = etx;
    }

    /**
     * \brief Mengembalikan nilai ETX kumulatif sepanjang jalur RREP ini
     * \return nilai ETX kumulatif
     */
    double GetEtx() const
    {
        return m_etx;
    }

    /**
     * \brief Mengatur lifetime
     * \param t lifetime
     */
    void SetLifeTime(Time t);
    /**
     * \brief Mengembalikan lifetime
     * \return lifetime
     */
    Time GetLifeTime() const;

    // Flags
    /**
     * \brief Mengatur flag ack-required
     * \param f flag ack-required
     */
    void SetAckRequired(bool f);
    /**
     * \brief Mengembalikan flag ack-required
     * \return flag ack-required
     */
    bool GetAckRequired() const;
    /**
     * \brief Mengatur ukuran prefix
     * \param sz ukuran prefix
     */
    void SetPrefixSize(uint8_t sz);
    /**
     * \brief Mengatur ukuran prefix
     * \return ukuran prefix
     */
    uint8_t GetPrefixSize() const;

    /**
     * Jadikan RREP sebagai pesan Hello
     *
     * \param src alamat IP sumber
     * \param srcSeqNo sequence number sumber
     * \param lifetime lifetime pesan
     */
    void SetHello(Ipv4Address src, uint32_t srcSeqNo, Time lifetime);

    /**
     * \brief Comparison operator
     * \param o header RREP pembanding
     * \return true bila kedua header RREP sama
     */
    bool operator==(const RrepHeader& o) const;

  private:
    uint8_t m_flags;      ///< A - flag permintaan acknowledgment
    uint8_t m_prefixSize; ///< Prefix Size
    uint8_t m_hopCount;   ///< Hop Count
    Ipv4Address m_dst;    ///< Alamat IP tujuan
    uint32_t m_dstSeqNo;  ///< Sequence number tujuan
    Ipv4Address m_origin; ///< Alamat IP sumber
    uint32_t m_lifeTime;  ///< Lifetime (milidetik)
    double m_etx;         ///< ETX kumulatif sepanjang jalur RREP (field tambahan AODV-ETX)
};

/**
 * \brief Stream output operator
 * \param os output stream
 * \return stream yang telah diperbarui
 */
std::ostream& operator<<(std::ostream& os, const RrepHeader&);

/**
* \ingroup aodv-etx
* \brief Format pesan Route Reply Acknowledgment (RREP-ACK)
  \verbatim
  0                   1
  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |     Type      |   Reserved    |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  \endverbatim
*/
class RrepAckHeader : public Header
{
  public:
    /// Konstruktor
    RrepAckHeader();

    /**
     * \brief Mengembalikan TypeId kelas ini.
     * \return TypeId objek
     */
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

    /**
     * \brief Comparison operator
     * \param o header RREP pembanding
     * \return true bila kedua header RREQ sama
     */
    bool operator==(const RrepAckHeader& o) const;

  private:
    uint8_t m_reserved; ///< Tidak dipakai (harus 0)
};

/**
 * \brief Stream output operator
 * \param os output stream
 * \return stream yang telah diperbarui
 */
std::ostream& operator<<(std::ostream& os, const RrepAckHeader&);

/**
* \ingroup aodv-etx
* \brief Format pesan Route Error (RERR)
  \verbatim
  0                   1                   2                   3
  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |     Type      |N|          Reserved           |   DestCount   |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |            Unreachable Destination IP Address (1)             |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |         Unreachable Destination Sequence Number (1)           |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-|
  |  Additional Unreachable Destination IP Addresses (if needed)  |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |Additional Unreachable Destination Sequence Numbers (if needed)|
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  \endverbatim
*/
class RerrHeader : public Header
{
  public:
    /// Konstruktor
    RerrHeader();

    /**
     * \brief Mengembalikan TypeId kelas ini.
     * \return TypeId objek
     */
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator i) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

    // No delete flag
    /**
     * \brief Mengatur flag no-delete
     * \param f flag no-delete
     */
    void SetNoDelete(bool f);
    /**
     * \brief Mengembalikan flag no-delete
     * \return flag no-delete
     */
    bool GetNoDelete() const;

    /**
     * \brief Tambahkan alamat node tidak terjangkau beserta sequence number-nya ke header RERR
     * \param dst alamat IPv4 tidak terjangkau
     * \param seqNo sequence number tujuan tidak terjangkau
     * \return false bila jumlah tujuan tidak terjangkau sudah maksimum
     */
    bool AddUnDestination(Ipv4Address dst, uint32_t seqNo);
    /**
     * \brief Hapus satu pasangan (alamat + sequence number) dari header RERR bila jumlah tujuan
     * destinations > 0
     * \param un pasangan tidak terjangkau (alamat + sequence number)
     * \return true bila berhasil
     */
    bool RemoveUnDestination(std::pair<Ipv4Address, uint32_t>& un);
    /// Kosongkan header
    void Clear();

    /**
     * \returns jumlah tujuan tidak terjangkau dalam pesan RERR
     */
    uint8_t GetDestCount() const
    {
        return (uint8_t)m_unreachableDstSeqNo.size();
    }

    /**
     * \brief Comparison operator
     * \param o header RERR pembanding
     * \return true bila kedua header RERR sama
     */
    bool operator==(const RerrHeader& o) const;

  private:
    uint8_t m_flag;     ///< No delete flag
    uint8_t m_reserved; ///< Tidak dipakai (harus 0)

    /// Daftar tujuan tidak terjangkau: alamat IP dan sequence number
    std::map<Ipv4Address, uint32_t> m_unreachableDstSeqNo;
};

/**
 * \brief Stream output operator
 * \param os output stream
 * \return stream yang telah diperbarui
 */
std::ostream& operator<<(std::ostream& os, const RerrHeader&);

/**
* \ingroup aodv-etx
* \brief Muatan df pada Hello (format HelloDfHeader, khusus AODV-ETX)
*
* Daftar nilai df untuk mengukur ETX secara asimetris (df dan dr
* terpisah), sesuai Persamaan 2.4 dan Algoritma 1 (Tabel 3.8) skripsi.
*
* Muatan ini ditempel di belakang header RREP pada paket Hello:
* [Type=RREP][Rrep][HelloDf].
* Isinya: untuk tiap tetangga yang dikenal, nilai df lokal yang diukur
* node ini (df = probe milik tetangga yang berhasil node ini terima).
* Ketika tetangga menerima Hello ini, ia mencari entri untuk dirinya
* sendiri di dalam daftar; nilai itu menjadi dr dari sudut pandang
* tetangga (dr = probe milik tetangga itu yang berhasil diterima pengirim).
*
  \verbatim
  0                   1                   2                   3
  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |  Jumlah Entri |                                               |
  +-+-+-+-+-+-+-+-+                                               +
  |               Alamat IP Tetangga (1)                          |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |               Nilai df (1) x1000                              |
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  |               ... (entri berikutnya sebanyak Jumlah Entri) ...|
  +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
  \endverbatim
* Ukuran total = 1 + 8*N byte (lihat GetSerializedSize()).
*/
class HelloDfHeader : public Header
{
  public:
    /// Konstruktor
    HelloDfHeader();

    /**
     * \brief Mengembalikan TypeId kelas ini.
     * \return TypeId objek
     */
    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

    /**
     * \brief Tambah/perbarui entri df untuk satu tetangga (dipanggil
     *        pengirim sebelum broadcast Hello). Nilai ini adalah df lokal
     *        (diukur node ini) yang menjadi dr di sisi penerima.
     * \param neighbor alamat IP tetangga
     * \param df nilai df lokal terhadap tetangga tersebut
     */
    void SetNeighborDf(Ipv4Address neighbor, double df);

    /**
     * \brief Mengembalikan seluruh daftar (alamat tetangga, df) di paket ini
     *        (dipanggil penerima)
     * \returns peta alamat tetangga ke df
     */
    const std::map<Ipv4Address, double>& GetNeighborDfMap() const
    {
        return m_neighborDf;
    }

    /**
     * \returns jumlah entri tetangga di paket ini
     */
    uint8_t GetEntryCount() const
    {
        return static_cast<uint8_t>(m_neighborDf.size());
    }

  private:
    /// Peta alamat tetangga ke df (double; diserialisasi sebagai x1000)
    std::map<Ipv4Address, double> m_neighborDf;
};

/**
 * \brief Stream output operator
 * \param os output stream
 * \return stream yang telah diperbarui
 */
std::ostream& operator<<(std::ostream& os, const HelloDfHeader&);

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_PACKET_H */
