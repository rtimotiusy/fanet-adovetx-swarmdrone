/*
 * scratch/aodv-etx-fanet.cc
 *
 * Skenario simulasi FANET untuk membandingkan AODV konvensional dan AODV-ETX.
 * Parameter mengikuti skripsi:
 *   - Tabel 3.3  : arsitektur jaringan FANET (area, node, trafik, durasi)
 *   - Tabel 3.12 : parameter radio untuk jangkauan komunikasi 250 m
 *   - Tabel 3.13 : variasi jumlah node UAV
 *   - Tabel 3.14 : variasi kecepatan node UAV
 *   - Tabel 3.15 : variasi offered load
 *   - Tabel 3.16 : kombinasi kecepatan dan jumlah node
 *
 * Mobilitas, radio, area, propagasi, dan seed sama untuk kedua protokol.
 * Protokol routing dipilih dengan --useEtx. Run berpasangan AODV dan
 * AODV-ETX memakai runNumber yang sama.
 *
 * Opsi lain: --nUav, --speed, --offeredLoad, --nFlows, --packetSize,
 * --simTime, --warmUpTime, --enableAnim, --scenarioLabel.
 *
 * Waktu simulasi terdiri atas dua fase:
 *   - 0 .. warmUpTime       : pemanasan, belum ada trafik data
 *   - warmUpTime .. total   : pengiriman data (total = warmUpTime + simTime)
 * Data pada fase pemanasan (t < warmUpTime) tidak dipakai dalam analisis.
 *
 * Contoh skenario T13K1 (5 node, 10 m/s):
 *   ./ns3 run "scratch/aodv-etx-fanet --nUav=5 --speed=10 --offeredLoad=16 \
 *              --useEtx=false --runNumber=1 --scenarioLabel=T13K1"
 *
 * Keluaran di folder results/:
 *   - <label>-...-load<kbps>-<etx|std>-run<N>.xml          : FlowMonitor
 *   - <label>-...-anim.xml                                 : animasi NetAnim
 *   - <label>-...-positions.csv                            : posisi node per detik
 *   - <label>-...-rerr.csv / -routelifetime.csv / -control.csv : log modul routing
 */

#include "ns3/aodv-etx-module.h"
#include "ns3/aodv-module.h"
#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/netanim-module.h"
#include "ns3/network-module.h"
#include "ns3/wifi-module.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>
#include <utility>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("AodvEtxFanetScenario");

/*
 * Pembagian stream RNG
 * Routing dipasang dengan AodvHelper atau aodvetx::AodvEtxHelper karena
 * keduanya menyediakan AssignStreams() (satu stream per node). Jitter
 * Hello, RREQ, dan RREP pun tidak memakai stream global yang juga dipakai
 * MAC backoff.
 *
 * Urutan pemberian stream sama untuk kedua protokol: mobilitas,
 * kanal/WiFi, internet stack, lalu routing.
 *
 * Pemilih pasangan flow memakai stream 1000 + runNumber, sehingga pasangan
 * sumber-tujuan berbeda antar-run tetapi sama untuk kedua protokol.
 */
#include "ns3/aodv-helper.h"
#include "ns3/aodvetx-helper.h"

/*
 * Mobilitas Gauss-Markov 3D untuk semua node UAV, sama untuk semua
 * skenario dan kedua protokol (Tabel 3.3, alpha = 0.75).
 *
 * Parameter kecepatan:
 *   - kecepatan skenario (5/10/15/20 m/s) menjadi MeanVelocity;
 *   - komponen acak kecepatan berdistribusi Normal(0, varians 0.5,
 *     batas 1.0) sesuai Persamaan 2.1;
 *   - arah gerak rata-rata diambil acak 0..2 pi dan pitch rata-rata
 *     acak -0.05..0.05 rad untuk tiap node.
 *
 * Mengembalikan nomor stream RNG berikutnya yang belum dipakai, untuk
 * radio, internet stack, dan routing.
 */
