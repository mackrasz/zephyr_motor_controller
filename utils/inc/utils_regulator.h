/*
 * utils_regulator.h
 *
 *  Created on: Feb 15, 2026
 *      Author: krasz
 */

 #ifndef _UTILS_REGULATOR_H
 #define _UTILS_REGULATOR_H

#include <stdint.h>

typedef struct
{
	void 	(*reset)(void*);
	float 	(*getOutput)(void*);
	void 	(*step)(void*, float, float, float);
	void 	(*setTarget)(void*, float);
	void	(*setParams)(void*, float*);
} RegulatorMethods_t;

typedef struct
{
	float duty;
} RegulatorDirectAttr_t;

typedef struct
{
	float target;
	float kp;
	float kd;
	float ki;
	float ep;
	float ed;
	float ei;
} RegulatorPIDAttr_t;

void regulatorDirectInit(RegulatorDirectAttr_t* attr, RegulatorMethods_t* methods);
void regulatorPIDSpeedInit(RegulatorPIDAttr_t* attr, RegulatorMethods_t* methods);

#endif