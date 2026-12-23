// ===================================================================================
// Project:   ATtiny13A - Morse Code Training Card
// Version:   v1.0
// Year:      2026
// Author:    Valerian Tora
// Github:    https://github.com/valeriantora
// OSHWLab:   https://oshwlab.com/valerian.tora12
// License:   http://creativecommons.org/licenses/by-sa/4.0/
// ===================================================================================
//
// Description:
// A credit card sized visual Morse Code Training Card.
//
// Operating Modes:
// FREE mode (default)
// -------------------
// Short tap = circle pad, long tap = rectangle pad.
// The LED of the pad you land on lights, the route stays lit.
// A pause of 0.7 s confirms the letter (2 blinks).
//
// PRACTICE mode  (hold the button more than 2.0 s; START LED blinks 3x)
// ------------------------------------------------------
// The card picks a letter and blinks its pad. Tap its code.
// Right: 3 blinks + beeps, then a new letter.
// Wrong: long beeps + all LEDs flash, same letter again.
// Hold more than 2.0 s again to return to FREE mode (START LED blinks 1x).
//
// SLEEP
// -----
// 60 seconds without a press = LEDs off, chip in power down.
// Press the button to wake it (that press is not counted as a symbol).
//
// Wiring:
// -------
//                  +-\/-+
//            PB5  1|°   |8  Vcc
//  CLK ----  PB3  2|    |7  PB2  ---- SER
//  LAT ----  PB4  3|    |6  PB1  ---- GATE
//            GND  4|    |5  PB0  ---- BUTTON
//                  +----+
//
// Compilation Settings:
// ---------------------
// Controller:  ATtiny13A
// Core:        MicroCore (https://github.com/MCUdude/MicroCore)
// Clockspeed:  1.2 MHz internal
// BOD:         BOD 2.7V
//
// Fuse settings: -U lfuse:w:0x2a:m -U hfuse:w:0xfb:m

// Libraries
#include <avr/io.h>             // for gpio
#include <avr/interrupt.h>      // for interrupts
#include <avr/sleep.h>          // for sleep modes
#include <util/delay.h>         // for delays

// Tuning (units of 10 ms)
#define PRESS_MIN    22         // press more than 220 ms = long
#define LONG_HOLD    200        // press more than 2.0 s = switch mode
#define LETTER_GAP   70         // 700 ms pause = letter finished
#define DEBOUNCE     2          // ignore presses less than 20 ms
#define IDLE_SLEEP   6000U      // 60 seconds without a press = sleep
#define SHOW_PATH    1          // 1 = keep tapped route lit, 0 = current pad only
#define BUZ_HZ       2700UL     // MLT-8530 buzzer resonant frequency

#define BTN PB0                 // connected to button
#define BUZ PB1                 // connected to gate of buzzer transistor
#define SER PB2                 // connected to serial pin of first shift register
#define CLK PB3                 // connected to all clock pins of shift register
#define LAT PB4                 // connected to all latch pins of shift register

#define START_LED  2UL                                          // binary 10 = bit 1 set (UL = 32-bit number), bit 1 is the START LED
#define NO_LETTER  ((1UL<<19)|(1UL<<21)|(1UL<<30)|(1UL<<31))    // bits 19, 21, 30, 31 = tree spots with no letter
#define VALID      (0xFFFFFFFCUL & ~NO_LETTER)

static uint8_t  mode, node = 1, pressTicks, gapTicks, target, rnd = 1, blinkTicks;
static uint16_t idleTicks;
static uint32_t path = START_LED;

EMPTY_INTERRUPT(PCINT0_vect);                                   // only wakes the CPU

static void leds(uint32_t v) {
  for (uint8_t i = 0; i < 32; i++) {
    if (v & 0x80000000UL) PORTB |=  _BV(SER);
    else                  PORTB &= ~_BV(SER);
    PORTB |=  _BV(CLK);
    PORTB &= ~_BV(CLK);
    v <<= 1;
  }
  PORTB |=  _BV(LAT);
  PORTB &= ~_BV(LAT);
}

static uint32_t maskOf(uint8_t n) __attribute__((noinline));
static uint32_t maskOf(uint8_t n) {
  uint32_t b = 1;
  while (n--) b <<= 1;
  return b;
}
static uint8_t  isLetter(uint8_t n) {
  return (maskOf(n) & VALID) != 0;
}

