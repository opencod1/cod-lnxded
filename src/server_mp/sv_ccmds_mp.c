#include "server.h"

#include <string.h>
#include <stdlib.h>
#include <malloc.h>

static qboolean sv_commandsInitialized;

extern void SV_RestartGameProgs( int matchState );
extern void Scr_DumpScriptThreads( void );
extern void MT_DumpTree( void );

#define SV_SNAPFLAG_SERVERCOUNT     4

static client_t *SV_GetPlayerByName( void );
static client_t *SV_GetPlayerByNum( void );
static void SV_Map_f( void );
static void SV_MapRestart_f( void );
char *SV_GetMapRotationToken( void );
void SV_MapRotate_f( void );
static void SV_Kick_f( void );
static void SV_Ban_f( void );
static void SV_BanNum_f( void );
static void SV_KickNum_f( void );
static void SV_Status_f( void );
static void SV_ConSay_f( void );
void SV_Heartbeat_f( void );
static void SV_Serverinfo_f( void );
static void SV_Systeminfo_f( void );
static void SV_DumpUser_f( void );
static void SV_KillServer_f( void );
void SV_ScriptUsage_f( void );
void SV_StringUsage_f( void );
void SV_RemoveOperatorCommands( void );

static client_t *SV_GetPlayerByName( void ) {
	client_t    *cl;
	int i;
	const char  *s;
	char cleanName[64];

	if ( !com_sv_running->integer ) {
		return NULL;
	}

	if ( Cmd_Argc() < 2 ) {
		Com_Printf( "No player specified.\n" );
		return NULL;
	}

	s = Cmd_Argv( 1 );

	for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
		if ( !cl->state ) {
			continue;
		}
		if ( !Q_stricmp( cl->name, s ) ) {
			return cl;
		}

		strncpy( cleanName, cl->name, sizeof( cleanName ) - 1 );
		cleanName[sizeof( cleanName ) - 1] = 0;
		Q_CleanStr( cleanName );

		if ( !Q_stricmp( cleanName, s ) ) {
			return cl;
		}
	}

	Com_Printf( "Player %s is not on the server\n", s );
	return NULL;
}

static client_t *SV_GetPlayerByNum( void ) {
	client_t    *cl;
	int i;
	int idnum;
	const char  *s;

	if ( !com_sv_running->integer ) {
		return NULL;
	}

	if ( Cmd_Argc() < 2 ) {
		Com_Printf( "No player specified.\n" );
		return NULL;
	}

	s = Cmd_Argv( 1 );

	for ( i = 0 ; s[i] ; i++ ) {
		if ( s[i] < '0' || s[i] > '9' ) {
			Com_Printf( "Bad slot number: %s\n", s );
			return NULL;
		}
	}

	idnum = atoi( s );
	if ( idnum < 0 || idnum >= sv_maxclients->integer ) {
		Com_Printf( "Bad client slot: %i\n", idnum );
		return NULL;
	}

	cl = &svs.clients[idnum];
	if ( cl->state == CS_FREE ) {
		Com_Printf( "Client %i is not active\n", idnum );
		return NULL;
	}
	return cl;
}

static void SV_Map_f( void ) {
	const char  *map;
	qboolean cheats;
	char expanded[MAX_QPATH];
	char mapname[MAX_QPATH];

	map = Cmd_Argv( 1 );
	if ( !map ) {
		return;
	}

	if ( Q_stricmpn( map, "mp/", 3 ) && Q_stricmpn( map, "mp\\", 3 ) ) {
		Com_sprintf( expanded, sizeof( expanded ), "maps/mp/%s.bsp", map );
	} else {
		Com_sprintf( expanded, sizeof( expanded ), "maps/%s.bsp", map );
	}

	if ( FS_ReadFile( expanded, NULL ) == -1 ) {
		Com_Printf( "Can't find map %s\n", expanded );
		return;
	}

	cheats = ( Q_stricmp( Cmd_Argv( 0 ), "devmap" ) == 0 );

	if ( Q_stricmpn( map, "mp/", 3 ) && Q_stricmpn( map, "mp\\", 3 ) ) {
		strncpy( mapname, map, 63 );
		mapname[63] = 0;
	} else {
		strncpy( mapname, map + 3, 60 );
		mapname[60] = 0;
	}

	if ( com_sv_running->integer && !_stricmp( mapname, sv_mapname->string ) ) {
		SV_MapRestart_f();
	} else {
		SV_SpawnServer( mapname );
	}

	if ( cheats ) {
		Cvar_Set2( "sv_cheats", "1", qtrue );
	} else {
		Cvar_Set2( "sv_cheats", "0", qtrue );
	}
}

