#define DECL_ORDER_SV_INIT_MP	/* decl order */
#include "server.h"

#include <string.h>
#include <stdlib.h>

extern void Hunk_FreeTempMemory( void *buf );   /* universal/com_memory.c */

int         sv_rollingServerId = 0;
vm_t        *vm = NULL;
cvar_t      *sv_master[MAX_MASTER_SERVERS];

extern void FS_ClearMemory( void );

#define sv_emptyString  ""

void SV_SetConfigstring( unsigned int index, const char *val ) {
	int i;
	int len;
	client_t    *client;
	int maxChunkSize = MAX_STRING_CHARS - 24;

	if ( (int)index < 0 || (int)index >= MAX_CONFIGSTRINGS ) {
		Com_Error( ERR_DROP, "\x15SV_SetConfigstring: bad index %i\n", index );
	}

	if ( !val ) {
		val = sv_emptyString;
	}

	if ( !strcmp( val, sv.configstrings[index] ) ) {
		return;
	}

	Z_Free( sv.configstrings[index] );
	sv.configstrings[index] = CopyStringInternal( val );

	if ( sv.state == SS_GAME || sv.restarting ) {
		for ( i = 0, client = svs.clients ; i < sv_maxclients->integer ; i++, client++ ) {
			if ( client->state < CS_PRIMED ) {
				continue;
			}

			len = strlen( val );
			if ( len >= maxChunkSize ) {
				int sent = 0;
				int remaining = len;
				const char  *cmd;
				char buf[MAX_STRING_CHARS];

				while ( remaining > 0 ) {
					if ( sent == 0 ) {
						cmd = "x";
					} else if ( remaining < maxChunkSize ) {
						cmd = "z";
					} else {
						cmd = "y";
					}
					Q_strncpyz( buf, &val[sent], maxChunkSize );

					SV_SendServerCommand( client, qtrue, "%s %i %s", cmd, index, buf );

					sent += ( maxChunkSize - 1 );
					remaining -= ( maxChunkSize - 1 );
				}
			} else {
				SV_SendServerCommand( client, qtrue, "d %i %s", index, val );
			}
		}
	}
}

void SV_GetConfigstring( unsigned int index, char *buffer, int bufferSize ) {
	if ( bufferSize < 1 ) {
		Com_Error( ERR_DROP, "\x15SV_GetConfigstring: bufferSize == %i", bufferSize );
	}
	if ( (int)index < 0 || (int)index >= MAX_CONFIGSTRINGS ) {
		Com_Error( ERR_DROP, "\x15SV_GetConfigstring: bad index %i\n", index );
	}

	if ( !sv.configstrings[index] ) {
		buffer[0] = 0;
		return;
	}

	Q_strncpyz( buffer, sv.configstrings[index], bufferSize );
}

const char *SV_GetConfigstringConstPtr_m( int index ) {
	if ( sv.configstrings[index] ) {
		return sv.configstrings[index];
	}
	return sv_emptyString;
}

const char *SV_GetConfigstringConst( int start, int max, const char *key ) {
	int i;

	for ( i = 0 ; i < max ; i++ ) {
		if ( !sv.configstrings[start + i][0] ) {
			return sv_emptyString;
		}
		if ( !_stricmp( key, sv.configstrings[start + i] ) ) {
			return sv.configstrings[start + max + i];
		}
	}

	return sv_emptyString;
}

void SV_SetConfigValueForKey( int start, int max, const char *key, const char *value ) {
	int i;

	for ( i = 0 ; i < max ; i++ ) {
		if ( !sv.configstrings[start + i][0] ) {
			SV_SetConfigstring( start + i, key );
			break;
		}
		if ( !_stricmp( key, sv.configstrings[start + i] ) ) {
			break;
		}
	}

	if ( i == max ) {
		Com_Error( ERR_DROP, "\x15SV_SetConfigValueForKey: overflow" );
	}

	SV_SetConfigstring( start + max + i, value );
}

