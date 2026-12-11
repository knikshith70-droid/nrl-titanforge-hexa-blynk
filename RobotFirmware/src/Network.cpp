#include "Credentials.h" // Blynk macros must precede Blynk headers
#include <WiFi.h>
#include <BlynkSimpleEsp32_SSL.h>
#include <stdlib.h>
#include <errno.h>
#include <cstring>
#include "Shared.h"
#include "HardwareConfig.h"
#ifndef CAMERA_HLS_URL
#define CAMERA_HLS_URL "YOUR_HLS_PLAYLIST_URL"
#endif

static bool parse(const char* s,int& v,int max) {
    if(!s || !*s) return false;
    char* end=nullptr; errno=0; long n=strtol(s,&end,10);
    if(errno || end==s || *end || n<0 || n>max) return false;
    v=int(n); return true;
}
static bool armReportPending=false; // Blynk network task only
// No state sync for any actuator. Cloud-stored values are not motion commands.
BLYNK_CONNECTED() {
    portENTER_CRITICAL(&commandMux); commands.connected(millis()); portEXIT_CRITICAL(&commandMux);
    Blynk.virtualWrite(V6,0);
    Blynk.virtualWrite(V7,"DISARMED - switch ARM on");
    if (strlen(CAMERA_HLS_URL) > 0 && strcmp(CAMERA_HLS_URL, "YOUR_HLS_PLAYLIST_URL") != 0) {
        Blynk.setProperty(V8, "url", CAMERA_HLS_URL);
        Blynk.virtualWrite(V9, "Camera HLS URL configured");
    } else {
        Blynk.virtualWrite(V9, "Camera HLS URL not configured");
    }
}
BLYNK_WRITE(V0) {
    int x=0,y=0; auto a=param.begin(); auto end=param.end();
    bool ok=(a<end) && parse(a.asStr(),x,255);
    if(ok){++a; ok=(a<end) && parse(a.asStr(),y,255);}
    if(ok){++a; ok=!(a<end);}
    portENTER_CRITICAL(&commandMux);
    if(ok) commands.joy(x,y,millis()); else if(commands.armed) commands.stop();
    portEXIT_CRITICAL(&commandMux);
}
BLYNK_WRITE(V6) {
    armReportPending=true;
    int v; bool ok=parse(param.asStr(),v,1);
    portENTER_CRITICAL(&commandMux);
    if(ok) commands.arm(v,hardwareReady && hw::DRIVE_CONFIRMED);
    else commands.stop();
    portEXIT_CRITICAL(&commandMux);
}
static void servoCommand(unsigned i,const char* value){
    int v; if(!hw::SERVOS[i].enabled || !parse(value,v,180)) return;
    if(v<hw::SERVOS[i].minDeg || v>hw::SERVOS[i].maxDeg) return;
    portENTER_CRITICAL(&commandMux); commands.mechanism(i,v); portEXIT_CRITICAL(&commandMux);
}
BLYNK_WRITE(V2){servoCommand(0,param.asStr());}
BLYNK_WRITE(V3){servoCommand(1,param.asStr());}
BLYNK_WRITE(V4){servoCommand(2,param.asStr());}
BLYNK_WRITE(V5){servoCommand(3,param.asStr());}

static void networkTask(void*) {
    WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
    Blynk.config(BLYNK_AUTH_TOKEN); // TLS; never call blocking Blynk.begin in hardware task
    uint32_t retry=millis()-5000, report=0;
    bool previousArmed=false;
    const char* prevStatus=nullptr;
    for(;;){
        uint32_t now=millis();
        if(WiFi.status()!=WL_CONNECTED) {
            loseNetwork(); if(Blynk.connected()) Blynk.disconnect();
        } else {
            // If safety task invalidated session (Wi-Fi loss or stalled network), force fresh login.
            if(Blynk.connected() && !snapshot().online) Blynk.disconnect();
            if(!Blynk.connected()) {
                loseNetwork();
                if(uint32_t(now-retry)>=5000){retry=now; Blynk.connect(1000);}
            }
            if(Blynk.connected()) {
                Blynk.run();
                if(!Blynk.connected()) loseNetwork();
                else {
                    portENTER_CRITICAL(&commandMux); commands.progress(millis()); portEXIT_CRITICAL(&commandMux);
                    auto s=snapshot();
                    const char* status=!hardwareReady?"HARDWARE FAULT":!hw::DRIVE_CONFIRMED?"CONFIG LOCKED":!s.armed?"DISARMED":!s.neutralSeen?"CENTER JOYSTICK":"ARMED";
                    if(uint32_t(millis()-report)>=250 && (armReportPending || status!=prevStatus || s.armed!=previousArmed)) {
                        report=millis(); armReportPending=false; prevStatus=status; previousArmed=s.armed;
                        Blynk.virtualWrite(V7,status);
                        Blynk.virtualWrite(V6,s.armed?1:0);
                    }
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
void startNetwork(){
    if(strcmp(BLYNK_AUTH_TOKEN,"YOUR_DEVICE_AUTH_TOKEN")==0 || strcmp(WIFI_SSID,"YOUR_2_4_GHZ_WIFI")==0){Serial.println("Set credentials; robot stays disarmed");return;}
    WiFi.onEvent([](WiFiEvent_t event){if(event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED || event==ARDUINO_EVENT_WIFI_STA_LOST_IP) loseNetwork();});
    if(xTaskCreatePinnedToCore(networkTask,"blynk",12288,nullptr,1,nullptr,0)!=pdPASS) Serial.println("Network task creation failed; robot stays disarmed");
}
