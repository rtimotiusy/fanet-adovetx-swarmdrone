/*
 * aodvetx-neighbor-etx-table.h
 *
 * Tabel ETX lokal per tetangga (Algoritma 1, Tabel 3.8).
 *
 * ETX = 1 / (df x dr) sesuai Persamaan 2.4. df dihitung node ini dari Hello
 * tetangga yang diterima dalam sliding window, sedangkan dr dilaporkan
 * tetangga lewat muatan df yang ditempelkan pada Hello (piggyback).
 */

#ifndef AODVETX_NEIGHBOR_ETX_TABLE_H
#define AODVETX_NEIGHBOR_ETX_TABLE_H

#include "ns3/ipv4-address.h"
#include "ns3/nstime.h"

#include <deque>
#include <limits>
#include <map>
#include <set>

namespace ns3
{
namespace aodvetx
{

/// Ukuran sliding window untuk menghitung df (w = 10, Algoritma 1)
const uint32_t ETX_WINDOW_SIZE = 10;

/**
 * Penalti ETX untuk tautan yang sudah terukur dengan df atau dr = 0.
 *
 * Nilainya sama dengan ETX terbesar tautan yang masih menerima probe, yaitu
 * 1 / (0,1 x 0,1) untuk window 10 slot. Tautan yang belum pernah terukur
 * memakai biaya grace 1,0.
 */
inline constexpr double ETX_BAD_PENALTY = 100.0;

/**
 * \brief Tabel ETX lokal semua tetangga satu node (sliding window, asimetris)
 */
class NeighborEtxTable
{
  public:
    NeighborEtxTable();

    /**
     * Menandai tetangga "terdengar" pada interval probe yang sedang
     * berjalan. Dipanggil setiap kali Hello diterima dari tetangga tersebut;
     * tanda ini menjadi dasar perhitungan df lokal.
     *
     * \param neighbor alamat IP tetangga pengirim probe
     */
    void ProcessProbeReceived(Ipv4Address neighbor);

    /**
     * Menutup satu slot sliding window setiap tetangga, lalu menghitung ulang
     * df dari isi window (Algoritma 1 langkah 1-2). Dipanggil oleh
     * HelloTimerExpire() setiap interval Hello.
     *
     * \return peta alamat tetangga ke df hasil window ini
     */
    std::map<Ipv4Address, double> CloseWindowAndComputeDf();

    /**
     * Mengembalikan semua df lokal terakhir. Dipakai SendHello() untuk
     * mengisi muatan df pada Hello.
     *
     * \return peta alamat tetangga ke df lokal
     */
    const std::map<Ipv4Address, double>& GetAllLocalDf() const
    {
        return m_lastComputedDf;
    }

    /**
     * Menyimpan dr dari tetangga, yaitu df yang diukur tetangga untuk Hello
     * node ini dan dilaporkan lewat muatan Hello.
     *
     * \param neighbor alamat IP tetangga pelapor
     * \param dr nilai dr yang dilaporkan tetangga
     */
    void UpdateDr(Ipv4Address neighbor, double dr);

    /**
     * Menghitung ETX lokal ke satu tetangga, 1 / (df x dr) (Persamaan 2.4).
     *
     * \param neighbor alamat IP tetangga
     * \return ETX lokal (>= 1); NaN bila tautan belum terukur (belum ada
     *         probe, df, atau laporan dr); infinity bila df atau dr = 0
     */
    double GetEtx(Ipv4Address neighbor) const;

    /**
     * Menghapus state tetangga yang tidak mengirim probe lebih lama dari
     * timeout (dianggap tidak terjangkau lagi).
     *
     * \param timeout batas waktu sejak probe terakhir
     */
    void PurgeStale(Time timeout);

  private:
    /// Riwayat sliding window per tetangga: true = probe diterima pada
    /// interval tersebut, false = tidak. Ukuran maksimum ETX_WINDOW_SIZE.
    std::map<Ipv4Address, std::deque<bool>> m_history;
    /// Penanda "terdengar pada interval berjalan", dikosongkan setiap tick
    std::map<Ipv4Address, bool> m_receivedThisTick;
    /// Tetangga yang pernah mengirim probe. Membedakan "belum terukur" (NaN)
    /// dari "terukur 0%" (infinity).
    std::set<Ipv4Address> m_everReceived;
    /// df lokal hasil sliding window terakhir
    std::map<Ipv4Address, double> m_lastComputedDf;
    /// dr yang dilaporkan tetangga lewat muatan Hello
    std::map<Ipv4Address, double> m_drFromNeighbor;
    /// Waktu probe terakhir per tetangga (dipakai PurgeStale())
    std::map<Ipv4Address, Time> m_lastUpdated;
};

} // namespace aodvetx
} // namespace ns3

#endif /* AODVETX_NEIGHBOR_ETX_TABLE_H */
