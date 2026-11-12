#ifdef __cplusplus
extern "C" {
#endif

#include "../qcommon/qcommon.h"
#include "scr_local.h"

#include <malloc.h>

#define scrCompilePub_scriptsAvailable  scrVarPub_developer
#define scrCompileGlob_codegenMode      developer_script_int
#define scrCompileGlob_lastOpcodePos    scrCompileGlob_lastOpcodePos
#define scrCompilePub_developerBufPos   developerCodeStart
#define scrCompileGlob_codeRelocStart   scrCompileGlob_codeRelocStart
#define scrVarPub_programBuffer         scrVarPub_programBuffer
#define scrCompilePub_programLen        scrCompilePub_programLen
#define scrParserPub_sourceBuf          scrCompilePub_sourceBuf
#define scrParserPub_scriptfilename     scrCompilePub_scriptfilename

#define SCR_CODEGEN_INTERN          0
#define SCR_CODEGEN_RELOCATE        1
#define SCR_CODEGEN_DISCARD         2

#define scrVmPub_terminal_error     scrVmPub_terminal_error
#define scrVmGlob_inparamcount      scrVmGlob_funcCount
#define scrVmGlob_callStack         scrVmGlob_callStack

extern void *Hunk_AllocateTempMemoryHighInternal( int size );
extern char *SEH_GetLocalizedString_m( const char *name );
extern void  Sys_OutOfMemoryPrep( void );
extern qboolean Scr_IsInOpcodeMemory( const char *pos );

__declspec( dllimport ) int __stdcall MessageBoxA( void *wnd, const char *text,
												   const char *caption,
												   unsigned int type );
#define SCR_MB_ICONHAND     0x10u

#define SCR_SOURCEPOS_TABLE_COUNT       2
#define SCR_SOURCEPOS_INITIAL_CAPACITY  0x10000
#define SCR_SOURCEFILE_INITIAL_CAPACITY 0x10
#define SCR_SAVEDSOURCE_NONE            (-1)

#define ERR_SCRIPT  6

typedef struct scrSourcePosRecord_s {
	const char     *codePos;
	unsigned int    sourcePosIndex;
	unsigned int    sourcePosCount;
	int             profileTime;
} scrSourcePosRecord_t;

typedef struct scrSourceFile_s {
	const char     *codeStart[2];
	char           *name;
	char           *source;
	int             sourceLen;
} scrSourceFile_t;

typedef struct scrSavedSource_s {
	char           *source;
	int             sourceLen;
} scrSavedSource_t;

int scrCompileGlob_lastOpcodePos;
static scrSourcePosRecord_t *scrParser_posTable[SCR_SOURCEPOS_TABLE_COUNT];
static unsigned int          scrParser_posCapacity[SCR_SOURCEPOS_TABLE_COUNT];
static unsigned int          scrParser_posCount[SCR_SOURCEPOS_TABLE_COUNT];

static unsigned int         *scrParser_sourcePosPool = NULL;
int scrCompilePub_sourceBuf = 0;
int scrCompilePub_scriptfilename = 0;
static unsigned int          scrParser_poolCapacity;
static unsigned int          scrParser_poolCount;
static unsigned int          scrParser_sourceFileCapacity;
static unsigned int          scrParser_sourceFileCount;

static const char           *scrParser_lastCodePos;
static unsigned int          scrParser_lastCodePosCount;

static scrSourceFile_t      *scrParser_sourceFiles = NULL;

static scrSavedSource_t     *scrParser_savedSource = NULL;
static int                   scrParser_savedSourceCount = SCR_SAVEDSOURCE_NONE;

typedef void ( *scrSourceIO_t )( void *buffer, int len );

void InitOpcodeLookup( void ) {
	int     i;

	if ( !scrCompilePub_scriptsAvailable ) {
		return;
	}

	for ( i = 0; i < SCR_SOURCEPOS_TABLE_COUNT; i++ ) {
		scrParser_posCapacity[i] = SCR_SOURCEPOS_INITIAL_CAPACITY;
		scrParser_posCount[i]    = 0;
		scrParser_posTable[i]    = (scrSourcePosRecord_t *)
			Z_MallocInternal( scrParser_posCapacity[i] * sizeof( scrSourcePosRecord_t ) );
		memset( scrParser_posTable[i], 0, scrParser_posCapacity[i] * sizeof( scrSourcePosRecord_t ) );
	}

	scrParser_poolCapacity = SCR_SOURCEPOS_INITIAL_CAPACITY;
	scrParser_poolCount    = 0;
	scrParser_sourcePosPool = (unsigned int *)
		Z_MallocInternal( scrParser_poolCapacity * sizeof( unsigned int ) );

	scrParser_lastCodePos      = NULL;
	scrParser_lastCodePosCount = 0;

	scrParser_sourceFileCapacity = SCR_SOURCEFILE_INITIAL_CAPACITY;
	scrParser_sourceFileCount    = 0;
	scrParser_sourceFiles = (scrSourceFile_t *)
		Z_MallocInternal( scrParser_sourceFileCapacity * sizeof( scrSourceFile_t ) );
}

void ShutdownOpcodeLookup( void ) {
	int     i;

	for ( i = 0; i < SCR_SOURCEPOS_TABLE_COUNT; i++ ) {
		if ( scrParser_posTable[i] ) {
			Z_Free( scrParser_posTable[i] );
			scrParser_posTable[i] = NULL;
		}
	}

	if ( scrParser_sourcePosPool ) {
		Z_Free( scrParser_sourcePosPool );
		scrParser_sourcePosPool = NULL;
	}

	if ( scrParser_sourceFiles ) {
		for ( i = 0; (unsigned int)i < scrParser_sourceFileCount; i++ ) {
			Z_Free( scrParser_sourceFiles[i].name );
		}
		Z_Free( scrParser_sourceFiles );
		scrParser_sourceFiles = NULL;
	}

	if ( scrParser_savedSource ) {
		for ( i = 0; i < scrParser_savedSourceCount; i++ ) {
			if ( scrParser_savedSource[i].source ) {
				Z_Free( scrParser_savedSource[i].source );
			}
		}
		Z_Free( scrParser_savedSource );
		scrParser_savedSourceCount = SCR_SAVEDSOURCE_NONE;
		scrParser_savedSource      = NULL;
	}
}

void AddOpcodePos( unsigned int sourcePos ) {
	unsigned int            tableIndex;
	scrSourcePosRecord_t   *newTable;
	unsigned int           *newPool;

	if ( !scrCompilePub_scriptsAvailable ) {
		return;
	}
	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_DISCARD ) {
		return;
	}

	tableIndex = ( scrCompileGlob_codegenMode == SCR_CODEGEN_RELOCATE );

	/* count == capacity on growth, so copying count entries is the old capacity */
	if ( scrParser_posCount[tableIndex] >= scrParser_posCapacity[tableIndex] ) {
		scrParser_posCapacity[tableIndex] *= 2;
		newTable = (scrSourcePosRecord_t *)Z_MallocInternal(
			(int)( scrParser_posCapacity[tableIndex] * sizeof( scrSourcePosRecord_t ) ) );
		memset( newTable, 0, scrParser_posCapacity[tableIndex] * sizeof( scrSourcePosRecord_t ) );
		Com_Memcpy( newTable, scrParser_posTable[tableIndex],
					scrParser_posCount[tableIndex] * sizeof( scrSourcePosRecord_t ) );
		Z_Free( scrParser_posTable[tableIndex] );
		scrParser_posTable[tableIndex] = newTable;
	}

	if ( scrParser_poolCount >= scrParser_poolCapacity ) {
		scrParser_poolCapacity *= 2;
		newPool = (unsigned int *)Z_MallocInternal(
			(int)( scrParser_poolCapacity * sizeof( unsigned int ) ) );
		Com_Memcpy( newPool, scrParser_sourcePosPool,
					scrParser_poolCount * sizeof( unsigned int ) );
		Z_Free( scrParser_sourcePosPool );
		scrParser_sourcePosPool = newPool;
	}

	if ( (const char *)scrCompileGlob_lastOpcodePos == scrParser_lastCodePos ) {
		scrParser_posCount[tableIndex]--;
	} else {
		scrParser_lastCodePosCount = 0;
		scrParser_lastCodePos = (const char *)scrCompileGlob_lastOpcodePos;
		scrParser_posTable[tableIndex][ scrParser_posCount[tableIndex] ].sourcePosIndex =
			scrParser_poolCount;
	}

	if ( scrCompileGlob_codegenMode != SCR_CODEGEN_RELOCATE ) {
		scrParser_posTable[0][ scrParser_posCount[0] ].codePos = scrParser_lastCodePos;
	} else {
		scrParser_posTable[1][ scrParser_posCount[1] ].codePos = scrParser_lastCodePos
			+ ( (int)scrCompilePub_developerBufPos - scrCompileGlob_codeRelocStart );
	}

	scrParser_sourcePosPool[ scrParser_posTable[tableIndex][ scrParser_posCount[tableIndex] ].sourcePosIndex
							 + scrParser_lastCodePosCount ] = sourcePos;

	scrParser_posCount[tableIndex]++;
	scrParser_lastCodePosCount++;
	scrParser_poolCount++;
}

