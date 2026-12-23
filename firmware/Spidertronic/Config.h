#pragma once
#include <WiFi.h>

// Confirmed I2C pins on ESP32-C3 SuperMini
constexpr int SDA_PIN = 4, SCL_PIN = 5;
constexpr uint8_t PCA_ADDR = 0x40, OLED_ADDR = 0x3C;

// 1 = SH1106 (confirmed 1.3" OLED); 2 = SSD1306; 0 = no display
#define SPIDERTRONIC_OLED 1

// PCA9685 OE pin (-1 = tied/floating enabled on module)
constexpr int OE_PIN = -1;

// Wi-Fi Access Point & ESP32-C3 SuperMini RF power fix
constexpr char AP_NAME[] = "Spidertronic";
constexpr char AP_PASSWORD[] = "change-me-now"; // Set your own, 8 characters or more
constexpr wifi_power_t WIFI_TX_POWER = WIFI_POWER_8_5dBm;

// Calibrated MG90S pulse bounds (matches 550–2450 us calibration + subtrim margin)
constexpr int PULSE_MIN = 500, PULSE_MAX = 2500, PULSE_CENTER = 1500;
constexpr int PULSE_STEP = 10;

// Safety watchdog & motion smoothing
constexpr unsigned long LINK_TIMEOUT = 5000, ARM_INTERVAL = 180;
constexpr unsigned long DEG_PER_SEC = 100, TICK_MS = 20;
// Separate peak-speed profiles; entry/exit stand transitions use the conservative base profile.
constexpr unsigned long GAIT_DEG_PER_SEC = 215, GAIT_MIN_RAMP_MS = 95;
constexpr unsigned long GAIT_WAIT_PERCENT = 46;
constexpr unsigned long ANIM_DEG_PER_SEC = 175, ANIM_MIN_RAMP_MS = 120;
constexpr unsigned long ANIM_WAIT_PERCENT = 60;
// Integrated smooth velocity ramps (one third acceleration, one third cruise,
// one third deceleration). Peak speed = 1.5 x average speed.
constexpr float EASE_PEAK_FACTOR = 1.5f;
// PCA MODE1 diagnostics run only while held/calibrating; active PWM writes are checked directly.
constexpr unsigned long PCA_CHECK_MS = 500, I2C_CLOCK = 100000;
constexpr unsigned long FRAME_MAX_ADVANCE_MS = 25;
constexpr unsigned long DANCE_ENTRY_DEG_PER_SEC = 120;
constexpr unsigned long OLED_DWELL_MIN_MS = 160;