static void SV_MapRestart_f( void ) {
	int i;
	client_t    *client;
	const char  *denied;
	char mapname[MAX_QPATH];
	int matchState;

	if ( com_frameTime == sv.serverId ) {
		return;
	}

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	matchState = VM_Call( vm, GAME_GET_MATCH_STATE );

	if ( !matchState ) {
		if ( sv_gametype->latchedString
			 && _stricmp( sv_gametype->latchedString, sv_gametype->string ) ) {
			Com_Printf( "g_gametype variable change -- restarting.\n" );
			Q_strncpyz( mapname, Cvar_VariableString( "mapname" ), sizeof( mapname ) );
			SV_SpawnServer( mapname );
			return;
		}

		if ( sv_maxclients->modified ) {
			Com_Printf( "sv_maxclients variable change -- restarting.\n" );
			Q_strncpyz( mapname, Cvar_VariableString( "mapname" ), sizeof( mapname ) );
			SV_SpawnServer( mapname );
			return;
		}
	}

	svs.archiveEnabled = qfalse;
	svs.nextArchivedSnapshotFrames = 0;
	svs.nextArchivedSnapshotBuffer = 0;
	svs.nextCachedSnapshotEntities = 0;
	svs.nextCachedSnapshotClients = 0;
	svs.nextCachedSnapshotFrames = 0;
	svs.snapFlagServerBit ^= SV_SNAPFLAG_SERVERCOUNT;

	sv_rollingServerId = ( sv_rollingServerId & 0xF0 ) + ( ( sv_rollingServerId + 1 ) & 0x0F );
	Cvar_Set2( "sv_serverid", va( "%i", sv_rollingServerId ), qtrue );

	sv.serverId = com_frameTime;
	sv.state = SS_LOADING;
	sv.restarting = qtrue;
	Cvar_Set2( "sv_serverRestarting", "1", qtrue );

	xanim_activePoolSlot = 1;
	SV_RestartGameProgs( matchState );

	for ( i = 0 ; i < 3 ; i++ ) {
		svs.time += 100;
		SV_RunFrame();
	}

	for ( i = 0 ; i < sv_maxclients->integer ; i++ ) {
		client = &svs.clients[i];

		if ( client->state < CS_CONNECTED ) {
			continue;
		}

		SV_AddServerCommand( client, 1, "n" );

		denied = (const char *)VM_Call( vm, GAME_CLIENT_CONNECT, i,
										client->scriptId );
		if ( denied ) {
			SV_DropClient( client, denied );
			Com_Printf( "SV_MapRestart_f: dropped client %i - denied!\n", i );
			continue;
		}

		if ( client->state == CS_ACTIVE ) {
			SV_ClientEnterWorld( client, &client->lastUsercmd );
		}
	}

	sv.state = SS_GAME;
	sv.restarting = qfalse;
	Cvar_Set2( "sv_serverRestarting", "0", qtrue );
}

char *SV_GetMapRotationToken( void ) {
	char    *data_p;
	char    *token;
	char    *remainder;

	data_p = sv_mapRotationCurrent->string;

	if ( parseInfo->ungetReady ) {
		parseInfo->ungetReady = qfalse;
		data_p = parseInfo->ungetTokenSave;
		parseInfo->currentLine = parseInfo->ungetLineSave;
	}

	token = Com_ParseExt( &data_p, qtrue );

	if ( !data_p ) {
		Cvar_Set2( "sv_mapRotationCurrent", "", qtrue );
		return NULL;
	}

	remainder = (char *)_alloca( strlen( data_p ) + 1 );
	strcpy( remainder, data_p );
	Cvar_Set2( "sv_mapRotationCurrent", remainder, qtrue );
	return token;
}

