/*
 * aodvetx-rreq-cache.cc: implementasi RreqCache.
 */

#include "aodvetx-rreq-cache.h"

#include <algorithm>

namespace ns3
{
namespace aodvetx
{

bool
RreqCache::Lookup(Ipv4Address origin, uint32_t rreqId, RreqCacheEntry& out) const
{
    // Entri kedaluwarsa dibuang dulu (seperti IdCache) agar RREQ lama tidak
    // dianggap duplikat; karena itu dipakai const_cast pada metode const.
    const_cast<RreqCache*>(this)->Purge();
    for (auto i = m_cache.begin(); i != m_cache.end(); ++i)
    {
        if (i->m_originator == origin && i->m_rreqId == rreqId)
        {
            out = *i;
            return true;
        }
    }
    return false;
}

void
RreqCache::Insert(const RreqCacheEntry& entry)
{
    // Abaikan bila entri sudah ada.
    for (auto i = m_cache.begin(); i != m_cache.end(); ++i)
    {
        if (i->m_originator == entry.m_originator && i->m_rreqId == entry.m_rreqId)
        {
            return;
        }
    }
    m_cache.push_back(entry);
}

void
RreqCache::Update(const RreqCacheEntry& entry)
{
    for (auto i = m_cache.begin(); i != m_cache.end(); ++i)
    {
        if (i->m_originator == entry.m_originator && i->m_rreqId == entry.m_rreqId)
        {
            *i = entry;
            return;
        }
    }
    // Entri belum ada: tambahkan.
    m_cache.push_back(entry);
}

void
RreqCache::Purge()
{
    m_cache.erase(remove_if(m_cache.begin(), m_cache.end(), IsExpired()), m_cache.end());
}

} // namespace aodvetx
} // namespace ns3