void SV_SetUserinfo( int index, const char *userinfo ) {
	if ( index < 0 || index >= sv_maxclients->integer ) {
		Com_Error( ERR_DROP, "\x15SV_SetUserinfo: bad index %i\n", index );
	}

	if ( !userinfo ) {
		userinfo = sv_emptyString;
	}

	Q_strncpyz( svs.clients[index].userinfo, userinfo, sizeof( svs.clients[index].userinfo ) );
	Q_strncpyz( svs.clients[index].name, Info_ValueForKey( userinfo, "name" ), sizeof( svs.clients[index].name ) );
}

void SV_GetUserinfo( int index, char *buffer, int bufferSize ) {
	if ( bufferSize < 1 ) {
		Com_Error( ERR_DROP, "\x15SV_GetUserinfo: bufferSize == %i", bufferSize );
	}
	if ( index < 0 || index >= sv_maxclients->integer ) {
		Com_Error( ERR_DROP, "\x15SV_GetUserinfo: bad index %i\n", index );
	}

	Q_strncpyz( buffer, svs.clients[index].userinfo, bufferSize );
}

gentity_t *SV_GentityNum( int num );

void SV_CreateBaseline( void ) {
	gentity_t   *svent;
	int entnum;

	for ( entnum = 1 ; entnum < sv.num_entities ; entnum++ ) {
		svent = SV_GentityNum( entnum );

		if ( !svent->r.linked ) {
			continue;
		}

		svent->s.number = entnum;

		sv.svEntities[entnum].baseline = svent->s;
		sv.svEntities[entnum].baselineSvFlags = svent->r.svFlags;
		sv.svEntities[entnum].baselineSingleClient = svent->r.singleClient;
		VectorCopy( svent->r.absmin, sv.svEntities[entnum].baselineAbsmin );
		VectorCopy( svent->r.absmax, sv.svEntities[entnum].baselineAbsmax );
	}
}

void SV_BoundMaxClients( int minimum ) {
	// get the current maxclients value
	Cvar_Get( "sv_maxclients", "20", 0 );         // NERVE - SMF - changed to 20 from 8

	sv_maxclients->modified = qfalse;

	if ( sv_maxclients->integer < minimum ) {
		Cvar_Set( "sv_maxclients", va( "%i", minimum ) );
	} else if ( sv_maxclients->integer > MAX_CLIENTS ) {
		Cvar_Set( "sv_maxclients", va( "%i", MAX_CLIENTS ) );
	}
}

void SV_Startup( void ) {
	if ( svs.initialized ) {
		Com_Error( ERR_FATAL, "\x15SV_Startup: svs.initialized" );
	}

	SV_BoundMaxClients( 1 );

	svs.clients = (client_t *)calloc( sv_maxclients->integer * sizeof( client_t ), 1 );
	if ( !svs.clients ) {
		Com_Error( ERR_FATAL, "\x15SV_Startup: unable to allocate svs.clients" );
	}

	if ( com_dedicated->integer ) {
		svs.numSnapshotEntities = sv_maxclients->integer * PACKET_BACKUP * 64;
		svs.numSnapshotClients = sv_maxclients->integer * PACKET_BACKUP * sv_maxclients->integer;
	} else {
		svs.numSnapshotEntities = sv_maxclients->integer * 4 * 64;
		svs.numSnapshotClients = sv_maxclients->integer * 4 * sv_maxclients->integer;
	}
	svs.initialized = qtrue;
	Cvar_Set( "sv_running", "1" );
}

