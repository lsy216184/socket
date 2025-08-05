#pragma once
#include "../observer/connect_observer.hpp"
#include <iostream>

class OtherClass : public IConnectionListener {
public:
    void OnCloseRequested() override {
        std::cout << "[OtherClass] 리스너 오버라이드함수2 호출됨\n";
    }

    void OnReconnectRequested() override {
        std::cout << "[OtherClass] 리스너 오버라이드함수2 호출됨\n";
    }
};
