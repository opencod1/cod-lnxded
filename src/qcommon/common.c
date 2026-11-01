#include "qcommon.h"

#include <setjmp.h>

int com_weaponInfoBlockPtr;
int com_weaponInfoBlockOwner;
int dobj_defaultTracePartRemapHandle;
#include <time.h>

#define MAX_NUM_ARGVS       50
#define MAX_CONSOLE_LINES   32
#define MAX_PUSHED_EVENTS   256
#define MAXPRINTMSG         4096

int com_argc;
char    *com_argv[MAX_NUM_ARGVS + 1];
FILE *debuglogfile;

cvar_t  *com_developer;
cvar_t  *com_developer_script;
cvar_t  *com_dedicated;
cvar_t  *com_speeds;
cvar_t  *com_timescale;
cvar_t  *com_fixedtime;
cvar_t  *com_viewlog;
cvar_t  *com_maxfps;
cvar_t  *com_logfile;
cvar_t  *com_statmon;
cvar_t  *com_journal;
cvar_t  *com_sv_running;
cvar_t  *com_cl_running;
cvar_t  *com_introplayed;
cvar_t  *com_animCheck;
cvar_t  *com_version;
cvar_t  *com_shortversion;
cvar_t  *com_recommendedSet;
cvar_t  *sv_paused;
cvar_t  *cl_paused;
cvar_t  *cl_notebook;
cvar_t  *com_hunkused;      // Ridah

int com_frameTime;
int com_frameNumber;
int com_lastFrameTime;
int com_lastStatmonTime;
qboolean com_errorEntered;
qboolean com_fullyInitialized;
qboolean com_animCheckCached;
char com_errorMessage[MAXPRINTMSG];

int com_skelTimeStamp;
int com_skelInvalidated;
int com_skelInvalidated2;

/* com_speeds times */
int time_game;
int time_frontend;
int time_backend;

fileHandle_t com_journalFile;
fileHandle_t com_journalDataFile;

#ifdef DEDICATED
const char *com_quitReason;
#endif

static jmp_buf abortframe;
static int com_errorCode;
extern int scr_updatingScreen;

/* Com_SafeMode/Com_ForceSafeMode state. */
int com_safemode;
int com_hunkMeminfoRunningTotal;

extern void Scr_Abort( void );
extern void Hunk_ClearTempMemory( void );
extern int Hunk_ClearTempMemoryHigh( void );
#ifndef DEDICATED
extern void MSS_ErrorCleanup( void );
#endif
#include "../client_mp/cl_refapi.h"

static char     *com_consoleLines[MAX_CONSOLE_LINES];
static int com_numConsoleLines;

static sysEvent_t com_pushedEvents[MAX_PUSHED_EVENTS];
static int com_pushedEventsHead;
static int com_pushedEventsTail;
static qboolean com_eventOverflowWarned;

static char     *rd_buffer;
static int rd_buffersize;
static void ( *rd_flush )( char *buffer );

static fileHandle_t logfile;
static qboolean opening_qconsole;

static int lastErrorTime;
static int errorCount;

static field_t  *completionField;
static const char *completionString;
static char shortestMatch[MAX_TOKEN_CHARS];
static int matchCount;

void Com_BeginRedirect( char *buffer, int buffersize, void ( *flush )( char * ) ) {
	if ( !buffer || !buffersize || !flush ) {
		return;
	}
	rd_buffer = buffer;
	rd_buffersize = buffersize;
	rd_flush = flush;

	*rd_buffer = 0;
}

void Com_EndRedirect( void ) {
	if ( rd_flush ) {
		rd_flush( rd_buffer );
	}

	rd_buffer = NULL;
	rd_buffersize = 0;
	rd_flush = NULL;
}

void Com_PrintMessage( int channel, const char *msg ) {
	Cod1_HangWatchdogNote( msg );

	if ( rd_buffer ) {
		if ( channel != 4 ) {
			if ( ( strlen( msg ) + strlen( rd_buffer ) ) > ( rd_buffersize - 1 ) ) {
				rd_flush( rd_buffer );
				*rd_buffer = 0;
			}
			Q_strcat( rd_buffer, rd_buffersize, msg );
		}
		return;
	}

	if ( channel != 4 ) {
		if ( com_dedicated && !com_dedicated->integer ) {
			CL_ConsolePrint( channel, msg, 0, 0 );
		}
		Conbuf_AppendText( msg );
	}

	if ( com_logfile && com_logfile->integer ) {
		if ( !logfile && FS_Initialized() && !opening_qconsole ) {
			struct tm *newtime;
			time_t aclock;

			opening_qconsole = qtrue;

			time( &aclock );
			newtime = localtime( &aclock );

			logfile = FS_FOpenTextFileWrite( "console_mp.log" );
			Com_Printf( "logfile opened on %s\n", asctime( newtime ) );
			if ( com_logfile->integer > 1 ) {
				FS_ForceFlush( logfile );
			}

			opening_qconsole = qfalse;
		}
		if ( logfile && FS_Initialized() ) {
			FS_Write( msg, strlen( msg ), logfile );
		}
	}
}

void QDECL Com_Printf( const char *fmt, ... ) {
	va_list argptr;
	char msg[MAXPRINTMSG];

	va_start( argptr, fmt );
	_vsnprintf( msg, MAXPRINTMSG, fmt, argptr );
	va_end( argptr );
	msg[MAXPRINTMSG - 1] = 0;

	Com_PrintMessage( 0, msg );
}

void QDECL Com_DPrintf( const char *fmt, ... ) {
	va_list argptr;
	char msg[MAXPRINTMSG];

	if ( !com_developer || !com_developer->integer ) {
		return;
	}

	va_start( argptr, fmt );
	_vsnprintf( msg, MAXPRINTMSG, fmt, argptr );
	va_end( argptr );
	msg[MAXPRINTMSG - 1] = 0;

	Com_Printf( "%s", msg );
}

void Com_Shutdown( const char *finalmsg ) {
	CL_Disconnect( qtrue );
	CL_ShutdownCGame();
	CL_ShutdownUI();

	if ( re_ShutdownPtr ) {
		re_ShutdownPtr( 0 );
	}

	cls_loadingPlaque = 0;
	cls_rendererStarted = 0;

	SV_Shutdown( finalmsg );
	CL_ShutdownCGame();
	CL_ShutdownUI();
	SV_ShutdownGameProgs();
	CIN_CloseAllVideos();

	Hunk_ClearToStart();
	VM_Clear();
	CL_StartHunkUsers();
}

void Com_ErrorCleanup( void ) {
	if ( com_errorCode == ERR_SERVERDISCONNECT ) {
		Com_Shutdown( "EXE_DISCONNECTEDFROMOWNLISTENSERVER" );
		com_errorEntered = qfalse;
	} else if ( com_errorCode == ERR_AUTOUPDATE ) {
		Com_Shutdown( "EXE_ENDOFGAME" );
		com_errorEntered = qfalse;
	} else if ( com_errorCode == ERR_DROP || com_errorCode == ERR_DISCONNECT ) {
		Com_Printf( "********************\nERROR: %s\n********************\n", com_errorMessage );
		if ( com_errorCode == ERR_DROP && ( !com_dedicated || !com_dedicated->integer ) ) {
			CL_ConsoleFixPosition();
		}
		Com_Shutdown( com_errorMessage );
		com_errorEntered = qfalse;
		if ( com_errorCode == ERR_DROP && Cvar_Get( "r_vc_compile", "0", 0 )->integer == 2 ) {
			Com_Quit_f();
		}
	} else if ( com_errorCode == ERR_NEED_CD ) {
		Com_Shutdown( "EXE_SERVERDIDNTHAVECD" );
		if ( com_cl_running && com_cl_running->integer ) {
			com_errorEntered = qfalse;
			cls_cddialog = 1;
		} else {
			Com_Printf( "Server didn't have CD\n" );
		}
	}
	Com_Restart();
}

