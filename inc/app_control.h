#ifndef _APP_CONTROL_H
#define _APP_CONTROL_H

void appControlInit();
void appControlNotify();
void appControlSetRegulatorDirect();
void appControlSetRegulatorPIDSpeed();
void appControlSetTarget(float target);
void appControlObserverReset();
void appControlObserverSetGain(float gain);
void appControlObserverSetDamping(float damping);
void appControlSetPIDGains(float kp, float ki, float kd);

#endif