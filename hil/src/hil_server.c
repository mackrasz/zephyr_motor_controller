#include "hil_server.h"

#include <zephyr/kernel.h>
#include <zephyr/posix/sys/socket.h>
#include <zephyr/posix/unistd.h>
#include <string.h>
#include <poll.h>

#include "threads_config.h"

#define SERVER_TX_QUEUE_LEN 1

static K_THREAD_STACK_DEFINE(_server_stack, SERVER_STACK_SIZE);
static struct k_thread _server_thread;
K_MSGQ_DEFINE(_serverTxQueue, sizeof(HIL_Data_Control_t), SERVER_TX_QUEUE_LEN, 4);
K_MSGQ_DEFINE(_serverRxQueue, sizeof(HIL_Data_Observation_t), SERVER_TX_QUEUE_LEN, 4);

typedef enum
{
	INIT = 0,
	RUNNING = 1,
	STOP = 2,
	STOPPED = 3,
} ServerState_t;

static struct k_event _serverRestart;
static ServerState_t _serverState = INIT;

static int _initSocket();

static void _handleServer()
{
	int sock;

	sock = _initSocket();

	if (sock < 0)
	{
		_serverState = STOPPED;
		printk("Can't create TCP server.\r\n");
		return;
	}

	printk("TCP server listening on port %d\n", HIL_PORT);
	_serverState = RUNNING;

	struct pollfd fds[1];
	fds[0].fd = sock;
	fds[0].events = POLLIN;

	while (_serverState == RUNNING)
	{
		int ret = poll(fds, 1, 1000);
		if (ret < 0) 
		{
			printk("Poll error\n");
			break;
		}

		if (ret == 0) 
		{
			continue;
		}

		if (fds[0].revents & POLLIN) 
		{
			int client = accept(sock, NULL, NULL);
			if (client < 0) 
			{
				printk("accept error\n");
				break;
			}

			printk("Client connected\n");

			while (_serverState == RUNNING)
			{
				HIL_Data_Control_t data;
				int ret = k_msgq_get(&_serverTxQueue, &data, K_MSEC(10));
				int len;

				if (ret != 0)
				{
					continue;
				}

				len = send(client, &data, sizeof(data), 0);
				if (len < 0)
				{
					break;
				}

				int rx_len = recv(client, &data, sizeof(HIL_Data_Observation_t), 0);
				if (rx_len > 0)
				{
					HIL_Data_Observation_t rx_data;
					memcpy(&rx_data, &data, sizeof(HIL_Data_Observation_t));
					k_msgq_put(&_serverRxQueue, &rx_data, K_NO_WAIT);
				}
				else if (rx_len < 0)
				{
					break;
				}
			}

			close(client);
			printk("Client disconnected\n");
		}
	}

	if (sock>0)
	{
		close(sock);
	}
	_serverState = STOPPED;
	printk("TCP server stopped.\r\n");
}

static void _serverThreadEntry(void *unused1, void *unused2, void *unused3)
{
	while (true) 
    {
		_handleServer();
		k_event_wait(&_serverRestart, 1, true, K_FOREVER);
	}
}

HIL_Status hilServerStart()
{
	if (_serverState == INIT)
	{
		k_event_init(&_serverRestart);
		k_tid_t thread_id = k_thread_create(&_server_thread,
						_server_stack,
						K_THREAD_STACK_SIZEOF(_server_stack),
						_serverThreadEntry,
						NULL,
						NULL,
						NULL,
						SERVER_THREAD_PRIORITY,
						0,
						K_NO_WAIT);

		return thread_id != NULL ? HIL_OK : HIL_ERR;
	}
	else if (_serverState == STOPPED)
	{
		k_event_post(&_serverRestart, 1);
		return HIL_OK;
	}
	else
	{
		return HIL_ERR;
	}
	
}

HIL_Status hilServerStop()
{
	if (_serverState == RUNNING)
	{
		_serverState = STOP;
		return HIL_OK;
	}
	else
	{
		return HIL_ERR;
	}
}

HIL_Status hilServerSend(HIL_Data_Control_t data)
{
	if (_serverState != RUNNING)
	{
		return HIL_ERR;
	}

	return k_msgq_put(&_serverTxQueue, &data, K_NO_WAIT) == 0 ? HIL_OK : HIL_ERR;
}

HIL_Status hilServerReceive(HIL_Data_Observation_t* data)
{
	if (_serverState != RUNNING)
	{
		return HIL_ERR;
	}

	return k_msgq_get(&_serverRxQueue, data, K_MSEC(1)) == 0 ? HIL_OK : HIL_ERR;
}

static int _initSocket()
{
	int sock;
	struct sockaddr_in addr;

	sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

	if (sock < 0)
	{
		return -1;
	}

	addr.sin_family = AF_INET;
	addr.sin_port = htons(HIL_PORT);
	addr.sin_addr.s_addr = INADDR_ANY;

	if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0)
	{
		return -1;
	}

	if (listen(sock, 1) < 0)
	{
		return -1;
	}

	return sock;
}