void SV_MapRotate_f( void ) {
	char    *token;
	char    *value;

	Com_Printf( "map_rotate...\n\n" );
	Com_Printf( "\"sv_mapRotation\" is:\"%s\"\n\n", sv_mapRotation->string );
	Com_Printf( "\"sv_mapRotationCurrent\" is:\"%s\"\n\n",
				sv_mapRotationCurrent->string );

	if ( !sv_mapRotationCurrent->string[0] ) {
		Cvar_Set2( "sv_mapRotationCurrent", sv_mapRotation->string, qtrue );
	}

	token = SV_GetMapRotationToken();
	if ( !token ) {
		Cvar_Set2( "sv_mapRotationCurrent", sv_mapRotation->string, qtrue );
		token = SV_GetMapRotationToken();
	}

	for ( ;; ) {
		if ( !token ) {
			Com_Printf( "No map specified in sv_mapRotation - forcing map_restart.\n" );
			SV_MapRestart_f();
			return;
		}

		if ( !_stricmp( token, "gametype" ) ) {
			value = SV_GetMapRotationToken();
			if ( !value ) {
				Com_Printf( "No gametype specified after 'gametype' keyword "
							"in sv_mapRotation - forcing map_restart.\n" );
				SV_MapRestart_f();
				return;
			}

			Com_Printf( "Setting g_gametype: %s.\n", value );
			if ( com_sv_running->integer
				 && _stricmp( sv_gametype->string, value ) ) {
				VM_Call( vm, 15, 0 );
			}
			Cvar_Set2( "g_gametype", value, qtrue );

			token = SV_GetMapRotationToken();
			continue;
		}

		if ( !_stricmp( token, "map" ) ) {
			value = SV_GetMapRotationToken();
			if ( !value ) {
				Com_Printf( "No map specified after 'map' keyword in "
							"sv_mapRotation - forcing map_restart.\n" );
				SV_MapRestart_f();
				return;
			}

			Com_Printf( "Setting map: %s.\n", value );
			Cbuf_ExecuteText( EXEC_NOW, va( "map %s\n", value ) );
			return;
		}

		Com_Printf( "Unknown keyword '%s' in sv_mapRotation.\n", token );
		token = SV_GetMapRotationToken();
	}
}

static void SV_Kick_f( void ) {
	client_t    *cl;
	int i;

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "Usage: kick <player name>\nkick all = kick everyone\n" );
		return;
	}

	cl = SV_GetPlayerByName();
	if ( !cl ) {
		if ( !Q_stricmp( Cmd_Argv( 1 ), "all" ) ) {
			for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
				if ( !cl->state ) {
					continue;
				}
				if ( cl->netchan.remoteAddress.type == NA_LOOPBACK ) {
					continue;
				}
				SV_DropClient( cl, "EXE_PLAYERKICKED" );
				cl->lastPacketTime = svs.time;
			}
		}
		return;
	}

	if ( cl->netchan.remoteAddress.type == NA_LOOPBACK ) {
		SV_SendServerCommand( NULL, 0, "e \"EXE_CANNOTKICKHOSTPLAYER\"" );
		return;
	}
	SV_DropClient( cl, "EXE_PLAYERKICKED" );
	cl->lastPacketTime = svs.time;
}

static void SV_Ban_f( void ) {
	client_t    *cl;

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "Usage: banUser <player name>\n" );
		return;
	}

	cl = SV_GetPlayerByName();
	if ( !cl ) {
		return;
	}

	if ( cl->netchan.remoteAddress.type == NA_LOOPBACK ) {
		SV_SendServerCommand( NULL, 0, "e \"EXE_CANNOTKICKHOSTPLAYER\"" );
		return;
	}

	if ( !svs.authorizeAddress.ip[0] && svs.authorizeAddress.type != NA_BAD ) {
		Com_Printf( "Resolving %s\n", "codauthorize.activision.com" );
		if ( !NET_StringToAdr( "codauthorize.activision.com", &svs.authorizeAddress ) ) {
			Com_Printf( "Couldn't resolve address\n" );
			return;
		}
		svs.authorizeAddress.port = BigShort( (short)PORT_AUTHORIZE );
		Com_Printf( "%s resolved to %i.%i.%i.%i:%i\n",
					"codauthorize.activision.com",
					svs.authorizeAddress.ip[0], svs.authorizeAddress.ip[1],
					svs.authorizeAddress.ip[2], svs.authorizeAddress.ip[3],
					BigShort( (short)svs.authorizeAddress.port ) );
	}

	if ( svs.authorizeAddress.type != NA_BAD ) {
		NET_OutOfBandPrint( NS_SERVER, svs.authorizeAddress,
							"banUser %i.%i.%i.%i",
							cl->netchan.remoteAddress.ip[0],
							cl->netchan.remoteAddress.ip[1],
							cl->netchan.remoteAddress.ip[2],
							cl->netchan.remoteAddress.ip[3] );
		Com_Printf( "%s was banned from coming back\n", cl->name );
	}
}

