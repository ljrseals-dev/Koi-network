#include "DualNetworkManager.hpp"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <iostream>

namespace koi::network
{

DualNetworkManager::DualNetworkManager(boost::asio::io_context &io,
                                       unsigned short port)
    : io_(io), port_(port)
{
}

std::vector<InterfaceInfo> DualNetworkManager::enumerate() const
{
    std::vector<InterfaceInfo> out;
    ifaddrs *ifaddr = nullptr;

    if (getifaddrs(&ifaddr) == -1)
        return out;

    for (ifaddrs *ifa = ifaddr; ifa; ifa = ifa->ifa_next)
    {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET)
            continue;

        InterfaceInfo info;
        info.name = ifa->ifa_name;

        auto *sin = reinterpret_cast<sockaddr_in *>(ifa->ifa_addr);
        char buf[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf));
        info.ipv4 = buf;

        // Classification by common Linux interface prefixes
        if (info.name == "lo" || info.name.rfind("lo", 0) == 0)
            info.is_loopback = true;
        else if (info.name.rfind("en", 0) == 0 ||
                 info.name.rfind("eth", 0) == 0)
            info.is_ethernet = true;
        else if (info.name.rfind("wl", 0) == 0)
            info.is_wifi = true;

        out.push_back(std::move(info));
    }

    freeifaddrs(ifaddr);
    return out;
}

bool DualNetworkManager::start_all()
{
    try
    {
        boost::asio::ip::tcp::endpoint ep(
            boost::asio::ip::tcp::v4(), port_);

        listener_ = std::make_unique<TcpListener>(io_, ep);
        listener_->start();

        std::cout << "[DualNet] listening on 0.0.0.0:" << port_
                  << "  (Ethernet + Wi-Fi + loopback)\n";
        return true;
    }
    catch (const std::exception &e)
    {
        std::cerr << "[DualNet] start_all failed: " << e.what() << '\n';
        return false;
    }
}

bool DualNetworkManager::apply_bind_to_device(const std::string &ifname)
{
    if (!listener_)
        return false;

    int fd = listener_->acceptor().native_handle();
    if (fd < 0)
        return false;

    // SO_BINDTODEVICE requires the interface name (null-terminated)
    if (setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE,
                   ifname.c_str(), static_cast<socklen_t>(ifname.size() + 1)) != 0)
    {
        std::cerr << "[DualNet] SO_BINDTODEVICE(\"" << ifname
                  << "\") failed: " << strerror(errno)
                  << "  (needs CAP_NET_RAW or root)\n";
        return false;
    }

    std::cout << "[DualNet] pinned to interface \"" << ifname << "\"\n";
    return true;
}

bool DualNetworkManager::start_interface(const std::string &ifname)
{
    try
    {
        // Still bind to 0.0.0.0, then pin with SO_BINDTODEVICE
        boost::asio::ip::tcp::endpoint ep(
            boost::asio::ip::tcp::v4(), port_);

        listener_ = std::make_unique<TcpListener>(io_, ep);

        if (!apply_bind_to_device(ifname))
        {
            // Fall back to unbound behaviour rather than failing hard
            std::cerr << "[DualNet] continuing without interface pin\n";
        }

        listener_->start();
        std::cout << "[DualNet] listening on port " << port_
                  << " (interface preference: " << ifname << ")\n";
        return true;
    }
    catch (const std::exception &e)
    {
        std::cerr << "[DualNet] start_interface failed: " << e.what() << '\n';
        return false;
    }
}

bool DualNetworkManager::start_failover()
{
    auto ifs = enumerate();

    std::string eth_name, wifi_name;
    for (const auto &i : ifs)
    {
        if (i.is_ethernet && eth_name.empty())
            eth_name = i.name;
        if (i.is_wifi && wifi_name.empty())
            wifi_name = i.name;
    }

    if (!eth_name.empty())
    {
        std::cout << "[DualNet] failover: preferring Ethernet \""
                  << eth_name << "\"\n";
        return start_interface(eth_name);
    }

    if (!wifi_name.empty())
    {
        std::cout << "[DualNet] failover: no Ethernet, using Wi-Fi \""
                  << wifi_name << "\"\n";
        return start_interface(wifi_name);
    }

    std::cout << "[DualNet] failover: no Ethernet/Wi-Fi found, using all interfaces\n";
    return start_all();
}

void DualNetworkManager::stop()
{
    if (listener_ && listener_->acceptor().is_open())
    {
        boost::system::error_code ec;
        listener_->acceptor().close(ec);
        if (ec)
            std::cerr << "[DualNet] close error: " << ec.message() << '\n';
    }
    listener_.reset();
}

} // namespace koi::network
