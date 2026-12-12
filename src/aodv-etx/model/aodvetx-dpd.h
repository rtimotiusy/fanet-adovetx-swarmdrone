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
 *
 * Authors: Elena Buchatskaia <borovkovaes@iitp.ru>
 *          Pavel Boyko <boyko@iitp.ru>
 */

#ifndef AODVETX_DPD_H
#define AODVETX_DPD_H

#include "aodvetx-id-cache.h"

#include "ns3/ipv4-header.h"
#include "ns3/nstime.h"
#include "ns3/packet.h"

namespace ns3
{
namespace aodvetx
{
/**
 * \ingroup aodv-etx
 *
 * \brief Kelas bantu untuk mengingat paket yang sudah terlihat dan mendeteksi duplikat.
 *
 * Deteksi duplikat saat ini memakai ID unik paket dari Packet::GetUid ()
 * Pendekatan ini diketahui lemah (UID ns3::Packet adalah identitas internal dan tidak dimaksudkan
 * sebagai identitas logis di dalam model).
 */
class DuplicatePacketDetection
{
  public:
    /**
     * Konstruktor
     * \param lifetime lifetime untuk entri yang ditambahkan
     */
    DuplicatePacketDetection(Time lifetime)
        : m_idCache(lifetime)
    {
    }

    /**
     * Periksa apakah paket duplikat. Bila bukan, simpan informasi paket ini.
     * \param p paket yang diperiksa
     * \param header header IP yang diperiksa
     * \returns true bila duplikat
     */
    bool IsDuplicate(Ptr<const Packet> p, const Ipv4Header& header);

  private:
    /// Impl
    IdCache m_idCache;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_DPD_H */