static void SV_BanNum_f( void ) {
	client_t    *cl;

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "Usage: banClient <client number>\n" );
		return;
	}

	cl = SV_GetPlayerByNum();
	if ( !cl ) {
		return;
	}

	if ( cl->netchan.remoteAddress.type == NA_LOOPBACK ) {
		SV_SendServerCommand( NULL, 0, "e \"EXE_CANNOTKICKHOSTPLAYER\"" );
		return;
	}

	if ( !svs.authorizeAddress.ip[0] && svs.authorizeAddress.type != NA_BAD ) {
		Com_Printf( "Resolving %s\n", "codauthorize.activision.com" );
		if ( !NET_StringToAdr( "codauthorize.activision.com", &svs.authorizeAddress ) ) {
			Com_Printf( "Couldn't resolve address\n" );
			return;
		}
		svs.authorizeAddress.port = BigShort( (short)PORT_AUTHORIZE );
		Com_Printf( "%s resolved to %i.%i.%i.%i:%i\n",
					"codauthorize.activision.com",
					svs.authorizeAddress.ip[0], svs.authorizeAddress.ip[1],
					svs.authorizeAddress.ip[2], svs.authorizeAddress.ip[3],
					BigShort( (short)svs.authorizeAddress.port ) );
	}

	if ( svs.authorizeAddress.type != NA_BAD ) {
		NET_OutOfBandPrint( NS_SERVER, svs.authorizeAddress,
							"banUser %i.%i.%i.%i",
							cl->netchan.remoteAddress.ip[0],
							cl->netchan.remoteAddress.ip[1],
							cl->netchan.remoteAddress.ip[2],
							cl->netchan.remoteAddress.ip[3] );
		Com_Printf( "%s was banned from coming back\n", cl->name );
	}
}

static void SV_KickNum_f( void ) {
	client_t    *cl;

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "Usage: kicknum <client number>\n" );
		return;
	}

	cl = SV_GetPlayerByNum();
	if ( !cl ) {
		return;
	}

	if ( cl->netchan.remoteAddress.type == NA_LOOPBACK ) {
		SV_SendServerCommand( NULL, 0, "e \"EXE_CANNOTKICKHOSTPLAYER\"" );
		return;
	}

	SV_DropClient( cl, "EXE_PLAYERKICKED" );
	cl->lastPacketTime = svs.time;
}

static void SV_Status_f( void ) {
	int i;
	int j;
	int l;
	int ping;
	int score;
	client_t        *cl;
	const char      *s;

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	Com_Printf( "map: %s\n", sv_mapname->string );
	Com_Printf( "num score ping name            lastmsg address               qport rate\n" );
	Com_Printf( "--- ----- ---- --------------- ------- --------------------- ----- -----\n" );

	for ( i = 0, cl = svs.clients ; i < sv_maxclients->integer ; i++, cl++ ) {
		if ( !cl->state ) {
			continue;
		}

		Com_Printf( "%3i ", i );

		score = vm ? VM_Call( vm, GAME_GET_CLIENT_SCORE, cl - svs.clients ) : 0;
		Com_Printf( "%5i ", score );

		if ( cl->state == CS_CONNECTED ) {
			Com_Printf( "CNCT " );
		} else if ( cl->state == CS_ZOMBIE ) {
			Com_Printf( "ZMBI " );
		} else {
			ping = cl->ping;
			if ( ping >= 9999 ) {
				ping = 9999;
			}
			Com_Printf( "%4i ", ping );
		}

		Com_Printf( "%s", cl->name );
		l = 16 - (int)strlen( cl->name );
		for ( j = 0 ; j < l ; j++ ) {
			Com_Printf( " " );
		}

		Com_Printf( "%7i ", svs.time - cl->lastPacketTime );

		s = NET_AdrToString( cl->netchan.remoteAddress );
		Com_Printf( "%s", s );
		l = 22 - (int)strlen( s );
		for ( j = 0 ; j < l ; j++ ) {
			Com_Printf( " " );
		}

		Com_Printf( "%5i", cl->netchan.qport );
		Com_Printf( " %5i", cl->rate );
		Com_Printf( "\n" );
	}

	Com_Printf( "\n" );
}

