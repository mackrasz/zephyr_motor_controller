/*
 * utils_observer.h
 *
 *  Created on: Feb 14, 2026
 *      Author: krasz
 */

#ifndef _UTILS_OBSERVER_H_
#define _UTILS_OBSERVER_H_

#include <stdint.h>

void observerInit(float dt);
void observerStep(int32_t encoder);
float observerGetAngle();
float observerGetSpeed();
void observerSetGain(float gain);
void observerReset();
void observerSetDamping(float damping);

#endif /* UTILS_OBSERVER_H_ */
