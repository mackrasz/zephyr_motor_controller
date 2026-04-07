#include <stdlib.h>

#include <zephyr/shell/shell.h>

#include "app_control.h"


static int cmd_regulator_direct(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	appControlSetRegulatorDirect();
	shell_print(sh, "Active regulator set to direct");

	return 0;
}

static int cmd_regulator_pid_speed(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	appControlSetRegulatorPIDSpeed();
	shell_print(sh, "Active regulator set to pid_speed");

	return 0;
}

static int cmd_regulator_target(const struct shell *sh, size_t argc, char **argv)
{
	char *end_ptr;
	float target;

	if (argc != 2)
	{
		shell_error(sh, "Usage: regulator_target <value>");
		return -EINVAL;
	}

	target = strtof(argv[1], &end_ptr);
	if ((end_ptr == argv[1]) || (*end_ptr != '\0'))
	{
		shell_error(sh, "Invalid target value: %s", argv[1]);
		return -EINVAL;
	}

	appControlSetTarget(target);
	shell_print(sh, "Regulator target set to %s", argv[1]);

	return 0;
}

static int cmd_observer_reset(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	appControlObserverReset();
	shell_print(sh, "Observer reset completed");

	return 0;
}

static int cmd_observer_gain(const struct shell *sh, size_t argc, char **argv)
{
	char *end_ptr;
	float gain;

	if (argc != 2)
	{
		shell_error(sh, "Usage: observer_gain <value>");
		return -EINVAL;
	}

	gain = strtof(argv[1], &end_ptr);
	if ((end_ptr == argv[1]) || (*end_ptr != '\0'))
	{
		shell_error(sh, "Invalid gain value: %s", argv[1]);
		return -EINVAL;
	}

	appControlObserverSetGain(gain);
	shell_print(sh, "Observer gain set to %s", argv[1]);

	return 0;
}

static int cmd_observer_damping(const struct shell *sh, size_t argc, char **argv)
{
	char *end_ptr;
	float damping;

	if (argc != 2)
	{
		shell_error(sh, "Usage: observer_damping <value>");
		return -EINVAL;
	}

	damping = strtof(argv[1], &end_ptr);
	if ((end_ptr == argv[1]) || (*end_ptr != '\0'))
	{
		shell_error(sh, "Invalid damping value: %s", argv[1]);
		return -EINVAL;
	}

	appControlObserverSetDamping(damping);
	shell_print(sh, "Observer damping set to %s", argv[1]);

	return 0;
}

static int cmd_pid_gains(const struct shell *sh, size_t argc, char **argv)
{
    char *end_ptr;
    float kp, ki, kd;

    if (argc != 4)
    {
        shell_error(sh, "Usage: pid_gains <kp> <ki> <kd>");
        return -EINVAL;
    }

    kp = strtof(argv[1], &end_ptr);
    if ((end_ptr == argv[1]) || (*end_ptr != '\0'))
    {
        shell_error(sh, "Invalid kp value: %s", argv[1]);
        return -EINVAL;
    }

    ki = strtof(argv[2], &end_ptr);
    if ((end_ptr == argv[2]) || (*end_ptr != '\0'))
    {
        shell_error(sh, "Invalid ki value: %s", argv[2]);
        return -EINVAL;
    }

    kd = strtof(argv[3], &end_ptr);
    if ((end_ptr == argv[3]) || (*end_ptr != '\0'))
    {
        shell_error(sh, "Invalid kd value: %s", argv[3]);
        return -EINVAL;
    }

    appControlSetPIDGains(kp, ki, kd);
    shell_print(sh, "PID gains set to kp=%s, ki=%s, kd=%s", argv[1], argv[2], argv[3]);

    return 0;
}

SHELL_CMD_REGISTER(regulator_direct, NULL, "Set direct regulator", cmd_regulator_direct);
SHELL_CMD_REGISTER(regulator_pid_speed, NULL, "Set PID speed regulator", cmd_regulator_pid_speed);
SHELL_CMD_REGISTER(regulator_target, NULL, "Set regulator target", cmd_regulator_target);
SHELL_CMD_REGISTER(observer_reset, NULL, "Reset observer state", cmd_observer_reset);
SHELL_CMD_REGISTER(observer_gain, NULL, "Set observer gain", cmd_observer_gain);
SHELL_CMD_REGISTER(observer_damping, NULL, "Set observer damping", cmd_observer_damping);
SHELL_CMD_REGISTER(pid_gains, NULL, "Set PID gains", cmd_pid_gains);
