/*
 * unix/unix_local.h -- functions the unix platform units share with each other.
 * The engine-facing Sys_* / NET_* API is declared in qcommon/qcommon.h.
 */

#ifndef __UNIX_LOCAL_H__
#define __UNIX_LOCAL_H__

#include "../qcommon/qcommon.h"

struct sockaddr;

/* engine functions with no shared header (qcommon/net_chan_mp.c, universal/com_files.c) */
const char *NET_AdrToString( netadr_t a );
void FS_BuildOSPath( const char *base, const char *game, const char *qpath, char *fs_path );

/* unix_main.c */
extern qboolean stdin_active;
void Sys_Exit( int ex ) __attribute__(( noreturn ));
void Sys_ConsoleInputInit( void );
void Sys_ConsoleInputShutdown( void );
char *Sys_ConsoleInput( void );
void Sys_Print( const char *msg );

/* unix_main.c */
void Sys_StartProcess( char *cmdline, qboolean doexit );
void Sys_DoStartProcess( char *cmdline );

/* unix_net.c */
qboolean Sys_GetPacket( netadr_t *net_from, msg_t *net_message );
char *NET_ErrorString( void );
qboolean Sys_StringToSockaddr( const char *s, struct sockaddr *sadr );
void NET_Shutdown( void );
void Sys_ShowIP( void );

/* universal/com_memory.c */
void Com_ShutdownHunkMemory( void );

/* unix_shared.c */
void Sys_SetDefaultCDPath( const char *path );
char *Sys_GetCurrentUser( void );
void Sys_Mkdir( const char *path );

/* null/null_input.c */
void IN_Frame( void );
void Sys_SendKeyEvents( void );

#endif /* __UNIX_LOCAL_H__ */
