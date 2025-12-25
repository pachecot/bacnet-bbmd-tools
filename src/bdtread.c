/*++

Copyright (c) 2004

Module Name:

	bdtread.c

Abstract:

	BACnet BBMD Broadcast Distribution Table (BDT) Reader

Author:

	Tom Pacheco     August 24, 2004

Revision History:

--*/

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>
#include "../include/bvll.h"

#pragma comment(lib, "Ws2_32.lib")

#define VERSION "1.0.0"

typedef struct sockaddr SA, *PSA;

void usage(char *progname);
void version(char *progname);

struct bvll_bdt *getbdt(SOCKET m_socket, PSA client, int client_len); // {
void freebdt(bvll_bdt_t *bdt);

int bdtreq(SOCKET m_socket, PSA client, int client_len);
int bdtcompare(SOCKET m_socket, PSA client, int client_len);
int check_bdts(SOCKET m_socket, bvll_bdt_t *bdt);

void print_bdt(struct bvll_bd *bd, int count); // {//void* buffer) {
void print_bdtstatus(struct bvll_bd *bdt, int *status, int count);

#define BDTCMP_NR 0
#define BDTCMP_OK 1
#define BDTCMP_DIFF 2
#define BDTCMP_ERR 3

char *BDTCMP[] = {"Timeout", "Ok", "Diff", "ERR"};

