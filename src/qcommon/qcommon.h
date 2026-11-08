/*
 * qcommon.h -- shared engine declarations for Call of Duty 1.1.
 */

#ifndef __QCOMMON_H__
#define __QCOMMON_H__

#include "../universal/q_shared.h"
#include "cm_public.h"

#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <math.h>

#ifndef QDECL
#define QDECL
#endif

#ifndef NULL
#define NULL ( (void *)0 )
#endif

/*
=============================================================================
                        LIMITS
=============================================================================
*/

#define MAX_QPATH               64
#define MAX_OSPATH              256
#define MAX_NAME_LENGTH         32
#define MAX_NETNAME             36

#define MAX_STRING_CHARS        1024
#define MAX_STRING_TOKENS       256
#define MAX_TOKEN_CHARS         1024

#define MAX_INFO_STRING         1024
#define MAX_INFO_KEY            1024
#define MAX_INFO_VALUE          1024
#define BIG_INFO_STRING         8192
#define BIG_INFO_KEY            8192
#define BIG_INFO_VALUE          8192

#define MAX_CMD_LINE            1024
#define MAX_CMD_BUFFER          16384

#define MAX_CLIENTS             64
#define GENTITYNUM_BITS         10
#define MAX_GENTITIES           ( 1 << GENTITYNUM_BITS )
#define ENTITYNUM_NONE          ( MAX_GENTITIES - 1 )
#define ENTITYNUM_WORLD         ( MAX_GENTITIES - 2 )
#define MAX_RELIABLE_COMMANDS   64
#define MAX_DOWNLOAD_WINDOW     8
#define MAX_CHALLENGES          1024
#define MAX_BPS_WINDOW          20
#define PACKET_BACKUP           32
#define PACKET_MASK             ( PACKET_BACKUP - 1 )

#define MAX_JOYSTICK_AXIS       6
#define MAX_FOUND_FILES         0x1000
#define FILE_HASH_SIZE          256

/* M_PI moved to universal/q_shared.h with the vector primitives. */

#define PORT_ANY                -1
#define PORT_SERVER             0x7120
#define PORT_MASTER             20510
#define PORT_AUTHORIZE          20500

#define S_COLOR_WHITE           "^7"
#define Q_IsColorString( p )    ( p && *( p ) == '^' && *( ( p ) + 1 ) && *( ( p ) + 1 ) != '^' )

#define CG_CONSOLE_COMMAND      2
#define GAME_CONSOLE_COMMAND    11
#define UI_CONSOLE_COMMAND      11
#define UI_SET_ACTIVE_MENU      7

typedef enum { EXEC_NOW, EXEC_INSERT, EXEC_APPEND } cbufExec_t;

typedef struct cmd_s {
	byte    *data;
	int maxsize;
	int cursize;
} cmd_t;

typedef struct vm_s vm_t;

/*
=============================================================================

						COMMANDS

=============================================================================
*/

typedef void ( *xcommand_t )( void );

/*
=============================================================================

						NETWORKING

=============================================================================
*/
enum
{
	MAX_PACKETLEN = 0x578,
	MAX_MSGLEN    = 0x4000,
	FRAGMENT_SIZE = 0x514,
	FRAGMENT_BIT  = 0x80000000,
};

typedef enum netadrtype_t
{
	NA_BOT           = 0x0,
	NA_BAD           = 0x1,
	NA_LOOPBACK      = 0x2,
	NA_BROADCAST     = 0x3,
	NA_IP            = 0x4,
	NA_IPX           = 0x5,
	NA_BROADCAST_IPX = 0x6,
} netadrtype_t;

typedef enum netsrc_t
{
	NS_CLIENT = 0x0,
	NS_SERVER = 0x1,
} netsrc_t;

typedef struct netadr_t
{
	netadrtype_t type;
	byte ip[4];
	byte ipx[10];
	unsigned short port;
} netadr_t;

typedef struct msg_t
{
	qboolean overflowed;
	byte            *data;
	int maxsize;
	int cursize;
	int readcount;
	int bit;
} msg_t;

typedef struct netProfilePacket_t
{
	int iTime;
	int iSize;
	int bFragment;
} netProfilePacket_t;

typedef struct netProfileStream_t
{
	netProfilePacket_t packets[60];
	int iCurrPacket;
	int iBytesPerSecond;
	int iLastBPSCalcTime;
	int iCountedPackets;
	int iCountedFragments;
	int iFragmentPercentage;
	int iLargestPacket;
	int iSmallestPacket;
} netProfileStream_t;