void Com_CleanupSkeletons( void ) {
	com_skelTimeStamp++;
	if ( !com_skelTimeStamp ) {
		com_skelTimeStamp = 1;
	}
	com_skelInvalidated = 0;
	com_skelInvalidated2 = 0;
}

void Com_SetErrorMessage( const char *errorMessage ) {
	char *localized;

	Cvar_Get( "com_errorMessage", "", CVAR_ROM );

	if ( !errorMessage || !errorMessage[0] ) {
		Cvar_Set2( "com_errorMessage", "", qtrue );
		return;
	}

	localized = SEH_LocalizeTextMessage( errorMessage, "error message", 1 );
	if ( localized ) {
		Cvar_Set2( "com_errorMessage", localized, qtrue );
		Q_strncpyz( com_errorMessage, localized, sizeof( com_errorMessage ) );
	} else {
		Cvar_Set2( "com_errorMessage", errorMessage, qtrue );
	}
}

void QDECL Com_Error( int code, const char *fmt, ... ) {
	va_list argptr;
	static int lastErrorTimeLocal;
	int currentTime;
	char errorMessageCopy[MAXPRINTMSG];

	if ( com_errorEntered ) {
		Sys_Error( "recursive error after: %s", com_errorMessage );
	}

	va_start( argptr, fmt );
	vsprintf( com_errorMessage, fmt, argptr );
	va_end( argptr );

	strcpy( errorMessageCopy, com_errorMessage );

	if ( code == 6 || code == 7 ) {
		code = ERR_DROP;
	}
	com_errorEntered = qtrue;

	if ( code == ERR_DISCONNECT || code == ERR_NEED_CD || code == ERR_AUTOUPDATE ) {
		char *localized;
		if ( com_errorMessage[0] ) {
			localized = SEH_LocalizeTextMessage( com_errorMessage, "error message", 1 );
			if ( localized ) {
				Q_strncpyz( com_errorMessage, localized, sizeof( com_errorMessage ) );
			}
		}
	} else {
		if ( uivm ) {
			VM_Call( uivm, UI_SET_ACTIVE_MENU, 0 );
		}
		Com_SetErrorMessage( com_errorMessage );
	}

	Hunk_ClearTempMemory();
	Hunk_ClearTempMemoryHigh();
	if ( code != ERR_DISCONNECT ) {
		Scr_Abort();
	}
#ifndef DEDICATED
	MSS_ErrorCleanup();
#endif
	Com_CleanupSkeletons();
	Com_ResetParseSessions();
#ifndef DEDICATED
	if ( re_ResetImageAllocations ) {
		re_ResetImageAllocations();
	}
#endif
	FS_ResetFiles();

	if ( code == ERR_DROP ) {
		Cbuf_Init();
	}

	if ( com_weaponInfoBlockOwner == 1 || com_weaponInfoBlockOwner == 2 ) {
		com_weaponInfoBlockPtr = 0;
		com_weaponInfoBlockOwner = 0;
	}

	FS_PureServerSetLoadedPaks( "", "" );

	currentTime = Sys_Milliseconds();
	if ( currentTime - lastErrorTime < 100 ) {
		if ( ++errorCount > 3 ) {
			code = ERR_FATAL;
		}
	} else {
		errorCount = 0;
	}
	lastErrorTime = currentTime;

	if ( code == ERR_SERVERDISCONNECT || code == ERR_AUTOUPDATE || code == ERR_DROP
		 || code == ERR_DISCONNECT || code == ERR_NEED_CD ) {
		scr_updatingScreen = qfalse;
		com_errorCode = code;
		longjmp( abortframe, -1 );
	}

	CL_Shutdown();
	SV_Shutdown( va( "EXE_SERVER_FATAL_CRASHED\x15 \x14%s", errorMessageCopy ) );
	Hunk_ClearToStart();
	Com_Close();
	Sys_Error( "%s", com_errorMessage );
}

extern void Sys_Quit( void );

void Com_Quit_f( void ) {
#ifdef DEDICATED
	Com_Printf( "----- Com_Quit_f (%s) -----\n",
				com_quitReason ? com_quitReason : "quit command" );
	com_quitReason = NULL;
#endif

	if ( !com_errorEntered ) {
		Hunk_ClearTempMemory();
		Hunk_ClearTempMemoryHigh();
		Com_CleanupSkeletons();
		Sys_DestroySplashWindow();
		CL_Shutdown();
		SV_Shutdown( "EXE_SERVERQUIT" );
		Hunk_ClearToStart();
		Com_Close();
		FS_Shutdown( qtrue );
		FS_ShutdownServerPakNames();
		FS_ShutdownServerReferencedPaks();
	}

	Sys_Quit();
}

void Com_ParseCommandLine( char *commandLine ) {
	com_consoleLines[0] = commandLine;
	com_numConsoleLines = 1;

	while ( *commandLine ) {
		if ( *commandLine == '+' || *commandLine == '\n' ) {
			if ( com_numConsoleLines == MAX_CONSOLE_LINES ) {
				return;
			}
			com_consoleLines[com_numConsoleLines] = commandLine + 1;
			com_numConsoleLines++;
			*commandLine = 0;
		}
		commandLine++;
	}
}

qboolean Com_SafeMode( void ) {
	int i;

	for ( i = 0 ; i < com_numConsoleLines ; i++ ) {
		Cmd_TokenizeString( com_consoleLines[i] );
		if ( !Q_stricmp( Cmd_Argv( 0 ), "safe" )
			 || !Q_stricmp( Cmd_Argv( 0 ), "cvar_restart" ) ) {
			com_consoleLines[i][0] = 0;
			return qtrue;
		}
	}
	return com_safemode;
}

void Com_ForceSafeMode( void ) {
	com_safemode = 1;
}

void Com_StartupVariable( const char *match ) {
	int i;
	char    *s;
	cvar_t  *cv;

	for ( i = 0 ; i < com_numConsoleLines ; i++ ) {
		Cmd_TokenizeString( com_consoleLines[i] );
		if ( strcmp( Cmd_Argv( 0 ), "set" ) ) {
			continue;
		}

		s = Cmd_Argv( 1 );
		if ( !match || !strcmp( s, match ) ) {
			Cvar_Set2( s, Cmd_Argv( 2 ), qtrue );
			cv = Cvar_Get( s, "", 0 );
			cv->flags |= CVAR_USER_CREATED;
		}
	}
}

qboolean Com_AddStartupCommands( void ) {
	int i;
	qboolean added;

	added = qfalse;
	for ( i = 0 ; i < com_numConsoleLines ; i++ ) {
		if ( !com_consoleLines[i] || !com_consoleLines[i][0] ) {
			continue;
		}
		if ( Q_stricmpn( com_consoleLines[i], "set", 3 ) ) {
			added = qtrue;
		}
		Cbuf_AddText( com_consoleLines[i] );
		Cbuf_AddText( "\n" );
	}
	return added;
}

void Info_Print( const char *s ) {
	char key[512];
	char value[512];
	char    *o;
	int l;

	if ( *s == '\\' ) {
		s++;
	}
	while ( *s )
	{
		o = key;
		while ( *s && *s != '\\' )
			*o++ = *s++;

		l = o - key;
		if ( l < 20 ) {
			memset( o, ' ', 20 - l );
			key[20] = 0;
		} else {
			*o = 0;
		}
		Com_Printf( "%s", key );

		if ( !*s ) {
			Com_Printf( "MISSING VALUE\n" );
			return;
		}

		o = value;
		s++;
		while ( *s && *s != '\\' )
			*o++ = *s++;
		*o = 0;

		if ( *s ) {
			s++;
		}
		Com_Printf( "%s\n", value );
	}
}

