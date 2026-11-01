/*
 * unix/unix_main.c -- entry point, tty console, event queue and game-module
 * loading for the Linux dedicated server.
 *
 * Portions derived from the Return to Castle Wolfenstein multiplayer GPL source:
 * Copyright (C) 1999-2010 id Software LLC, a ZeniMax Media company.  GPLv3.
 */

#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <dlfcn.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/select.h>

#include "unix_local.h"

#ifndef FNDELAY
#define FNDELAY O_NDELAY
#endif

uid_t saved_euid;
qboolean stdin_active = qtrue;

/* the hardware record Com_SetRecommended reads (qcommon.h); never measured on
   the dedicated server */
sysInfo_t sys_info;

/*
=============================================================

TTY CONSOLE

=============================================================
*/

// enable/disabled tty input mode
// NOTE TTimo this is used during startup, cannot be changed during run
static cvar_t *ttycon = NULL;
// general flag to tell about tty console mode
static qboolean ttycon_on = qfalse;
// when printing general stuff to stdout stderr (Sys_Printf)
//   we need to disable the tty console stuff
// this increments to we can recursively disable
static int ttycon_hide = 0;
// some key codes that the terminal may be using
static int tty_erase;
static int tty_eof;

static struct termios tty_tc;

static field_t tty_con;

// history
#define TTY_HISTORY 32
static field_t ttyEditLines[TTY_HISTORY];
static int hist_current = -1, hist_count = 0;

// flush stdin, I suspect some terminals are sending a LOT of shit
static void tty_FlushIn( void ) {
	char key;
	while ( read( 0, &key, 1 ) != -1 ) {
	}
}

// do a backspace
// TTimo NOTE: it seems on some terminals just sending '\b' is not enough
//   so for now, in any case we send "\b \b" .. yeah well ..
static void tty_Back( void ) {
	char key;
	key = '\b';
	write( 1, &key, 1 );
	key = ' ';
	write( 1, &key, 1 );
	key = '\b';
	write( 1, &key, 1 );
}

// clear the display of the line currently edited
// bring cursor back to beginning of line
static void tty_Hide( void ) {
	int i;

	if ( ttycon_hide ) {
		ttycon_hide++;
		return;
	}
	if ( tty_con.cursor > 0 ) {
		for ( i = 0; i < tty_con.cursor; i++ ) {
			tty_Back();
		}
	}
	ttycon_hide++;
}

// show the current line
static void tty_Show( void ) {
	int i;

	ttycon_hide--;
	if ( ttycon_hide == 0 ) {
		if ( tty_con.cursor ) {
			for ( i = 0; i < tty_con.cursor; i++ ) {
				write( 1, tty_con.buffer + i, 1 );
			}
		}
	}
}

// never exit without calling this, or your terminal will be left in a pretty bad state
void Sys_ConsoleInputShutdown( void ) {
	if ( ttycon_on ) {
		Com_Printf( "Shutdown tty console\n" );
		tcsetattr( 0, TCSADRAIN, &tty_tc );
	}
}

static void Hist_Add( field_t *field ) {
	int i;

	// make some room
	for ( i = TTY_HISTORY - 1; i > 0; i-- ) {
		ttyEditLines[i] = ttyEditLines[i - 1];
	}
	ttyEditLines[0] = *field;
	if ( hist_count < TTY_HISTORY ) {
		hist_count++;
	}
	hist_current = -1; // re-init
}

static field_t *Hist_Prev( void ) {
	int hist_prev;

	hist_prev = hist_current + 1;
	if ( hist_prev >= hist_count ) {
		return NULL;
	}
	hist_current++;
	return &( ttyEditLines[hist_current] );
}

static field_t *Hist_Next( void ) {
	if ( hist_current >= 0 ) {
		hist_current--;
	}
	if ( hist_current == -1 ) {
		return NULL;
	}
	return &( ttyEditLines[hist_current] );
}

