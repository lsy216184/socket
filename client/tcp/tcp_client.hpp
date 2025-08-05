#pragma once

#include <boost/asio.hpp>
#include <memory>
#include <string>
#include "../observer/connect_observer.hpp"

class TcpClient : public IConnectionListener, public std::enable_shared_from_this<TcpClient> {
public:
    TcpClient(boost::asio::io_context& io, const std::string& host, uint16_t port);
    void start();

    // IConnectionListener 구현
    void OnReconnectRequested() override;
    void OnCloseRequested() override;

private:
    void do_connect();
    void start_read();
    void start_write();
    void handle_reconnect();
    void reset_pong_timeout();

    boost::asio::io_context& io_;
    boost::asio::ip::tcp::resolver resolver_;
    boost::asio::ip::tcp::socket socket_;
    boost::asio::steady_timer timer_;
    boost::asio::steady_timer pong_timer_;
    boost::asio::steady_timer connection_timer_;

    std::unique_ptr<ConnectionObserver> observer_;
    std::string host_;
    uint16_t port_;
    boost::asio::streambuf buffer_;
    bool connected_;
    uint8_t recv_byte_ = 0;
    std::string public_ip_;
    
    enum class CloseReason { None, PongTimeout, ReadError, SendError };
    CloseReason close_reason_ = CloseReason::None;
};
