#include "haptic.h"

#if HAS_HAPTIC
#include <Arduino.h>
#include <Preferences.h>
#include <driver/gpio.h>
#include <driver/gptimer.h>
#include <esp_cpu.h>
#include <esp_rom_sys.h>
#include <esp_timer.h>
#include <freertos/semphr.h>
#include <hal/systimer_ll.h>
#include <soc/soc_caps.h>

// Motor driving and the system-timer guard follow Waveshare's haptic_service.c
// for this board (examples/factory/components/app_services, Apache-2.0).

static const uint16_t kMaxOnMs = 500;  // the motor is only rated for short pulses
static const size_t kMaxSteps = 16;
// The motor keeps spinning down, and disturbing the board, for a moment after it is cut
static const uint32_t kGuardTailMs = 200;
static const uint32_t kGuardPeriodUs = 500;
static const uint32_t kSystimerTicksPerUs = 16;  // 40 MHz XTAL through the fixed 2.5 divider

// A click is a kick, then braking stops the motor before it hums. It needs about
// 30 ms to spin up, so a stronger click mostly means a longer kick.
static const uint16_t kKnobClick[HAPTIC_LEVELS][2] = { {0, 0}, {22, 12}, {35, 15}, {50, 18} };
// Share of each on-time per level: below ~25 ms the motor does not start at all
static const uint8_t kLevelPercent[HAPTIC_LEVELS] = { 0, 60, 80, 100 };
static const uint16_t kMinOnMs = 25;

static esp_timer_handle_t timer_ = nullptr;
static portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
static uint16_t pattern_[kMaxSteps];
static size_t count_ = 0;
static size_t step_ = 0;
static bool tick_ = false;  // the pattern is a knob tick, which another tick may not cut
static uint8_t level_ = 2;

// A spinning motor disturbs this board enough that both SYSTIMER counters now and
// then jump back by seconds. The FreeRTOS tick then waits for an alarm seconds
// away and the interrupt watchdog resets the chip. While the motor runs, a
// GPTimer checks every 500 us that the counters only move forward and puts one
// that went back where it belongs (Waveshare's measurement and fix).
static gptimer_handle_t guard_ = nullptr;
static SemaphoreHandle_t guardMutex_ = nullptr;
static bool guardRunning_ = false;
static uint64_t guardLast_[SOC_SYSTIMER_COUNTER_NUM];
static uint32_t guardLastCycles_ = 0;
static uint32_t cpuCyclesPerUs_ = 1;
static volatile uint32_t guardRepairs_ = 0;

static uint64_t IRAM_ATTR systimerRead(uint32_t unit) {
  systimer_ll_counter_snapshot(&SYSTIMER, unit);
  while (!systimer_ll_is_counter_value_valid(&SYSTIMER, unit)) {
  }
  // LO, HI, then LO again: another reader may take a new snapshot in between
  uint32_t lo, hi;
  uint32_t loStart = systimer_ll_get_counter_value_low(&SYSTIMER, unit);
  do {
    lo = loStart;
    hi = systimer_ll_get_counter_value_high(&SYSTIMER, unit);
    loStart = systimer_ll_get_counter_value_low(&SYSTIMER, unit);
  } while (loStart != lo);
  return ((uint64_t)hi << 32) | lo;
}

static bool IRAM_ATTR guardCb(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *) {
  // The CPU cycle counter runs from the CPU PLL and keeps the true elapsed time
  const uint32_t cycles = esp_cpu_get_cycle_count();
  const uint64_t elapsed = (uint64_t)(cycles - guardLastCycles_) * kSystimerTicksPerUs / cpuCyclesPerUs_;
  guardLastCycles_ = cycles;
  for (uint32_t unit = 0; unit < SOC_SYSTIMER_COUNTER_NUM; unit++) {
    uint64_t value = systimerRead(unit);
    if (value < guardLast_[unit]) {
      // A missed alarm fires as soon as the counter passes it again
      value = guardLast_[unit] + elapsed;
      systimer_ll_set_counter_value(&SYSTIMER, unit, value);
      systimer_ll_apply_counter_value(&SYSTIMER, unit);
      guardRepairs_ = guardRepairs_ + 1;
    }
    guardLast_[unit] = value;
  }
  return false;
}