int64_t
ConfigureMobility(NodeContainer& uavNodes, double meanSpeedMps, uint32_t runNumber)
{
    Box bounds(0.0, 1000.0, 0.0, 1000.0, 50.0, 100.0); // Tabel 3.3: 1000x1000 m, 50-100 m

    // MeanVelocity bernilai tetap, yaitu kecepatan rata-rata skenario.
    std::ostringstream meanVelocityStr;
    meanVelocityStr << "ns3::ConstantRandomVariable[Constant=" << meanSpeedMps << "]";

    MobilityHelper mobility;
    mobility.SetMobilityModel(
        "ns3::GaussMarkovMobilityModel",
        "Bounds", BoxValue(bounds),
        "TimeStep", TimeValue(Seconds(1.0)),
        "Alpha", DoubleValue(0.75), // Subbab 3.4.1: daya ingat arah/kecepatan
        "MeanVelocity", StringValue(meanVelocityStr.str()),
        "MeanDirection", StringValue("ns3::UniformRandomVariable[Min=0|Max=6.283185307]"),
        "MeanPitch", StringValue("ns3::UniformRandomVariable[Min=-0.05|Max=0.05]"),
        // Komponen acak kecepatan (Gv pada Persamaan 2.1); atribut ini
        // menerima variabel acak Normal.
        "NormalVelocity", StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.5|Bound=1.0]"),
        "NormalDirection",
        StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.05|Bound=0.2]"),
        "NormalPitch", StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.01|Bound=0.03]"));

    mobility.SetPositionAllocator(
        "ns3::RandomBoxPositionAllocator",
        "X", StringValue("ns3::UniformRandomVariable[Min=0.0|Max=1000.0]"),
        "Y", StringValue("ns3::UniformRandomVariable[Min=0.0|Max=1000.0]"),
        "Z", StringValue("ns3::UniformRandomVariable[Min=50.0|Max=100.0]"));

    mobility.Install(uavNodes);

    // Stream mobilitas dimulai dari 100 + 10 * runNumber. Gauss-Markov memakai
    // 6 stream per node sehingga rentang stream antar-run dapat bertumpuk;
    // urutan bilangan acak tiap run tetap berbeda karena SetRun(runNumber)
    // memilih substream yang berbeda.
    int64_t streamIndex = 100 + static_cast<int64_t>(runNumber) * 10;
    for (auto it = uavNodes.Begin(); it != uavNodes.End(); ++it)
    {
        Ptr<MobilityModel> mm = (*it)->GetObject<MobilityModel>();
        streamIndex += mm->AssignStreams(streamIndex);
    }
    return streamIndex;
}

/*
 * Radio WiFi 802.11b (Tabel 3.12) dengan jangkauan sekitar 250 m sesuai
 * Persamaan 3.1, sama untuk semua skenario dan kedua protokol.
 *
 * Stream RNG kanal dan WiFi (termasuk MAC backoff) diberi nomor setelah
 * stream mobilitas, sehingga urutannya sama untuk kedua protokol.
 * Model propagasi Friis tidak memakai bilangan acak, tetapi kanal tetap
 * diberi stream oleh YansWifiChannelHelper::AssignStreams().
 */
NetDeviceContainer
ConfigureRadio(NodeContainer& uavNodes, int64_t streamBase, int64_t& nextStream)
{
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211b);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode", StringValue("DsssRate1Mbps"), // Tabel 3.12
                                 "ControlMode", StringValue("DsssRate1Mbps"));

    YansWifiChannelHelper wifiChannel;
    wifiChannel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    wifiChannel.AddPropagationLoss("ns3::FriisPropagationLossModel",
                                   "Frequency", DoubleValue(2.4e9)); // Tabel 3.12

    Ptr<YansWifiChannel> channel = wifiChannel.Create();
    YansWifiPhyHelper wifiPhy;
    wifiPhy.SetChannel(channel);
    wifiPhy.Set("TxPowerStart", DoubleValue(16.02)); // Tabel 3.12
    wifiPhy.Set("TxPowerEnd", DoubleValue(16.02));
    wifiPhy.Set("TxGain", DoubleValue(0.0));
    wifiPhy.Set("RxGain", DoubleValue(0.0));
    wifiPhy.Set("RxSensitivity", DoubleValue(-72.0)); // Tabel 3.12 -> jangkauan ~250 m

    WifiMacHelper wifiMac;
    wifiMac.SetType("ns3::AdhocWifiMac");

    NetDeviceContainer devices = wifi.Install(wifiPhy, wifiMac, uavNodes);

    int64_t s = streamBase;
    s += wifiChannel.AssignStreams(channel, s);
    s += wifi.AssignStreams(devices, s);
    nextStream = s;
    return devices;
}

