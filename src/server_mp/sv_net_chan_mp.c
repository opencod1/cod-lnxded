#define DECL_ORDER_SV_NET_CHAN_MP	/* decl order */
#include "server.h"

#include <string.h>

extern vm_t *cgvm;

extern void Netchan_Transmit( netchan_t *chan, int length, const byte *data );
extern void Netchan_TransmitNextFragment( netchan_t *chan );
extern void NET_SendPacket( netsrc_t sock, int length, const void *data,
							netadr_t to );
extern void NetProf_AddPacket( netProfileStream_t *pStream, int iSize,
							   int bFragment );
extern void NetProf_UpdateStatistics( netProfileStream_t *pStream );

#define CG_PROFILE_DRAW_TRAP        15

static void SV_Netchan_Encode( client_t *client, byte *data, int length ) {
	const byte  *string;
	int i;
	int index;
	byte key;

	string = client->lastClientCommandString;
	index = 0;
	key = (byte)client->challenge ^ (byte)client->netchan.outgoingSequence;

	for ( i = 0 ; i < length ; i++, data++ ) {
		if ( !string[index] ) {
			index = 0;
		}
		key ^= (byte)( string[index] << ( i & 1 ) );
		index++;
		*data ^= key;
	}
}

void SV_Netchan_Decode( client_t *client, byte *data, int length ) {
	const byte  *string;
	int i;
	int index;
	byte key;

	string = client->reliableCommands[client->reliableAcknowledge
									  & ( MAX_RELIABLE_COMMANDS - 1 )].command;

	index = 0;
	key = client->challenge ^ client->serverId ^ client->messageAcknowledge;

	for ( i = 0 ; i < length ; i++, data++ ) {
		if ( !string[index] ) {
			index = 0;
		}
		key ^= (byte)( string[index] << ( i & 1 ) );
		index++;
		*data ^= key;
	}
}

void SV_Netchan_TransmitNextFragment( netchan_t *chan ) {
	Netchan_TransmitNextFragment( chan );
}

void SV_Netchan_Transmit( client_t *client, byte *data, int length ) {
	SV_Netchan_Encode( client, data + 4, length - 4 );
	Netchan_Transmit( &client->netchan, length, data );
}

void SV_Netchan_AddOOBProfilePacket( int iSize ) {
	if ( !net_profile->integer ) {
		return;
	}

	NetProf_PrepProfiling( &svs.pOOBProf );
	NetProf_AddPacket( (netProfileStream_t *)svs.pOOBProf, iSize, 0 );
}

void SV_Netchan_SendOOBPacket( int length, const void *data, netadr_t to ) {
	if ( *(const int *)data != -1 ) {
		Com_Printf( "SV_Netchan_SendOOBPacket used to send non-OOB packet.\n" );
	}

	NetProf_PrepProfiling( &svs.pOOBProf );
	NET_SendPacket( NS_SERVER, length, data, to );

	if ( net_profile->integer ) {
		NetProf_PrepProfiling( &svs.pOOBProf );
		NetProf_AddPacket( (netProfileStream_t *)svs.pOOBProf, length, 0 );
	}
}

void SV_Netchan_UpdateProfileStats( void ) {
	client_t    *cl;
	int i;

	if ( !svs.clients ) {
		return;
	}

	if ( svs.pOOBProf ) {
		NetProf_UpdateStatistics( &( (netProfileInfo_t *)svs.pOOBProf )->send );
		NetProf_UpdateStatistics( &( (netProfileInfo_t *)svs.pOOBProf )->receive );
	}

	for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
		if ( !cl->state ) {
			continue;
		}
		if ( !cl->netchan.pProf ) {
			continue;
		}
		NetProf_UpdateStatistics( &cl->netchan.pProf->send );
		NetProf_UpdateStatistics( &cl->netchan.pProf->receive );
	}
}

/* the dedicated server has no cgame to draw the overlay: the else arms below compile to nothing */
static void SV_ProfDraw( int y, const char *text ) {
}