/*
==================
initialize the console input (tty mode if wanted and possible)
==================
*/
void Sys_ConsoleInputInit( void ) {
	struct termios tc;

	// ttycon 0 or 1, if the process is backgrounded (running non interactively)
	// then SIGTTIN or SIGTOU is emitted, if not catched, turns into a SIGSTP
	signal( SIGTTIN, SIG_IGN );
	signal( SIGTTOU, SIG_IGN );

	ttycon = Cvar_Get( "ttycon", "1", 0 );
	if ( ttycon && ttycon->value ) {
		if ( isatty( STDIN_FILENO ) != 1 ) {
			Com_Printf( "stdin is not a tty, tty console mode failed\n" );
			Cvar_Set( "ttycon", "0" );
			ttycon_on = qfalse;
			return;
		}
		Com_Printf( "Started tty console (use +set ttycon 0 to disable)\n" );
		Field_Clear( &tty_con );
		tcgetattr( 0, &tty_tc );
		tty_erase = tty_tc.c_cc[VERASE];
		tty_eof = tty_tc.c_cc[VEOF];
		tc = tty_tc;
		/*
		 ECHO: don't echo input characters
		 ICANON: enable canonical mode.  This  enables  the  special
		          characters  EOF,  EOL,  EOL2, ERASE, KILL, REPRINT,
		          STATUS, and WERASE, and buffers by lines.
		 ISIG: when any of the characters  INTR,  QUIT,  SUSP,  or
		          DSUSP are received, generate the corresponding signal
		*/
		tc.c_lflag &= ~( ECHO | ICANON );
		/*
		 ISTRIP strip off bit 8
		 INPCK enable input parity checking
		 */
		tc.c_iflag &= ~( ISTRIP | INPCK );
		tc.c_cc[VMIN] = 1;
		tc.c_cc[VTIME] = 0;
		tcsetattr( 0, TCSADRAIN, &tc );
		ttycon_on = qtrue;
	} else {
		ttycon_on = qfalse;
	}
}

