#include "qcommon.h"
#include "../renderer/tr_public.h"

vm_t    *cgvm;
vm_t    *uivm;

clientStatic_t      cls;
clientConnection_t  clc;
refexport_t         re;
refimport_t         ri;
int                 cl_connectedToPureServer;
int                 scr_updatingScreen;
extern char         cl_cdkeychecksum[10];   /* qcommon/common.c */
cvar_t  *cl_shownet;
cvar_t  *cl_language;
cvar_t  *cl_languagetranslate;
cvar_t  *cl_languagewarnings;
cvar_t  *cl_languagewarningsaserrors;
cvar_t  *cl_languagesavailable;
cvar_t  *fx_count;
cvar_t  *fx_cull;
cvar_t  *fx_debug;
cvar_t  *fx_debugBolt;
cvar_t  *fx_draw;
cvar_t  *fx_enable;
cvar_t  *fx_freeze;

void CL_Init( void ) {
	cl_shownet = Cvar_Get( "cl_shownet", "0", CVAR_TEMP );
	cl_language = Cvar_Get( "cl_language", "0", CVAR_ARCHIVE );
}

void CL_Shutdown( void ) {
}

void CL_Frame( int msec ) {
	(void)msec;
}

void CL_Disconnect( qboolean showMainMenu ) {
	(void)showMainMenu;
}

#ifndef DEDICATED
void CL_ShutdownAll( void ) {
}
#endif

void CL_ShutdownRef( void ) {
}

void CL_ShutdownCGame( void ) {
}

void CL_ShutdownUI( void ) {
}

#ifndef DEDICATED
void CL_FlushMemory( void ) {
}
#endif

void CL_StartHunkUsers( void ) {
}

#ifndef DEDICATED
void CL_MapLoading( void ) {
}
#endif

void CL_ForwardCommandToServer( const char *string ) {
	(void)string;
}

void CL_ConsolePrint( int channel, const char *txt, int msgtime, int width ) {
	(void)channel; (void)txt; (void)msgtime; (void)width;
}

void CL_ConsoleFixPosition( void ) {
}

void CL_PacketEvent( netadr_t from, msg_t *msg ) {
	(void)from; (void)msg;
}

void CL_KeyEvent( int key, int down, unsigned time ) {
	(void)key; (void)down; (void)time;
}

void CL_CharEvent( int key ) {
	(void)key;
}

void CL_MouseEvent( int dx, int dy, int time ) {
	(void)dx; (void)dy; (void)time;
}

void CL_JoystickEvent( int axis, int value, int time ) {
	(void)axis; (void)value; (void)time;
}

void CL_InitKeyCommands( void ) {
}

void Key_WriteBindings( fileHandle_t f ) {
	(void)f;
}

#ifndef DEDICATED
void Key_Bind_f( void ) {
}
#endif

#ifndef DEDICATED
void Key_Bindlist_f( void ) {
}
#endif

#ifndef DEDICATED
void Key_Unbind_f( void ) {
}
#endif

#ifndef DEDICATED
void Key_UnbindAll_f( void ) {
}
#endif

qboolean CL_CDKeyValidate( const char *key, const char *checksum ) {
	(void)key; (void)checksum;
	return qtrue;
}

#ifndef DEDICATED
void CL_Netchan_PrintProfileStats( qboolean bPrintToConsole ) {
	(void)bPrintToConsole;
}
#endif

#ifndef DEDICATED
void CIN_CloseAllVideos( void ) {
}
#endif

/* the server's debug-draw requests are drawn by the client; nobody here */
void CL_AddDebugLine( const float *start, const float *end, const float *color,
					  int depthTest, int duration, int fromServer ) {
	(void)start; (void)end; (void)color;
	(void)depthTest; (void)duration; (void)fromServer;
}

void CL_AddDebugString( const float *origin, const float *color, float scale,
						const char *text, int fromServer ) {
	(void)origin; (void)color; (void)scale; (void)text; (void)fromServer;
}

void CL_FlushDebugData( int fromServer ) {
	(void)fromServer;
}

qboolean CL_GameCommand( void ) {
	return qfalse;
}

qboolean UI_GameCommand( void ) {
	return qfalse;
}

void CL_CDDialog( void ) {
}
