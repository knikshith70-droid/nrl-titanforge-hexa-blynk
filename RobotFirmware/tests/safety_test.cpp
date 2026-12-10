#include "SafetyState.h"
#include "HardwareConfig.h"
#include <cassert>
#include <iostream>
static void armNeutral(SafetyState& s,uint32_t t){s.connected(t); s.arm(1,true); assert(s.armed && !s.neutralSeen); s.joy(128,128,t); assert(s.neutralSeen);}
int main(){
 SafetyState s; assert(!s.armed && !s.online); s.arm(1,true); assert(!s.armed);
 s.connected(10); s.arm(1,false); assert(!s.armed); s.arm(1,true); s.joy(255,255,11); assert(!s.moving); s.joy(128,128,12); assert(s.neutralSeen); s.joy(128,255,13); assert(s.moving); s.joy(128,128,14); assert(!s.moving);
 s.mechanism(0,95); assert(s.servo[0]==95 && s.servoSeq[0]==1); s.arm(0,true); assert(!s.armed && !s.moving); s.mechanism(0,100); assert(s.servoSeq[0]==1);
 armNeutral(s,100); s.joy(255,128,100); s.progress(449); s.expire(449,true,350,500); assert(s.armed); s.expire(450,true,350,500); assert(!s.armed && !s.moving); s.joy(255,128,451); assert(!s.moving);
 armNeutral(s,1000); s.joy(128,255,1000); s.expire(1010,false,350,500); assert(!s.online && !s.armed);
 armNeutral(s,2000); s.expire(2500,true,350,500); assert(!s.online && !s.armed);
 armNeutral(s,3000); s.joy(256,128,3010); assert(!s.armed); s.connected(3020); assert(!s.armed && !s.neutralSeen);
 armNeutral(s,UINT32_MAX-100); s.joy(128,255,UINT32_MAX-100); s.progress(250); s.expire(250,true,350,500); assert(!s.armed);
 for(int x=-128;x<=127;x++) for(int y=-128;y<=127;y++){auto m=mixDrive(x,y,hw::MAX_PWM);assert(abs(m.left)<=hw::MAX_PWM && abs(m.right)<=hw::MAX_PWM);}
 auto f=mixDrive(0,127,90);assert(f.left>0 && f.right==f.left);auto turn=mixDrive(127,0,90);assert(turn.left>0&&turn.right==-turn.left);
 assert(rampMotor(0,90,4)==4);assert(rampMotor(3,-90,4)==0);assert(rampMotor(0,-90,4)==-4);
 std::cout<<"PASS: startup, config lock, neutral gate, release, servo gate, disarm, joystick timeout, wifi loss, network stall, malformed command, reconnect, rollover, 65536 mixer cases and ramp reversal\n";
}