void Com_InitJournaling( void ) {
	Com_StartupVariable( "journal" );
	com_journal = Cvar_Get( "journal", "0", CVAR_INIT );
	if ( !com_journal->integer ) {
		return;
	}

	if ( com_journal->integer == 1 ) {
		Com_Printf( "Journaling events\n" );
		com_journalDataFile = FS_FOpenFileWrite( "journal.dat" );
		com_journalFile = FS_FOpenFileWrite( "journaldata.dat" );
	} else if ( com_journal->integer == 2 ) {
		Com_Printf( "Replaying journaled events\n" );
		FS_FOpenFileRead( "journal.dat", &com_journalDataFile, qtrue );
		FS_FOpenFileRead( "journaldata.dat", &com_journalFile, qtrue );
	}

	if ( !com_journalDataFile || !com_journalFile ) {
		Cvar_Set2( "com_journal", "0", qtrue );
		com_journalDataFile = 0;
		com_journalFile = 0;
		Com_Printf( "Couldn't open journal files\n" );
	}
}

sysEvent_t Com_GetRealEvent( void ) {
	int r;
	sysEvent_t ev;

	if ( com_journal->integer == 2 ) {
		r = FS_Read( &ev, sizeof( ev ), com_journalDataFile );
		if ( r != sizeof( ev ) ) {
			Com_Error( ERR_FATAL, "EXE_ERR_JOURNAL_FILE_READ" );
		}
		if ( ev.evPtrLength ) {
			ev.evPtr = Z_MallocInternal( ev.evPtrLength );
			r = FS_Read( ev.evPtr, ev.evPtrLength, com_journalDataFile );
			if ( r != ev.evPtrLength ) {
				Com_Error( ERR_FATAL, "EXE_ERR_JOURNAL_FILE_READ" );
			}
		}
	} else {
		ev = Sys_GetEvent();

		if ( com_journal->integer == 1 ) {
			r = FS_Write( &ev, sizeof( ev ), com_journalDataFile );
			if ( r != sizeof( ev ) ) {
				Com_Error( ERR_FATAL, "EXE_ERR_JOURNAL_FILE_WRITE" );
			}
			if ( ev.evPtrLength ) {
				r = FS_Write( ev.evPtr, ev.evPtrLength, com_journalDataFile );
				if ( r != ev.evPtrLength ) {
					Com_Error( ERR_FATAL, "EXE_ERR_JOURNAL_FILE_WRITE" );
				}
			}
		}
	}

	return ev;
}

void Com_InitPushEvent( void ) {
	memset( com_pushedEvents, 0, sizeof( com_pushedEvents ) );
	com_pushedEventsHead = 0;
	com_pushedEventsTail = 0;
}

void Com_PushEvent( sysEvent_t *event ) {
	sysEvent_t  *ev;

	ev = &com_pushedEvents[com_pushedEventsHead & ( MAX_PUSHED_EVENTS - 1 )];

	if ( com_pushedEventsHead - com_pushedEventsTail >= MAX_PUSHED_EVENTS ) {
		if ( !com_eventOverflowWarned ) {
			com_eventOverflowWarned = qtrue;
			Com_Printf( "WARNING: Com_PushEvent overflow\n" );
		}
		if ( ev->evPtr ) {
			free( ev->evPtr );
		}
		com_pushedEventsTail++;
	} else {
		com_eventOverflowWarned = qfalse;
	}

	*ev = *event;
	com_pushedEventsHead++;
}

sysEvent_t Com_GetEvent( void ) {
	if ( com_pushedEventsHead > com_pushedEventsTail ) {
		com_pushedEventsTail++;
		return com_pushedEvents[( com_pushedEventsTail - 1 ) & ( MAX_PUSHED_EVENTS - 1 )];
	}
	return Com_GetRealEvent();
}

void Com_RunAndTimeServerPacket( netadr_t *evFrom, msg_t *buf ) {
	int t1, t2, msec;

	t1 = 0;
	if ( com_speeds->integer ) {
		t1 = Sys_Milliseconds();
	}

	SV_PacketEvent( *evFrom, buf );

	if ( com_speeds->integer ) {
		t2 = Sys_Milliseconds();
		msec = t2 - t1;
		if ( com_speeds->integer == 3 ) {
			Com_Printf( "SV_PacketEvent time: %i\n", msec );
		}
	}
}

int Com_EventLoop( void ) {
	sysEvent_t ev;
	netadr_t evFrom;
	byte bufData[MAX_MSGLEN];
	msg_t buf;

	MSG_Init( &buf, bufData, sizeof( bufData ) );

	while ( 1 ) {
		ev = Com_GetEvent();

		if ( ev.evType == SE_NONE ) {
			while ( NET_GetLoopPacket( NS_CLIENT, &evFrom, &buf ) ) {
				CL_PacketEvent( evFrom, &buf );
			}
			while ( NET_GetLoopPacket( NS_SERVER, &evFrom, &buf ) ) {
				if ( com_sv_running->integer ) {
					Com_RunAndTimeServerPacket( &evFrom, &buf );
				}
			}
			return ev.evTime;
		}

		switch ( ev.evType ) {
		default:
			Com_Error( ERR_FATAL, "\x15" "Com_EventLoop: bad event type %i", ev.evType );
			break;
		case SE_NONE:
			break;
		case SE_KEY:
			CL_KeyEvent( ev.evValue, ev.evValue2, ev.evTime );
			break;
		case SE_CHAR:
			CL_CharEvent( ev.evValue );
			break;
		case SE_MOUSE:
			CL_MouseEvent( ev.evValue, ev.evValue2, ev.evTime );
			break;
		case SE_JOYSTICK_AXIS:
			CL_JoystickEvent( ev.evValue, ev.evValue2, ev.evTime );
			break;
		case SE_CONSOLE:
			Cbuf_AddText( (char *)ev.evPtr );
			free( ev.evPtr );
			Cbuf_AddText( "\n" );
			break;
		case SE_PACKET:
			evFrom = *(netadr_t *)ev.evPtr;
			buf.cursize = ev.evPtrLength - sizeof( evFrom );
			if ( (unsigned int)buf.cursize > (unsigned int)buf.maxsize ) {
				free( ev.evPtr );
				Com_Printf( "Com_EventLoop: oversize packet\n" );
				continue;
			}
			memcpy( buf.data, (byte *)( (netadr_t *)ev.evPtr + 1 ), buf.cursize );
			free( ev.evPtr );
			if ( com_sv_running->integer ) {
				Com_RunAndTimeServerPacket( &evFrom, &buf );
			} else {
				CL_PacketEvent( evFrom, &buf );
			}
			break;
		}
	}
}

int Com_Milliseconds( void ) {
	sysEvent_t ev;

	do {
		ev = Com_GetRealEvent();
		if ( ev.evType != SE_NONE ) {
			Com_PushEvent( &ev );
		}
	} while ( ev.evType != SE_NONE );

	return ev.evTime;
}

void Com_Error_f( void ) {
	if ( Cmd_Argc() > 1 ) {
		Com_Error( ERR_DROP, "\x15" "Testing drop error" );
	} else {
		Com_Error( ERR_FATAL, "\x15" "Testing fatal error" );
	}
}

void Com_Freeze_f( void ) {
	float s;
	int start, now;

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "freeze <seconds>\n" );
		return;
	}
	s = atof( Cmd_Argv( 1 ) );

	start = Com_Milliseconds();

	while ( 1 ) {
		now = Com_Milliseconds();
		if ( ( now - start ) * 0.001 > s ) {
			break;
		}
	}
}

void Com_Crash_f( void ) {
	*(int *)0 = 0x12345678;
}

char cl_cdkey[34] = "                " "                ";
char cl_cdkeychecksum[10] = "    ";

void Com_ReadCDKey( const char *filename ) {
	fileHandle_t f;
	char buffer[33];
	char fbuffer[MAX_OSPATH];
	char checksum[9];

	sprintf( fbuffer, "%s/%s", filename, "codkey" );

	FS_SV_FOpenFileRead( fbuffer, &f );
	if ( !f ) {
		Q_strncpyz( cl_cdkey, "                ", 17 );
		Q_strncpyz( cl_cdkeychecksum, "    ", 5 );
		return;
	}

	Com_Memset( buffer, 0, sizeof( buffer ) );
	Com_Memset( checksum, 0, sizeof( checksum ) );

	FS_Read( buffer, 16, f );
	FS_Read( checksum, 4, f );
	FS_FCloseFile( f );

	if ( CL_CDKeyValidate( buffer, checksum ) ) {
		Q_strncpyz( cl_cdkey, buffer, 17 );
		Q_strncpyz( cl_cdkeychecksum, checksum, 5 );
	} else {
		Q_strncpyz( cl_cdkey, "                ", 17 );
		Q_strncpyz( cl_cdkeychecksum, "    ", 5 );
	}
}

