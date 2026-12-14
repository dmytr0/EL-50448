#pragma once
#include <string>
#include <cstdio>
#include <cstdint>
uint32_t millis();
void delay(unsigned);
struct PortMock {
    std::string rx,tx;
    operator bool() { return true; }
    void begin(unsigned) {}
    int available(){return rx.size();}
    int read(){int c=rx.front(); rx.erase(0,1);return c;}
    void write(const uint8_t* p, size_t n){tx.append((const char*)p,n);}
    void flush(){rx.clear();}
} Serial;