static unsigned int GetPrevSourcePos( const char *codePos, int offset ) {
	unsigned int    tableIndex;
	int             low;
	int             high;
	int             middle;

	tableIndex = !Scr_IsInOpcodeMemory( codePos );

	low  = 0;
	high = (int)scrParser_posCount[tableIndex] - 1;

	while ( low <= high ) {
		middle = ( low + high ) / 2;
		if ( codePos > scrParser_posTable[tableIndex][middle].codePos ) {
			low = middle + 1;
			if ( low == (int)scrParser_posCount[tableIndex]
			  || codePos <= scrParser_posTable[tableIndex][low].codePos ) {
				return scrParser_sourcePosPool[
					scrParser_posTable[tableIndex][middle].sourcePosIndex + offset ];
			}
		} else {
			high = middle - 1;
		}
	}

	return 0;
}

int Scr_HasSourceFiles( void ) {
	return scrCompilePub_scriptsAvailable;
}

void Scr_SaveSource( scrSourceIO_t write ) {
	unsigned int    i;

	write( &scrParser_sourceFileCount, 4 );

	for ( i = 0; i < scrParser_sourceFileCount; i++ ) {
		write( &scrParser_sourceFiles[i].sourceLen, 4 );
		if ( scrParser_sourceFiles[i].sourceLen > 0 ) {
			write( scrParser_sourceFiles[i].source, scrParser_sourceFiles[i].sourceLen );
		}
	}
}