typedef struct netProfileInfo_t
{
	netProfileStream_t send;
	netProfileStream_t receive;
} netProfileInfo_t;

typedef struct netchan_t
{
	netsrc_t sock;
	int dropped;                    // between last packet and previous
	netadr_t remoteAddress;
	int qport;                      // qport value to write when transmitting
	int incomingSequence;
	int outgoingSequence;
	int fragmentSequence;
	int fragmentLength;
	byte fragmentBuffer[MAX_MSGLEN];
	qboolean unsentFragments;
	int unsentFragmentStart;
	int unsentLength;
	byte unsentBuffer[MAX_MSGLEN];
	netProfileInfo_t *pProf;
} netchan_t;
typedef struct netField_t
{
	const char      *name;
	int offset;
	int bits;
} netField_t;
extern const netField_t stateFields[];

/*
=============================================================================

						HUFFMAN

=============================================================================
*/

enum
{
	NYT           = 0x100,      // not yet transmitted
	INTERNAL_NODE = 0x101,
};

typedef struct node_t
{
	struct node_t   *left, *right, *parent;
	struct node_t   *next, *prev;
	struct node_t   **head;
	int weight;
	int symbol;
} node_t;

typedef struct huff_t
{
	int blocNode;
	int blocPtrs;
	node_t          *tree;
	node_t          *lhead;
	node_t          *ltail;
	node_t          *loc[NYT + 1];
	node_t          **freelist;
	node_t nodeList[768];
	node_t          *nodePtrs[768];
} huff_t;

typedef struct huffman_t
{
	huff_t compressor;
	huff_t decompressor;
} huffman_t;
/*
=============================================================================

						SHARED / MATH

=============================================================================
*/

typedef enum sysEventType_t
{
	SE_NONE          = 0x0,
	SE_KEY           = 0x1,
	SE_CHAR          = 0x2,
	SE_MOUSE         = 0x3,
	SE_JOYSTICK_AXIS = 0x4,
	SE_CONSOLE       = 0x5,
	SE_PACKET        = 0x6,
} sysEventType_t;

typedef struct sysEvent_t
{
	int evTime;
	sysEventType_t evType;
	int evValue;
	int evValue2;
	int evPtrLength;                // bytes of data pointed to by evPtr
	void            *evPtr;         // this must be manually freed if not NULL
} sysEvent_t;

typedef struct field_t
{
	int cursor;
	int scroll;
	int widthInChars;
	int widthInPixels;
	float charWidth;
	float charHeight;
	int fixedWidth;
	char buffer[256];
} field_t;
typedef struct lump_t
{
	int filelen;
	int fileofs;
} lump_t;

/*
=============================================================================

						VIRTUAL MACHINE

=============================================================================
*/

typedef struct statmonitor_s
{
	int endtime;
	void            *material;
} statmonitor_t;

enum
{
	MAX_LOGFILENAMESIZE = 0x400,
};

/*
=============================================================================
                        COMMON
=============================================================================
*/

void QDECL Com_Printf( const char *fmt, ... );
void QDECL Com_DPrintf( const char *fmt, ... );
void QDECL Com_Error( int code, const char *fmt, ... );
void Com_PrintMessage( int channel, const char *msg );
void Com_BeginRedirect( char *buffer, int buffersize, void ( *flush )( char * ) );
void Com_EndRedirect( void );

void Cod1_InstallHangWatchdog( void );
void Cod1_HangWatchdogTick( void );
void Cod1_HangWatchdogNote( const char *msg );

void Com_Init( char *commandLine );
void Com_Frame( void );
void Com_Shutdown( const char *finalmsg );
void Com_Close( void );
void Com_Restart( void );
void Com_Quit_f( void );

extern const char *com_quitReason;
void Com_ErrorCleanup( void );
void Com_SetErrorMessage( const char *errorMessage );
void Com_CleanupSkeletons( void );

void Com_ParseCommandLine( char *commandLine );
qboolean Com_SafeMode( void );
void Com_ForceSafeMode( void );
void Com_StartupVariable( const char *match );
qboolean Com_AddStartupCommands( void );

void Com_InitJournaling( void );
void Com_InitPushEvent( void );
void Com_PushEvent( sysEvent_t *event );
sysEvent_t Com_GetEvent( void );
sysEvent_t Com_GetRealEvent( void );
int Com_EventLoop( void );
int Com_Milliseconds( void );
int Com_ModifyMsec( int msec );

