// SPDX-License-Identifier: GPL-2.0-or-later
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>
#include "../../pwm-test/carrier.h"
#include "wave.h"

namespace {
constexpr char firmware_id[]="EL50448 USB PWM 4";
constexpr uint32_t button_mask=1u<<20, led_mask=1u<<22;
constexpr uint32_t debounce_ms=30, double_click_ms=350, hold_ms=750;
static_assert(idle_high && carrier_ticks==128 && high_ticks==lf::onWord, "V1940 inverting drive");
static_assert(lf::capacity<=PWM_SEQ_CNT_CNT_Msk,"DMA length");
static_assert(16000000/carrier_ticks==TG1C_WAKE_CARRIER_HZ,"Carrier rate");

BLEUart radio(512);
lf::Line usbLine, bleLine;
lf::Wave wave;
char pin[7];
bool sdEnabled, radioReady;
volatile bool bleReset, bleOverflow;
enum class Source { Button, USB, BLE };
enum class Mode { Idle, Wake, Ship, Scan, Burst, Custom };
Mode mode=Mode::Idle;
Source owner=Source::Button;
const char* job="";
unsigned remaining;
uint32_t started,blinkHalf,pauseStarted;
bool paused, clockHeld;
bool click_pending, stable_pressed=true, candidate_pressed;
uint32_t first_click, candidate_since;
unsigned errorFlashes;
uint32_t errorStart;

bool button_pressed() { return (NRF_P0->IN & button_mask)==0; }
void require_button_release() {
    click_pending=false;
    stable_pressed=true;
    candidate_pressed=button_pressed();
    candidate_since=millis();
}
bool new_button_press() {
    const bool pressed=button_pressed();
    const uint32_t now=millis();
    if (pressed!=candidate_pressed) {
        candidate_pressed=pressed;
        candidate_since=now;
    }
    if (candidate_pressed==stable_pressed || now-candidate_since<debounce_ms) return false;
    stable_pressed=candidate_pressed;
    return stable_pressed;
}

bool start_ble() {
    Bluefruit.autoConnLed(false);
    sdEnabled=Bluefruit.begin(1,0);
    if (!sdEnabled) return false;
    Bluefruit.setName("EL50448-LF");
    // Generate one temporary pairing PIN per boot. Expose only on local USB.
    uint32_t random=0;
    const uint32_t since=millis();
    while (sd_rand_application_vector_get(reinterpret_cast<uint8_t*>(&random),sizeof(random))!=NRF_SUCCESS) {
        if (millis()-since>1000) return false;
        delay(2);
    }
    snprintf(pin,sizeof(pin),"%06lu",(unsigned long)(random%1000000));
    if (!Bluefruit.Security.setPIN(pin)) return false;
    radio.setPermission(SECMODE_ENC_WITH_MITM,SECMODE_ENC_WITH_MITM);
    if (radio.begin()!=ERROR_NONE) return false;
    radio.setRxCallback(nullptr,false);
    radio.setRxOverflowCallback([](uint16_t,uint16_t){ bleOverflow=true; });
    Bluefruit.Periph.setDisconnectCallback([](uint16_t,uint8_t){ bleReset=true; });
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addService(radio);
    Bluefruit.ScanResponse.addName();
    Bluefruit.Advertising.restartOnDisconnect(true);
    Bluefruit.Advertising.setInterval(32,244);
    Bluefruit.Advertising.setFastTimeout(30);
    return Bluefruit.Advertising.start(0);
}

bool linked() {
    return radioReady && !bleReset && Bluefruit.connected() && radio.notifyEnabled();
}

void reply(Source s,const char* text,const char* suffix="") {
    char line[120];
    int n=snprintf(line,sizeof(line),"%s%s\n",text,suffix);
    if (n<=0 || size_t(n)>=sizeof(line)) return;
    if (s==Source::USB && Serial) Serial.write((const uint8_t*)line,n);
    // Bluefruit caps each notify() to the characteristic maximum, even if
    // BLEUart::write reports the entire line. Keep every write within ATT MTU 23.
    if (s==Source::BLE) {
        for (int pos=0; pos<n && linked(); pos+=20) {
            const size_t count=(n-pos>20) ? 20 : n-pos;
            if (radio.write(reinterpret_cast<const uint8_t*>(line+pos),count)!=count) break;
        }
    }
}

bool clock_ready() {
    if (!sdEnabled) return false;
    if (clockHeld) return true;
    if (sd_clock_hfclk_request()!=NRF_SUCCESS) return false;
    uint32_t ready=0;
    const uint32_t since=millis();
    while (millis()-since<50) {
        if (sd_clock_hfclk_is_running(&ready)==NRF_SUCCESS && ready) return clockHeld=true;
        delay(1);
    }
    sd_clock_hfclk_release();
    return false;
}

void halt() {
    NRF_TIMER2->TASKS_STOP=1;
    if (NRF_PWM0->ENABLE && !NRF_PWM0->EVENTS_STOPPED) {
        NRF_PWM0->TASKS_STOP=1;
        uint32_t since=millis();
        while (!NRF_PWM0->EVENTS_STOPPED && millis()-since<5) delay(1);
    }
    NRF_PWM0->ENABLE=0;
    pin_idle();
    NRF_P0->OUTCLR=led_mask;
}

void finish(const char* result) {
    halt();
    if (clockHeld) { sd_clock_hfclk_release(); clockHeld=false; }
    mode=Mode::Idle;
    paused=false;
    require_button_release();
    if (!strncmp(result,"ERR",3)) { errorStart=millis(); errorFlashes=3; }
    reply(owner,result,job);
    owner=Source::Button;
}

void start_dma(uint32_t half) {
    configure_carrier();
    for (auto& seq:NRF_PWM0->SEQ) {
        seq.PTR=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(wave.words));
        seq.CNT=wave.size;
        seq.REFRESH=0;
        seq.ENDDELAY=0;
    }
    // The first loop contains only SEQ1 when an odd number of frames is requested.
    NRF_PWM0->LOOP=(wave.repeat+1)/2;
    NRF_PWM0->SHORTS=PWM_SHORTS_LOOPSDONE_STOP_Msk;
    NRF_PWM0->EVENTS_STOPPED=0;
    NRF_PWM0->ENABLE=PWM_ENABLE_ENABLE_Enabled;
    NRF_TIMER2->TASKS_CLEAR=1;
    NRF_TIMER2->EVENTS_COMPARE[0]=0;
    NRF_TIMER2->CC[0]=wave.size*wave.repeat*wake::period_us+100000;
    paused=false;
    blinkHalf=half;
    started=millis();
    NRF_P0->OUTSET=led_mask;
    __DMB();
    NRF_PWM0->TASKS_SEQSTART[wave.repeat&1]=1;
    NRF_TIMER2->TASKS_START=1;
}