void Com_AppendCDKey( const char *filename ) {
	fileHandle_t f;
	char buffer[33];
	char fbuffer[MAX_OSPATH];
	char checksum[9];

	sprintf( fbuffer, "%s/%s", filename, "codkey" );

	FS_SV_FOpenFileRead( fbuffer, &f );
	if ( !f ) {
		Q_strncpyz( &cl_cdkey[16], "                ", 17 );
		Q_strncpyz( &cl_cdkeychecksum[4], "    ", 5 );
		return;
	}

	Com_Memset( buffer, 0, sizeof( buffer ) );

	FS_Read( buffer, 16, f );
	FS_Read( checksum, 4, f );
	FS_FCloseFile( f );

	if ( CL_CDKeyValidate( buffer, checksum ) ) {
		strcat( &cl_cdkey[16], buffer );
		strcat( &cl_cdkeychecksum[4], checksum );
	} else {
		Q_strncpyz( &cl_cdkey[16], "                ", 17 );
		Q_strncpyz( &cl_cdkeychecksum[4], "    ", 5 );
	}
}

void Com_WriteCDKey( const char *filename, const char *cdkey, const char *checksum ) {
	fileHandle_t f;
	char fbuffer[MAX_OSPATH];
	char key[17];
	char chk[5];
	char *s;

	sprintf( fbuffer, "%s/%s", filename, "codkey" );

	Q_strncpyz( key, cdkey, 17 );
	Q_strncpyz( chk, checksum, 5 );

	for ( s = key ; *s ; s++ ) {
		*s = toupper( *s );
	}
	for ( s = chk ; *s ; s++ ) {
		*s = toupper( *s );
	}

	if ( !CL_CDKeyValidate( key, chk ) ) {
		return;
	}

	f = FS_SV_FOpenFileWrite( fbuffer );
	if ( !f ) {
		Com_Printf( "Couldn't write %s.\n", filename );
		return;
	}

	FS_Write( key, 16, f );
	FS_Write( chk, 4, f );

	FS_Printf( f, "\r\n// generated by CoD, do not modify\r\n" );
	FS_Printf( f, "// Do not give this file to ANYONE.\r\n" );
	FS_Printf( f, "// Infinity Ward and Activision will NOT ask you to send this file to them.\r\n" );

	FS_FCloseFile( f );
}

int Com_ConfigureChecksum( const char *data, int len ) {
	int checksum;
	int i;

	checksum = 0;
	for ( i = 0 ; i < len ; i++ ) {
		checksum = data[i] + 31337 * checksum;
	}
	return ( checksum & 0x0FFFFFFF ) + 1;
}

qboolean Com_ConfigureFileChanged( void ) {
	void *buffer;
	int len;
	int checksum;

	len = FS_ReadFile( "configure_mp.csv", &buffer );
	if ( len < 0 ) {
		Com_Error( ERR_FATAL, "EXE_ERR_NOT_FOUND\x15" "configure_mp.csv" );
	}

	checksum = Com_ConfigureChecksum( (const char *)buffer, len );
	FS_FreeFile( buffer );

	return Sys_ConfigureChecksumChanged( checksum );
}

void Com_SetCSV( qboolean enabled );
char *Com_ParseOnLine( char **data_p );

void Com_SetRecommended( int restart ) {
	void        *buffer;
	char        *data;
	char        *tok;
	char        *p;
	int len, checksum;
	char cvarNames[256][128];
	char cvarValues[256][256];
	int numCvars;
	int i;
	int c;
	sysInfo_t info;
	sysInfo_t best;
	sysInfo_t row;
	qboolean rowIsNewBest;
	cvar_t *var;

	Com_Printf( "========= autoconfigure\n" );

	Sys_GetInfo( &info );
	info.cpuMHz = sys_info.cpuMHz * 1.02;
	if ( info.sysMB < 128 ) {
		info.sysMB = 128;
	} else {
		info.sysMB += 8;
	}
	if ( info.vidMB < 32 ) {
		info.vidMB = 32;
	}

	len = FS_ReadFile( "configure_mp.csv", &buffer );
	if ( len < 0 ) {
		Com_Error( ERR_FATAL, "EXE_ERR_NOT_FOUND\x15" "configure_mp.csv" );
	}
	data = buffer;

	Com_BeginParseSession( "configure_mp.csv" );
	Com_SetCSV( qtrue );

	numCvars = 0;
	best.cpuMHz = -1.0;
	best.sysMB = 0;
	best.vidMB = 0;

	/* the header is the first row that is not a comment (the shipped
	 * configure_mp.csv opens with comment lines); every later row is data */
	while ( 1 ) {
		tok = Com_Parse( &data );
		if ( !data ) {
			break;
		}
		if ( tok[0] && tok[0] != '#' ) {
			if ( !numCvars ) {
				if ( _stricmp( tok, "cpu mhz" ) ) {
					Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: \"cpu mhz\" should be the first column\n" );
				}
				if ( parseInfo->ungetReady ) {
					parseInfo->ungetReady = qfalse;
					if ( !parseInfo->spaceDelimited ) {
						tok = parseInfo->token;
						goto gotSysMb;
					}
					data = parseInfo->ungetTokenSave;
					parseInfo->currentLine = parseInfo->ungetLineSave;
				}
				tok = Com_ParseExt( &data, qfalse );
gotSysMb:
				if ( _stricmp( tok, "sys mb" ) ) {
					Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: \"sys mb\" should be the second column\n" );
				}
				if ( parseInfo->ungetReady ) {
					parseInfo->ungetReady = qfalse;
					if ( !parseInfo->spaceDelimited ) {
						tok = parseInfo->token;
						goto gotVidMb;
					}
					data = parseInfo->ungetTokenSave;
					parseInfo->currentLine = parseInfo->ungetLineSave;
				}
				tok = Com_ParseExt( &data, qfalse );
gotVidMb:
				if ( _stricmp( tok, "vid mb" ) ) {
					Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: \"vid mb\" should be the third column\n" );
				}
				while ( 1 ) {
					tok = Com_ParseOnLine( &data );
					if ( !data ) {
						Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: unexpected end-of-file" );
					}
					if ( !tok[0] ) {
						break;
					}
					if ( strlen( tok ) > 127 ) {
						Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: cvar name \"%s\" longer than %i\n", tok, 127 );
					}
					if ( numCvars >= sizeof( cvarNames ) / sizeof( cvarNames[0] ) ) {
						Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: more than %i cvars\n", 256 );
					}
					strcpy( cvarNames[numCvars++], tok );
				}
			} else {
				row.cpuMHz = atof( tok );
				if ( row.cpuMHz < 0.0 ) {
					Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: cpu mhz %g not allowed to be less than 0\n", row.cpuMHz );
				}
				if ( parseInfo->ungetReady ) {
					parseInfo->ungetReady = qfalse;
					if ( !parseInfo->spaceDelimited ) {
						tok = parseInfo->token;
						goto gotRowSysMb;
					}
					data = parseInfo->ungetTokenSave;
					parseInfo->currentLine = parseInfo->ungetLineSave;
				}
				tok = Com_ParseExt( &data, qfalse );
gotRowSysMb:
				row.sysMB = atoi( tok );
				if ( row.sysMB < 128 ) {
					Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: sys mb %i not allowed to be less than 128\n", row.sysMB );
				}
				if ( parseInfo->ungetReady ) {
					parseInfo->ungetReady = qfalse;
					if ( !parseInfo->spaceDelimited ) {
						tok = parseInfo->token;
						goto gotRowVidMb;
					}
					data = parseInfo->ungetTokenSave;
					parseInfo->currentLine = parseInfo->ungetLineSave;
				}
				tok = Com_ParseExt( &data, qfalse );
gotRowVidMb:
				row.vidMB = atoi( tok );
				if ( row.vidMB < 32 ) {
					Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: vid mb %i not allowed to be less than 32\n", row.vidMB );
				}

				rowIsNewBest = qfalse;
				if ( info.cpuMHz >= row.cpuMHz && info.sysMB >= row.sysMB && info.vidMB >= row.vidMB
					 && ( best.cpuMHz < info.cpuMHz
					   || ( best.cpuMHz == info.cpuMHz
						 && ( best.vidMB < info.vidMB
						   || ( best.vidMB == info.vidMB && best.sysMB < info.sysMB ) ) ) ) ) {
					rowIsNewBest = qtrue;
					best = row;
				}

				for ( i = 0 ; i < numCvars ; i++ ) {
					tok = Com_ParseOnLine( &data );
					if ( !data ) {
						Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: unexpected end-of-file" );
					}
					if ( !tok[0] ) {
						Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: missing entry for cvar '%s' in row %lg %i %i\n",
								   cvarNames[i], row.cpuMHz, row.sysMB, row.vidMB );
					}
					if ( strlen( tok ) > 255 ) {
						Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: entry '%s' for cvar '%s' in row %lg %i %i is longer than %i\n",
								   tok, cvarNames[i], row.cpuMHz, row.sysMB, row.vidMB, 255 );
					}
					if ( rowIsNewBest ) {
						strcpy( cvarValues[i], tok );
					}
				}

				tok = Com_ParseOnLine( &data );
				if ( tok[0] ) {
					Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: extra cvar value column(s) in row %lg %i %i\n",
							   row.cpuMHz, row.sysMB, row.vidMB );
				}
			}
		} else {
			Com_SkipRestOfLine( &data );
		}
	}

	Com_EndParseSession();

	checksum = Com_ConfigureChecksum( (const char *) buffer, len );

	FS_FreeFile( buffer );

	if ( best.cpuMHz >= 0.0 && best.sysMB && best.vidMB ) {
		Com_Printf( "configure_mp.csv: using configuration %.0f cpu MHz %i sys MB %i vid MB\n",
					best.cpuMHz, best.sysMB, best.vidMB );

		Cbuf_AddText( "exec configure_mp.cfg" );
		Cbuf_Execute();

		for ( i = 0 ; i < numCvars ; i++ ) {
			Cvar_Set2( cvarNames[i], cvarValues[i], qtrue );
			var = Cvar_FindVar( cvarNames[i] );
			var->flags |= CVAR_ARCHIVE;
		}

		Sys_SetConfigCvars( checksum );

		if ( restart ) {
			Cbuf_ExecuteText( EXEC_APPEND, "snd_restart\n" );
		}
	} else {
		Com_Error( ERR_FATAL, "\x15" "configure_mp.csv: \x14" "EXE_ERR_COULDNT_CONFIGURE" "\x15" " %.0f cpu MHz %i sys MB %i vid MB\n",
				   sys_info.cpuMHz, sys_info.sysMB, sys_info.vidMB );
	}
}

