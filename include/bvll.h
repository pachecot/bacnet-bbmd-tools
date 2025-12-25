#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
///
/// CONSTANTS
///
#define BVLC_PROTO      SOCK_DGRAM
#define BVLC_PORT       0xBAC0
///
/// BVLC TYPE
///
#define  BVLC_TYPE 				 0x81 // BVLL for BACnet/IP
///
/// BVLC FUNCTION CODES
///
#define  BVLC_RESULT             0x00 // Result
#define  BVLC_WRITE_BDT_ACK      0x01 // Write-Broadcast-Distribution-Table
#define  BVLC_READ_BDT           0x02 // Read-Broadcast-Distribution-Table
#define  BVLC_READ_BDT_ACK       0x03 // Read-Broadcast-Distribution-Table-Ack
#define  BVLC_FORWARDED_NPDU     0x04 // Forwarded-NPDU
#define  BVLC_REGISTER_FD        0x05 // Register-Foreign-Device
#define  BVLC_READ_FDT           0x06 // Read-Foreign-Device-Table
#define  BVLC_READ_FDT_ACK       0x07 // Read-Foreign-Device-Table-Ack
#define  BVLC_DELETE_FD          0x08 // Delete-Foreign-Device-Table-Entry
#define  BVLC_DIST_BCAST         0x09 // Distribute-Broadcast-To-Network
#define  BVLC_UCAST_NPDU         0x0A // Original-Unicast-NPDU
#define  BVLC_BCAST_NPDU         0x0B // Original-Broadcast-NPDU
///
/// BVLC RESULT CODES
///
#define  BVLC_RESULT_SUCCESS           	0x0000
#define  BVLC_RESULT_WRITE_BDT_NAK     	0x0010
#define  BVLC_RESULT_READ_BDT_NAK      	0x0020
#define  BVLC_RESULT_REGISTER_FD_NAK   	0x0030
#define  BVLC_RESULT_READ_FDT_NAK 		0x0040
#define  BVLC_RESULT_DELETE_FD_NAK 		0x0050
#define  BVLC_RESULT_BCAST_NAK			0x0060



typedef struct bvll_header {
    unsigned char 	type;
    unsigned char 	function;
    unsigned short 	length;
} bvll_header_t;


struct bvll_result {
    struct bvll_header header;
    unsigned short code;
};


#pragma pack(2)

struct bvll_bd {
    struct in_addr bd_addr;
    unsigned short bd_port;
    struct in_addr bd_mask;
};

struct bvll_fd {
    struct in_addr fd_addr;
    unsigned short fd_port;
    unsigned short fd_ttl;
    unsigned short fd_ttr;
};

typedef struct bvll_bdt {
    struct bvll_header 	header;
    struct bvll_bd 		*table;
} bvll_bdt_t;

typedef struct bvll_fdt {
    struct bvll_header 	header;
    struct bvll_fd 		*table;
} bvll_fdt_t;

#pragma pack()




char *
bvlc_result(unsigned short code)
{
    char * Msg[] =
    {
        "Success"                       , //= 0x0000,
        "Write BDT NAK"                 , //= 0x0010,
        "Read BDT NAK"                  , //= 0x0020,
        "Register FD NAK"              	, //= 0x0030,
        "Read FDT NAK"                  , //= 0x0040,
        "Delete FD NAK"          		, //= 0x0050,
        "Broadcast to Network NAK"        //= 0x0060
    };

    return Msg[code >> 4];
}


int
msgsize(struct bvll_header * hdr) {
	return ntohs(hdr->length) - sizeof(struct bvll_header);
}


int
bd_count(struct bvll_bdt * bdt) {
	return msgsize(& bdt->header) / sizeof(struct bvll_bd);
}

int
fd_count(struct bvll_fdt * fdt) {
	return msgsize(& fdt->header) / sizeof(struct bvll_fd);
}



struct sockaddr_in *
getbdtaddrs(struct bvll_bdt* bdt) {
	struct sockaddr_in  *addrs;
	int count = bd_count(bdt);
	int index;

	addrs = malloc(sizeof(struct sockaddr_in) * count);
	memset(addrs, 0, count * sizeof(struct sockaddr_in));

	for (index = 0; index < count; ++index) {
		addrs[index].sin_family 		= AF_INET;
		addrs[index].sin_addr  			= bdt->table[index].bd_addr;
		addrs[index].sin_port 			= bdt->table[index].bd_port;
	}

	return addrs;
}