void SV_ChangeMaxClients( void ) {
	int oldMaxClients;
	int i;
	client_t    *oldClients;
	int count;

	count = 0;
	for ( i = 0 ; i < sv_maxclients->integer ; i++ ) {
		if ( svs.clients[i].state >= CS_CONNECTED ) {
			if ( i > count ) {
				count = i;
			}
		}
	}
	count++;

	oldMaxClients = sv_maxclients->integer;
	SV_BoundMaxClients( count );
	if ( sv_maxclients->integer == oldMaxClients ) {
		return;
	}

	oldClients = (client_t *)Hunk_AllocateTempMemoryInternal( count * sizeof( client_t ) );
	for ( i = 0 ; i < count ; i++ ) {
		if ( svs.clients[i].state >= CS_CONNECTED ) {
			oldClients[i] = svs.clients[i];
		} else {
			Com_Memset( &oldClients[i], 0, sizeof( client_t ) );
		}
	}

	free( svs.clients );
	svs.clients = (client_t *)calloc( sv_maxclients->integer * sizeof( client_t ), 1 );
	if ( !svs.clients ) {
		Com_Error( ERR_FATAL, "\x15SV_Startup: unable to allocate svs.clients" );
	}
	Com_Memset( svs.clients, 0, sv_maxclients->integer * sizeof( client_t ) );

	for ( i = 0 ; i < count ; i++ ) {
		if ( oldClients[i].state >= CS_CONNECTED ) {
			svs.clients[i] = oldClients[i];
		}
	}

	Hunk_FreeTempMemory( oldClients );

	if ( com_dedicated->integer ) {
		svs.numSnapshotEntities = sv_maxclients->integer * PACKET_BACKUP * 64;
		svs.numSnapshotClients = sv_maxclients->integer * PACKET_BACKUP * sv_maxclients->integer;
	} else {
		svs.numSnapshotEntities = sv_maxclients->integer * 4 * 64;
		svs.numSnapshotClients = sv_maxclients->integer * 4 * sv_maxclients->integer;
	}
}

void SV_SetExpectedHunkUsage( const char *mapname ) {
	int len;
	fileHandle_t f;
	char        *buf;
	char        *parse;
	char        *token;

	len = FS_FOpenFileByMode( "hunkusage.dat", &f, FS_READ );
	if ( len >= 0 ) {
		buf = (char *)Z_MallocInternal( len + 1 );
		memset( buf, 0, len + 1 );
		FS_Read( buf, len, f );
		FS_FCloseFile( f );

		parse = buf;
		while ( 1 ) {
			token = Com_Parse( &parse );
			if ( !token || !token[0] ) {
				break;
			}

			if ( Q_strcasecmp( token, (char *)mapname ) ) {
				continue;
			}

			token = Com_Parse( &parse );
			if ( token && token[0] ) {
				Cvar_Set( "com_expectedhunkusage", token );
				Z_Free( buf );
				return;
			}
		}

		Z_Free( buf );
	}
	Cvar_Set( "com_expectedhunkusage", "-1" );
}

void SV_ClearServer( void ) {
	int i;

	for ( i = 0 ; i < MAX_CONFIGSTRINGS ; i++ ) {
		if ( sv.configstrings[i] ) {
			Z_Free( sv.configstrings[i] );
		}
	}

	Com_Memset( &sv, 0, sizeof( sv ) );
}

void SV_EnableArchivedSnapshot( qboolean enable ) {
	svs.archiveEnabled = enable;
	if ( !enable ) {
		return;
	}
	if ( svs.archivedSnapshotFrames ) {
		return;
	}

	svs.cachedSnapshotFrames   = (cachedSnapshot_t *)Z_MallocInternal( SV_CACHED_SNAPSHOT_FRAMES_BYTES );
	svs.cachedSnapshotEntities = (archivedEntity_t *)Z_MallocInternal( SV_CACHED_SNAPSHOT_ENTITIES_BYTES );
	svs.archivedSnapshotFrames = (archivedSnapshot_t *)Z_MallocInternal( SV_ARCHIVED_SNAPSHOT_FRAMES_BYTES );
	svs.archivedSnapshotBuffer = (byte *)Z_MallocInternal( SV_ARCHIVED_SNAPSHOT_BUFFER_BYTES );
	svs.cachedSnapshotClients  = (cachedClient_t *)Z_MallocInternal( SV_CACHED_SNAPSHOT_CLIENTS_BYTES );
}

void SV_InitArchivedSnapshot( void ) {
	svs.archiveEnabled = qfalse;
	svs.nextArchivedSnapshotFrames = 0;
	svs.nextArchivedSnapshotBuffer = 0;
	svs.nextCachedSnapshotEntities = 0;
	svs.nextCachedSnapshotClients = 0;
	svs.nextCachedSnapshotFrames = 0;
}

