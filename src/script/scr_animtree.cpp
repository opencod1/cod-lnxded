#ifdef __cplusplus
extern "C" {
#endif

#include "../qcommon/qcommon.h"

#include <ctype.h>
#include <string.h>

#define SCR_ANIMTREE_POOL_COUNT     2
#define SCR_ANIMTREE_SLOTS          128

unsigned short  scrAnimPub_currentTreeRoot;
const char     *scrAnimPub_parseStart;
char           *scrAnimPub_parseState;
int             scrCompileGlob_animTreeValue;
int             scrAnimPub_trees[SCR_ANIMTREE_POOL_COUNT][SCR_ANIMTREE_SLOTS];
unsigned short  scrAnimPub_treeNames[SCR_ANIMTREE_POOL_COUNT][SCR_ANIMTREE_SLOTS];
int             scrAnimPub_treeCount[SCR_ANIMTREE_POOL_COUNT];
qboolean        com_animCheckCached = qfalse;

#define scrAnimPub_treeCount    scrAnimPub_treeCount
#define scrAnimPub_treeNames    scrAnimPub_treeNames
#define scrAnimPub_trees        scrAnimPub_trees
#define scrAnimPub_pool         xanim_activePoolSlot

#define SCR_ANIMTREE_AT( slot )         scrAnimPub_trees[ scrAnimPub_pool ][ (slot) ]
#define SCR_ANIMTREE_NAME_AT( slot )    scrAnimPub_treeNames[ scrAnimPub_pool ][ (slot) ]

typedef struct scr_animtree_s {
	void           *anims;
} scr_animtree_t;
typedef scr_animtree_t scr_animtree_pool_t[SCR_ANIMTREE_SLOTS];
#define SCR_ANIMTREE_REC( slot ) \
	( (scr_animtree_pool_t *)scrAnimPub_trees )[ scrAnimPub_pool ][ (slot) ]

extern void *Hunk_AllocAlignInternal( int size, int align );
extern int Scr_IsIdentifier__FPCc();
extern void XAnimPrecacheAnimTree_m( const char *animName,
                                     void *( __cdecl *allocFn )( unsigned int ) );
#define XAnimLoadFile XAnimPrecacheAnimTree_m

extern void __cdecl XAnimCheckSyncNodes_r( void *tree, int nodeIndex );
extern void *__cdecl XAnimAllocTree( const char *name, int nodeCount, void *(__cdecl *alloc)( int ) );
extern void __cdecl XAnimSetupSyncNodes( unsigned int *tree );

extern void QDECL CompileError( unsigned int sourcePos, const char *format, ... );
extern void QDECL CompileError2( const char *codePos, const char *format, ... );
extern bool Scr_IsIdentifier( const char *name );
extern qboolean   Scr_IsInOpcodeMemory( const char *pos );
extern qboolean   Scr_IsInOpcodeBuffer_m( const char *pos );
extern char      *Com_GetLastTokenPos( void );
extern char      *Com_ParseOnLine( char **data_p );
extern char      *Scr_AddSourceBuffer( const char *filename, void *codeStart, void *developerCodeStart );
extern int        Hunk_ClearTempMemoryHigh( void );

extern void      *FS_GetDataForFile( const char *dir, const char *name, const char *ext );

typedef struct scrXAnimEntry_s {
	unsigned short  childCount;
	unsigned short  parentIndex;
	union {
		void       *leafAsset;
		struct {
			unsigned short  flags;
			unsigned short  firstChildIndex;
		} parent;
	} u;
} scrXAnimEntry_t;

/* the dword an emitted animation reference is patched with */
typedef struct scrAnimRef_s {
	unsigned short  index;
	unsigned short  tree;
} scrAnimRef_t;

typedef struct scrXAnim_s {
	const char      *name;
	int              nodeCount;
	scrXAnimEntry_t  entries[1];
} scrXAnim_t;

extern void __cdecl XAnimSetLeafNode( scrXAnim_t *tree, unsigned short index, const char *animName );
/* xanim/dobj.cpp */
void __cdecl XAnimSetParentNode( scrXAnim_t *tree, unsigned short index, const char *name,
									  unsigned short firstChildIndex, unsigned short childCount,
									  unsigned short flags );

#define SCR_HANDLE( g )     ( *(unsigned short *)&(g) )

#define scrAnimPub_currentUsingTree scrAnimPub_usingTreeNames
#define scrAnimPub_checksum         scrCompilePub_checksum
#define scrCompilePub_sourceBuf     scrCompilePub_sourceBuf
#define scrCompilePub_scriptfilename scrCompilePub_scriptfilename

#define SCR_ANIM_PROP_LOOPSYNC      0x01
#define SCR_ANIM_PROP_NONLOOPSYNC   0x02
#define SCR_ANIM_PROP_COMPLETE      0x08

#define SCR_ANIMTREE_CHILD_ANIMS    0
#define SCR_ANIMTREE_CHILD_TREE     1

#define SCR_ANIMTREE_NAME_TYPE      4

#include "scr_local.h"

void SetAnimCheck(int result)
{
  com_animCheckCached = (qboolean)result;
}

static void AnimTreeCompileError( const char *message )
{
	const char *errorPos = Com_GetLastTokenPos();

	Com_EndParseSession();
	CompileError( (unsigned int)( errorPos - scrAnimPub_parseStart ), "%s", message );
}

#ifndef __cplusplus
int AnimTreeCompileError__FPc( const char *message ) {
	AnimTreeCompileError( message );
	return 0;
}
#endif

static const char *scrAnimPub_propertyNames[3] = {
	"loopsync", "nonloopsync", "complete"
};

static unsigned int GetAnimTreeParseProperties( void )
{
	unsigned int flags = 0;
	const char *token;
	int i;

	for ( ;; ) {
		token = Com_ParseOnLine( &scrAnimPub_parseState );
		if ( !token[0] ) {
			break;
		}

		for ( i = 0; i < sizeof( scrAnimPub_propertyNames ) / sizeof( scrAnimPub_propertyNames[0] ); i++ ) {
			if ( !_stricmp( token, scrAnimPub_propertyNames[i] ) ) {
				break;
			}
		}

		switch ( i ) {
		case 0:  flags |= SCR_ANIM_PROP_LOOPSYNC;    break;
		case 1:  flags |= SCR_ANIM_PROP_NONLOOPSYNC; break;
		case 2:  flags |= SCR_ANIM_PROP_COMPLETE;    break;
		default: AnimTreeCompileError( "unknown anim property" ); break;
		}
	}
	return flags;
}

#ifndef __cplusplus
int GetAnimTreeParseProperties__Fv( void ) { return (int)GetAnimTreeParseProperties(); }
#endif

static void Scr_EmitAnimationInternal( char *animRef, unsigned short animName,
										   unsigned short tree, unsigned int sourcePos )
{
	unsigned short  handle;
	VariableValue  *stored;
	VariableValue   value;

	if ( developer_script_int ) {
		CompileError( sourcePos, "cannot reference animation from /# ... #/ comment" );
		return;
	}

	handle = FindVariable( tree, animName );
	if ( !handle ) {
		handle = GetVariable( tree, animName );
		*(unsigned int *)animRef = 0;
		value.type = VAR_CODEPOS;
		value.u.pointerValue = animRef;
		SetVariableValue( handle, &value );
		return;
	}
	stored = GetVariableValueAddress( handle );
	*(unsigned int *)animRef = (unsigned int)stored->u.pointerValue;
	stored->u.pointerValue = animRef;
}

void Scr_EmitAnimation( char *animRef, unsigned short animName, unsigned int sourcePos )
{
	if ( !scrAnimPub_currentUsingTree ) {
		CompileError( sourcePos, "#using_animtree was not specified" );
		return;
	}
	Scr_EmitAnimationInternal( animRef, animName, scrAnimPub_currentUsingTree, sourcePos );
}

#ifndef __cplusplus
int Scr_EmitAnimation__FPcUsUi( char *animRef, unsigned short animName,
								unsigned int sourcePos ) {
	Scr_EmitAnimation( animRef, animName, sourcePos );
	return 0;
}
#endif

static const unsigned int animTreeHighByteAlnum[4] = {
	0xFEF6BFFF, 0x6BFFBDBF, 0xDDFF9FFF, 0x0FDE77F9
};

bool AnimTreeParseInternal( unsigned short parentHandle,
									 unsigned short treeHandle,
									 bool addEmptyVoid,
									 bool addLoopingVoid,
									 bool forceLoadedChildren )
{
	unsigned short animNode;
	unsigned short animName;
	unsigned int properties;
	unsigned char missingFromTree;
	bool hitEndOfFile;
	const char *token;
	VariableValue value;

	value.type = VAR_INTEGER;
	animName = 0;
	animNode = 0;
	properties = 0;
	missingFromTree = qfalse;

	for ( ;; ) {
		token = Com_Parse( &scrAnimPub_parseState );
		if ( scrAnimPub_parseState == NULL ) {
			hitEndOfFile = qtrue;
			goto done;
		}

		if ( Scr_IsIdentifier( token ) ) {
			if ( missingFromTree ) {
				RemoveVariable( parentHandle, animName );
			}

			animName = SL_GetLowercaseString_( token, SCR_STRING_USER_CANONICAL, SCR_ANIMTREE_NAME_TYPE );
			if ( FindVariable( parentHandle, animName ) ) {
				AnimTreeCompileError( "duplicate animation" );
			}
			animNode = GetVariable( parentHandle, animName );

			missingFromTree = !forceLoadedChildren
						   && !FindVariable( treeHandle, animName )
						   && !com_animCheckCached;

			properties = 0;
			token = Com_ParseOnLine( &scrAnimPub_parseState );
			if ( !token[0] ) {
				continue;
			}
			if ( Scr_IsIdentifier( token ) ) {
				AnimTreeCompileError( "FIXME: aliases not yet implemented" );
			}
			if ( token[0] != ':' || token[1] ) {
				AnimTreeCompileError( "bad token" );
			}

			properties = GetAnimTreeParseProperties();
			token = Com_Parse( &scrAnimPub_parseState );
			if ( token[0] != '{' || token[1] ) {
				AnimTreeCompileError(
					"properties cannot be applied to primitive animations" );
			}
		}

		if ( token[0] == '{' ) {
			unsigned short  childArray;

			if ( token[1] ) {
				AnimTreeCompileError( "bad token" );
			}
			if ( Com_ParseOnLine( &scrAnimPub_parseState )[0] ) {
				AnimTreeCompileError( "token not allowed after '{'" );
			}
			if ( !animNode ) {
				AnimTreeCompileError( "no animation specified for this block" );
			}

			childArray = GetArray( animNode );

			if ( AnimTreeParseInternal( childArray, treeHandle,
										missingFromTree ? qfalse : qtrue,
										( properties & SCR_ANIM_PROP_LOOPSYNC ) ? qtrue : qfalse,
										forceLoadedChildren || ( ( properties & 0x08 ) && !missingFromTree ) ) ) {
				AnimTreeCompileError( "unexpected end of file" );
			}

			if ( GetArraySize( childArray ) ) {
				value.u.intValue = (int)properties;
				SetVariableValue( GetArrayVariable( childArray, 0 ), &value );
			} else {
				RemoveVariable( parentHandle, animName );
			}

			animNode        = 0;
			missingFromTree = qfalse;
			continue;
		}

		if ( token[0] == '}' ) {
			if ( token[1] ) {
				AnimTreeCompileError( "bad token" );
			}
			if ( Com_ParseOnLine( &scrAnimPub_parseState )[0] ) {
				AnimTreeCompileError( "token not allowed after '}'" );
			}
			hitEndOfFile = qfalse;
			break;
		}

		AnimTreeCompileError( "bad token" );
	}

done:
	if ( missingFromTree ) {
		RemoveVariable( parentHandle, animName );
	}

	if ( addEmptyVoid && GetArraySize( parentHandle ) == 0 ) {
		unsigned short  handle;

		handle = SL_GetString_( addLoopingVoid ? "void_loop" : "void", 0, SCR_ANIMTREE_NAME_TYPE );
		GetVariable( parentHandle, handle );
		SL_RemoveRefToString( handle );
	}

	return hitEndOfFile;
}

#ifndef __cplusplus
int AnimTreeParseInternal__FUsUsbbb( unsigned short parentHandle, unsigned short treeHandle,
									 int addEmptyVoid, int addLoopingVoid,
									 int forceLoadedChildren ) {
	return AnimTreeParseInternal( parentHandle, treeHandle,
								  addEmptyVoid ? qtrue : qfalse,
								  addLoopingVoid ? qtrue : qfalse,
								  forceLoadedChildren ? qtrue : qfalse );
}
#endif

static void Scr_AnimTreeParse( const char *source, unsigned short parentHandle,
						unsigned short treeHandle )
{
	Com_BeginParseSession( "Scr_AnimTreeParse" );
	scrAnimPub_parseState = (char *)source;
	scrAnimPub_parseStart = source;

	if ( !AnimTreeParseInternal( parentHandle, treeHandle, qtrue, qfalse, qfalse ) ) {
		AnimTreeCompileError( "bad token" );
	}
	Com_EndParseSession();
}

#ifndef __cplusplus
int Scr_AnimTreeParse__FPCcUsUs( const char *source, unsigned short parentHandle,
								 unsigned short treeHandle ) {
	Scr_AnimTreeParse( source, parentHandle, treeHandle );
	return 0;
}
#endif

void * __cdecl Hunk_AllocXAnimPrecache( unsigned int size )
{
  return (void *)Hunk_AllocAlignInternal( size, 4 );
}

int Scr_GetAnimTreeSize( unsigned short handle )
{
	unsigned short  child;
	int             nodeCount = 0;

	for ( child = FindNextSibling( handle ); child != 0; child = FindNextSibling( child ) ) {
		if ( GetVariableName( child ) >= VAR_NAME_OBJECT_BASE ) {
			continue;
		}
		if ( GetVarType( child ) == VAR_OBJECT ) {
			nodeCount += Scr_GetAnimTreeSize( FindObject( child ) );
		} else {
			nodeCount++;
		}
	}

	if ( nodeCount ) {
		nodeCount++;
	}
	return nodeCount;
}

#ifndef __cplusplus
int Scr_GetAnimTreeSize__FUs( unsigned short handle ) { return Scr_GetAnimTreeSize( handle ); }
#endif

static void ConnectScriptToAnim( unsigned short unresolvedRoot, int nodeIndex,
						  unsigned short treeName, unsigned short animName,
						  int treeIndex )
{
	unsigned short  handle;
	VariableValue  *stored;
	scrAnimRef_t    anim;
	char           *ref;
	char           *next;

	handle = FindVariable( unresolvedRoot, animName );
	if ( !handle ) {
		return;
	}

	stored = GetVariableValueAddress( handle );
	if ( stored->u.pointerValue == NULL ) {
		Com_Error( ERR_DROP, "\x15" "duplicate animation '%s' in 'animtrees/%s.atr'",
				   SL_ConvertToString( animName ), SL_ConvertToString( treeName ) );
	}

	anim.index = (unsigned short)nodeIndex;
	anim.tree  = (unsigned short)treeIndex;
	for ( ref = (char *)stored->u.pointerValue; ref != NULL; ref = next ) {
		next = *(char **)ref;
		*(scrAnimRef_t *)ref = anim;
	}
	stored->u.pointerValue = NULL;
}

#ifndef __cplusplus
int ConnectScriptToAnim__FUsiUsUsi( unsigned short unresolvedRoot, int nodeIndex,
									unsigned short treeName, unsigned short animName,
									int treeIndex ) {
	ConnectScriptToAnim( unresolvedRoot, nodeIndex, treeName, animName, treeIndex );
	return 0;
}
#endif

int __cdecl Scr_GetAnimsIndex( void *anims )
{
	int  slot;
	int *trees = scrAnimPub_trees[ scrAnimPub_pool ];

	for ( slot = scrAnimPub_treeCount[ scrAnimPub_pool ]; slot != 0; slot-- ) {
		if ( trees[slot] == (int)anims ) {
			break;
		}
	}
	return slot;
}

int __cdecl Scr_GetAnims( int slot )
{
	return SCR_ANIMTREE_AT( slot );
}

unsigned int Scr_CreateAnimationTree( unsigned short sourceHandle,
									  unsigned short unresolvedRoot,
									  scrXAnim_t *tree,
									  unsigned int firstChildIndex,
									  const char *nodeName,
									  unsigned int nodeIndex,
									  unsigned short treeName,
									  int treeIndex )
{
	unsigned short   child;
	unsigned int     childCount = 0;
	unsigned short   properties;
	unsigned short   propertyHandle;
	unsigned int     name;

	for ( child = FindNextSibling( sourceHandle ); child != 0; child = FindNextSibling( child ) ) {
		name = GetVariableName( child );
		if ( name < VAR_NAME_OBJECT_BASE ) {
			childCount++;
		}
	}

	propertyHandle = FindArrayVariable( sourceHandle, 0 );
	if ( propertyHandle ) {
		properties = (unsigned short)GetVariableValueAddress( propertyHandle )->u.intValue;
	} else {
		properties = 0;
	}

	scrAnimPub_checksum = 31u * scrAnimPub_checksum + nodeIndex;
	scrAnimPub_checksum = 31u * scrAnimPub_checksum + firstChildIndex;
	scrAnimPub_checksum = 31u * scrAnimPub_checksum + childCount;
	scrAnimPub_checksum = 31u * scrAnimPub_checksum + properties;

	XAnimSetParentNode( tree, (unsigned short)nodeIndex, nodeName, (unsigned short)firstChildIndex,
						(unsigned short)childCount, properties );

	nodeIndex = firstChildIndex;
	firstChildIndex += childCount;

	for ( child = FindNextSibling( sourceHandle ); child != 0; child = FindNextSibling( child ) ) {
		name = GetVariableName( child );

		if ( name >= VAR_NAME_OBJECT_BASE ) {
			continue;
		}

		ConnectScriptToAnim( unresolvedRoot, (int)nodeIndex, treeName, name,
							 treeIndex );

		if ( GetVarType( child ) == VAR_OBJECT ) {
			firstChildIndex = Scr_CreateAnimationTree(
									FindObject( child ), unresolvedRoot, tree,
									firstChildIndex, SL_ConvertToString( name ),
									nodeIndex, treeName, treeIndex );
		} else {
			scrAnimPub_checksum = nodeIndex + 31u * scrAnimPub_checksum;
			XAnimSetLeafNode( tree, (unsigned short)nodeIndex, SL_ConvertToString( name ) );
		}
		nodeIndex++;
	}

	return firstChildIndex;
}

#ifndef __cplusplus
int Scr_CreateAnimationTree__FUsUsP7XAnim_sUiPCcUiUsi(
		unsigned short sourceHandle, unsigned short unresolvedRoot, void *tree,
		unsigned int firstChildIndex, const char *nodeName, unsigned int nodeIndex,
		unsigned short treeName, int treeIndex ) {
	return (int)Scr_CreateAnimationTree( sourceHandle, unresolvedRoot,
										 (scrXAnim_t *)tree, firstChildIndex,
										 nodeName, nodeIndex, treeName, treeIndex );
}
#endif

void Scr_CheckAnimsDefined( unsigned short unresolvedRoot, unsigned short treeName )
{
	unsigned short child;

	for ( child = FindNextSibling( unresolvedRoot ); child != 0;
		  child = FindNextSibling( child ) ) {
		unsigned short  animName;
		VariableValue  *value;
		char           *message;

		animName = (unsigned short)GetVariableName( child );
		value = GetVariableValueAddress( child );
		if ( value->u.pointerValue == NULL ) {
			continue;
		}

		message  = va( "animation '%s' not defined in anim tree '%s'",
					   SL_ConvertToString( animName ),
					   SL_ConvertToString( treeName ) );

		if ( Scr_IsInOpcodeMemory( value->u.codePosValue ) || Scr_IsInOpcodeBuffer_m( value->u.codePosValue ) ) {
			CompileError2( value->u.codePosValue, "%s", message );
		} else {
			Com_Error( ERR_DROP, "\x15%s", message );
		}
	}
}

#ifndef __cplusplus
int Scr_CheckAnimsDefined__FUsUs( unsigned short unresolvedRoot, unsigned short treeName ) {
	Scr_CheckAnimsDefined( unresolvedRoot, treeName );
	return 0;
}
#endif

void __cdecl Scr_PrecacheAnimationTree( unsigned short animsId )
{
	unsigned short  id;
	unsigned int    name;

	for ( id = FindNextSibling( animsId ); id != 0; id = FindNextSibling( id ) ) {
		name = GetVariableName( id );
		if ( name >= VAR_NAME_OBJECT_BASE ) {
			continue;
		}

		if ( GetVarType( id ) == VAR_OBJECT ) {
			Scr_PrecacheAnimationTree( FindObject( id ) );
		} else {
			XAnimLoadFile( SL_ConvertToString( (unsigned short)name ),
						   Hunk_AllocXAnimPrecache );
		}
	}
}

#ifndef __cplusplus
int Scr_PrecacheAnimationTree__FUs( unsigned short animsId ) {
	Scr_PrecacheAnimationTree( animsId );
	return 0;
}
#endif

unsigned short __cdecl Scr_UsingTreeInternal( const char *name, int *slot )
{
	unsigned short  canonical;
	unsigned short  entryNode;
	unsigned short  object;
	unsigned short *names;
	int             count;
	int             i;
	unsigned short  array;

	canonical = Scr_CreateCanonicalFilename( name );

	entryNode = FindVariable( scrAnimPub_treeRoot, canonical );
	if ( !entryNode ) {
		entryNode = GetVariable( scrAnimPub_treeRoot, canonical );
		object    = GetObject( entryNode );

		count = ++scrAnimPub_treeCount[ scrAnimPub_pool ];
		SCR_ANIMTREE_NAME_AT( count ) = entryNode;
		*slot = count;
	} else {
		object = FindObject( entryNode );
		*slot  = 0;
		names  = scrAnimPub_treeNames[ scrAnimPub_pool ];
		for ( i = 1; i <= scrAnimPub_treeCount[ scrAnimPub_pool ]; i++ ) {
			if ( names[i] == entryNode ) {
				*slot = i;
				break;
			}
		}
	}

	array = GetArray( GetVariable( object, 0 ) );
	SL_RemoveRefToString( canonical );
	return array;
}

void Scr_UsingTree( const char *name, unsigned int sourcePos )
{
	if ( !Scr_IsIdentifier( name ) ) {
		CompileError( sourcePos, "bad anim tree name" );
		return;
	}

	scrAnimPub_currentUsingTree = Scr_UsingTreeInternal( name, &scrCompileGlob_animTreeValue );
}

static bool Scr_LoadAnimTreeInternal( const char *animTreeName,
										unsigned short parentHandle,
										unsigned short treeHandle )
{
	char            filename[64];
	const char     *savedSourcePos;
	const char     *savedFilename;
	char           *source;

	sprintf( filename, "animtrees/%s.atr", animTreeName );

	savedSourcePos = (const char *)scrCompilePub_sourceBuf;

	source = (char *)Scr_AddSourceBuffer( filename, 0, 0 );
	if ( !source ) {
		return qfalse;
	}

	savedFilename = (const char *)scrCompilePub_scriptfilename;
	scrCompilePub_scriptfilename = (int)filename;

	Scr_AnimTreeParse( source, parentHandle, treeHandle );

	scrCompilePub_scriptfilename = (int)savedFilename;
	scrCompilePub_sourceBuf      = (int)savedSourcePos;
	Hunk_ClearTempMemoryHigh();
	return GetArraySize( parentHandle ) != 0 ? qtrue : qfalse;
}

#ifndef __cplusplus
int Scr_LoadAnimTreeInternal__FPCcUsUs( const char *animTreeName,
										unsigned short parentHandle,
										unsigned short treeHandle ) {
	return Scr_LoadAnimTreeInternal( animTreeName, parentHandle, treeHandle );
}
#endif

void Scr_LoadAnimTreeAtIndex( int treeIndex, void *(__cdecl *allocFn)( int ) )
{
	unsigned short   unresolvedRoot;
	unsigned short   treeRecord;
	unsigned short   treeName;
	unsigned short   treeData;
	unsigned short   rootName;
	int              nodeCount;
	void            *asset;
	scr_animtree_t   animtree;
	VariableValue    value;

	treeRecord = SCR_ANIMTREE_NAME_AT( treeIndex );
	treeName   = (unsigned short)GetVariableName( treeRecord );
	treeData   = FindObject( treeRecord );

	if ( FindVariable( treeData, SCR_ANIMTREE_CHILD_TREE ) ) {
		return;
	}

	unresolvedRoot = FindVariable( treeData, SCR_ANIMTREE_CHILD_ANIMS );
	if ( !unresolvedRoot ) {
		SCR_ANIMTREE_REC( treeIndex ).anims = NULL;
		return;
	}

	animtree.anims = NULL;
	unresolvedRoot = FindObject( unresolvedRoot );

	scrAnimPub_currentTreeRoot = Scr_AllocArray();

	if ( !Scr_LoadAnimTreeInternal( SL_ConvertToString( treeName ),
									scrAnimPub_currentTreeRoot, unresolvedRoot ) ) {
		RemoveVariable( scrAnimPub_treeRoot, treeName );
		RemoveRefToObject( scrAnimPub_currentTreeRoot );
		scrAnimPub_currentTreeRoot = 0;
		SCR_ANIMTREE_REC( treeIndex ) = animtree;
		return;
	}

	nodeCount = Scr_GetAnimTreeSize( scrAnimPub_currentTreeRoot );

	asset = FS_GetDataForFile( "animtrees", SL_ConvertToString( treeName ), ".atr" );

	animtree.anims = XAnimAllocTree( asset ? *(const char **)asset : "(savegame)",
									 nodeCount, allocFn );

	rootName = SL_GetString_( "root", 0, SCR_ANIMTREE_NAME_TYPE );
	ConnectScriptToAnim( unresolvedRoot, SCR_ANIMTREE_CHILD_ANIMS, treeName, rootName,
						 treeIndex );
	SL_RemoveRefToString( rootName );

	Scr_CreateAnimationTree( scrAnimPub_currentTreeRoot, unresolvedRoot,
							 (scrXAnim_t *)animtree.anims,
							 SCR_ANIMTREE_CHILD_TREE, "root", SCR_ANIMTREE_CHILD_ANIMS,
							 treeName, treeIndex );
	Scr_CheckAnimsDefined( unresolvedRoot, treeName );
	Scr_PrecacheAnimationTree( scrAnimPub_currentTreeRoot );

	RemoveVariable( treeData, SCR_ANIMTREE_CHILD_ANIMS );
	RemoveRefToObject( scrAnimPub_currentTreeRoot );
	scrAnimPub_currentTreeRoot = 0;

	value.type           = VAR_CODEPOS;
	value.u.pointerValue = animtree.anims;
	SetVariableValue( GetVariable( treeData, SCR_ANIMTREE_CHILD_TREE ), &value );

	XAnimSetupSyncNodes( (unsigned int *)animtree.anims );

	SCR_ANIMTREE_REC( treeIndex ) = animtree;
}

#ifndef __cplusplus
int Scr_LoadAnimTreeAtIndex__FiPFi_Pv( int treeIndex, void *(__cdecl *allocFn)( int ) ) {
	Scr_LoadAnimTreeAtIndex( treeIndex, allocFn );
	return 0;
}
#endif

scr_animtree_t __cdecl Scr_FindAnimTree( const char *name )
{
	unsigned short  canonical;
	unsigned short  entryNode;
	unsigned short  treeNode;
	scr_animtree_t  tree;
	VariableValue   value;

	canonical = Scr_CreateCanonicalFilename( name );
	entryNode = FindVariable( (unsigned short)scrAnimPub_treeRoot, canonical );
	SL_RemoveRefToString( canonical );

	tree.anims = NULL;
	if ( !entryNode ) {
		return tree;
	}
	GetVariableName( entryNode );
	entryNode = FindObject( entryNode );
	treeNode = FindVariable( entryNode, 1 );
	if ( !treeNode ) {
		return tree;
	}
	GetVariableValue( treeNode, &value );
	tree.anims = value.u.pointerValue;
	return tree;
}

void Scr_FindAnim( const char *treeName, const char *animName, void *animRef )
{
	unsigned short  animHandle;
	int             treeIndex;

	animHandle = SL_GetLowercaseString_( animName, 0, SCR_ANIMTREE_NAME_TYPE );
	Scr_EmitAnimationInternal( (char *)animRef, animHandle,
							   Scr_UsingTreeInternal( treeName, &treeIndex ), 0 );
	SL_RemoveRefToString( animHandle );
}

#ifdef __cplusplus
}
#endif
