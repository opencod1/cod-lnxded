/*
 * Private interface for the CoD1 GSC script VM (script/scr_*).
 */

#ifndef __SCR_LOCAL_H__
#define __SCR_LOCAL_H__

#include "../qcommon/qcommon.h"

/*
 * ---------------------------------------------------------------------------
 * ---------------------------------------------------------------------------
 *
 * A buddy allocator over a fixed 512 KiB arena of 8-byte blocks.  Every script
 * allocation is identified by a 16-bit block index, which is what makes a
 * script string or variable handle fit in a word.
 *
 * Free blocks of each power-of-two bucket live in a treap: ordered by block
 * index (searched by the implicit centre/span bisection of [0,65536)) and
 * heap-ordered by MT_GetScore, which prefers blocks that keep the arena
 * coalescible.
 */

#define SCR_MT_BLOCK_COUNT      0x10000     /* 65536 blocks */
#define SCR_MT_BLOCK_SIZE       8
#define SCR_MT_MAX_BUCKET       16
#define SCR_MT_BUCKET_COUNT     (SCR_MT_MAX_BUCKET + 1)
#define SCR_MT_LOOKUP_COUNT     256
#define SCR_MT_MAX_ALLOC_SIZE   0x10000

typedef struct scrMemNode_s {
	unsigned short  left;
	unsigned short  right;
	unsigned short  payload[2];
} scrMemNode_t;

typedef union scrMemBlock_u {
	scrMemNode_t        node;
} scrMemBlock_t;

void            MT_Init( void );
unsigned short  MT_AllocIndex( int size, int type );
void            MT_FreeIndex( unsigned short blockIndex, unsigned int size );
void           *MT_Alloc( int size, int type );
void            MT_Free( void *p, unsigned int size );
qboolean        MT_Realloc( int oldSize, int newSize );
void            MT_DumpTree( void );
int             Scr_GetStringUsage( void );

/*
 * ---------------------------------------------------------------------------
 * ---------------------------------------------------------------------------
 *
 * Every string the VM has ever seen is interned exactly once in the memory
 * tree and referred to by its 16-bit block index ("string handle").  A 16384
 * entry open-addressed table with an intrusive free list maps hash -> handle.
 *
 * Slot 0 is not a hash bucket: slot0.linkAndFlags is the head of the free-slot
 * list and slot0.stringHandle its tail.  A slot's two flag bits mean:
 *
 *   0x8000  occupied, and this slot is the head of its hash chain
 *   0x4000  occupied, chained off some other slot's hash
 *   0x0000  free -- linkAndFlags/stringHandle are the free list's next/prev
 */

#define SCR_STRING_HASH_SLOT_COUNT      16384
#define SCR_STRING_HASH_SLOT_MASK       0x3FFF
#define SCR_STRING_HASH_LINK_MASK       0x3FFF
#define SCR_STRING_HASH_FLAGS_MASK      0xC000
#define SCR_STRING_HASH_OCCUPIED        0x8000
#define SCR_STRING_HASH_CHAINED         0x4000
#define SCR_STRING_HASH_EMPTY           0x0000
#define SCR_STRING_HASH_FIRST_SLOT      1
#define SCR_STRING_HASH_MULTIPLIER      31
#define SCR_STRING_HASH_SHORT_LIMIT     0x100
#define SCR_STRING_ENTRY_HEADER_SIZE    4
#define SCR_STRING_FORMAT_BUFFER_SIZE   128
#define SCR_STRING_CANONICAL_LIMIT      0x400

/* usage masks -- the "user" argument of SL_GetString and friends */
#define SCR_STRING_USER_SCRIPT          1
#define SCR_STRING_USER_CANONICAL       2

typedef struct scrStringEntry_s {
	unsigned short  refCount;
	unsigned char   sizeByte;
	unsigned char   flags;
	char            text[1];        /* runs on into the following blocks */
} scrStringEntry_t;

typedef struct scrStringHashSlot_s {
	unsigned short  linkAndFlags;
	unsigned short  stringHandle;
} scrStringHashSlot_t;

void            SL_Init( void );
const char     *SL_ConvertToString( unsigned short handle );
unsigned short  SL_ConvertFromString( const char *text );
unsigned short  SL_FindStringOfLen( const char *text, unsigned int size );
unsigned short  SL_FindString( const char *text );
unsigned short  SL_FindCanonicalString( const char *text );   /* scr_main.cpp */
unsigned short  SL_FindLowercaseString( const char *text );
unsigned short  SL_GetStringOfLen( const char *text, unsigned char user,
								   unsigned int size, int type );
