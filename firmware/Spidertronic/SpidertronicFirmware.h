#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_PWMServoDriver.h>
#include <math.h>
#include "Config.h"
#include "Motions.h"
#include "WebUI.h"

#if SPIDERTRONIC_OLED == 1
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
Adafruit_SH1106G oled(128, 64, &Wire, -1, I2C_CLOCK, I2C_CLOCK);
#elif SPIDERTRONIC_OLED == 2
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 oled(128, 64, &Wire, -1, I2C_CLOCK, I2C_CLOCK);
#endif

namespace Spidertronic {
const char* names[] = {"R1", "R2", "L1", "L2", "R4", "R3", "L3", "L4"};

struct Cal { int16_t p0, p90, p180; uint8_t verified; };
struct Store { uint32_t magic; Cal c[8]; };
constexpr uint32_t MAGIC = 0x53430101;

// Pre-loaded confirmed mechanical calibration (550-2450 us scale + measured subtrims)
constexpr Cal DEFAULT_CAL[8] = {
  {613, 1563, 2500, 1}, // CH0 R1 (+6 deg -> Rest = 96 deg)
  {500, 1426, 2376, 1}, // CH1 R2 (-7 deg -> Rest = 83 deg)
  {613, 1563, 2500, 1}, // CH2 L1 (+6 deg -> Rest = 96 deg)
  {500, 1437, 2387, 1}, // CH3 L2 (-6 deg -> Rest = 84 deg)
  {550, 1500, 2450, 1}, // CH4 R4 (0 deg  -> Rest = 90 deg, Stand = 0 deg)
  {550, 1500, 2450, 1}, // CH5 R3 (0 deg  -> Rest = 90 deg, Stand = 180 deg)
  {550, 1500, 2450, 1}, // CH6 L3 (0 deg  -> Rest = 90 deg, Stand = 0 deg)
  {550, 1500, 2450, 1}  // CH7 L4 (0 deg  -> Rest = 90 deg, Stand = 180 deg)
};

Store cfg{};
Preferences prefs;
Adafruit_PWMServoDriver pwm(PCA_ADDR, Wire);
WebServer server(80);
Motion::Plan plan;

enum Mode { OFF, CALIBRATING, ARMING, HOLD, MOVING, FAULT };
Mode mode = OFF;

enum FaultCode : uint8_t {
  FAULT_NONE = 0,
  FAULT_PCA_INIT,
  FAULT_PCA_MODE_READ,
  FAULT_PWM_WRITE,
  FAULT_OUTPUT_DISABLE,
  FAULT_INVALID_CAL,
  FAULT_INVALID_ANGLE,
  FAULT_INVALID_PULSE,
  FAULT_PCA_NOT_READY,
  FAULT_PLAN_BUILD,
  FAULT_PCA_CONFIG
};

bool pcaOK = false, oledOK = false, storageOK = false, standVerified = false;
bool continuousGait = false, stopAfterCycle = false, faultLatched = false, recoveryFailed = false;
bool outputDisableFailed = false;
int selected = -1, pulse = 1500, mark[3] = {0, 0, 0};
int armCh = 0, frameIdx = 0;
int faultChannel = -1, faultFrame = -1, faultValue = -1, faultBusStatus = -1;
int outputDisableStatus = -1, lastI2CStatus = -1;
uint8_t logical[8] = {90, 90, 90, 90, 90, 90, 90, 90};
float current[8] = {90, 90, 90, 90, 90, 90, 90, 90}, from[8];
int lastTicks[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
uint32_t sessionEpoch = 1;
uint32_t lastPcaCheck = 0, frameElapsed = 0, dwellStart = 0;
bool frameAtTarget = false;
int displayedFace = -1;
uint32_t lastLink = 0, lastArm = 0, lastTick = 0, frameDuration = 0, lastFace = 0, faultAt = 0;
String command = "none", faultCommand = "none", queuedGait = "";
FaultCode faultCode = FAULT_NONE;

const char* modeName() {
  switch (mode) {
    case OFF:         return "OFF";
    case CALIBRATING: return "CALIBRATING";
    case ARMING:      return "ARMING";
    case HOLD:        return "HOLD";
    case MOVING:      return "MOVING";
    default:          return "FAULT";
  }
}

const char* faultName(FaultCode code) {
  switch (code) {
    case FAULT_PCA_INIT:          return "PCA_INIT_FAILED";
    case FAULT_PCA_MODE_READ:           return "PCA_MODE_READ_FAILED";
    case FAULT_PWM_WRITE:         return "PWM_WRITE_FAILED";
    case FAULT_OUTPUT_DISABLE:    return "OUTPUT_DISABLE_FAILED";
    case FAULT_INVALID_CAL:       return "INVALID_CALIBRATION";
    case FAULT_INVALID_ANGLE:     return "INVALID_SERVO_ANGLE";
    case FAULT_INVALID_PULSE:     return "INVALID_SERVO_PULSE";
    case FAULT_PCA_NOT_READY:     return "PCA_NOT_READY";
    case FAULT_PLAN_BUILD:        return "MOTION_PLAN_FAILED";
    case FAULT_PCA_CONFIG:         return "PCA_CONFIG_LOST";
    default:                      return "NONE";
  }
}

void recordFault(FaultCode code, int channel = -1, int value = -1) {
  if (code == FAULT_NONE || faultLatched) return;
  faultCode = code;
  faultChannel = channel;
  faultValue = value;
  faultFrame = (mode == MOVING) ? frameIdx + 1 : -1;
  faultCommand = command;
  faultAt = millis();
  faultBusStatus = -1;
  outputDisableFailed = false;
  outputDisableStatus = -1;
  faultLatched = true;
  recoveryFailed = false;
}

bool ack(uint8_t addr) {
  Wire.beginTransmission(addr);
  lastI2CStatus = Wire.endTransmission();
  return lastI2CStatus == 0;
}

// Check MODE1, including the auto-increment bit required by PWM register writes.
// A missing read is distinguished from a successfully read but reset register.
int readPcaMode() {
  Wire.beginTransmission(PCA_ADDR);
  Wire.write((uint8_t)0x00);
  lastI2CStatus = Wire.endTransmission();
  if (lastI2CStatus != 0) return -1;
  if (Wire.requestFrom((uint8_t)PCA_ADDR, (uint8_t)1) != 1) {
    lastI2CStatus = -2; // read returned no byte; Wire has no endTransmission status here
    return -1;
  }
  return Wire.read();
}
bool validPcaMode(int m) { return m >= 0 && (m & 0x30) == 0x20; }

void oe(bool disable) {
  if (OE_PIN >= 0) digitalWrite(OE_PIN, disable ? HIGH : LOW);
}

// ALL_LED_OFF_H broadcasts bit 4 (full OFF) to each channel's OFF_H register.
// Unlike a series of 16 transactions, this needs only one register write.
int disableOutputsOnce() {
  Wire.beginTransmission(PCA_ADDR);
  Wire.write((uint8_t)0xFD);
  Wire.write((uint8_t)0x10);
  return Wire.endTransmission();
}

bool offAll() {
  oe(true);
  // Attempt release even if pcaOK is false: it may be a transient bus error.
  int result = disableOutputsOnce();
  if (result != 0) {
    delay(2);
    result = disableOutputsOnce(); // only a bounded retry of the OFF command
  }
  outputDisableFailed = result != 0;
  outputDisableStatus = result;
  if (outputDisableFailed) {
    recordFault(FAULT_OUTPUT_DISABLE);
    outputDisableFailed = true; // recordFault initializes diagnostics
    outputDisableStatus = result;
    if (faultBusStatus < 0) faultBusStatus = result;
    pcaOK = false;
  }
  for (int i = 0; i < 8; i++) lastTicks[i] = -1;
  return !outputDisableFailed;
}

void disarm(bool fault = false, FaultCode reason = FAULT_NONE, int channel = -1, int value = -1) {
  ++sessionEpoch;
  if (fault && reason != FAULT_NONE) recordFault(reason, channel, value);
  bool ok = offAll();
  if (!pcaOK && faultCode == FAULT_NONE) recordFault(FAULT_PCA_NOT_READY);
  // Emergency stop cannot clear a latched fault; explicit recovery is required.
  mode = (fault || faultLatched || !ok || !pcaOK) ? FAULT : OFF;
  selected = -1;
  command = "none";
  standVerified = false;
  continuousGait = false;
  stopAfterCycle = false;
  queuedGait = "";
  mark[0] = mark[1] = mark[2] = 0;
}

bool recoverPca() {
  // No automatic recovery or re-arm. First establish a confirmed full-off write
  // before reinitialization, and repeat it afterwards.
  oe(true);
  Wire.end();
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(I2C_CLOCK);
  Wire.setTimeOut(30);
  if (!offAll() || !ack(PCA_ADDR) || !pwm.begin()) {
    pcaOK = false;
    recoveryFailed = true;
    return false;
  }
  pwm.setPWMFreq(50);
  delay(10);
  pcaOK = validPcaMode(readPcaMode());
  bool released = offAll();
  if (!pcaOK || !released) {
    pcaOK = false;
    recoveryFailed = true;
    return false;
  }
  ++sessionEpoch;
  mode = OFF;
  selected = -1;
  command = "none";
  standVerified = false;
  continuousGait = false;
  stopAfterCycle = false;
  queuedGait = "";
  faultLatched = false;
  recoveryFailed = false;
  displayedFace = -1;
  return true;
}

bool validCal(const Cal& c) {
  if (!c.verified ||
      c.p0 < PULSE_MIN || c.p0 > PULSE_MAX ||
      c.p90 < PULSE_MIN || c.p90 > PULSE_MAX ||
      c.p180 < PULSE_MIN || c.p180 > PULSE_MAX) return false;
  int a = c.p0 - c.p90, b = c.p180 - c.p90;
  return ((a <= -100 && b >= 100) || (a >= 100 && b <= -100));
}

bool allCal() {
  for (auto &c : cfg.c) if (!validCal(c)) return false;
  return true;
}

void loadCal() {
  cfg.magic = MAGIC;
  for (int i = 0; i < 8; i++) cfg.c[i] = DEFAULT_CAL[i];

  storageOK = prefs.begin("scoutcal", false);
  Store s{};
  if (storageOK &&
      prefs.getBytesLength("settings") == sizeof(s) &&
      prefs.getBytes("settings", &s, sizeof(s)) == sizeof(s) &&
      s.magic == MAGIC) {
    for (int i = 0; i < 8; i++) {
      if (validCal(s.c[i])) cfg.c[i] = s.c[i];
    }
  }
}

bool writePulse(int ch, int us) {
  if (!pcaOK) {
    disarm(true, FAULT_PCA_NOT_READY, ch, us);
    return false;
  }
  if (ch < 0 || ch > 7 || us < PULSE_MIN || us > PULSE_MAX) {
    disarm(true, FAULT_INVALID_PULSE, ch, us);
    return false;
  }
  int ticks = (us * 4096 + 10000) / 20000;
  if (ticks == lastTicks[ch]) return true;
  int on = ch * 512, off = (on + ticks) & 4095;
  // Same PCA per-channel register transaction as setPWM, but retain the actual
  // Wire status instead of the driver's generic 1 on failure. MODE1 AI is
  // enabled by Adafruit setPWMFreq().
  Wire.beginTransmission(PCA_ADDR);
  Wire.write((uint8_t)(0x06 + 4 * ch));
  Wire.write((uint8_t)(on & 0xFF));
  Wire.write((uint8_t)(on >> 8));
  Wire.write((uint8_t)(off & 0xFF));
  Wire.write((uint8_t)(off >> 8));
  int result = Wire.endTransmission();
  if (result != 0) {
    disarm(true, FAULT_PWM_WRITE, ch, us);
    faultBusStatus = result;
    pcaOK = false;
    return false;
  }
  lastTicks[ch] = ticks;
  return true;
}

bool anglePulse(int ch, float a) {
  if (ch < 0 || ch > 7) {
    disarm(true, FAULT_INVALID_ANGLE, ch, isfinite(a) ? (int)lroundf(a) : -1);
    return false;
  }
  const Cal& c = cfg.c[ch];
  if (!validCal(c)) {
    disarm(true, FAULT_INVALID_CAL, ch, -1);
    return false;
  }
  if (!isfinite(a) || a < 0 || a > 180) {
    disarm(true, FAULT_INVALID_ANGLE, ch, isfinite(a) ? (int)lroundf(a) : -1);
    return false;
  }
  float us = (a <= 90.0f)
    ? c.p0 + (c.p90 - c.p0) * a / 90.0f
    : c.p90 + (c.p180 - c.p90) * (a - 90.0f) / 90.0f;
  return writePulse(ch, (int)lroundf(us));
}

void respond(int code, const String& message) {
  server.send(code, "text/plain", message);
}

void error(const char* msg) {
  respond(409, msg);
}

void ok(const char* msg = "OK") {
  lastLink = millis();
  respond(200, msg);
}

bool argInt(const char* key, int &n) {
  if (!server.hasArg(key)) return false;
  String s = server.arg(key);
  if (!s.length() || s.length() > 6) return false;
  int start = (s[0] == '-') ? 1 : 0;
  if (start == (int)s.length()) return false;
  for (int i = start; i < (int)s.length(); i++) {
    if (s[i] < '0' || s[i] > '9') return false;
  }
  n = s.toInt();
  return true;
}

bool isStandPose(const uint8_t* pose) {
  const uint8_t stand[8] = {135, 45, 45, 135, 0, 180, 0, 180};
  for (int i = 0; i < 8; i++) if (pose[i] != stand[i]) return false;
  return true;
}

void status() {
  String j = "{\"build\":\"Demo-R3\",\"mode\":\"";
  j += modeName();
  j += "\",\"epoch\":";
  j += sessionEpoch;
  j += ",\"pca\":";
  j += pcaOK ? "true" : "false";
  j += ",\"oled\":";
  j += oledOK ? "true" : "false";
  j += ",\"storage\":";
  j += storageOK ? "true" : "false";
  j += ",\"allCal\":";
  j += allCal() ? "true" : "false";
  j += ",\"standVerified\":";
  j += standVerified ? "true" : "false";
  j += ",\"command\":\"";
  j += command;
  j += "\",\"selected\":";
  j += selected;
  j += ",\"pulse\":";
  j += pulse;
  j += ",\"continuousGait\":";
  j += continuousGait ? "true" : "false";
  j += ",\"stopAfterCycle\":";
  j += stopAfterCycle ? "true" : "false";
  j += ",\"queuedGait\":\"";
  j += queuedGait;
  j += "\",\"faultCode\":\"";
  j += faultName(faultCode);
  j += "\",\"faultChannel\":";
  j += faultChannel;
  j += ",\"faultFrame\":";
  j += faultFrame;
  j += ",\"faultValue\":";
  j += faultValue;
  j += ",\"faultCommand\":\"";
  j += faultCommand;
  j += "\",\"faultAtMs\":";
  j += faultAt;
  j += ",\"recoveryFailed\":";
  j += recoveryFailed ? "true" : "false";
  j += ",\"outputDisableFailed\":";
  j += outputDisableFailed ? "true" : "false";
  j += ",\"faultBusStatus\":";
  j += faultBusStatus;
  j += ",\"outputDisableStatus\":";
  j += outputDisableStatus;
  j += ",\"lastI2CStatus\":";
  j += lastI2CStatus;
  j += ",\"marks\":[";
  for (int i = 0; i < 3; i++) {
    if (i) j += ',';
    j += mark[i];
  }
  j += "],\"cal\":[";
  for (int i = 0; i < 8; i++) {
    if (i) j += ',';
    j += "{\"name\":\"";
    j += names[i];
    j += "\",\"verified\":";
    j += validCal(cfg.c[i]) ? "true" : "false";
    j += ",\"p0\":";
    j += cfg.c[i].p0;
    j += ",\"p90\":";
    j += cfg.c[i].p90;
    j += ",\"p180\":";
    j += cfg.c[i].p180;
    j += '}';
  }
  j += "]}";
  server.send(200, "application/json", j);
}

bool fastGaitFrame() {
  // Use a gentler base profile for entry and return-to-Stand frames.
  return Motion::gait(command.c_str()) && frameIdx > 0 && frameIdx + 1 < plan.count;
}

bool fastAnimationFrame() {
  // Preserve the entry stand and return-to-stand; dead ends in its own pose.
  return !Motion::basic(command.c_str()) && frameIdx > 0 &&
         (frameIdx + 1 < plan.count || command == "dead");
}

float easedPosition(float t) {
  // Integral of a smoothstep velocity ramp. Velocity AND acceleration are
  // zero at the two ends; velocity remains constant through the middle third.
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  constexpr float r = 1.0f / 3.0f;
  if (t > 1.0f - r) return 1.0f - easedPosition(1.0f - t);
  if (t < r) {
    const float u = t / r;
    return EASE_PEAK_FACTOR * r * u * u * u * (1.0f - 0.5f * u);
  }
  return EASE_PEAK_FACTOR * (t - r * 0.5f);
}

uint32_t frameWait() {
  const auto &f = plan.f[frameIdx];
  const unsigned long percent = fastGaitFrame() ? GAIT_WAIT_PERCENT :
      (fastAnimationFrame() ? ANIM_WAIT_PERCENT : (Motion::gait(command.c_str()) ? 85 : 100));
  return (uint32_t)f.wait * percent / 100;
}

void startFrame(uint32_t now) {
  const auto &f = plan.f[frameIdx];
  float maxd = 0;
  for (int i = 0; i < 8; i++) {
    from[i] = current[i];
    float d = fabsf(f.a[i] - from[i]);
    if (d > maxd) maxd = d;
  }
  const bool gait = fastGaitFrame(), anim = fastAnimationFrame();
  unsigned long speed = gait ? GAIT_DEG_PER_SEC : (anim ? ANIM_DEG_PER_SEC : DEG_PER_SEC);
  // Both reported faults were in Dance's four-knee entry transition (frame 3).
  // Do not accelerate this specific high-load transition.
  if (command == "dance" && frameIdx == 2) speed = DANCE_ENTRY_DEG_PER_SEC;
  const unsigned long minRamp = gait ? GAIT_MIN_RAMP_MS : (anim ? ANIM_MIN_RAMP_MS : 200);
  if (maxd < 0.5f) {
    frameDuration = 0; // A hold-only frame needs its authored wait, not an artificial ramp.
  } else {
    // Compensate for the easing curve's 1.5x peak/average velocity ratio so the configured
    // DEG_PER_SEC remains the peak commanded speed rather than being exceeded.
    uint32_t ramp = (uint32_t)ceilf(1000.0f * EASE_PEAK_FACTOR * maxd / speed);
    if (ramp < minRamp) ramp = minRamp;
    frameDuration = ramp;
  }
  lastTick = now;
  frameElapsed = 0;
  frameAtTarget = false;
}

void updateMotion(uint32_t now) {
  if (mode == ARMING) {
    if (now - lastArm >= ARM_INTERVAL) {
      lastArm = now;
      if (armCh < 8) {
        if (!anglePulse(armCh, 90)) return;
        current[armCh] = 90;
        logical[armCh] = 90;
        armCh++;
      } else {
        mode = HOLD;
        command = "rest";
      }
    }
    return;
  }

  if (mode != MOVING || now - lastTick < TICK_MS) return;
  uint32_t dt = now - lastTick;
  lastTick = now;
  const auto &f = plan.f[frameIdx];
  // Do not jump forward by the duration of a blocked web/I2C operation.
  if (!frameAtTarget) {
    if (dt > FRAME_MAX_ADVANCE_MS) dt = FRAME_MAX_ADVANCE_MS;
    frameElapsed += dt;
    if (frameElapsed > frameDuration) frameElapsed = frameDuration;
    const float t = frameDuration ? (float)frameElapsed / frameDuration : 1.0f;
    const float e = easedPosition(t);
    for (int i = 0; i < 8; i++) {
      current[i] = t >= 1.0f ? f.a[i] : from[i] + (f.a[i] - from[i]) * e;
      if (!anglePulse(i, current[i])) return;
    }
    if (frameElapsed >= frameDuration) {
      frameAtTarget = true;
      dwellStart = now;
    }
  }
  if (frameAtTarget && now - dwellStart >= frameWait()) {
    for (int i = 0; i < 8; i++) logical[i] = f.a[i];
    if (++frameIdx >= plan.count) {
      if (continuousGait && Motion::gait(command.c_str())) {
        if (stopAfterCycle) {
          mode = HOLD;
          command = "stand";
          continuousGait = false;
          stopAfterCycle = false;
          queuedGait = "";
          return;
        }
        if (queuedGait.length()) command = queuedGait;
        queuedGait = "";
        if (!plan.build(command.c_str(), logical) || !plan.valid || !plan.count) {
          disarm(true, FAULT_PLAN_BUILD);
          return;
        }
        frameIdx = 0;
        // A completed gait cycle ends in Stand. Skip the duplicate entry-Stand frame
        // on subsequent cycles so continuous walking does not pause between cycles.
        if (plan.count > 1 && isStandPose(logical)) frameIdx = 1;
        startFrame(now);
        return;
      }
      mode = HOLD;
      if (Motion::gait(command.c_str())) command = "stand";
      continuousGait = false;
      stopAfterCycle = false;
      queuedGait = "";
      return;
    }
    startFrame(now);
  }
}

void action() {
  String a = server.arg("a");
  if (a == "stop") {
    disarm();
    if (outputDisableFailed) ok("Emergency disarm failed. Support the robot and use the physical switch immediately.");
    else if (mode == FAULT) ok("Full-off write acknowledged. Fault remains latched. Support the robot; power off if in doubt.");
    else ok("Emergency disarm complete. Servo support is released; the robot may fall.");
    return;
  }
  if (mode != OFF && mode != FAULT && (millis() - lastLink > LINK_TIMEOUT || WiFi.softAPgetStationNum() == 0)) {
    disarm();
  }
  if (server.arg("epoch") != String(sessionEpoch)) {
    error("Session changed. Refresh status and retry explicitly.");
    return;
  }
  if (a == "keep") {
    ok();
    return;
  }
  if (a == "recover") {
    if (mode != FAULT || server.arg("confirm") != "yes") {
      error("Recovery requires FAULT state and explicit confirmation.");
      return;
    }
    if (recoverPca()) ok("PCA recovered. Outputs remain disabled. Support the robot, then arm and test Stand again.");
    else error("Recovery failed. Keep the robot supported and power-cycle using the physical switch.");
    return;
  }
  if (a == "hold") {
    if (mode == MOVING && continuousGait && Motion::gait(command.c_str())) {
      stopAfterCycle = true;
      queuedGait = "";
      ok("Finishing the current gait cycle, then holding Stand.");
    } else if (mode == HOLD) {
      ok("Already holding.");
    } else {
      error("HOLD is available during continuous walking. Use emergency disarm only if necessary.");
    }
    return;
  }
  if (!pcaOK || mode == FAULT) {
    error("Fault latched. Inspect diagnostics and use Recover only after supporting the robot.");
    return;
  }
  if (a == "select") {
    if (mode != OFF && mode != CALIBRATING) {
      error("Stop/disarm first.");
      return;
    }
    int ch;
    if (!argInt("ch", ch) || ch < 0 || ch > 7) {
      respond(400, "Bad channel");
      return;
    }
    if (server.arg("confirm") != "yes") {
      error("Support robot and confirm mapping first.");
      return;
    }
    if (!offAll()) {
      disarm(true, FAULT_OUTPUT_DISABLE);
      error("PCA output disable failed. See diagnostics.");
      return;
    }
    selected = ch;
    mark[0] = mark[1] = mark[2] = 0;
    pulse = validCal(cfg.c[ch]) ? cfg.c[ch].p90 : PULSE_CENTER;
    mode = CALIBRATING;
    command = "calibration";
    if (!writePulse(ch, pulse)) {
      error("PCA write failed");
      return;
    }
    oe(false);
    ok();
    return;
  }
  if (a == "step") {
    if (mode != CALIBRATING || selected < 0) {
      error("Enable a single servo first.");
      return;
    }
    int d;
    if (!argInt("d", d) || (d != PULSE_STEP && d != -PULSE_STEP && d != 50 && d != -50)) {
      respond(400, "Bad step");
      return;
    }
    int next = pulse + d;
    if (abs(d) == 50 && (next < 1250 || next > 1750 || pulse < 1250 || pulse > 1750)) {
      error("Coarse steps restricted to 1250–1750 us. Use 10 us steps.");
      return;
    }
    if (next < PULSE_MIN || next > PULSE_MAX) {
      error("Pulse guard reached. Never force the joint.");
      return;
    }
    if (!writePulse(selected, next)) {
      error("PCA write failed");
      return;
    }
    pulse = next;
    ok();
    return;
  }
  if (a == "mark") {
    int n;
    if (mode != CALIBRATING || selected < 0 || !argInt("n", n) || n < 0 || n > 2 || server.arg("confirm") != "yes") {
      error("Measure and confirm actual joint angle first.");
      return;
    }
    mark[n] = pulse;
    ok();
    return;
  }
  if (a == "save") {
    if (mode != CALIBRATING || selected < 0 || server.arg("confirm") != "yes" || !storageOK) {
      error("Calibration/storage not ready.");
      return;
    }
    Cal c = {(int16_t)mark[0], (int16_t)mark[1], (int16_t)mark[2], 1};
    if (!validCal(c)) {
      error("Mark safe measured 0, 90 and 180; center must lie between endpoints.");
      return;
    }
    Cal old = cfg.c[selected];
    cfg.c[selected] = c;
    if (prefs.putBytes("settings", &cfg, sizeof(cfg)) != sizeof(cfg)) {
      cfg.c[selected] = old;
      error("NVS save failed");
      return;
    }
    disarm();
    ok("Saved. Output released.");
    return;
  }
  if (a == "arm") {
    if (mode != OFF || !allCal() || server.arg("confirm") != "yes") {
      error("Disarm, calibrate all 8 and support robot before arming.");
      return;
    }
    if (!offAll()) {
      disarm(true, FAULT_OUTPUT_DISABLE);
      error("PCA output disable failed. See diagnostics.");
      return;
    }
    armCh = 0;
    lastArm = millis() - ARM_INTERVAL;
    mode = ARMING;
    command = "centering";
    standVerified = false;
    oe(false);
    ok();
    return;
  }
  if (a == "verifyStand") {
    if (mode != HOLD || command != "stand" || server.arg("confirm") != "yes") {
      error("Finish a supported stand test and inspect every joint first.");
      return;
    }
    standVerified = true;
    ok();
    return;
  }
  if (a == "motion") {
    String c = server.arg("cmd");
    const bool supportOnlyTest = (c == "point" || c == "worm");
    if (supportOnlyTest && server.arg("support") != "yes") {
      error("Point/Worm are supported-only tests. Confirm the body is lifted off the ground and every leg is clear.");
      return;
    }
    if (mode == MOVING && continuousGait && Motion::gait(c.c_str()) && standVerified) {
      if (c == command) queuedGait = "";
      else queuedGait = c;
      stopAfterCycle = false;
      ok(queuedGait.length() ? "Direction queued for the next Stand transition." : "Continuing current direction.");
      return;
    }
    if (mode != HOLD || !allCal()) {
      error("Arm and wait until HOLD, or select a direction during continuous walking.");
      return;
    }
    if (c != "rest" && c != "stand" && !standVerified) {
      error("Confirm the supported stand test first.");
      return;
    }
    if (!Motion::basic(c.c_str()) && server.arg("confirm") != "yes") {
      error("Confirm clearance for this advanced animation.");
      return;
    }
    if (!plan.build(c.c_str(), logical) || !plan.valid || !plan.count) {
      respond(400, "Unknown motion");
      return;
    }
    command = c;
    continuousGait = Motion::gait(c.c_str()) && server.arg("continuous") == "yes";
    stopAfterCycle = false;
    queuedGait = "";
    mode = MOVING;
    frameIdx = 0;
    // If already at the verified Stand pose, skip the redundant opening Stand frame.
    if (continuousGait && plan.count > 1 && isStandPose(logical)) frameIdx = 1;
    startFrame(millis());
    ok(continuousGait ? "Continuous drive started. Tap HOLD to return to Stand." : "Motion started.");
    return;
  }
  respond(400, "Unknown action");
}

void updateFace(uint32_t now) {
#if SPIDERTRONIC_OLED != 0
  if (!oledOK || (mode == FAULT && !pcaOK) || mode == ARMING || mode == CALIBRATING) return;
  // OLED full-screen I2C transfers are blocking. Only transfer a changed face
  // at rest or within a sufficiently long authored pause, not during a ramp.
  if (mode == MOVING && (!frameAtTarget || now - dwellStart + OLED_DWELL_MIN_MS > frameWait())) return;
  if (now - lastFace < 40) return;
  bool blink = mode != MOVING && (now % 3800) < 220;
  const int face = mode == FAULT ? 0 :
      (mode == OFF || command == "rest" || command == "dead" || blink) ? 1 :
      (mode == MOVING && !Motion::gait(command.c_str()) && command != "stand") ? 2 :
      (mode == MOVING && Motion::gait(command.c_str())) ? 3 : 4;
  if (face == displayedFace) return;
  lastFace = now;
  displayedFace = face;
  oled.clearDisplay();

  if (face == 0) {
    // X eyes on fault
    oled.drawLine(24, 16, 50, 42, 1);
    oled.drawLine(50, 16, 24, 42, 1);
    oled.drawLine(78, 16, 104, 42, 1);
    oled.drawLine(104, 16, 78, 42, 1);
  } else if (face == 1) {
    // Sleepy / closed eyes
    oled.fillRoundRect(22, 28, 32, 5, 2, 1);
    oled.fillRoundRect(74, 28, 32, 5, 2, 1);
  } else if (face == 2) {
    // Happy curved eyes for fun animations (wave, dance, cute, etc.)
    oled.fillCircle(38, 30, 14, 1);
    oled.fillCircle(38, 36, 12, 0);
    oled.fillCircle(90, 30, 14, 1);
    oled.fillCircle(90, 36, 12, 0);
  } else if (face == 3) {
    // Focused eyes when walking/turning
    oled.fillRoundRect(24, 18, 28, 24, 5, 1);
    oled.fillRoundRect(76, 18, 28, 24, 5, 1);
    oled.fillTriangle(20, 13, 56, 22, 56, 13, 0);
    oled.fillTriangle(108, 13, 72, 22, 72, 13, 0);
  } else {
    // Neutral awake eyes with pupils (HOLD / STAND / ARMING)
    oled.fillRoundRect(24, 15, 28, 28, 6, 1);
    oled.fillRoundRect(76, 15, 28, 28, 6, 1);
    oled.fillCircle(38, 29, 5, 0);
    oled.fillCircle(90, 29, 5, 0);
  }

  oled.display();
#endif
}

void setupImpl() {
  Serial.begin(115200);
  delay(300);

  if (OE_PIN >= 0) {
    pinMode(OE_PIN, OUTPUT);
    oe(true);
  }

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(I2C_CLOCK);
  Wire.setTimeOut(30);

  loadCal();

  pcaOK = offAll() && ack(PCA_ADDR) && pwm.begin();
  if (pcaOK) {
    pwm.setPWMFreq(50);
    delay(10);
    pcaOK = validPcaMode(readPcaMode());
    bool released = offAll();
    pcaOK = pcaOK && released;
  }
  if (!pcaOK) {
    mode = FAULT;
    recordFault(FAULT_PCA_INIT);
    if (lastI2CStatus != 0) faultBusStatus = lastI2CStatus;
  }

#if SPIDERTRONIC_OLED == 1
  oledOK = ack(OLED_ADDR) && oled.begin(OLED_ADDR, true);
#elif SPIDERTRONIC_OLED == 2
  oledOK = ack(OLED_ADDR) && oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
#endif

  Wire.setClock(I2C_CLOCK);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_NAME, AP_PASSWORD, 1, false, 2);
  delay(100);
  WiFi.setTxPower(WIFI_TX_POWER);

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", SPIDERTRONIC_HTML); });
  server.on("/status", HTTP_GET, status);
  server.on("/action", HTTP_POST, action);
  server.begin();

  Serial.print("PCA9685: "); Serial.println(pcaOK ? "OK" : "NOT FOUND / FAULT");
  Serial.print("OLED: "); Serial.println(oledOK ? "OK" : "NOT FOUND / DISABLED");
  Serial.print("Wi-Fi IP: "); Serial.println(WiFi.softAPIP());
  Serial.println("Servo outputs disabled until explicitly enabled.");
}

void loopImpl() {
  server.handleClient();
  uint32_t now = millis();
  if (mode != OFF && mode != FAULT && (now - lastLink > LINK_TIMEOUT || WiFi.softAPgetStationNum() == 0)) {
    disarm();
  }
  // MODE1 is a diagnostic read, not a servo command. Avoid adding read traffic
  // to the bus while moving: every actual PWM write is already checked and faults
  // immediately. Monitor configuration while held/calibrating, and confirm one
  // failed read with a second bounded sample before latching a read-only fault.
  const bool pcaMonitorWindow = (mode == HOLD || mode == CALIBRATING);
  if (pcaMonitorWindow && now - lastPcaCheck >= PCA_CHECK_MS) {
    lastPcaCheck = now;
    int pcaMode = readPcaMode();
    if (!validPcaMode(pcaMode)) {
      const int firstBusError = lastI2CStatus;
      delay(2);
      pcaMode = readPcaMode();
      if (!validPcaMode(pcaMode)) {
        const int busError = (lastI2CStatus != 0) ? lastI2CStatus : firstBusError;
        disarm(true, pcaMode < 0 ? FAULT_PCA_MODE_READ : FAULT_PCA_CONFIG, -1, pcaMode);
        faultBusStatus = busError;
        pcaOK = false;
      }
    }
  }
  updateMotion(millis());
  updateFace(millis());
  delay(2);
}
} // namespace Spidertronic

inline void spidertronicSetup() { Spidertronic::setupImpl(); }
inline void spidertronicLoop()  { Spidertronic::loopImpl(); }