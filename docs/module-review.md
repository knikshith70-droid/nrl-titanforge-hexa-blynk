# SDK audit and retained/omitted modules

Source: uploaded NRL ZIP, archive comment commit 9ad203c778e7d8777eb07bffc341bbad62a913a5. The file inventory covers all 93 original files. Reviewed the robot entry point, BoardPins.h, RobotConfig.h, driver headers, archive manifests, symbols and dependencies, original platformio.ini, board definition, README and wizard linker integration. The ZIP includes prebuilt libraries and controller binary; their original C++ implementation source is not provided. No claim of full source-level review of those binaries is possible. No decompilation or licensing alteration was attempted.

## Runtime differences (in this new application only)
| Component | Disposition |
| --- | --- |
| RobotMain.ino | Not compiled; replaced with new application entry point, original remains in provenance ZIP. |
| NRLPublic / nrl_begin / nrl_tick | Not called. Original engine entry functions initialize ESP-NOW and competition runner. |
| NRLComms | Not used by new source. Pairing, stored controller MAC, radio channel, command and telemetry transport omitted from application. |
| NRLGamepad / Gamepad | No input processing or button mappings. The original RobotConfig.o defines an inert gamepad1 global, preserved with board startup; headers remain unmodified. |
| NRLRunner / NRLOpMode / MatchStateMachine / registry / examples | Not called or whole-archive linked. Competition OpModes and registrations not needed. Original full archive is retained without editing. |
| ControllerFirmware | Not part of the new active project; original prebuilt binary and flasher remain in provenance ZIP. |
| DriveActions, LineActions, NRLAction, TankDrive | Not used for mobile manual control. New bounded differential mixer; original headers/archives preserved. |
| HexaDCMotor / HexaServo | Original headers and SDK 1.5.0 HexaServos archive, linked. begin(), setSpeed(), stop(), getPosition(), setPosition(), tickAll() use actual interfaces. Motor PWM 20kHz 8-bit; servo PWM 50Hz 14-bit. |
| RobotConfig / BoardPins | Original robotHardwareBegin() invoked first; unchanged original board constants. Board init releases servo JTAG pins; symbol dependency inspection found no NRLComms or ESP-NOW reference from RobotConfig.o. |
| HexaOLED / HexaLED / HexaPower | Linked for original board startup and status. OLED initial status, LED indicates armed/disarmed; power module initialized by upstream startup. No assumed battery cutoff. |
| HexaIMU / HexaLineArray / HexaHAL | Retained in lib, not actively used; IMU and line headers needed by RobotConfig.h. Add corresponding archive linkage if using their APIs later. |
| NRL licence and metadata | All original files retained exactly in embedded ZIP, retained copies byte-identical. Original README contains MIT educational/competition statement, no separate LICENSE/NOTICE found. No licence flags or archive changes. |

Original motor symbols require core 2.x LEDC functions (ledcSetup, ledcAttachPin, ledcWrite). Original archive manifest states IDF v4.4.7-dirty, GNU++17. Selected PlatformIO platform 6.9.0 targets Arduino 2.0.17 / IDF 4.4.7. Original project board target esp32-s3-devkitc-1 retained; 4MB partitions retained. Original custom board JSON included for reference, not selected (matches original build). Note manifest shows an 8MB stock-board name, while repository partitions and custom board say 4MB; new config explicitly chooses 4MB. Verify physical flash if upload reports mismatch. Original wizard links HexaNRL as whole-archive to register competition examples; here normal archive linkage is used because only board initialization is needed. Actual ELF symbol/map verification is pending a successful target build. This is not an assertion of removal from the binary archive itself.
