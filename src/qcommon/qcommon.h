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
#ifdef DECL_ORDER_COMMON	/* decl order: common.c */
void Field_Clear( field_t *edit );
void Com_BeginRedirect( char *buffer, int buffersize, void ( *flush )( char * ) );
void Com_EndRedirect( void );
void Com_Quit_f( void );
int Com_Milliseconds( void );
qboolean Com_SafeMode( void );
void Com_ForceSafeMode( void );
void Com_SetRecommended( int restart );
void Com_Close( void );
qboolean __attribute__(( cdecl )) Com_SaveCvarsToBuffer( const char **cvarNames, int cvarCount, char *buffer, int bufferSize );
int Com_SurfaceTypeFromName( const char *name );
const char *Com_SurfaceTypeToName( int type );
int Com_AddToString( const char *src, char *msg, int len, int maxlen, int mayAddQuotes );
void Com_Shutdown( const char *finalmsg );
void Com_Restart( void );
void Com_WriteConfig_f( void );
void Com_WriteDefaults_f( void );
void Com_ShutdownDObj( void );
void __attribute__(( cdecl )) Com_FreeWeaponInfoMemory( int owner, int iSource );
void Com_SetErrorMessage( const char *errorMessage );
void Com_ParseCommandLine( char *commandLine );
qboolean Com_AddStartupCommands( void );
void Com_InitPushEvent( void );
void Com_PushEvent( sysEvent_t *event );
sysEvent_t Com_GetEvent( void );
void Com_RunAndTimeServerPacket( netadr_t *evFrom, msg_t *buf );
static void Com_Error_f( void );
static void Com_Crash_f( void );
void Com_WriteConfigToFile( const char *filename );
void Com_WriteDefaultsToFile( const char *filename );
void Com_WriteConfiguration( void );
int Com_ModifyMsec( int msec );
static void PrintMatches( const char *s );
void *Com_GetClientDObj( int handle );
void *Com_GetServerDObj( int handle );
void Com_ClientDObjCreate( void *models, unsigned short modelCount, void *tree, int handle, unsigned short scrNotifyId );
void Com_ServerDObjCreate( void *models, unsigned short modelCount, void *tree, int handle, unsigned short scrNotifyId );
void Com_SafeClientDObjFree( int handle, unsigned int releaseTree );
void Com_SafeServerDObjFree( int handle, unsigned int releaseTree );
void Com_InitDObj( void );
void * __attribute__(( cdecl )) Hunk_AllocXModelPrecache(unsigned int size);
void * __attribute__(( cdecl )) Hunk_AllocXAnimCreateTree(int size);
void * __attribute__(( cdecl )) Hunk_AllocXModelPrecacheMesh(unsigned int size);
void * __attribute__(( cdecl )) Com_XAnimCreateTree( void *anims, void *tag );
void * __attribute__(( cdecl )) MT_AllocAnimTree(int size);
void * __attribute__(( cdecl )) Com_XAnimCreateSmallTree( void *anims, void *tag );
void __attribute__(( cdecl )) Com_XAnimFreeSmallTree( void *tree );
void * __attribute__(( cdecl )) Com_GetWeaponInfoMemory( int size, int *pPrevOwner, int owner );
#endif	/* decl order: common.c */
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
#ifdef DECL_ORDER_COM_MEMORY	/* decl order: com_memory.c */
struct qtime_s;
void * __attribute__(( cdecl )) Hunk_AllocInternal( int size );
void * __attribute__(( cdecl )) Hunk_AllocLowInternal( int size );
void *Hunk_AllocAlignInternal( int size, int align );
void *Hunk_AllocLowAlignInternal( int size, int align );
int Com_HashKey( const char *string, int maxlen );
qboolean Com_FilterPath( const char *filter, const char *name, int casesensitive );
void *Z_MallocInternal( int size );
void __attribute__(( cdecl )) Z_FreeInternal( void *block );
void *Hunk_AllocateTempMemoryHighInternal( int size );
void Com_InitZoneMemory( void );
void Com_ShutdownHunkMemory( void );
void Hunk_Clear( void );
void Hunk_ClearToStart( void );
void Hunk_ClearToHighMark( void );
void Hunk_ClearToHighTempMark( void );
int Hunk_SetHighMark( void );
int Hunk_SetHighTempMark( void );
qboolean __attribute__(( cdecl )) Hunk_CheckHighMark( const void *ptr );
qboolean Hunk_HighMarkIsSet( void );
void Hunk_ClearToLowMark( void );
int Hunk_SetLowMark( void );
void *Hunk_ReallocateTempMemory( int size );
int Hunk_ClearToLowTempMark( void );
int Hunk_SetLowTempMark( void );
int Hunk_CommitTempMemory( void );
void Hunk_FreeTempMemory( void *buf );
int Hunk_ConvertTempToPermLowInternal( void );
int __attribute__(( cdecl )) Hunk_SetLowUsedInternal( int lowUsed );
void Hunk_ClearTempMemory( void );
int Hunk_ClearTempMemoryHigh( void );
int Hunk_MemoryRemaining( void );
int Com_RealTime( struct qtime_s *qtime );
void Com_TouchMemory( void );
void Com_TouchMemoryBlock_m( const void *s, const unsigned int bytes, int type );
#endif	/* decl order: com_memory.c */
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
#define com_introplayed com_introPlayed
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
#define com_hunkMeminfoRunningTotal com_hunkusedvalue
extern int com_hunkMeminfoRunningTotal;
extern int fs_checksumFeed;
extern int com_randSeed_m;
typedef struct {
	int		mark;
	int		tempMark;
	int		permanent;
	int		temp;
} hunkUsed_t;
extern int hunk_totalSize;
extern signed __int32 hunk_totalZoneSize;
extern int hunk_highMark;
extern int hunk_highUsed;
extern int hunk_highTemp;
extern int hunk_lowMark;
extern int hunk_temp_permanent;
#define fs_loadingMode com_fileAccessed
extern int fs_loadingMode;
extern int time_game, time_frontend, time_backend;

