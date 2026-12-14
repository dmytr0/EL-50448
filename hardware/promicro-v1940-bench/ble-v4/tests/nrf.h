#pragma once

#include <cstdint>
struct Gpio { uint32_t IN,OUTSET,OUTCLR,DIRSET,PIN_CNF[32]; } gpio{};
struct Clock { uint32_t EVENTS_HFCLKSTARTED,TASKS_HFCLKSTART,HFCLKSTAT; } clock_regs{1,0,1};
struct Timer { uint32_t TASKS_STOP,MODE,BITMODE,PRESCALER,SHORTS,TASKS_CLEAR,EVENTS_COMPARE[4],CC[4],TASKS_START; } timer{};
struct Pwm {
    struct { uint32_t OUT[4]; } PSEL;
    uint32_t TASKS_STOP,EVENTS_STOPPED,ENABLE,MODE,PRESCALER,COUNTERTOP,DECODER,LOOP,SHORTS,TASKS_SEQSTART[2];
    struct { uint32_t PTR,CNT,REFRESH,ENDDELAY; } SEQ[2];
} pwm{};
auto NRF_P0 = &gpio;
auto NRF_CLOCK = &clock_regs;
auto NRF_TIMER2 = &timer;
auto NRF_PWM0 = &pwm;
inline void __DMB() {}

#define PWM_SEQ_CNT_CNT_Msk 32767
#define PWM_ENABLE_ENABLE_Enabled 1
#define PWM_SHORTS_LOOPSDONE_STOP_Msk 1
#define PWM_SHORTS_LOOPSDONE_SEQSTART1_Msk 2
#define PWM_MODE_UPDOWN_Up 0
#define PWM_PSEL_OUT_CONNECT_Msk 1
#define PWM_PRESCALER_PRESCALER_DIV_1 0
#define PWM_DECODER_LOAD_Common 0
#define GPIO_PIN_CNF_DIR_Output 1
#define GPIO_PIN_CNF_DIR_Pos 0
#define GPIO_PIN_CNF_INPUT_Disconnect 1
#define GPIO_PIN_CNF_INPUT_Pos 1
#define GPIO_PIN_CNF_PULL_Pullup 3
#define GPIO_PIN_CNF_PULL_Pos 2
#define TIMER_MODE_MODE_Timer 0
#define TIMER_BITMODE_BITMODE_32Bit 3
#define TIMER_SHORTS_COMPARE0_STOP_Msk 1
#define CLOCK_HFCLKSTAT_SRC_Msk 1
