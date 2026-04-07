#include <zephyr/shell/shell.h>

#include "hil_server.h"

static int cmd_start_hil(const struct shell *sh, size_t argc, char **argv)
{
    if (hilServerStart() == HIL_OK)
    {
        shell_print(sh, "HIL Server started on port %d", HIL_PORT);
    }
    else
    {
        shell_print(sh, "Error");
    }
    return 0;
}

static int cmd_stop_hil(const struct shell *sh, size_t argc, char **argv)
{
    if (hilServerStop() == HIL_OK)
    {
        shell_print(sh, "HIL Server stopped");
    }
    else
    {
        shell_print(sh, "Error");
    }
    return 0;
}

SHELL_CMD_REGISTER(start_hil, NULL, "Start HIL Server", cmd_start_hil);
SHELL_CMD_REGISTER(stop_hil, NULL, "Stop HIL Server", cmd_stop_hil);