static void SV_FreeArchivedSnapshot( void ) {
	if ( svs.cachedSnapshotFrames ) {
		Z_Free( svs.cachedSnapshotFrames );
		svs.cachedSnapshotFrames = NULL;
	}
	if ( svs.cachedSnapshotEntities ) {
		Z_Free( svs.cachedSnapshotEntities );
		svs.cachedSnapshotEntities = NULL;
	}
	if ( svs.archivedSnapshotFrames ) {
		Z_Free( svs.archivedSnapshotFrames );
		svs.archivedSnapshotFrames = NULL;
	}
	if ( svs.archivedSnapshotBuffer ) {
		Z_Free( svs.archivedSnapshotBuffer );
		svs.archivedSnapshotBuffer = NULL;
	}
	if ( svs.cachedSnapshotClients ) {
		Z_Free( svs.cachedSnapshotClients );
		svs.cachedSnapshotClients = NULL;
	}
}

void XModelEnforceExist( int enforce );

void SV_SpawnServer( const char *server ) {
	client_t    *client;
	int i;
	int checksum;
	int matchState;
	char systemInfo[MAX_STRING_CHARS];
	const char  *p;

	XModelEnforceExist( Cvar_Get( "cl_xmodelcheck", "0", CVAR_ARCHIVE | CVAR_LATCH )->integer );

	if ( Cvar_VariableValue( "sv_running" ) ) {
		matchState = VM_Call( vm, GAME_GET_MATCH_STATE );

		for ( i = 0, client = svs.clients ; i < sv_maxclients->integer ; i++, client++ ) {
			if ( client->state >= CS_PRIMED ) {
				NET_OutOfBandPrint( NS_SERVER, client->netchan.remoteAddress,
									va( "loadingnewmap\n%s\n%s", server, sv_gametype->string ) );
			}
		}

		NET_Sleep( 250 );
	} else {
		matchState = 0;
	}

#ifndef DEDICATED
	CL_MapLoading();
#endif
	CL_ShutdownCGame();
	CL_ShutdownUI();
	SV_ShutdownGameProgs();

	Com_Printf( "------ Server Initialization ------\n" );
	Com_Printf( "Server: %s\n", server );

	Hunk_Clear();
	SV_ClearServer();

	FS_Shutdown( qtrue );
	FS_ClearPakReferences( 0 );

	srand( Sys_Milliseconds() );
	sv.checksumFeed = ( ( (int)rand() << 16 ) ^ rand() ) ^ Sys_Milliseconds();
	FS_Restart( sv.checksumFeed );

	FS_ClearMemory();

	for ( i = 0 ; i < MAX_CONFIGSTRINGS ; i++ ) {
		sv.configstrings[i] = CopyStringInternal( sv_emptyString );
	}

	if ( !Cvar_VariableValue( "sv_running" ) ) {
		Com_Restart();
		SV_Startup();
	} else {
		Com_InitDObj();
		if ( sv_maxclients->modified ) {
			SV_ChangeMaxClients();
		}
	}

	svs.snapshotEntities = (entityState_t *)Hunk_AllocInternal(
		sizeof( entityState_t ) * svs.numSnapshotEntities );
	svs.nextSnapshotEntities = 0;
	svs.snapshotClients = Hunk_AllocInternal(
		SV_SNAPSHOT_CLIENT_SIZE * svs.numSnapshotClients );
	svs.nextSnapshotClients = 0;
	SV_InitArchivedSnapshot();

	svs.snapFlagServerBit ^= 4;

	Cvar_Set( "nextmap", "map_restart" );
	SV_SetExpectedHunkUsage( va( "maps/mp/%s.bsp", server ) );
	Cvar_Set( "cl_paused", "0" );

	CM_LoadMap( va( "maps/mp/%s.bsp", server ), qfalse, &checksum );
	Cvar_Set( "mapname", server );

	sv_rollingServerId = (unsigned char)( sv_rollingServerId + 16 );
	if ( ( sv_rollingServerId & 0xF0 ) == 0 ) {
		sv_rollingServerId += 16;
	}
	Cvar_Set( "sv_serverid", va( "%i", sv_rollingServerId ) );

	sv.serverId = com_frameTime;
	sv.state = SS_LOADING;
	Cvar_Set( "sv_serverRestarting", "1" );

	Com_LoadSoundAliases( va( "maps/mp/%s.bsp", server ), 2 );

	XAnimSetUser( 1 );
	SV_InitGameProgs( matchState );

	for ( i = 0 ; i < 3 ; i++ ) {
		svs.time += 100;
		SV_RunFrame();
	}

	SV_CreateBaseline();

	for ( i = 0 ; i < sv_maxclients->integer ; i++ ) {
		if ( svs.clients[i].state >= CS_CONNECTED ) {
			const char  *reject;

			reject = (const char *)VM_Call( vm, GAME_CLIENT_CONNECT, i, svs.clients[i].scriptId );
			if ( reject ) {
				SV_DropClient( &svs.clients[i], reject );
			} else {
				svs.clients[i].state = CS_CONNECTED;
			}
		}
	}

	if ( sv_pure->integer ) {
		p = FS_LoadedPakChecksums();
		Cvar_Set( "sv_paks", p );
		if ( strlen( p ) == 0 ) {
			Com_Printf( "WARNING: sv_pure set but no PK3 files loaded\n" );
		}
		p = FS_LoadedPakNames();
		Cvar_Set( "sv_pakNames", p );
	} else {
		Cvar_Set( "sv_paks", sv_emptyString );
		Cvar_Set( "sv_pakNames", sv_emptyString );
	}

	p = FS_ReferencedPakChecksums();
	Cvar_Set( "sv_referencedPaks", p );
	p = FS_ReferencedPakNames();
	Cvar_Set( "sv_referencedPakNames", p );

	Q_strncpyz( systemInfo, Cvar_InfoString_Big( CVAR_SYSTEMINFO ), sizeof( systemInfo ) );
	cvar_modifiedFlags &= ~CVAR_SYSTEMINFO;
	SV_SetConfigstring( CS_SYSTEMINFO, systemInfo );

	SV_SetConfigstring( CS_SERVERINFO, Cvar_InfoString( CVAR_SERVERINFO ) );
	cvar_modifiedFlags &= ~CVAR_SERVERINFO;

	SV_SetConfig( CS_SCRIPT_KV_BASE, CS_SCRIPT_KV_COUNT, CVAR_WOLFINFO );
	cvar_modifiedFlags &= ~CVAR_WOLFINFO;

	sv.state = SS_GAME;
	SV_Heartbeat_f();
	Cvar_Set( "sv_serverRestarting", "0" );
	Com_Printf( "-----------------------------------\n" );
}

