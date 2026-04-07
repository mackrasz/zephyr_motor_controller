#include <zephyr/kernel.h>

#include "app_control.h"
#include "app_loop.h"
#include "app_net_management.h"

#include "hil_server.h"

static void _loop_callback()
{
    appControlNotify();
}

int main(void)
{
    appNetManagementStart();
    appControlInit();
    appLoopInit();
    appLoopRegisterCallback(_loop_callback);

    hilServerStart();

    while(1)
    {
        k_sleep(K_FOREVER);
    }
}