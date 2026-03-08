#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"

using namespace ns3;

/* Function to print when server receives data */
void RxTrace(Ptr<const Packet> packet, const Address &from)
{
    std::cout << "Server received "
              << packet->GetSize()
              << " bytes at "
              << Simulator::Now().GetSeconds()
              << " s"
              << std::endl;
}

int main()
{
    NodeContainer nodes;
    nodes.Create(2);

    /* Link setup */
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer devices = p2p.Install(nodes);

    /* Internet stack */
    InternetStackHelper stack;
    stack.Install(nodes);

    /* IP addressing */
    Ipv4AddressHelper ip;
    ip.SetBase("10.1.3.0", "255.255.255.0");

    Ipv4InterfaceContainer interfaces = ip.Assign(devices);

    uint16_t port = 8080;

    /* ---------- SERVER ---------- */

    PacketSinkHelper sinkHelper(
        "ns3::TcpSocketFactory",
        InetSocketAddress(Ipv4Address::GetAny(), port));

    ApplicationContainer serverApp = sinkHelper.Install(nodes.Get(1));
    serverApp.Start(Seconds(1.0));
    serverApp.Stop(Seconds(15.0));

    /* Attach receive trace */
    Ptr<PacketSink> sink = DynamicCast<PacketSink>(serverApp.Get(0));
    sink->TraceConnectWithoutContext("Rx", MakeCallback(&RxTrace));

    /* ---------- CLIENT ---------- */

    BulkSendHelper client(
        "ns3::TcpSocketFactory",
        InetSocketAddress(interfaces.GetAddress(1), port));

    client.SetAttribute("MaxBytes", UintegerValue(4096));
    client.SetAttribute("SendSize", UintegerValue(700));

    ApplicationContainer clientApp = client.Install(nodes.Get(0));
    clientApp.Start(Seconds(2.0));
    clientApp.Stop(Seconds(10.0));

    Simulator::Stop(Seconds(15.0));

    Simulator::Run();
    Simulator::Destroy();

    return 0;
}