void SV_Netchan_PrintProfileStats( qboolean bPrintToConsole ) {
	/* the totals' and each line's min/max go straight into the Com_sprintf calls; each
	   frag% is worked out just before its call */
	netProfileInfo_t    *prof;
	client_t            *cl;
	int i;
	int y;
	int sendBps, recvBps;
	int sendPackets, sendFragments;
	int recvPackets, recvFragments;
	int sendLargest, sendSmallest;
	int recvLargest, recvSmallest;
	int totalFragPct;
	char name[32];
	char line[1024];

	sendSmallest = 9999;
	sendBps = 0;
	recvBps = 0;
	sendPackets = 0;
	sendFragments = 0;
	recvPackets = 0;
	recvFragments = 0;
	sendLargest = 0;
	recvLargest = 0;
	recvSmallest = 9999;
	y = 80;

	if ( !svs.clients ) {
		return;
	}

	SV_Netchan_UpdateProfileStats();

	if ( bPrintToConsole ) {
		Com_Printf( "\n\n" );
	}

	Com_sprintf( line, sizeof( line ), "====================" );
	if ( bPrintToConsole ) {
		Com_Printf( "%s\n", line );
	} else {
		y += 10;
		SV_ProfDraw( y, line );
	}

	Com_sprintf( line, sizeof( line ), "Server Network Profile:" );
	if ( bPrintToConsole ) {
		Com_Printf( "%s\n\n", line );
	} else {
		/* a blank overlay row after the title, as the console's "%s\n\n" */
		y += 10;
		SV_ProfDraw( y, line );
		y += 10;
	}

	Com_sprintf( line, sizeof( line ),
				 "                    | Sent To                "
				 "| Recieved From          | Total Source Traffic   |" );
	if ( bPrintToConsole ) {
		Com_Printf( "%s\n", line );
	} else {
		y += 10;
		SV_ProfDraw( y, line );
	}

	Com_sprintf( line, sizeof( line ),
				 "              Source|   bps|  max|  min|frag%%"
				 "|   bps|  max|  min|frag%%|   bps|  max|  min|frag%%|" );
	if ( bPrintToConsole ) {
		Com_Printf( "%s\n", line );
	} else {
		y += 10;
		SV_ProfDraw( y, line );
	}

	if ( svs.pOOBProf ) {
		prof = (netProfileInfo_t *)svs.pOOBProf;
		sendBps = prof->send.iBytesPerSecond;
		sendPackets = prof->send.iCountedPackets;
		sendFragments = prof->send.iCountedFragments;
		recvBps = prof->receive.iBytesPerSecond;
		recvPackets = prof->receive.iCountedPackets;
		recvFragments = prof->receive.iCountedFragments;

		/* a running min and max, as in the client loop below */
		if ( prof->send.iLargestPacket > sendLargest ) {
			sendLargest = prof->send.iLargestPacket;
		}
		if ( prof->send.iSmallestPacket < sendSmallest ) {
			sendSmallest = prof->send.iSmallestPacket;
		}
		if ( prof->receive.iLargestPacket > recvLargest ) {
			recvLargest = prof->receive.iLargestPacket;
		}
		if ( prof->receive.iSmallestPacket < recvSmallest ) {
			recvSmallest = prof->receive.iSmallestPacket;
		}
	}

	for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
		if ( !cl->state || !cl->netchan.pProf ) {
			continue;
		}
		prof = cl->netchan.pProf;

		sendBps += prof->send.iBytesPerSecond;
		sendPackets += prof->send.iCountedPackets;
		sendFragments += prof->send.iCountedFragments;
		recvBps += prof->receive.iBytesPerSecond;
		recvPackets += prof->receive.iCountedPackets;
		recvFragments += prof->receive.iCountedFragments;

		if ( prof->send.iLargestPacket > sendLargest ) {
			sendLargest = prof->send.iLargestPacket;
		}
		if ( prof->send.iSmallestPacket < sendSmallest ) {
			sendSmallest = prof->send.iSmallestPacket;
		}
		if ( prof->receive.iLargestPacket > recvLargest ) {
			recvLargest = prof->receive.iLargestPacket;
		}
		if ( prof->receive.iSmallestPacket < recvSmallest ) {
			recvSmallest = prof->receive.iSmallestPacket;
		}
	}

	totalFragPct = ( sendPackets + recvPackets <= 0 || sendFragments + recvFragments <= 0 )
				   ? 0 : 100 * ( sendFragments + recvFragments ) / ( sendPackets + recvPackets );
	Com_sprintf( line, sizeof( line ),
				 "              Totals:%6i|%5i|%5i| %3i%%"
				 "|%6i|%5i|%5i| %3i%%|%6i|%5i|%5i| %3i%%|",
				 sendBps, sendLargest, sendSmallest,
				 sendPackets ? 100 * sendFragments / sendPackets : 0,
				 recvBps, recvLargest, recvSmallest,
				 recvPackets ? 100 * recvFragments / recvPackets : 0,
				 sendBps + recvBps,
				 ( sendLargest > recvLargest ) ? sendLargest : recvLargest,
				 ( sendSmallest < recvSmallest ) ? sendSmallest : recvSmallest,
				 totalFragPct );
	if ( bPrintToConsole ) {
		Com_Printf( "%s\n", line );
	} else {
		y += 10;
		SV_ProfDraw( y, line );
	}

	if ( svs.pOOBProf ) {
		int fragPct;

		prof = (netProfileInfo_t *)svs.pOOBProf;
		fragPct = ( prof->send.iCountedPackets + prof->receive.iCountedPackets <= 0
					|| prof->send.iCountedFragments + prof->receive.iCountedFragments <= 0 )
				  ? 0 : 100 * ( prof->send.iCountedFragments + prof->receive.iCountedFragments )
				  / ( prof->send.iCountedPackets + prof->receive.iCountedPackets );
		Com_sprintf( line, sizeof( line ),
					 "  OutOfBand Messages: %5i|%5i|%5i| %3i%%"
					 "| %5i|%5i|%5i| %3i%%| %5i|%5i|%5i| %3i%%|",
					 prof->send.iBytesPerSecond, prof->send.iLargestPacket,
					 prof->send.iSmallestPacket, prof->send.iFragmentPercentage,
					 prof->receive.iBytesPerSecond, prof->receive.iLargestPacket,
					 prof->receive.iSmallestPacket,
					 prof->receive.iFragmentPercentage,
					 prof->send.iBytesPerSecond + prof->receive.iBytesPerSecond,
					 ( prof->send.iLargestPacket > prof->receive.iLargestPacket )
					 ? prof->send.iLargestPacket : prof->receive.iLargestPacket,
					 ( prof->send.iSmallestPacket < prof->receive.iSmallestPacket )
					 ? prof->send.iSmallestPacket : prof->receive.iSmallestPacket,
					 fragPct );
		if ( bPrintToConsole ) {
			Com_Printf( "%s\n", line );
		} else {
			y += 10;
			SV_ProfDraw( y, line );
		}
	} else {
		Com_sprintf( line, sizeof( line ),
					 "  OutOfBand Messages:     0|    0|    0|   - "
					 "|     0|    0|    0|   - |     0|    0|    0|   - |" );
		if ( bPrintToConsole ) {
			Com_Printf( "%s\n", line );
		} else {
			y += 10;
			SV_ProfDraw( y, line );
		}
	}

	for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
		if ( !cl->state ) {
			continue;
		}

		strncpy( name, cl->name, 17 );
		name[16] = 0;

		prof = cl->netchan.pProf;
		if ( prof ) {
			int fragPct;

			fragPct = ( prof->send.iCountedPackets + prof->receive.iCountedPackets <= 0
						|| prof->send.iCountedFragments + prof->receive.iCountedFragments <= 0 )
					  ? 0 : 100 * ( prof->send.iCountedFragments + prof->receive.iCountedFragments )
					  / ( prof->send.iCountedPackets + prof->receive.iCountedPackets );
			Com_sprintf( line, sizeof( line ),
						 "#%2i-%16s: %5i|%5i|%5i| %3i%%"
						 "| %5i|%5i|%5i| %3i%%| %5i|%5i|%5i| %3i%%|",
						 i, name,
						 prof->send.iBytesPerSecond, prof->send.iLargestPacket,
						 prof->send.iSmallestPacket,
						 prof->send.iFragmentPercentage,
						 prof->receive.iBytesPerSecond,
						 prof->receive.iLargestPacket,
						 prof->receive.iSmallestPacket,
						 prof->receive.iFragmentPercentage,
						 prof->send.iBytesPerSecond + prof->receive.iBytesPerSecond,
						 ( prof->send.iLargestPacket > prof->receive.iLargestPacket )
						 ? prof->send.iLargestPacket : prof->receive.iLargestPacket,
						 ( prof->send.iSmallestPacket < prof->receive.iSmallestPacket )
						 ? prof->send.iSmallestPacket : prof->receive.iSmallestPacket,
						 fragPct );
			if ( bPrintToConsole ) {
				Com_Printf( "%s\n", line );
			} else {
				y += 10;
				SV_ProfDraw( y, line );
			}
		} else {
			Com_sprintf( line, sizeof( line ),
						 "#%2i-%16s:     0|    0|    0|   0%%"
						 "|     0|    0|    0|   0%%|     0|    0|    0|   0%%|",
						 i, name );
			if ( bPrintToConsole ) {
				Com_Printf( "%s\n", line );
			} else {
				y += 10;
				SV_ProfDraw( y, line );
			}
		}
	}
}
