/********************************************************************

Copyright (c) 2004

Module Name:

	fdtread.c

Abstract:

	BACnet BBMD
	Query for foreign device table and display.

Author:

	Tom Pacheco     August 24, 2004
	Energy Management of New England, Inc.

Revision History:

********************************************************************/

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>
#include "../include/bvll.h"

#pragma comment(lib, "Ws2_32.lib")

typedef struct sockaddr SA, *PSA;

#define VERSION "0.5.0"

void usage(char *progname);
void version(char *progname);
int fdtreq(SOCKET *m_socket, PSA client, int client_len);
void read_fdt(void *buffer);
void b_result(void *buffer);
int sock_error_exit(char *label);
void print_fdt(struct bvll_fd *fdt, int count);

void usage(char *progname)
{

	fprintf(stderr,
			"\nUsage:  %s server [-p port] [-l localport] [-w timeout]\n"
			"       server      The IP address or name of server\n"
			"    -p port        The port the server is listening on [47808]\n"
			"    -l localport   The local port to use\n"
			"    -w timeout     Timeout in milliseconds to wait for reply\n",
			progname);

	WSACleanup();
	exit(1);
}

void version(char *progname)
{

	fprintf(stderr, "%s\nVersion\t%s\n", progname, VERSION);
	WSACleanup();
	exit(1);
}

int sock_error_exit(char *label)
{
	fprintf(stderr, "%s: Error #%d\n", label, WSAGetLastError());
	WSACleanup();
	return 0;
}

int main(int argc, char **argv)
{

	WSADATA m_wsaData;
	SOCKET m_socket;
	struct sockaddr_in client;
	char *server_name = "localhost";
	unsigned short server_port = BVLC_PORT;
	unsigned short local_port = 0;
	int i;
	int retval;

	DWORD rtimeo = 5000;

	if (argc > 1)
	{
		for (i = 1; i < argc; i++)
		{
			if ((argv[i][0] == '-') || (argv[i][0] == '/'))
			{
				switch (tolower(argv[i][1]))
				{
				case 'p':
					if (argv[i][2])
						server_port = atoi(&argv[i][2]);
					else
						server_port = atoi(argv[++i]);
					break;
				case 'l':
					if (argv[i][2])
						local_port = atoi(&argv[i][2]);
					else
						local_port = atoi(argv[++i]);
					break;
				case 'w':
					if (argv[i][2])
						rtimeo = atoi(&argv[i][2]);
					else
						rtimeo = atoi(argv[++i]);
					break;
				case 'v':
					version(argv[0]);
					break;
				default:
					usage(argv[0]);
					break;
				}
			}
			else
			{
				server_name = argv[i];
			}
		}
	}
	else
	{
		usage(argv[0]);
	}

	///

	retval = WSAStartup(0x202, &m_wsaData);
	if (retval == SOCKET_ERROR)
		fprintf(stderr, "WSAStartup failed: %d\n", WSAGetLastError());

	m_socket = socket(AF_INET, SOCK_DGRAM, 0);
	if (m_socket == INVALID_SOCKET)
	{
		fprintf(stderr, "Error Opening socket: %d\n", WSAGetLastError());
	}

	retval = setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, (char *)&rtimeo, sizeof(DWORD));
	if (retval == SOCKET_ERROR)
	{
		fprintf(stderr, "Error Setting Timeout\n");
	}

	memset(&client, 0, sizeof(client));
	client.sin_family = AF_INET;

	if (local_port > 0)
	{
		client.sin_addr.s_addr = INADDR_ANY;
		client.sin_port = htons(local_port);

		retval = bind(m_socket, (PSA)&client, sizeof(client));
		if (retval == SOCKET_ERROR)
		{
			sock_error_exit("Bind failed");
		}
	}

	client.sin_addr.s_addr = inet_addr(server_name);
	client.sin_port = htons(server_port);

	///
	fdtreq(&m_socket, (PSA)&client, sizeof(client));

	closesocket(m_socket);
	WSACleanup();

	return 0;
}

int fdtreq(SOCKET *m_socket, PSA client, int client_len)
{

	char buffer[2048];
	struct bvll_header *bvll = (struct bvll_header *)buffer;

	int retval;
	int flags = 0;

	bvll->type = BVLC_TYPE;
	bvll->function = BVLC_READ_FDT;
	bvll->length = htons(sizeof(struct bvll_header));

	retval = sendto(*m_socket, (char *)bvll, sizeof(struct bvll_header), 0, client, client_len);
	if (retval == SOCKET_ERROR)
	{
		sock_error_exit("sendto() failed");
	}

	retval = recvfrom(*m_socket, buffer, sizeof(buffer), flags, NULL, NULL);

	if (retval == SOCKET_ERROR)
	{
		int err = WSAGetLastError();
		if ((err != WSAEMSGSIZE) && (flags == MSG_PEEK))
		{
			fprintf(stderr, "recv() failed: Error #%d\n", err);
			return -1;
		}
		if (err == WSAETIMEDOUT)
		{
			fprintf(stderr, "Request timed out\n");
		}
	}
	if (retval == 0)
	{
		fprintf(stderr, "An error occurred\n");
		return -1;
	}
	switch (bvll->function)
	{
	case BVLC_RESULT:
		b_result(buffer);
		break;
	case BVLC_READ_FDT_ACK:
		read_fdt(buffer);
		break;
	}
	return 0;
}

void read_fdt(void *buffer)
{
	struct bvll_fdt *fdt = (struct bvll_fdt *)buffer;
	int count = fd_count(fdt);

	print_fdt(fdt->table, count);
}

void print_fdt(struct bvll_fd *fdt, int count)
{
	int idx;

	fprintf(stdout,
			" Foreign Device Table\n\n"
			"  %-16s%7s %5s %5s\n",
			"Address", "Port", "TTL", "TTR");

	for (idx = 0; idx < count; ++idx)
	{
		fprintf(stdout, "  %-16s%7d %5d %5d\n",
				inet_ntoa(fdt[idx].fd_addr),
				ntohs(fdt[idx].fd_port),
				ntohs(fdt[idx].fd_ttl),
				ntohs(fdt[idx].fd_ttr));
	}
}

void b_result(void *buffer)
{
	struct bvll_result *rslt = (struct bvll_result *)buffer;
	fprintf(stderr, "Result: (%d) %s\n", rslt->code, bvlc_result(rslt->code));
}
