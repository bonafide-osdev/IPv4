// An implementation of RFC 791 "Internet Protocol"
// IPv4.c


// All Rights Reserved (BFOS developement team)

// original written Jan 09 2005, Robert 'random' Pepperell
// (my apologies for the lack of comments)

#include "os.h"
#include "diag.h"
#include "string.h"
#include "malloc.h"

#include "ipv4.h"

#define BUFFER_SIZE (4096)

// addresses that are assigned to this computer
unsigned long* local_addresses;
// number of ^^^ addresses
int local_addresses_count;

typedef struct recieve_list_ip_s
{
	struct recieve_list_ip_s* next;
	ip_header_t* header;
	void* data;
} recieve_list_ip_t;

recieve_list_ip_t* recieve_list = NULL;
recieve_list_ip_t* recieve_list_end = NULL;

static void add_to_receive_queue( user_sentpacket_t* msg )
{
	void* data = malloc( msg->data_length );
	memcpy( data, &(msg->data[(msg->options_length+3)& ~3]), msg->data_length );
	
	// the options are padded to a whole number of 32-bit words
	int options_padded = (msg->options_length+3) & ~3;
	ip_header_t* header = (ip_header_t*)malloc( sizeof( ip_header_t )+options_padded);
	int header_length = (5+(msg->options_length+3)/ 4);
	header->Version_IHL = header_length | 0x40;
	header->TOS = msg->TOS;
	header->total_length = header_length * 4 + msg->data_length;
	header->ident = 0;
	header->flags_FO = 0;
	header->TTL = msg->TTL;
	header->protocol = msg->protocol;
	header->source_addr = msg->source_addr;
	header->dest_addr = msg->dest_addr;
	memcpy( header->options, msg->data, msg->options_length );
	memset( &header->options[(int)msg->options_length], 0, options_padded - msg->options_length );
	
	header->header_checksum = 0;
	int accum = 0;
	for( int count = 0 ; count < header_length * 2 ; count++ )
	{
		accum += ~((unsigned short*)header)[count];
	}
	header->header_checksum = ~accum;
	
	recieve_list_ip_t* newnode = (recieve_list_ip_t*)malloc( sizeof( recieve_list_ip_t ));
	newnode->header = header;
	newnode->data = data;
	newnode->next = NULL;
	
	if( recieve_list_end == NULL )
	{
		recieve_list = newnode;
		recieve_list_end = newnode;
	}
	else
	{
		recieve_list_end->next = newnode;
		recieve_list_end = recieve_list_end->next;
	}
}

static void send_from_user( user_sentpacket_t * msg )
{
	char out[1024];
	sprintf( out, "User sent packet: data=0x%x, proto=%x, datalength=0x%x, dest=0x%x, src=0x%x \n", msg->data[0], msg->protocol, msg->data_length, msg->dest_addr, msg->source_addr );
	print( "%s", out );
	for( int count = 0 ; count < local_addresses_count ; count++ )
	{
		if( msg->dest_addr == local_addresses[count] )
		{
			add_to_receive_queue( msg );
			return;
		}
	}
	// if we get here, forward the packet to the network
	// TODO
}

static void recieve_from_user( user_recvpacket_t* msg, thread_num sender )
{
	for( int count = 0 ; count < 100 ; count++ )
		i_give_up();
	// traverse recieve_list
	recieve_list_ip_t* list_old = NULL;
	recieve_list_ip_t* list = recieve_list;
	while( list )
	{
		if( msg->protocol == list->header->protocol )
		{
			if( msg->source_addr == 0 || msg->source_addr == list->header->source_addr )
			{
				if( msg->dest_addr == 0 || msg->dest_addr == list->header->dest_addr )
				{
					// found a match
					int datasize = list->header->total_length - ((list->header->Version_IHL & 0xF)*4);
					user_recvpacket_reply_t* reply = (user_recvpacket_reply_t*)malloc(datasize + sizeof(user_recvpacket_reply_t));
					
					reply->protocol = list->header->protocol;
					reply->data_length = datasize;
					reply->source_addr = list->header->source_addr;
					reply->dest_addr = list->header->dest_addr;
					memcpy( reply->data, list->data, datasize );
					
					if( list_old == NULL )
						recieve_list = list->next;
					else
						list_old->next = list->next;
					if( recieve_list_end == list )
					{
						recieve_list_end = list_old;
					}
					free( list->data );
					free( list->header );
					free( list );
					
					send_ipc(sender, 0, reply, datasize + sizeof(user_recvpacket_reply_t), NULL, 0);
					free( reply );
					return;
				}
			}
		}
		list_old = list;
		list = list->next;
	}
	user_recvpacket_reply_t* reply = (user_recvpacket_reply_t*)malloc(sizeof(user_recvpacket_reply_t));
	memset( reply, 0, sizeof( user_recvpacket_reply_t ));
	send_ipc(sender, 0, reply, sizeof(user_recvpacket_reply_t), NULL, 0);
}

//void recieve_from_network( char* buf ){}

void entry( void )
{
	u32 code;
	set_ipc_name("NET-IPv4");
	
	print( "IPv4 started \n" );
	
	local_addresses = (unsigned long*)malloc( sizeof(unsigned long[1]) );
	local_addresses[0] = 0x0100007F; // 127.0.0.1
	local_addresses_count = 1;
	
	char* buf = (char *)malloc( BUFFER_SIZE );
	
	while(1) {
		thread_num sender;
		receive_ipc(&sender, &code, buf, BUFFER_SIZE, NULL, 0);
		
		// first byte of IPC is type
		switch( buf[0] )
		{
		case 1: // user sent a packet
			send_from_user( (user_sentpacket_t *)buf );
			break;
			
		case 2: // user wants to recieve a packet
			recieve_from_user( (user_recvpacket_t*)buf, sender );
			break;
			
//		case 128: // network recieved a packet
//			recieve_from_network( buf );
//			break;
			
		default:
			print( "IPv4 recieved unknown IPC type; discarding \n" );
			break;
		}
	}
}
