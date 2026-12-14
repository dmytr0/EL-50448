#pragma once
constexpr int ERROR_NONE=0, NRF_SUCCESS=0, SECMODE_ENC_WITH_MITM=3;
constexpr int BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE=1;
struct BLEUart:PortMock {
    BLEUart(int){}
    size_t write(const uint8_t* buf,size_t size) {
        PortMock::write(buf,size>23 ? 23 : size);
        return size;
    }
    int begin(){return 0;}
    bool notifyEnabled(){return true;}
    void setPermission(int,int){}
    void setRxCallback(void*,bool){}
    void setRxOverflowCallback(void(*)(uint16_t,uint16_t)){}
};
struct {
    void autoConnLed(bool){}
    bool begin(int,int){return true;}
    void setName(const char*){}
    bool connected(){return true;}
    struct {bool setPIN(const char*){return true;}} Security;
    struct {void setDisconnectCallback(void(*)(uint16_t,uint8_t)) {}} Periph;
    struct {void addName(){}} ScanResponse;
    struct {
        void addFlags(int){}
        void addService(BLEUart&){}
        void restartOnDisconnect(bool){}
        void setInterval(int,int){}
        void setFastTimeout(int){}
        bool start(int){return true;}
    } Advertising;
} Bluefruit;
inline int sd_rand_application_vector_get(uint8_t* p,int){*p=123;return 0;}
inline int sd_clock_hfclk_request(){return 0;}
inline int sd_clock_hfclk_is_running(uint32_t* state){*state=1;return 0;}
inline int sd_clock_hfclk_release(){return 0;}