extern unsigned short SL_GetStringOfLen( const char *text, unsigned char user,
                                         unsigned int size, int type );

void Com_Init( char *commandLine ) {
	char    *s;

	Com_Printf( "%s %s build %s %s\n", "COD MP", "1.1", "win-x86", "Oct  8 2003" );

	if ( setjmp( abortframe ) ) {
		Com_ErrorCleanup();
		Sys_Error( "Error during initialization" );
	}

	Com_InitPushEvent();

	cvar_cheats = Cvar_Get( "sv_cheats", "0", CVAR_ROM | CVAR_SYSTEMINFO );
	Cvar_AddCommands();

	Com_ParseCommandLine( commandLine );

	Swap_Init();
	Cbuf_Init();

	Cmd_Init();

	Com_StartupVariable( NULL );
	Com_StartupVariable( "developer" );

	Cmd_AddCommand( "bind", Key_Bind_f );
	Cmd_AddCommand( "unbind", Key_Unbind_f );
	Cmd_AddCommand( "unbindall", Key_UnbindAll_f );
	Cmd_AddCommand( "bindlist", Key_Bindlist_f );

	FS_InitFilesystem();

	Com_InitJournaling();

	Cbuf_AddText( "exec default_mp.cfg\n" );
	Cbuf_AddText( "exec language.cfg\n" );
	Cbuf_AddText( "exec config_mp.cfg\n" );
	Cbuf_AddText( "exec autoexec_mp.cfg\n" );

	if ( Com_SafeMode() ) {
		Cbuf_AddText( "exec safemode_mp.cfg\n" );
	}

	Cbuf_Execute();

	com_recommendedSet = Cvar_Get( "com_recommendedSet", "0", CVAR_ARCHIVE );
	if ( !com_recommendedSet->integer || Com_ConfigureFileChanged() ) {
		Com_SetRecommended( 0 );
		Cvar_Set2( "com_recommendedSet", "1", qtrue );
	}
	if ( Sys_ShouldReconfigure() ) {
		Com_SetRecommended( 0 );
	}

	Com_StartupVariable( NULL );

	SEH_UpdateLanguageInfo();

#ifdef DEDICATED
	com_dedicated = Cvar_Get( "dedicated", "1", CVAR_ROM );
#else
	com_dedicated = Cvar_Get( "dedicated", "0", CVAR_LATCH );
#endif
	if ( com_dedicated->integer ) {
		Sys_HideSplashWindow();
		Sys_ShowConsole( 1, qtrue );
		Sys_DeleteInstanceMarker();
	}

	Com_InitHunkMemory();

	cvar_modifiedFlags &= ~CVAR_ARCHIVE;

	com_maxfps = Cvar_Get( "com_maxfps", "85", CVAR_ARCHIVE );
	com_developer = Cvar_Get( "developer", "0", CVAR_TEMP );
	com_developer_script = Cvar_Get( "developer_script", "0", CVAR_TEMP );
	com_logfile = Cvar_Get( "logfile", "0", 0 );
	com_statmon = Cvar_Get( "com_statmon", "0", 0 );
	com_timescale = Cvar_Get( "timescale", "1", CVAR_CHEAT | CVAR_SYSTEMINFO );
	com_fixedtime = Cvar_Get( "fixedtime", "0", CVAR_CHEAT );
	com_viewlog = Cvar_Get( "viewlog", "0", CVAR_CHEAT );
	com_speeds = Cvar_Get( "com_speeds", "0", 0 );

	sv_paused = Cvar_Get( "sv_paused", "0", CVAR_ROM );
	cl_paused = Cvar_Get( "cl_paused", "0", CVAR_ROM );
	com_sv_running = Cvar_Get( "sv_running", "0", CVAR_ROM );
	com_cl_running = Cvar_Get( "cl_running", "0", CVAR_ROM );
	com_introplayed = Cvar_Get( "com_introplayed", "0", CVAR_ARCHIVE );
	com_animCheck = Cvar_Get( "com_animCheck", "0", 0 );

	com_hunkMeminfoRunningTotal = 0;

	if ( com_dedicated->integer && !com_viewlog->integer ) {
		Cvar_Set2( "viewlog", "1", qtrue );
	}

	if ( com_developer && com_developer->integer ) {
		Cmd_AddCommand( "error", Com_Error_f );
		Cmd_AddCommand( "crash", Com_Crash_f );
		Cmd_AddCommand( "freeze", Com_Freeze_f );
	}
	Cmd_AddCommand( "quit", Com_Quit_f );
	Cmd_AddCommand( "writeconfig", Com_WriteConfig_f );
	Cmd_AddCommand( "writedefaults", Com_WriteDefaults_f );

	s = va( "%s %s build %s %s", "COD MP", "1.1", getBuildNumber(), "win-x86" );
	com_version = Cvar_Get( "version", s, CVAR_ROM );
	com_shortversion = Cvar_Get( "shortversion", "1.1", CVAR_ROM | CVAR_SERVERINFO );

	Sys_Init();

	Netchan_Init( Com_Milliseconds() & 0xffff );

	Scr_Init( com_developer->integer, com_developer_script->integer );

	{
		extern int XAnimInit( void );
		int  emptyString[5];

		XAnimInit();
		Com_Memset( emptyString, 0, sizeof( emptyString ) );
		*(unsigned short *) &dobj_defaultTracePartRemapHandle =
			(unsigned short) SL_GetStringOfLen( (const char *)emptyString, 0, 17, 12 );
	}

	VM_Init();

	SV_Init();
	NET_Init();

	com_dedicated->modified = qfalse;
	if ( !com_dedicated->integer ) {
		CL_Init();
		Sys_ShowConsole( com_viewlog->integer, qfalse );
	}

	com_frameTime = Com_Milliseconds();

	Com_AddStartupCommands();

	Cvar_Set2( "r_uiFullScreen", "1", qtrue );

	CL_StartHunkUsers();

	if ( !com_dedicated->integer ) {
		Sys_ShowConsole( com_viewlog->integer, qfalse );
	}

	if ( !com_dedicated->integer && !com_introplayed->integer ) {
		Cvar_Set2( com_introplayed->name, "1", qtrue );
		Cbuf_AddText( "cinematic atvi.RoQ\n" );
		Cvar_Set2( "nextmap", "cinematic iw_logo.roq", qtrue );
	}

	Cvar_Set2( "com_statmon", "0", qtrue );

	com_fullyInitialized = qtrue;
	Com_Printf( "--- Common Initialization Complete ---\n" );
}

