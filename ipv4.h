#ifndef _HEADER_IPV4_
#define _HEADER_IPV4_

// IPv4 Header
typedef struct ip_header_s
{
	char Version_IHL; // version (high 4 bits, 4) and header length (in 32-bit words)
	char TOS; // type of service (0 is good for most purposes)
	unsigned short total_length; // packet length including header, in bytes
	unsigned short ident; // "meant to aid the reciever in assembling the fragments of a datagram"
	unsigned short flags_FO; // flags and fragment offset
	char TTL; // time-to-live (set to 255 usually)
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
	unsigned short header_checksum;
	unsigned long source_addr; // source IP address
	unsigned long dest_addr; // destination IP address
	char options[];
} ip_header_t;

// User sends this to send a packet
typedef struct user_sentpacket_s
{
	char IPC_type; // first byte of IPC (1)
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
	char TOS; // type of service (0 is good for most purposes)
	char TTL; // time-to-live (set to 255 usually)
	unsigned long source_addr; // source IP address (local)
	unsigned long dest_addr; // destination IP address (remote)
	char fragment_allowed; // nonzero means packet may be fragmented
	char options_length; // first n bytes of data[] are options (align the real data on a 4 byte boundary; pad with zeroes)
	unsigned short data_length; // data after options is n bytes long
	char data[];
} user_sentpacket_t;

// User sends this when he wants to recieve a packet
typedef struct user_recvpacket_s
{
	char IPC_type; // first byte of IPC (2)
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
	unsigned long source_addr; // source IP address (remote, 0.0.0.0 means any)
	unsigned long dest_addr; // destination IP address (local, 0.0.0.0 means any)
} user_recvpacket_t;

typedef struct user_recvpacket_reply_s
{
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
	unsigned short data_length; // length of data; 0 means there is no packet waiting
	unsigned long source_addr; // source IP address (remote, 0.0.0.0 means any)
	unsigned long dest_addr; // destination IP address (local, 0.0.0.0 means any)
	char data[];
} user_recvpacket_reply_t;

// Network sends this when is recieves a packet for us
typedef struct network_recvpacket_s
{
	char IPC_type; // first byte of IPC (128)
	char data[]; // packet recieved
} network_recvpacket_t;


#endif // ndef _HEADER_IPV4_