void usage(char *progname)
{

	fprintf(stderr,
			"\nUsage:  %s server [-p port] [-l localport] [-w timeout]\n"
			"       server      The IP address or name of server\n"
			"    -p port        The port the server is listening on [47808]\n"
			"    -l localport   The local port to use\n"
			"    -w timeout     Timeout in milliseconds to wait for reply\n"
			"    -c             Compare tables in all devices listed in the table.\n",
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

void exit_sock_error(char *label)
{

	fprintf(stderr, "%s: %d\n", label, WSAGetLastError());
	WSACleanup();
	exit(1);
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
	int compare = 0;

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
				case 'c':
					compare = 1;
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

	retval = WSAStartup(0x202, &m_wsaData);
	if (retval == SOCKET_ERROR)
	{
		exit_sock_error("WSAStartup failed");
	}

	m_socket = socket(AF_INET, SOCK_DGRAM, 0);
	if (m_socket == INVALID_SOCKET)
	{
		exit_sock_error("Error Opening socket");
	}

	retval = setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, (char *)&rtimeo, sizeof(DWORD));
	if (retval == SOCKET_ERROR)
	{
		exit_sock_error("Error Setting Timeout");
	}

	memset(&client, 0, sizeof(client));

	client.sin_family = AF_INET;

	if (local_port != 0)
	{
		client.sin_addr.s_addr = INADDR_ANY;
		client.sin_port = htons(local_port);

		retval = bind(m_socket, (SA *)&client, sizeof(client));
		if (retval == SOCKET_ERROR)
		{
			exit_sock_error("Bind failed");
		}
	}

	client.sin_addr.s_addr = inet_addr(server_name);
	client.sin_port = htons(server_port);

	if (compare)
	{
		bdtcompare(m_socket, (PSA)&client, sizeof(client));
	}
	else
	{
		bdtreq(m_socket, (PSA)&client, sizeof(client));
	}

	WSACleanup();

	return 1;
}

int bdtreq(SOCKET m_socket, PSA client, int client_len)
{

	struct bvll_bdt *bdt = getbdt(m_socket, client, client_len);

	if (bdt == NULL)
		return -1;

	print_bdt(bdt->table, bd_count(bdt));

	freebdt(bdt);
	return 0;
}

int bdtcompare(SOCKET m_socket, PSA client, int client_len)
{

	struct bvll_bdt *bdt = getbdt(m_socket, client, client_len);

	if (bdt == NULL)
		return -1;

	check_bdts(m_socket, bdt);

	freebdt(bdt);
	return 0;
}

void freebdt(bvll_bdt_t *bdt)
{
	free(bdt);
}

bvll_bdt_t *
getbdt(SOCKET m_socket, PSA addr, int addrsize)
{

	char buffer[2048];
	int retval;
	bvll_header_t *bvll = (bvll_header_t *)buffer;
	bvll_bdt_t *bdt;

	bvll->type = BVLC_TYPE;
	bvll->function = BVLC_READ_BDT;
	bvll->length = htons(sizeof(bvll_header_t));

	retval = sendto(m_socket, buffer, sizeof(bvll_header_t), 0, addr, addrsize);

	if (retval == SOCKET_ERROR || retval != sizeof(bvll_header_t))
	{
		exit_sock_error("sendto() failed");
	}

	retval = recvfrom(m_socket, buffer, sizeof(buffer), 0, NULL, NULL);

	if (retval == SOCKET_ERROR)
	{
		int err = WSAGetLastError();
		if (err == WSAETIMEDOUT)
		{
			fprintf(stderr, "Request timed out\n");
			return NULL;
		}
	}
	if (retval == 0)
	{
		return NULL;
	}

	switch (bvll->function)
	{
	case BVLC_RESULT:
		// b_result(buffer);
		break;
	case BVLC_READ_BDT_ACK:
		bdt = malloc(retval);
		memcpy(bdt, bvll, retval);
		return bdt;
		// break;
	}

	return NULL;
}

int check_bdts(SOCKET m_socket, bvll_bdt_t *bdt)
{

	int count = bd_count(bdt);
	struct sockaddr_in *addrs = getbdtaddrs(bdt);
	struct sockaddr_in remote;
	int *results;
	int index;
	int r_len;
	int counter;

	char buffer[2048];
	bvll_header_t *bvll = (bvll_header_t *)buffer;

	int retval;

	bvll->type = BVLC_TYPE;
	bvll->function = BVLC_READ_BDT;
	bvll->length = htons(sizeof(bvll_header_t));

	for (index = 0; index < count; ++index)
	{

		retval = sendto(m_socket,
						(char *)bvll, sizeof(bvll_header_t),
						0,
						(PSA)&addrs[index], sizeof(struct sockaddr_in));

		if (retval == SOCKET_ERROR)
		{
			free(addrs);
			exit_sock_error("sendto() failed");
		}
	}

	results = malloc(sizeof(int) * count);
	memset(results, 0, sizeof(int) * count);

	for (;;)
	{

		retval = recvfrom(m_socket, buffer, sizeof(buffer), 0, (PSA)&remote, &r_len);

		if (retval == SOCKET_ERROR)
		{
			int err = WSAGetLastError();
			if (err == WSAETIMEDOUT)
			{
				break;
			}
		}

		if (retval == 0)
		{
			closesocket(m_socket);
			free(addrs);
			free(results);
			WSACleanup();
			return 0;
		}

		/// loop through each device & set status
		counter = 0;
		for (index = 0; index < count; ++index)
		{
			if (0 == memcmp((char *)&remote, (char *)&addrs[index], r_len))
			{
				if (bvll->function == BVLC_RESULT)
				{
					results[index] = BDTCMP_ERR;
				}
				else if (memcmp((char *)buffer, (char *)bdt, ntohs(bdt->header.length)) == 0)
				{
					results[index] = BDTCMP_OK;
				}
				else
				{
					results[index] = BDTCMP_DIFF;
				}
				++counter;
				break;
			}
		}

		if (counter == count)
			break;
	}

	print_bdtstatus(bdt->table, results, count);

	free(addrs);
	free(results);
	return 0;
}

void print_bdtstatus(struct bvll_bd *bdt, int *status, int count)
{

	int index;

	fprintf(stdout,
			" Broadcast Distribution Table\n\n"
			"  Address            Port  Mask              Status\n");

	for (index = 0; index < count; ++index)
	{
		///
		/// inet_ntoa uses static memory so need multiple calls
		///
		fprintf(stdout, "  %-16s", inet_ntoa(bdt[index].bd_addr));
		fprintf(stdout, "%7d  ", ntohs(bdt[index].bd_port));
		fprintf(stdout, "%-16s  ", inet_ntoa(bdt[index].bd_mask));
		fprintf(stdout, "%s  ", BDTCMP[status[index]]);
		fprintf(stdout, "\n");
	}
}

void print_bdt(struct bvll_bd *bdt, int count)
{

	int index;

	fprintf(stdout,
			" Broadcast Distribution Table\n\n"
			"  Address            Port  Mask\n");

	for (index = 0; index < count; ++index)
	{
		///
		/// inet_ntoa uses static memory so need multiple calls
		///
		fprintf(stdout, "  %-16s", inet_ntoa(bdt[index].bd_addr));
		fprintf(stdout, "%7d  ", ntohs(bdt[index].bd_port));
		fprintf(stdout, "%-16s\n", inet_ntoa(bdt[index].bd_mask));
	}
}

int sendtoa(SOCKET m_socket, void *buffer, int buffersize, PSA addrs, int addrcount)
{
	int index, result;

	for (index = 0; index < addrcount; ++index)
	{

		result = sendto(m_socket, (char *)buffer, buffersize, 0,
						(PSA)&addrs[index], sizeof(struct sockaddr_in));
		if (result == SOCKET_ERROR || result != buffersize)
		{
			return result;
		}
	}

	return 0;
}

/*
int
sa_size(PSA sa) {
	select(sa->ai_family) {
		case AF_INET:
			return sizeof(struct sockaddr_in);
	}
	return 0;
}

*/