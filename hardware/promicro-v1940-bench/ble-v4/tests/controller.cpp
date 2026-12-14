#include <cassert>
#include <iostream>
#include <vector>
#include "../src/main.cpp"
uint32_t ms, stopAt, timeoutAt;
bool stall;
std::vector<unsigned> frames,starts;
std::vector<std::pair<uint32_t,uint32_t>> clicks;
uint32_t millis() { return ms; }
void delay(unsigned duration) {
    if (pwm.TASKS_SEQSTART[0] || pwm.TASKS_SEQSTART[1]) {
        unsigned count=pwm.LOOP*2-pwm.TASKS_SEQSTART[1];
        frames.push_back(count); starts.push_back(ms);
        stopAt=ms+(count*pwm.SEQ[0].CNT*8+999)/1000;
        pwm.TASKS_SEQSTART[0]=pwm.TASKS_SEQSTART[1]=0;
    }
    if (timer.TASKS_STOP) { timer.TASKS_STOP=0; timeoutAt=0; }
    if (timer.TASKS_START) { timer.TASKS_START=0; timeoutAt=ms+(timer.CC[0]+999)/1000; }
    if (pwm.TASKS_STOP) {pwm.TASKS_STOP=0;stopAt=0;pwm.EVENTS_STOPPED=1;}
    while (duration--) {
        ++ms;
        gpio.IN=button_mask;
        for (auto click:clicks) if (ms>=click.first && ms<click.second) gpio.IN=0;
        if (!stall && stopAt && ms>=stopAt) {pwm.EVENTS_STOPPED=1;stopAt=0;}
        if (timeoutAt && ms>=timeoutAt) {timer.EVENTS_COMPARE[0]=1;timeoutAt=0;}
    }
}
void until(uint32_t end) { while(ms<end) loop(); }
void reset(std::vector<std::pair<uint32_t,uint32_t>> inputs={}) {
    assert(!pwm.ENABLE && mode==Mode::Idle && !clockHeld);
    ms=stopAt=timeoutAt=0; stall=false; clicks=inputs;
    errorFlashes=0;frames.clear();starts.clear();radio.tx.clear(); Serial.tx.clear();
    delay(1); setup();until(90);
}
int main() {
    lf::Wave reference{};
    assert(reference.preset(tg1c_wake_slots,298));
    assert(wave.parse("DATA 298 9EA1EC3993C6"));
    assert(wave.size==4200 && wave.repeat==298 && !memcmp(wave.words,reference.words,8400));
    assert(reference.preset(exit_ship_slots,30));
    assert(wave.parse("DATA 30 8579cf0bb0f4") && !memcmp(wave.words,reference.words,8400));
    assert(wave.parse("RAW 3 8,16,8,24") && wave.size==7 && wave.repeat==3);
    assert(reference.parse("BITS 3 8 1001000") && !memcmp(wave.words,reference.words,14));
    assert(wave.parse("HEX 5 128 80") && wave.size==128 && wave.words[15]==64 && wave.words[16]==0x8081);
    for (auto bad:{"DATA 0 AA","DATA 1 F","DATA 1 00Z0","RAW 1 7","RAW 1 8,",
                  "BITS 1 8 00","BITS 1 8 012","RAW 1 0","RAW 3 8,99999999999999","RAW 2 60000,8,60000",
                  "HEX 1 128 X1","DATA 299 9EA1EC3993C6","RAW 2 100000","RAW 1 8,262136",
                  "RAW 65536 8,8","RAW 1 -8","RAW 1 100008","RAW 1 8,8 trailing"})
        assert(!wave.parse(bad));
    assert(wave.parse("RAW 1 8,262128") && wave.size==32767);
    assert(lf::checked("!3F4D9670 DATA 298 9EA1EC3993C6"));
    assert(!lf::checked("!3F4D9670 DATA 298 9EA1EC3993C7"));
    reset({{0,5000},{5200,5205},{5210,5213},{5220,5300}});until(18000);
    assert(frames==std::vector<unsigned>{298});
    reset({{100,155},{220,290}});until(15000);
    assert((frames==std::vector<unsigned>{30,298}) && starts[1]-starts[0]==3008);
    reset({{100,1200}});until(65000);
    assert((frames==std::vector<unsigned>{298,298,298,298,298}));
    for(int i=1;i<5;i++) assert(starts[i]-starts[i-1]==12013);
    for (unsigned t:{3000,11500}) {
        reset({{100,1200},{t,t+100}});until(65000);
        assert(frames==std::vector<unsigned>{298});
    }
    reset({{100,155},{450,900}});until(15000);assert(frames==std::vector<unsigned>{298});
    reset(); radio.rx="CAPS\nSTATUS\n";loop();
    assert(radio.tx=="BURST WAKE BUTTON HOLD_SCAN EXIT_SHIP BATTERY_VCC SCAN RAW HEX BITS DATA STATUS STOP\nIDLE\n");
    reset(); radio.rx="ID\r\nPIN\n!4C516962 RAW 1 204"; loop();
    assert(radio.tx=="EL50448 USB PWM 4\nERR COMMAND\n" && frames.empty());
    radio.rx="8,128,128,8000\n";loop();
    assert(frames==std::vector<unsigned>{1} && timer.CC[0]==110304);
    until(125); assert(radio.tx.find("OK RAW\nDONE RAW\n")!=std::string::npos);
    reset(); radio.rx="!4C516962 RAW 1 204";loop();bleReset=true;loop();
    radio.rx="8,128,128,8000\n";loop();assert(frames.empty());
    radio.rx="!4C516962 RAW 1 204";loop();until(3500);
    radio.rx="8,128,128,8000\n";loop();assert(frames.empty());
    radio.rx=std::string(4500,'A')+"WAKE\n"; until(3700);assert(frames.empty());
    reset();radio.rx="SCAN\nSTATUS\n";loop();
    Serial.rx="!4C516962 RAW 1 2048,128,128,8000\n";loop();
    assert(Serial.tx=="ERR BUSY\n" && wave.size==4200);
    radio.rx="STOP\n";loop();assert(radio.tx=="OK SCAN\nBUSY SCAN\nCANCEL SCAN\nDONE STOP\n");
    reset();radio.rx="WAKE\n";loop();bleReset=true;loop();assert(!pwm.ENABLE);
    reset();Serial.rx="WAKE\n";loop();bleReset=true;loop();assert(pwm.ENABLE);
    until(11000); assert(Serial.tx=="OK WAKE\nDONE WAKE\n");
    reset();stall=true;radio.rx="BURST\n";until(500);
    assert(radio.tx=="OK BURST\nERR TIMEOUT BURST\n" && !pwm.ENABLE);
    reset();radio.rx="EXIT_SHIP\n";until(16000);
    assert((frames==std::vector<unsigned>{30,298}) && radio.tx=="OK EXIT_SHIP\nDONE EXIT_SHIP\n");
    reset();
    std::cout<<"PASS waveforms, bounds, CRC, debounce, scan, cancellation, timeout, USB/BLE and disconnect\n";
}