/*
==================
Sys_ConsoleInput
==================
*/
char *Sys_ConsoleInput( void ) {
	// we use this when sending back commands
	static char text[256];
	int i;
	int avail;
	char key;
	field_t *history;

	if ( ttycon && ttycon->value ) {
		avail = read( 0, &key, 1 );
		if ( avail != -1 ) {
			// we have something
			// backspace?
			// NOTE TTimo testing a lot of values .. seems it's the only way to get it to work everywhere
			if ( ( key == tty_erase ) || ( key == 127 ) || ( key == 8 ) ) {
				if ( tty_con.cursor > 0 ) {
					tty_con.cursor--;
					tty_con.buffer[tty_con.cursor] = '\0';
					tty_Back();
				}
				return NULL;
			}
			// check if this is a control char
			if ( ( key ) && ( key ) < ' ' ) {
				if ( key == '\n' ) {
					// push it in history
					Hist_Add( &tty_con );
					Q_strncpyz( text, tty_con.buffer, sizeof( text ) );
					Field_Clear( &tty_con );
					key = '\n';
					write( 1, &key, 1 );
					return text;
				}
				if ( key == '\t' ) {
					tty_Hide();
					Field_CompleteCommand( &tty_con );
					// Field_CompleteCommand does weird things to the string, do a cleanup
					//   it adds a '\' at the beginning of the string
					//   cursor doesn't reflect actual length of the string that's sent back
					tty_con.cursor = strlen( tty_con.buffer );
					if ( tty_con.cursor > 0 ) {
						if ( tty_con.buffer[0] == '\\' ) {
							for ( i = 0; i <= tty_con.cursor; i++ ) {
								tty_con.buffer[i] = tty_con.buffer[i + 1];
							}
							tty_con.cursor--;
						}
					}
					tty_Show();
					return NULL;
				}
				avail = read( 0, &key, 1 );
				if ( avail != -1 ) {
					// VT 100 keys
					if ( key == '[' || key == 'O' ) {
						avail = read( 0, &key, 1 );
						if ( avail != -1 ) {
							switch ( key ) {
							case 'A':
								history = Hist_Prev();
								if ( history ) {
									tty_Hide();
									tty_con = *history;
									tty_Show();
								}
								tty_FlushIn();
								return NULL;
							case 'B':
								history = Hist_Next();
								tty_Hide();
								if ( history ) {
									tty_con = *history;
								} else {
									Field_Clear( &tty_con );
								}
								tty_Show();
								tty_FlushIn();
								return NULL;
							case 'C':
								return NULL;
							case 'D':
								return NULL;
							}
						}
					}
				}
				Com_DPrintf( "droping ISCTL sequence: %d, tty_erase: %d\n", key, tty_erase );
				tty_FlushIn();
				return NULL;
			}
			/* push regular character; id's has no bound check here */
			if ( tty_con.cursor >= (int)sizeof( tty_con.buffer ) - 1 ) {
				return NULL;
			}
			tty_con.buffer[tty_con.cursor] = key;
			tty_con.cursor++;
			// print the current line (this is differential)
			write( 1, &key, 1 );
		}
		return NULL;
	} else {
		int len;
		fd_set fdset;
		struct timeval timeout;

		if ( !com_dedicated || !com_dedicated->value ) {
			return NULL;
		}

		if ( !stdin_active ) {
			return NULL;
		}

		FD_ZERO( &fdset );
		FD_SET( 0, &fdset ); // stdin
		timeout.tv_sec = 0;
		timeout.tv_usec = 0;
		if ( select( 1, &fdset, NULL, NULL, &timeout ) == -1 || !FD_ISSET( 0, &fdset ) ) {
			return NULL;
		}

		len = read( 0, text, sizeof( text ) );
		if ( len == 0 ) { // eof!
			stdin_active = qfalse;
			return NULL;
		}

		if ( len < 1 ) {
			return NULL;
		}
		text[len - 1] = 0; // rip off the /n and terminate

		return text;
	}
}

/*
==================
Everything the engine prints reaches stderr through here, with the tty
input line taken down and put back around it.
==================
*/
void Sys_Print( const char *msg ) {
	if ( ttycon_on ) {
		tty_Hide();
	}
	fputs( msg, stderr );
	if ( ttycon_on ) {
		tty_Show();
	}
}

void Conbuf_AppendText( const char *msg ) {
	if ( !msg ) {
		return;
	}
	Sys_Print( msg );
}

/*
=============================================================

GENERAL SYS ROUTINES

=============================================================
*/

#define MAX_CMD 1024
static char exit_cmdline[MAX_CMD] = "";

/*
==================
Sys_DoStartProcess
actually forks and starts a process
==================
*/
static void Sys_DoStartProcess( char *cmdline ) {
	switch ( fork() ) {
	case -1:
		// main thread
		break;
	case 0:
		if ( strchr( cmdline, ' ' ) ) {
			system( cmdline );
		} else {
			execl( cmdline, cmdline, (char *)NULL );
			printf( "execl failed: %s\n", strerror( errno ) );
		}
		_exit( 0 );
		break;
	}
}

/*
==================
Sys_StartProcess
if !doexit, start the process asap
otherwise, push it for execution at exit
==================
*/
void Sys_StartProcess( const char *cmdline, int doexit ) {
	if ( doexit ) {
		Com_DPrintf( "Sys_StartProcess %s (delaying to final exit)\n", cmdline );
		Q_strncpyz( exit_cmdline, cmdline, MAX_CMD );
		Cbuf_ExecuteText( EXEC_APPEND, "quit\n" );
		return;
	}

	Com_DPrintf( "Sys_StartProcess %s\n", cmdline );
	Q_strncpyz( exit_cmdline, cmdline, MAX_CMD );
	Sys_DoStartProcess( exit_cmdline );
	exit_cmdline[0] = 0;
}

