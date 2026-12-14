// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "../../usb-test/src/exit_ship_slots.h"

namespace lf {
constexpr unsigned capacity = 32767;
constexpr unsigned maxRepeat = 65535;
constexpr unsigned maxOn = 100000 / wake::period_us;
constexpr unsigned maxCycles = wake::duration_us / wake::period_us;
constexpr unsigned maxLine = 4096;
constexpr uint16_t onWord = 64;
constexpr uint16_t offWord = 0x8000 | 129; // P0.17 high, inverting driver off

inline int nibble(char c) {
    if (c >= '0' && c <= '9') return c-'0';
    if (c >= 'a' && c <= 'f') return c-'a'+10;
    if (c >= 'A' && c <= 'F') return c-'A'+10;
    return -1;
}

inline bool number(const char*& p, unsigned& v) {
    v = 0;
    if (*p<'0' || *p>'9') return false;
    while (*p>='0' && *p<='9') {
        if (v > 1000000) return false;
        v = v*10 + (*p++ - '0');
    }
    return v != 0;
}

inline uint32_t crc32(const char* p) {
    uint32_t crc=~0u;
    while (*p) {
        crc ^= uint8_t(*p++);
        for (int i=0; i<8; ++i) crc=(crc>>1)^((crc&1) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

// Variable-length commands are sealed so truncated or spliced writes cannot play.
inline const char* checked(const char* s) {
    if (*s++!='!') return nullptr;
    uint32_t expected=0;
    for (int i=0; i<8; ++i) {
        int n=nibble(*s++);
        if (n<0) return nullptr;
        expected=(expected<<4)|unsigned(n);
    }
    if (*s++!=' ' || !*s || crc32(s)!=expected) return nullptr;
    return s;
}

struct Line {
    char data[maxLine+1]{};
    unsigned used=0;
    bool bad=false;
    uint32_t last=0;
    void reset() { used=0; bad=false; }
    void poison() { bad=true; }
    bool feed(int b,uint32_t now) {
        if (used && now-last>3000) bad=true;
        last=now;
        if (b=='\r' || b=='\n') {
            data[used]=0;
            return used || bad;
        }
        if (b<32 || b>126 || used==maxLine) bad=true;
        if (!bad) data[used++]=char(b);
        return false;
    }
};

struct Wave {
    alignas(4) uint16_t words[capacity];
    unsigned size, repeat;
    void reset(unsigned n) { size=0; repeat=n; }
    bool append(bool state,unsigned us) {
        unsigned cycles=us/wake::period_us;
        if (!cycles || us%wake::period_us || cycles>capacity-size) return false;
        std::fill_n(words+size,cycles,state ? onWord : offWord);
        size+=cycles;
        return true;
    }
    bool valid() const {
        if (!size || !repeat || repeat>maxRepeat || size>maxCycles/repeat) return false;
        unsigned run=0,first=0;
        bool hasOn=false;
        for (unsigned i=0;i<size;++i) {
            if (words[i]==offWord) { run=0; continue; }
            hasOn=true;
            if (++run>maxOn) return false;
            if (run==i+1) first=run;
        }
        if (repeat==1) return hasOn;
        if (first==size) return size*repeat<=maxOn;
        return hasOn && run+first<=maxOn;
    }
    bool preset(const uint8_t (&slots)[TG1C_WAKE_SLOT_COUNT],unsigned n) {
        reset(n);
        if (!append(true,TG1C_WAKE_LEAD_US)) return false;
        for (auto slot:slots) if (!append(slot,TG1C_WAKE_SLOT_US)) return false;
        return append(false,TG1C_WAKE_GAP_US) && valid();
    }
    // Parse only while DMA is idle. Never expose a partially filled buffer to PWM.
    bool parse(const char* p) {
        const bool raw=!strncmp(p,"RAW ",4), hex=!strncmp(p,"HEX ",4);
        const bool data=!strncmp(p,"DATA ",5), bits=!strncmp(p,"BITS ",5);
        if (!raw && !hex && !bits && !data) return false;
        p += (raw||hex)?4:5;
        unsigned count,us=TG1C_WAKE_SLOT_US;
        if (!number(p,count) || count>maxRepeat || *p++!=' ') return false;
        reset(count);
        if (raw) {
            bool state=true;
            for (;;) {
                if (!number(p,us) || !append(state,us)) return false;
                if (!*p) return valid();
                if (*p++!=',') return false;
                state=!state;
            }
        }
        if (data) {
            if (!append(true,TG1C_WAKE_LEAD_US)) return false;
            for (unsigned i=0;i<88;++i) if (!append(tg1c_wake_slots[i],us)) return false;
        } else if (!number(p,us) || *p++!=' ') return false;
        if (!*p || (!bits && (strlen(p)&1))) return false;
        for (;*p;++p) {
            int val=nibble(*p);
            if (val<0 || (bits && val>1)) return false;
            for (int shift=bits?0:3;shift>=0;--shift) {
                const bool high=(val>>shift)&1;
                if (!append(high,us) || (data && !append(!high,us))) return false;
            }
        }
        return (!data || append(false,TG1C_WAKE_GAP_US)) && valid();
    }
};
} // namespace lf