/*
=============================================================================
                        CMD
=============================================================================
*/

#ifdef DECL_ORDER_CMD	/* decl order: cmd.c */
void Cbuf_Init( void );
void Cbuf_AddText( const char *text );
void Cmd_Init( void );
void Cmd_Shutdown( void );
void Cmd_CommandCompletion( void ( *callback )( const char *s ) );
int Cmd_Argc( void );
char *Cmd_Argv( int arg );
void Cmd_ArgvBuffer( int arg, char *buffer, int bufferLength );
char *Cmd_Args( void );
void Cmd_ArgsBuffer( char *buffer, int bufferLength );
void Cmd_TokenizeString( const char *text_in );
void Cmd_Wait_f( void );
void Cbuf_InsertText( const char *text );
void Cmd_Echo_f( void );
void Cmd_List_f( void );
#endif	/* decl order: cmd.c */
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
#ifdef DECL_ORDER_CVAR	/* decl order: cvar.c */
void Cvar_Register( vmCvar_t *vmCvar, const char *varName, const char *defaultValue, int flags );
void Cvar_Update( vmCvar_t *vmCvar );
void Cvar_Set( const char *var_name, const char *value );
void Cvar_SetLatched( const char *var_name, const char *value );
void Cvar_SetValue( const char *var_name, float value );
void Cvar_Reset( const char *var_name );
void Cvar_Shutdown( void );
void Cvar_Init( void );
void Cvar_VMSet( vmCvar_t *vmCvar, const char *value );
#endif	/* decl order: cvar.c */
void Cvar_Set( const char *var_name, const char *value );
void Cvar_SetLatched( const char *var_name, const char *value );
void Cvar_SetValue( const char *var_name, float value );
void Cvar_Reset( const char *var_name );
void Cvar_VMSet( vmCvar_t *vmCvar, const char *value );
void Cvar_Register( vmCvar_t *vmCvar, const char *varName, const char *defaultValue, int flags );
void Cvar_Update( vmCvar_t *vmCvar );
void Cvar_Init( void );
void Cvar_Shutdown( void );
#ifdef DECL_ORDER_CVAR_CMDS	/* decl order: cvar_cmds.c */
float Cvar_VariableValue( const char *var_name );
int Cvar_VariableIntegerValue( const char *var_name );
char *Cvar_VariableString( const char *var_name );
void Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );
void Cvar_CommandCompletion( void ( *callback )( const char *s ) );
qboolean Cvar_Command( void );
void Cvar_WriteDefaults( fileHandle_t f );
void Cvar_WriteVariables( fileHandle_t f );
void Cvar_AddCommands( void );
void SV_SetConfig( int start, int max, int bit );
char *Cvar_InfoString( int bit );
char *Cvar_InfoString_Big( int bit );
void Cvar_InfoStringBuffer( int bit, char* buff, int buffsize );
void Cvar_SetU_f( void );
void Cvar_SetS_f( void );
void Cvar_SetA_f( void );
void Cvar_SetFromCvar_f( void );
void Cvar_Reset_f( void );
void Cvar_Dump_f( void );
#endif	/* decl order: cvar_cmds.c */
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