/*
==================
single exit point (regular exit or in case of signal fault)
==================
*/
void Sys_Exit( int ex ) {
	Sys_ConsoleInputShutdown();

	// we may be exiting to spawn another process
	if ( exit_cmdline[0] != '\0' ) {
		// possible race conditions?
		// buggy kernels / buggy GL driver, I don't know for sure
		// but it's safer to wait an eternity before and after the fork
		sleep( 1 );
		Sys_DoStartProcess( exit_cmdline );
		sleep( 1 );
	}

	_exit( ex );
}

void Sys_Quit( void ) {
	CL_Shutdown();
	Cvar_Shutdown();
	Cmd_Shutdown();
	fcntl( 0, F_SETFL, fcntl( 0, F_GETFL, 0 ) & ~FNDELAY );
	Sys_Exit( 0 );
}

static void Sys_In_Restart_f( void ) {
}

void Sys_Init( void ) {
	Cmd_AddCommand( "in_restart", Sys_In_Restart_f );
	Cvar_Set( "arch", "linux i386" );
	Cvar_Set( "username", Sys_GetCurrentUser() );
}

void QDECL Sys_Error( const char *error, ... ) {
	va_list argptr;
	char string[4096];

	// change stdin to non blocking
	// NOTE TTimo not sure how well that goes with tty console mode
	fcntl( 0, F_SETFL, fcntl( 0, F_GETFL, 0 ) & ~FNDELAY );

	// don't bother do a show on this one heh
	if ( ttycon_on ) {
		tty_Hide();
	}

	CL_Shutdown();

	va_start( argptr, error );
	vsnprintf( string, sizeof( string ), error, argptr );
	va_end( argptr );
	fprintf( stderr, "Sys_Error: %s\n", string );

	Sys_Exit( 1 );
}

void Sys_UnloadDll( void *dllHandle ) {
	const char *err;

	if ( !dllHandle ) {
		Com_Printf( "Sys_UnloadDll(NULL)\n" );
		return;
	}
	dlclose( dllHandle );
	err = dlerror();
	if ( err != NULL ) {
		Com_Printf( "Sys_UnloadGame failed on dlclose: \"%s\"!\n", err );
	}
}

void *Sys_LoadDll( const char *name, char *fqpath,
                   int ( **entryPoint )( int, ... ),
                   int ( *systemcalls )( int, ... ) ) {
	void    *libHandle;
	void    ( *dllEntry )( int ( *syscallptr )( int, ... ) );
	char    fname[MAX_OSPATH];
	char    fn[MAX_OSPATH];
	const char  *homepath;
	const char  *basepath;
	const char  *gamedir;
	const char  *err;

	*fqpath = 0;

	Com_sprintf( fname, sizeof( fname ), "%s.mp.i386.so", name );

	homepath = Cvar_VariableString( "fs_homepath" );
	basepath = Cvar_VariableString( "fs_basepath" );
	gamedir = Cvar_VariableString( "fs_game" );

	FS_BuildOSPath( homepath, gamedir, fname, fn );
	Com_Printf( "Sys_LoadDll(%s)... ", fn );
	libHandle = dlopen( fn, RTLD_NOW );

	if ( !libHandle ) {
		Com_Printf( "failed\n" );
		FS_BuildOSPath( basepath, gamedir, fname, fn );
		Com_Printf( "Sys_LoadDll(%s)... ", fn );
		libHandle = dlopen( fn, RTLD_NOW );

		if ( !libHandle ) {
			Com_Printf( "\nSys_LoadDll(%s) failed:\n\"%s\"\n", fn, dlerror() );
			Com_Printf( "Sys_LoadDll(%s) failed dlopen() completely!\n", name );
			return NULL;
		}
	}
	Com_Printf( "ok\n" );

	Q_strncpyz( fqpath, fn, MAX_QPATH );

	dllEntry = ( void ( * )( int ( * )( int, ... ) ) )dlsym( libHandle, "dllEntry" );
	*entryPoint = ( int ( * )( int, ... ) )dlsym( libHandle, "vmMain" );
	if ( !*entryPoint || !dllEntry ) {
		err = dlerror();
		Com_Printf( "Sys_LoadDll(%s) failed dlsym(vmMain):\n\"%s\" !\n", name, err );
		dlclose( libHandle );
		err = dlerror();
		if ( err != NULL ) {
			Com_Printf( "Sys_LoadDll(%s) failed dlcose:\n\"%s\"\n", name, err );
		}
		return NULL;
	}
	Com_Printf( "Sys_LoadDll(%s) found **vmMain** at  %p  \n", name, *entryPoint );
	dllEntry( systemcalls );
	Com_Printf( "Sys_LoadDll(%s) succeeded!\n", name );

	return libHandle;
}