void Com_WriteConfiguration( void );
void Com_WriteConfigToFile( const char *filename );
void Com_WriteDefaultsToFile( const char *filename );
void Com_WriteConfig_f( void );
void Com_WriteDefaults_f( void );

int Com_ConfigureChecksum( const char *data, int len );
static qboolean Com_ConfigureFileChanged( void );
void Com_SetRecommended( int restart );

void Com_ReadCDKey( const char *filename );
void Com_AppendCDKey( const char *filename );
void Com_WriteCDKey( const char *filename, const char *cdkey, const char *checksum );

void Info_Print( const char *s );
void Field_Clear( field_t *edit );
void Field_CompleteCommand( field_t *field );

void Com_Memset( void *dest, int val, size_t count );
void Com_Memcpy( void *dest, const void *src, size_t count );
qboolean Com_Filter( const char *filter, const char *name, int casesensitive );
qboolean Com_FilterPath( const char *filter, const char *name, int casesensitive );

void *Z_MallocInternal( int size );
char *CopyStringInternal( const char *in );
void *Hunk_AllocateTempMemoryInternal( int size );
void Hunk_ClearToStart( void );
void Hunk_Clear( void );
void Com_InitHunkMemory( void );

unsigned Com_BlockChecksum( void *buffer, int length );
unsigned Com_BlockChecksumKey( void *buffer, int length, int key );

void *Com_GetClientDObj( int handle );
void *Com_GetServerDObj( int handle );
void Com_InitDObj( void );

/* TWO DIFFERENT LIMITS.
 *
 * The 64 entries above MAX_GENTITIES are weapon viewmodel slots: the cgame
 * creates them during "LOADING... - items" at handle MAX_GENTITIES + weapon
 * index, and frees/recreates one of them on every weapon change. */
#define MAX_DOBJS 1024
#define MAX_CLIENT_DOBJS ( MAX_GENTITIES + 64 )
extern unsigned short com_clientDObjHandles[MAX_CLIENT_DOBJS];
extern unsigned short com_serverDObjHandles[MAX_DOBJS];
extern byte com_dobjAllocBits[MAX_DOBJS / 4];
extern int com_dobjLastIndex;
extern byte com_dobjPool[];

extern cvar_t   *com_developer;
extern cvar_t   *com_dedicated;
extern cvar_t   *com_speeds;
extern cvar_t   *com_timescale;
extern cvar_t   *com_fixedtime;
extern cvar_t   *com_viewlog;
extern cvar_t   *com_maxfps;
extern cvar_t   *com_logfile;
extern cvar_t   *com_statmon;
extern cvar_t   *com_journal;
extern cvar_t   *com_sv_running;
extern cvar_t   *com_cl_running;
extern cvar_t   *com_introplayed;
extern cvar_t   *com_animCheck;
extern int com_frameTime;
extern int com_frameNumber;
extern qboolean com_errorEntered;
extern qboolean com_fullyInitialized;
extern qboolean com_animCheckCached;
extern int com_skelTimeStamp;
extern int com_skelInvalidated;
extern int com_skelInvalidated2;
extern cvar_t *com_shortversion;
extern cvar_t *com_version;
extern cvar_t *sv_paused;
extern cvar_t *cl_paused;
extern int com_safemode;
extern int com_dobjInited;
extern int dobj_defaultTracePartRemapHandle;
extern int com_hunkMeminfoRunningTotal;
extern int fs_checksumFeed;
extern int com_randSeed_m;
typedef struct {
	int		mark;
	int		tempMark;
	int		permanent;
	int		temp;
} hunkUsed_t;
extern hunkUsed_t hunk_high;
extern hunkUsed_t hunk_low;
extern int hunk_totalSize;
extern signed __int32 hunk_totalZoneSize;
extern int hunk_highMark;
extern int hunk_highUsed;
extern int hunk_highTemp;
extern int hunk_lowMark;
extern int hunk_temp_permanent;
extern int fs_loadingMode;
extern int time_game, time_frontend, time_backend;

/*
=============================================================================
                        CMD
=============================================================================
*/

void Cbuf_Init( void );
void Cbuf_AddText( const char *text );
void Cbuf_InsertText( const char *text );
void Cbuf_ExecuteText( int exec_when, const char *text );
void Cbuf_Execute( void );