void Com_WriteConfigToFile( const char *filename ) {
	fileHandle_t f;

	f = FS_FOpenFileWrite( filename );
	if ( !f ) {
		Com_Printf( "Couldn't write %s.\n", filename );
		return;
	}

	FS_Printf( f, "// generated by Call of Duty, do not modify\n" );
	Key_WriteBindings( f );
	Cvar_WriteVariables( f );
	FS_FCloseFile( f );
}

void Com_WriteDefaultsToFile( const char *filename ) {
	fileHandle_t f;

	f = FS_FOpenFileWrite( filename );
	if ( !f ) {
		Com_Printf( "Couldn't write %s.\n", filename );
		return;
	}

	FS_Printf( f, "// generated by Call of Duty, do not modify\n" );
	Cvar_WriteDefaults( f );
	FS_FCloseFile( f );
}

void Com_WriteConfiguration( void ) {
	if ( !com_fullyInitialized ) {
		return;
	}

	if ( !( cvar_modifiedFlags & CVAR_ARCHIVE ) ) {
		return;
	}
	cvar_modifiedFlags &= ~CVAR_ARCHIVE;

	Com_WriteConfigToFile( "config_mp.cfg" );
}

void Com_WriteConfig_f( void ) {
	char filename[MAX_QPATH];

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "Usage: writeconfig <filename>\n" );
		return;
	}

	Q_strncpyz( filename, Cmd_Argv( 1 ), sizeof( filename ) );
	Com_DefaultExtension( filename, sizeof( filename ), ".cfg" );
	Com_Printf( "Writing %s.\n", filename );
	Com_WriteConfigToFile( filename );
}

void Com_WriteDefaults_f( void ) {
	char filename[MAX_QPATH];

	if ( Cmd_Argc() != 2 ) {
		Com_Printf( "Usage: writedefaults <filename>\n" );
		return;
	}

	Q_strncpyz( filename, Cmd_Argv( 1 ), sizeof( filename ) );
	Com_DefaultExtension( filename, sizeof( filename ), ".cfg" );
	Com_Printf( "Writing %s.\n", filename );
	Com_WriteDefaultsToFile( filename );
}

int Com_ModifyMsec( int msec ) {
	int clampTime;

	if ( com_fixedtime->integer ) {
		msec = com_fixedtime->integer;
	} else if ( com_timescale->value ) {
		msec *= com_timescale->value;
	}

	if ( msec < 1 && com_timescale->value ) {
		msec = 1;
	}

	if ( com_dedicated->integer ) {
		if ( msec > 500 && msec < 500000 ) {
			Com_Printf( "Hitch warning: %i msec frame time\n", msec );
		}
		clampTime = 5000;
	} else if ( !com_sv_running->integer ) {
		clampTime = 5000;
	} else {
		clampTime = 200;
	}

	if ( msec > clampTime ) {
		msec = clampTime;
	}

	return msec;
}

void Com_Frame( void ) {
	int msec, minMsec;
	int timeBeforeFirstEvents, timeBeforeServer, timeBeforeEvents, timeBeforeClient, timeAfter;

	if ( setjmp( abortframe ) ) {
		Com_ErrorCleanup();
		return;
	}

	timeBeforeFirstEvents = 0;
	timeBeforeServer = 0;
	timeBeforeEvents = 0;
	timeBeforeClient = 0;
	timeAfter = 0;

	Com_WriteConfiguration();

	if ( com_statmon->integer && fs_loadingMode ) {
		StatMon_Warning( 1, 3000, "gfx/2d/warning@file.jpg" );
		fs_loadingMode = 0;
	}

	if ( com_viewlog->modified ) {
		if ( !com_dedicated->value ) {
			Sys_ShowConsole( com_viewlog->integer, qfalse );
		}
		com_viewlog->modified = qfalse;
	}

	com_animCheckCached = com_animCheck->integer;

	if ( com_speeds->integer ) {
		timeBeforeFirstEvents = Sys_Milliseconds();
	}

	minMsec = 1;
	if ( com_maxfps->integer > 0 && !com_dedicated->integer ) {
		minMsec = 1000 / com_maxfps->integer;
	}
	do {
		com_frameTime = Com_EventLoop();
		if ( com_lastFrameTime > com_frameTime ) {
			com_lastFrameTime = com_frameTime;
		}
		msec = com_frameTime - com_lastFrameTime;
	} while ( msec < minMsec );

	Cbuf_Execute();

	com_lastFrameTime = com_frameTime;

	msec = Com_ModifyMsec( msec );

	if ( com_speeds->integer ) {
		timeBeforeServer = Sys_Milliseconds();
	}

	SV_Frame( msec );

	if ( com_dedicated->modified ) {
		int wasDedicated = com_dedicated->integer;

		Cvar_Get( "dedicated", "0", 0 );
		com_dedicated->modified = qfalse;
		if ( !com_dedicated->integer ) {
			if ( !Sys_CheckCrashOrRerun() ) {
				Com_Printf( "cannot become non-dedicated, since a non-dedicated game is already running\n" );
				Cvar_Set2( "dedicated", va( "%i", wasDedicated ), qtrue );
				Cvar_Get( "dedicated", "1", 0 );
				com_dedicated->modified = qfalse;
			} else {
				CL_Init();
				CL_StartHunkUsers();
				Sys_ShowConsole( com_viewlog->integer, qfalse );
			}
		} else {
			CL_Shutdown();
			Sys_ShowConsole( 1, qtrue );
			Sys_DeleteInstanceMarker();
		}
	}

	if ( !com_dedicated->integer ) {
		if ( com_speeds->integer ) {
			timeBeforeEvents = Sys_Milliseconds();
		}
		Com_EventLoop();
		Cbuf_Execute();

		if ( com_speeds->integer ) {
			timeBeforeClient = Sys_Milliseconds();
		}
		CL_Frame( msec );

		if ( com_statmon->integer || com_speeds->integer ) {
			int last = com_lastStatmonTime;

			com_lastStatmonTime = Sys_Milliseconds();
			if ( com_statmon->integer && com_lastStatmonTime - last > 33 && last ) {
				StatMon_Warning( 0, 3000, "gfx/2d/warning@fps.jpg" );
			}
			if ( com_speeds->integer ) {
				timeAfter = com_lastStatmonTime;
			}
		}
	}

	if ( com_speeds->integer ) {
		int all, sv, ev, cl;

		all = timeAfter - timeBeforeServer;
		sv = timeBeforeEvents - timeBeforeServer - time_frontend;
		ev = timeBeforeClient + timeBeforeServer - timeBeforeFirstEvents - timeBeforeEvents;
		cl = timeAfter - timeBeforeClient - ( time_backend + time_game );

		Com_Printf( "frame:%i all:%3i sv:%3i ev:%3i cl:%3i gm:%3i rf:%3i bk:%3i\n",
					com_frameNumber, all, sv, ev, cl, time_frontend, time_backend, time_game );
	}

	com_frameNumber++;
}