void Sys_UnableToLoadDllError_m( void ) {
	Com_Error( ERR_FATAL, "Unable to load shared library\n" );
}

/*
========================================================================

EVENT LOOP

========================================================================
*/

#define MAX_QUED_EVENTS     256
#define MASK_QUED_EVENTS    ( MAX_QUED_EVENTS - 1 )

static sysEvent_t eventQue[MAX_QUED_EVENTS];
static int eventHead = 0;
static int eventTail = 0;
static byte sys_packetReceived[MAX_MSGLEN];

/*
================
Sys_QueEvent

A time of 0 will get the current time
Ptr should either be null, or point to a block of data that can
be freed by the game later.
================
*/
void Sys_QueEvent( int time, sysEventType_t type, int value, int value2, int ptrLength, void *ptr ) {
	sysEvent_t  *ev;

	ev = &eventQue[eventHead & MASK_QUED_EVENTS];

	if ( eventHead - eventTail >= MAX_QUED_EVENTS ) {
		Com_Printf( "Sys_QueEvent: overflow\n" );
		// we are discarding an event, but don't leak memory
		if ( ev->evPtr ) {
			Z_FreeInternal( ev->evPtr );
		}
		eventTail++;
	}

	eventHead++;

	if ( time == 0 ) {
		time = Sys_Milliseconds();
	}

	ev->evTime = time;
	ev->evType = type;
	ev->evValue = value;
	ev->evValue2 = value2;
	ev->evPtrLength = ptrLength;
	ev->evPtr = ptr;
}

/*
================
Sys_GetEvent
================
*/
sysEvent_t Sys_GetEvent( void ) {
	sysEvent_t ev;
	char    *s;
	msg_t netmsg;
	netadr_t adr;

	// return if we have data
	if ( eventHead > eventTail ) {
		eventTail++;
		return eventQue[( eventTail - 1 ) & MASK_QUED_EVENTS];
	}

	// check for console commands
	s = Sys_ConsoleInput();
	if ( s ) {
		char  *b;
		int len;

		len = strlen( s ) + 1;
		b = Z_MallocInternal( len );
		strcpy( b, s );
		Sys_QueEvent( 0, SE_CONSOLE, 0, 0, len, b );
	}

	// check for network packets
	MSG_Init( &netmsg, sys_packetReceived, sizeof( sys_packetReceived ) );
	if ( Sys_GetPacket( &netmsg, &adr ) ) {
		netadr_t    *buf;
		int len;

		// copy out to a seperate buffer for qeueing
		len = sizeof( netadr_t ) + netmsg.cursize;
		buf = Z_MallocInternal( len );
		*buf = adr;
		memcpy( buf + 1, netmsg.data, netmsg.cursize );
		Sys_QueEvent( 0, SE_PACKET, 0, 0, len, buf );
	}

	// return if we have data
	if ( eventHead > eventTail ) {
		eventTail++;
		return eventQue[( eventTail - 1 ) & MASK_QUED_EVENTS];
	}

	// create an empty event to return
	memset( &ev, 0, sizeof( ev ) );
	ev.evTime = Sys_Milliseconds();

	return ev;
}