void Scr_LoadSource( scrSourceIO_t read ) {
	int     i;

	read( &scrParser_savedSourceCount, 4 );
	scrParser_savedSource = (scrSavedSource_t *)Z_MallocInternal(
		scrParser_savedSourceCount * (int)sizeof( scrSavedSource_t ) );

	for ( i = scrParser_savedSourceCount - 1; i >= 0; i-- ) {
		read( &scrParser_savedSource[i].sourceLen, 4 );

		if ( scrParser_savedSource[i].sourceLen > 0 ) {
			scrParser_savedSource[i].source =
				(char *)Z_MallocInternal( (unsigned int)scrParser_savedSource[i].sourceLen );
			read( scrParser_savedSource[i].source, scrParser_savedSource[i].sourceLen );
		} else {
			scrParser_savedSource[i].source = NULL;
		}
	}
}

void Scr_SkipSource( scrSourceIO_t read ) {
	int     count;
	int     i;
	int     sourceLen;

	read( &count, 4 );
	for ( i = count - 1; i >= 0; i-- ) {
		read( &sourceLen, 4 );
		if ( sourceLen > 0 ) {
			read( NULL, sourceLen );
		}
	}
}

static scrSourceFile_t *Scr_GetNewSourceBuffer( void ) {
	scrSourceFile_t    *newFiles;
	int                 index;

	if ( scrParser_sourceFileCount >= scrParser_sourceFileCapacity ) {
		scrParser_sourceFileCapacity *= 2;
		newFiles = (scrSourceFile_t *)Z_MallocInternal(
			(int)( scrParser_sourceFileCapacity * sizeof( scrSourceFile_t ) ) );
		Com_Memcpy( newFiles, scrParser_sourceFiles,
					scrParser_sourceFileCount * sizeof( scrSourceFile_t ) );
		Z_Free( scrParser_sourceFiles );
		scrParser_sourceFiles = newFiles;
	}

	index = scrParser_sourceFileCount;
	newFiles = &scrParser_sourceFiles[ index ];
	scrParser_sourceFileCount = index + 1;
	return newFiles;
}

