#include "tcp/tcp_client.hpp"
#include "utile/other_class.hpp"
#include <boost/asio.hpp>
#include <iostream>

int main() {
    try {
        boost::asio::io_context io;
        auto client = std::make_shared<TcpClient>(io, "222.109.41.89", 12345);

        client->start();
        io.run();
    } catch (const std::exception& e) {
        std::cerr << "[FATAL] Client 예외: " << e.what() << "\n";
    }
    return 0;
}