#ifdef DECL_ORDER_COM_FILES	/* decl order: com_files.c */
struct searchpath_s;
struct pack_s;
qboolean FS_Initialized( void );
void FS_InitFilesystem( void );
void FS_ShutdownServerPakNames( void );
void FS_ShutdownServerReferencedPaks( void );
qboolean FS_ConditionalRestart( int checksumFeed );
char **FS_ListFiles( const char *path, const char *extension, int *numfiles );
void FS_FreeFileList( char **list );
qboolean FS_LanguageHasAssets( int language );
int FS_LoadStack( void );
int FS_filelength( fileHandle_t f );
int FS_FOpenFileReadStream( const char *qpath, fileHandle_t *file, qboolean uniqueFILE );
int FS_FOpenFileRead( const char *qpath, fileHandle_t *file, qboolean uniqueFILE );
qboolean FS_TouchFile( const char *qpath );
int FS_Write( const void *buffer, int len, fileHandle_t f );
int FS_Read( void *buffer, int len, fileHandle_t f );
void FS_ForceFlush( fileHandle_t f );
void FS_ResetFiles( void );
void FS_FreeFile( void *buffer );
void FS_WriteFile( const char *qpath, const void *buffer, int size );
int FS_FTell( fileHandle_t f );
void FS_Flush( fileHandle_t f );
qboolean FS_FilenameCompare( const char *s1, const char *s2 );
void FS_ClearPakReferences( int flags );
void FS_CheckFileSystemStarted( void );
qboolean FS_UseSearchPath( struct searchpath_s *sp );
long FS_HashFileName( const char *fname, int hashSize );
fileHandle_t FS_HandleForFile( int streamed );
void FS_BuildOSPath( const char *base, const char *game, const char *qpath, char *fs_path );
void FS_Remove( const char *osPath );
qboolean FS_PakIsPure( struct pack_s *pack );
void FS_ConvertPath( char *s );
void FS_Path_f( void );
void FS_FullPath_f( void );
FILE *FS_FileForHandle( fileHandle_t f );
char *FS_ShiftedStrStr( const char *string, const char *substring, int shift );
int FS_PathCmp( const char *s1, const char *s2 );
void FS_AddNonPackFileDirectory( const char *dir, const char *ext );
#endif	/* decl order: com_files.c */
qboolean FS_Initialized( void );
void FS_InitFilesystem( void );
void FS_Restart( int checksumFeed );
qboolean FS_ConditionalRestart( int checksumFeed );
void FS_Shutdown( qboolean closemfp );
int FS_LoadStack( void );
#ifdef DECL_ORDER_FILES	/* decl order: files.c */
void FS_SetRestrictions( void );
void FS_SV_Rename( const char *from, const char *to );
const char *FS_LoadedPakNames( void );
const char *FS_LoadedPakChecksums( void );
const char *FS_LoadedPakPureChecksums( void );
const char *FS_ReferencedPakNames( void );
const char *FS_ReferencedPakChecksums( void );
void FS_AddCommands( void );
qboolean FS_SV_FileExists( const char *file );
char *FS_ShiftStr( const char *string, int shift );
int FS_Read2( void *buffer, int len, fileHandle_t f );
void FS_NewDir_f( void );
void FS_TouchFile_f( void );
void FS_RemoveCommands( void );
#endif	/* decl order: files.c */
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
static __inline short LittleShort( short l ) {
	return l;
}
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
#ifdef DECL_ORDER_MSG_MP	/* decl order: msg_mp.c */
void MSG_Init( msg_t *buf, byte *data, int length );
void MSG_WriteData( msg_t *msg, const void *data, int length );
void MSG_WriteBits( msg_t *msg, int value, int bits );
void MSG_WriteBit0( msg_t *msg );
void MSG_WriteBit1( msg_t *msg );
int MSG_WriteBitsCompress( const byte *datasrc, byte *buffdest, int bytecount );
void MSG_WriteByte( msg_t *msg, int c );
void MSG_WriteShort( msg_t *msg, int c );
void MSG_WriteLong( msg_t *msg, int c );
void MSG_WriteAngle16( msg_t *sb, float f );
void MSG_BeginReading( msg_t *msg );
int MSG_ReadBits( msg_t *msg, int bits );
int MSG_ReadBit( msg_t *msg );
int MSG_ReadBitsCompress( const byte *input, byte *outputBuf, int readsize );
int MSG_ReadByte( msg_t *msg );
int MSG_ReadShort( msg_t *msg );
int MSG_ReadLong( msg_t *msg );
char *MSG_ReadString( msg_t *msg );
char *MSG_ReadBigString( msg_t *msg );
char *MSG_ReadStringLine( msg_t *msg );
float MSG_ReadAngle16( msg_t *msg );
void MSG_ReadData( msg_t *msg, void *data, int len );
void MSG_WriteReliableCommandToBuffer( const char *pszCommand, char *pszBuffer, int iBufferSize );
void MSG_SetDefaultUserCmd( const playerState_t *ps, usercmd_t *ucmd );
void MSG_WriteDeltaEntity( msg_t *msg, const byte *from, const byte *to, qboolean force );
qboolean MSG_ReadDeltaEntity( msg_t *msg, const byte *from, byte *to, int number );
void MSG_WriteDeltaArchivedEntity( msg_t *msg, const byte *from, const byte *to, qboolean force );
qboolean MSG_ReadDeltaArchivedEntity( msg_t *msg, const byte *from, byte *to, int number );
void MSG_WriteDeltaClient( msg_t *msg, const byte *from, const byte *to, qboolean force );
qboolean MSG_ReadDeltaClient( msg_t *msg, const byte *from, byte *to, int number );
void MSG_initHuffman( void );
void MSG_WriteAngle( msg_t *sb, float f );
int MSG_ReadDeltaKeyFloat( msg_t *msg, int oldV, int bits );
__inline void MSG_WriteDeltaKey( msg_t *msg, int key, int oldV, int newV, int bits );
int MSG_ReadDeltaKey( msg_t *msg, int key, int oldV, int bits );
void MSG_WriteKey( msg_t *msg, int key, int newV, int bits );
int MSG_ReadKey( msg_t *msg, int key, int bits );
void MSG_WriteDeltaKeyByte( msg_t *msg, int key, int oldV, int newV );
int MSG_ReadDeltaKeyByte( msg_t *msg, int key, int oldV );
void MSG_WriteDeltaKeyShort( msg_t *msg, int key, int oldV, int newV );
int MSG_ReadDeltaKeyShort( msg_t *msg, int key, int oldV );
#endif	/* decl order: msg_mp.c */
void MSG_initHuffman( void );

