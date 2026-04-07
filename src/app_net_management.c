#include "app_net_management.h"

#include <zephyr/net/ethernet_mgmt.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>

#include "hil_server.h"

static struct net_mgmt_event_callback mgmt_cb;

static void net_mgmt_event_handler(struct net_mgmt_event_callback *cb,
                   long long unsigned mgmt_event, struct net_if *iface)
{
    if (mgmt_event == NET_EVENT_IF_UP) 
    {
        hilServerStart();
    } 
    else if (mgmt_event == NET_EVENT_IF_DOWN) 
    {
        hilServerStop();
    }
}

void appNetManagementStart()
{
    net_mgmt_init_event_callback(&mgmt_cb, net_mgmt_event_handler,
                     NET_EVENT_IF_UP |
                     NET_EVENT_IF_DOWN);
    net_mgmt_add_event_callback(&mgmt_cb);
}