#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"

using namespace ns3;

/* ---------- SERVER FUNCTION ---------- */

void PacketHandler(Ptr<Socket> sock)
{
    Ptr<Packet> pkt;
    Address addr;

    while ((pkt = sock->RecvFrom(addr)))
    {
        std::cout << "Server got "
                  << pkt->GetSize()
                  << " bytes at "
                  << Simulator::Now().GetSeconds()
                  << " s"
                  << std::endl;
    }
}

/* ---------- CLIENT SEND FUNCTION ---------- */

void GenerateTraffic(Ptr<Socket> sock, uint32_t size, uint32_t remaining, Time gap)
{
    if (remaining > 0)
    {
        sock->Send(Create<Packet>(size));

        Simulator::Schedule(gap,
                            &GenerateTraffic,
                            sock,
                            size,
                            remaining - 1,
                            gap);
    }
    else
    {
        sock->Close();
    }
}

int main()
{
    NodeContainer n;
    n.Create(2);

    PointToPointHelper channel;
    channel.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    channel.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer dev = channel.Install(n);

    InternetStackHelper stack;
    stack.Install(n);

    Ipv4AddressHelper ip;
    ip.SetBase("10.1.1.0", "255.255.255.0");

    Ipv4InterfaceContainer iface = ip.Assign(dev);

    uint16_t port = 9000;

    /* SERVER */

    Ptr<Socket> srv =
        Socket::CreateSocket(n.Get(1), UdpSocketFactory::GetTypeId());

    srv->Bind(InetSocketAddress(Ipv4Address::GetAny(), port));

    srv->SetRecvCallback(MakeCallback(&PacketHandler));

    /* CLIENT */

    Ptr<Socket> cli =
        Socket::CreateSocket(n.Get(0), UdpSocketFactory::GetTypeId());

    cli->Connect(InetSocketAddress(iface.GetAddress(1), port));

    Simulator::Schedule(Seconds(1.5),
                        &GenerateTraffic,
                        cli,
                        512,
                        6,
                        Seconds(1.5));

    Simulator::Stop(Seconds(12));

    Simulator::Run();
    Simulator::Destroy();

    return 0;
}
