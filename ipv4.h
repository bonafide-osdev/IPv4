#ifndef _HEADER_IPV4_
#define _HEADER_IPV4_

// ALL IP addresses should be passed in NETWORK order

#define IP_USER_MESSAGE (0x49503410)
#define IP_USER_REPLY (0x49503420)

// IPv4 Header
typedef struct ip_header_s
{
	char Version_IHL; // version (high 4 bits, 0x4) and header length (in 32-bit words)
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
typedef struct ip_user_sentpacket_s
{
	int IPC_type; // first byte of IPC (IP_USER_MESSAGE + 1)
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
	char TOS; // type of service (0 is good for most purposes)
	char TTL; // time-to-live (set to 255 usually)
	unsigned long source_addr; // source IP address (local)
	unsigned long dest_addr; // destination IP address (remote)
	char fragment_allowed; // nonzero means packet may be fragmented
	char options_length; // first n bytes of data[] are options (align the real data on a 4 byte boundary; pad with zeroes)
	unsigned short data_length; // data after options is n bytes long
	char data[];
} ip_user_sentpacket_t;

typedef struct ip_user_recieve_packet_s
{
	int IPC_reply_type; // (IP_USER_REPLY + 1)
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
	unsigned short data_length; // length of data; 0 means there is no packet waiting
	unsigned long source_addr; // source IP address (remote, 0.0.0.0 means any)
	unsigned long dest_addr; // destination IP address (local, 0.0.0.0 means any)
	char data[];
} ip_user_recieve_packet_t;

// This allows a process to register itself so it will recieve all packets with a specified protocol
typedef struct ip_proto_register_handler_s
{
	int IPC_type; // first byte of IPC (IP_USER_MESSAGE + 3)
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
} ip_proto_register_handler_t;

// The responce for above
typedef struct ip_proto_register_handler_reply_s
{
	int IPC_reply_type; // (IP_USER_REPLY + 3)
	char protocol; // icmp = 1, tcp = 6, udp = 17, other protocols in RFC970
	char success; // 1 if protocol obtained, 0 otherwise
} ip_proto_register_handler_reply_t;

#endif // ndef _HEADER_IPV4_
