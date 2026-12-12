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

#ifndef AODVETX_ID_CACHE_H
#define AODVETX_ID_CACHE_H

#include "ns3/ipv4-address.h"
#include "ns3/simulator.h"

#include <vector>

namespace ns3
{
namespace aodvetx
{
/**
 * \ingroup aodv-etx
 *
 * \brief Cache identitas paket unik untuk deteksi duplikat sederhana.
 */
class IdCache
{
  public:
    /**
     * Konstruktor
     * \param lifetime lifetime untuk entri yang ditambahkan
     */
    IdCache(Time lifetime)
        : m_lifetime(lifetime)
    {
    }

    /**
     * Periksa apakah entri (addr, id) ada di cache. Bila belum ada, tambahkan.
     * \param addr alamat IP
     * \param id ID entri cache
     * \returns true bila pasangan sudah ada
     */
    bool IsDuplicate(Ipv4Address addr, uint32_t id);
    /// Hapus semua entri yang kedaluwarsa
    void Purge();

    /**
     * Mengembalikan lifetime entri di cache
     * \returns lifetime
     */
    Time GetLifeTime() const
    {
        return m_lifetime;
    }

  private:
    /// ID paket unik
    struct UniqueId
    {
        /// ID diasumsikan unik dalam konteks satu alamat (mis. alamat pengirim)
        Ipv4Address m_context;
        /// ID paket
        uint32_t m_id;
        /// Waktu entri kedaluwarsa
        Time m_expire;
    };

    /**
     * \brief Struktur predikat IsExpired
     */
    struct IsExpired
    {
        /**
         * \brief Periksa apakah entri sudah kedaluwarsa
         *
         * \param u entri UniqueId
         * \return true bila kedaluwarsa, false bila belum
         */
        bool operator()(const struct UniqueId& u) const
        {
            return (u.m_expire < Simulator::Now());
        }
    };

    /// ID yang sudah terlihat
    std::vector<UniqueId> m_idCache;
    /// Lifetime default untuk entri ID
    Time m_lifetime;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_ID_CACHE_H */
