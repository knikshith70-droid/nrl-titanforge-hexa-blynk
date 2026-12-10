#pragma once
#include "BoardPins.h" // Original, unmodified NRL SDK 1.5.0 pin map.
#include <stdint.h>
namespace hw {
constexpr int LEFT_DIR=MOTOR_L_DIR, LEFT_PWM=MOTOR_L_PWM;
constexpr int RIGHT_DIR=MOTOR_R_DIR, RIGHT_PWM=MOTOR_R_PWM;
constexpr int SERVO_PINS[4]={SERVO_1,SERVO_2,SERVO_3,SERVO_4};
static_assert(LEFT_DIR==5 && LEFT_PWM==10 && RIGHT_DIR==11 && RIGHT_PWM==12, "Unexpected SDK pin map");
static_assert(SERVO_1==39 && SERVO_2==40 && SERVO_3==41 && SERVO_4==42, "Unexpected SDK servo map");
// These are commissioning choices, NOT verified physical motor directions.
constexpr bool DRIVE_CONFIRMED=false; // change to true only after reading README safety checklist
constexpr bool LEFT_FLIPPED=true, RIGHT_FLIPPED=false;
constexpr int MAX_PWM=90; // 35% of 255; keep low initially
constexpr int RAMP_STEP=4; // per 10ms control tick
constexpr uint32_t CONTROL_MS=10, JOYSTICK_TIMEOUT_MS=350, NETWORK_TIMEOUT_MS=500;
struct ServoSetup { bool enabled; int minDeg, maxDeg, startDeg; float rate; };
// Native driver uses 0..180 degrees; enabled=false until calibrated individually.
// These examples are not measured limits. Enable S1/S2 only after removing load/supporting arm.
constexpr ServoSetup SERVOS[4]={
    {false, 80, 100, 90, 35}, // S1 lift
    {false, 80, 100, 90, 35}, // S2 grip
    {false, 80, 100, 90, 35}, // S3 optional
    {false, 80, 100, 90, 35}  // S4 optional
};
constexpr bool validServo(ServoSetup s) { return s.minDeg>=0 && s.maxDeg<=180 && s.minDeg<=s.startDeg && s.startDeg<=s.maxDeg && s.rate>0 && s.rate<=180; }
static_assert(validServo(SERVOS[0]) && validServo(SERVOS[1]) && validServo(SERVOS[2]) && validServo(SERVOS[3]), "Invalid servo configuration");
static_assert(MAX_PWM>0 && MAX_PWM<=255 && RAMP_STEP>0 && RAMP_STEP<=MAX_PWM, "Invalid PWM cap/ramp");
}