void start_wake() {
    if (!wave.preset(tg1c_wake_slots,wake::frame_count)) return finish("ERR FRAME ");
    start_dma(mode==Mode::Scan ? 250 : 500);
}

void begin_job(Source s,Mode m,const char* name) {
    if (!clock_ready()) { reply(s,"ERR CLOCK"); require_button_release(); return; }
    mode=m; owner=s; job=name; click_pending=false; errorFlashes=0;
    if (s==Source::BLE && !linked()) return finish("CANCEL ");
    remaining=m==Mode::Scan ? 5 : 1;
    if (m==Mode::Ship) {
        if (!wave.preset(exit_ship_slots,30)) return finish("ERR FRAME ");
        start_dma(100);
    } else if (m==Mode::Custom || m==Mode::Burst) {
        start_dma(125);
    } else start_wake();
    reply(s,"OK ",job);
}

// Never sleep through a transmission. Accept STOP and STATUS during frames and gaps.
void tick() {
    bool pressed=new_button_press();
    const uint32_t now=millis();
    if (mode!=Mode::Idle) {
        if (pressed || (owner==Source::BLE && !linked())) return finish("CANCEL ");
        if (paused) {
            if (now-pauseStarted>=2000) start_wake();
        } else if (NRF_PWM0->EVENTS_STOPPED) {
            halt();
            if (mode==Mode::Ship) mode=Mode::Wake;
            else if (--remaining==0) return finish("DONE ");
            pauseStarted=now;
            paused=true;
        } else if (NRF_TIMER2->EVENTS_COMPARE[0]) {
            finish("ERR TIMEOUT ");
        } else if (((now-started)/blinkHalf)%2==0) NRF_P0->OUTSET=led_mask;
        else NRF_P0->OUTCLR=led_mask;
        return;
    }
    if (errorFlashes) {
        if (now-errorStart>=300*errorFlashes) errorFlashes=0;
        if (errorFlashes && (now-errorStart)%300<50) NRF_P0->OUTSET=led_mask;
        else NRF_P0->OUTCLR=led_mask;
    }
    if (pressed && click_pending && now-first_click<double_click_ms)
        begin_job(Source::Button,Mode::Ship,"EXIT_SHIP");
    else if (pressed && click_pending) begin_job(Source::Button,Mode::Wake,"WAKE");
    else if (click_pending && stable_pressed && candidate_pressed && now-first_click>=hold_ms)
        begin_job(Source::Button,Mode::Scan,"SCAN");
    else if (click_pending && !stable_pressed && now-first_click>=double_click_ms)
        begin_job(Source::Button,Mode::Wake,"WAKE");
    else if (pressed) { click_pending=true; first_click=now; }
}

