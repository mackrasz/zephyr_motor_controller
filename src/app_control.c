#include <zephyr/kernel.h>

#include "app_control.h"

#include "hil_server.h"
#include "utils_observer.h"
#include "utils_regulator.h"

#include "threads_config.h"


#define LOOP_TX_TIMER_EVENT BIT(0)
#define DEFAULT_REGULATOR_TARGET 0.5f

static K_THREAD_STACK_DEFINE(loop_tx_thread_stack, LOOP_TX_THREAD_STACK_SIZE);
static struct k_thread loop_tx_thread;
static struct k_event loop_tx_event;
K_MUTEX_DEFINE(regulator_mutex);

static RegulatorPIDAttr_t regulatorPID;
static RegulatorMethods_t regulatorPIDMethods;

static RegulatorDirectAttr_t regulatorDirect;
static RegulatorMethods_t regulatorDirectMethods;

static void* regulator_handle;
static RegulatorMethods_t* regulatorMethods;

static void _set_active_regulator(void *handle, RegulatorMethods_t *methods)
{
    regulator_handle = handle;
    regulatorMethods = methods;
    regulatorMethods->reset(regulator_handle);
    regulatorMethods->setTarget(regulator_handle, DEFAULT_REGULATOR_TARGET);
}

static void _loop_tx_thread_entry(void *unused1, void *unused2, void *unused3)
{
    HIL_Data_Control_t data={
        .duty = 10,
        .observed_angle = 0,
        .observed_speed = 0
    };

    observerInit(2e-3);
    regulatorPIDSpeedInit(&regulatorPID, &regulatorPIDMethods);
    regulatorPID.kp = 0.1;
    regulatorPID.ki = 0.01;
    regulatorPID.kd = 0.0;

    regulatorDirectInit(&regulatorDirect, &regulatorDirectMethods);

    k_mutex_lock(&regulator_mutex, K_FOREVER);
    _set_active_regulator((void*)(&regulatorDirect), &regulatorDirectMethods);
    k_mutex_unlock(&regulator_mutex);

    while (1)
    {
        k_event_wait(&loop_tx_event, LOOP_TX_TIMER_EVENT, true, K_FOREVER);
        k_mutex_lock(&regulator_mutex, K_FOREVER);
        
        data.duty = (int)(1000*regulatorMethods->getOutput(regulator_handle));
        data.observed_angle = (int)(observerGetAngle()*100000);
        data.observed_speed = (int)(observerGetSpeed()*100000);

        if (hilServerSend(data) == HIL_OK)
        {
            HIL_Data_Observation_t obs;
            if (hilServerReceive(&obs) == HIL_OK)
            {
                observerStep(obs.encoder_cnt);
                regulatorMethods->step(regulator_handle, observerGetAngle(), observerGetSpeed(), 2e-3);
            }
        }

        k_mutex_unlock(&regulator_mutex);
    }
}

void appControlInit()
{
    k_event_init(&loop_tx_event);
    k_thread_create(&loop_tx_thread,
            loop_tx_thread_stack,
            K_THREAD_STACK_SIZEOF(loop_tx_thread_stack),
            _loop_tx_thread_entry,
            NULL,
            NULL,
            NULL,
            LOOP_TX_THREAD_PRIORITY,
            0,
            K_NO_WAIT);
}

void appControlNotify()
{
    k_event_post(&loop_tx_event, LOOP_TX_TIMER_EVENT);
}

void appControlSetRegulatorDirect()
{
    k_mutex_lock(&regulator_mutex, K_FOREVER);
    _set_active_regulator((void*)(&regulatorDirect), &regulatorDirectMethods);
    k_mutex_unlock(&regulator_mutex);
}

void appControlSetRegulatorPIDSpeed()
{
    k_mutex_lock(&regulator_mutex, K_FOREVER);
    _set_active_regulator((void*)(&regulatorPID), &regulatorPIDMethods);
    k_mutex_unlock(&regulator_mutex);
}

void appControlSetTarget(float target)
{
    k_mutex_lock(&regulator_mutex, K_FOREVER);

    if ((regulator_handle != NULL) && (regulatorMethods != NULL) && (regulatorMethods->setTarget != NULL))
    {
        regulatorMethods->setTarget(regulator_handle, target);
    }

    k_mutex_unlock(&regulator_mutex);
}

void appControlObserverReset()
{
    k_mutex_lock(&regulator_mutex, K_FOREVER);
    observerReset();
    k_mutex_unlock(&regulator_mutex);
}

void appControlObserverSetGain(float gain)
{
    k_mutex_lock(&regulator_mutex, K_FOREVER);
    observerSetGain(gain);
    k_mutex_unlock(&regulator_mutex);
}


void appControlObserverSetDamping(float damping)
{
    k_mutex_lock(&regulator_mutex, K_FOREVER);
    observerSetDamping(damping);
    k_mutex_unlock(&regulator_mutex);
}

void appControlSetPIDGains(float kp, float ki, float kd)
{
    k_mutex_lock(&regulator_mutex, K_FOREVER);

    if ((regulator_handle != NULL) && (regulatorMethods != NULL) && (regulatorMethods->setParams != NULL))
    {
        float params[3] = {kp, kd, ki};
        regulatorMethods->setParams(regulator_handle, params);
    }

    k_mutex_unlock(&regulator_mutex);
}