static void guardStart() {
  if (!guard_) return;
  xSemaphoreTake(guardMutex_, portMAX_DELAY);
  if (!guardRunning_) {
    guardLastCycles_ = esp_cpu_get_cycle_count();
    for (uint32_t unit = 0; unit < SOC_SYSTIMER_COUNTER_NUM; unit++) guardLast_[unit] = systimerRead(unit);
    guardRunning_ = gptimer_start(guard_) == ESP_OK;
  }
  xSemaphoreGive(guardMutex_);
}

static void guardStop() {
  if (!guard_) return;
  xSemaphoreTake(guardMutex_, portMAX_DELAY);
  if (guardRunning_) {
    gptimer_stop(guard_);
    guardRunning_ = false;
  }
  const uint32_t repairs = guardRepairs_;
  guardRepairs_ = 0;
  xSemaphoreGive(guardMutex_);
  if (repairs) Serial.printf("haptic: system timer put back %lu time(s) while vibrating\n", (unsigned long)repairs);
}

static bool guardInit() {
  cpuCyclesPerUs_ = esp_rom_get_cpu_ticks_per_us();
  guardMutex_ = xSemaphoreCreateMutex();
  if (!guardMutex_) return false;
  gptimer_config_t cfg = {};
  cfg.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  cfg.direction = GPTIMER_COUNT_UP;
  cfg.resolution_hz = 1000 * 1000;
  if (gptimer_new_timer(&cfg, &guard_) != ESP_OK) {
    guard_ = nullptr;
    return false;
  }
  gptimer_alarm_config_t alarm = {};
  alarm.alarm_count = kGuardPeriodUs;
  alarm.flags.auto_reload_on_alarm = true;
  gptimer_event_callbacks_t cbs = {};
  cbs.on_alarm = guardCb;
  esp_err_t err = gptimer_set_alarm_action(guard_, &alarm);
  if (err == ESP_OK) err = gptimer_register_event_callbacks(guard_, &cbs, nullptr);
  if (err == ESP_OK) err = gptimer_enable(guard_);
  if (err != ESP_OK) {
    gptimer_del_timer(guard_);
    guard_ = nullptr;
    return false;
  }
  return true;
}

// IN1 high with IN2 low spins the motor; both low lets it coast
static void motorSet(bool on) {
  gpio_set_level((gpio_num_t)HAPTIC_IN2_PIN, 0);
  gpio_set_level((gpio_num_t)HAPTIC_IN1_PIN, on ? 1 : 0);
}

// Both high shorts the motor through the low sides of the DRV8837, which stops it quickly
static void motorBrake() {
  gpio_set_level((gpio_num_t)HAPTIC_IN1_PIN, 1);
  gpio_set_level((gpio_num_t)HAPTIC_IN2_PIN, 1);
}

// Even steps are on times, odd steps are braked pauses; then the motor is cut
// and the guard keeps running for the spin-down tail.
static void stepCb(void *) {
  taskENTER_CRITICAL(&lock_);
  const size_t step = step_++;
  const size_t count = count_;
  const uint16_t duration = step < count ? pattern_[step] : 0;
  taskEXIT_CRITICAL(&lock_);

  if (step < count) {
    if ((step % 2) == 0) motorSet(true);
    else motorBrake();
    esp_timer_start_once(timer_, (uint64_t)duration * 1000);
  } else if (step == count) {
    motorSet(false);
    esp_timer_start_once(timer_, (uint64_t)kGuardTailMs * 1000);
  } else {
    guardStop();
  }
}

static void startPattern(const uint16_t *ms, size_t count, bool tick) {
  if (!timer_ || count == 0) return;
  if (count > kMaxSteps) count = kMaxSteps;
  esp_timer_stop(timer_);
  taskENTER_CRITICAL(&lock_);
  for (size_t i = 0; i < count; i++) pattern_[i] = ((i % 2) == 0 && ms[i] > kMaxOnMs) ? kMaxOnMs : ms[i];
  count_ = count;
  step_ = 0;
  tick_ = tick;
  taskEXIT_CRITICAL(&lock_);
  guardStart();
  stepCb(nullptr);
}

