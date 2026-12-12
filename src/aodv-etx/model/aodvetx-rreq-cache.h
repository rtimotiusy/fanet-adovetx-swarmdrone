/*
 * aodvetx-rreq-cache.h
 *
 * Cache RREQ AODV-ETX: menyimpan RREQ yang sudah diterima per pasangan
 * (originator, RREQ ID) untuk mengevaluasi salinan RREQ berikutnya.
 * Dipisah dari RoutingTable agar deteksi duplikat tidak bercampur dengan
 * penyimpanan rute.
 */

#ifndef AODVETX_RREQ_CACHE_H
#define AODVETX_RREQ_CACHE_H

#include "ns3/ipv4-address.h"
#include "ns3/simulator.h"

#include <vector>

namespace ns3
{
namespace aodvetx
{

/**
 * \brief Entri RreqCache untuk satu pasangan (originator, RREQ ID).
 */
struct RreqCacheEntry
{
    Ipv4Address m_originator;   ///< Alamat IP originator RREQ
    uint32_t m_rreqId;          ///< ID unik RREQ dari originator
    uint32_t m_origSeqNumber;   ///< Sequence number originator pada RREQ
    double m_etxCumulative;     ///< ETX kumulatif dari RREQ
    uint8_t m_hopCount;         ///< Hop count dari RREQ
    Time m_expire;              ///< Waktu kedaluwarsa entri
    /// true bila tautan masuk terakhir belum terukur dan memakai grace ETX 1,0
    bool m_fromGrace = false;

    RreqCacheEntry()
        : m_rreqId(0),
          m_origSeqNumber(0),
          m_etxCumulative(0.0),
          m_hopCount(0),
          m_expire(Simulator::Now())
    {
    }
};

/**
 * \ingroup aodv-etx
 * \brief Cache riwayat RREQ per route discovery.
 *
 * Dipakai Algoritma 2 (ProcessRREQ) untuk memutuskan apakah salinan RREQ
 * berikutnya diterima atau dibuang, dengan perbandingan bertingkat:
 *   1. OrigSeqNumber lebih baru
 *   2. OrigSeqNumber sama + ETX lebih kecil
 *   3. OrigSeqNumber sama + ETX sama + HopCount lebih kecil
 * dengan guard grace: kandidat dari tautan belum terukur tidak boleh
 * mengalahkan entri terukur hanya karena ETX-nya lebih kecil.
 *
 * Originator juga mencatat RREQ miliknya sendiri di cache ini agar gema
 * RREQ dari tetangga dikenali sebagai duplikat, sama dengan IdCache pada
 * AODV bawaan. Entri kedaluwarsa dibersihkan saat pencarian.
 */
class RreqCache
{
  public:
    /**
     * Konstruktor
     * \param lifetime lifetime untuk entri yang ditambahkan
     */
    RreqCache(Time lifetime)
        : m_lifetime(lifetime)
    {
    }

    /**
     * Cari entri (origin, rreqId) di cache.
     * \param origin alamat IP originator
     * \param rreqId RREQ ID
     * \param out variabel output untuk menyimpan entri yang ditemukan
     * \returns true bila entri ditemukan dan belum kedaluwarsa
     */
    bool Lookup(Ipv4Address origin, uint32_t rreqId, RreqCacheEntry& out) const;

    /**
     * Menambahkan entri baru; tidak melakukan apa-apa bila entri sudah ada.
     * \param entry entri yang ditambahkan
     */
    void Insert(const RreqCacheEntry& entry);

    /**
     * Mengganti entri yang sudah ada, atau menambahkannya bila belum ada.
     * \param entry entri baru
     */
    void Update(const RreqCacheEntry& entry);

    /**
     * Menghapus semua entri yang sudah kedaluwarsa.
     */
    void Purge();

    /**
     * Lifetime default untuk entri baru (dipakai pemanggil saat mengisi
     * m_expire = Now() + GetLifetime()).
     * \returns lifetime
     */
    Time GetLifetime() const
    {
        return m_lifetime;
    }

  private:
    /// Predikat entri kedaluwarsa
    struct IsExpired
    {
        bool operator()(const RreqCacheEntry& e) const
        {
            return (e.m_expire < Simulator::Now());
        }
    };

    /// Daftar entri cache
    std::vector<RreqCacheEntry> m_cache;
    /// Lifetime bawaan entri baru
    Time m_lifetime;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_RREQ_CACHE_H */