/*
========================================================================

SIGNALS

========================================================================
*/

static void floating_point_exception_handler( int whatever ) {
	(void)whatever;
	signal( SIGFPE, floating_point_exception_handler );
}

static void Sys_TerminationSignal( int sig ) {
	static int caught;

	if ( caught++ ) {
		_exit( 1 );
	}
	fprintf( stderr, "Received signal %d, exiting...\n", sig );
	Sys_Exit( 0 );
}

static void Sys_InitSignals( void ) {
	signal( SIGFPE, floating_point_exception_handler );
	signal( SIGHUP, Sys_TerminationSignal );
	signal( SIGINT, Sys_TerminationSignal );
	signal( SIGTERM, Sys_TerminationSignal );
}

/*
========================================================================

MAIN

========================================================================
*/

static void Sys_PrintBinVersion( const char *name ) {
	const char *sep = "==============================================================";

	fprintf( stdout, "\n\n%s\n", sep );
	fprintf( stdout, "Linux Quake3 Dedicated Server [%s %s]\n", __DATE__, __TIME__ );
	fprintf( stdout, " local install: %s\n", name );
	fprintf( stdout, "%s\n\n", sep );
}

static void Sys_ParseArgs( int argc, char *argv[] ) {
	if ( argc == 2 ) {
		if ( !strcmp( argv[1], "--version" ) || !strcmp( argv[1], "-v" ) ) {
			Sys_PrintBinVersion( argv[0] );
			Sys_Exit( 0 );
		}
	}
}

int main( int argc, char *argv[] ) {
	int len, i;
	char *cmdline;

	// go back to real user for config loads
	saved_euid = geteuid();
	seteuid( getuid() );

	Sys_ParseArgs( argc, argv );

	// no CD path
	Sys_SetDefaultCDPath( "" );

	// merge the command line, this is kinda silly
	for ( len = 1, i = 1; i < argc; i++ ) {
		len += strlen( argv[i] ) + 1;
	}
	cmdline = alloca( len );
	*cmdline = 0;
	for ( i = 1; i < argc; i++ ) {
		if ( i > 1 ) {
			strcat( cmdline, " " );
		}
		strcat( cmdline, argv[i] );
	}

	memset( eventQue, 0, sizeof( eventQue ) );
	memset( sys_packetReceived, 0, sizeof( sys_packetReceived ) );

	Sys_InitSignals();

	Com_Init( cmdline );
	NET_Init();

	Sys_ConsoleInputInit();

	fcntl( 0, F_SETFL, fcntl( 0, F_GETFL, 0 ) | FNDELAY );

	while ( 1 ) {
		usleep( 5000 );
		Com_Frame();
	}

	return 0;
}

void Sys_ShowConsole( int level, qboolean quitOnClose ) {
	(void)level;
	(void)quitOnClose;
}

void Sys_DestroyConsole( void ) {
}

void Sys_DestroySplashWindow( void ) {
}

void Sys_HideSplashWindow( void ) {
}

/* No marker file: a dedicated server may always run alongside anything. */
qboolean Sys_CheckCrashOrRerun( void ) {
	return qtrue;
}

int Sys_DeleteInstanceMarker( void ) {
	return 0;
}

unsigned Sys_LoadingKeepAlive( void ) {
	return 0;
}

void Sys_GetInfo( sysInfo_t *info ) {
	*info = sys_info;
}

qboolean Sys_ShouldReconfigure( void ) {
	return qfalse;
}

void Sys_SetConfigCvars( int configSum ) {
	(void)configSum;
}

qboolean Sys_ConfigureChecksumChanged( int checksum ) {
	(void)checksum;
	return qfalse;
}

void Sys_OutOfMemoryError( void ) {
	Sys_Error( "Out of memory" );
}
