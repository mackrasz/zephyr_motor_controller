#include "utils_observer.h"

static volatile float _angle = 0;
static volatile float _speed = 0;
static volatile float _dt = 0.5e-3;
static volatile float _Ke = 0.01;
static volatile float _damping = 60;

void observerInit(float dt)
{
	_dt = dt;
	_angle = 0;
	_speed = 0;
}

void observerStep(int32_t encoder)
{
	float angle_pred = _angle + _speed*_dt;
	float speed_pred = _speed*(1.0-_damping*_dt);

	float angle_err = ((float)(encoder))/3600.0 - _angle;

	_angle = angle_pred + _Ke*angle_err;
	_speed = speed_pred + _Ke*angle_err/_dt;
}

float observerGetAngle()
{
	return _angle;
}

float observerGetSpeed()
{
	return _speed;
}

void observerSetGain(float gain)
{
	_Ke = gain;
}

void observerSetDamping(float damping)
{
	_damping = damping;
}

void observerReset()
{
	_angle = 0;
	_speed = 0;
}