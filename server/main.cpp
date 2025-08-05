#include "tcp/tcp_server.hpp"
#include <boost/asio.hpp>
#include <iostream>

int main() {
    try {
        boost::asio::io_context io;
        TcpServer server(io, 12345);
        server.start();
        io.run();
    } catch (std::exception& e) {
        std::cerr << "[FATAL] 서버 예외: " << e.what() << "\n";
    }
    return 0;
}
