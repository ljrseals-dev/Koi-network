#include "TcpListener.hpp"

#include <boost/system/error_code.hpp>
#include <iostream>

namespace koi::network
{

TcpListener::TcpListener(
    boost::asio::io_context &io_context,
    const boost::asio::ip::tcp::endpoint &endpoint)
    : acceptor_(io_context, endpoint)
{
    boost::system::error_code ec;
    acceptor_.set_option(
        boost::asio::ip::tcp::acceptor::reuse_address(true), ec);

    if (ec)
    {
        std::cerr << "[TcpListener] reuse_address failed: "
                  << ec.message() << '\n';
    }
}

void TcpListener::start()
{
    do_accept();
}

void TcpListener::do_accept()
{
    acceptor_.async_accept(
        [this](boost::system::error_code ec,
               boost::asio::ip::tcp::socket socket)
        {
            if (!ec)
            {
                boost::system::error_code ep_ec;
                auto remote = socket.remote_endpoint(ep_ec);
                if (!ep_ec)
                {
                    std::cout << "[TcpListener] accepted "
                              << remote.address().to_string()
                              << ':' << remote.port() << '\n';
                }

                // Hand the socket off to a session / callback here.
                // Example:
                // auto session = std::make_shared<TcpSession>(std::move(socket));
                // session->start();
            }
            else
            {
                std::cerr << "[TcpListener] accept error: "
                          << ec.message() << '\n';
            }

            // Keep accepting as long as the acceptor remains open
            if (acceptor_.is_open())
                do_accept();
        });
}

} // namespace koi::network
