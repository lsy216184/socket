#include "tcp_client.hpp"
#include "../observer/connect_observer.hpp"
#include <iostream>
#include <cstdlib>
#include "../utile/other_class.hpp"

TcpClient::TcpClient(boost::asio::io_context& io, const std::string& host, uint16_t port)
    : io_(io), resolver_(io), socket_(io), timer_(io), pong_timer_(io), connection_timer_(io),
      host_(host), port_(port), connected_(false) {

    observer_ = std::make_unique<ConnectionObserver>();

    observer_->set_is_connected_checker([this]() {
        return connected_ && socket_.is_open();
    });
}

void TcpClient::start() {
    observer_->AddListener(shared_from_this());
    // 실험용 리스너 등록
    // auto other = std::make_shared<OtherClass>();
    // observer_->AddListener(other);
    do_connect();
}

void TcpClient::do_connect() {
    auto endpoints = resolver_.resolve(host_, std::to_string(port_));

    boost::asio::async_connect(socket_, endpoints,
        [this](boost::system::error_code ec, auto) {
            if (!ec) {
                std::cout << "[INFO] 연결 성공. 세션 시작됨.\n";

                boost::asio::socket_base::keep_alive keepAliveOption(true);
                socket_.set_option(keepAliveOption);

                int fd = socket_.native_handle();

                int idle = 1;   // 유휴 1초 후 keepalive probe 시작
                int intvl = 1;  // 1초 간격으로 probe
                int cnt  = 1;   // 1번 실패하면 연결 종료

                setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE,  &idle, sizeof(idle));
                setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &intvl, sizeof(intvl));
                setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT,   &cnt,  sizeof(cnt));
                FILE* fp = popen("curl -s --max-time 1 https://api.ipify.org", "r");
                if (fp) {
                    char buffer[64];
                    if (fgets(buffer, sizeof(buffer), fp) != nullptr) {
                        buffer[strcspn(buffer, "\n")] = '\0';
                        public_ip_ = buffer;
                    } else {
                        public_ip_ = "수신 실패";
                    }
                    pclose(fp);
                } else {
                    public_ip_ = "요청 실패";
                }
                connected_ = true;
                observer_->reset();
                start_read();
                start_write();
            }
            else {
                std::cerr << "[ERROR] 세션 상태 불량 : " << ec.message() << "\n";
                connected_ = false;
                observer_->notify_close();
            }
        });
}

void TcpClient::start_read() {
    boost::asio::async_read(socket_, boost::asio::buffer(&recv_byte_, 1),
        [this](boost::system::error_code ec, std::size_t length) {
            if (!ec && length == 1) {
                if (recv_byte_ == 0x02) {
                    std::cout << "[INFO] pong 수신 성공 (공인 IP: " << public_ip_ << ")\n";
                    reset_pong_timeout();
                }
                else {
                    std::cerr << "[WARN] 알 수 없는 응답 수신: 0x" << std::hex << static_cast<int>(recv_byte_) << "\n";
                }
                start_read();
            } else {
                if (close_reason_ == CloseReason::PongTimeout) return;
                std::cerr << "[ERROR] pong 수신 실패 또는 연결 종료\n";
                close_reason_ = CloseReason::ReadError;
                boost::system::error_code ec2;
                pong_timer_.cancel(ec2);
                connected_ = false;
                observer_->notify_close();
            }
        });
}

void TcpClient::reset_pong_timeout() {
    boost::system::error_code ec;
    pong_timer_.cancel(ec);

    pong_timer_.expires_after(std::chrono::seconds(1));
    pong_timer_.async_wait([this](const boost::system::error_code& ec) {
        if (!ec) {
            std::cerr << "[ERROR] 1초간 pong 수신 실패.세션 상태 불량.\n";
            close_reason_ = CloseReason::PongTimeout;
            connected_ = false;
            observer_->notify_close();
        }
    });
}

void TcpClient::start_write() {
    if (!connected_ || !socket_.is_open()) return;

    auto ping_buf = std::make_shared<uint8_t>(0x01);

    boost::asio::async_write(socket_, boost::asio::buffer(ping_buf.get(), 1),
        [this, ping_buf](boost::system::error_code ec, std::size_t) {
            if (!ec) {
                timer_.expires_after(std::chrono::milliseconds(100));
                timer_.async_wait([this](auto) { start_write(); });
            } else {
                std::cerr << "[WARN] ping(0x01) 송신 실패: " << ec.message() << "\n";
                boost::system::error_code ec2;
                pong_timer_.cancel(ec2);
                close_reason_ = CloseReason::SendError;
                connected_ = false;
                observer_->notify_close();
            }
        });
}

void TcpClient::handle_reconnect() {
    boost::system::error_code ec;
    timer_.cancel(ec);
    pong_timer_.cancel(ec);
    connection_timer_.cancel(ec);

    observer_->reset();
    timer_.expires_after(std::chrono::seconds(1));
    timer_.async_wait([this](auto) {
        std::cout << "[INFO] 세션 상태 불량 -> 재연결 시도 중...\n";
        socket_ = boost::asio::ip::tcp::socket(io_);
        do_connect();
    });
}

void TcpClient::OnCloseRequested() {
    boost::system::error_code ec;
    socket_.cancel(ec);
    socket_.close(ec);
    timer_.cancel(ec);
    pong_timer_.cancel(ec);
    connection_timer_.cancel(ec);
    connected_ = false;
}

void TcpClient::OnReconnectRequested() {
    handle_reconnect();
}
