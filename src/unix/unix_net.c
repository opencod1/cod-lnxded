/*
 * unix/unix_net.c -- UDP/IP sockets for the Linux dedicated server.
 *
 * Portions derived from the Return to Castle Wolfenstein multiplayer GPL source:
 * Copyright (C) 1999-2010 id Software LLC, a ZeniMax Media company.  GPLv3.
 */

#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <errno.h>

#include "unix_local.h"

static cvar_t   *noudp;

netadr_t net_local_adr;

int ip_socket;

#define MAX_IPS     16
static int numIP;
static byte localIP[MAX_IPS][4];

char *NET_ErrorString( void );

//=============================================================================

static void NetadrToSockadr( const netadr_t *a, struct sockaddr_in *s ) {
	memset( s, 0, sizeof( *s ) );

	if ( a->type == NA_BROADCAST ) {
		s->sin_family = AF_INET;
		s->sin_port = a->port;
		s->sin_addr.s_addr = INADDR_BROADCAST;
	} else if ( a->type == NA_IP ) {
		s->sin_family = AF_INET;
		memcpy( &s->sin_addr, a->ip, 4 );
		s->sin_port = a->port;
	}
}

static void SockadrToNetadr( const struct sockaddr_in *s, netadr_t *a ) {
	memcpy( a->ip, &s->sin_addr, 4 );
	a->port = s->sin_port;
	a->type = NA_IP;
}

/*
=============
Sys_StringToSockaddr

idnewt
192.246.40.70
=============
*/
qboolean Sys_StringToSockaddr( const char *s, struct sockaddr *sadr ) {
	struct sockaddr_in *sin = (struct sockaddr_in *)sadr;
	struct hostent *h;

	memset( sadr, 0, sizeof( *sadr ) );
	sin->sin_family = AF_INET;
	sin->sin_port = 0;

	if ( s[0] >= '0' && s[0] <= '9' ) {
		sin->sin_addr.s_addr = inet_addr( s );
	} else {
		if ( ( h = gethostbyname( s ) ) == NULL ) {
			return qfalse;
		}
		memcpy( &sin->sin_addr, h->h_addr_list[0], 4 );
	}

	return qtrue;
}

/*
=============
Sys_StringToAdr

localhost
idnewt
192.246.40.70
=============
*/
qboolean Sys_StringToAdr( const char *s, netadr_t *a ) {
	struct sockaddr_in sadr;

	if ( !Sys_StringToSockaddr( s, (struct sockaddr *)&sadr ) ) {
		return qfalse;
	}

	SockadrToNetadr( &sadr, a );

	return qtrue;
}

//=============================================================================

qboolean Sys_GetPacket( msg_t *net_message, netadr_t *net_from ) {
	int ret;
	struct sockaddr_in from;
	socklen_t fromlen;

	if ( !ip_socket ) {
		return qfalse;
	}

	fromlen = sizeof( from );
	ret = recvfrom( ip_socket, net_message->data, net_message->maxsize, 0,
	                (struct sockaddr *)&from, &fromlen );

	SockadrToNetadr( &from, net_from );
	net_message->readcount = 0;

	if ( ret == -1 ) {
		int err = errno;

		if ( err == EWOULDBLOCK || err == ECONNREFUSED ) {
			return qfalse;
		}
		Com_Printf( "NET_GetPacket: %s from %s\n", NET_ErrorString(),
		            NET_AdrToString( *net_from ) );
		return qfalse;
	}

	if ( ret == net_message->maxsize ) {
		Com_Printf( "Oversize packet from %s\n", NET_AdrToString( *net_from ) );
		return qfalse;
	}

	net_message->cursize = ret;
	return qtrue;
}

//=============================================================================

void Sys_SendPacket( int length, const void *data, netadr_t to ) {
	int ret;
	struct sockaddr_in addr;

	if ( to.type != NA_BROADCAST && to.type != NA_IP ) {
		Com_Error( ERR_FATAL, "NET_SendPacket: bad address type" );
		return;
	}

	if ( !ip_socket ) {
		return;
	}

	NetadrToSockadr( &to, &addr );

	ret = sendto( ip_socket, data, length, 0, (struct sockaddr *)&addr, sizeof( addr ) );
	if ( ret == -1 ) {
		Com_Printf( "NET_SendPacket ERROR: %s to %s\n", NET_ErrorString(),
		            NET_AdrToString( to ) );
	}
}

