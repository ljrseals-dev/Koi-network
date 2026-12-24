#pragma once

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>

namespace koi::network
{

/**
 * Asynchronous TCP listener matching the original header declaration.
 * Owns a boost::asio::ip::tcp::acceptor.
 * Non-copyable.
 */
class TcpListener
{
public:
    TcpListener(
        boost::asio::io_context &io_context,
        const boost::asio::ip::tcp::endpoint &endpoint
    );

    void start();

    // Optional: expose native handle so DualNetworkManager can apply SO_BINDTODEVICE
    // without changing the public API surface beyond what is needed.
    boost::asio::ip::tcp::acceptor &acceptor() { return acceptor_; }
    const boost::asio::ip::tcp::acceptor &acceptor() const { return acceptor_; }

    TcpListener(const TcpListener &) = delete;
    TcpListener &operator=(const TcpListener &) = delete;

private:
    void do_accept();

    boost::asio::ip::tcp::acceptor acceptor_;
};

} // namespace koi::network