void SV_Init( void ) {
	SV_AddOperatorCommands();

	sv_gametype = Cvar_Get( "g_gametype", "dm", CVAR_LATCH | CVAR_SERVERINFO );
	Cvar_Get( "sv_keywords", "", CVAR_SERVERINFO );
	Cvar_Get( "protocol", va( "%i", PROTOCOL_VERSION ), CVAR_ROM | CVAR_SERVERINFO );
	sv_mapname = Cvar_Get( "mapname", "nomap", CVAR_ROM | CVAR_SERVERINFO );
	sv_privateClients = Cvar_Get( "sv_privateClients", "0", CVAR_SERVERINFO );
	sv_hostname = Cvar_Get( "sv_hostname", "CoDHost", CVAR_ARCHIVE | CVAR_SERVERINFO );
	sv_maxclients = Cvar_Get( "sv_maxclients", "20", CVAR_LATCH | CVAR_SERVERINFO );

	sv_maxRate = Cvar_Get( "sv_maxRate", "0", CVAR_ARCHIVE | CVAR_SERVERINFO );
	sv_minPing = Cvar_Get( "sv_minPing", "0", CVAR_ARCHIVE | CVAR_SERVERINFO );
	sv_maxPing = Cvar_Get( "sv_maxPing", "0", CVAR_ARCHIVE | CVAR_SERVERINFO );
	sv_floodProtect = Cvar_Get( "sv_floodProtect", "1", CVAR_ARCHIVE | CVAR_SERVERINFO );
	sv_allowAnonymous = Cvar_Get( "sv_allowAnonymous", "0", CVAR_SERVERINFO );
	sv_showCommands = Cvar_Get( "sv_showCommands", "0", 0 );

	Cvar_Get( "sv_cheats", "1", CVAR_ROM | CVAR_SYSTEMINFO );
	sv_serverid = Cvar_Get( "sv_serverid", "0", CVAR_ROM | CVAR_SYSTEMINFO );
	sv_pure = Cvar_Get( "sv_pure", "1", CVAR_SERVERINFO | CVAR_SYSTEMINFO );
	Cvar_Get( "sv_paks", "", CVAR_ROM | CVAR_SYSTEMINFO );
	Cvar_Get( "sv_pakNames", "", CVAR_ROM | CVAR_SYSTEMINFO );
	Cvar_Get( "sv_referencedPaks", "", CVAR_ROM | CVAR_SYSTEMINFO );
	Cvar_Get( "sv_referencedPakNames", "", CVAR_ROM | CVAR_SYSTEMINFO );

	sv_rconPassword = Cvar_Get( "rconPassword", "", CVAR_TEMP );
	sv_privatePassword = Cvar_Get( "sv_privatePassword", "", CVAR_TEMP );
	sv_fps = Cvar_Get( "sv_fps", "20", CVAR_TEMP );
	sv_timeout = Cvar_Get( "sv_timeout", "240", CVAR_TEMP );
	sv_zombietime = Cvar_Get( "sv_zombietime", "2", CVAR_TEMP );
	Cvar_Get( "nextmap", "", CVAR_TEMP );

	sv_allowDownload = Cvar_Get( "sv_allowDownload", "1", CVAR_ARCHIVE );

	sv_master[0] = Cvar_Get( "sv_master1", "codmaster.activision.com", 0 );
	sv_master[1] = Cvar_Get( "sv_master2", "", CVAR_ARCHIVE );
	sv_master[2] = Cvar_Get( "sv_master3", "", CVAR_ARCHIVE );
	sv_master[3] = Cvar_Get( "sv_master4", "", CVAR_ARCHIVE );
	sv_master[4] = Cvar_Get( "sv_master5", "", CVAR_ARCHIVE );

	sv_reconnectlimit = Cvar_Get( "sv_reconnectlimit", "3", 0 );
	sv_showloss = Cvar_Get( "sv_showloss", "0", 0 );
	sv_padPackets = Cvar_Get( "sv_padPackets", "0", 0 );
	sv_killserver = Cvar_Get( "sv_killserver", "0", 0 );
	sv_onlyVisibleClients = Cvar_Get( "sv_onlyVisibleClients", "0", 0 );
	sv_showAverageBPS = Cvar_Get( "sv_showAverageBPS", "0", 0 );

	Cvar_Get( "g_complaintlimit", "3", CVAR_ARCHIVE );
	sv_mapRotation = Cvar_Get( "sv_mapRotation", "", 0 );
	sv_mapRotationCurrent = Cvar_Get( "sv_mapRotationCurrent", "", 0 );
}