//=============================================================================

qboolean Sys_IsLANAddress( netadr_t adr ) {
	int i;

	if ( adr.type == NA_LOOPBACK || adr.type == NA_BOT ) {
		return qtrue;
	}

	if ( adr.type != NA_IP ) {
		return qfalse;
	}

	if ( adr.ip[0] == 127 && adr.ip[1] == 0 && adr.ip[2] == 0 && adr.ip[3] == 1 ) {
		return qtrue;
	}

	// choose which comparison to use based on the class of the address being tested
	// any local adresses of a different class than the address being tested will fail based on the first byte

	// Class A
	if ( ( adr.ip[0] & 0x80 ) == 0x00 ) {
		for ( i = 0 ; i < numIP ; i++ ) {
			if ( adr.ip[0] == localIP[i][0] ) {
				return qtrue;
			}
		}
		// the RFC1918 class a block will pass the above test
		return qfalse;
	}

	// Class B
	if ( ( adr.ip[0] & 0xc0 ) == 0x80 ) {
		for ( i = 0 ; i < numIP ; i++ ) {
			if ( adr.ip[0] == localIP[i][0] && adr.ip[1] == localIP[i][1] ) {
				return qtrue;
			}
			// also check against the RFC1918 class b blocks
			if ( adr.ip[0] == 172 && localIP[i][0] == 172 && ( adr.ip[1] & 0xf0 ) == 16 && ( localIP[i][1] & 0xf0 ) == 16 ) {
				return qtrue;
			}
		}
		return qfalse;
	}

	// Class C
	for ( i = 0 ; i < numIP ; i++ ) {
		if ( adr.ip[0] == localIP[i][0] && adr.ip[1] == localIP[i][1] && adr.ip[2] == localIP[i][2] ) {
			return qtrue;
		}
		// also check against the RFC1918 class c blocks
		if ( adr.ip[0] == 192 && localIP[i][0] == 192 && adr.ip[1] == 168 && localIP[i][1] == 168 ) {
			return qtrue;
		}
	}
	return qfalse;
}

/*
==================
Sys_ShowIP
==================
*/
void Sys_ShowIP( void ) {
	int i;

	for ( i = 0; i < numIP; i++ ) {
		Com_Printf( "IP: %i.%i.%i.%i\n", localIP[i][0], localIP[i][1], localIP[i][2], localIP[i][3] );
	}
}

/*
=====================
NET_GetLocalAddress
=====================
*/
static void NET_GetLocalAddress( void ) {
	char hostname[256];
	struct hostent *hostInfo;
	char *p;
	int n;

	if ( gethostname( hostname, sizeof( hostname ) ) == -1 ) {
		return;
	}

	hostInfo = gethostbyname( hostname );
	if ( !hostInfo ) {
		return;
	}

	Com_Printf( "Hostname: %s\n", hostInfo->h_name );
	n = 0;
	while ( ( p = hostInfo->h_aliases[n++] ) != NULL ) {
		Com_Printf( "Alias: %s\n", p );
	}

	if ( hostInfo->h_addrtype != AF_INET ) {
		return;
	}

	/* id's loop skipped localIP[0] (post-increment before the store); fixed */
	numIP = 0;
	while ( numIP < MAX_IPS && ( p = hostInfo->h_addr_list[numIP] ) != NULL ) {
		localIP[numIP][0] = p[0];
		localIP[numIP][1] = p[1];
		localIP[numIP][2] = p[2];
		localIP[numIP][3] = p[3];
		Com_Printf( "IP: %i.%i.%i.%i\n", localIP[numIP][0], localIP[numIP][1],
		            localIP[numIP][2], localIP[numIP][3] );
		numIP++;
	}
}

