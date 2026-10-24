#ifndef _IOTSASTEPPER_H_
#define _IOTSASTEPPER_H_
#include "iotsa.h"
#include "iotsaApi.h"
#include <AccelStepper.h>

//
// Stepper motor module: one motor, positioned in millimeters, with an
// optional microswitch at the zero end. At boot, and on request, the motor
// homes: it runs towards the switch, then 10 mm back out, and calls that
// position 0. Homing runs from the loop, so the device stays reachable.
//
// /api/stepper: GET the state, position, target and speed; PUT {"target": mm}
// moves, {"home": true} homes again. Open to everyone on the network: moving
// the motor is what the device is for.
//
class IotsaStepperMod : public IotsaModule {
public:
  // zeroPin: the microswitch, LOW when engaged, or -1 for none. stepsPerMm
  // may be negative (it depends on the winding direction). limitMm: the
  // highest target, 0 for none. keepPower: keep the coils powered when idle
  // (against slipping).
  IotsaStepperMod(IotsaApplication &_app, AccelStepper& _stepper, int _zeroPin, long _stepsPerMm, long _limitMm, bool _keepPower)
  : IotsaModule(_app),
    stepper(_stepper),
    zeroPin(_zeroPin),
    stepsPerMm(_stepsPerMm),
    limitMm(_limitMm),
    keepPower(_keepPower)
  {}
  void setup() override;
  void lateSetup() override;
  void loop() override;
  String info() override;
protected:
  void getHandler(IotsaApiContext& ctx) override;
  void putHandler(IotsaApiContext& ctx) override;
#ifdef IOTSA_WITH_WEB
  String webTitle() override { return "Stepper Motor"; }
  void formHandler_args(IotsaWebContext& ctx) override;
  void formHandler_fields(IotsaWebContext& ctx) override;
#endif
private:
  typedef enum {st_homingBack, st_homingOut, st_moving, st_idle, st_homingFailed} motorState;

  void _home();
  bool _moveTo(IotsaContext& ctx, long mm);
  void _stop(motorState newState);
  bool _atZero();
  const char *_stateName();

  AccelStepper& stepper;
  int zeroPin;
  long stepsPerMm;
  long limitMm;
  bool keepPower;
  motorState state = st_idle;
  unsigned long homingStart = 0;
};

#endif
