#ifndef _HIL_SERVER_H
#define _HIL_SERVER_h

#include <stdint.h>
#include "hil_common.h"

HIL_Status hilServerStart();
HIL_Status hilServerStop();
HIL_Status hilServerSend(HIL_Data_Control_t data);
HIL_Status hilServerReceive(HIL_Data_Observation_t* data);

#endif