// Timer0 CTC, toggling OC0B (PB1) every compare match => square wave at BUZ_HZ
#if (F_CPU / (2UL * BUZ_HZ)) <= 256
#define BUZ_PRESCALE _BV(CS00)                              // clk/1
#define BUZ_TOP      (F_CPU / (2UL * BUZ_HZ) - 1)
#else
#define BUZ_PRESCALE _BV(CS01)                              // clk/8
#define BUZ_TOP      (F_CPU / (16UL * BUZ_HZ) - 1)
#endif

// Timer0 runs all the time (set in setup); connecting/disconnecting OC0B
// from the pin turns the tone on/off. When disconnected the pin sits low.
static void buzz(uint8_t on) {
  TCCR0A = on ? (_BV(COM0B0) | _BV(WGM01)) : _BV(WGM01);
}

// path LEDs, plus the blinking target in practice mode
static void show() {
  uint32_t v = path;
  if (mode && (blinkTicks & 32)) v |= maskOf(target);
  leds(v);
}

static void resetWalk() {
  node = 1; path = START_LED; show();
}

static void confirmBlink(uint8_t n, uint8_t beep) {
  for (uint8_t i = 0; i < n; i++) {
    if (beep) buzz(1);
    leds(maskOf(node)); _delay_ms(80);
    buzz(0);
    leds(0);            _delay_ms(80);
  }
}

static void errorSignal() {
  buzz(1); leds(~0UL); _delay_ms(300);
  buzz(0); leds(0);    _delay_ms(150);
}

static void pickTarget() {
  uint8_t n;
  do {
    rnd = rnd * 73 + 41 + blinkTicks;   // blinkTicks = tick counter, so timing seeds it
    n = (rnd >> 3) & 31;
  } while (n < 2 || !isLetter(n) || n == target);
  target = n;
}

static void toggleMode() {
  mode ^= 1;
  for (uint8_t i = 0; i < (mode ? 3 : 1); i++) {
    leds(START_LED); _delay_ms(100);
    leds(0);         _delay_ms(100);
  }
  if (mode) pickTarget();
  resetWalk();
}

static void sleepNow() {
  leds(0); buzz(0);
  GIFR   = _BV(PCIF);                                   // drop stale flag
  PCMSK |= _BV(PCINT0);
  GIMSK |= _BV(PCIE);
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();
  sleep_bod_disable();
  sei();
  sleep_cpu();                                          // sleeping
  sleep_disable();
  cli();
  GIMSK &= ~_BV(PCIE);
  while (!(PINB & _BV(BTN))) _delay_ms(10);             // wake press is not a symbol
  idleTicks = 0; pressTicks = 0; gapTicks = 0;
  resetWalk();
}

void setup() {
  PORTB = _BV(BTN);                                     // pull-up on button
  DDRB  = _BV(BUZ) | _BV(SER) | _BV(CLK) | _BV(LAT);
  ADCSRA = 0;                                           // ADC off (saves power)
  ACSR   = _BV(ACD);                                    // analog comparator off
  OCR0A  = BUZ_TOP;                                     // 2.7 kHz tone generator, CTC mode
  TCCR0B = BUZ_PRESCALE;
  buzz(0);
  resetWalk();
}

void loop() {
  _delay_ms(10);
  blinkTicks++;

  if (!(PINB & _BV(BTN))) {                             // button held
    idleTicks = 0; gapTicks = 0;
    if (pressTicks < 255) pressTicks++;
    if (pressTicks == LONG_HOLD)     {
      buzz(0);
      toggleMode();
    }
    else if (pressTicks < LONG_HOLD) buzz(1);
    return;
  }

  buzz(0);                                                    // button released
  if (pressTicks >= DEBOUNCE && pressTicks < LONG_HOLD) {
    node = (node << 1) | (pressTicks >= PRESS_MIN);           // short = 0, long = 1
    if (node >= 32) {
      errorSignal(); resetWalk();
    } else {
      uint32_t b = maskOf(node);
      path = SHOW_PATH ? (path | b) : b;
      show();
    }
  }
  pressTicks = 0;

  if (gapTicks < 255) gapTicks++;
  if (node > 1 && gapTicks == LETTER_GAP) {                   // letter finished
    if (mode) {
      if (node == target) {
        confirmBlink(3, 1);
        pickTarget();
      }
      else                {
        errorSignal();
      }
    } else if (isLetter(node)) {
      confirmBlink(2, 0);
    } else {
      errorSignal();
    }
    resetWalk();
  }

  if (mode && (blinkTicks & 31) == 0) show();                 // blink the target

  if (++idleTicks >= IDLE_SLEEP) sleepNow();
}
