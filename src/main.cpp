#include "DualNetworkManager.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/signal_set.hpp>
#include <iostream>
#include <csignal>

int main(int argc, char *argv[])
{
    unsigned short port = 8080;
    if (argc > 1)
    {
        try { port = static_cast<unsigned short>(std::stoi(argv[1])); }
        catch (...) { /* keep default */ }
    }

    boost::asio::io_context io;

    // Clean shutdown on Ctrl-C / SIGTERM
    boost::asio::signal_set signals(io, SIGINT, SIGTERM);
    signals.async_wait([&](const boost::system::error_code &, int)
    {
        std::cout << "\n[main] shutting down...\n";
        io.stop();
    });

    koi::network::DualNetworkManager net(io, port);

    // Print discovered interfaces
    std::cout << "Interfaces:\n";
    auto ifs = net.enumerate();
    if (ifs.empty())
        std::cout << "  (none found or getifaddrs failed)\n";

    for (const auto &i : ifs)
    {
        std::cout << "  " << i.name << " -> " << i.ipv4;
        if (i.is_ethernet) std::cout << " [ETH]";
        if (i.is_wifi)     std::cout << " [WIFI]";
        if (i.is_loopback) std::cout << " [LO]";
        std::cout << '\n';
    }
    std::cout << '\n';

    // Prefer simple "all interfaces" bind – works for both Ethernet and Wi-Fi
    // without requiring elevated privileges.
    // For explicit pinning use: net.start_interface("enp3s0");
    // or the priority sketch:   net.start_failover();
    if (!net.start_all())
        return 1;

    std::cout << "Server running. Press Ctrl-C to stop.\n";
    io.run();

    net.stop();
    return 0;
}