unsigned short  SL_GetString_( const char *text, unsigned char user, int type );
unsigned short  SL_GetString( const char *text, unsigned char user );
unsigned short  SL_GetLowercaseStringOfLen( const char *text, unsigned char user,
											unsigned int size, int type );
unsigned short  SL_GetLowercaseString_( const char *text, unsigned char user,
										int type );
unsigned short  SL_GetLowercaseString( const char *text, unsigned char user );
void            SL_AddRefToString( unsigned short handle );
void            SL_RemoveRefToString( unsigned short handle );
void            SL_RemoveRefToStringOfLen( unsigned short handle,
										   unsigned int size );
void            SL_TransferRefToString( unsigned short handle,
										unsigned char usage );
void            SL_FreeString( unsigned short handle, const char *text,
							   unsigned int size );
void            SL_ShutdownSystem( unsigned char usage );
void            Scr_SetString( unsigned short *slot, unsigned short value );
unsigned short  Scr_AllocString( const char *text );
unsigned short  SL_GetStringForFloat( float value );
unsigned short  SL_GetStringForInt( int value );
unsigned short  SL_GetStringForVector( const float *v );
void            CreateCanonicalFilename( char *dest, const char *source,
										 int maxLength );
unsigned short  Scr_CreateCanonicalFilename( const char *filename );

/*
 * ---------------------------------------------------------------------------
 * ---------------------------------------------------------------------------
 * A bump allocator on top of the hunk's temp-memory region.  The compiler uses
 * it for the parse tree, which is thrown away wholesale after each GSC file.
 */

extern int      currentPos;

void            TempMemoryReset( void );
void           *TempMalloc( int len );
void            TempMemorySetPos( void *pos );

/*
 * ---------------------------------------------------------------------------
 * ---------------------------------------------------------------------------
 *
 * Two parallel fixed arrays of 65536 entries, and everything in the VM is a
 * 16-bit index into them.
 *
 * The 4-byte entry is the HANDLE and the 12-byte entry is the NODE.  Almost
 * every public entry point deals in node indices; the hash table and the
 * sibling lists deal in handle indices.  Handle h names node
 * scrVarIndirections[h].id, and the mapping is only the identity until
 * MakeVariableExternal swaps a pair to unhook a variable from its bucket
 * without moving the node its value lives in.
 *
 *   node.status  bits 0-4   variable type (scrVarType_t)
 *                bits 5-6   hash occupancy, see VAR_STAT_* below
 *                bits 8-31  the variable's NAME, which is one of
 *                             0x00000-0x0FFFF  a string handle
 *                             0x10000-0x1FFFF  0x10000 + an object node index
 *                             anything else    an array subscript, folded by
 *                                              GetInternalVariableIndex
 *                           For an ENTITY node it is the class number instead.
 *
 * The word pair at node +0x00/+0x02 is packed: what each half means depends
 * on the node's type, and the free list overlays both of them.  See the VAR_*
 * accessors in scr_variable.cpp, which name every use at its offset.
 *
 * Node 0 is not a variable.  It is the free list sentinel: node0.hashNext is
 * the head and node0.u.halfword.lo the tail, and a zero handle is what every
 * Find* entry point returns for "not present".
 *
 * The 0x60 occupancy field is what makes a node's +0x08 link unambiguous:
 *
 *   VAR_STAT_FREE      0x00  on the free list; +0x08 next free, +0x00 prev free
 *   VAR_STAT_CHAINED   0x20  a collision cell interposed in a bucket's chain
 *   VAR_STAT_HEAD      0x40  occupies its own hash bucket; +0x08 chains on
 *   VAR_STAT_EXTERNAL  0x60  in no bucket at all; +0x08 is its own handle
 */

#define VARIABLELIST_SIZE       0x10000      /* nodes and handles alike */

typedef enum {
	VAR_UNDEFINED       = 0,
	VAR_STRING          = 1,
	VAR_ISTRING         = 2,     /* "localized string" */
	VAR_VECTOR          = 3,
	VAR_FLOAT           = 4,
	VAR_INTEGER         = 5,
	VAR_CODEPOS         = 6,
	VAR_OBJECT          = 7,
	VAR_KEYVALUE        = 8,     /* "key/value": a builtin entity field */
	VAR_FUNCTION        = 9,
	VAR_STACK           = 10,
	VAR_ANIMATION       = 11,
	/* 12 and up are object nodes rather than values */
	VAR_THREAD          = 12,
	VAR_ENTITY          = 13,
	VAR_STRUCT          = 14,
	VAR_ARRAY           = 15,
	VAR_DEADTHREAD      = 16,
	VAR_DEADENTITY      = 17,
	VAR_DEADOBJECT      = 18,

	VAR_TYPE_COUNT      = 19
} scrVarType_t;