void Cmd_Init( void );
void Cmd_Shutdown( void );
void Cmd_AddCommand( const char *cmd_name, xcommand_t function );
void Cmd_RemoveCommand( const char *cmd_name );
void Cmd_CommandCompletion( void ( *callback )( const char *s ) );
int Cmd_Argc( void );
char *Cmd_Argv( int arg );
void Cmd_ArgvBuffer( int arg, char *buffer, int bufferLength );
char *Cmd_Args( void );
void Cmd_ArgsBuffer( char *buffer, int bufferLength );
void Cmd_TokenizeString( const char *text_in );
void Cmd_ExecuteString( const char *text );

/*
=============================================================================
                        CVAR
=============================================================================
*/

cvar_t *Cvar_Get( const char *var_name, const char *var_value, int flags );
cvar_t *Cvar_Set2( const char *var_name, const char *value, qboolean force );
cvar_t *Cvar_FindVar( const char *var_name );
void Cvar_Set( const char *var_name, const char *value );
void Cvar_SetLatched( const char *var_name, const char *value );
void Cvar_SetValue( const char *var_name, float value );
void Cvar_Reset( const char *var_name );
void Cvar_VMSet( vmCvar_t *vmCvar, const char *value );
void Cvar_Register( vmCvar_t *vmCvar, const char *varName, const char *defaultValue, int flags );
void Cvar_Update( vmCvar_t *vmCvar );
void Cvar_Init( void );
void Cvar_Shutdown( void );
void Cvar_AddCommands( void );

float Cvar_VariableValue( const char *var_name );
int Cvar_VariableIntegerValue( const char *var_name );
char *Cvar_VariableString( const char *var_name );
void Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );
void Cvar_CommandCompletion( void ( *callback )( const char *s ) );
void Cvar_SetCheatState( void );
qboolean Cvar_Command( void );
void Cvar_WriteVariables( fileHandle_t f );
void Cvar_WriteDefaults( fileHandle_t f );
char *Cvar_InfoString( int bit );
char *Cvar_InfoString_Big( int bit );
void Cvar_InfoStringBuffer( int bit, char *buff, int buffsize );
void Com_CvarDump( int channel );
void SV_SetConfig( int start, int max, int bit );

extern cvar_t   *cvar_vars;
extern cvar_t   *cvar_cheats;
extern int cvar_modifiedFlags;
extern cvar_t cvar_indexes[];
extern int cvar_numIndexes;

/*
=============================================================================
                        FILESYSTEM
=============================================================================
*/

qboolean FS_Initialized( void );
void FS_InitFilesystem( void );
void FS_Restart( int checksumFeed );
qboolean FS_ConditionalRestart( int checksumFeed );
void FS_Shutdown( qboolean closemfp );
int FS_LoadStack( void );
void FS_AddCommands( void );
void FS_RemoveCommands( void );

int FS_FOpenFileRead( const char *qpath, fileHandle_t *file, qboolean uniqueFILE );
int FS_FOpenFileReadStream( const char *qpath, fileHandle_t *file, qboolean uniqueFILE );
fileHandle_t FS_FOpenFileWrite( const char *filename );
fileHandle_t FS_FOpenTextFileWrite( const char *filename );
fileHandle_t FS_FOpenFileAppend( const char *filename );
int FS_FOpenFileByMode( const char *qpath, fileHandle_t *f, fsMode_t mode );
void FS_FCloseFile( fileHandle_t f );
int FS_Read( void *buffer, int len, fileHandle_t f );
int FS_Read2( void *buffer, int len, fileHandle_t f );
int FS_Write( const void *buffer, int len, fileHandle_t f );
void QDECL FS_Printf( fileHandle_t f, const char *fmt, ... );
int FS_Seek( fileHandle_t f, int offset, int origin );
int FS_FTell( fileHandle_t f );
void FS_Flush( fileHandle_t f );
void FS_ForceFlush( fileHandle_t f );
int FS_filelength( fileHandle_t f );
int FS_ReadFile( const char *qpath, void **buffer );
void FS_FreeFile( void *buffer );
void FS_WriteFile( const char *qpath, const void *buffer, int size );
void FS_ResetFiles( void );
void FS_CopyFile( char *fromOSPath, char *toOSPath );
qboolean FS_CreatePath( char *OSPath );

