#ifndef _APP_LOOP_H
#define _APP_LOOP_H

void appLoopInit();
void appLoopRegisterCallback(void (*callback)(void));

#endif