// An implementation of RFC 791 "Internet Protocol"
// IPv4.c


// All Rights Reserved (BFOS developement team)

// originally written Jan 09 2005, Robert 'random' Pepperell
// (my apologies for the lack of comments)
// updated (random, Jan 11)
//         - changed the api to be protocol oriented instead of packet oriented as it was before

#include "os.h"
#include "diag.h"
#include "string.h"
#include "malloc.h"

#include "ipv4.h"

#define BUFFER_SIZE (4096)

typedef struct proto_handler_s
{
	thread_num handler;
} proto_handler_t;

proto_handler_t phandlers[256];

// addresses that are assigned to this computer
unsigned long* local_addresses;
// number of ^^^ addresses
int local_addresses_count;

static void deliver_local( ip_user_sentpacket_t * msg )
{
	ip_user_recieve_packet_t* packet = (ip_user_recieve_packet_t*)malloc( sizeof(ip_user_recieve_packet_t) + msg->data_length );
	
	packet->IPC_reply_type = IP_USER_REPLY + 1;
	packet->protocol = msg->protocol;
	packet->data_length = msg->data_length;
	packet->source_addr = msg->source_addr;
	packet->dest_addr = msg->dest_addr;
	// the data starts on the 4-byte boundary after the options
	memcpy( packet->data, &msg->data[((unsigned char)msg->options_length+3) & ~3], msg->data_length );
	
	send_ipc( phandlers[(unsigned char)msg->protocol].handler, 0, packet, sizeof(ip_user_recieve_packet_t) + msg->data_length, NULL, 0);
	free( packet );
}

static void user_send( ip_user_sentpacket_t * msg, thread_num sender )
{
	// ATM, you can only send a packet if you own the protocol it is sent with
	if( phandlers[(unsigned)msg->protocol].handler.pid != sender.pid ) // dont have to match tid
	{
		char out[256];
		sprintf( out, "IP: no handler on protocol 0x%x \n", msg->protocol );
		grab_console();
		print( "%s", out );
		release_console();
		return;
	}
	
	for( int count = 0 ; count < local_addresses_count ; count++ )
	{
		if( msg->dest_addr == local_addresses[count] )
		{
			deliver_local( msg );
			return;
		}
	}
	
	//
	// TODO: if we get here, forward the packet to the network
	//
}

static void user_register_proto( ip_proto_register_handler_t* msg, thread_num sender )
{
	char out[256];
	
	ip_proto_register_handler_reply_t reply = { IP_USER_REPLY + 3, msg->protocol, 0 };
	
	if( phandlers[(unsigned)msg->protocol].handler.pid != INVALID_PID )
	{
		send_ipc( sender, 0, &reply, sizeof( ip_proto_register_handler_reply_t ), NULL, 0 );
		sprintf( out, "IPv4: protocol already registered: 0x%x \n", msg->protocol );
		grab_console();
		print( "%s", out );
		release_console();
		return;
	}
	
	//
	// TODO: AUTH HERE
	// currently, this is the only place in ipv4 that needs auth
	//
	
	phandlers[(unsigned)msg->protocol].handler.pid = sender.pid;
	phandlers[(unsigned)msg->protocol].handler.tid = sender.tid;
	
	sprintf( out, "IPv4: protocol 0x%x registered to process 0x%x \n", msg->protocol, sender.pid );
	grab_console();
	print( "%s", out );
	release_console();
	reply.success = 1;
	send_ipc( sender, 0, &reply, sizeof( ip_proto_register_handler_reply_t ), NULL, 0 );
}

//void recieve_from_network( char* buf )
//{
//}

void entry( void )
{
	u32 code;
	set_ipc_name("NET-IPv4");
	
	grab_console();
	print( "IPv4 started \n" );
	release_console();
	local_addresses = (unsigned long*)malloc( sizeof(unsigned long[1]) );
	local_addresses[0] = 0x0100007F; // 127.0.0.1
	local_addresses_count = 1;
	
	for( int count = 0 ; count < 256 ; count++ )
	{
		phandlers[count].handler.pid = INVALID_PID;
		phandlers[count].handler.tid = INVALID_TID;
	}
	
	i_give_up();
	
	char* buf = (char *)malloc( BUFFER_SIZE );
	
	while( 1 )
	{
		thread_num sender;
		receive_ipc( &sender, &code, buf, BUFFER_SIZE, NULL, 0 );
		// first int of IPC is type
		switch( *(int*)buf )
		{
		case IP_USER_MESSAGE + 1: // user sent a packet
			user_send( (ip_user_sentpacket_t *)buf, sender );
			break;
			
/* REMOVED - inefficient and unfitted to its purpose
		case 2: // user wants to recieve a packet
			recieve_from_user( (user_recvpacket_t*)buf, sender );
			break;
*/
		case IP_USER_MESSAGE + 3: // user wants to register a protocol
			user_register_proto( (ip_proto_register_handler_t*)buf, sender );
			break;
			
//		case 128: // network recieved a packet
//			recieve_from_network( buf );
//			break;
			
		default:
			grab_console();
			print( "IPv4 recieved unknown IPC type; discarding \n" );
			release_console();
		break;
		}
		
	}
}