static void SV_ConSay_f( void ) {
	char    *p;
	char text[1024];

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	if ( Cmd_Argc() < 2 ) {
		return;
	}

	strcpy( text, "console: " );
	p = Cmd_Args();

	if ( *p == '"' ) {
		p++;
		p[strlen( p ) - 1] = 0;
	}

	strcat( text, p );

	SV_SendServerCommand( NULL, 0, "h \"\x15%s\"", text );
}

void SV_Heartbeat_f( void ) {
	svs.nextHeartbeatTime = -9999999;
}

static void SV_Serverinfo_f( void ) {
	Com_Printf( "Server info settings:\n" );
	Info_Print( Cvar_InfoString( CVAR_SERVERINFO ) );
}

static void SV_Systeminfo_f( void ) {
	Com_Printf( "System info settings:\n" );
	Info_Print( Cvar_InfoString( CVAR_SYSTEMINFO ) );
}

static void SV_DumpUser_f( void ) {
	client_t    *cl;

	if ( !com_sv_running->integer ) {
		Com_Printf( "Server is not running.\n" );
		return;
	}

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "Usage: info <userid>\n" );
		return;
	}

	cl = SV_GetPlayerByName();
	if ( !cl ) {
		return;
	}

	Com_Printf( "userinfo\n" );
	Com_Printf( "--------\n" );
	Info_Print( cl->userinfo );
}

static void SV_KillServer_f( void ) {
	Com_Shutdown( "EXE_SERVERKILLED" );
}

static void SV_GameCompleteStatus_f( void ) {
	SV_MasterGameCompleteStatus();
}

void SV_ScriptUsage_f( void ) {
	Scr_DumpScriptThreads();
}

void SV_StringUsage_f( void ) {
	MT_DumpTree();
}

void SV_AddOperatorCommands( void ) {
	if ( sv_commandsInitialized ) {
		return;
	}
	sv_commandsInitialized = qtrue;

	Cmd_AddCommand( "heartbeat", SV_Heartbeat_f );
	Cmd_AddCommand( "kick", SV_Kick_f );
	Cmd_AddCommand( "banUser", SV_Ban_f );
	Cmd_AddCommand( "banClient", SV_BanNum_f );
	Cmd_AddCommand( "clientkick", SV_KickNum_f );
	Cmd_AddCommand( "status", SV_Status_f );
	Cmd_AddCommand( "serverinfo", SV_Serverinfo_f );
	Cmd_AddCommand( "systeminfo", SV_Systeminfo_f );
	Cmd_AddCommand( "dumpuser", SV_DumpUser_f );
	Cmd_AddCommand( "map_restart", SV_MapRestart_f );
	Cmd_AddCommand( "map", SV_Map_f );
	Cmd_AddCommand( "map_rotate", SV_MapRotate_f );
	Cmd_AddCommand( "gameCompleteStatus", SV_GameCompleteStatus_f );
	Cmd_AddCommand( "devmap", SV_Map_f );
	Cmd_AddCommand( "killserver", SV_KillServer_f );

	if ( com_dedicated->integer ) {
		Cmd_AddCommand( "say", SV_ConSay_f );
	}

	Cmd_AddCommand( "scriptUsage", SV_ScriptUsage_f );
	Cmd_AddCommand( "stringUsage", SV_StringUsage_f );
}

void SV_RemoveOperatorCommands( void ) {
}