#ifdef DECL_ORDER_VM	/* decl order: vm.c */
void VM_Init( void );
void VM_Free( vm_t *vm );
void VM_Clear( void );
vm_t *VM_Restart( vm_t *vm );
#endif	/* decl order: vm.c */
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

#ifdef DECL_ORDER_UNIX_MAIN	/* decl order: unix_main.c */
void Sys_BeginStreamedFile( fileHandle_t f, int readAhead );
void Sys_EndStreamedFile( fileHandle_t f );
int Sys_StreamedRead( void *buffer, int size, int count, fileHandle_t f );
void Sys_StreamSeek( fileHandle_t f, int offset, int origin );
void Sys_LoadingKeepAlive( void );
void Sys_Init( void );
void Sys_DeleteInstanceMarker( void );
void Sys_UnloadDll( void *dllHandle );
void Sys_Quit( void );
qboolean Sys_LowPhysicalMemory( void );
qboolean Sys_ConfigureChecksumChanged( int checksum );
qboolean Sys_ShouldReconfigure( void );
qboolean Sys_CheckCrashOrRerun( void );
qboolean Sys_CheckCD( void );
char *Sys_GetClipboardData( void );
void *Sys_GetBotLibAPI( void *parms );
void *Sys_GetBotAIAPI( void *parms );
void Sys_OutOfMemoryError( void );
void Sys_UnableToLoadDllError_m( void );
void Sys_StartProcess( char *cmdline, qboolean doexit );
void Sys_Chmod( char *file, int mode );
void Sys_QueEvent( int time, sysEventType_t type, int value, int value2, int ptrLength, void *ptr );
void Sys_BeginProfiling( void );
void Sys_In_Restart_f( void );
void tty_FlushIn( void );
void tty_Back( void );
void tty_Hide( void );
void tty_Show( void );
void Sys_ConsoleInputShutdown( void );
void Hist_Add( field_t *field );
field_t *Hist_Prev( void );
field_t *Hist_Next( void );
void Sys_DoStartProcess( char *cmdline );
void Sys_Exit( int ex );
int Sys_FileTime( char *path );
void floating_point_exception_handler( int whatever );
void Sys_InitStreamThread( void );
void Sys_ShutdownStreamThread( void );
void Sys_AppActivate( void );
void Sys_ConfigureFPU( void );
void Sys_PrintBinVersion( const char *name );
#endif	/* decl order: unix_main.c */
void Sys_Init( void );
void QDECL Sys_Error( const char *error, ... );
#ifdef DECL_ORDER_UNIX_SHARED	/* decl order: unix_shared.c */
void Sys_Mkdir( const char *path );
char *Sys_Cwd( void );
char *Sys_DefaultCDPath( void );
char *Sys_DefaultBasePath( void );
char *Sys_DefaultInstallPath( void );
void Sys_FreeFileList( char **list );
void *Sys_InitializeCriticalSection();
void Sys_EnterCriticalSection( void *ptr );
void Sys_LeaveCriticalSection( void *ptr );
char *Sys_GetCurrentUser( void );
int Sys_Milliseconds( void );
int Sys_GetProcessorId( void );
void Sys_ShowConsole( int visLevel, qboolean quitOnClose );
void Sys_SetDefaultCDPath( const char *path );
void Sys_SetDefaultInstallPath( const char *path );
void Sys_SetDefaultHomePath( const char *path );
int Sys_GetHighQualityCPU();
#endif	/* decl order: unix_shared.c */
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
#ifdef DECL_ORDER_NULL_INPUT	/* decl order: null_input.c */
void IN_Init( void );
void IN_Frame( void );
void IN_Shutdown( void );
void Sys_SendKeyEvents( void );
void IN_MouseEvent( int mstate );
void IN_Activate( qboolean active );
#endif	/* decl order: null_input.c */
void IN_Shutdown( void );
void IN_Init( void );

