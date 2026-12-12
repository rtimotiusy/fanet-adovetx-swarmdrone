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
 * Authors: Pavel Boyko <boyko@iitp.ru>, written after OlsrHelper by Mathieu Lacage
 * <mathieu.lacage@sophia.inria.fr>
 */

#ifndef AODVETX_HELPER_H
#define AODVETX_HELPER_H

#include "ns3/ipv4-routing-helper.h"
#include "ns3/node-container.h"
#include "ns3/node.h"
#include "ns3/object-factory.h"

namespace ns3
{
namespace aodvetx
{
/**
 * \ingroup aodv-etx
 * \brief Kelas helper untuk memasang routing AODV-ETX pada node.
 */
class AodvEtxHelper : public Ipv4RoutingHelper
{
  public:
    AodvEtxHelper();

    /**
     * \returns pointer ke salinan AodvEtxHelper ini
     *
     * \internal
     * Metode ini terutama dipakai helper lain;
     * pemanggil wajib membebaskan memori dinamis yang dialokasikan metode ini
     */
    AodvEtxHelper* Copy() const override;

    /**
     * \param node node tempat protokol routing dijalankan
     * \returns protokol routing yang baru dibuat
     *
     * Metode ini dipanggil oleh ns3::InternetStackHelper::Install
     *
     * \todo dukung pemasangan AODV-ETX pada sebagian antarmuka IP saja
      * (diwarisi dari helper AODV; belum diimplementasikan)
     */
    Ptr<Ipv4RoutingProtocol> Create(Ptr<Node> node) const override;
    /**
     * \param name nama atribut yang diatur
     * \param value nilai atribut yang diatur.
     *
     * Metode ini mengatur atribut ns3::aodvetx::RoutingProtocol
     */
    void Set(std::string name, const AttributeValue& value);
    /**
     * Tetapkan nomor stream acak tetap untuk variabel acak
     * yang dipakai model ini. Mengembalikan jumlah stream (bisa nol) yang
     * telah ditetapkan. Metode Install() pada InternetStackHelper
     * harus sudah dipanggil sebelumnya.
     *
     * \param stream indeks stream pertama yang dipakai
     * \param c NodeContainer berisi node yang model AODV-ETX-nya
     * diberi stream tetap
     * \return jumlah indeks stream yang ditetapkan helper ini
     */
    int64_t AssignStreams(NodeContainer c, int64_t stream);

  private:
    /** Factory pembuat objek routing AODV-ETX */
    ObjectFactory m_agentFactory;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_HELPER_H */
