#pragma once

#include "TcpListener.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <memory>
#include <string>
#include <vector>

namespace koi::network
{

struct InterfaceInfo
{
    std::string name;   // e.g. "enp3s0", "wlp2s0", "lo"
    std::string ipv4;   // e.g. "192.168.1.10"
    bool is_ethernet = false;
    bool is_wifi     = false;
    bool is_loopback = false;
};

/**
 * Lightweight dual-NIC helper for Linux.
 *
 * - Enumerates interfaces via getifaddrs()
 * - Classifies Ethernet (en*/eth*) vs Wi-Fi (wl*)
 * - Can bind a TcpListener to 0.0.0.0 (all interfaces)
 * - Can pin a listener to a specific interface with SO_BINDTODEVICE
 * - Provides a simple priority-failover sketch (Ethernet primary, Wi-Fi backup)
 *
 * All operations are OS/socket level. No hardware register access.
 */
class DualNetworkManager
{
public:
    explicit DualNetworkManager(boost::asio::io_context &io,
                                unsigned short port = 8080);

    // Enumerate IPv4 interfaces currently present
    std::vector<InterfaceInfo> enumerate() const;

    // Bind 0.0.0.0:port  →  accepts traffic from Ethernet + Wi-Fi + loopback
    bool start_all();

    // Bind and pin the socket to a named interface (e.g. "enp3s0")
    // Requires CAP_NET_RAW or root for SO_BINDTODEVICE on most kernels.
    bool start_interface(const std::string &ifname);

    // Simple priority failover sketch: prefer Ethernet, fall back to Wi-Fi
    // (monitors link state via periodic re-enumeration; not a full NetworkManager)
    bool start_failover();

    // Graceful stop
    void stop();

private:
    boost::asio::io_context &io_;
    unsigned short port_;
    std::unique_ptr<TcpListener> listener_;

    bool apply_bind_to_device(const std::string &ifname);
};

} // namespace koi::network