#define VAR_STATUS_TYPE_MASK    0x0000001Fu
#define VAR_STATUS_STAT_MASK    0x00000060u
#define VAR_STATUS_NAME_SHIFT   8

#define VAR_STAT_FREE           0x00000000u
#define VAR_STAT_CHAINED        0x00000020u
#define VAR_STAT_HEAD           0x00000040u
#define VAR_STAT_EXTERNAL       0x00000060u

/* name-space boundaries, see the node.status comment above */
#define VAR_NAME_OBJECT_BASE    0x00010000u
#define VAR_NAME_OBJECT_LIMIT   0x00020000u
#define VAR_NAME_INDEX_BIAS     0x00800000u
#define VAR_NAME_INDEX_MASK     0x00FFFFFFu

typedef union VariableUnion_u {
	int                 intValue;
	unsigned int        uintValue;
	float               floatValue;
	unsigned short      stringValue;
	const float        *vectorValue;
	const char         *codePosValue;
	void               *pointerValue;
	struct {
		unsigned short  lo;
		unsigned short  hi;
	}                   halfword;
} VariableUnion;

/* Pause-root storage has a DWORD read view and a WORD handle write view. */
typedef union ScriptArrayRootStorage_s {
	unsigned short word;
	unsigned short handle;
} ScriptArrayRootStorage;

typedef struct VariableValue_s {
	VariableUnion       u;
	int                 type;
} VariableValue;

typedef struct VariableValueInternal_s {
	VariableUnion       u;
	unsigned int        status;
	unsigned short      hashNext;
	unsigned short      nextSibling;
} VariableValueInternal;

typedef struct Variable_s {
	unsigned short      id;
	unsigned short      prevSibling;
} Variable;

typedef struct scrClassMapEntry_s {
	unsigned short      id;
	unsigned short      pad;
	const char         *name;
} scrClassMapEntry_t;

extern unsigned short           scrVarPub_tempVariable;

extern const char *             var_typename[VAR_TYPE_COUNT];

/* owned by scr_vm_state.c */
extern unsigned char            scr_inited;
extern unsigned short scr_timeArrayId;

/* pool and lifetime */
void            InitVariables( void );
void            Var_Init( void );
int             Scr_GetNumScriptVars( void );

unsigned short  AllocValue( void );
unsigned short  AllocObject( void );
unsigned short  Scr_AllocArray( void );
unsigned short  AllocThread( unsigned short self );

/* refcounting */
void            AddRefToObject( unsigned short id );
void            RemoveRefToObject( unsigned short id );
void            AddRefToValue( int type, VariableUnion u );
void            RemoveRefToValue( int type, VariableUnion u );
static __inline void AddRefToValue__FP13VariableValue( VariableValue *value ) {
	AddRefToValue( value->type, value->u );
}
static __inline void RemoveRefToValue__FP13VariableValue( VariableValue *value ) {
	RemoveRefToValue( value->type, value->u );
}
float          *AllocVector( void );
VariableUnion   AllocVectorValue( const float *v );
void            AddRefToVector( const float *v );
void            RemoveRefToVector( const float *v );

unsigned short  GetVariableIndexInternal( unsigned short parentId, unsigned int name );
unsigned short  FindVariable( unsigned short parentId, unsigned int name );
unsigned short  GetVariable( unsigned short parentId, unsigned int name );
unsigned short  FindObjectVariable( unsigned short parentId, unsigned short childId );
unsigned short  GetObjectVariable( unsigned short parentId, unsigned short childId );
unsigned short  FindArrayVariable( unsigned short parentId, int index );
unsigned short  GetArrayVariable( unsigned short parentId, int index );
unsigned short  GetVariableField( unsigned short parentId, unsigned short name );
void            ClearVariableField( unsigned short parentId, unsigned short name );
bool            IsValidArrayIndex( unsigned int index );
unsigned int    GetInternalVariableIndex( unsigned int index );

/* removal */
void            MakeVariableExternal( Variable *slot, VariableValueInternal *parent );
void            RemoveVariable( unsigned short parentId, unsigned int name );
void            SafeRemoveVariable( unsigned short parentId, unsigned int name );
void            RemoveObjectVariable( unsigned short parentId, unsigned short childId );
void            ClearObject( unsigned short id );
void            FreeValue( unsigned short id );
void            FreeValueInternal( VariableValueInternal *node );