void SV_FinalMessage( const char *message ) {
	int i, j;
	client_t    *cl;

	for ( j = 0 ; j < 2 ; j++ ) {
		for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
			if ( cl->state < CS_CONNECTED ) {
				continue;
			}

			if ( cl->netchan.remoteAddress.type != NA_LOOPBACK ) {
				SV_SendServerCommand( cl, qfalse, "e \"%s\"", message );
				SV_SendServerCommand( cl, qtrue, "w" );
			}

			cl->nextSnapshotTime = -1;
			SV_SendClientSnapshot( cl );
		}
	}
}

void SV_FreeClients( void ) {
	int i;
	client_t    *cl;

	for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
		if ( cl->state >= CS_CONNECTED ) {
			SV_FreeClientScriptId( cl );
		}
	}

	free( svs.clients );
}

void SV_Shutdown( const char *finalmsg ) {
	if ( !com_sv_running || !com_sv_running->integer ) {
		return;
	}

	Com_Printf( "----- Server Shutdown -----\n" );

	if ( svs.clients && !com_errorEntered ) {
		SV_FinalMessage( finalmsg );
	}

	SV_RemoveOperatorCommands();
	SV_MasterShutdown();

	SV_ShutdownGameProgs();
	SV_ClearServer();

	if ( svs.clients ) {
		SV_FreeClients();
	}
	SV_FreeArchivedSnapshot();

	memset( &svs, 0, sizeof( svs ) );

	Cvar_Set( "sv_running", "0" );
	Com_Printf( "---------------------------\n" );

	CL_Disconnect( qfalse );
}