static bool playing() {
  taskENTER_CRITICAL(&lock_);
  // a pattern is still running until its last step has ended
  const bool running = count_ > 0 && step_ <= count_;
  taskEXIT_CRITICAL(&lock_);
  return running;
}

// Scales the on-times of a pattern to the level and plays it
static void playScaled(const uint16_t *ms, size_t count) {
  uint16_t scaled[kMaxSteps];
  if (count > kMaxSteps) count = kMaxSteps;
  for (size_t i = 0; i < count; i++) {
    if (i % 2) {
      scaled[i] = ms[i];
    } else {
      uint32_t on = (uint32_t)ms[i] * kLevelPercent[level_] / 100;
      scaled[i] = on < kMinOnMs ? kMinOnMs : on;
    }
  }
  startPattern(scaled, count, false);
}

void hapticBegin() {
  if (timer_) return;
  gpio_reset_pin((gpio_num_t)HAPTIC_IN1_PIN);
  gpio_reset_pin((gpio_num_t)HAPTIC_IN2_PIN);
  gpio_set_direction((gpio_num_t)HAPTIC_IN1_PIN, GPIO_MODE_OUTPUT);
  gpio_set_direction((gpio_num_t)HAPTIC_IN2_PIN, GPIO_MODE_OUTPUT);
  motorSet(false);

  Preferences p;
  p.begin("tamapoke", true);
  level_ = p.getUChar("vib", 2);
  p.end();
  if (level_ >= HAPTIC_LEVELS) level_ = 2;

  if (!guardInit()) Serial.println("haptic: system timer guard unavailable; vibration may reset the board");
  esp_timer_create_args_t args = {};
  args.callback = stepCb;
  args.name = "haptic";
  if (esp_timer_create(&args, &timer_) != ESP_OK) {
    timer_ = nullptr;
    Serial.println("haptic: timer unavailable, no vibration");
    return;
  }
  Serial.printf("haptic: motor on GPIO%d/GPIO%d, level %u\n", HAPTIC_IN1_PIN, HAPTIC_IN2_PIN, level_);
}

// The steps and the guard run on esp_timer, which a light sleep would hold up
// with the motor on and the guard stopped
bool hapticBusy() { return timer_ && esp_timer_is_active(timer_); }

void hapticPlay(HapticFx fx) {
  if (!timer_ || level_ == 0) return;
  switch (fx) {
    case HFX_TICK:
      // turning fast, detents come quicker than clicks: skipping some keeps
      // them apart instead of one long buzz, and a tick never cuts an effect
      if (!playing()) startPattern(kKnobClick[level_], 2, true);
      return;
    case HFX_TAP: {
      static const uint16_t p[] = { 30 };
      playScaled(p, 1);
      return;
    }
    case HFX_HEART: {
      static const uint16_t p[] = { 45, 110, 70 };  // lub-dub
      playScaled(p, 3);
      return;
    }
    case HFX_EGG_CRACK: {
      static const uint16_t p[] = { 40 };
      playScaled(p, 1);
      return;
    }
    case HFX_HATCH: {
      static const uint16_t p[] = { 90, 70, 90, 70, 220 };
      playScaled(p, 5);
      return;
    }
    case HFX_ALERT_HUNGRY: {
      static const uint16_t p[] = { 150, 120, 150 };
      playScaled(p, 3);
      return;
    }
    case HFX_ALERT_EVOLVE: {
      static const uint16_t p[] = { 70, 70, 70, 70, 250 };
      playScaled(p, 5);
      return;
    }
    case HFX_ALERT_RUNAWAY: {
      static const uint16_t p[] = { 350, 200, 350 };
      playScaled(p, 3);
      return;
    }
  }
}

void hapticPulse(uint16_t onMs) {
  if (!timer_ || level_ == 0) return;
  playScaled(&onMs, 1);
}

uint8_t hapticLevel() { return level_; }

void hapticSetLevel(uint8_t level) {
  if (level >= HAPTIC_LEVELS || level == level_) return;
  level_ = level;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("vib", level_);
  p.end();
}
#endif
