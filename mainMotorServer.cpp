//
// RESTful stepper-motor server. Controls how much cable a stepper motor has
// unrolled -- e.g. to hang a plant at a dynamically determined height, so its
// position visualises some scalar value (power use, temperature, minutes until
// rain, ...).
//
// Built on the iotsa framework. All tuning -- STEPS_PER_MM, the limit, speed,
// and the GPIO pins for the motor and the zero-detect microswitch -- is
// compile-time, on purpose: it depends on the hardware. See readme.md.
//

#include "iotsa.h"
#include "iotsaStepper.h"

IotsaApplication application("Iotsa Stepper Motor Server");

#define STEPS_PER_MM  (-104) // This depends on spool size, motor factors and more.
#define LIMIT_MM 0          // Highest target in mm, 0 for none
#define MOTOR_MAX_SPEED 700 // In steps per second, positive
#define MOTOR_ACCEL 100
#define MOTOR_KEEP_POWER true  // Keep power on the motor when not moving (may help against slipping)

// Pinout. Note (below) that the 28BYJ-48 needs pins to be stepped 1-3-2-4.
#define motor1Pin1 4  // GPIO 4 -> ULN2003 IN1 -> 28BYJ-48 blue
#define motor1Pin2 13  // GPIO 13 -> ULN2003 IN2 -> 28BYJ-48 pink
#define motor1Pin3 12  // GPIO 12 -> ULN2003 IN3 -> 28BYJ-48 yellow
#define motor1Pin4 14  // GPIO 14 -> ULN2003 IN4 -> 28BYJ-48 orange
#define motor1ZeroPin 16 // GPIO 16 connected to zeroing input, -1 for none

AccelStepper stepper(AccelStepper::HALF4WIRE, motor1Pin1, motor1Pin3, motor1Pin2, motor1Pin4, true);
IotsaStepperMod stepperMod(application, stepper, motor1ZeroPin, STEPS_PER_MM, LIMIT_MM, MOTOR_KEEP_POWER);

// Standard setup() method, hands off most work to the application framework
void setup(void){
  stepper.setMaxSpeed(MOTOR_MAX_SPEED);
  stepper.setAcceleration(MOTOR_ACCEL);
  application.setup();
  application.lateSetup();
}

// Standard loop() routine, hands off most work to the application framework
void loop(void){
  application.loop();
}
