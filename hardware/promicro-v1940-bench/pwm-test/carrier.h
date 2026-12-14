#pragma once

#include <stdint.h>
#include "nrf.h"

enum {
    pwm_pin = 17,
    carrier_ticks = 128,
    high_ticks = 64,
};

#ifdef PWM_INVERTING_STAGE
enum { idle_high = 1, falling_edge = 0 };
#else
enum { idle_high = 0, falling_edge = 1 };
#endif

enum { burst_us = 100000 };

// PWM EasyDMA needs an aligned source in RAM.
static uint16_t compare_word __attribute__((aligned(4)));

static void pin_idle(void)
{
    if (idle_high) {
        NRF_P0->OUTSET = 1u << pwm_pin;
    } else {
        NRF_P0->OUTCLR = 1u << pwm_pin;
    }
    NRF_P0->PIN_CNF[pwm_pin] =
        (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos) |
        (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos);
}

static void start_carrier_clock(void)
{
    NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
    NRF_CLOCK->TASKS_HFCLKSTART = 1;
    while (!NRF_CLOCK->EVENTS_HFCLKSTARTED &&
           !(NRF_CLOCK->HFCLKSTAT & CLOCK_HFCLKSTAT_SRC_Msk)) {
    }
}

static void configure_burst_timer(void)
{
    NRF_TIMER2->TASKS_STOP = 1;
    NRF_TIMER2->MODE = TIMER_MODE_MODE_Timer;
    NRF_TIMER2->BITMODE = TIMER_BITMODE_BITMODE_32Bit;
    NRF_TIMER2->PRESCALER = 4;
    NRF_TIMER2->SHORTS = TIMER_SHORTS_COMPARE0_STOP_Msk;
}

static void wait_us(uint32_t duration)
{
    NRF_TIMER2->TASKS_CLEAR = 1;
    NRF_TIMER2->EVENTS_COMPARE[0] = 0;
    NRF_TIMER2->CC[0] = duration;
    NRF_TIMER2->TASKS_START = 1;
    while (!NRF_TIMER2->EVENTS_COMPARE[0]) {
    }
}

static void configure_carrier(void)
{
    NRF_PWM0->ENABLE = 0;
    NRF_PWM0->PSEL.OUT[0] = pwm_pin;
    for (unsigned i = 1; i < 4; ++i) {
        NRF_PWM0->PSEL.OUT[i] = PWM_PSEL_OUT_CONNECT_Msk;
    }
    NRF_PWM0->MODE = PWM_MODE_UPDOWN_Up;
    NRF_PWM0->PRESCALER = PWM_PRESCALER_PRESCALER_DIV_1;
    NRF_PWM0->COUNTERTOP = carrier_ticks;
    NRF_PWM0->DECODER = PWM_DECODER_LOAD_Common;
}

static void start_carrier(void)
{
    configure_carrier();
    NRF_PWM0->LOOP = 1;
    NRF_PWM0->SHORTS = PWM_SHORTS_LOOPSDONE_SEQSTART1_Msk;
    // Start each period high at the load, accounting for external inversion.
    compare_word = (falling_edge << 15) | high_ticks;
    NRF_PWM0->SEQ[1].PTR = (uint32_t)(uintptr_t)&compare_word;
    NRF_PWM0->SEQ[1].CNT = 1;
    NRF_PWM0->SEQ[1].REFRESH = 0;
    NRF_PWM0->SEQ[1].ENDDELAY = 0;
    NRF_PWM0->ENABLE = PWM_ENABLE_ENABLE_Enabled;
    __DMB();
    NRF_PWM0->TASKS_SEQSTART[1] = 1;
}

static void stop_carrier(void)
{
    NRF_PWM0->EVENTS_STOPPED = 0;
    NRF_PWM0->TASKS_STOP = 1;
    while (!NRF_PWM0->EVENTS_STOPPED) {
    }
    NRF_PWM0->ENABLE = 0;
    pin_idle();
}
