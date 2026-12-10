#pragma once
#include <stdint.h>
#include <stdlib.h>
// Hardware-independent command gate. All timestamps are unsigned rollover-safe.
struct SafetyState {
    bool online=false, armed=false, neutralSeen=false;
    bool moving=false;
    uint32_t lastJoy=0, lastNetwork=0, stopGeneration=0;
    int x=0,y=0;
    int servo[4]={90,90,90,90};
    uint32_t servoSeq[4]={0,0,0,0};
    void stop() {
        armed=false; neutralSeen=false; moving=false; x=y=0;
        ++stopGeneration;
    }
    void offline() { if(online || armed) stop(); online=false; }
    void connected(uint32_t now) { stop(); online=true; lastNetwork=now; }
    void progress(uint32_t now) { if(online) lastNetwork=now; }
    void arm(int value, bool permitted) {
        if(value==0) { stop(); return; }
        if(value!=1 || !online || !permitted || armed) return;
        armed=true; neutralSeen=false; moving=false; x=y=0;
    }
    static bool validAxis(int v) { return v>=0 && v<=255; }
    static int axis(int v) { int d=v-128; return abs(d)<=10 ? 0 : d; }
    void joy(int a,int b,uint32_t now) {
        if(!online || !armed) return;
        if(!validAxis(a) || !validAxis(b)) { stop(); return; }
        a=axis(a); b=axis(b);
        if(!neutralSeen) {
            if(a==0 && b==0) { neutralSeen=true; lastJoy=now; }
            return;
        }
        x=a; y=b; moving=(a!=0 || b!=0); lastJoy=now;
    }
    void mechanism(unsigned i,int angle) {
        if(online && armed && neutralSeen && i<4 && angle>=0 && angle<=180) { servo[i]=angle; ++servoSeq[i]; }
    }
    void expire(uint32_t now,bool wifi,uint32_t joyMs,uint32_t networkMs) {
        if(!wifi || (online && uint32_t(now-lastNetwork)>=networkMs)) { offline(); return; }
        if(armed && moving && uint32_t(now-lastJoy)>=joyMs) stop();
    }
};
struct MotorPair { int left,right; };
inline MotorPair mixDrive(int x,int y,int cap) {
    int l=y+x,r=y-x;
    int peak=abs(l)>abs(r)?abs(l):abs(r);
    if(peak<128) peak=128;
    return {l*cap/peak,r*cap/peak};
}
inline int rampMotor(int current,int target,int step) {
    if((current>0 && target<0)||(current<0 && target>0)) target=0;
    if(target>current) return target-current>step?current+step:target;
    return current-target>step?current-step:target;
}