char **FS_ListFiles( const char *path, const char *extension, int *numfiles );
void FS_FreeFileList( char **list );
int FS_GetFileList( const char *path, const char *extension, char *listbuf, int bufsize );
int FS_GetModList( char *listbuf, int bufsize );

qboolean FS_SV_FileExists( const char *file );
fileHandle_t FS_SV_FOpenFileWrite( const char *filename );
int FS_SV_FOpenFileRead( const char *filename, fileHandle_t *fp );
void FS_SV_Rename( const char *from, const char *to );

void FS_PureServerSetLoadedPaks( const char *pakSums, const char *pakNames );
void FS_PureServerSetReferencedPaks( const char *pakSums, const char *pakNames );
void FS_ShutdownServerPakNames( void );
void FS_ShutdownServerReferencedPaks( void );
void FS_ClearPakReferences( int flags );
void FS_Path_f( void );
void FS_FullPath_f( void );
void FS_Dir_f( void );
void FS_NewDir_f( void );
void FS_TouchFile_f( void );

/*
=============================================================================
                        Q_SHARED  (universal/q_shared.c)
=============================================================================
*/

float Com_Clamp( float min, float max, float value );
char *Com_SkipPath( char *pathname );
void Com_StripExtension( const char *in, char *out );
void Com_StripFilename( char *in, char *out );
void Com_DefaultExtension( char *path, int maxSize, const char *extension );
void Com_BeginParseSession( const char *name );
void Com_EndParseSession( void );
void Com_ResetParseSessions( void );
char *Com_Parse( char **data_p );
#ifndef GAMEDLL
char *Com_ParseExt( char **data_p, qboolean allowLineBreaks );
#endif
qboolean Com_BitCheck( const int array[], int bitNum );
void Com_BitSet( int array[], int bitNum );
void Com_BitClear( int array[], int bitNum );

void Swap_Init( void );
short BigShort( short l );
short LittleShort( short l );
int BigLong( int l );
static __inline int LittleLong( int l ) {
	return l;
}
float BigFloat( float l );
static __inline float LittleFloat( float l ) {
	return l;
}

int Q_isprint( int c );
int Q_islower( int c );
int Q_isupper( int c );
int Q_isalpha( int c );
int Q_isnumeric( int c );
int Q_isalphanumeric( int c );
int Q_isnamechar( int c );
char *Q_strrchr( const char *string, int c );
void Q_strncpyz( char *dest, const char *src, int destsize );
int Q_stricmpn( const char *s1, const char *s2, int n );
int Q_strncmp( const char *s1, const char *s2, int n );
int Q_stricmp( const char *s1, const char *s2 );
char *Q_strlwr( char *s1 );
char *Q_strupr( char *s1 );
void Q_strcat( char *dest, int size, const char *src );
char *Q_CleanStr( char *string );
char Q_CleanCharacter( char c );
int Q_strncasecmp( char *s1, char *s2, int n );
int Q_strcasecmp( char *s1, char *s2 );
int Q_vsnprintf( char *dest, size_t size, const char *fmt, va_list ap );
int QDECL Com_sprintf( char *dest, int size, const char *fmt, ... );
char *QDECL va( char *format, ... );
float *tv( float x, float y, float z );

char *Info_ValueForKey( const char *s, const char *key );
void Info_NextPair( const char **head, char *key, char *value );
void Info_RemoveKey( char *s, const char *key );
void Info_RemoveKey_Big( char *s, const char *key );
qboolean Info_Validate( const char *s );
void Info_SetValueForKey( char *s, const char *key, const char *value );
void Info_SetValueForKey_Big( char *s, const char *key, const char *value );

float GetLeanFraction( float f );
float UnGetLeanFraction( float f );
void AddLeanToPosition( float *pos, float yaw, float leanFrac, float leanDist, float scale );
void OrientationPosToWorldPos( const float *orient, const float *pos, float *out );
void OrientationDirToWorldDir( const float *orient, const float *dir, float *out );
void OrientationPosFromWorldPos( const float *orient, const float *worldPos, float *out );
void OrientationDirFromWorldDir( const float *orient, const float *worldDir, float *out );

int Com_SurfaceTypeFromName( const char *name );
const char *Com_SurfaceTypeToName( int type );
int Com_AddToString( const char *src, char *msg, int len, int maxlen, int mayAddQuotes );

/*
=============================================================================
                        PARSER, NOISE, HUFFMAN, MD4, VM
=============================================================================
*/