void dispatch(Source s,const char* cmd) {
    if (!strcmp(cmd,"ID")) return reply(s,firmware_id);
    if (!strcmp(cmd,"CAPS")) return reply(s,"BURST WAKE BUTTON HOLD_SCAN EXIT_SHIP BATTERY_VCC SCAN RAW HEX BITS DATA STATUS STOP");
    if (!strcmp(cmd,"PIN") && s==Source::USB) return reply(s,radioReady?"PIN ":"ERR BLE",radioReady?pin:"");
    if (!strcmp(cmd,"STATUS")) {
        if (mode==Mode::Idle) return reply(s,"IDLE");
        return reply(s,paused?"PAUSE ":"BUSY ",job);
    }
    if (!strcmp(cmd,"STOP")) {
        if (mode!=Mode::Idle) finish("CANCEL ");
        require_button_release();
        return reply(s,"DONE STOP");
    }
    if (mode!=Mode::Idle || click_pending || button_pressed()) return reply(s,"ERR BUSY");
    if (!strcmp(cmd,"WAKE")) return begin_job(s,Mode::Wake,"WAKE");
    if (!strcmp(cmd,"EXIT_SHIP")) return begin_job(s,Mode::Ship,"EXIT_SHIP");
    if (!strcmp(cmd,"SCAN")) return begin_job(s,Mode::Scan,"SCAN");
    if (!strcmp(cmd,"BURST")) {
        wave.reset(1);
        if (!wave.append(true,burst_us) || !wave.valid()) return reply(s,"ERR FRAME");
        return begin_job(s,Mode::Burst,"BURST");
    }
    const char* body=lf::checked(cmd);
    if (!body) return reply(s,"ERR COMMAND");
    if (!wave.parse(body)) return reply(s,"ERR FRAME");
    const char* name=!strncmp(body,"RAW ",4)?"RAW":!strncmp(body,"BITS ",5)?"BITS":
                     !strncmp(body,"HEX ",4)?"HEX":"DATA";
    begin_job(s,Mode::Custom,name);
}

template<class Port>
void input(Port& port,lf::Line& line,Source s) {
    for (unsigned i=0;i<128 && port.available();++i) {
        int c=port.read();
        if (c<0) break;
        if (s==Source::BLE && bleOverflow) { bleOverflow=false; line.poison(); }
        if (line.feed(c,millis())) {
            if (line.bad) reply(s,"ERR LINE");
            else if (s!=Source::BLE || linked()) dispatch(s,line.data);
            line.reset();
        }
    }
}
}

void setup() {
    pin_idle();
    NRF_P0->OUTSET=1u<<13;
    NRF_P0->DIRSET=1u<<13;
    NRF_P0->OUTCLR=led_mask;
    NRF_P0->DIRSET=led_mask;
    NRF_P0->PIN_CNF[20]=GPIO_PIN_CNF_PULL_Pullup<<GPIO_PIN_CNF_PULL_Pos;
    configure_burst_timer();
    Serial.begin(115200);
    radioReady=start_ble();
    require_button_release();
}

void loop() {
    tick();
    if (Serial) input(Serial,usbLine,Source::USB);
    else usbLine.reset();
    if (radioReady) {
        if (bleReset || !linked()) {
            bleReset=false;
            bleOverflow=false;
            radio.flush();
            bleLine.reset();
        } else input(radio,bleLine,Source::BLE);
    }
    delay(1);
}
