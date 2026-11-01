#ifdef __cplusplus
extern "C" {
#endif

#include "scr_local.h"

/* the save-state cursors and id maps */
unsigned short  *scrSave_idToSaveId;
unsigned short  *scrSave_saveIdToId;
char            *scrSave_readPos;
void Hunk_FreeTempMemory( void *buf );   /* universal/com_memory.c */
unsigned short  scrSave_numSaveObjects;

extern void  Com_Meminfo_f( void );
extern char **FS_ListFilteredFiles( const char *path, const char *extension,
									const char *filter, int *numfiles );
extern void *Hunk_AllocLowAlignInternal( int size, int align );
extern void *Hunk_AllocateTempMemoryHighInternal( int size );
extern int   Hunk_ClearTempMemoryHigh( void );
extern int   Hunk_CommitTempMemory( void );
extern void  Scr_PrintPrevCodePos( const char *codePos, int offset );
extern void  VM_CancelNotify( unsigned short startLocalId, unsigned short notifyListId );
extern void  VM_TerminateNotifyList( unsigned short id );
extern void  qsort_m( void *base, unsigned int count, unsigned int width,
					  int ( __cdecl *compare )( const void *, const void * ) );

extern int Hunk_ReallocateTempMemory();

extern ScriptArrayRootStorage scrVarPub_gameId;

extern unsigned short scrVarPub_pauseArrayId;

extern unsigned short scrVarPub_levelId;
extern unsigned short scrVarPub_animId;

extern unsigned int   scrVarPub_time;

typedef struct VariableStackBuffer_s {
	const char     *pos;
	const char     *codePos;
	unsigned short  size;
	unsigned short  objectId;
} VariableStackBuffer;

#define SCR_STACKENTRY_SIZE     5
#define SCR_STACKBUFFER_HEADER  12

void             WriteString( unsigned short id );
unsigned short   ReadId( void );
void             AddSaveObject( unsigned short id );
void             DoLoadEntryInternal( VariableValue *value );
void             DoSaveEntryInternal( unsigned char type, VariableUnion u );
void             AddSaveEntry( unsigned char type, VariableUnion u );

void            AddSaveStack( const struct VariableStackBuffer_s *buf );
float           Scr_GetObjectUsage( unsigned short id );
float           Scr_GetEndonUsage( unsigned short id );
float           Scr_GetThreadUsage( const struct VariableStackBuffer_s *buf, float *endonUsage );

Variable                scrVarIndirections[VARIABLELIST_SIZE];

VariableValueInternal   scrVarNodes[VARIABLELIST_SIZE];

unsigned short          scrVarPub_tempVariable;

struct {
	unsigned short      classId;
	unsigned short      pad0;
	unsigned short      entId;
	unsigned short      pad1;
} scrVarPub_ids;
#define scrVarPub_classId   scrVarPub_ids.classId
#define scrVarPub_entId     scrVarPub_ids.entId

scrClassMapEntry_t     *scrVarPub_classMap;
unsigned int            scrVarPub_classNum;

int                     scrVarPub_error_index;

char                   *scrVarPub_fieldBuffer;
int scrVarPub_programBuffer;
int scrVarPub_endScriptBuffer;
int scrVarPub_developer;
int scrVarPub_developerScript;
unsigned char scrVarPub_loadingScripts;
unsigned char scrVarPub_loadingAnims;

const char *var_typename[VAR_TYPE_COUNT] = {
	"undefined",
	"string",
	"localized string",
	"vector",
	"float",
	"int",
	"codepos",
	"object",
	"key/value",
	"function",
	"stack",
	"animation",
	"thread",
	"entity",
	"struct",
	"array",
	"dead thread",
	"dead entity",
	"dead object"
};

#define VAR_REFCOUNT( n )   ( (n)->u.halfword.lo )
#define VAR_OBJECTID( n )   ( (n)->u.halfword.lo )
#define VAR_PREVFREE( n )   ( (n)->u.halfword.lo )
#define VAR_KVENTNUM( n )   ( (n)->u.halfword.lo )
#define VAR_SELF( n )       ( (n)->u.halfword.hi )
#define VAR_ENTNUM( n )     ( (n)->u.halfword.hi )
#define VAR_ARRAYSIZE( n )  ( (n)->u.halfword.hi )
#define VAR_KVOFFSET( n )   ( (n)->u.halfword.hi )

#define VAR_NODEINDEX( n )  ( (unsigned short)( (n) - scrVarNodes ) )
#define VAR_HANDLEINDEX( s )( (unsigned short)( (s) - scrVarIndirections ) )

#define VAR_TYPE( n )       ( (int)( (n)->status & VAR_STATUS_TYPE_MASK ) )
#define VAR_STAT( n )       ( (n)->status & VAR_STATUS_STAT_MASK )
#define VAR_NAME( n )       ( (n)->status >> VAR_STATUS_NAME_SHIFT )

#define VAR_PACKED_THREAD   ( VAR_STAT_EXTERNAL | VAR_THREAD )
#define VAR_PACKED_ENTITY   ( VAR_STAT_EXTERNAL | VAR_ENTITY )
#define VAR_PACKED_STRUCT   ( VAR_STAT_EXTERNAL | VAR_STRUCT )
#define VAR_PACKED_ARRAY    ( VAR_STAT_EXTERNAL | VAR_ARRAY )

#define SCR_VECTOR_ALLOC_SIZE   ( 2 + 3 * 4 )

#define SCR_STRING_MT_TYPE_TEMP     14
#define SCR_STRING_MT_TYPE_FIELD    15

typedef struct scrThreadInfo_s {
	const char *callStack[32];
	int         callStackCount;
	float       varUsage;
	float       endonUsage;
} scrThreadInfo_t;

void AddRefToValue__FP13VariableValue( VariableValue *value ) {
	AddRefToValue( value->type, value->u );
}

void RemoveRefToValue__FP13VariableValue( VariableValue *value ) {
	RemoveRefToValue( value->type, value->u );
}

int __cdecl ThreadInfoCompare( const void *a, const void *b ) {
	const scrThreadInfo_t *ta = (const scrThreadInfo_t *)a;
	const scrThreadInfo_t *tb = (const scrThreadInfo_t *)b;
	int i;

	for ( i = 0; i < ta->callStackCount; i++ ) {
		const char *left;
		const char *right;
		if ( i >= tb->callStackCount ) {
			break;
		}
		left = ta->callStack[i];
		right = tb->callStack[i];
		if ( left != right ) {
			return (int)( left - right );
		}
	}
	return ta->callStackCount - tb->callStackCount;
}

void Scr_DumpScriptThreads( void ) {
	scrThreadInfo_t            *threadInfo;
	scrThreadInfo_t            *nextInfo;
	scrThreadInfo_t            *pInfo;
	scrThreadInfo_t             info;
	VariableValueInternal      *node;
	const VariableStackBuffer  *stackBuf;
	const unsigned char        *buf;
	const char                 *pos;
	unsigned char               type;
	const char                 *codePos;
	int                         size;
	int                         numThreads;
	int                         count;
	int                         t;
	int                         j;
	unsigned int                i;
	unsigned short              child;
	float                       threadVarUsage;
	float                       endonUsage;

	threadInfo = (scrThreadInfo_t *)malloc( sizeof( scrThreadInfo_t ) * VARIABLELIST_SIZE );
	if ( !threadInfo ) {
		Sys_OutOfMemoryError();
	}
	Com_Memset( threadInfo, 0, sizeof( scrThreadInfo_t ) * VARIABLELIST_SIZE );

	numThreads = 0;
	nextInfo = threadInfo;
	for ( i = 1; i < VARIABLELIST_SIZE; i++ ) {
		node = &scrVarNodes[i];
		if ( VAR_STAT( node ) == VAR_STAT_FREE || VAR_TYPE( node ) != VAR_STACK ) {
			continue;
		}
		stackBuf = (const VariableStackBuffer *)node->u.pointerValue;
		pos = stackBuf->codePos;
		numThreads++;
		size = stackBuf->size;
		pInfo = nextInfo++;

		info.callStackCount = 0;
		buf = (const unsigned char *)stackBuf + SCR_STACKBUFFER_HEADER;
		while ( size ) {
			size--;
			type = *buf++;
			codePos = *(const char * const *)buf;
			buf += sizeof( VariableUnion );
			if ( type == VAR_CODEPOS ) {
				info.callStack[info.callStackCount++] = codePos;
			}
		}
		info.callStack[info.callStackCount++] = pos;

		pInfo->varUsage       = Scr_GetThreadUsage( stackBuf, &pInfo->endonUsage );
		pInfo->callStackCount = info.callStackCount--;
		for ( j = 0; j < pInfo->callStackCount; j++ ) {
			pInfo->callStack[j] = info.callStack[info.callStackCount - j];
		}
	}

	qsort_m( threadInfo, numThreads, sizeof( scrThreadInfo_t ), ThreadInfoCompare );

	Com_Printf( "********************************\n" );
	t = 0;
	while ( t < numThreads ) {
		pInfo          = &threadInfo[t];
		threadVarUsage = 0;
		endonUsage     = 0;
		count          = 0;
		do {
			count++;
			threadVarUsage += threadInfo[t].varUsage;
			endonUsage     += threadInfo[t].endonUsage;
			t++;
		} while ( t < numThreads && !ThreadInfoCompare( pInfo, &threadInfo[t] ) );

		Com_Printf( "count: %d, var usage: %d, endon usage: %d\n",
					count, (int)threadVarUsage, (int)endonUsage );
		Scr_PrintPrevCodePos( pInfo->callStack[0], 0 );
		for ( j = 1; j < pInfo->callStackCount; j++ ) {
			Com_Printf( "called from:\n" );
			Scr_PrintPrevCodePos( pInfo->callStack[j], 0 );
		}
	}
	free( threadInfo );

	Com_Printf( "********************************\n" );
	for ( i = 0; i < scrVarPub_classNum; i++ ) {
		if ( !FindVariable( scrVarPub_entId, i ) ) {
			continue;
		}
		info.varUsage = 0;
		count    = 0;
		for ( child = FindNextSibling( FindObject( FindVariable( scrVarPub_entId, i ) ) ); child;
		      child = FindNextSibling( child ) ) {
			count++;
			info.varUsage += Scr_GetObjectUsage( FindObject( child ) );
		}
		Com_Printf( "ent type '%s'... count: %d, var usage: %d\n",
					scrVarPub_classMap[i].name, count, (int)info.varUsage );
	}
	Com_Printf( "********************************\n" );
}

void Scr_DumpScriptVariables( void ) {
}

void InitVariables( void ) {
	unsigned int    i;
	unsigned short  prev = 0;

	for ( i = 1; i < VARIABLELIST_SIZE; i++ ) {
		scrVarNodes[i].status = VAR_UNDEFINED;
		scrVarNodes[prev].hashNext = (unsigned short)i;
		VAR_PREVFREE( &scrVarNodes[i] ) = prev;
		scrVarIndirections[i].id = (unsigned short)i;
		prev = (unsigned short)i;
	}

	scrVarNodes[0].status = VAR_UNDEFINED;
	scrVarNodes[prev].hashNext = 0;
	scrVarIndirections[0].id = 0;
	VAR_PREVFREE( &scrVarNodes[0] ) = prev;
}

void Var_Init( void ) {
	SL_Init();
	InitVariables();
	scrVarPub_classId = AllocObject();
	scrVarPub_entId   = AllocObject();
}

int Scr_GetNumScriptVars( void ) {
	return 0;
}

VariableValueInternal *AllocVariable( void ) {
	unsigned short          freeHandle;
	Variable               *entry;
	VariableValueInternal  *node;

	freeHandle = scrVarNodes[0].hashNext;
	if ( !freeHandle ) {
		Scr_TerminalError( "exceeded maximum number of script variables" );
	}

	entry = &scrVarIndirections[freeHandle];
	node = &scrVarNodes[ entry->id ];

	scrVarNodes[0].hashNext = node->hashNext;
	VAR_PREVFREE( &scrVarNodes[ scrVarIndirections[ scrVarNodes[0].hashNext ].id ] ) = 0;

	node->hashNext    = freeHandle;
	node->nextSibling = freeHandle;
	entry->prevSibling = freeHandle;

	return node;
}

void FreeVariable( unsigned short id ) {
	VariableValueInternal  *node = &scrVarNodes[id];
	unsigned short          handle = node->hashNext;
	unsigned short          prev   = scrVarIndirections[handle].prevSibling;
	unsigned short          next   = node->nextSibling;

	scrVarIndirections[next].prevSibling = prev;
	scrVarNodes[ scrVarIndirections[prev].id ].nextSibling = next;

	node->status &= ~VAR_STATUS_STAT_MASK;
	node->hashNext = scrVarNodes[0].hashNext;
	VAR_PREVFREE( node ) = 0;
	VAR_PREVFREE( &scrVarNodes[ scrVarIndirections[ scrVarNodes[0].hashNext ].id ] ) = handle;
	scrVarNodes[0].hashNext = handle;
}

unsigned short AllocValue( void ) {
	VariableValueInternal *node = AllocVariable();

	node->status = VAR_STAT_EXTERNAL;
	return VAR_NODEINDEX( node );
}

unsigned short AllocObject( void ) {
	VariableValueInternal *node = AllocVariable();

	node->status = VAR_PACKED_STRUCT;
	VAR_REFCOUNT( node ) = 0;
	return VAR_NODEINDEX( node );
}

unsigned short Scr_AllocArray( void ) {
	VariableValueInternal *node = AllocVariable();

	node->status = VAR_PACKED_ARRAY;
	VAR_REFCOUNT( node )  = 0;
	VAR_ARRAYSIZE( node ) = 0;
	return VAR_NODEINDEX( node );
}

unsigned short AllocEntity( int classnum, unsigned short entnum ) {
	VariableValueInternal *node = AllocVariable();

	node->status = ( (unsigned int)classnum << VAR_STATUS_NAME_SHIFT ) | VAR_PACKED_ENTITY;
	VAR_REFCOUNT( node ) = 0;
	VAR_ENTNUM( node )   = entnum;
	return VAR_NODEINDEX( node );
}

unsigned short AllocThread( unsigned short self ) {
	VariableValueInternal *node = AllocVariable();

	node->status = VAR_PACKED_THREAD;
	VAR_REFCOUNT( node ) = 0;
	VAR_SELF( node )     = self;
	return VAR_NODEINDEX( node );
}

void AddRefToObject( unsigned short id ) {
	VAR_REFCOUNT( &scrVarNodes[id] )++;
}

void RemoveRefToObject( unsigned short id ) {
	VariableValueInternal *entry = &scrVarNodes[id];

	if ( VAR_REFCOUNT( entry ) ) {
		VAR_REFCOUNT( entry )--;
		return;
	}
	ClearObject( id );
	FreeVariable( id );
}

float *AllocVector( void ) {
	float *v = (float *)( (unsigned short *)MT_Alloc( SCR_VECTOR_ALLOC_SIZE, 2 ) + 1 );

	( (unsigned short *)v )[-1] = 0;
	return v;
}

VariableUnion AllocVector__FPCf( const float *v ) {
	VariableUnion   u;
	float          *copy = AllocVector();

	copy[0] = v[0];
	copy[1] = v[1];
	copy[2] = v[2];
	u.vectorValue = copy;
	return u;
}

extern const char *scrMemTree_constBase;
extern int scrMemTree_constLen;
void AddRefToVector( const float *v ) {
	if ( (unsigned int)((const char *)v - scrMemTree_constBase) < (unsigned int)scrMemTree_constLen ) return;
	( (unsigned short *)v )[-1]++;
}

void RemoveRefToVector( const float *v ) {
	unsigned short refCount;
	if ( (unsigned int)((const char *)v - scrMemTree_constBase) < (unsigned int)scrMemTree_constLen ) return;
	refCount = ((unsigned short *)v)[-1];
	if ( refCount ) {
		((unsigned short *)v)[-1] = refCount - 1;
		return;
	}
	MT_Free( (unsigned short *)v - 1, SCR_VECTOR_ALLOC_SIZE );
}

void AddRefToValue( int type, VariableUnion u ) {
	switch ( type ) {
	case VAR_OBJECT: AddRefToObject( u.halfword.lo ); break;
	case VAR_STRING:
	case VAR_ISTRING: SL_AddRefToString( u.stringValue ); break;
	case VAR_VECTOR: AddRefToVector( u.vectorValue ); break;
	default: break;
	}
}

void RemoveRefToValue( int type, VariableUnion u ) {
	switch ( type ) {
	case VAR_OBJECT: RemoveRefToObject( u.halfword.lo ); break;
	case VAR_STRING:
	case VAR_ISTRING: SL_RemoveRefToString( u.stringValue ); break;
	case VAR_VECTOR: RemoveRefToVector( u.vectorValue ); break;
	default: break;
	}
}

void FreeValueInternal( VariableValueInternal *node ) {
	RemoveRefToValue( VAR_TYPE( node ), node->u );
	FreeVariable( VAR_NODEINDEX( node ) );
}

void FreeValue( unsigned short id ) {
	FreeValueInternal( &scrVarNodes[id] );
}

qboolean IsValidArrayIndex( unsigned int index ) {
	return 0xFDFFFFu >= ( index + 0x7E0000u ) ? qtrue : qfalse;
}

unsigned int GetInternalVariableIndex( unsigned int index ) {
	return ( index - VAR_NAME_INDEX_BIAS ) & VAR_NAME_INDEX_MASK;
}

unsigned short FindVariableIndexInternal( unsigned short parentId, unsigned int name ) {
	unsigned short          bucket = (unsigned short)( ( name + 31u * (unsigned int)parentId ) % 0xFFFFu + 1u );
	Variable               *bucketSlot = &scrVarIndirections[bucket];
	VariableValueInternal  *node = &scrVarNodes[ bucketSlot->id ];
	unsigned short          link;
	Variable               *slot;

	if ( VAR_STAT( node ) != VAR_STAT_HEAD ) {
		return 0;
	}
	if ( VAR_NAME( node ) == name ) {
		return bucket;
	}

	link = node->hashNext;
	slot = &scrVarIndirections[link];
	node = &scrVarNodes[ slot->id ];
	while ( slot != bucketSlot ) {
		if ( VAR_NAME( node ) == name ) {
			return link;
		}
		link = node->hashNext;
		slot = &scrVarIndirections[link];
		node = &scrVarNodes[ slot->id ];
	}
	return 0;
}

unsigned short GetVariableIndexInternal( unsigned short parentId, unsigned int name ) {
	unsigned short          index;
	unsigned short          newIndex;
	unsigned short          link;
	unsigned short          id;
	Variable               *entry;
	Variable               *newEntry;
	Variable               *walkEntry;
	VariableValueInternal  *entryValue;
	VariableValueInternal  *newEntryValue;
	VariableValueInternal  *walkValue;
	VariableValueInternal  *parentValue;
	unsigned short          prevFree;
	unsigned short          nextFree;
	unsigned short          nextSibling;

	index      = (unsigned short)( ( name + 31u * (unsigned int)parentId ) % 0xFFFFu + 1u );
	entry      = &scrVarIndirections[index];
	entryValue = &scrVarNodes[entry->id];

	if ( VAR_STAT( entryValue ) == VAR_STAT_HEAD ) {
		if ( VAR_NAME( entryValue ) == name ) {
			return index;
		}

		link      = entryValue->hashNext;
		walkEntry = &scrVarIndirections[link];
		walkValue = &scrVarNodes[walkEntry->id];
		while ( walkEntry != entry ) {
			if ( VAR_NAME( walkValue ) == name ) {
				return link;
			}
			link      = walkValue->hashNext;
			walkEntry = &scrVarIndirections[link];
			walkValue = &scrVarNodes[walkEntry->id];
		}

		newIndex = scrVarNodes[0].hashNext;
		if ( !newIndex ) {
			Scr_TerminalError( "exceeded maximum number of script variables" );
		}
		newEntry      = &scrVarIndirections[newIndex];
		newEntryValue = &scrVarNodes[newEntry->id];
		scrVarNodes[0].hashNext = newEntryValue->hashNext;
		VAR_PREVFREE( &scrVarNodes[ scrVarIndirections[ scrVarNodes[0].hashNext ].id ] ) = 0;
		newEntryValue->status   = VAR_STAT_CHAINED;
		newEntryValue->hashNext = entryValue->hashNext;
		entryValue->hashNext    = newIndex;
	} else {
		if ( VAR_STAT( entryValue ) == VAR_STAT_FREE ) {
			prevFree = VAR_PREVFREE( entryValue );
			nextFree = entryValue->hashNext;
			scrVarNodes[ scrVarIndirections[prevFree].id ].hashNext = nextFree;
			VAR_PREVFREE( &scrVarNodes[ scrVarIndirections[nextFree].id ] ) = prevFree;
			newEntryValue = &scrVarNodes[entry->id];
		} else {
			newIndex = scrVarNodes[0].hashNext;
			if ( !newIndex ) {
				Scr_TerminalError( "exceeded maximum number of script variables" );
			}
			newEntry      = &scrVarIndirections[newIndex];
			newEntryValue = &scrVarNodes[newEntry->id];
			scrVarNodes[0].hashNext = newEntryValue->hashNext;
			VAR_PREVFREE( &scrVarNodes[ scrVarIndirections[ scrVarNodes[0].hashNext ].id ] ) = 0;

			nextSibling = entryValue->nextSibling;
			scrVarNodes[ scrVarIndirections[entry->prevSibling].id ].nextSibling = newIndex;
			scrVarIndirections[nextSibling].prevSibling = newIndex;

			if ( VAR_STAT( entryValue ) == VAR_STAT_CHAINED ) {
				for ( id = scrVarIndirections[entryValue->hashNext].id;
					  scrVarNodes[id].hashNext != index;
					  id = scrVarIndirections[ scrVarNodes[id].hashNext ].id ) {
				}
				scrVarNodes[id].hashNext = newIndex;
			} else {
				entryValue->hashNext = newIndex;
			}

			newEntry->prevSibling = entry->prevSibling;
			id           = newEntry->id;
			newEntry->id = entry->id;
			entry->id    = id;
		}
		newIndex = index;
		newEntryValue->status   = VAR_STAT_HEAD;
		newEntry = entry;
		newEntryValue->hashNext = index;
	}

	parentValue = &scrVarNodes[parentId];
	nextSibling = parentValue->nextSibling;
	newEntryValue->nextSibling = nextSibling;
	scrVarIndirections[nextSibling].prevSibling = newIndex;
	parentValue->nextSibling = newIndex;
	newEntry->prevSibling = parentValue->hashNext;
	newEntryValue->status = ( newEntryValue->status & 0xFF ) | ( name << VAR_STATUS_NAME_SHIFT );

	if ( VAR_TYPE( parentValue ) == VAR_ARRAY ) {
		VAR_ARRAYSIZE( parentValue )++;
		if ( name < VAR_NAME_OBJECT_BASE ) {
			SL_AddRefToString( (unsigned short)name );
		} else if ( name < VAR_NAME_OBJECT_LIMIT ) {
			AddRefToObject( (unsigned short)name );
		}
	}

	return newIndex;
}

void MakeVariableExternal( Variable *slot, VariableValueInternal *parentNode ) {
	unsigned short          index = VAR_HANDLEINDEX( slot );
	VariableValueInternal  *entryValue = &scrVarNodes[ slot->id ];
	unsigned int            name;
	unsigned short          newIndex;
	Variable               *newEntry;
	VariableValueInternal  *newEntryValue;
	Variable               *prev;
	Variable               *walkEntry;
	VariableValueInternal  *walkValue;
	Variable                tmp;
	unsigned short          removedPrev;
	unsigned short          removedNext;
	unsigned short          promotedPrev;

	if ( VAR_TYPE( parentNode ) == VAR_ARRAY ) {
		VAR_ARRAYSIZE( parentNode )--;
		name = VAR_NAME( entryValue );
		if ( name < VAR_NAME_OBJECT_BASE ) {
			SL_RemoveRefToString( (unsigned short)name );
		} else if ( name < VAR_NAME_OBJECT_LIMIT ) {
			RemoveRefToObject( (unsigned short)name );
		}
	}

	if ( VAR_STAT( entryValue ) == VAR_STAT_HEAD ) {
		newIndex      = entryValue->hashNext;
		newEntry      = &scrVarIndirections[newIndex];
		newEntryValue = &scrVarNodes[newEntry->id];
		if ( newEntry != slot ) {
			newEntryValue->status = ( newEntryValue->status & ~VAR_STATUS_STAT_MASK ) | VAR_STAT_HEAD;
			removedPrev  = slot->prevSibling;
			removedNext  = entryValue->nextSibling;
			promotedPrev = newEntry->prevSibling;
			scrVarIndirections[newEntryValue->nextSibling].prevSibling = index;
			scrVarNodes[ scrVarIndirections[promotedPrev].id ].nextSibling = index;
			scrVarIndirections[removedNext].prevSibling = newIndex;
			scrVarNodes[ scrVarIndirections[removedPrev].id ].nextSibling = newIndex;

			tmp       = *slot;
			*slot     = *newEntry;
			*newEntry = tmp;
			index = newIndex;
		}
	} else {
		walkEntry = slot;
		walkValue = entryValue;
		do {
			prev      = walkEntry;
			walkEntry = &scrVarIndirections[walkValue->hashNext];
			walkValue = &scrVarNodes[walkEntry->id];
		} while ( walkEntry != slot );

		scrVarNodes[prev->id].hashNext = entryValue->hashNext;
	}

	entryValue->status = ( entryValue->status & ~VAR_STATUS_STAT_MASK ) | VAR_STAT_EXTERNAL;
	entryValue->hashNext = index;
}

unsigned short FindArrayVariableIndex( unsigned short parentId, unsigned int index ) {
	return FindVariableIndexInternal( parentId, GetInternalVariableIndex( index ) );
}

unsigned short FindArrayVariable( unsigned short parentId, int index ) {
	return scrVarIndirections[ FindArrayVariableIndex( parentId, (unsigned int)index ) ].id;
}

unsigned short FindVariable( unsigned short parentId, unsigned int name ) {
	return scrVarIndirections[ FindVariableIndexInternal( parentId, name ) ].id;
}

unsigned short FindObjectVariable( unsigned short parentId, unsigned short childId ) {
	return scrVarIndirections[
		FindVariableIndexInternal( parentId, (unsigned int)childId + VAR_NAME_OBJECT_BASE ) ].id;
}

unsigned short GetArrayVariableIndex( unsigned short parentId, unsigned int index ) {
	return GetVariableIndexInternal( parentId, GetInternalVariableIndex( index ) );
}

unsigned short GetArrayVariable( unsigned short parentId, int index ) {
	return scrVarIndirections[ GetArrayVariableIndex( parentId, (unsigned int)index ) ].id;
}

unsigned short GetVariable( unsigned short parentId, unsigned int name ) {
	return scrVarIndirections[ GetVariableIndexInternal( parentId, name ) ].id;
}

unsigned short GetObjectVariable( unsigned short parentId, unsigned short childId ) {
	return scrVarIndirections[
		GetVariableIndexInternal( parentId, (unsigned int)childId + VAR_NAME_OBJECT_BASE ) ].id;
}

unsigned short GetVariableField( unsigned short parentId, unsigned short name ) {
	unsigned short          handle;
	VariableValueInternal  *parentNode;
	VariableValueInternal  *tempNode;
	unsigned short          fieldId;
	unsigned int            parentType;
	unsigned short entnum;

	handle = FindVariableIndexInternal( parentId, name );
	if ( handle ) {
		return scrVarIndirections[handle].id;
	}

	parentNode = &scrVarNodes[parentId];
	parentType = VAR_TYPE( parentNode );

	if ( parentType < VAR_DEADTHREAD ) {

	if ( parentType != VAR_ENTITY ) {
		return scrVarIndirections[ GetVariableIndexInternal( parentId, name ) ].id;
	}

	fieldId = FindArrayVariable( scrVarPub_classMap[ VAR_NAME( parentNode ) ].id, name );
	if ( !fieldId ) {
		return scrVarIndirections[ GetVariableIndexInternal( parentId, name ) ].id;
	}

	entnum = VAR_ENTNUM(parentNode);
	ClearVariableValue( scrVarPub_tempVariable );
	tempNode = &scrVarNodes[ scrVarPub_tempVariable ];
	tempNode->status = ( parentNode->status & ~0xFFu ) | tempNode->status | VAR_KEYVALUE;
	VAR_KVENTNUM( tempNode ) = entnum;
	VAR_KVOFFSET( tempNode ) = VAR_ARRAYSIZE( &scrVarNodes[fieldId] );

	return scrVarPub_tempVariable;
	}
	ClearVariableValue( scrVarPub_tempVariable );
	return scrVarPub_tempVariable;
}

void ClearVariableField( unsigned short parentId, unsigned short name ) {
	VariableValueInternal *parentNode;

	if ( FindVariableIndexInternal( parentId, name ) ) {
		RemoveVariable( parentId, name );
		return;
	}

	parentNode = &scrVarNodes[parentId];
	if ( (parentNode->status & VAR_STATUS_TYPE_MASK) >= VAR_DEADTHREAD ) return;
	if ( VAR_TYPE( parentNode ) == VAR_ENTITY ) {
		if ( FindArrayVariable( scrVarPub_classMap[ VAR_NAME( parentNode ) ].id, name ) ) {
			Scr_Error( "cannot set entity builtin key/value to undefined" );
		}
	}
}

void RemoveVariable( unsigned short parentId, unsigned int name ) {
	unsigned short          handle = FindVariableIndexInternal( parentId, name );
	Variable               *slot = &scrVarIndirections[handle];
	VariableValueInternal  *entry = &scrVarNodes[slot->id];

	MakeVariableExternal( slot, &scrVarNodes[parentId] );
	FreeValueInternal( entry );
}

void RemoveObjectVariable( unsigned short parentId, unsigned short childId ) {
	RemoveVariable( parentId, (unsigned int)childId + VAR_NAME_OBJECT_BASE );
}

void SafeRemoveArrayVariable( unsigned short parentId, unsigned int index ) {
	SafeRemoveVariable( parentId, GetInternalVariableIndex( index ) );
}

void RemoveArrayVariable( unsigned short parentId, unsigned int index ) {
	RemoveVariable( parentId, GetInternalVariableIndex( index ) );
}

void SafeRemoveVariable( unsigned short parentId, unsigned int name ) {
	unsigned short          handle = FindVariableIndexInternal( parentId, name );
	Variable               *slot;
	VariableValueInternal  *entry;

	if ( !handle ) {
		return;
	}
	slot = &scrVarIndirections[handle];
	entry = &scrVarNodes[slot->id];
	MakeVariableExternal( slot, &scrVarNodes[parentId] );
	FreeValueInternal( entry );
}

void ClearObjectInternal( unsigned short id ) {
	Variable       *slot;
	unsigned short  childId;
	VariableValueInternal *parent = &scrVarNodes[id];

	slot = &scrVarIndirections[ parent->nextSibling ];
	childId = slot->id;
	while ( childId != id ) {
		MakeVariableExternal( slot, parent );
		slot = &scrVarIndirections[ scrVarNodes[childId].nextSibling ];
		childId = slot->id;
	}

	childId = scrVarIndirections[ parent->nextSibling ].id;
	while ( childId != id ) {
		VariableValueInternal *child = &scrVarNodes[childId];
		childId = scrVarIndirections[child->nextSibling].id;
		FreeValueInternal( child );
	}
}

void ClearObject( unsigned short id ) {
	AddRefToObject( id );
	ClearObjectInternal( id );
	RemoveRefToObject( id );
}

unsigned short GetThreadNotifyName( unsigned short id ) {
	return (unsigned short)VAR_NAME( &scrVarNodes[id] );
}

void SetThreadNotifyName( unsigned short id, unsigned short name ) {
	SL_AddRefToString( name );
	scrVarNodes[id].status |= (unsigned int)name << VAR_STATUS_NAME_SHIFT;
}

void ClearThreadNotifyName( unsigned short id ) {
	SL_RemoveRefToString( GetThreadNotifyName( id ) );
	scrVarNodes[id].status &= 0xFF;
}

void KillThread( unsigned short id ) {
	unsigned short endonId;
	unsigned short self;
	unsigned short pauseSlot;
	unsigned short bucket;

	AddRefToObject( id );
	ClearObjectInternal( id );

	endonId = VAR_SELF( &scrVarNodes[id] );
	RemoveRefToObject( endonId );

	self = VAR_SELF( &scrVarNodes[id] );

	pauseSlot = FindObjectVariable( scrVarPub_pauseArrayId, id );
	if ( pauseSlot ) {
		bucket = VAR_OBJECTID( &scrVarNodes[pauseSlot] );

		for ( ;; ) {
			unsigned short          entry;
			unsigned short          waiter;
			unsigned short          handle;

			entry = FindNextSibling( bucket );
			if ( !entry ) {
				break;
			}
			waiter = (unsigned short)VAR_NAME( &scrVarNodes[entry] );

			handle = FindVariableIndexInternal( bucket,
					(unsigned int)waiter + VAR_NAME_OBJECT_BASE );
			VM_CancelNotify( waiter,
					VAR_OBJECTID( &scrVarNodes[ scrVarIndirections[handle].id ] ) );

			scrVarNodes[waiter].status =
				( scrVarNodes[waiter].status & ~VAR_STATUS_TYPE_MASK ) | VAR_DEADTHREAD;

			RemoveVariable( bucket, (unsigned int)waiter + VAR_NAME_OBJECT_BASE );

			RemoveRefToObject( id );
		}

		RemoveObjectVariable( scrVarPub_pauseArrayId, id );
	}

	if ( GetThreadNotifyName( id ) ) {
		pauseSlot = FindObjectVariable( scrVarPub_pauseArrayId, self );
		bucket    = VAR_OBJECTID( &scrVarNodes[pauseSlot] );

		VM_CancelNotify( id,
			VAR_OBJECTID( &scrVarNodes[ FindObjectVariable( bucket, id ) ] ) );

		bucket = VAR_OBJECTID( &scrVarNodes[
			FindObjectVariable( scrVarPub_pauseArrayId, self ) ] );
		RemoveObjectVariable( bucket, id );

		if ( VAR_ARRAYSIZE( &scrVarNodes[bucket] ) == 0 ) {
			RemoveObjectVariable( scrVarPub_pauseArrayId, self );
		}
	}

	scrVarNodes[id].status = ( scrVarNodes[id].status & ~VAR_STATUS_TYPE_MASK ) | VAR_DEADTHREAD;
	RemoveRefToObject( id );
}

void SetVariableValue( unsigned short id, VariableValue *value ) {
	VariableValueInternal *node = &scrVarNodes[id];

	RemoveRefToValue( VAR_TYPE( node ), node->u );
	node->status &= ~VAR_STATUS_TYPE_MASK;
	node->status |= (unsigned int)value->type;
	node->u = value->u;
}

void SetNewVariableValue( unsigned short id, VariableValue *value ) {
	VariableValueInternal *node = &scrVarNodes[id];

	node->status |= (unsigned int)value->type;
	node->u = value->u;
}

VariableValue *GetVariableValueAddress( unsigned short id ) {
	return (VariableValue *)&scrVarNodes[id];
}

void ClearVariableValue( unsigned short id ) {
	VariableValueInternal *node = &scrVarNodes[id];

	RemoveRefToValue( VAR_TYPE( node ), node->u );
	node->status &= VAR_STATUS_STAT_MASK;
}

void SetVariableFieldValue( unsigned short id, VariableValue *value ) {
	VariableValueInternal *node = &scrVarNodes[id];
	switch (node->status & VAR_STATUS_TYPE_MASK) {
	case VAR_KEYVALUE:
		SetEntityFieldValue__FUiiiP13VariableValue(node->status >> 8, VAR_KVENTNUM(node), VAR_KVOFFSET(node), value);
		return;
	case VAR_OBJECT:
		RemoveRefToObject(VAR_OBJECTID(node));
		break;
	case VAR_STRING:
	case VAR_ISTRING:
		SL_RemoveRefToString(node->u.stringValue);
		break;
	case VAR_VECTOR:
		RemoveRefToVector(node->u.vectorValue);
		break;
	}
	node->status &= ~VAR_STATUS_TYPE_MASK;
	node->status |= (unsigned int)value->type;
	node->u = value->u;
}

void GetVariableValue( unsigned short id, VariableValue *value ) {
	VariableValueInternal *entry = &scrVarNodes[id];

	value->type = VAR_TYPE( entry );
	value->u = entry->u;
}

void GetVariableFieldValue( unsigned short id, VariableValue *value ) {
	VariableValueInternal *node = &scrVarNodes[id];
	unsigned int type = node->status & VAR_STATUS_TYPE_MASK;
	switch(type) {
	case VAR_KEYVALUE:
		GetEntityFieldValue__FUiiiP13VariableValue(VAR_NAME(node), VAR_KVENTNUM(node), VAR_KVOFFSET(node), value);
		if (value->type == VAR_OBJECT && GetVarType(value->u.halfword.lo) == VAR_ARRAY) {
			id = value->u.halfword.lo;
			RemoveRefToObject(id);
			value->u.halfword.lo = Scr_AllocArray();
			CopyArray(id, value->u.halfword.lo);
		}
		return;
	case VAR_OBJECT:
		AddRefToObject(VAR_OBJECTID(node));
		break;
	case VAR_STRING:
	case VAR_ISTRING:
		SL_AddRefToString(node->u.stringValue);
		break;
	case VAR_VECTOR:
		AddRefToVector(node->u.vectorValue);
		break;
	}
	value->type = type;
	value->u = node->u;
}

void GetSizeValue( VariableValue *value ) {
	if ( value->type == VAR_OBJECT ) {
		unsigned short object = value->u.halfword.lo;
		VariableValueInternal *objectNode = &scrVarNodes[object];
		int size;

		value->type = VAR_INTEGER;
		if ( VAR_TYPE(objectNode) == VAR_ARRAY ) {
			size = VAR_ARRAYSIZE(objectNode);
		} else {
			size = 1;
		}
		value->u.intValue = size;
		RemoveRefToObject( object );
		return;
	}

	if ( value->type == VAR_STRING ) {
		unsigned short  handle = value->u.stringValue;
		const char     *text;

		value->type = VAR_INTEGER;
		text = SL_ConvertToString( handle );
		value->u.intValue = (int)strlen( text );
		SL_RemoveRefToString( handle );
		return;
	}

	Scr_Error( va( "size cannot be applied to %s", var_typename[value->type] ) );
}

unsigned int GetArraySize( unsigned short id ) {
	return VAR_ARRAYSIZE( &scrVarNodes[id] );
}

unsigned short FindNextSibling( unsigned short id ) {
	unsigned short nextSibling = scrVarNodes[id].nextSibling;

	if ( ( scrVarNodes[ scrVarIndirections[nextSibling].id ].status
			& VAR_STATUS_TYPE_MASK ) < VAR_THREAD ) {
		return scrVarIndirections[nextSibling].id;
	}
	return 0;

}

unsigned int GetVariableName( unsigned short id ) {
	return VAR_NAME( &scrVarNodes[id] );
}

unsigned short GetVariableKeyObject( unsigned short id ) {
	return (unsigned short)( VAR_NAME( &scrVarNodes[id] ) - VAR_NAME_OBJECT_BASE );
}

unsigned int GetEntityType( unsigned short id ) {
	VariableValueInternal *entityValue = &scrVarNodes[id];

	return VAR_NAME( entityValue );
}

unsigned short GetSelf( unsigned short id ) {
	return VAR_SELF( &scrVarNodes[id] );
}

unsigned int GetEntnum( unsigned short id ) {
	return VAR_ENTNUM( &scrVarNodes[id] );
}

unsigned short GetObject( unsigned short id ) {
	VariableValueInternal *node = &scrVarNodes[id];

	if ( VAR_TYPE( node ) == VAR_UNDEFINED ) {
		node->status |= VAR_OBJECT;
		VAR_OBJECTID( node ) = AllocObject();
	}
	return VAR_OBJECTID( node );
}

unsigned short GetArray( unsigned short id ) {
	VariableValueInternal *node = &scrVarNodes[id];

	if ( VAR_TYPE( node ) == VAR_UNDEFINED ) {
		node->status |= VAR_OBJECT;
		VAR_OBJECTID( node ) = Scr_AllocArray();
	}
	return VAR_OBJECTID( node );
}

unsigned short FindObject( unsigned short id ) {
	return VAR_OBJECTID( &scrVarNodes[id] );
}

qboolean IsFieldObject( unsigned short id ) {
	VariableValueInternal *entryValue;

	entryValue = &scrVarNodes[id];
	return (qboolean)( ( entryValue->status & VAR_STATUS_TYPE_MASK ) < VAR_ARRAY );
}

qboolean Scr_IsThreadAlive( unsigned short id ) {
	return VAR_TYPE( &scrVarNodes[id] ) == VAR_THREAD ? qtrue : qfalse;
}

int GetVarType( unsigned short id ) {
	return VAR_TYPE( &scrVarNodes[id] );
}

unsigned short CastFieldObject( VariableValue *value ) {
	VariableValue   objectValue;
	int             type;

	if ( value->type == VAR_OBJECT ) {
		type = GetVarType( value->u.halfword.lo );
		if ( type < VAR_ARRAY ) {
			objectValue.type = VAR_OBJECT;
			objectValue.u.halfword.lo = value->u.halfword.lo;
			SetVariableValue( scrVarPub_tempVariable, &objectValue );
			return objectValue.u.halfword.lo;
		}
		Scr_Error( va( "%s is not an object", var_typename[type] ) );
	}
	Scr_Error( va( "%s is not an object", var_typename[value->type] ) );
	return 0;
}

void CopyArray( unsigned short sourceId, unsigned short destId ) {
	Variable *childSlot = &scrVarIndirections[scrVarNodes[sourceId].nextSibling];
	unsigned short childId = childSlot->id;

	while ( childId != sourceId ) {
		VariableValueInternal  *childNode = &scrVarNodes[childId];
		int                     childType = GetVarType( childId );
		Variable *destSlot = &scrVarIndirections[GetVariableIndexInternal(destId, GetVariableName(childId))];
		unsigned short          destChild = destSlot->id;
		VariableValueInternal  *destNode = &scrVarNodes[destChild];

		destNode->status |= (unsigned int)childType;

		if ( childType != VAR_OBJECT ) {
			destNode->u = childNode->u;
			AddRefToValue( childType, childNode->u );
		} else {
			if ( GetVarType( VAR_OBJECTID(childNode) ) == VAR_ARRAY ) {
				VAR_OBJECTID(destNode) = Scr_AllocArray();
				CopyArray( VAR_OBJECTID(childNode), VAR_OBJECTID(destNode) );
			} else {
				VAR_OBJECTID(destNode) = VAR_OBJECTID(childNode);
				AddRefToObject( VAR_OBJECTID(childNode) );
			}
		}

		childSlot = &scrVarIndirections[childNode->nextSibling];
		childId = childSlot->id;
	}
}

void EvalArray( VariableValue *index, VariableValue *container ) {
	unsigned short  childId;
	unsigned short  stringValue;
	const char     *s;
	const float    *vectorValue;
	VariableValueInternal *arrayValue;
	char            c[2];

	switch ( container->type ) {
	case VAR_STRING:
		if ( index->type == VAR_INTEGER ) {
			if ( index->u.intValue >= 0 ) {
				stringValue = container->u.stringValue;
				s = SL_ConvertToString( stringValue );
				if ( (unsigned int)index->u.intValue < strlen( s ) ) {
					index->type = VAR_STRING;
					c[0] = s[index->u.intValue];
					c[1] = 0;
					index->u.stringValue = SL_GetStringOfLen( c, 0, 2, 14 );
					SL_RemoveRefToString( stringValue );
					return;
				}
			}
			Scr_Error( va( "string index %d out of range", index->u.intValue ) );
		}
		Scr_Error( va( "%s is not a string index", var_typename[index->type] ) );
	case VAR_VECTOR:
		if ( index->type == VAR_INTEGER ) {
			if ( index->u.uintValue < 3 ) {
				vectorValue = container->u.vectorValue;
				index->type = VAR_FLOAT;
				index->u.floatValue = vectorValue[index->u.intValue];
				RemoveRefToVector( vectorValue );
				return;
			}
			Scr_Error( va( "vector index %d out of range", index->u.intValue ) );
		}
		Scr_Error( va( "%s is not a vector index", var_typename[index->type] ) );
	case VAR_OBJECT:
		arrayValue = &scrVarNodes[container->u.halfword.lo];
		if ( VAR_TYPE( arrayValue ) != VAR_ARRAY ) {
			scrVarPub_error_index = 1;
			Scr_Error( va( "%s is not an array", var_typename[ VAR_TYPE( arrayValue ) ] ) );
		}

		switch ( index->type ) {
		case VAR_INTEGER:
			if ( IsValidArrayIndex( index->u.uintValue ) ) {
				childId = FindArrayVariable( container->u.halfword.lo, index->u.intValue );
				break;
			}
			Scr_Error( va( "array index %d out of range", index->u.intValue ) );
		case VAR_STRING:
			childId = FindVariable( container->u.halfword.lo, index->u.stringValue );
			SL_RemoveRefToString( index->u.stringValue );
			break;
		default:
			Scr_Error( va( "%s is not an array index", var_typename[index->type] ) );
			return;
		}
		if ( childId ) {
			GetVariableValue( childId, index );
			AddRefToValue( index->type, index->u );
			RemoveRefToObject( container->u.halfword.lo );
		} else {
			RemoveRefToObject( container->u.halfword.lo );
			index->type = VAR_UNDEFINED;
		}
		return;
	default:
		scrVarPub_error_index = 1;
		Scr_Error( va( "%s is not an array, string, or vector", var_typename[container->type] ) );
		return;
	}
}

extern VariableValue *scrVmPub_top;
extern int scrVmPub_inparamcount;
static __forceinline int Var_ResolveArrayObject( VariableValueInternal *node, VariableUnion *arrayU,
								   VariableValue *index ) {
	int type = VAR_TYPE( node );

	*arrayU = node->u;

	while ( type != VAR_OBJECT ) {
		if (type != VAR_KEYVALUE) break;
		scrVmPub_top = index;
		index[1].type = VAR_UNDEFINED;
		( (int (*)( unsigned int, int, int ))scrImport_GetObjectField )( VAR_NAME(node), VAR_KVENTNUM(node), VAR_KVOFFSET(node) );
		scrVmPub_inparamcount = 0;
		*arrayU = index[1].u;
		type = index[1].type;
		RemoveRefToValue( type, index[1].u );
	}
	return type;
}

unsigned short Scr_EvalArrayIndex_m( unsigned short id, VariableValue *index ) {
	VariableValueInternal  *entryValue;
	VariableValueInternal  *arrayValue;
	VariableValue           resolvedArray;
	unsigned short          handle;
	unsigned short          name;

	entryValue = &scrVarNodes[id];
	resolvedArray.u = entryValue->u;
	resolvedArray.type = VAR_TYPE( entryValue );
	while ( resolvedArray.type != VAR_OBJECT ) {
		if ( resolvedArray.type != VAR_KEYVALUE ) {
			scrVarPub_error_index = 1;
			Scr_Error( va( "%s is not an array", var_typename[resolvedArray.type] ) );
			break;
		}
		if ( resolvedArray.type == VAR_KEYVALUE ) {
			GetEntityFieldValue__FUiiiP13VariableValue( VAR_NAME( entryValue ), VAR_KVENTNUM( entryValue ),
														 VAR_KVOFFSET( entryValue ), index + 1 );
			resolvedArray = index[1];
			RemoveRefToValue( resolvedArray.type, resolvedArray.u );
		}
	}

	arrayValue = &scrVarNodes[resolvedArray.u.halfword.lo];
	if ( VAR_TYPE( arrayValue ) != VAR_ARRAY ) {
		scrVarPub_error_index = 1;
		Scr_Error( va( "%s is not an array", var_typename[ VAR_TYPE( arrayValue ) ] ) );
	}

	if ( index->type == VAR_INTEGER ) {
		if ( IsValidArrayIndex( index->u.uintValue ) ) {
			handle = FindArrayVariableIndex( resolvedArray.u.halfword.lo, index->u.uintValue );
			if ( handle ) {
				return scrVarIndirections[handle].id;
			}
		} else {
			Scr_Error( va( "array index %d out of range", index->u.intValue ) );
		}
	} else if ( index->type == VAR_STRING ) {
		name = index->u.stringValue;
		handle = FindVariableIndexInternal( resolvedArray.u.halfword.lo, name );
		if ( handle ) {
			SL_RemoveRefToString( name );
			return scrVarIndirections[handle].id;
		}
	} else {
		Scr_Error( va( "%s is not an array index", var_typename[index->type] ) );
	}
	Scr_Error( "array index does not exist" );
	return 0;
}

unsigned short EvalArrayRef( unsigned short id, VariableValue *index ) {
	VariableValueInternal  *entryValue;
	VariableValueInternal  *arrayValue;
	VariableValue           resolvedArray;
	unsigned short          source;
	unsigned short          handle;

	entryValue = &scrVarNodes[id];
	resolvedArray.u = entryValue->u;
	resolvedArray.type = VAR_TYPE( entryValue );
	for ( ;; ) {
		if ( resolvedArray.type == VAR_UNDEFINED ) {
			resolvedArray.u.halfword.lo = Scr_AllocArray();
			entryValue->status |= VAR_OBJECT;
			entryValue->u = resolvedArray.u;
			goto add_index;
		}
		if ( resolvedArray.type == VAR_OBJECT ) {
			break;
		}
		if ( resolvedArray.type != VAR_KEYVALUE ) {
			scrVarPub_error_index = 1;
			switch ( resolvedArray.type ) {
			case VAR_STRING:
				Scr_Error( "string characters cannot be individually changed" );
			case VAR_VECTOR:
				Scr_Error( "vector components cannot be individually changed" );
			default:
				Scr_Error( va( "%s is not an array", var_typename[resolvedArray.type] ) );
			}
			break;
		}
		GetEntityFieldValue__FUiiiP13VariableValue( VAR_NAME( entryValue ), VAR_KVENTNUM( entryValue ),
													 VAR_KVOFFSET( entryValue ), index + 1 );
		resolvedArray = index[1];
		RemoveRefToValue( resolvedArray.type, resolvedArray.u );
	}

	arrayValue = &scrVarNodes[resolvedArray.u.halfword.lo];
	if ( VAR_TYPE( arrayValue ) != VAR_ARRAY ) {
		scrVarPub_error_index = 1;
		Scr_Error( va( "%s is not an array", var_typename[ VAR_TYPE( arrayValue ) ] ) );
	}

	if ( VAR_REFCOUNT( arrayValue ) ) {
		source = resolvedArray.u.halfword.lo;
		RemoveRefToObject( source );
		resolvedArray.u.halfword.lo = Scr_AllocArray();
		CopyArray( source, resolvedArray.u.halfword.lo );
		entryValue->u = resolvedArray.u;
	}

add_index:
	if ( index->type == VAR_INTEGER ) {
		if ( IsValidArrayIndex( index->u.uintValue ) ) {
			return scrVarIndirections[ GetArrayVariableIndex( resolvedArray.u.halfword.lo, index->u.uintValue ) ].id;
		}
		Scr_Error( va( "array index %d out of range", index->u.intValue ) );
	}

	if ( index->type == VAR_STRING ) {
		handle = scrVarIndirections[ GetVariableIndexInternal( resolvedArray.u.halfword.lo, index->u.stringValue ) ].id;
		SL_RemoveRefToString( index->u.stringValue );
		return handle;
	}
	Scr_Error( va( "%s is not an array index", var_typename[index->type] ) );
	return 0;
}

void ClearArray( unsigned short id, VariableValue *index ) {
	VariableValueInternal  *entryValue;
	VariableValueInternal  *arrayValue;
	VariableValue           resolvedArray;

	entryValue = &scrVarNodes[id];
	resolvedArray.u = entryValue->u;
	resolvedArray.type = VAR_TYPE( entryValue );
	while ( resolvedArray.type != VAR_OBJECT ) {
		if ( resolvedArray.type != VAR_KEYVALUE ) {
			scrVarPub_error_index = 1;
			Scr_Error( va( "%s is not an array", var_typename[resolvedArray.type] ) );
			break;
		}
		if ( resolvedArray.type == VAR_KEYVALUE ) {
			GetEntityFieldValue__FUiiiP13VariableValue( VAR_NAME( entryValue ), VAR_KVENTNUM( entryValue ),
														 VAR_KVOFFSET( entryValue ), index + 1 );
			resolvedArray = index[1];
			RemoveRefToValue( resolvedArray.type, resolvedArray.u );
		}
	}

	arrayValue = &scrVarNodes[resolvedArray.u.halfword.lo];
	if ( VAR_TYPE( arrayValue ) != VAR_ARRAY ) {
		scrVarPub_error_index = 1;
		Scr_Error( va( "%s is not an array", var_typename[ VAR_TYPE( arrayValue ) ] ) );
	}

	if ( index->type == VAR_INTEGER ) {
		if ( IsValidArrayIndex( index->u.uintValue ) ) {
			SafeRemoveArrayVariable( resolvedArray.u.halfword.lo, index->u.uintValue );
			return;
		}
		Scr_Error( va( "array index %d out of range", index->u.intValue ) );
	}

	if ( index->type == VAR_STRING ) {
		SafeRemoveVariable( resolvedArray.u.halfword.lo, index->u.stringValue );
		SL_RemoveRefToString( index->u.stringValue );
	} else {
		Scr_Error( va( "%s is not an array index", var_typename[index->type] ) );
	}
}

void GetEmptyArray( VariableValue *value ) {
	value->type = VAR_OBJECT;
	value->u.halfword.lo = Scr_AllocArray();
}

void SetEmptyArray( unsigned short id ) {
	VariableValueInternal *node = &scrVarNodes[id];

	node->status |= VAR_OBJECT;
	VAR_OBJECTID( node ) = Scr_AllocArray();
}

void Scr_SetClassMap( scrClassMapEntry_t *classMap, unsigned int classCount ) {
	unsigned int i;

	scrVarPub_classMap = classMap;
	scrVarPub_classNum = classCount;

	for ( i = 0; i < classCount; i++ ) {
		VariableValueInternal  *node;
		unsigned short          child;

		child = scrVarIndirections[ GetVariableIndexInternal( scrVarPub_entId, i ) ].id;
		node  = &scrVarNodes[child];
		if ( VAR_TYPE( node ) == VAR_UNDEFINED ) {
			node->status |= VAR_OBJECT;
			VAR_OBJECTID( node ) = Scr_AllocArray();
		}

		child = scrVarIndirections[ GetVariableIndexInternal( scrVarPub_classId, i ) ].id;
		node  = &scrVarNodes[child];
		if ( VAR_TYPE( node ) == VAR_UNDEFINED ) {
			node->status |= VAR_OBJECT;
			VAR_OBJECTID( node ) = Scr_AllocArray();
		}

		classMap[i].id = VAR_OBJECTID( node );
	}
}

void Scr_RemoveClassMap( void ) {
	unsigned int i;

	if ( !scr_inited ) {
		return;
	}

	for ( i = 0; i < scrVarPub_classNum; i++ ) {
		unsigned short handle;

		handle = FindVariableIndexInternal( scrVarPub_classId, i );
		if ( handle ) {
			Variable *slot = &scrVarIndirections[handle];
			VariableValueInternal *child = &scrVarNodes[slot->id];

			MakeVariableExternal( slot,
				&scrVarNodes[ scrVarPub_classId ] );
			FreeValueInternal( child );
		}

		handle = FindVariableIndexInternal( scrVarPub_entId, i );
		if ( handle ) {
			Variable *slot = &scrVarIndirections[handle];
			VariableValueInternal *child = &scrVarNodes[slot->id];

			MakeVariableExternal( slot,
				&scrVarNodes[ scrVarPub_entId ] );
			FreeValueInternal( child );
		}
	}
}

void Scr_AddClassField( unsigned short classId, const char *name, unsigned short offset ) {
	unsigned short          canonical;
	unsigned short          handle;
	unsigned short          childId;
	VariableValueInternal  *node;

	canonical = scrString_canonicalMap[ SL_FindStringOfLen( name, strlen( name ) + 1 ) ];
	if ( canonical ) {
		childId = scrVarIndirections[
			GetVariableIndexInternal( classId, GetInternalVariableIndex( canonical ) ) ].id;
		node = &scrVarNodes[childId];
		node->status = ( node->status & ~VAR_STATUS_TYPE_MASK ) | VAR_INTEGER;
		VAR_KVOFFSET( node ) = offset;
	}

	handle = SL_GetStringOfLen( name, 0, strlen( name ) + 1, SCR_STRING_MT_TYPE_FIELD );
	childId = scrVarIndirections[ GetVariableIndexInternal( classId, handle ) ].id;
	SL_RemoveRefToString( handle );

	node = &scrVarNodes[childId];
	VAR_KVOFFSET( node ) = offset;
	node->status = ( node->status & ~VAR_STATUS_TYPE_MASK ) | VAR_INTEGER;
}

int Scr_GetOffset( unsigned short classId, const char *name ) {
	unsigned short handle = SL_ConvertFromString( name );
	unsigned short childId = FindVariable( classId, handle );

	if ( childId ) {
		return VAR_KVOFFSET( &scrVarNodes[childId] );
	}
	return -1;
}

unsigned short FindEntityId( int entnum, int classnum ) {
	unsigned short classRoot;
	unsigned short childId;

	classRoot = VAR_OBJECTID( &scrVarNodes[
		scrVarIndirections[ FindVariableIndexInternal( scrVarPub_entId, classnum ) ].id ] );

	childId = FindArrayVariable( classRoot, entnum );
	if ( !childId ) {
		return 0;
	}
	return VAR_OBJECTID( &scrVarNodes[childId] );
}

unsigned short Scr_GetEntityId( int entnum, int classnum ) {
	unsigned short          classRoot;
	unsigned short          childId;
	VariableValueInternal  *node;
	unsigned short object;

	classRoot = VAR_OBJECTID( &scrVarNodes[
		scrVarIndirections[ FindVariableIndexInternal( scrVarPub_entId, classnum ) ].id ] );

	childId = GetArrayVariable( classRoot, entnum );
	node = &scrVarNodes[childId];

	if ( VAR_TYPE( node ) != VAR_UNDEFINED ) {
		return VAR_OBJECTID( node );
	}

	object = AllocEntity( classnum, (unsigned short)entnum );
	node = &scrVarNodes[childId];
	node->status |= VAR_OBJECT;
	VAR_OBJECTID(node) = object;
	return object;

}

void Scr_FreeEntityNum( int entnum, int classnum ) {
	unsigned short          classRoot;
	unsigned short          childId;
	unsigned short          entityId;
	VariableValueInternal  *entry;

	if ( !scr_inited ) {
		return;
	}

	classRoot = VAR_OBJECTID( &scrVarNodes[
		scrVarIndirections[ FindVariableIndexInternal( scrVarPub_entId, classnum ) ].id ] );

	childId = FindArrayVariable( classRoot, entnum );
	if ( !childId ) {
		return;
	}

	entityId = VAR_OBJECTID( &scrVarNodes[childId] );
	entry = &scrVarNodes[entityId];
	entry->status = ( entry->status & ~VAR_STATUS_TYPE_MASK ) | VAR_DEADENTITY;

	AddRefToObject( entityId );
	VM_TerminateNotifyList( entityId );
	ClearObjectInternal( entityId );
	RemoveRefToObject( entityId );

	RemoveArrayVariable( classRoot, entnum );
}

void CopyEntity( unsigned short sourceId, unsigned short destId ) {
	unsigned short childId;

	for ( childId = FindNextSibling( sourceId ); childId; childId = FindNextSibling( childId ) ) {
		VariableValueInternal *childNode = &scrVarNodes[childId];

		if ( VAR_NAME( childNode ) != VAR_NAME_OBJECT_LIMIT ) {
			unsigned short          destChild;
			VariableValueInternal  *destNode;
			unsigned int            status;

			destChild = scrVarIndirections[
				GetVariableIndexInternal( destId, VAR_NAME( childNode ) ) ].id;
			destNode = &scrVarNodes[destChild];

			status = childNode->status & ~VAR_STATUS_STAT_MASK;
			destNode->status |= status;
			{ VariableUnion value = childNode->u;
			  destNode->u = value;
			  AddRefToValue((int)(status & VAR_STATUS_TYPE_MASK), value); }
		}
	}
}

void Scr_CopyEntityNum( int fromEntnum, int toEntnum, int classnum ) {
	unsigned short sourceId = FindEntityId( fromEntnum, classnum );

	if ( !sourceId ) {
		return;
	}
	if ( !FindNextSibling( sourceId ) ) {
		return;
	}
	CopyEntity( sourceId, Scr_GetEntityId( toEntnum, classnum ) );
}

unsigned short GetArrayVariable__FUsi( unsigned short p, int i ) {
	return GetArrayVariable( p, i );
}

#define SCR_SAVE_IDMAP_SIZE     ( VARIABLELIST_SIZE * (int)sizeof( unsigned short ) )

int Scr_LoadRead( int len );   /* scr_import.c */

void WriteByte( unsigned char value ) {
	*(unsigned char *)TempMalloc( 1 ) = value;
}

char ReadByte( void ) {
	return *(unsigned char *)scrSave_readPos++;
}

void WriteShort( unsigned short value ) {
	*(unsigned short *)TempMalloc( 2 ) = value;
}

__int16 ReadShort( void ) {
	__int16 value = *(unsigned short *)scrSave_readPos;

	scrSave_readPos += 2;
	return value;
}

void WriteString( unsigned short id ) {
	const char *text = SL_ConvertToString(id);
	strcpy((char *)TempMalloc((int)strlen(text)+1),text);
}

void SafeWriteString( unsigned short id ) {
	if ( !id ) {
		WriteByte( 0 );
		return;
	}
	WriteByte( 1 );
	WriteString( id );
}

__int16 ReadString( void ) {
	unsigned int  len = strlen( (const char *)scrSave_readPos ) + 1;
	__int16       handle;

	handle = SL_GetStringOfLen( (char *)scrSave_readPos, 0, len, SCR_STRING_MT_TYPE_TEMP );
	scrSave_readPos += len;
	return handle;
}

__int16 SafeReadString( void ) {
	__int16 string;

	if ( ReadByte() ) {
		string = ReadString();
	} else {
		string = 0;
	}
	return string;
}

void WriteFloat( float value ) {
	*(float *)TempMalloc( 4 ) = value;
}

float ReadFloat( void ) {
	float value = *(float *)scrSave_readPos;

	scrSave_readPos += 4;
	return value;
}

void WriteVector( const float *v ) {
	WriteFloat(v[0]);
	WriteFloat(v[1]);
	WriteFloat(v[2]);
}

float *ReadVector( void ) {
	float value[3];
	value[0] = (float)ReadFloat();
	value[1] = (float)ReadFloat();
	value[2] = (float)ReadFloat();
	return (float *)AllocVector__FPCf(value).vectorValue;
}

void WriteInt( int value ) {
	*(int *)TempMalloc( 4 ) = value;
}

int ReadInt( void ) {
	int value = *(unsigned int *)scrSave_readPos;

	scrSave_readPos += 4;
	return value;
}

int *__cdecl WriteCodepos( int codePos ) {
	int  offset;
	int *dest;

	offset = codePos ? codePos - scrVarPub_programBuffer : -1;
	dest = (int *)TempMalloc( 4 );
	*dest = offset;
	return dest;
}

int ReadCodepos( void ) {
	int offset = *(int *)scrSave_readPos;

	scrSave_readPos += 4;
	if ( offset >= 0 ) {
		return scrVarPub_programBuffer + offset;
	}
	return 0;
}

void WriteId( unsigned short id ) {
	WriteShort( scrSave_idToSaveId[id] );
}

unsigned short ReadId( void ) {
	unsigned short saveId = *(unsigned short *)scrSave_readPos;
	unsigned short id;

	scrSave_readPos += 2;
	id = scrSave_saveIdToId[saveId];
	AddRefToObject( id );
	return id;
}

void WriteBuffer( int len, const void *buf ) {
	char *dest;

	dest = (char *)TempMalloc( len );
	Com_Memcpy( dest, buf, len );
}

void ReadBuffer( char *buf, int len ) {
	Com_Memcpy( buf, scrSave_readPos, len );
	scrSave_readPos += len;
}

__int16 __cdecl Scr_ConvertThreadToSave( unsigned __int16 id ) {
	if ( !id ) {
		return 0;
	}
	AddSaveObject( id );
	return scrSave_idToSaveId[id];
}

unsigned short Scr_ConvertThreadFromLoad( unsigned int handle ) {
	unsigned short saveId = (unsigned short)handle;
	unsigned short id;

	if ( !saveId ) {
		return 0;
	}
	id = scrSave_saveIdToId[saveId];
	AddRefToObject( id );
	return id;
}

void WriteStack( const VariableStackBuffer *buf ) {
	unsigned short count = buf->size;
	const char *entry;
	int remaining;
	WriteShort(count);
	WriteInt((int)buf->pos);
	WriteCodepos((int)buf->codePos);
	WriteId(buf->objectId);
	entry = (const char *)buf + SCR_STACKBUFFER_HEADER;
	if (!count) return;
	remaining = count;
	do {
		unsigned char type = (unsigned char)*entry++;
		VariableUnion value = *(const VariableUnion *)entry;
		entry += sizeof(VariableUnion);
		DoSaveEntryInternal(type,value);
	} while (--remaining);
}

VariableStackBuffer *ReadStack( void ) {
	VariableStackBuffer *buf;
	unsigned short       count;
	int                  codePos;
	char                *entry;
	int                  i;

	count = *(unsigned short *)scrSave_readPos;
	scrSave_readPos += 2;

	i = count;
	buf = (VariableStackBuffer *)MT_Alloc(
			SCR_STACKENTRY_SIZE * i + SCR_STACKBUFFER_HEADER, 1 );
	buf->size = count;

	buf->pos = *(const char **)scrSave_readPos;
	scrSave_readPos += 4;

	codePos = *(const int *)scrSave_readPos;
	scrSave_readPos += 4;
	buf->codePos = codePos >= 0 ? (const char *)(scrVarPub_programBuffer + codePos) : NULL;

	buf->objectId = ReadId();

	entry = (char *)buf + SCR_STACKBUFFER_HEADER;
	if (count) do {
		VariableValue value;

		DoLoadEntryInternal( &value );
		*entry++ = (char)value.type;
		*(VariableUnion *)entry = value.u;
		entry += sizeof(VariableUnion);
	} while (--i);
	return buf;
}

void AddSaveStack( const VariableStackBuffer *buf ) {
	const char *entry = (const char *)buf;
	unsigned short count;
	int remaining;
	AddSaveObject(((const VariableStackBuffer *)entry)->objectId);
	count = ((const VariableStackBuffer *)entry)->size;
	entry += SCR_STACKBUFFER_HEADER;
	if (!count) return;
	remaining = count;
	do {
		unsigned char type = (unsigned char)*entry++;
		VariableUnion value = *(const VariableUnion *)entry;
		entry += sizeof(VariableUnion);
		AddSaveEntry(type,value);
	} while (--remaining);
}

void AddSaveEntry( unsigned char type, VariableUnion u ) {
	switch ( type ) {
	case VAR_OBJECT:
		AddSaveObject( u.halfword.lo );
		break;
	case VAR_STACK:
		AddSaveStack( (const VariableStackBuffer *)u.pointerValue );
		break;
	}
}

void AddSaveEntry__FP21VariableValueInternal( VariableValueInternal *node ) {
	AddSaveEntry( (unsigned char)VAR_TYPE( node ), node->u );
}

float Scr_GetEntryUsage( unsigned char type, VariableUnion u ) {
	if (type == VAR_OBJECT) {
		VariableValueInternal *node = &scrVarNodes[u.halfword.lo];
		if (VAR_TYPE(node) == VAR_ARRAY) {
			float usage = Scr_GetObjectUsage(u.halfword.lo);
			return usage / ((float)VAR_REFCOUNT(node) + 1.0f);
		}
	}
	return 0.0f;
}

float Scr_GetEntryUsage__FP21VariableValueInternal( VariableValueInternal *node ) {
	return Scr_GetEntryUsage( (unsigned char)VAR_TYPE( node ), node->u ) + 1.0f;
}

void DoSaveEntryInternal( unsigned char type, VariableUnion u ) {
	WriteByte( (char)type );

	switch ( type & VAR_STATUS_TYPE_MASK ) {
	case VAR_STRING:
	case VAR_ISTRING:
		WriteString( u.stringValue );
		break;
	case VAR_VECTOR:
		WriteVector(u.vectorValue);
		break;
	case VAR_FLOAT:
		WriteFloat( u.floatValue );
		break;
	case VAR_INTEGER:
		WriteInt( u.intValue );
		break;
	case VAR_ANIMATION:
		WriteInt( (int)u.uintValue );
		break;
	case VAR_CODEPOS:
	case VAR_FUNCTION:
		WriteCodepos( (int)u.codePosValue );
		break;
	case VAR_OBJECT:
		WriteId( u.halfword.lo );
		break;
	case VAR_STACK:
		WriteStack( (const VariableStackBuffer *)u.pointerValue );
		break;
	default:
		break;
	}
}

void DoSaveEntry( VariableValue *value, unsigned int name, char bIntern ) {
	DoSaveEntryInternal( (unsigned char)value->type, value->u );

	if ( bIntern && name < VAR_NAME_OBJECT_LIMIT ) {
		if ( name < VAR_NAME_OBJECT_BASE ) {
			WriteByte( 2 );
			WriteString( (unsigned short)name );
		} else {
			WriteByte( 3 );
			WriteId( (unsigned short)name );
		}
		return;
	}

	if ( name < VAR_NAME_OBJECT_BASE ) {
		WriteByte( 0 );
		WriteShort( (unsigned short)name );
	} else {
		WriteByte( 1 );
		WriteInt( (int)name );
	}
}

void DoLoadEntryInternal( VariableValue *value ) {
	unsigned char type = (unsigned char)ReadByte();

	value->type = type;

	switch ( type & VAR_STATUS_TYPE_MASK ) {
	case VAR_STRING:
	case VAR_ISTRING:
		value->u.stringValue = (unsigned short)ReadString();
		break;
	case VAR_VECTOR:
		value->u.vectorValue = (const float *)ReadVector();
		break;
	case VAR_FLOAT:
		value->u.floatValue = ReadFloat();
		break;
	case VAR_INTEGER:
		value->u.intValue = ReadInt();
		break;
	case VAR_ANIMATION:
		value->u.intValue = ReadInt();
		break;
	case VAR_CODEPOS:
	case VAR_FUNCTION:
		value->u.codePosValue = (const char *)ReadCodepos();
		break;
	case VAR_OBJECT:
		value->u.halfword.lo = ReadId();
		break;
	case VAR_STACK:
		value->u.pointerValue = ReadStack();
		break;
	default:
		break;
	}
}

unsigned int DoLoadEntry( VariableValue *value ) {
	unsigned char   tag;
	unsigned int    name;

	DoLoadEntryInternal( value );

	tag = (unsigned char)*scrSave_readPos;
	scrSave_readPos += 1;

	switch ( tag ) {
	case 0:
		name = (unsigned short)ReadShort();
		break;
	case 1:
		name = *(unsigned int *)scrSave_readPos;
		scrSave_readPos += 4;
		break;
	case 2:
		name = (unsigned short)ReadString();
		break;
	case 3:
		name = (unsigned short)ReadId() + VAR_NAME_OBJECT_BASE;
		break;
	default:
		name = 0;
		break;
	}
	return name;
}

void AddSaveObject( unsigned short id ) {
	unsigned short *saveMap = scrSave_idToSaveId;
	while (!saveMap[id]) {
		VariableValueInternal *node;
		int parentType;
		unsigned char isArray;
		unsigned short child;
		++scrSave_numSaveObjects;
		saveMap[id] = scrSave_numSaveObjects;
		scrSave_saveIdToId[scrSave_numSaveObjects] = id;
		node = &scrVarNodes[id];
		parentType = VAR_TYPE(node);
		isArray = parentType == VAR_ARRAY;
		for ( child = FindNextSibling( id ); child; child = FindNextSibling( child ) ) {
			VariableValueInternal *entry = &scrVarNodes[child];
			if (isArray) {
				unsigned int name = VAR_NAME(entry);
				if (name >= VAR_NAME_OBJECT_BASE && name < VAR_NAME_OBJECT_LIMIT) AddSaveObject((unsigned short)name);
			}
			AddSaveEntry((unsigned char)VAR_TYPE(entry),entry->u);
		}
		saveMap = scrSave_idToSaveId;
		if (parentType != VAR_THREAD) return;
		id = VAR_SELF(node);
	}
}

float Scr_GetEndonUsage( unsigned short id ) {
	unsigned short handle;
	unsigned short node;

	handle = FindVariableIndexInternal( scrVarPub_pauseArrayId,
										id + VAR_NAME_OBJECT_BASE );
	node = scrVarIndirections[handle].id;
	if ( node ) {
		return Scr_GetObjectUsage( VAR_OBJECTID( &scrVarNodes[node] ) );
	}
	return 0.0f;
}

float Scr_GetEntryUsage__FP21VariableValueInternal( VariableValueInternal *node );

float Scr_GetObjectUsage( unsigned short id ) {
	float           usage;
	unsigned short  child;

	usage = 1.0f;
	for ( child = FindNextSibling( id ); child; child = FindNextSibling( child ) ) {
		usage += Scr_GetEntryUsage__FP21VariableValueInternal( &scrVarNodes[child] );
	}
	return usage;
}

float Scr_GetThreadUsage( const VariableStackBuffer *buf, float *endonUsage ) {
	int             size;
	const char     *pos;
	float           usage;

	size  = buf->size;
	pos   = (const char *)buf + SCR_STACKBUFFER_HEADER + SCR_STACKENTRY_SIZE * size;
	usage = Scr_GetObjectUsage( buf->objectId );
	*endonUsage = Scr_GetEndonUsage( buf->objectId );

	while ( size ) {
		unsigned char   type;
		VariableUnion   u;

		pos -= 4;
		u = *(const VariableUnion *)pos;
		pos--;
		type = (unsigned char)*pos;
		size--;
		if ( type != VAR_CODEPOS ) {
			usage += Scr_GetEntryUsage( type, u );
		} else {
			pos -= 4;
			u = *(const VariableUnion *)pos;
			pos--;
			size--;
			usage += Scr_GetObjectUsage( u.halfword.lo );
			*endonUsage += Scr_GetEndonUsage( u.halfword.lo );
		}
	}
	return usage;
}

void DoSaveObjectInfo( unsigned short id ) {
	VariableValueInternal  *node = &scrVarNodes[id];
	unsigned char           status;
	unsigned char           bArray;
	unsigned short          count;
	unsigned short          child;

	status = (unsigned char)( node->status & 0x9F );
	WriteByte( (char)status );

	if ( ( status & VAR_STATUS_TYPE_MASK ) == VAR_THREAD ) {
		WriteId( VAR_SELF( node ) );
		SafeWriteString( (unsigned short)VAR_NAME( node ) );
	} else if ( ( status & VAR_STATUS_TYPE_MASK ) == VAR_ENTITY
			 || ( status & VAR_STATUS_TYPE_MASK ) == VAR_DEADENTITY ) {
		WriteShort( (short)VAR_ENTNUM( node ) );
		WriteShort( (short)VAR_NAME( node ) );
	}

	bArray = (char)( VAR_TYPE( node ) == VAR_ARRAY );

	count = 0;
	for (child = FindNextSibling(id); child; child = FindNextSibling(child)) {
		count++;
	}
	WriteShort( (short)count );

	for (child = FindNextSibling(id); child; child = FindNextSibling(child)) {
		VariableValueInternal  *entry = &scrVarNodes[child];
		VariableValue           value;

		value.type = (unsigned char)( entry->status & 0x9F );
		value.u    = entry->u;
		DoSaveEntry( &value, VAR_NAME( entry ), bArray );
	}
}

void DoLoadObjectInfo( unsigned short id ) {
	VariableValueInternal  *node = &scrVarNodes[id];
	int                     status;
	unsigned char           type;
	unsigned char           bArray;
	unsigned short          count;
	int                     i;

	type = *(unsigned char *)scrSave_readPos;
	scrSave_readPos += 1;

	status = ( node->status & ~VAR_STATUS_TYPE_MASK ) | type;
	node->status = status;
	type &= VAR_STATUS_TYPE_MASK;
	if ( type == VAR_THREAD ) {
		unsigned short saveId;
		unsigned short self;

		saveId = *(unsigned short *)scrSave_readPos;
		scrSave_readPos += 2;
		self = scrSave_saveIdToId[saveId];
		AddRefToObject( self );
		VAR_SELF( node ) = self;

		node->status |= (unsigned int)(unsigned short)SafeReadString()
						<< VAR_STATUS_NAME_SHIFT;
	} else if ( type == VAR_ENTITY || type == VAR_DEADENTITY ) {
		VAR_ENTNUM( node ) = ReadShort();
		node->status = status | (unsigned int)(unsigned short)ReadShort() << VAR_STATUS_NAME_SHIFT;
	} else if ( type == VAR_ARRAY ) {
		VAR_ARRAYSIZE( node ) = 0;
	}

	bArray = type == VAR_ARRAY ? qtrue : qfalse;

	count = (unsigned short)ReadShort();

	for ( i = count; i > 0; i-- ) {
		VariableValue   value;
		unsigned int    name;
		VariableValueInternal *entry;

		name  = DoLoadEntry( &value );
		entry = &scrVarNodes[ scrVarIndirections[ GetVariableIndexInternal( id, name ) ].id ];

		if ( bArray ) {
			if ( name < VAR_NAME_OBJECT_BASE ) {
				SL_RemoveRefToString( (unsigned short)name );
			} else if ( name < VAR_NAME_OBJECT_LIMIT ) {
				RemoveRefToObject( (unsigned short)name );
			}
		}

		entry->status |= (unsigned int)value.type;
		entry->u = value.u;
	}
}

void Scr_SavePre( int sys ) {
	unsigned int i;

	scrSave_idToSaveId = (unsigned short *)Hunk_AllocateTempMemoryHighInternal( SCR_SAVE_IDMAP_SIZE );
	scrSave_saveIdToId = (unsigned short *)Hunk_AllocateTempMemoryHighInternal( SCR_SAVE_IDMAP_SIZE );
	Com_Memset( scrSave_idToSaveId, 0, SCR_SAVE_IDMAP_SIZE );

	scrSave_numSaveObjects = 0;

	AddSaveObject( scrVarPub_levelId );
	AddSaveObject( scrVarPub_animId );
	AddSaveObject( scr_timeArrayId );
	AddSaveObject( scrVarPub_pauseArrayId );

	for ( i = 0; i < scrVarPub_classNum; i++ ) {
		AddSaveObject( VAR_OBJECTID( &scrVarNodes[
			scrVarIndirections[ FindVariableIndexInternal( scrVarPub_entId, i ) ].id ] ) );
		AddSaveObject( VAR_OBJECTID( &scrVarNodes[
			scrVarIndirections[ FindVariableIndexInternal( scrVarPub_classId, i ) ].id ] ) );
	}

	AddSaveEntry__FP21VariableValueInternal( &scrVarNodes[scrVarPub_gameId.handle] );
}

void WriteGameEntry__Fv( void ) {
	DoSaveEntryInternal( (unsigned char)( scrVarNodes[scrVarPub_gameId.handle].status & 0x9F ),
						 scrVarNodes[scrVarPub_gameId.handle].u );
}

void ReadGameEntry__Fv( void ) {
	VariableValue value;

	scrVarPub_gameId.handle = AllocValue();
	DoLoadEntryInternal( &value );
	scrVarNodes[scrVarPub_gameId.handle].status |= (unsigned int)value.type;
	scrVarNodes[scrVarPub_gameId.handle].u = value.u;
}

void Scr_SavePost( void ) {
	unsigned int i;

	WriteInt( (int)scrVarPub_time );
	WriteShort( (short)scrSave_numSaveObjects );

	for ( i = 1; i <= scrSave_numSaveObjects; i++ ) {
		DoSaveObjectInfo( scrSave_saveIdToId[i] );
	}

	WriteGameEntry__Fv();

	WriteId( scrVarPub_levelId );
	WriteId( scrVarPub_animId );
	WriteId( scr_timeArrayId );
	WriteId( scrVarPub_pauseArrayId );

	for ( i = 0; i < scrVarPub_classNum; i++ ) {
		WriteId( VAR_OBJECTID( &scrVarNodes[
			scrVarIndirections[ FindVariableIndexInternal( scrVarPub_entId, i ) ].id ] ) );
	}
}

int Scr_SaveShutdown( void ) {
	return Hunk_ClearTempMemoryHigh();
}

void Scr_LoadPre( void ) {
	unsigned int    i;
	VariableValue   value;

	scrSave_readPos = (char *)Scr_LoadRead( 4 );
	scrSave_readPos = (char *)Scr_LoadRead( *(int *)scrSave_readPos );

	scrVarPub_time = (unsigned int)ReadInt();
	scrSave_numSaveObjects = (unsigned short)ReadShort();

	scrSave_idToSaveId = (unsigned short *)Hunk_AllocateTempMemoryInternal( SCR_SAVE_IDMAP_SIZE );
	scrSave_saveIdToId = (unsigned short *)Hunk_AllocateTempMemoryInternal(
						2 * (int)scrSave_numSaveObjects + 2 );

	for ( i = 1; i <= scrSave_numSaveObjects; i++ ) {
		unsigned short id = AllocObject();

		scrSave_saveIdToId[i]  = id;
		scrSave_idToSaveId[id] = (unsigned short)i;
	}

	for ( i = 1; i <= scrSave_numSaveObjects; i++ ) {
		DoLoadObjectInfo( scrSave_saveIdToId[i] );
	}

	ReadGameEntry__Fv();

	scrVarPub_levelId      = ReadId();
	scrVarPub_animId       = ReadId();
	scr_timeArrayId        = ReadId();
	scrVarPub_pauseArrayId = ReadId();

	value.type = VAR_OBJECT;
	for ( i = 0; i < scrVarPub_classNum; i++ ) {
		value.u.halfword.lo = ReadId();
		SetVariableValue(
			scrVarIndirections[ FindVariableIndexInternal( scrVarPub_entId, i ) ].id,
			&value );
	}
}

void Scr_LoadShutdown( void ) {
	unsigned int i;

	for ( i = 1; i <= scrSave_numSaveObjects; i++ ) {
		RemoveRefToObject( scrSave_saveIdToId[i] );
	}

	Hunk_FreeTempMemory( scrSave_saveIdToId );
	Hunk_FreeTempMemory( scrSave_idToSaveId );
}

short __cdecl Scr_FindField( const char *name, int *typeOut ) {
	const char *cursor = scrVarPub_fieldBuffer;

	while ( *cursor ) {
		unsigned int nameSize = strlen( cursor ) + 1;

		if ( !_stricmp( name, cursor ) ) {
			unsigned short offset;
			int            type;

			cursor += nameSize;
			type = (int)(signed char)cursor[2];
			memcpy( &offset, cursor, sizeof( offset ) );
			*typeOut = type;
			return (short)offset;
		}
		cursor += nameSize + 3;
	}
	return 0;
}

static void Scr_AddFieldsForFile( const char *filename ) {
	fileHandle_t    f;
	int             length;
	char           *fileText;
	char           *parse;

	length = FS_FOpenFileByMode( filename, &f, FS_READ );
	if ( length < 0 ) {
		Com_Error( ERR_DROP, va( "\x15" "cannot find '%s'", filename ) );
	}

	fileText = (char *)Hunk_AllocateTempMemoryHighInternal( length + 1 );
	FS_Read( fileText, length, f );
	fileText[length] = '\0';
	FS_FCloseFile( f );

	parse = fileText;
	Com_BeginParseSession( "Scr_AddFields" );

	for ( ;; ) {
		char           *token;
		int             fieldType;
		unsigned int    nameSize;
		unsigned short  canonical;
		int             existingType;
		char           *record;
		int             i;

		token = Com_Parse( &parse );
		if ( parse == NULL ) {
			break;
		}

		if ( !strcmp( token, "float" ) ) {
			fieldType = VAR_FLOAT;
		} else if ( !strcmp( token, "int" ) ) {
			fieldType = VAR_INTEGER;
		} else if ( !strcmp( token, "string" ) ) {
			fieldType = VAR_STRING;
		} else {
			Com_Error( ERR_DROP, va( "\x15" "unknown type '%s' in '%s'", token, filename ) );
			return;
		}

		token = Com_Parse( &parse );
		if ( parse == NULL ) {
			Com_Error( ERR_DROP, va( "\x15" "missing field name in '%s'", filename ) );
		}

		nameSize = strlen( token ) + 1;
		for ( i = nameSize - 1; i >= 0; i-- ) {
			token[i] = (char)tolower( token[i] );
		}

		canonical = SL_FindCanonicalString( token );
		if ( !canonical ) {
			continue;
		}

		if ( Scr_FindField( token, &existingType ) ) {
			Com_Error( ERR_DROP, "\x15" "duplicate key '%s' in '%s'", token, filename );
		}

		record = (char *)TempMalloc( (int)nameSize + 3 );
		strcpy( record, token );
		record += nameSize;
		*(unsigned short *)record = canonical;
		record += 2;
		record[0] = (char)fieldType;
		record[1] = '\0';
	}

	Com_EndParseSession();
	Hunk_ClearTempMemoryHigh();
}

void __cdecl Scr_AddFields( const char *path, const char *extension ) {
	char  **files;
	int     numfiles;
	int     i;
	char   *terminator;

	files = FS_ListFilteredFiles( path, extension, 0, &numfiles );

	TempMemoryReset();
	scrVarPub_fieldBuffer = (char *)Hunk_AllocLowAlignInternal( 0, 32 );
	scrVarPub_fieldBuffer[0] = '\0';

	for ( i = 0; i < numfiles; i++ ) {
		char qpath[64];

		sprintf( qpath, "%s/%s", path, files[i] );
		Scr_AddFieldsForFile( qpath );
	}

	if ( files ) {
		FS_FreeFileList( files );
	}

	terminator  = (char *)TempMalloc( 1 );
	*terminator = '\0';
	Hunk_CommitTempMemory();
}

void __cdecl Scr_FreeValue( unsigned short id ) {
	RemoveRefToObject( id );
}

int __cdecl Scr_MakeValuePrimitive( unsigned short parentId ) {
	unsigned short          id;
	VariableValueInternal  *entryValue;
	unsigned int            status;
	unsigned int            name;

	if ( VAR_TYPE( &scrVarNodes[parentId] ) != VAR_ARRAY ) {
		return 0;
	}

restart:
	for ( id = FindNextSibling( parentId ); id; id = FindNextSibling( id ) ) {
		entryValue = &scrVarNodes[id];
		status = entryValue->status;
		name = status >> VAR_STATUS_NAME_SHIFT;
		switch ( status & VAR_STATUS_TYPE_MASK ) {
		case VAR_CODEPOS:
		case VAR_FUNCTION:
		case VAR_STACK:
		case VAR_ANIMATION:
			RemoveVariable( parentId, name );
			goto restart;
		case VAR_OBJECT:
			if ( !Scr_MakeValuePrimitive( entryValue->u.halfword.lo ) ) {
				RemoveVariable( parentId, name );
				goto restart;
			}
			break;
		}
	}
	return 1;
}

void __cdecl Scr_AllocGameVariable( void ) {
	if ( !scrVarPub_gameId.handle ) {
		scrVarPub_gameId.handle = AllocValue();
		SetEmptyArray( scrVarPub_gameId.word );
	}
}

void __cdecl Scr_FreeGameVariable( int bComplete ) {
	if ( bComplete ) {
		FreeValueInternal( &scrVarNodes[ scrVarPub_gameId.handle ] );
		scrVarPub_gameId.handle = 0;
		return;
	}
	Scr_MakeValuePrimitive( VAR_OBJECTID( &scrVarNodes[ scrVarPub_gameId.handle ] ) );
}

unsigned int *__cdecl Scr_GetChecksum( unsigned int *out ) {
	out[0] = scrCompilePub_checksum;
	out[1] = scrCompilePub_programLen;
	out[2] = scrVarPub_endScriptBuffer - scrVarPub_programBuffer;
	return out;
}

#ifdef __cplusplus
}
#endif