/*
=============================================================================
                        DECLARATIONS PENDING THEIR OWN HEADERS

    Each will move to its real header as its unit lands.
=============================================================================
*/

#ifdef DECL_ORDER_NULL_CLIENT	/* decl order: null_client.c */
void CL_InitKeyCommands( void );
void CL_Init( void );
void CL_Disconnect( qboolean showMainMenu );
void CL_Shutdown( void );
void CL_Frame( int msec );
qboolean CL_GameCommand( void );
void CL_KeyEvent( int key, int down, unsigned time );
void CL_CharEvent( int key );
void CL_MouseEvent( int dx, int dy, int time );
void CL_JoystickEvent( int axis, int value, int time );
void CL_PacketEvent( netadr_t from, msg_t *msg );
void CL_ConsolePrint( int channel, const char *txt, int msgtime, int width );
void CL_FlushMemory( void );
void CL_MapLoading( void );
void CL_ForwardCommandToServer( const char *string );
void CL_CDDialog( void );
void CL_ShutdownAll( void );
void CL_StartHunkUsers( void );
void Key_WriteBindings( fileHandle_t f );
qboolean UI_GameCommand( void );
void Key_ClearStates( void );
qboolean CL_CDKeyValidate( const char *key, const char *checksum );
#endif	/* decl order: null_client.c */
void CL_Init( void );
void CL_Shutdown( void );
void CL_Frame( int msec );
void CL_Disconnect( qboolean showMainMenu );
void CL_ShutdownCGame( void );
void CL_ShutdownUI( void );
void CL_ShutdownRef( void );
void CL_StartHunkUsers( void );
void CL_CDDialog( void );
void CL_ShutdownAll( void );
void CL_MapLoading( void );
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
#ifdef DECL_ORDER_SV_GAME_MP	/* decl order: sv_game_mp.c */
struct gentity_s;
struct svEntity_t;
qboolean SV_GameCommand( void );
int SV_NumForGentity( struct gentity_s *gent );
struct gentity_s *SV_GentityNum( int num );
playerState_t *SV_GameClientNum( int clientNum );
struct svEntity_t *SV_SvEntityForGentity( struct gentity_s *gent );
struct gentity_s *SV_GEntityForSvEntity( struct svEntity_t *svEnt );
void SV_ShutdownGameProgs( void );
void SV_RestartGameProgs( int matchState );
qboolean SV_inPVS( const vec3_t p1, const vec3_t p2 );
void SV_GameSendServerCommand( int clientNum, int reliable, const char *command );
void SV_GameDropClient( int clientNum, const char *reason );
void SV_SetBrushModel( struct gentity_s *gent );
qboolean SV_inPVSIgnorePortals( const vec3_t p1, const vec3_t p2 );
void SV_AdjustAreaPortalState( struct gentity_s *gent, qboolean open );
qboolean SV_EntityContact( const vec3_t mins, const vec3_t maxs, struct gentity_s *gent, int capsule );
void SV_GetServerinfo( char *buffer, int bufferSize );
void *SV_Hunk_AllocInternal( int size );
void *SV_Hunk_AllocLowInternal( int size );
void *SV_Hunk_AllocAlignInternal( int size, int align );
void *SV_Hunk_AllocLowAlignInternal( int size, int align );
void *SV_Hunk_AllocateTempMemoryInternal( int size );
void SV_Hunk_FreeTempMemoryInternal( void *buf );
void SV_LocateGameData( struct gentity_s *gEnts, int numGEntities, int sizeofGEntity, playerState_t *clients, int sizeofGameClient );
void SV_GetUsercmd( int clientNum, usercmd_t *cmd );
void SV_DObjDumpInfo( int gentNum );
qboolean SV_DObjCreateSkelForBone( int entityNum, int boneIndex );
qboolean SV_DObjIsSkelUpToDate( int entityNum, const int *partBits );
int SV_DObjGetHierarchyBits_m( int entityNum, int boneIndex, int *partBits );
int SV_DObjCalcAnim( int entityNum, void *partBits );
void SV_DObjCalcSkel( int entityNum, void *partBits );
int SV_DObjNumParts( int entityNum );
int SV_DObjGetPartIndex( int entityNum, const char *partName );
void *SV_DObjGetSkelBase( int entityNum );
void SV_DObjDisplayAnim( int entityNum );
void *SV_DObjGetSkelEnd( int entityNum );
qboolean SV_DObjSetRotTransIndex( int entityNum, const int *partBits, int boneIndex );
qboolean SV_DObjSetControlRotTransIndex( int entityNum, const int *partBits, int boneIndex );
void SV_MatrixTransformVector43( const vec3_t in, const float m[], vec3_t out );
void SV_DObjDebugDrawBounds_m( int entityNum );
#endif	/* decl order: sv_game_mp.c */
void SV_ShutdownGameProgs( void );
void SV_Frame( int msec );
void SV_PacketEvent( netadr_t from, msg_t *msg );
#ifdef DECL_ORDER_SV_INIT_MP	/* decl order: sv_init_mp.c */
void SV_FinalMessage( const char *message );
void SV_GetConfigstring( unsigned int index, char *buffer, int bufferSize );
const char *SV_GetConfigstringConstPtr_m( int index );
const char *SV_GetConfigstringConst( int start, int max, const char *key );
void SV_SetConfigValueForKey( int start, int max, const char *key, const char *value );
void SV_SetUserinfo( int index, const char *userinfo );
void SV_GetUserinfo( int index, char *buffer, int bufferSize );
void SV_InitArchivedSnapshot( void );
void SV_CreateBaseline( void );
void SV_BoundMaxClients( int minimum );
void SV_ClearServer( void );
void SV_EnableArchivedSnapshot( qboolean enable );
void SV_FreeClients( void );
#endif	/* decl order: sv_init_mp.c */
void SV_SetConfigValueForKey( int start, int max, const char *key, const char *value );