/*
 * Mengganti spasi dan garis miring pada label dengan garis bawah sehingga
 * label dapat dipakai sebagai bagian nama berkas.
 */
std::string
SanitizeLabel(const std::string& label)
{
    std::string out = label;
    for (char& c : out)
    {
        if (c == ' ' || c == '/' || c == '\\')
        {
            c = '_';
        }
    }
    return out;
}

/*
 * Awalan nama berkas hasil: label, jumlah node, kecepatan, offered load,
 * protokol, dan nomor run. Dengan begitu hasil setiap kombinasi parameter
 * tersimpan di berkas yang berbeda.
 */
std::string
MakeResultPrefix(const std::string& label,
                 uint32_t nUav,
                 double speed,
                 double offeredLoadKbps,
                 bool useEtx,
                 uint32_t runNumber)
{
    std::ostringstream oss;
    oss << "results/" << label << "-n" << nUav << "-v" << speed << "-load" << offeredLoadKbps
        << "-" << (useEtx ? "etx" : "std") << "-run" << runNumber;
    return oss.str();
}

/*
 * Menampilkan koordinat (X, Y, Z) tiap node sebagai label di NetAnim.
 * Fungsi menjadwalkan dirinya lagi setiap interval selama waktu
 * berikutnya masih sebelum stopTime.
 *
 */
void
UpdateNodeLabels(AnimationInterface* anim, NodeContainer nodes, Time interval, Time stopTime)
{
    for (uint32_t i = 0; i < nodes.GetN(); ++i)
    {
        Ptr<MobilityModel> mob = nodes.Get(i)->GetObject<MobilityModel>();
        Vector pos = mob->GetPosition();

        std::ostringstream label;
        label << "UAV" << i << " " << std::fixed << std::setprecision(0) << pos.x << ","
              << pos.y << "," << pos.z;
        anim->UpdateNodeDescription(nodes.Get(i), label.str());
    }

    if (Simulator::Now() + interval < stopTime)
    {
        Simulator::Schedule(interval, &UpdateNodeLabels, anim, nodes, interval, stopTime);
    }
}

/*
 * Mencatat posisi semua node ke CSV (time_s, node_id, x, y, z) setiap
 * interval detik. Berkas ini dipakai hitung_connectivity_ratio.py untuk
 * connectivity ratio (Subbab 3.4.3) dengan radius 250 m. Pencatatan tidak
 * bergantung pada NetAnim, jadi tetap berjalan bila enableAnim=false.
 */
void
LogNodePositions(std::ofstream* posLog, NodeContainer nodes, Time interval, Time stopTime)
{
    double t = Simulator::Now().GetSeconds();
    for (uint32_t i = 0; i < nodes.GetN(); ++i)
    {
        Ptr<MobilityModel> mob = nodes.Get(i)->GetObject<MobilityModel>();
        Vector pos = mob->GetPosition();
        (*posLog) << t << "," << i << "," << pos.x << "," << pos.y << "," << pos.z << "\n";
    }
    if (Simulator::Now() + interval < stopTime)
    {
        Simulator::Schedule(interval, &LogNodePositions, posLog, nodes, interval, stopTime);
    }
}

