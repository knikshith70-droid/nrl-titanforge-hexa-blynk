#include <Arduino.h>
#include <WiFi.h>
#include <HexaDCMotor.h>
#include <HexaServo.h>
#include <RobotConfig.h> // original hardware-only robotHardwareBegin(), not NRL.h
#include "HardwareConfig.h"
#include "Shared.h"
#include <math.h>

portMUX_TYPE commandMux=portMUX_INITIALIZER_UNLOCKED;
SafetyState commands;
bool hardwareReady=false; // written before network starts, never changes afterwards
static HexaDCMotor left({.dirPin=hw::LEFT_DIR,.pwmPin=hw::LEFT_PWM,.flipped=hw::LEFT_FLIPPED,.minDrive=0});
static HexaDCMotor right({.dirPin=hw::RIGHT_DIR,.pwmPin=hw::RIGHT_PWM,.flipped=hw::RIGHT_FLIPPED,.minDrive=0});
static HexaServoConfig servoCfg(unsigned i){
    // Keep original electrical angle mapping, clamp mechanical travel in the application.
    HexaServoConfig c{}; c.signalPin=hw::SERVO_PINS[i]; c.startAngle=hw::SERVOS[i].startDeg; c.settleMs=0; return c;
}
static HexaServo s1(servoCfg(0)),s2(servoCfg(1)),s3(servoCfg(2)),s4(servoCfg(3));
static HexaServo* servos[]={&s1,&s2,&s3,&s4};
static bool servoReady[4]={};
static float servoTarget[4]={};
static uint32_t appliedSeq[4]={};
static uint32_t stopGen=0;
static int outL=0,outR=0;
static void stopDrive(){left.stop();right.stop();outL=outR=0;}

void setup(){
    robotHardwareBegin(); // original required JTAG/board initialization, must be first
    Serial.begin(115200);
    bool l=left.begin(),r=right.begin();
    stopDrive(); hardwareReady=l && r;
    // No servo PWM until an enabled channel receives a new command while armed.
    botLed.setSolid(255,0,0); botLed.tick(millis());
    if(botOled.isReady()) {botOled.clearDisplay();botOled.setCursor(0,0);botOled.print("TITAN FORGE");botOled.setCursor(0,16);botOled.print("BLYNK - DISARMED");botOled.display();}
    Serial.printf("HEXA Blynk: motors %s; drive config %s\n",hardwareReady?"ready":"fault",hw::DRIVE_CONFIRMED?"confirmed":"locked");
    startNetwork();
}
void loop(){
    static TickType_t next=xTaskGetTickCount();
    bool wifi=WiFi.status()==WL_CONNECTED;
    portENTER_CRITICAL(&commandMux);
    uint32_t now=millis();
    commands.expire(now,wifi,hw::JOYSTICK_TIMEOUT_MS,hw::NETWORK_TIMEOUT_MS);
    auto s=commands;
    portEXIT_CRITICAL(&commandMux);
    bool stopped=s.stopGeneration!=stopGen;
    if(stopped || !s.armed || !s.online || !s.neutralSeen || !hardwareReady || !hw::DRIVE_CONFIRMED){
        stopDrive();
        // Discard queued servo requests, freeze at last commanded angle. Holding is intentional.
        for(unsigned i=0;i<4;++i){appliedSeq[i]=s.servoSeq[i];if(servoReady[i]) servoTarget[i]=servos[i]->getPosition();}
    } else {
        if(!s.moving) stopDrive(); // joystick release: bypass ramp for immediate coast stop
        else {
            auto target=mixDrive(s.x,s.y,hw::MAX_PWM);
            outL=rampMotor(outL,target.left,hw::RAMP_STEP);outR=rampMotor(outR,target.right,hw::RAMP_STEP);
            left.setSpeed(outL);right.setSpeed(outR);
        }
        for(unsigned i=0;i<4;++i){
            if(!hw::SERVOS[i].enabled) continue;
            if(s.servoSeq[i]!=appliedSeq[i]){
                appliedSeq[i]=s.servoSeq[i];
                if(!servoReady[i]){
                    servoReady[i]=servos[i]->begin(); // first deliberate command moves to calibrated start
                    if(!servoReady[i]){portENTER_CRITICAL(&commandMux);commands.stop();portEXIT_CRITICAL(&commandMux);stopDrive();break;}
                }
                servoTarget[i]=s.servo[i];
            }
            if(servoReady[i]){
                float current=servos[i]->getPosition();
                float step=hw::SERVOS[i].rate*hw::CONTROL_MS/1000.0f;
                float delta=servoTarget[i]-current;
                if(fabsf(delta)>0.001f) servos[i]->setPosition(current+fmaxf(-step,fminf(step,delta)));
            }
        }
    }
    stopGen=s.stopGeneration;
    HexaServo::tickAll(now); // original held-PWM maintenance, not controller-dependent
    static bool wasArmed=false;
    if(s.armed!=wasArmed){wasArmed=s.armed;botLed.setSolid(s.armed?0:255,s.armed?255:0,0);}
    botLed.tick(now);
    vTaskDelayUntil(&next,pdMS_TO_TICKS(hw::CONTROL_MS));
}