char *Scr_AddSourceBuffer( const char *filename, const char *codeStart,
						   const char *developerCodeStart ) {
	fileHandle_t f;
	int sourceLen;
	const char *source;
	char *dest;
	char *tracked;
	char *trackedSource;
	char *sourceBuf;
	unsigned int nameLen;
	int i;
	char c;
	scrSourceFile_t *record;
	int size;

	if ( scrParser_savedSource ) {
		scrParser_savedSourceCount--;
		sourceLen = scrParser_savedSource[ scrParser_savedSourceCount ].sourceLen;
		if ( sourceLen < 0 ) {
			goto missing;
		}

		sourceBuf = (char *)Hunk_AllocateTempMemoryHighInternal( sourceLen + 1 );
		source = scrParser_savedSource[ scrParser_savedSourceCount ].source;
		dest = sourceBuf;
		for ( i = 0; i < sourceLen; i++ ) {
			c = *source++;
			*dest = c;
			if ( !c ) {
				*dest = '\n';
			}
			dest++;
		}
		*dest = '\0';

		if ( scrParser_savedSource[ scrParser_savedSourceCount ].source ) {
			Z_Free( scrParser_savedSource[ scrParser_savedSourceCount ].source );
		}
	} else {
		sourceLen = FS_FOpenFileByMode( filename, &f, FS_READ );
		if ( sourceLen < 0 ) {
			goto missing;
		}

		sourceBuf = (char *)Hunk_AllocateTempMemoryHighInternal( sourceLen + 1 );
		FS_Read( sourceBuf, sourceLen, f );
		sourceBuf[sourceLen] = '\0';
		FS_FCloseFile( f );
	}

	if ( !scrParser_sourceFiles ) {
		scrParserPub_sourceBuf = 0;
		return sourceBuf;
	}

	/* nameLen counts the terminator; the size is worked out before the call */
	nameLen = strlen( filename ) + 1;
	size = nameLen + sourceLen + 2;
	tracked = (char *)Z_MallocInternal( size );
	strcpy( tracked, filename );
	trackedSource = tracked + nameLen;

	source = sourceBuf;
	dest = trackedSource;
	for ( i = 0; i <= sourceLen; i++ ) {
		c = *source++;
		if ( c != '\n' ) {
			*dest = c;
		} else {
			*dest = '\0';
		}
		dest++;
	}

	record = Scr_GetNewSourceBuffer();
	record->codeStart[0]       = codeStart;
	record->codeStart[1]       = developerCodeStart;
	record->name               = tracked;
	record->source             = trackedSource;
	record->sourceLen          = sourceLen;

	scrParserPub_sourceBuf = (int)trackedSource;
	return sourceBuf;

missing:
	if ( scrParser_sourceFiles ) {
		record = Scr_GetNewSourceBuffer();
		record->codeStart[0]       = NULL;
		record->codeStart[1]       = NULL;
		record->name               = NULL;
		record->source             = NULL;
		record->sourceLen          = -1;
	}
	return NULL;
}