void NET_Init( void );
#ifdef DECL_ORDER_NET_CHAN_MP	/* decl order: net_chan_mp.c */
void NET_SendPacket( netsrc_t sock, int length, const void *data, netadr_t to );
qboolean NET_CompareAdr( netadr_t a, netadr_t b );
qboolean NET_CompareBaseAdr( netadr_t a, netadr_t b );
qboolean NET_IsLocalAddress( netadr_t adr );
const char *NET_AdrToString( netadr_t a );
qboolean NET_GetLoopPacket( netsrc_t sock, netadr_t *net_from, msg_t *net_message );
void NetProf_AddPacket( netProfileStream_t *pStream, int iSize, int bFragment );
void Netchan_Init( int qport );
void Netchan_Setup( netsrc_t sock, netchan_t *chan, netadr_t adr, int qport );
void NetProf_NewSendPacket( netchan_t *chan, int iSize, int bFragment );
void NetProf_NewRecievePacket( netchan_t *chan, int iSize, int bFragment );
void Net_DumpProfile_f( void );
void NET_SendLoopPacket( netsrc_t sock, int length, const void *data, netadr_t to );
#endif	/* decl order: net_chan_mp.c */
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

#ifndef GAMEDLL
typedef struct scr_animtree_s {
	void           *anims;
} scr_animtree_t;
#endif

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
#ifndef DECL_ORDER_XANIM
extern int xanim_activePoolSlot;
#endif
extern int xmodel_animCheck;
extern int xmodel_enforceExist;

extern char cl_cdkey[34];
extern char cl_cdkeychecksum[10];
extern int cl_cdkeyZero;
extern cvar_t *cl_language;
extern int cl_connectedToPureServer;
extern int g_currentAsian;
#define fs_ignoreLocalized fs_ignoreLozalized
extern cvar_t *fs_ignoreLocalized;
extern int fs_numServerPaks;
extern int fs_serverPaks[];

#endif  /* __QCOMMON_H__ */