/*
====================
NET_IPSocket
====================
*/
static int NET_IPSocket( const char *net_interface, int port ) {
	int newsocket;
	struct sockaddr_in address;
	int _true = 1;
	int i = 1;

	if ( net_interface ) {
		Com_Printf( "Opening IP socket: %s:%i\n", net_interface, port );
	} else {
		Com_Printf( "Opening IP socket: localhost:%i\n", port );
	}

	if ( ( newsocket = socket( PF_INET, SOCK_DGRAM, IPPROTO_UDP ) ) == -1 ) {
		Com_Printf( "ERROR: UDP_OpenSocket: socket: %s", NET_ErrorString() );
		return 0;
	}

	// make it non-blocking
	if ( ioctl( newsocket, FIONBIO, &_true ) == -1 ) {
		Com_Printf( "ERROR: UDP_OpenSocket: ioctl FIONBIO:%s\n", NET_ErrorString() );
		close( newsocket );
		return 0;
	}

	// make it broadcast capable
	if ( setsockopt( newsocket, SOL_SOCKET, SO_BROADCAST, (char *)&i, sizeof( i ) ) == -1 ) {
		Com_Printf( "ERROR: UDP_OpenSocket: setsockopt SO_BROADCAST:%s\n", NET_ErrorString() );
		close( newsocket );
		return 0;
	}

	memset( &address, 0, sizeof( address ) );

	if ( !net_interface || !net_interface[0] || !Q_stricmp( net_interface, "localhost" ) ) {
		address.sin_addr.s_addr = INADDR_ANY;
	} else {
		Sys_StringToSockaddr( net_interface, (struct sockaddr *)&address );
	}

	if ( port == PORT_ANY ) {
		address.sin_port = 0;
	} else {
		address.sin_port = htons( (unsigned short)port );
	}

	address.sin_family = AF_INET;

	if ( bind( newsocket, (struct sockaddr *)&address, sizeof( address ) ) == -1 ) {
		Com_Printf( "ERROR: UDP_OpenSocket: bind: %s\n", NET_ErrorString() );
		close( newsocket );
		return 0;
	}

	return newsocket;
}

/*
====================
NET_OpenIP
====================
*/
static void NET_OpenIP( void ) {
	cvar_t  *ip;
	int port;
	int i;

	ip = Cvar_Get( "net_ip", "localhost", 0 );
	port = Cvar_Get( "net_port", va( "%i", PORT_SERVER ), 0 )->integer;

	for ( i = 0 ; i < 10 ; i++ ) {
		ip_socket = NET_IPSocket( ip->string, port + i );
		if ( ip_socket ) {
			Cvar_SetValue( "net_port", port + i );
			NET_GetLocalAddress();
			return;
		}
	}
	Com_Error( ERR_FATAL, "Couldn't allocate IP port" );
}

/*
====================
NET_Init
====================
*/
void NET_Init( void ) {
	noudp = Cvar_Get( "net_noudp", "0", 0 );
	// open sockets
	if ( !noudp->integer ) {
		NET_OpenIP();
	}
}

/*
====================
NET_Shutdown
====================
*/
void NET_Shutdown( void ) {
	if ( ip_socket ) {
		close( ip_socket );
		ip_socket = 0;
	}
}

/*
====================
NET_ErrorString
====================
*/
char *NET_ErrorString( void ) {
	return strerror( errno );
}

/*
====================
Sleeps msec or until the net socket (or stdin) is ready.
====================
*/
void NET_Sleep( int msec ) {
	struct timeval timeout;
	fd_set fdset;

	if ( !ip_socket || !com_dedicated->integer ) {
		return; // we're not a server, just run full speed
	}

	FD_ZERO( &fdset );
	if ( stdin_active ) {
		FD_SET( 0, &fdset ); // stdin is processed too
	}
	FD_SET( ip_socket, &fdset ); // network socket
	timeout.tv_sec = msec / 1000;
	timeout.tv_usec = ( msec % 1000 ) * 1000;
	select( ip_socket + 1, &fdset, NULL, NULL, &timeout );
}