void Com_ShutdownDObj( void );
extern int Scr_FreeGameStringRef_m( void );
extern void XAnimShutdown( void );

void Com_Close( void ) {
	Com_ShutdownDObj();
	Scr_FreeGameStringRef_m();
	XAnimShutdown();
	Scr_Shutdown();

	if ( logfile ) {
		FS_FCloseFile( logfile );
		logfile = 0;
	}

	if ( com_journalDataFile ) {
		FS_FCloseFile( com_journalDataFile );
		com_journalDataFile = 0;
	}
}

void Field_Clear( field_t *edit ) {
	memset( edit->buffer, 0, sizeof( edit->buffer ) );
	edit->cursor = 0;
	edit->scroll = 0;
	edit->widthInChars = sizeof( edit->buffer );
}

static void FindMatches( const char *s ) {
	int i;

	if ( Q_stricmpn( s, completionString, strlen( completionString ) ) ) {
		return;
	}
	matchCount++;
	if ( matchCount == 1 ) {
		Q_strncpyz( shortestMatch, s, sizeof( shortestMatch ) );
		return;
	}

	for ( i = 0 ; s[i] ; i++ ) {
		if ( tolower( shortestMatch[i] ) != tolower( s[i] ) ) {
			shortestMatch[i] = 0;
		}
	}
}

static void PrintMatches( const char *s ) {
	if ( !Q_stricmpn( s, shortestMatch, strlen( shortestMatch ) ) ) {
		Com_Printf( "    %s\n", s );
	}
}

static void keyConcatArg( void ) {
	int  i;
	char *arg;

	for ( i = 1 ; i < Cmd_Argc() ; i++ ) {
		Q_strcat( completionField->buffer, sizeof( completionField->buffer ), " " );
		arg = Cmd_Argv( i );
		while ( *arg ) {
			if ( *arg == ' ' ) {
				Q_strcat( completionField->buffer, sizeof( completionField->buffer ), "\"" );
				break;
			}
			arg++;
		}
		Q_strcat( completionField->buffer, sizeof( completionField->buffer ), Cmd_Argv( i ) );
		if ( *arg == ' ' ) {
			Q_strcat( completionField->buffer, sizeof( completionField->buffer ), "\"" );
		}
	}
}

static void ConcatRemaining( const char *src, const char *start ) {
	char *str;

	str = strstr( src, start );
	if ( !str ) {
		keyConcatArg();
		return;
	}

	str += strlen( start );
	Q_strcat( completionField->buffer, sizeof( completionField->buffer ), str );
}

void Field_CompleteCommand( field_t *field ) {
	field_t temp;

	completionField = field;

	Cmd_TokenizeString( completionField->buffer );

	completionString = Cmd_Argv( 0 );
	if ( completionString[0] == '\\' || completionString[0] == '/' ) {
		completionString++;
	}
	matchCount = 0;
	shortestMatch[0] = 0;

	if ( strlen( completionString ) == 0 ) {
		return;
	}

	Cmd_CommandCompletion( FindMatches );
	Cvar_CommandCompletion( FindMatches );

	if ( matchCount == 0 ) {
		return;
	}

	Com_Memcpy( &temp, completionField, sizeof( field_t ) );

	if ( matchCount == 1 ) {
		Com_sprintf( completionField->buffer, sizeof( completionField->buffer ), "\\%s", shortestMatch );
		if ( Cmd_Argc() == 1 ) {
			Q_strcat( completionField->buffer, sizeof( completionField->buffer ), " " );
		} else {
			ConcatRemaining( temp.buffer, completionString );
		}
		completionField->cursor = strlen( completionField->buffer );
		return;
	}

	Com_sprintf( completionField->buffer, sizeof( completionField->buffer ), "\\%s", shortestMatch );
	completionField->cursor = strlen( completionField->buffer );
	ConcatRemaining( temp.buffer, completionString );

	Com_Printf( "]%s\n", completionField->buffer );

	Cmd_CommandCompletion( PrintMatches );
	Cvar_CommandCompletion( PrintMatches );
}

#define DOBJ_SIZE 88

unsigned short com_clientDObjHandles[MAX_CLIENT_DOBJS];
unsigned short com_serverDObjHandles[MAX_DOBJS];
byte com_dobjAllocBits[MAX_DOBJS / 4];
byte com_dobjPool[MAX_DOBJS * DOBJ_SIZE];
int com_dobjLastIndex;

int com_dobjInited;

extern int Scr_FreeGameStringRef_m( void );
extern void XAnimShutdown( void );
extern int XAnimInit( void );
extern unsigned short SL_GetStringOfLen( const char *text, unsigned char user,
										 unsigned int size, int type );

void *Com_GetClientDObj( int handle ) {
	short index;

	index = com_clientDObjHandles[handle];
	if ( index ) {
		return &com_dobjPool[index * DOBJ_SIZE];
	}
	return NULL;
}

void *Com_GetServerDObj( int handle ) {
	short index;

	index = com_serverDObjHandles[handle];
	if ( index ) {
		return &com_dobjPool[index * DOBJ_SIZE];
	}
	return NULL;
}

int Com_GetFreeDObjIndex( void ) {
	int index;

	for ( index = com_dobjLastIndex + 1; index < MAX_DOBJS; index++ ) {
		if ( !( com_dobjAllocBits[index >> 2] & ( 3 << ( 2 * ( index & 3 ) ) ) ) ) {
			com_dobjLastIndex = index;
			return index;
		}
	}
	for ( index = 1; index <= com_dobjLastIndex; index++ ) {
		if ( !( com_dobjAllocBits[index >> 2] & ( 3 << ( 2 * ( index & 3 ) ) ) ) ) {
			com_dobjLastIndex = index;
			return index;
		}
	}
	Com_Error( ERR_DROP, "\x15" "No free DObjs" );
	return 0;
}

void Com_ShutdownDObj( void ) {
	if ( com_dobjInited ) {
		com_dobjInited = 0;
	}
}

void Com_InitDObj( void ) {
	Com_Memset( com_dobjAllocBits, 0, sizeof( com_dobjAllocBits ) );
	Com_Memset( com_clientDObjHandles, 0, sizeof( com_clientDObjHandles ) );
	Com_Memset( com_serverDObjHandles, 0, sizeof( com_serverDObjHandles ) );
	com_dobjLastIndex = 1;
	com_dobjInited = 1;
}

void Com_Restart( void ) {
	int emptyString[5];

	Com_ShutdownDObj();

	Scr_FreeGameStringRef_m();
	XAnimShutdown();
	Scr_Shutdown();

	Scr_Init( com_developer->integer, com_developer_script->integer );

	XAnimInit();

	Com_Memset( emptyString, 0, sizeof( emptyString ) );
	*(unsigned short *) &dobj_defaultTracePartRemapHandle =
		(unsigned short) SL_GetStringOfLen( (const char *)emptyString, 0, 17, 12 );

	Com_InitDObj();
}

void *Hunk_AllocAlignInternal( int size, int align );
void *Hunk_AllocLowAlignInternal( int size, int align );

extern void DObjCreate( void *models, unsigned short modelCount, void *tree,
						void *dobj, unsigned short scrNotifyId );
extern void DObjFree( void *dobj, unsigned int releaseTree );

unsigned short  MT_AllocIndex( int size, int type );
void            MT_FreeIndex( unsigned short blockIndex, unsigned int size );
extern unsigned char scrMemTree_blocks[];

char *Com_ParseOnLine( char **data_p );

#define MT_TYPE_ANIMTREE    5

#define DOBJ_STRIDE 88