#ifndef GAMEDLL
extern parseInfo_t *parseInfo;   /* the active parse session */
extern parseInfo_t  *parseInfo;
#endif

void Com_NoiseInit( void );
float GetNoiseValue( int x, int y, int z, int t );
double Com_NoiseGet4f( float x, float y, float z, float t );

void Huff_Init( huffman_t *huff );
void Huff_Compress( msg_t *mbuf, int offset );
void Huff_Decompress( msg_t *mbuf, int offset );
void Huff_addRef( huff_t *huff, byte ch );
int Huff_Receive( node_t *node, int *ch, byte *fin );
void Huff_offsetReceive( node_t *node, int *ch, byte *fin, int *offset );
void Huff_transmit( huff_t *huff, int ch, byte *fout );
void Huff_offsetTransmit( huff_t *huff, int ch, byte *fout, int *offset );
void Huff_putBit( int bit, byte *fout, int *offset );
int Huff_getBit( byte *fin, int *offset );
extern qboolean msgInit;
void MSG_initHuffman( void );

void VM_Init( void );
vm_t *VM_Create( const char *module, int ( *systemCalls )( int * ) );
vm_t *VM_Restart( vm_t *vm );
void VM_Free( vm_t *vm );
void VM_Clear( void );
int QDECL VM_Call( vm_t *vm, int callnum, ... );
extern vm_t     *currentVM;

char *getBuildNumber( void );

void StatMon_Warning( int type, int duration, const char *materialName );
void StatMon_GetStatsArray( const statmonitor_t **array, int *count );
void StatMon_Reset( void );

void Sys_Init( void );
void QDECL Sys_Error( const char *error, ... );
int Sys_Milliseconds( void );
sysEvent_t Sys_GetEvent( void );
void Sys_ShowConsole( int level, qboolean quitOnClose );
void Sys_OutOfMemoryError( void );
qboolean Sys_ShouldReconfigure( void );
void Sys_SetConfigCvars( int configSum );
int Sys_GetVideoRam( void );	/* bytes, 0 when unknown -- the MB figure is sys_vidMBValue */
int Sys_GetSystemRam( void );
double Sys_GetCPUSpeed( void );
qboolean Sys_ConfigureChecksumChanged( int checksum );
qboolean Sys_CheckCrashOrRerun( void );
void Sys_DestroySplashWindow( void );
void Sys_HideSplashWindow( void );
void Sys_DestroyConsole( void );
extern unsigned __int32 sys_timeBase;
extern signed __int32 sys_timeBaseInit;
extern cvar_t *sys_cpuMHz;
extern cvar_t *sys_sysMB;
extern cvar_t *sys_vidMB;
typedef struct {
	double  cpuMHz;
	int     sysMB;
	int     vidMB;
} sysInfo_t;
extern sysInfo_t sys_info;
#define sys_cpuMHzValue sys_info.cpuMHz
#define sys_sysMBValue sys_info.sysMB
#define sys_vidMBValue sys_info.vidMB
void Sys_GetInfo( sysInfo_t *info );
extern int sys_hasSSE;
extern int sys_monkeySpank;
void Sys_DeleteInstanceMarker( void );
void Sys_ShutdownTimer( void );
qboolean Sys_IsLANAddress( netadr_t adr );
char *Sys_DefaultCDPath( void );
char *Sys_DefaultBasePath( void );
char *Sys_DefaultHomePath( void );
char *Sys_DefaultInstallPath( void );
char *Sys_Cwd( void );
char **Sys_ListFiles( const char *directory, const char *extension, const char *filter, int *numfiles, int wantsubs );
void Sys_FreeFileList( char **list );
void *Sys_LoadDll( const char *name, char *fqpath, int ( **entryPoint )( int, ... ), int ( *systemcalls )( int, ... ) );
char *SEH_LocalizeTextMessage( const char *text, const char *type, int flag );
void SEH_UpdateLanguageInfo( void );
void Sys_Print( const char *msg );
void IN_Shutdown( void );
void IN_Init( void );

/*
=============================================================================
                        DECLARATIONS PENDING THEIR OWN HEADERS

    Each will move to its real header as its unit lands.
=============================================================================
*/

