# Titan Forge — HEXA Blynk garbage collection firmware

Independent PlatformIO application for the existing NRL HYPERDRIVE robot. This is a new application, not a modification of the original competition project. Original HEXA hardware libraries are included unchanged. Attribution: National Robotics League, Rush / HEXA Robotics and original contributors; see original README License section and library metadata. No new or replacement upstream LICENSE was generated. The supplied ZIP had no standalone LICENSE file. Do not redistribute outside the stated upstream terms without confirming permission.

**Status:** host logic tested; ESP32 target build and actual hardware NOT tested. Do not deploy to a powered robot until the following commissioning steps are complete.

## 1. Build on Windows (VS Code + PlatformIO)
1. Extract this ZIP to a new folder (not your NRL competition project). Open the folder containing `platformio.ini` in VS Code. Install the PlatformIO IDE extension if needed.
2. Create a Blynk device and edit `include/Credentials.h` with its template ID, name, auth token, Wi-Fi SSID and password. Use 2.4 GHz Wi-Fi with internet access. Do not commit the credentials or upload a populated firmware publicly. TLS Blynk transport is used. `Credentials.example.h` is the clean template.
3. In PlatformIO's terminal: `pio run -e hexa_blynk`. On Windows PowerShell if `pio` is not on PATH, use `& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e hexa_blynk` instead. First build needs internet for framework and dependencies. The chosen espressif32 6.9.0 uses Arduino-ESP32 2.0.17 / IDF 4.4.7, compatible in principle with the prebuilt SDK manifest; do not switch to Arduino core 3.x (LEDC ABI differs).
4. Disconnect the actuator power, raise and secure the chassis, and unplug or support the servos. Keep a reachable physical power cutoff. Flash using `pio run -e hexa_blynk -t upload`; monitor using `pio device monitor -b 115200`. Use the VS Code PlatformIO Upload action if the terminal command is unavailable. Select the actual USB COM port if auto-detection fails. Do not erase the whole flash or change secure boot/eFuse settings.
5. With the default configuration the device can connect to Blynk but cannot arm. Confirm hardware wiring/polarity, motor driver current ratings and physical servo travel. The firmware uses the left/right production channels, not the bench-only channels. `HardwareConfig.h` assumes left flipped, right not flipped as a commissioning starting point, not a measurement. Set `DRIVE_CONFIRMED=true` only after completing the physical preparation above; keep `MAX_PWM=90` for the first powered test. Rebuild and upload with actuator power isolated. Test with wheels raised at very low speed, verify directions, stop and disconnect behavior. Change inversion flags if needed; never swap wiring while powered.
6. Servo channels are individually disabled initially. Set each measured mechanical min/max/start, set its `enabled=true`, rebuild, and configure the corresponding Blynk slider. The original servo driver is designed for 180 degrees / 500–2500 us. Do NOT assume 270-degree servos have the same range. First command to an enabled servo attaches at calibrated start position and then moves gradually toward the slider target. Use unloaded horn first, then supported mechanism. Never command into a hard stop or leave a stalled servo powered.

## 2. Operating the robot
See `docs/BLYNK_DASHBOARD.md`. Arm switch on, then touch/release the joystick at center (fresh neutral packet), then move the joystick. If watchdog disarms, center the joystick, switch ARM off then on, and send a new neutral packet. Servo sliders only act when armed and neutral gate has been satisfied. Servo motion is independently rate-limited. Disarm freezes the last commanded servo position rather than deliberately dropping a load. It does not remove torque, and holding can heat the servo. There is no physical angle feedback. If the phone disconnects but the cloud connection stays up, an already accepted bounded servo target can still finish; the motor watchdog does not certify phone presence when stationary. Support the arm before disconnecting power.

Blynk Cloud and phone are not a real-time safety link. Joystick movement expires after 350 ms with no new non-neutral command; a stationary held joystick may not send repeated updates, so the robot may stop while held. Do not defeat the watchdog or use cloud stored-value polling as a heartbeat. Use short deliberate joystick movements. Wi-Fi loss / detected Blynk disconnect / stalled network processing disarms the robot; the independent nominal 10 ms motor task bypasses ramp on stop. The 500 ms processing watchdog cannot prove that a live TCP socket has a live phone; the joystick watchdog provides that additional protection for moving wheels. Cloud latency and real stop time must be measured, not assumed. Driver stop is a coast stop, not an active brake. A physical emergency power disconnect is required. No software can guarantee safe behavior during boot, brownouts, CPU hangs, driver faults, or uncontrolled mechanical movement.

## 3. Files and provenance
- `src/main.cpp`: hardware startup, motor output, servo handling and watchdog loop.
- `src/Network.cpp`: Blynk TLS and virtual-pin callbacks on a separate FreeRTOS task.
- `include/HardwareConfig.h`: original pin constants, speed cap, polarity, mechanical calibration.
- `include/SafetyState.h`: independent command state machine and mixer.
- `include/Shared.h`: synchronized shared command snapshot.
- `scripts/link_hexa.py`: links original archives without whole-archive competition registration.
- `lib/`: original SDK headers, manifests and static archives; not rewritten.
- `docs/`: dashboard, module review, build status and test results.
- `tests/safety_test.cpp`: host C++ safety/mixer tests.


## 4. ESP32-CAM video stream
The separate ESP32-CAM project and Blynk Video Stream integration are documented in [docs/BLYNK_VIDEO_STREAM.md](docs/BLYNK_VIDEO_STREAM.md). The existing Hexa Commander firmware remains the robot controller; the camera runs separately and the optional HLS bridge supplies the Video Stream widget.