/* accessors */
int             GetVarType( unsigned short id );
unsigned int    GetVariableName( unsigned short id );
unsigned short  GetVariableKeyObject( unsigned short id );
unsigned int    GetEntityType( unsigned short id );
unsigned short  GetThreadNotifyName( unsigned short id );
void            SetThreadNotifyName( unsigned short id, unsigned short name );
void            ClearThreadNotifyName( unsigned short id );
unsigned short  GetSelf( unsigned short id );
unsigned int    GetEntnum( unsigned short id );
unsigned int    GetArraySize( unsigned short id );
unsigned short  FindNextSibling( unsigned short id );
unsigned short  GetObject( unsigned short id );
unsigned short  GetArray( unsigned short id );
unsigned short  FindObject( unsigned short id );
bool            IsFieldObject( unsigned short id );
qboolean        Scr_IsThreadAlive( unsigned short id );

VariableValue  *GetVariableValueAddress( unsigned short id );
void            GetVariableValue( unsigned short id, VariableValue *value );
void            GetVariableFieldValue( unsigned short id, VariableValue *value );
void            SetVariableValue( unsigned short id, VariableValue *value );
void            SetNewVariableValue( unsigned short id, VariableValue *value );
void            SetVariableFieldValue( unsigned short id, VariableValue *value );
void            ClearVariableValue( unsigned short id );
void            GetSizeValue( VariableValue *value );
unsigned short  CastFieldObject( VariableValue *value );
void            CopyArray( unsigned short sourceId, unsigned short destId );
void            EvalArray( VariableValue *index, VariableValue *container );
void            KillThread( unsigned short id );

unsigned short  Scr_FindField( const char *name, int *typeOut );
void            Scr_AddFields( const char *path, const char *extension );

void            Scr_FreeValue( unsigned short id );
int             Scr_MakeValuePrimitive( unsigned short arrayId );
void            Scr_AllocGameVariable( void );
void            Scr_FreeGameVariable( int bComplete );

/* class map / entity ids */
void            Scr_SetClassMap( scrClassMapEntry_t *classMap, unsigned int classCount );
void            Scr_RemoveClassMap( void );
void            Scr_AddClassField( unsigned short classId, const char *name, unsigned short offset );
int             Scr_GetOffset( unsigned short classId, const char *name );
unsigned short  FindEntityId( int entnum, int classnum );
unsigned short  Scr_GetEntityId( int entnum, int classnum );
void            Scr_FreeEntityNum( int entnum, int classnum );

/*
 * ---------------------------------------------------------------------------
 * Provided elsewhere in script/
 * ---------------------------------------------------------------------------
 */
void            Scr_DumpScriptThreads( void );
#ifndef SCR_RAISES
#define SCR_RAISES
#endif
void            Scr_Error( const char *msg ) SCR_RAISES;
void            Scr_TerminalError( const char *msg ) SCR_RAISES;

void            GetEntityFieldValue__FUiiiP13VariableValue(
					unsigned int classnum, int entnum, int offset, VariableValue *value );
void            SetEntityFieldValue__FUiiiP13VariableValue(
					unsigned int classnum, int entnum, int offset, VariableValue *value );
void            VM_CancelNotify__FUsUs( unsigned short startLocalId,
										unsigned short notifyListId );
void            VM_TerminateNotifyList__FUs( unsigned short id );

extern void *scrCompileGlob_devOpBuffer;
extern void *scrCompileGlob_devPatchTable;
extern int scrCompileGlob_animTreeValue;
extern int scrCompilePub_checksum;
extern int scrCompilePub_programLen;
extern int scrCompilePub_scriptfilename;
extern int scrCompilePub_sourceBuf;
extern unsigned char scrCompileGlob_breakAllowed;
extern unsigned char scrCompileGlob_breakAllowedDev;
extern unsigned char scrCompileGlob_contAllowed;
extern unsigned char scrCompileGlob_contAllowedDev;
extern unsigned char scrCompileGlob_caseAllowed;
extern unsigned char scrCompileGlob_caseAllowedDev;

extern int scrVarPub_programBuffer;
extern int scrVarPub_endScriptBuffer;

/*
 * Save-game read state (scr_variable.cpp)
 */

