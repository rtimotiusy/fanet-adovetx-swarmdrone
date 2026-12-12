/*
 * aodvetx-neighbor-etx-table.cc: implementasi NeighborEtxTable (estimasi ETX per tetangga).
 */
#include "aodvetx-neighbor-etx-table.h"

#include "ns3/simulator.h"

namespace ns3
{
namespace aodvetx
{

NeighborEtxTable::NeighborEtxTable()
{
}

void
NeighborEtxTable::ProcessProbeReceived(Ipv4Address neighbor)
{
    m_receivedThisTick[neighbor] = true;
    m_everReceived.insert(neighbor);
    m_lastUpdated[neighbor] = Simulator::Now();
}

std::map<Ipv4Address, double>
NeighborEtxTable::CloseWindowAndComputeDf()
{
    std::map<Ipv4Address, double> dfResult;

    // Tetangga yang baru pertama kali terdengar pada tick ini dibuatkan
    // entri riwayat (masih kosong) agar ikut diproses di bawah.
    for (auto& entry : m_receivedThisTick)
    {
        (void)m_history[entry.first];
    }

    for (auto& hist : m_history)
    {
        Ipv4Address neighbor = hist.first;
        std::deque<bool>& window = hist.second;

        bool receivedThisTick = false;
        auto it = m_receivedThisTick.find(neighbor);
        if (it != m_receivedThisTick.end())
        {
            receivedThisTick = it->second;
        }

        // Inti sliding window: tambah slot terbaru, buang slot tertua.
        window.push_back(receivedThisTick);
        while (window.size() > ETX_WINDOW_SIZE)
        {
            window.pop_front();
        }

        uint32_t receivedCount = 0;
        for (bool v : window)
        {
            if (v)
            {
                receivedCount++;
            }
        }

        // df = proporsi slot berisi probe dari tetangga ini di dalam window.
        // Window tidak pernah kosong di sini karena slot baru selalu
        // ditambahkan di atas.
        double df = window.empty()
                        ? 0.0
                        : static_cast<double>(receivedCount) / static_cast<double>(window.size());
        m_lastComputedDf[neighbor] = df;
        dfResult[neighbor] = df;
    }

    // Kosongkan penanda "terdengar pada tick ini" untuk interval berikutnya.
    for (auto& entry : m_receivedThisTick)
    {
        entry.second = false;
    }

    return dfResult;
}

void
NeighborEtxTable::UpdateDr(Ipv4Address neighbor, double dr)
{
    m_drFromNeighbor[neighbor] = dr;
}

double
NeighborEtxTable::GetEtx(Ipv4Address neighbor) const
{
    auto dfIt = m_lastComputedDf.find(neighbor);
    auto drIt = m_drFromNeighbor.find(neighbor);

    if (dfIt == m_lastComputedDf.end() || drIt == m_drFromNeighbor.end() ||
        m_everReceived.find(neighbor) == m_everReceived.end())
    {
        // Belum ada probe, df, atau laporan dr: tautan belum terukur.
        // Pemanggil memetakan NaN ke biaya grace 1,0 dan mencatatnya
        // sebagai rreq_grace atau rrep_grace.
        return std::numeric_limits<double>::quiet_NaN();
    }

    double df = dfIt->second;
    double dr = drIt->second;

    if (df <= 0.0 || dr <= 0.0)
    {
        // Tautan sudah terukur dengan df atau dr = 0 (delivery 0%).
        // Pemanggil memetakan infinity ke penalti ETX_BAD_PENALTY dan
        // mencatatnya sebagai rreq_bad atau rrep_bad.
        return std::numeric_limits<double>::infinity();
    }

    // Persamaan 2.4. df dan dr diukur terpisah karena tautan bisa asimetris:
    // df dari probe yang diterima node ini, dr dari laporan tetangga lewat
    // muatan df pada Hello.
    return 1.0 / (df * dr);
}

void
NeighborEtxTable::PurgeStale(Time timeout)
{
    Time now = Simulator::Now();
    for (auto it = m_lastUpdated.begin(); it != m_lastUpdated.end();)
    {
        if (now - it->second > timeout)
        {
            Ipv4Address neighbor = it->first;
            m_history.erase(neighbor);
            m_receivedThisTick.erase(neighbor);
            m_everReceived.erase(neighbor);
            m_lastComputedDf.erase(neighbor);
            m_drFromNeighbor.erase(neighbor);
            it = m_lastUpdated.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

} // namespace aodvetx
} // namespace ns3