void CL_Init( void );
void CL_Shutdown( void );
void CL_Frame( int msec );
void CL_Disconnect( qboolean showMainMenu );
void CL_ShutdownCGame( void );
void CL_ShutdownUI( void );
void CL_ShutdownRef( void );
void CL_StartHunkUsers( void );
void CL_CDDialog( void );
void CL_ConsolePrint( int channel, const char *txt, int msgtime, int width );
void CL_ConsoleFixPosition( void );
void CL_PacketEvent( netadr_t from, msg_t *msg );
void CL_KeyEvent( int key, int down, unsigned time );
void CL_CharEvent( int key );
void CL_MouseEvent( int dx, int dy, int time );
void CL_JoystickEvent( int axis, int value, int time );
void CL_ForwardCommandToServer( const char *string );
qboolean CL_CDKeyValidate( const char *key, const char *checksum );

void CL_AddDebugLine( const float *start, const float *end, const float *color,
					  int depthTest, int duration, int fromServer );
/* The other two of the same family, declared here for the same reason.
    */
void CL_AddDebugString( const float *origin, const float *color, float scale,
						const char *text, int fromServer );
void CL_FlushDebugData( int fromServer );
void CL_SetupForNewServerMap( const char *mapname, const char *gametype );
void CIN_CloseAllVideos( void );
void Key_WriteBindings( fileHandle_t f );
void Key_Bind_f( void );
void Key_Unbind_f( void );
void Key_UnbindAll_f( void );
void Key_Bindlist_f( void );

void SV_Init( void );
void SV_Shutdown( const char *finalmsg );
void SV_ShutdownGameProgs( void );
void SV_Frame( int msec );
void SV_PacketEvent( netadr_t from, msg_t *msg );
void SV_SetConfigValueForKey( int start, int max, const char *key, const char *value );

void NET_Init( void );
qboolean NET_GetLoopPacket( netsrc_t sock, netadr_t *net_from, msg_t *net_message );
void Netchan_Init( int qport );
/* net_chan_mp.c */
extern cvar_t *net_profile;
extern cvar_t *net_showprofile;
extern cvar_t *net_lanauthorize;
extern int net_iProfilingOn;
void MSG_Init( msg_t *buf, byte *data, int length );
int MSG_ReadBits( msg_t *msg, int bits );
#define CONFIG_MP_NAME      "config_mp_server.cfg"
#define SAFEMODE_MP_NAME    "safemode_mp_server.cfg"
#define CONSOLE_MP_LOG_NAME "console_mp_server.log"

void MSG_BeginReading( msg_t *msg );
void *Hunk_AllocInternal( int size );
void *Hunk_AllocLowInternal( int size );
void Com_InitZoneMemory( void );
void CL_InitKeyCommands( void );
void FS_CheckFileSystemStarted( void );
void Sys_StreamSeek( fileHandle_t f, int offset, int origin );
int XAnimSetUser( int slot );
void MSG_WriteData( msg_t *msg, const void *data, int length );
void MSG_WriteShort( msg_t *msg, int c );
void MSG_WriteLong( msg_t *msg, int c );
int MSG_ReadShort( msg_t *msg );
int MSG_ReadLong( msg_t *msg );
void Hunk_FreeTempMemory( void *buf );
void Z_FreeInternal( void *block );
#define Z_Free  Z_FreeInternal
#ifndef GAMEDLL
void Com_SkipRestOfLine( char **data_p );
#endif

void Scr_Init( int developer, int developerScript );
void Scr_Shutdown( void );

extern vm_t     *vm;

extern vm_t     *cgvm;
extern vm_t     *uivm;
extern void     *s_hunkData;
extern fileHandle_t com_journalDataFile;

#ifndef GAMEDLL
#include "../client_mp/cl_static.h"
#endif

/* server_t sv: server_mp/server.h, defined in server_mp/sv_main_mp.c. */
typedef enum { SS_DEAD, SS_LOADING, SS_GAME } serverState_t;
/* server_mp/sv_main_mp.c; the client's renderer-import table takes their addresses */
extern cvar_t *sv_gametype;
extern cvar_t *sv_hostname;
extern cvar_t *sv_maxRate;
extern int xanim_activePoolSlot;
extern int xmodel_animCheck;
extern int xmodel_enforceExist;

extern char cl_cdkey[34];
extern char cl_cdkeychecksum[10];
extern int cl_cdkeyZero;
extern cvar_t *cl_language;
extern int cl_connectedToPureServer;
extern int g_currentAsian;
extern cvar_t *fs_ignoreLocalized;
extern int fs_numServerPaks;
extern int fs_serverPaks[];

#endif  /* __QCOMMON_H__ */