typedef struct {
	int ( *GetFunction )();
	int ( *GetMethod )();
	int ( *SetObjectField )();
	int ( *GetObjectField )();
	int ( *LoadRead )();
} scrImport_t;
#define scrImport_GetFunction       scrImport.GetFunction
#define scrImport_GetMethod         scrImport.GetMethod
#define scrImport_SetObjectField    scrImport.SetObjectField
#define scrImport_GetObjectField    scrImport.GetObjectField
#define scrImport_LoadRead          scrImport.LoadRead

/*
 * Animation trees (scr_animtree.cpp)
 */
extern int scrAnimPub_treeCount[2];
extern scr_animtree_t scrAnimPub_trees[2][128];
extern unsigned short scrAnimPub_currentTreeRoot;

/* scr_compiler.cpp */
extern int scrCompileGlob_codePos;
extern unsigned short scrCompileGlob_currentFuncRoot;
extern int scrCompileGlob_cumulOffset;
extern int scrCompileGlob_maxOffset;
extern int scrCompileGlob_maxCallOffset;
extern unsigned char scrCompileGlob_bOwnsStrings;
extern int developer_script_int;
extern unsigned char scrCompileGlob_bDeferredCheck;
extern int scrCompileGlob_codeRelocStart;
extern char *developerCodeStart;
extern int scrCompileGlob_loadCursor;
/* scr_main.cpp */
extern scrImport_t scrImport;
extern int scrCompilePub_scriptCount;
extern int scrVarPub_developer;
extern int scrVarPub_developerScript;
extern unsigned char scrVarPub_loadingScripts;
extern unsigned char scrVarPub_loadingAnims;
extern unsigned short scrCompilePub_scriptsPos;
extern unsigned short scrCompilePub_loadedScripts;
extern unsigned short scrAnimPub_treeRoot;
extern unsigned short scrAnimPub_usingTreeNames;
extern unsigned short *scrString_canonicalMap;
extern unsigned short scrString_canonicalCount;
/* scr_memorytree.cpp */
extern int GetRefString_var;
extern const char *scrMemTree_constBase;
extern int scrMemTree_constLen;
extern scrMemBlock_t scrMemTree_blocks[SCR_MT_BLOCK_COUNT];
extern const char *scrMemTree_constEnd;
extern unsigned short scrMemTree_freeRoots[SCR_MT_BUCKET_COUNT];
extern unsigned char mt_trailingZeroBits[];
extern unsigned char mt_popcount[];
extern unsigned char mt_bitWidth[];
extern int scrMemTree_allocInstances;
extern int scrMemTree_allocBuckets;
/* scr_parser.cpp */
extern int scrCompileGlob_lastOpcodePos;
/* scr_stringlist.cpp */
extern scrStringHashSlot_t scrStringHashSlots[SCR_STRING_HASH_SLOT_COUNT];
extern scrStringHashSlot_t *scrString_freedHashSlot;
/* scr_variable.cpp */
extern VariableValueInternal scrVarNodes[VARIABLELIST_SIZE];
extern Variable scrVarIndirections[VARIABLELIST_SIZE];
extern scrClassMapEntry_t *scrVarPub_classMap;
extern unsigned int scrVarPub_classNum;
extern unsigned short scrSave_numSaveObjects;
extern unsigned short *scrSave_idToSaveId;
extern unsigned short *scrSave_saveIdToId;
extern char *scrSave_readPos;
extern char *scrVarPub_fieldBuffer;
/* scr_vm.cpp (g_script_error, defined last, follows) */
extern VariableValue scrVmPub_stack[];
extern VariableValue *scrVmPub_maxstack;
extern signed __int32 scrVmGlob_funcCount;
extern const char *scrVmGlob_callStack[32];
extern const char *scrVarPub_error_message;
extern const char *scrVmGlob_dialog_error_message;
extern int scrVarPub_error_index;
extern unsigned char scrVmPub_terminal_error;
extern int scr_loading;
extern int scrVmGlob_leftType;
extern int scrVmGlob_rightType;
extern const char *scrVmGlob_devCallStack[32];
extern unsigned char scrVmGlob_devOpcode[];
extern int scrVmPub_inparamcount;
extern int scrVmPub_outparamcount;
extern VariableValue *scrVmPub_top;
extern unsigned int scrVarPub_time;
extern unsigned short scrVarPub_pauseArrayId;
extern unsigned short scrVarPub_levelId;
extern ScriptArrayRootStorage scrVarPub_gameId;
extern unsigned short scrVarPub_animId;
extern int scrVmGlob_loopTick;

#endif /* __SCR_LOCAL_H__ */
