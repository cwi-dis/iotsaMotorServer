# iotsaMotorServer - web server to drive a stepper motor

![build-platformio](https://github.com/cwi-dis/iotsaMotorServer/workflows/build-platformio/badge.svg)
![build-arduino](https://github.com/cwi-dis/iotsaMotorServer/workflows/build-arduino/badge.svg)

This is a wifi http server to control a steppermotor, which can then be used to move something, under control of a REST interface. It is built using the iotsa framework for ESP8266.

Home page is <https://github.com/cwi-dis/iotsaMotorServer>.
This software is licensed under the [MIT license](LICENSE.txt) by the   CWI DIS group, <http://www.dis.cwi.nl>.

One application that has been built with this server is a device that moves a plant (or anything else) up and down, so you can use the height of the plant to visualise the value of a variable. An example of such a variable would be your current electricity consumption, the temperature (inside or outside), the number of minutes until it starts to rain again, or any other scalar value you can find on the internet.

At the moment minimum and maximum position and conversion rate of values to steps are hard-coded, so you need to modify the code to change these.

## Software requirements

* PlatformIO (primary) or the Arduino IDE.
* The [iotsa framework](https://github.com/cwi-dis/iotsa) — pulled in automatically by `platformio.ini`.
* The AccelStepper library by Mike McCauley — in the PlatformIO / Arduino library registries as `AccelStepper` (`platformio.ini` lists it in `lib_deps`).

## Hardware requirements

* a iotsa board. Alternatively another esp8266 board, such as an ESP-12 or ESP-201 can also be used.
* A stepper motor (5-12v) such as the 28BYJ-48 (5 volt 4-input halfstep motor).
* An ULN2003A (darlington driver array).
* A microswitch to detect the minimum position, and optionally a second one to detect maximum position.
* Mechanical hardware to put everything together.

## Electronics

In _extras/fritzing_ you find a Fritzing schematic to allow you to build the server plus the steppermotor driver. As-is the code is meant to interface to a 5-wire steppermotor such as the cheap and popular 28BYJ-48 (5 volt 4-input halfstep motor), but similar motors should work as well. For other motors (fullstep, different wiring) you will need to modify the code.

You don't need Fritzing to build the board, if you have a iotsa board there is a schematic in [extras/fritzing/IotsaMotorServerBoard.pdf](extras/fritzing/IotsaMotorServerBoard.pdf) to show you how to populate the board. The iotsa board can handle 12 volt, so you can use a 12v stepper motor if that is more convenient.

## Mechanics

If you want to build an assembly to pull a plant up and down (or anything else up to a weight of about 500 grams) you can find a 3D-printable design at <http://www.thingiverse.com/thing:2281030>. 

The Thingyverse page has links to the Tinkercad files, you will probably need to tweak the design a little to fit your application.

The page also has assembly intructions.

## Building the software

Near the top of `mainMotorServer.cpp` you need to define parameters such as `STEPS_PER_MM` and `LIMIT_MM` (the highest position, 0 for none). Most of these will have to be determined by trial and error.

Next you specify GPIO pins for the stepper motor and the zero-detect microswitch. Without a microswitch (pin -1) the position at boot is zero.

Now compile, and flash either over USB/serial or (if your esp board supports it) over-the-air.

## Operation

The first time the board boots it creates a Wifi network with a name similar to _config-iotsa1234_.  Connect a device to that network and visit <http://192.168.4.1>. Configure your device name (let's say _motor_, as an example), WiFi name and password, and after reboot the iotsa board should connect to your network and be visible as <http://motor.local>.

There is nothing more to configure in the web interface, all settings are made in the code. This is on purpose: settings like GPIO pins used and number of steps needed to raise the object 1mm depend on the hardware and not changeable on the fly.

When the board is powered on (or reset) it homes: it pulls in the wire until the microswitch engages, then moves back 10 mm, and calls that position zero. The device is reachable while it homes. If the switch isn't reached within 5 minutes, homing fails and the motor won't move until it is homed again. You will probably need to fiddle the microswitch and the end stop hardware to get this to work consistently.

The web page <http://motor.local/stepper> shows the state and position, and has a target to move to and a Home button. Everything is open to everyone on the network: moving the motor is what the device is for.

The REST interface is <http://motor.local/api/stepper>:

- `GET` returns `state` (`homing`, `moving`, `idle` or `homingFailed`), `position`, `target` and `speed` in millimeters, `limit` if there is one, and `atZero` (whether the microswitch is engaged) if there is a switch.
- `PUT {"target": 123}` moves to 123 millimeter. A target out of range is refused (400), and so is a move while homing or after homing failed (409).
- `PUT {"home": true}` homes again, to recalibrate without rebooting.

If the microswitch engages while the motor moves down (the cable slipped), the motor homes again by itself.

