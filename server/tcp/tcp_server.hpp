#pragma once

#include <boost/asio.hpp>
#include <memory>

class TcpSession : public std::enable_shared_from_this<TcpSession> {
public:
    TcpSession(boost::asio::io_context& io, std::shared_ptr<boost::asio::ip::tcp::socket> socket);
    void start();

private:
    void read_ping();
    void send_pong();
    void reset_timeout();
    void handle_timeout();
    void restart_ping_cycle();

    boost::asio::io_context& io_;
    std::shared_ptr<boost::asio::ip::tcp::socket> socket_;
    std::shared_ptr<boost::asio::steady_timer> timer_;
    uint8_t recv_buf_;
};

class TcpServer {
public:
    TcpServer(boost::asio::io_context& io, unsigned short port);
    void start();

private:
    void do_accept();
    void start_session(std::shared_ptr<boost::asio::ip::tcp::socket> socket);

    boost::asio::io_context& io_;
    boost::asio::ip::tcp::acceptor acceptor_;
};
