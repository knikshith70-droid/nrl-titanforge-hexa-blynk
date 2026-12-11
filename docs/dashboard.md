# Blynk mobile dashboard
1. Open https://blynk.cloud/ in the browser, sign in, enable Developer Mode and create a template named Titan Forge Garbage Robot; hardware ESP32, connection WiFi. Create a device from the template. Copy the template and device credentials to `include/Credentials.h`.
2. Add the following virtual-pin datastreams in the template. Disable sync with latest server value on connection for all actuator datastreams. No automations, schedules or web widgets should write to motion/arm pins. Restrict access to trusted operators.

| Pin | Name | Type | Min / max | Default | Widget |
| --- | --- | --- | --- | --- | --- |
| V0 | Drive XY | String | N/A | empty | Joystick, Advanced mode |
| V1 | Reserved | — | — | — | none |
| V2 | Arm lift | Integer | calibrated min/max | calibrated start | Slider |
| V3 | Gripper | Integer | calibrated min/max | calibrated start | Slider |
| V4 | Mechanism 3 | Integer | calibrated min/max | calibrated start | Slider |
| V5 | Mechanism 4 | Integer | calibrated min/max | calibrated start | Slider |
| V6 | ARM | Integer | 0 / 1 | 0 | Switch button |
| V7 | Safety status | String | N/A | DISARMED | Label / value display |
| V8 | Camera HLS URL | String | N/A | configured by firmware | Video Stream |
| V9 | Camera Terminal | String | N/A | empty | Terminal |

Advanced joystick sends X and Y in one update (0–255, center approximately 128), avoiding stale mixed axis values. In the Blynk app, edit the mobile dashboard for this template. Choose Advanced joystick and select V0. Enable autoreturn; disable rotate on tilt and Send on Release (if exposed); choose a suitable write interval, e.g. 100 ms if available. The app may only send while moving the stick, not while stationary; verify actual behavior and accept the fail-stop rather than relaxing the watchdog. V6 switch OFF=0/ON=1. Servo sliders should use Send on Release to limit traffic and match the enabled mechanical limits in firmware. Until calibration, omit or disable the servo widgets. V7 displays firmware state; it is not a physical safety indicator.

Suggested layout:
```
+----------------------------------+
| TITAN FORGE     Safety status V7 |
|          ARM / DISARM V6         |
|                                  |
|            JOYSTICK V0           |
|         left/right/fwd/back      |
|                                  |
| S1 Lift V2       [slider]        |
| S2 Grip V3       [slider]        |
| S3 Future V4     [slider]        |
| S4 Future V5     [slider]        |
+----------------------------------+
```

Connection reset always disarms; firmware never calls syncAll or syncVirtual. Use ARM on, then send a center joystick packet before any movement. If the joystick does not emit a center packet when tapped, move it briefly and release (first non-neutral commands are rejected). Do not use phone UI state as proof of motor state. After a disconnect the phone may temporarily show the old switch state.

Official reference: https://docs.blynk.io/en/blynk.apps/widgets-controllers/joystick and https://docs.blynk.io/en/blynk.apps/widgets-app/common-widget-settings . Widget availability can depend on Blynk plan and app version; verify the Advanced joystick is available in your app.


## Camera video
The camera uses V8 for the Blynk Video Stream widget and V9 for the Terminal. Follow [BLYNK_VIDEO_STREAM.md](BLYNK_VIDEO_STREAM.md) to flash the separate ESP32-CAM, run the MJPEG-to-HLS bridge, and set `CAMERA_HLS_URL` in the local robot credentials. The camera feed is not routed through the robot controller. Keep the camera and bridge on a trusted network; a private LAN URL is not remotely reachable from outside that network.
