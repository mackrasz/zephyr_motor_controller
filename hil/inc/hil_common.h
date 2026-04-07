#ifndef _HIL_COMMON_H
#define _HIL_COMMON_H

#define HIL_PORT 1234

typedef enum 
{
    HIL_OK = 0,
    HIL_ERR = 1
} HIL_Status;

typedef struct
{
    int encoder_cnt;
} HIL_Data_Observation_t;

typedef struct
{
    int duty;
    int observed_angle;
    int observed_speed;
} HIL_Data_Control_t;

#endif