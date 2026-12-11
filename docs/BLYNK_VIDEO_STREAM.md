# TitanForge Blynk Video Stream

This adds a camera feed to the existing TitanForge Blynk dashboard without replacing the Hexa Commander firmware.

## Hardware roles

- **Hexa Commander ESP32-S3:** remains the robot controller and keeps the existing drive, servo, and safety firmware.
- **ESP32-CAM + OV2640:** separate camera module running `CameraFirmware/`; it serves an MJPEG feed over the local network.
- **HLS bridge:** a separate computer or small server converts the camera's MJPEG feed to an HLS playlist for Blynk's Video Stream widget.

The camera is not wired into the robot controller for this feature. No Gemini service, image recognition, waste classification, or autonomous navigation is included.

## Why there is a bridge

The camera firmware provides `http://CAMERA_IP/stream` as MJPEG. Blynk's Video widget documents an M3U8 playlist as its streaming input. The bridge converts MJPEG to H.264 HLS and serves `camera.m3u8`.

Blynk does not host the video stream itself. The HLS URL must be reachable by the phone running Blynk. A private LAN URL works only when the phone and bridge can reach each other on that network. For remote viewing, use a properly secured private network/VPN or authenticated HTTPS hosting; do not expose the unauthenticated camera or bridge directly to the public internet.

## 1. Flash the ESP32-CAM

1. Confirm the exact ESP32-CAM board variant. `CameraPins.h` currently uses the common AI-Thinker ESP32-CAM pin mapping; clones may differ.
2. Copy `CameraFirmware/include/CameraSecrets.example.h` to `CameraFirmware/include/CameraSecrets.h`.
3. Enter the 2.4 GHz Wi-Fi SSID and password in the local `CameraSecrets.h`.
4. Open the `CameraFirmware` folder in PlatformIO and build/upload the `esp32cam` environment.
5. Open the serial monitor at 115200 baud. Note the printed camera IP.
6. On a device on the same Wi-Fi, test `http://CAMERA_IP/status` and `http://CAMERA_IP/stream`.

Do not commit `CameraSecrets.h`.

## 2. Start the MJPEG-to-HLS bridge

1. Install Docker with Compose on a computer that can reach the ESP32-CAM over the LAN.
2. In `stream-bridge`, copy `.env.example` to `.env`.
3. Set `CAMERA_MJPEG_URL=http://CAMERA_IP/stream` in `.env`.
4. Start it with `docker compose up -d`.
5. Check `http://BRIDGE_IP:8088/health`.
6. The playlist should be at `http://BRIDGE_IP:8088/hls/camera.m3u8`.

The bridge needs a host that remains powered and connected while streaming. HLS introduces a short delay.

## 3. Configure the existing Blynk template

Add two virtual datastreams to the existing **Titan Forge Garbage Robot** template:

| Pin | Name | Type | Widget |
| --- | --- | --- | --- |
| V8 | Camera HLS URL | String | Video Stream |
| V9 | Camera Terminal | String | Terminal |

Assign the Video Stream widget to V8 and the Terminal widget to V9. The existing V0–V7 controls are unchanged.

## 4. Configure the Hexa Commander firmware

Copy the HLS playlist URL into the local `RobotFirmware/include/Credentials.h` as:

```cpp
#define CAMERA_HLS_URL "http://BRIDGE_IP:8088/hls/camera.m3u8"
```

The example credentials template includes a placeholder. On each Blynk connection, the existing robot network task sets the V8 Video Stream widget URL and posts a short message to V9. No camera video is sent through the ESP32-S3 or Blynk Cloud; the widget fetches the HLS stream from the bridge.

If you use a different HLS host or HTTPS URL, place that exact reachable URL in `CAMERA_HLS_URL`.

## Security and limitations

- Keep the camera and bridge on a trusted network.
- The example MJPEG endpoint has no authentication. Do not port-forward it or publish it openly.
- A LAN address is not remotely reachable merely because the Blynk dashboard is cloud-connected.
- The camera and bridge are separate from the robot safety controller. Loss of video must not be treated as a robot stop signal or as proof of robot state.
- This integration has not been tested on the physical camera, bridge host, or Blynk account. Confirm the board pinout and test the video widget before mounting the camera.
