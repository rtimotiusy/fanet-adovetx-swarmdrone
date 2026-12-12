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
#ifndef AODVETX_RQUEUE_H
#define AODVETX_RQUEUE_H

#include "ns3/ipv4-routing-protocol.h"
#include "ns3/simulator.h"

#include <vector>

namespace ns3
{
namespace aodvetx
{

/**
 * \ingroup aodv-etx
 * \brief Entri antrean AODV
 */
class QueueEntry
{
  public:
    /// Typedef callback penerusan unicast routing IPv4
    typedef Ipv4RoutingProtocol::UnicastForwardCallback UnicastForwardCallback;
    /// Typedef callback galat routing IPv4
    typedef Ipv4RoutingProtocol::ErrorCallback ErrorCallback;

    /**
     * Konstruktor
     *
     * \param pa paket yang dimasukkan ke antrean
     * \param h header IPv4
     * \param ucb fungsi UnicastForwardCallback
     * \param ecb fungsi ErrorCallback
     * \param exp waktu kedaluwarsa
     */
    QueueEntry(Ptr<const Packet> pa = nullptr,
               const Ipv4Header& h = Ipv4Header(),
               UnicastForwardCallback ucb = UnicastForwardCallback(),
               ErrorCallback ecb = ErrorCallback(),
               Time exp = Simulator::Now())
        : m_packet(pa),
          m_header(h),
          m_ucb(ucb),
          m_ecb(ecb),
          m_expire(exp + Simulator::Now())
    {
    }

    // Field
    /**
     * Mengembalikan callback penerusan unicast
     * \returns callback unicast
     */
    UnicastForwardCallback GetUnicastForwardCallback() const
    {
        return m_ucb;
    }

    /**
     * Mengembalikan callback galat
     * \returns callback galat
     */
    ErrorCallback GetErrorCallback() const
    {
        return m_ecb;
    }

    /**
     * Mengembalikan paket dari entri
     * \returns paket
     */
    Ptr<const Packet> GetPacket() const
    {
        return m_packet;
    }

    /**
     * Mengembalikan header IPv4
     * \returns header IPv4
     */
    Ipv4Header GetIpv4Header() const
    {
        return m_header;
    }

    /**
     * Mengatur waktu kedaluwarsa
     * \param exp waktu kedaluwarsa
     */
    void SetExpireTime(Time exp)
    {
        m_expire = exp + Simulator::Now();
    }

    /**
     * Mengembalikan waktu kedaluwarsa
     * \returns waktu kedaluwarsa
     */
    Time GetExpireTime() const
    {
        return m_expire - Simulator::Now();
    }

  private:
    /// Paket data
    Ptr<const Packet> m_packet;
    /// Header IP
    Ipv4Header m_header;
    /// Callback penerusan unicast
    UnicastForwardCallback m_ucb;
    /// Callback galat
    ErrorCallback m_ecb;
    /// Waktu kedaluwarsa entri antrean
    Time m_expire;
};

/**
 * \ingroup aodv-etx
 * \brief Antrean permintaan rute AODV
 *
 * Karena AODV bersifat on-demand, paket diantrekan selama rute dicari.
 */
class RequestQueue
{
  public:
    /**
     * Konstruktor
     *
     * \param maxLen panjang maksimum
     * \param routeToQueueTimeout batas waktu paket di antrean
     */
    RequestQueue(uint32_t maxLen, Time routeToQueueTimeout)
        : m_maxLen(maxLen),
          m_queueTimeout(routeToQueueTimeout)
    {
    }

    /**
     * Masukkan entri ke antrean bila belum ada entri dengan paket dan alamat tujuan yang sama
     * di antrean.
     * \param entry entri antrean
     * \returns true bila entri berhasil diantrekan
     */
    bool Enqueue(QueueEntry& entry);
    /**
     * Mengembalikan entri pertama (paling awal) untuk tujuan tertentu
     *
     * \param dst alamat IP tujuan
     * \param entry entri antrean
     * \returns true bila entri berhasil dikeluarkan
     */
    bool Dequeue(Ipv4Address dst, QueueEntry& entry);
    /**
     * Hapus semua paket dengan alamat IP tujuan dst
     * \param dst alamat IP tujuan
     */
    void DropPacketWithDst(Ipv4Address dst);
    // Field
    /**
     * Mengembalikan panjang antrean maksimum
     * \returns panjang antrean maksimum
     */
    uint32_t GetMaxQueueLen() const
    {
        return m_maxLen;
    }

    /**
     * Mengatur panjang antrean maksimum
     * \param len panjang antrean maksimum
     */
    void SetMaxQueueLen(uint32_t len)
    {
        m_maxLen = len;
    }

    /**
     * Mengatur batas waktu antrean
     * \param t batas waktu antrean
     */
    void SetQueueTimeout(Time t)
    {
        m_queueTimeout = t;
    }

  private:
    /// Antrean
    std::vector<QueueEntry> m_queue;
    /// Hapus semua entri yang kedaluwarsa
    void Purge();
    /**
     * Beri tahu bahwa paket dibuang dari antrean karena timeout
     * \param en entri antrean yang dibuang
     * \param reason alasan pembuangan entri
     */
    void Drop(QueueEntry en, std::string reason);
    /// Jumlah maksimum paket yang boleh di-buffer protokol routing.
    uint32_t m_maxLen;
    /// Durasi maksimum protokol routing boleh mem-buffer sebuah paket,
    /// dalam detik.
    Time m_queueTimeout;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_RQUEUE_H */