int
main(int argc, char* argv[])
{
    // ----- Parameter default (baseline K2 Tabel 3.13/3.14) -----
    uint32_t nUav = 10;            // Tabel 3.3: 5, 10, 15, 20
    double speed = 10.0;           // Tabel 3.3: rata-rata 5, 10, 15, 20 m/s
    double offeredLoadKbps = 16.0; // Tabel 3.3/3.15: 16, 64, 128 kbps per flow
    uint32_t nFlows = 5;           // Tabel 3.3: 5 pasangan pengirim-penerima
    uint32_t packetSizeByte = 512; // Tabel 3.3: ukuran paket UDP
    bool useEtx = false;           // true = AODV-ETX, false = AODV konvensional
    uint32_t runNumber = 1;        // Subbab 3.4.2: ulangan ke-1 sampai 50
    double simTime = 100.0;        // Tabel 3.3: lama fase data (detik)
    double warmUpTime = 10.0;      // Fase pemanasan sebelum trafik data dimulai
    bool enableAnim = true;        // true = tulis file animasi NetAnim
    std::string scenarioLabel = "custom"; // Label bebas untuk nama file hasil

    CommandLine cmd;
    cmd.AddValue("nUav", "Jumlah node UAV", nUav);
    cmd.AddValue("speed", "Kecepatan rata-rata node (m/s)", speed);
    cmd.AddValue("offeredLoad", "Offered load per flow (kbps)", offeredLoadKbps);
    cmd.AddValue("nFlows", "Jumlah traffic flow", nFlows);
    cmd.AddValue("packetSize", "Ukuran paket UDP (byte)", packetSizeByte);
    cmd.AddValue("useEtx", "true = AODV-ETX, false = AODV konvensional", useEtx);
    cmd.AddValue("runNumber", "Nomor run/seed ke berapa (1-50)", runNumber);
    cmd.AddValue("simTime", "Durasi fase data (detik)", simTime);
    cmd.AddValue("warmUpTime", "Durasi pemanasan sebelum aplikasi mulai (detik)", warmUpTime);
    cmd.AddValue("enableAnim", "Aktifkan output file NetAnim", enableAnim);
    cmd.AddValue("scenarioLabel", "Label skenario untuk nama file output", scenarioLabel);
    cmd.Parse(argc, argv);

    // ----- Validasi masukan -----
    scenarioLabel = SanitizeLabel(scenarioLabel);
    NS_ABORT_MSG_IF(scenarioLabel.empty(), "scenarioLabel tidak boleh kosong");
    NS_ABORT_MSG_IF(nUav < 2, "nUav minimal 2 agar ada pasangan pengirim-penerima");
    NS_ABORT_MSG_IF(nFlows < 1, "nFlows minimal 1");
    NS_ABORT_MSG_IF(nFlows > nUav, "nFlows tidak boleh melebihi nUav (satu node satu port)");
    NS_ABORT_MSG_IF(packetSizeByte == 0, "packetSize tidak boleh nol");
    NS_ABORT_MSG_IF(offeredLoadKbps <= 0.0, "offeredLoad harus > 0");
    NS_ABORT_MSG_IF(simTime <= 0.0, "simTime harus > 0");
    NS_ABORT_MSG_IF(warmUpTime < 0.0, "warmUpTime tidak boleh negatif");
    NS_ABORT_MSG_IF(runNumber < 1, "runNumber minimal 1");

    // Buat folder results/ bila belum ada.
    std::error_code dirError;
    std::filesystem::create_directories("results", dirError);
    NS_ABORT_MSG_IF(dirError, "Gagal membuat folder results/: " << dirError.message());

    // Berkas log modul routing dibuat ulang berisi header saja, sehingga run
    // tanpa kejadian (misalnya tanpa RERR) tetap menghasilkan berkas. Nama
    // berkas ini tetap, jadi dua simulasi tidak dapat berjalan bersamaan di
    // folder kerja yang sama.
    std::remove("rerr_log.csv");
    std::remove("route_lifetime_log.csv");
    std::remove("control_log.csv");
    {
        std::ofstream rerrLog("rerr_log.csv");
        rerrLog << "timestamp_s,node_id,rerr_type,target_address\n";
        std::ofstream lifetimeLog("route_lifetime_log.csv");
        lifetimeLog << "timestamp_s,node_id,destination,route_creation_time_s,"
                       "lifetime_duration_s,event_type,hop_count\n";
        std::ofstream controlLog("control_log.csv");
        controlLog << "timestamp_s,node_id,type\n";
    }

    const double totalSimTime = simTime + warmUpTime;
    const Time stopTime = Seconds(totalSimTime);
    const std::string prefix =
        MakeResultPrefix(scenarioLabel, nUav, speed, offeredLoadKbps, useEtx, runNumber);

    // ----- Seed global tetap, nomor run berbeda tiap ulangan (Subbab 3.4.2) -----
    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(runNumber);

    // Interval antarpaket hanya dicetak sebagai informasi. Trafik diatur
    // dengan DataRate pada OnOffHelper di bawah; nilainya setara dengan
    // ukuran paket dibagi interval.
    const double packetIntervalSec = (packetSizeByte * 8.0) / (offeredLoadKbps * 1000.0);

    std::cout << "=== Konfigurasi Skenario ===\n"
              << "nUav=" << nUav << " speed=" << speed << " m/s"
              << " offeredLoad=" << offeredLoadKbps << " kbps"
              << " packetInterval=" << packetIntervalSec << " s"
              << " protokol=" << (useEtx ? "AODV-ETX" : "AODV konvensional")
              << " run=" << runNumber << "\n"
              << " Warm-up: " << warmUpTime << " s, Data: " << simTime
              << " s, Total: " << totalSimTime << " s\n";

    // ----- 1. Node UAV -----
    NodeContainer uavNodes;
    uavNodes.Create(nUav);

    // ----- 2. Mobilitas Gauss-Markov 3D -----
    // Stream dimulai dari 100 + 10 * runNumber, sama untuk kedua protokol
    // pada runNumber yang sama.
    int64_t nextStream = ConfigureMobility(uavNodes, speed, runNumber);

    // ----- 3. Radio 802.11b -----
    // nextStream diperbarui ConfigureRadio() ke stream berikutnya.
    NetDeviceContainer devices = ConfigureRadio(uavNodes, nextStream, nextStream);

    // ----- 4. Internet stack dan routing -----
    // AssignStreams() pada helper routing memberi satu stream per node
    // untuk jitter Hello, RREQ, dan RREP.
    InternetStackHelper internet;
    // Kedua helper dibuat di luar if karena masih dipakai untuk
    // AssignStreams() setelah Install().
    AodvHelper aodvHelper;
    aodvetx::AodvEtxHelper aodvEtxHelper;
    if (useEtx)
    {
        internet.SetRoutingHelper(aodvEtxHelper);
    }
    else
    {
        internet.SetRoutingHelper(aodvHelper);
    }
    internet.Install(uavNodes);
    nextStream += internet.AssignStreams(uavNodes, nextStream);
    if (useEtx)
    {
        nextStream += aodvEtxHelper.AssignStreams(uavNodes, nextStream);
    }
    else
    {
        nextStream += aodvHelper.AssignStreams(uavNodes, nextStream);
    }

    Ipv4AddressHelper ipv4;
    ipv4.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces = ipv4.Assign(devices);

    // ----- 5. Trafik: nFlows pasangan sumber-tujuan acak (Tabel 3.3) -----
    // Sumber berbeda dari tujuan dan tiap pasangan hanya dipakai sekali per run.
    Ptr<UniformRandomVariable> nodePicker = CreateObject<UniformRandomVariable>();
    // Stream 1000 + runNumber: pasangan berbeda antar-run, sama untuk kedua protokol.
    nodePicker->SetStream(1000 + runNumber);

    std::set<std::pair<uint32_t, uint32_t>> usedPairs;

    const uint16_t basePort = 9000;
    for (uint32_t f = 0; f < nFlows; ++f)
    {
        uint32_t srcIdx = 0;
        uint32_t dstIdx = 0;
        uint32_t attempts = 0;
        const uint32_t maxAttempts = 200;

        do
        {
            srcIdx = static_cast<uint32_t>(nodePicker->GetInteger(0, nUav - 1));
            dstIdx = static_cast<uint32_t>(nodePicker->GetInteger(0, nUav - 1));
            attempts++;
        } while ((srcIdx == dstIdx || usedPairs.count(std::make_pair(srcIdx, dstIdx))) &&
                 attempts < maxAttempts);

        // Berhenti bila tidak ada pasangan yang valid (mis. nUav terlalu kecil).
        NS_ABORT_MSG_IF(srcIdx == dstIdx,
                        "Gagal memilih pasangan flow ke-" << f << ": sumber sama dengan tujuan");
        NS_ABORT_MSG_IF(usedPairs.count(std::make_pair(srcIdx, dstIdx)),
                        "Gagal memilih pasangan flow ke-" << f << ": pasangan duplikat");
        usedPairs.insert(std::make_pair(srcIdx, dstIdx));

        NS_LOG_UNCOND("Flow " << f << ": node " << srcIdx << " -> node " << dstIdx
                              << " (dipilih acak, run=" << runNumber << ")");

        const uint16_t port = basePort + f;

        PacketSinkHelper sink("ns3::UdpSocketFactory",
                              InetSocketAddress(Ipv4Address::GetAny(), port));
        ApplicationContainer sinkApp = sink.Install(uavNodes.Get(dstIdx));

        // Sink dan OnOff mulai setelah fase pemanasan.
        sinkApp.Start(Seconds(warmUpTime));
        sinkApp.Stop(Seconds(totalSimTime));

        OnOffHelper onoff("ns3::UdpSocketFactory",
                          InetSocketAddress(interfaces.GetAddress(dstIdx), port));
        onoff.SetAttribute("PacketSize", UintegerValue(packetSizeByte));
        onoff.SetAttribute("DataRate", DataRateValue(DataRate(offeredLoadKbps * 1000)));
        onoff.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1]"));
        onoff.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));

        ApplicationContainer clientApp = onoff.Install(uavNodes.Get(srcIdx));
        clientApp.Start(Seconds(warmUpTime));
        clientApp.Stop(Seconds(totalSimTime));
    }

    // ----- 6. NetAnim: visualisasi pergerakan node (opsional) -----
    std::unique_ptr<AnimationInterface> anim;
    if (enableAnim)
    {
        const std::string animFile = prefix + "-anim.xml";

        anim = std::make_unique<AnimationInterface>(animFile);
        anim->SetMobilityPollInterval(Seconds(0.5));
        anim->EnablePacketMetadata(true);

        for (uint32_t i = 0; i < nUav; ++i)
        {
            anim->UpdateNodeColor(uavNodes.Get(i), 0, 150, 255); // biru UAV
        }

        // Label diperbarui setiap 0,5 s, sama dengan poll interval mobilitas.
        Simulator::Schedule(
            Seconds(0.5), &UpdateNodeLabels, anim.get(), uavNodes, Seconds(0.5), stopTime);

        std::cout << "File animasi NetAnim: " << animFile << "\n";
    }

    // ----- 7. FlowMonitor + log posisi -----
    FlowMonitorHelper flowmonHelper;
    Ptr<FlowMonitor> monitor = flowmonHelper.InstallAll();

    // Posisi dicatat setiap 1 detik sejak t = 0; data fase pemanasan
    // tidak dipakai saat menghitung connectivity ratio.
    const std::string posFile = prefix + "-positions.csv";
    std::ofstream posLogStream(posFile);
    NS_ABORT_MSG_IF(!posLogStream.is_open(), "Gagal membuka file posisi: " << posFile);
    posLogStream << "time_s,node_id,x,y,z\n";
    Simulator::Schedule(
        Seconds(0.0), &LogNodePositions, &posLogStream, uavNodes, Seconds(1.0), stopTime);

    Simulator::Stop(stopTime);
    Simulator::Run();

    // ----- 8. Simpan hasil FlowMonitor -----
    const std::string outFile = prefix + ".xml";
    monitor->SerializeToXmlFile(outFile, true, true);
    std::cout << "Hasil FlowMonitor disimpan ke: " << outFile << "\n";

    posLogStream.close();
    std::cout << "Log posisi node (Connectivity Ratio) disimpan ke: " << posFile << "\n";

    // ----- 9. Pindahkan log CSV modul routing ke results/ -----
    //   rerr_log.csv           : RERR yang dikirim
    //   route_lifetime_log.csv : episode rute discovery yang berakhir
    //   control_log.csv        : transmisi paket kontrol (RREQ/RREP/RERR/Hello)
    const std::string rerrDst = prefix + "-rerr.csv";
    if (std::ifstream("rerr_log.csv").good())
    {
        if (std::rename("rerr_log.csv", rerrDst.c_str()) == 0)
        {
            std::cout << "Log RERR dipindah ke: " << rerrDst << "\n";
        }
        else
        {
            std::cerr << "Peringatan: gagal memindah rerr_log.csv ke " << rerrDst << "\n";
        }
    }

    const std::string lifetimeDst = prefix + "-routelifetime.csv";
    if (std::ifstream("route_lifetime_log.csv").good())
    {
        if (std::rename("route_lifetime_log.csv", lifetimeDst.c_str()) == 0)
        {
            std::cout << "Log Route Lifetime dipindah ke: " << lifetimeDst << "\n";
        }
        else
        {
            std::cerr << "Peringatan: gagal memindah route_lifetime_log.csv ke " << lifetimeDst
                      << "\n";
        }
    }

    const std::string controlDst = prefix + "-control.csv";
    if (std::ifstream("control_log.csv").good())
    {
        if (std::rename("control_log.csv", controlDst.c_str()) == 0)
        {
            std::cout << "Log paket kontrol dipindah ke: " << controlDst << "\n";
        }
        else
        {
            std::cerr << "Peringatan: gagal memindah control_log.csv ke " << controlDst << "\n";
        }
    }

    Simulator::Destroy();
    return 0;
}