static void PrintSourcePos( const char *filename, const char *source,
							unsigned int sourcePos ) {
	const char     *lineStart;
	int             line;
	int             lineLen;
	int             column;
	int             i;
	char           *buffer;
	char            c;
	char           *caret;

	lineStart = source;
	line      = 1;

	for ( ; sourcePos; sourcePos-- ) {
		if ( !*source ) {
			lineStart = source + 1;
			line++;
		}
		source++;
	}

	lineLen = strlen( lineStart );
	buffer = (char *)_alloca( lineLen + 1 );
	for ( i = 0; i <= lineLen; i++ ) {
		c = lineStart[i];
#ifdef __cplusplus
		buffer[i] = ( c == '\t' ) ? ' ' : c;
#else
		c = ( c == '\t' ) ? ' ' : c;
		buffer[i] = c;
#endif
	}

	Com_Printf( "(file '%s'%s, line %d)\n",
				filename,
				scrParser_savedSource ? " (savegame)" : "",
				line );
	Com_Printf( "%s\n", buffer );

	column = source - lineStart;
	caret = (char *)_alloca( column + 2 );
	Com_Memset( caret, ' ', column );
	caret[column]     = '*';
	caret[column + 1] = '\0';
	Com_Printf( "%s\n", caret );
}

void Scr_PrintPrevCodePos( const char *codePos, int offset ) {
	int                 isDeveloper;
	int                 i;

	if ( !scrCompilePub_scriptsAvailable ) {
		Com_Printf( "@ %d\n", (int)( codePos - (const char *)scrVarPub_programBuffer ) );
		return;
	}

	isDeveloper = !Scr_IsInOpcodeMemory( codePos );

	for ( i = (int)scrParser_sourceFileCount - 1; i > 0; i-- ) {
		if ( scrParser_sourceFiles[i].codeStart[isDeveloper]
			 && scrParser_sourceFiles[i].codeStart[isDeveloper] < codePos ) {
			break;
		}
	}

	PrintSourcePos( scrParser_sourceFiles[i].name, scrParser_sourceFiles[i].source,
					GetPrevSourcePos( codePos, offset ) );
}

void QDECL CompileError( unsigned int sourcePos, const char *format, ... ) {
	char        buffer[1024];
	va_list     argptr;

	Com_Printf( "\n" );
	Com_Printf( "******* script compile error *******\n" );

	va_start( argptr, format );
	vsprintf( buffer, format, argptr );
	va_end( argptr );

	if ( !scrCompilePub_scriptsAvailable ) {
		Com_Printf( "%s\n", buffer );
	} else {
		Com_Printf( "%s: ", buffer );
		PrintSourcePos( (const char *)scrParserPub_scriptfilename,
						(const char *)scrParserPub_sourceBuf, sourcePos );
	}
	Com_Printf( "************************************\n" );
	Com_Error( ERR_DROP, "\x15script compile error\n(see console for details)" );
}

void QDECL CompileError2( const char *codePos, const char *format, ... ) {
	char        buffer[1024];
	va_list     argptr;

	Com_Printf( "\n" );
	Com_Printf( "******* script compile error *******\n" );

	va_start( argptr, format );
	vsprintf( buffer, format, argptr );
	va_end( argptr );

	Com_Printf( "%s: ", buffer );
	Scr_PrintPrevCodePos( codePos, 0 );
	Com_Printf( "************************************\n" );
	Com_Error( ERR_DROP, "\x15script compile error\n(see console for details)" );
}

void RuntimeError( const char *codePos, int offset, const char *message,
				   const char *dialogMessage ) {
	int             i;

	if ( !scrCompilePub_scriptsAvailable && !scrVmPub_terminal_error ) {
		return;
	}

	Com_Printf( "\n" );
	Com_Printf( "******* script runtime error *******\n" );
	Com_Printf( "%s: ", message );
	Scr_PrintPrevCodePos( codePos, offset );

	for ( i = scrVmGlob_inparamcount - 1; i >= 0; i-- ) {
		Com_Printf( "called from:\n" );
		Scr_PrintPrevCodePos( ( (const char **)&scrVmGlob_callStack )[i], 0 );
	}
	Com_Printf( "************************************\n" );

	Com_Error( scrVmPub_terminal_error ? ERR_DROP : ERR_SCRIPT,
			   "\x15script runtime error\n(see console for details)%s%s",
			   dialogMessage ? "\n" : "", dialogMessage ? dialogMessage : "" );
}

#ifdef __cplusplus
}
#endif
