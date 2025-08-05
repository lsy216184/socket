#include "connect_observer.hpp"
#include <iostream>

ConnectionObserver::ConnectionObserver() : closed_(false) {}

void ConnectionObserver::AddListener(std::shared_ptr<IConnectionListener> listener) {
    listeners_.emplace_back(std::move(listener));
}

void ConnectionObserver::reset() {
    closed_ = false;
}

void ConnectionObserver::set_is_connected_checker(std::function<bool()> checker) {
    is_connected_checker_ = std::move(checker);
}

void ConnectionObserver::notify_close() {
    bool expected = false;
    if (!closed_.compare_exchange_strong(expected, true)) {
        return;  // 이미 처리됨
    }

    if (is_connected_checker_ && is_connected_checker_()) {
        return;  // 현재 연결되어 있으므로 무시
    }
    
    //리스너들에게 알림
    for (const auto& listener : listeners_) {
        if (listener) {
            listener->OnCloseRequested();
            listener->OnReconnectRequested();
        }
    }
}
