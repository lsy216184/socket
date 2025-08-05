#include "tcp_server.hpp"
#include <iostream>

using boost::asio::ip::tcp;

//
// TcpSession 구현
//
TcpSession::TcpSession(boost::asio::io_context& io, std::shared_ptr<tcp::socket> socket)
    : io_(io), socket_(std::move(socket)),
      timer_(std::make_shared<boost::asio::steady_timer>(io)), recv_buf_(0) {}

void TcpSession::start() {
    read_ping();
}

void TcpSession::read_ping() {
    auto self = shared_from_this();
    boost::asio::async_read(*socket_, boost::asio::buffer(&recv_buf_, 1),
        [this, self](const boost::system::error_code& ec, std::size_t length) {
            if (!ec && length == 1) {
                timer_->cancel();

                if (recv_buf_ == 0x01) {
                    std::cout << "[INFO] ping(0x01) 수신 성공. pong 송신함\n";
                    send_pong();
                } else {
                    std::cerr << "[WARN] 알 수 없는 바이트 수신: 0x"
                              << std::hex << static_cast<int>(recv_buf_) << "\n";
                    restart_ping_cycle();
                }
            } else {
                std::cerr << "[ERROR] 소켓 읽기 실패 또는 연결 종료됨: " << ec.message() << "\n";
                boost::system::error_code ignored_ec;
                socket_->close(ignored_ec);
            }
        });
}

void TcpSession::send_pong() {
    auto self = shared_from_this();
    auto pong_buf = std::make_shared<uint8_t>(0x02);
    boost::asio::async_write(*socket_, boost::asio::buffer(pong_buf.get(), 1),
        [this, self](const boost::system::error_code& ec, std::size_t) {
            if (!ec) {
                restart_ping_cycle();
            } else {
                std::cerr << "[ERROR] pong 송신 실패: " << ec.message() << "\n";
                boost::system::error_code ignored_ec;
                socket_->close(ignored_ec);
            }
        });
}

void TcpSession::reset_timeout() {
    timer_->expires_after(std::chrono::seconds(2));
    auto self = shared_from_this();
    timer_->async_wait([this, self](const boost::system::error_code& ec) {
        if (!ec) handle_timeout();
    });
}

void TcpSession::handle_timeout() {
    std::cerr << "[TIMEOUT] 10초간 ping 없음. 세션 종료\n";
    boost::system::error_code ignored_ec;
    socket_->close(ignored_ec);
}

void TcpSession::restart_ping_cycle() {
    read_ping();
    reset_timeout();
}

TcpServer::TcpServer(boost::asio::io_context& io, unsigned short port)
    : io_(io), acceptor_(io, tcp::endpoint(tcp::v4(), port)) {}

void TcpServer::start() {
    std::cout << "[INFO] 서버 대기 중...\n";
    do_accept();
}

void TcpServer::do_accept() {
    auto socket = std::make_shared<tcp::socket>(io_);
    acceptor_.async_accept(*socket, [this, socket](const boost::system::error_code& ec) {
        if (!ec) {
            std::cout << "[INFO] 클라이언트 연결됨\n";
            start_session(socket);
        }
        do_accept();
    });
}

void TcpServer::start_session(std::shared_ptr<tcp::socket> socket) {
        // tcp KeepAlive 활성화
    boost::asio::socket_base::keep_alive option(true);
    socket->set_option(option);

    // ② 커널 수준 세부 설정 (선택)
    int fd = socket->native_handle();

    //클라이언트에서 11초동안 응답이 없으면 세션의 종료로 판단한다.
    int idle = 2;   // 2초 유휴 후
    int intvl = 1;   // 2초 간격으로
    int cnt = 2;     // 2회 실패 시 종료

    setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE,  &idle, sizeof(idle));
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &intvl, sizeof(intvl));
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT,   &cnt, sizeof(cnt));

    std::make_shared<TcpSession>(io_, socket)->start();
}
