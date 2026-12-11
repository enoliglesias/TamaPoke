#include "knob.h"

#if HAS_KNOB
#include <Arduino.h>
#include "haptic.h"

// Decoding follows Waveshare's knob_service.c for this board
// (examples/factory/components/app_services, Apache-2.0). Measured there: a
// detent holds its switch closed for 5 ms or more and detents are at least
// 12 ms apart, while contact bounce and the brief touch of the opposite switch
// when a detent releases last well under 1 ms. A level that holds for 2 ms is real.
static const uint32_t kSettleUs = 2000;

struct KnobPin {
  uint8_t gpio;
  int8_t step;
  volatile uint32_t lastEdgeUs;
  volatile bool settling;
  bool pressed;  // confirmed state, owned by the knob task
};

static KnobPin pins_[2] = {
  { KNOB_CW_PIN, +1, 0, false, false },
  { KNOB_CCW_PIN, -1, 0, false, false },
};
static TaskHandle_t task_ = nullptr;
static portMUX_TYPE pinLock_ = portMUX_INITIALIZER_UNLOCKED;
static portMUX_TYPE stepLock_ = portMUX_INITIALIZER_UNLOCKED;
static int pending_ = 0;
static volatile bool ticks_ = false;
static volatile uint32_t lastEdgeMs_ = 0;

// Every edge only restarts the settle time; the task decides once the level holds
static void IRAM_ATTR knobIsr(void *arg) {
  KnobPin *pin = static_cast<KnobPin *>(arg);
  portENTER_CRITICAL_ISR(&pinLock_);
  pin->lastEdgeUs = (uint32_t)esp_timer_get_time();
  pin->settling = true;
  portEXIT_CRITICAL_ISR(&pinLock_);
  lastEdgeMs_ = (uint32_t)(esp_timer_get_time() / 1000);  // what millis() reads
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(task_, &woken);
  portYIELD_FROM_ISR(woken);
}

// Confirms pins whose level held for the settle time; returns the ticks to wait
static TickType_t confirmPins(int &steps) {
  uint32_t waitUs = UINT32_MAX;
  for (KnobPin &pin : pins_) {
    portENTER_CRITICAL(&pinLock_);
    const bool settling = pin.settling;
    const uint32_t heldUs = (uint32_t)esp_timer_get_time() - pin.lastEdgeUs;
    const bool ready = settling && heldUs >= kSettleUs;
    bool pressed = false;
    if (ready) {
      pin.settling = false;
      pressed = digitalRead(pin.gpio) == LOW;
    }
    portEXIT_CRITICAL(&pinLock_);

    if (settling && !ready) {
      uint32_t left = kSettleUs - heldUs;
      if (left < waitUs) waitUs = left;
      continue;
    }
    if (!ready) continue;
    // a detent pulls its switch low; it counts once, when it is first held down
    if (pressed && !pin.pressed) steps += pin.step;
    pin.pressed = pressed;
  }
  if (waitUs == UINT32_MAX) return portMAX_DELAY;
  TickType_t t = pdMS_TO_TICKS((waitUs + 999) / 1000);
  return t > 0 ? t : 1;
}

static void knobTask(void *) {
  TickType_t wait = portMAX_DELAY;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, wait);
    int steps = 0;
    wait = confirmPins(steps);
    if (steps) {
      if (ticks_) hapticPlay(HFX_TICK);
      portENTER_CRITICAL(&stepLock_);
      pending_ += steps;
      portEXIT_CRITICAL(&stepLock_);
    }
  }
}

void knobBegin() {
  if (task_) return;
  for (KnobPin &pin : pins_) {
    pinMode(pin.gpio, INPUT_PULLUP);
    pin.pressed = digitalRead(pin.gpio) == LOW;
  }
  if (xTaskCreate(knobTask, "knob", 3072, nullptr, 4, &task_) != pdPASS) {
    task_ = nullptr;
    Serial.println("knob: task unavailable, knob disabled");
    return;
  }
  for (KnobPin &pin : pins_) attachInterruptArg(digitalPinToInterrupt(pin.gpio), knobIsr, &pin, CHANGE);
  Serial.printf("knob: GPIO%d clockwise, GPIO%d counter-clockwise\n", KNOB_CW_PIN, KNOB_CCW_PIN);
}

int knobTakeSteps() {
  portENTER_CRITICAL(&stepLock_);
  int s = pending_;
  pending_ = 0;
  portEXIT_CRITICAL(&stepLock_);
  return s;
}

void knobSetTicks(bool on) { ticks_ = on; }

uint32_t knobLastMoveMs() { return lastEdgeMs_; }
#endif