void Com_ClientDObjCreate( void *models, unsigned short modelCount, void *tree,
						   int handle, unsigned short scrNotifyId ) {
	int index;

	index = Com_GetFreeDObjIndex();

	com_dobjAllocBits[index >> 2] |= (byte)( 1 << ( 2 * ( index & 3 ) ) );
	com_clientDObjHandles[handle] = (unsigned short)index;

	DObjCreate( models, modelCount, tree,
				&com_dobjPool[index * DOBJ_STRIDE], scrNotifyId );
}

void Com_ServerDObjCreate( void *models, unsigned short modelCount, void *tree,
						   int handle, unsigned short scrNotifyId ) {
	int index;

	index = Com_GetFreeDObjIndex();

	com_dobjAllocBits[index >> 2] |= (byte)( 2 << ( 2 * ( index & 3 ) ) );
	com_serverDObjHandles[handle] = (unsigned short)index;

	DObjCreate( models, modelCount, tree,
				&com_dobjPool[index * DOBJ_STRIDE], scrNotifyId );
}

void Com_SafeClientDObjFree( int handle, unsigned int releaseTree ) {
	int  index;

	index = (short)com_clientDObjHandles[handle];
	if ( !index ) {
		return;
	}
	*( com_clientDObjHandles + handle ) = 0;

	com_dobjAllocBits[index >> 2] &= ~( 1 << ( 2 * ( index & 3 ) ) );
	if ( !( com_dobjAllocBits[index >> 2] & ( 3 << ( 2 * ( index & 3 ) ) ) ) ) {
		DObjFree( &com_dobjPool[index * DOBJ_STRIDE], releaseTree );
	}
}

void Com_SafeServerDObjFree( int handle, unsigned int releaseTree ) {
	int  index;

	index = (short)com_serverDObjHandles[handle];
	if ( !index ) {
		return;
	}
	*( com_serverDObjHandles + handle ) = 0;

	com_dobjAllocBits[index >> 2] &= ~( 2 << ( 2 * ( index & 3 ) ) );
	if ( !( com_dobjAllocBits[index >> 2] & ( 3 << ( 2 * ( index & 3 ) ) ) ) ) {
		DObjFree( &com_dobjPool[index * DOBJ_STRIDE], releaseTree );
	}
}

void Com_SyncClientDObjsFromServer_m( void ) {
	int  i;
	int  index;

	for ( i = 0; i < MAX_DOBJS; i++ ) {
		index = (short)com_clientDObjHandles[i];
		if ( index ) {
			com_dobjAllocBits[index >> 2] &= ~( 1 << ( 2 * ( index & 3 ) ) );
			com_clientDObjHandles[i] = 0;
			if ( !( com_dobjAllocBits[index >> 2] & ( 3 << ( 2 * ( index & 3 ) ) ) ) ) {
				DObjFree( &com_dobjPool[index * DOBJ_STRIDE], 0 );
			}
		}

		index = (short)com_serverDObjHandles[i];
		com_clientDObjHandles[i] = (unsigned short)index;
		if ( index ) {
			com_dobjAllocBits[index >> 2] |=
				(byte)( 1 << ( 2 * ( index & 3 ) ) );
		}
	}
}

void *__cdecl Hunk_AllocXAnimCreateTree(int size)
{
  return Hunk_AllocLowAlignInternal(size, 32);
}

void *__cdecl Hunk_AllocXModelPrecache(unsigned int size)
{
  return Hunk_AllocAlignInternal(size, 32);
}

void *__cdecl Hunk_AllocXModelPrecacheMesh(unsigned int size)
{
  return Hunk_AllocAlignInternal(size, 32);
}

typedef struct comXAnim_s {
	const char *name;
	int         nodeCount;
} comXAnim_t;

/* A tree is a variable-length block: this header points back at the source
   XAnim, and the trailing per-node data (sized from nodeCount) stays untyped. */
typedef struct comXAnimTree_s {
	comXAnim_t *sourceTree;
} comXAnimTree_t;

void *XAnimAllocRuntimeTree( void *sourceTree, void *(__cdecl *alloc)(int) );

void *__cdecl Com_XAnimCreateTree( void *anims, void *tag ) {
	return XAnimAllocRuntimeTree( anims, Hunk_AllocXAnimCreateTree );
}

void *__cdecl MT_AllocAnimTree(int size)
{
  return (void *)&scrMemTree_blocks[8 * (unsigned short)MT_AllocIndex(size, MT_TYPE_ANIMTREE)];
}

void *__cdecl Com_XAnimCreateSmallTree( void *anims, void *tag ) {
	return XAnimAllocRuntimeTree( anims, MT_AllocAnimTree );
}

void __cdecl Com_XAnimFreeSmallTree( void *tree ) {
	const comXAnimTree_t *t = (const comXAnimTree_t *)tree;
	int nodeCount = t->sourceTree->nodeCount;
	struct {
		int headerSize;
		int remapCount;
	} layout;
	int size;

	layout.headerSize = 2 * nodeCount + 8;
	layout.remapCount = 3 * nodeCount + 1;
	size = layout.headerSize + 2 * layout.remapCount;

	MT_FreeIndex(
		(unsigned short)( ( (unsigned char *)tree - scrMemTree_blocks ) >> 3 ),
		size );
}

void *__cdecl Com_GetWeaponInfoMemory( int size, int *pPrevOwner, int owner )
{
  void *result;

  if ( size <= 0 )
    return 0;

  result = (void *)com_weaponInfoBlockPtr;
  if ( com_weaponInfoBlockPtr )
  {
    *pPrevOwner = com_weaponInfoBlockOwner;
    if ( !com_weaponInfoBlockOwner )
      com_weaponInfoBlockOwner = owner;
  }
  else
  {
    result = (void *)Hunk_AllocLowAlignInternal(size, 32);
    com_weaponInfoBlockPtr = (int)result;
    *pPrevOwner = 0;
    com_weaponInfoBlockOwner = owner;
  }
  return result;
}

void __cdecl Com_FreeWeaponInfoMemory( int owner, int iSource )
{
  if ( owner == com_weaponInfoBlockOwner )
  {
    if ( !iSource )
      com_weaponInfoBlockPtr = 0;
    com_weaponInfoBlockOwner = 0;
  }
}

qboolean __cdecl Com_SaveCvarsToBuffer( const char **cvarNames, int cvarCount,
										char *buffer, int bufferSize ) {
	int i;
	int written;

	for ( i = 0; i < cvarCount; i++ ) {
		written = _snprintf( buffer, (size_t)bufferSize, "%s \"%s\"\n",
							 cvarNames[i], Cvar_VariableString( cvarNames[i] ) );
		if ( written < 0 ) {
			return qfalse;
		}
		buffer += written;
		bufferSize -= written;
	}
	return qtrue;
}

qboolean __cdecl Com_LoadCvarsFromBuffer( const char **cvarNames, int cvarCount,
										  char *text, const char *filename )
{
	byte seen[65536];
	char *token;
	int found;
	int i;

	memset( seen, 0, cvarCount );
	found = 0;

	Com_BeginParseSession( filename );

	for ( ;; ) {
		token = Com_Parse( &text );
		if ( !*token ) {
			break;
		}

		for ( i = 0; i < cvarCount; i++ ) {
			if ( !_stricmp( token, cvarNames[i] ) ) {
				Cvar_Set2( cvarNames[i], Com_ParseOnLine( &text ), qtrue );
				if ( !seen[i] ) {
					seen[i] = 1;
					found++;
				}
				goto skipLine;
			}
		}
		Com_Printf( "^3WARNING: unknown cvar '%s' in file '%s'\n",
					token, filename );
skipLine:
		Com_SkipRestOfLine( &text );
	}

	Com_EndParseSession();

	if ( found == cvarCount ) {
		return qtrue;
	}
	Com_Printf( "^1ERROR: the following cvars were not specified in file '%s'\n",
				filename );
	for ( i = 0; i < cvarCount; i++ ) {
		if ( !seen[i] ) {
			Com_Printf( "^1  %s\n", cvarNames[i] );
		}
	}
	return qfalse;
}
