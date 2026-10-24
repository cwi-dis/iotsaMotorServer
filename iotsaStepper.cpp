#include "iotsaStepper.h"

#define HOMING_DISTANCE_MM 5000     // further than the cable is long
#define HOMING_BACKOFF_MM 10        // position 0 is this far from the switch
#define HOMING_TIMEOUT 300000       // ms

static const char * const stateNames[] = {"homing", "homing", "moving", "idle", "homingFailed"};

const char *IotsaStepperMod::_stateName() {
  return stateNames[state];
}

bool IotsaStepperMod::_atZero() {
  return zeroPin >= 0 && digitalRead(zeroPin) == LOW;
}

// Start homing. Without a switch, the current position is 0.
void IotsaStepperMod::_home() {
  stepper.setCurrentPosition(0);
  if (zeroPin < 0) {
    _stop(st_idle);
    return;
  }
  stepper.enableOutputs();
  stepper.moveTo(-HOMING_DISTANCE_MM * stepsPerMm);
  homingStart = millis();
  state = st_homingBack;
}

bool IotsaStepperMod::_moveTo(IotsaContext& ctx, long mm) {
  if (state == st_homingBack || state == st_homingOut) {
    ctx.error(409, "The motor is homing.");
    return false;
  }
  if (state == st_homingFailed) {
    ctx.error(409, "Homing failed, so the position is unknown: home first.");
    return false;
  }
  if (mm < 0 || (limitMm && mm > limitMm)) {
    ctx.error(400, limitMm ? String("target: 0 to ") + limitMm + " mm" : String("target: not negative"));
    return false;
  }
  stepper.enableOutputs();
  stepper.moveTo(mm * stepsPerMm);
  state = st_moving;
  return true;
}

// Stop right here (setCurrentPosition() also sets the speed to 0).
void IotsaStepperMod::_stop(motorState newState) {
  stepper.setCurrentPosition(stepper.currentPosition());
  if (!keepPower) stepper.disableOutputs();
  state = newState;
}

void IotsaStepperMod::loop() {
  switch (state) {
  case st_homingBack:
    if (_atZero()) {
      stepper.setCurrentPosition(0);
      stepper.moveTo(HOMING_BACKOFF_MM * stepsPerMm);
      state = st_homingOut;
    } else if (millis() - homingStart >= HOMING_TIMEOUT) {
      IotsaSerial.println("Stepper: homing failed, zero switch not reached");
      _stop(st_homingFailed);
    } else {
      stepper.run();
    }
    break;
  case st_homingOut:
    if (stepper.distanceToGo() == 0) {
      if (_atZero()) IotsaSerial.println("Stepper: zero switch still engaged after homing");
      stepper.setCurrentPosition(0);
      _stop(st_idle);
    } else {
      stepper.run();
    }
    break;
  case st_moving:
    // distanceToGo() is in steps: with stepsPerMm negative, down is positive.
    if (_atZero() && (stepper.distanceToGo() < 0) == (stepsPerMm > 0)) {
      // The switch is below position 0, and we're going down: the cable
      // slipped. Home again. (Going up, the switch may still be engaged.)
      IotsaSerial.println("Stepper: zero switch hit, homing again");
      _home();
    } else if (stepper.distanceToGo() == 0) {
      _stop(st_idle);
    } else {
      stepper.run();
    }
    break;
  default:
    break;
  }
}

//
// API
//
void IotsaStepperMod::getHandler(IotsaApiContext& ctx) {
  ctx.show("state", _stateName());
  ctx.show("position", stepper.currentPosition() / stepsPerMm);
  ctx.show("target", stepper.targetPosition() / stepsPerMm);
  ctx.show("speed", stepper.speed() / stepsPerMm);
  if (limitMm) ctx.show("limit", limitMm);
  if (zeroPin >= 0) ctx.show("atZero", _atZero());
}

void IotsaStepperMod::putHandler(IotsaApiContext& ctx) {
  bool home = ctx.argAction("home", IotsaContext::Transient);
  bool move = ctx.argAction("target", IotsaContext::Transient);
  if (ctx.failed()) return;
  if (home) _home();
  if (move) {
    JsonVariant v = ctx.request()["target"];
    if (!v.is<long>()) {
      ctx.error(400, "target: a number of mm");
      return;
    }
    _moveTo(ctx, v.as<long>());
  }
}

//
// Web page: the state, a target to move to, and a Home button.
//
#ifdef IOTSA_WITH_WEB
void IotsaStepperMod::formHandler_args(IotsaWebContext& ctx) {
  bool move = ctx.argAction("move", IotsaWebContext::Transient);
  long mm = stepper.targetPosition() / stepsPerMm;
  if (move) ctx.arg("target", mm, IotsaWebContext::Transient);
  bool home = ctx.argAction("home", IotsaWebContext::Transient);
  if (ctx.failed()) return;
  if (home) _home();
  if (move) _moveTo(ctx, mm);
}

void IotsaStepperMod::formHandler_fields(IotsaWebContext& ctx) {
  if (!ctx.includesEveryday()) return;
  ctx.showStatus("State", "state", _stateName());
  ctx.showStatus("Position", "position", String(stepper.currentPosition() / stepsPerMm) + " mm");
  if (zeroPin >= 0) ctx.showStatus("Zero switch", "atZero", _atZero() ? "engaged" : "free");
  {
    IotsaWebContext::Form form(ctx, "Move", "", "move");
    String hint = limitMm ? String("mm, 0 to ") + limitMm : String("mm");
    ctx.showField("Target", "target", stepper.targetPosition() / stepsPerMm, IotsaWebContext::Transient, hint.c_str());
  }
  ctx.showButton("home", "Home", IotsaWebContext::Transient);
}
#endif // IOTSA_WITH_WEB

void IotsaStepperMod::setup() {
  if (zeroPin >= 0) pinMode(zeroPin, INPUT_PULLUP);
  _home();
}

void IotsaStepperMod::lateSetup() {
  api.setup("stepper", true, true);
  name = "stepper";
}

String IotsaStepperMod::info() {
  return "<p>See <a href='/stepper'>/stepper</a> to move the motor, or <a href='/api/stepper'>/api/stepper</a> for REST.</p>";
}
