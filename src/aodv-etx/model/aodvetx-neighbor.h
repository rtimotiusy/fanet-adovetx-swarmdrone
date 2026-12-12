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

#ifndef AODVETX_NEIGHBOR_H
#define AODVETX_NEIGHBOR_H

#include "ns3/arp-cache.h"
#include "ns3/callback.h"
#include "ns3/ipv4-address.h"
#include "ns3/simulator.h"
#include "ns3/timer.h"

#include <vector>

namespace ns3
{

class WifiMacHeader;

namespace aodvetx
{

class RoutingProtocol;

/**
 * \ingroup aodv-etx
 * \brief Memelihara daftar tetangga aktif
 */
class Neighbors
{
  public:
    /**
     * Konstruktor
     * \param delay jeda pembersihan daftar tetangga
     */
    Neighbors(Time delay);

    /// Deskripsi tetangga
    struct Neighbor
    {
        /// Alamat IPv4 tetangga
        Ipv4Address m_neighborAddress;
        /// Alamat MAC tetangga
        Mac48Address m_hardwareAddress;
        /// Waktu kedaluwarsa tetangga
        Time m_expireTime;
        /// Penanda tetangga ditutup
        bool close;

        /**
         * \brief Konstruktor struktur Neighbor
         *
         * \param ip alamat IPv4
         * \param mac alamat MAC
         * \param t waktu kedaluwarsa
         */
        Neighbor(Ipv4Address ip, Mac48Address mac, Time t)
            : m_neighborAddress(ip),
              m_hardwareAddress(mac),
              m_expireTime(t),
              close(false)
        {
        }
    };

    /**
     * Perbarui waktu kedaluwarsa entri beralamat addr; bila belum ada, tambahkan entri baru
     * \param addr alamat IP yang diperiksa
     * \param expire waktu kedaluwarsa untuk alamat tersebut
     */
    void Update(Ipv4Address addr, Time expire);
    /// Hapus semua entri yang kedaluwarsa
    void Purge();
    /// Jadwalkan m_ntimer.
    void ScheduleTimer();

    /// Hapus semua entri
    void Clear()
    {
        m_nb.clear();
    }

    /**
     * Tambahkan cache ARP agar notifikasi lapisan 2 dapat diproses
     * \param a pointer ke cache ARP yang ditambahkan
     */
    void AddArpCache(Ptr<ArpCache> a);
    /**
     * Berhenti memakai cache ARP ini (antarmuka mati)
     * \param a pointer ke cache ARP yang dihapus
     */
    void DelArpCache(Ptr<ArpCache> a);

    /**
     * Mengembalikan callback ke ProcessTxError
     * \returns fungsi callback
     */
    Callback<void, const WifiMacHeader&> GetTxErrorCallback() const
    {
        return m_txErrorCallback;
    }

    /**
     * Mengatur callback kegagalan tautan
     * \param cb fungsi callback
     */
    void SetCallback(Callback<void, Ipv4Address> cb)
    {
        m_handleLinkFailure = cb;
    }

  private:
    /// Callback kegagalan tautan
    Callback<void, Ipv4Address> m_handleLinkFailure;
    /// Callback galat transmisi
    Callback<void, const WifiMacHeader&> m_txErrorCallback;
    /// Timer daftar tetangga; menjadwalkan Purge().
    Timer m_ntimer;
    /// Daftar entri
    std::vector<Neighbor> m_nb;
    /// Daftar cache ARP untuk memproses notifikasi lapisan 2
    std::vector<Ptr<ArpCache>> m_arp;

    /**
     * Cari alamat MAC dari alamat IP memakai daftar cache ARP
     *
     * \param addr alamat IP yang dicari
     * \returns alamat MAC untuk alamat IP tersebut
     */
    Mac48Address LookupMacAddress(Ipv4Address addr);
    /**
     * Proses notifikasi galat transmisi lapisan 2
     * \param hdr header paket
     */
    void ProcessTxError(const WifiMacHeader& hdr);
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_NEIGHBOR_H */
