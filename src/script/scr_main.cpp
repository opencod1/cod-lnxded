#ifdef __cplusplus
extern "C" {
#endif

#include "scr_local.h"

/* Canonical hunk counters owned by com_memory_core.c. */
extern int s_hunkTotal;

extern void FS_ClearDataForFiles( void *lowEnd, void *highEnd );
extern void *Hunk_AllocAlignInternal( int size, int align );
extern int Hunk_SetHighTempMark( void );
extern void Hunk_ClearToHighTempMark( void );
extern void *Hunk_AllocLowAlignInternal( int size, int align );
extern void *Hunk_AllocLowInternal( int size );
extern int InitOpcodeLookup();
extern int ShutdownOpcodeLookup();
extern char *Scr_AddSourceBuffer( const char *filename, const char *codeStart,
                                  const char *developerCodeStart );
extern int Scr_InitDeveloperOpcodes__Fv();
extern int Scr_InsertDeveloperOpcodes__Fv();
extern int Scr_LoadAnimTreeAtIndex__FiPFi_Pv();
extern void ScriptCompile( int parseTree, unsigned short currentFunctionRoot );
extern int ScriptParse( const char *text, int *parseTree );
extern void XModelClearData( unsigned int rangeStart, unsigned int rangeEnd );

#define HUNK_HIGH_PERM      ( hunk_high.permanent )
#define HUNK_HIGH_TEMP      ( hunk_high.temp )
#define HUNK_TOTAL          ( s_hunkTotal )
#define HUNK_LOW_PERM       ( hunk_low.permanent )

#define SCR_HANDLE( g )     ( *(unsigned short *)&(g) )

#define SCR_LOADING_SCRIPTS ( scrVarPub_loadingScripts )
#define SCR_LOADING_ANIMS   ( scrVarPub_loadingAnims )

#define SCR_SCRIPTSPOS      scrCompilePub_scriptsPos
#define SCR_LOADEDSCRIPTS   scrCompilePub_loadedScripts
#define SCR_ANIMTREES       scrAnimPub_treeRoot

#define SCR_CANONICAL_MAP_BYTES     0x20000
#define SCR_FILENAME_BUFFER_SIZE    64

void Scr_BeginLoadAnimTrees( void );
void Scr_EndLoadAnimTrees( void );
void Scr_EndLoadScripts( void );

int Scr_GetFunctionHandle( const char *filename, const char *funcname ) {
	unsigned short  canonical;
	unsigned short  fileId;
	unsigned short  fileObj;
	unsigned short  nameId;
	unsigned short  funcId;
	unsigned int    codePos;

	canonical = Scr_CreateCanonicalFilename( filename );
	fileId = FindVariable( SCR_SCRIPTSPOS, canonical );
	SL_RemoveRefToString( canonical );
	if ( !fileId ) {
		return 0;
	}

	fileObj = FindObject( fileId );
	nameId = SL_FindLowercaseString( funcname );
	if ( !nameId ) {
		return 0;
	}

	funcId = FindVariable( fileObj, nameId );
	if ( !funcId ) {
		return 0;
	}

	codePos = GetVariableValueAddress( funcId )->u.uintValue;
	if ( codePos < (unsigned int)scrVarPub_programBuffer ) {
		return 0;
	}
	if ( codePos >= (unsigned int)scrVarPub_programBuffer + (unsigned int)scrCompilePub_programLen ) {
		return 0;
	}
	return (int)( codePos - (unsigned int)scrVarPub_programBuffer );
}

void SL_BeginLoadScripts( void ) {
	Hunk_SetHighTempMark();

	scrString_canonicalMap = (unsigned short *)Hunk_AllocInternal( SCR_CANONICAL_MAP_BYTES );
	scrString_canonicalCount = 0;
}

void SL_EndLoadScripts( void ) {
	Hunk_ClearToHighTempMark();
}

unsigned short SL_TransferToCanonicalString( unsigned short handle ) {
	scrStringEntry_t   *entry = GetRefString( handle );
	unsigned short      id;

	if ( entry->flags & SCR_STRING_USER_CANONICAL ) {
		entry->refCount--;
	} else {
		entry->flags |= SCR_STRING_USER_CANONICAL;
	}

	id = scrString_canonicalMap[handle];
	if ( id ) {
		return id;
	}
	scrString_canonicalCount++;
	scrString_canonicalMap[handle] = scrString_canonicalCount;
	return scrString_canonicalCount;
}

unsigned short SL_FindCanonicalString( const char *text ) {
	return scrString_canonicalMap[ SL_FindStringOfLen( text, (unsigned int)strlen( text ) + 1 ) ];
}

void Scr_BeginLoadScripts( void ) {
	SCR_LOADING_SCRIPTS = 1;

	InitOpcodeLookup();
	Scr_InitDeveloperOpcodes__Fv();

	SCR_SCRIPTSPOS    = Scr_AllocArray();
	SCR_LOADEDSCRIPTS = Scr_AllocArray();

	scrVarPub_programBuffer = (int)Hunk_AllocLowInternal( 0 );
	scrCompilePub_programLen = 0;
	scrVarPub_endScriptBuffer = 0;

	SL_BeginLoadScripts();
	scrVarPub_fieldBuffer = NULL;

	Scr_BeginLoadAnimTrees();
}

void Scr_BeginLoadAnimTrees( void ) {
	SCR_LOADING_ANIMS = 1;
	scrAnimPub_treeCount[ xanim_activePoolSlot ] = 0;
	scrAnimPub_trees[ 128 * xanim_activePoolSlot ] = 0;

	SCR_ANIMTREES = Scr_AllocArray();
	scrAnimPub_currentTreeRoot = 0;
}

qboolean Scr_LoadScript( const char *filename ) {
	unsigned short  canonical;
	unsigned short  fileId;
	int             sourceBuf;
	int             savedSourcePos;
	const char     *savedFilename;
	void           *sourceMem;
	char            name[SCR_FILENAME_BUFFER_SIZE];
	int             parseTree;

	canonical = Scr_CreateCanonicalFilename( filename );

	if ( FindVariable( SCR_LOADEDSCRIPTS, canonical ) ) {
		SL_RemoveRefToString( canonical );
		return FindVariable( SCR_SCRIPTSPOS, canonical ) != 0 ? qtrue : qfalse;
	}

	GetVariableIndexInternal( SCR_LOADEDSCRIPTS, canonical );
	SL_RemoveRefToString( canonical );

	currentPos = 0;

	strncpy( name, canonical ? SL_ConvertToString( canonical ) : NULL,
			 SCR_FILENAME_BUFFER_SIZE );
	strncat( name, ".gsc", SCR_FILENAME_BUFFER_SIZE );

	savedSourcePos = scrCompilePub_sourceBuf;
	sourceMem = (void *)Hunk_AllocLowInternal( 0 );

	sourceBuf = (int)Scr_AddSourceBuffer( name, (const char *)sourceMem, developerCodeStart );
	if ( !sourceBuf ) {
		return qfalse;
	}

	savedFilename = (const char *)scrCompilePub_scriptfilename;
	scrAnimPub_usingTreeNames = 0;
	scrCompilePub_scriptCount = 0;
	scrCompilePub_scriptfilename = (int)name;

	ScriptParse( (const char *)sourceBuf, &parseTree );

	fileId = GetVariable( SCR_SCRIPTSPOS, canonical );
	ScriptCompile( parseTree, GetObject( fileId ) );

	scrCompilePub_scriptfilename = (int)savedFilename;
	scrCompilePub_sourceBuf = savedSourcePos;
	return qtrue;
}

void Scr_EndLoadScripts( void ) {
	SCR_LOADING_SCRIPTS = 0;
	SL_EndLoadScripts();

	ClearObject( SCR_LOADEDSCRIPTS );
	RemoveRefToObject( SCR_LOADEDSCRIPTS );
	SCR_LOADEDSCRIPTS = 0;

	ClearObject( SCR_SCRIPTSPOS );
	RemoveRefToObject( SCR_SCRIPTSPOS );
	SCR_SCRIPTSPOS = 0;

	Scr_InsertDeveloperOpcodes__Fv();
	SL_ShutdownSystem( SCR_STRING_USER_CANONICAL );
}

extern void Scr_LoadAnimTreeAtIndex( int treeIndex, void *(__cdecl *allocFn)( int ) );

void Scr_PrecacheAnimTrees( void *allocFn ) {
	int i;

	for ( i = 1; i <= scrAnimPub_treeCount[ xanim_activePoolSlot ]; i++ ) {
		Scr_LoadAnimTreeAtIndex( i, (void *(__cdecl *)( int ))allocFn );
	}
}

void Scr_EndLoadAnimTrees( void ) {
	SCR_LOADING_ANIMS = 0;

	ClearObject( SCR_ANIMTREES );
	RemoveRefToObject( SCR_ANIMTREES );
	SCR_ANIMTREES = 0;

	if ( scrAnimPub_currentTreeRoot ) {
		RemoveRefToObject( scrAnimPub_currentTreeRoot );
	}

	SL_ShutdownSystem( SCR_STRING_USER_CANONICAL );

	scrVarPub_endScriptBuffer = (int)Hunk_AllocLowInternal( 0 );
}

void Scr_FreeScripts( void ) {
	if ( SCR_LOADING_SCRIPTS ) {
		Scr_EndLoadScripts();
	}
	if ( SCR_LOADING_ANIMS ) {
		Scr_EndLoadAnimTrees();
	}

	scrVarPub_programBuffer = 0;
	scrCompilePub_programLen = 0;
	scrVarPub_endScriptBuffer = 0;
	scrCompilePub_checksum = 0;
	SCR_LOADING_SCRIPTS = 0;

	SL_ShutdownSystem( SCR_STRING_USER_SCRIPT );
	ShutdownOpcodeLookup();

	if ( scrVarPub_developerScript ) {
		if ( scrCompileGlob_devOpBuffer ) {
			free( (void *)scrCompileGlob_devOpBuffer );
			scrCompileGlob_devOpBuffer = 0;
		}
		if ( scrCompileGlob_devPatchTable ) {
			free( (void *)scrCompileGlob_devPatchTable );
			scrCompileGlob_devPatchTable = 0;
		}
	}
}

#ifdef __cplusplus
}
#endif
