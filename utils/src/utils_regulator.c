/*
 * utils_regulator.c
 *
 *  Created on: Feb 15, 2026
 *      Author: krasz
 */

#include "utils_regulator.h"


/*----------------------------------Direct regulator-------------------------------*/
static void regulatorDirectReset(void* attr)
{
	RegulatorDirectAttr_t* this = (RegulatorDirectAttr_t*)attr;
	this->duty = 0.0;
}

static float regulatorDirectGetOutput(void* attr)
{
	RegulatorDirectAttr_t* this = (RegulatorDirectAttr_t*)attr;
	return this->duty;
}

static void regulatorDirectStep(void* attr, float angle, float speed, float dt)
{

}

static void regulatorDirectSetTarget(void* attr, float target)
{
	RegulatorDirectAttr_t* this = (RegulatorDirectAttr_t*)attr;

	if (target>1.0)
	{
		target = 1.0;
	}
	else if (target<-1.0)
	{
		target = -1.0;
	}
	this->duty = target;
}

static void regulatorDirectSetParams(void* attr, float* target)
{

}

void regulatorDirectInit(RegulatorDirectAttr_t* attr, RegulatorMethods_t* methods)
{
	methods->getOutput = regulatorDirectGetOutput;
	methods->reset = regulatorDirectReset;
	methods->setParams = regulatorDirectSetParams;
	methods->setTarget = regulatorDirectSetTarget;
	methods->step = regulatorDirectStep;

	methods->reset((void*)attr);
}
/*----------------------------------------------------------------------------------*/

/*----------------------------------PID speed---------------------------------------*/
static void regulatorPIDSpeedReset(void* attr)
{
	RegulatorPIDAttr_t* this = (RegulatorPIDAttr_t*)attr;

	this->ei = 0.0;
	this->ep = 0.0;
	this->ed = 0.0;
	this->target = 0.0;
}

static float regulatorPIDSpeedGetOutput(void* attr)
{
	RegulatorPIDAttr_t* this = (RegulatorPIDAttr_t*)attr;
	return (this->kp*this->ep) + (this->kd*this->ed) + (this->ki * this->ei);
}

static void regulatorPIDSpeedStep(void* attr, float angle, float speed, float dt)
{
	RegulatorPIDAttr_t* this = (RegulatorPIDAttr_t*)attr;
	float e = this->target - speed;
	this->ed = (e-this->ep)/dt;
	this->ei = this->ei + e*dt;
	this->ep = e;
}

static void regulatorPIDSpeedSetTarget(void* attr, float target)
{
	RegulatorPIDAttr_t* this = (RegulatorPIDAttr_t*)attr;
	this->target = target;
}

static void regulatorPIDSpeedSetParams(void* attr, float* target)
{
	RegulatorPIDAttr_t* this = (RegulatorPIDAttr_t*)attr;
	this->kp = target[0];
	this->kd = target[1];
	this->ki = target[2];
	
	this->ei = 0.0;
}


void regulatorPIDSpeedInit(RegulatorPIDAttr_t* attr, RegulatorMethods_t* methods)
{
	methods->getOutput = regulatorPIDSpeedGetOutput;
	methods->reset = regulatorPIDSpeedReset;
	methods->setParams = regulatorPIDSpeedSetParams;
	methods->setTarget = regulatorPIDSpeedSetTarget;
	methods->step = regulatorPIDSpeedStep;

	attr->kp = 3.0;
	attr->kd = 0.3;
	attr->ki = 5.0;

	methods->reset((void*)attr);
}
/*-----------------------------------------------------------------------------------*/
