#pragma once
#include <functional>
#include <vector>
#include <atomic>
#include <memory>

class IConnectionListener {
public:
    virtual ~IConnectionListener() = default;
    virtual void OnReconnectRequested() = 0;
    virtual void OnCloseRequested() = 0;
};

class ConnectionObserver {
public:
    ConnectionObserver();

    void AddListener(std::shared_ptr<IConnectionListener> listener);
    void notify_close();
    void reset();

    void set_is_connected_checker(std::function<bool()> checker);

private:
    std::vector<std::shared_ptr<IConnectionListener>> listeners_;
    std::function<bool()> is_connected_checker_;
    std::atomic<bool> closed_;
};