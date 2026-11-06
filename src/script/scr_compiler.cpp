#ifdef __cplusplus
extern "C" {
#endif

#include "scr_local.h"

#include <malloc.h>

typedef int sval_t;

typedef union sval_u {
	sval_t                  value;
	int                     type;
	unsigned int            stringValue;
	int                     intValue;
	unsigned int            sourcePosValue;
} sval_u;

#define SVAL_U( v )         ( *(sval_u *)&(v) )

typedef sval_u  sval_arg_t;
typedef sval_u  sval_pos_t;
#define SVAL_ARG( x )       ( x )
#define SVAL_POSARG( x )    ( x )
#define SVAL_CELL( x )      SVAL_U( x )
#define SVAL_VAL( x )       ( x ).value
#define SVAL_POSVAL( x )    ( x ).sourcePosValue

typedef struct sval_cell_s {
	sval_t                  value;
	struct sval_cell_s     *next;
} sval_cell_t;

typedef struct sval_list_s {
	sval_cell_t            *first;
	sval_cell_t            *last;
} sval_list_t;

typedef struct sval_entry_s {
	sval_t                  node;
	unsigned int            sourcePos;
} sval_entry_t;

typedef struct sval_stmtlist_s {
	sval_t                  kind;
	sval_cell_t            *head;
} sval_stmtlist_t;

#define SVAL_NODE( v )      ( (sval_t *)(v) )
#define SVAL_LIST( v )      ( (sval_list_t *)(v) )
#define SVAL_ENTRY( v )     ( (sval_entry_t *)(v) )
#define SVAL_BLOCKLIST( v ) ( *(sval_stmtlist_t **)(v) )

enum {
	SVAL_ASSIGNMENT_STATEMENT       = 0x02,
	SVAL_STRING_REF                 = 0x03,
	SVAL_PRIMITIVE_EXPRESSION       = 0x04,
	SVAL_INTEGER_LITERAL            = 0x05,
	SVAL_FLOAT_LITERAL              = 0x06,
	SVAL_NEG_INTEGER_LITERAL        = 0x07,
	SVAL_NEG_FLOAT_LITERAL          = 0x08,
	SVAL_STRING                     = 0x09,
	SVAL_ISTRING                    = 0x0A,
	SVAL_ARRAY_REF                  = 0x0B,
	SVAL_FIELD_REF                  = 0x0C,
	SVAL_REFERENCE_EXPRESSION       = 0x0D,
	SVAL_SCRIPT_FUNCTION_NAME       = 0x0E,
	SVAL_CALL_VALUE                 = 0x0F,
	SVAL_FUNCTION_REF               = 0x10,
	SVAL_SCRIPT_FUNCTION_REF        = 0x11,
	SVAL_FUNCTION_POINTER_CALL      = 0x12,
	SVAL_FUNCTION_CALL_VALUE        = 0x13,
	SVAL_METHOD_CALL_VALUE          = 0x14,
	SVAL_CALL_STATEMENT             = 0x15,
	SVAL_FUNCTION_CALL              = 0x16,
	SVAL_RETURN_VALUE_STATEMENT     = 0x17,
	SVAL_RETURN_STATEMENT           = 0x18,
	SVAL_WAIT_STATEMENT             = 0x19,
	SVAL_METHOD_CALL                = 0x1A,
	SVAL_UNDEFINED                  = 0x1B,
	SVAL_SELF                       = 0x1C,
	SVAL_LEVEL                      = 0x1D,
	SVAL_GAME                       = 0x1E,
	SVAL_ANIM                       = 0x1F,
	SVAL_IF_STATEMENT               = 0x20,
	SVAL_IF_ELSE_STATEMENT          = 0x21,
	SVAL_WHILE_STATEMENT            = 0x22,
	SVAL_DO_WHILE_STATEMENT         = 0x23,
	SVAL_FOR_STATEMENT              = 0x24,
	SVAL_INC_STATEMENT              = 0x25,
	SVAL_DEC_STATEMENT              = 0x26,
	SVAL_REF_ASSIGNMENT_STATEMENT   = 0x27,
	SVAL_STATEMENT_BLOCK            = 0x28,
	SVAL_DEVELOPER_BLOCK            = 0x29,
	SVAL_EXPRESSION_LIST            = 0x2A,
	SVAL_BOOL_OR                    = 0x2B,
	SVAL_BOOL_AND                   = 0x2C,
	SVAL_BINARY_OPERATOR            = 0x2D,
	SVAL_CAST_BOOL                  = 0x2E,
	SVAL_CAST_INT                   = 0x2F,
	SVAL_CAST_FLOAT                 = 0x30,
	SVAL_CAST_STRING                = 0x31,
	SVAL_BOOL_NOT                   = 0x32,
	SVAL_BOOL_COMPLEMENT            = 0x33,
	SVAL_SIZE                       = 0x34,
	SVAL_WAITTILL_STATEMENT         = 0x36,
	SVAL_WAITTILLMATCH_STATEMENT    = 0x37,
	SVAL_NOTIFY_STATEMENT           = 0x38,
	SVAL_ENDON_STATEMENT            = 0x39,
	SVAL_SWITCH_STATEMENT           = 0x3A,
	SVAL_CASE_STATEMENT             = 0x3B,
	SVAL_DEFAULT_STATEMENT          = 0x3C,
	SVAL_BREAK_STATEMENT            = 0x3D,
	SVAL_CONTINUE_STATEMENT         = 0x3E,
	SVAL_FOR_CONDITION              = 0x3F,
	SVAL_EMPTY_ARRAY                = 0x40,
	SVAL_ANIM_STRING                = 0x41,
	SVAL_FUNCTION_DEFINITION        = 0x42,
	SVAL_DEVELOPER_FUNCTION_DEF     = 0x43,
	SVAL_USING_ANIMTREE             = 0x44,
	SVAL_LITERAL_ZERO               = 0x45,
	SVAL_LITERAL_ONE                = 0x46,
	SVAL_ANIMTREE                   = 0x47
};

enum {
	OP_End                      = 0x00,
	OP_Return                   = 0x01,
	OP_GetUndefined             = 0x02,
	OP_GetInteger               = 0x03,
	OP_GetFloat                 = 0x04,
	OP_GetString                = 0x05,
	OP_GetIString               = 0x06,
	OP_GetSelfObject            = 0x07,
	OP_GetLevelObject           = 0x08,
	OP_GetAnimObject            = 0x09,
	OP_GetSelf                  = 0x0A,
	OP_GetLevel                 = 0x0B,
	OP_GetGame                  = 0x0C,
	OP_GetAnim                  = 0x0D,
	OP_GetAnimation             = 0x0E,
	OP_GetGameRef               = 0x0F,
	OP_GetFunction              = 0x10,
	OP_EvalLocalVariable        = 0x11,
	OP_EvalLocalVariableRef     = 0x12,
	OP_ClearLocalVariable       = 0x13,
	OP_EvalArray                = 0x14,
	OP_EvalArrayRef             = 0x15,
	OP_EvalArrayRefNoCreate     = 0x16,
	OP_ClearArray               = 0x17,
	OP_EmptyArray               = 0x18,
	OP_EvalFieldVariable        = 0x19,
	OP_EvalFieldVariableRef     = 0x1A,
	OP_ClearFieldVariable       = 0x1B,
	OP_DiscardRef               = 0x1C,
	OP_SafeSetVariableField     = 0x1D,
	OP_SafeSetWaittillField     = 0x1E,
	OP_EndWaittill              = 0x1F,
	OP_CheckClearParams         = 0x20,
	OP_SetVariableField         = 0x21,
	OP_CallBuiltin              = 0x22,
	OP_CallBuiltinMethod        = 0x23,
	OP_Wait                     = 0x24,
	OP_PreScriptCall            = 0x25,
	OP_ScriptFunctionCall       = 0x26,
	OP_ScriptFunctionCallPtr    = 0x27,
	OP_ScriptMethodCall         = 0x28,
	OP_ScriptMethodCallPtr      = 0x29,
	OP_ScriptThreadCall         = 0x2A,
	OP_ScriptThreadCallPtr      = 0x2B,
	OP_ScriptMethodThreadCall   = 0x2C,
	OP_ScriptMethodThreadCallPtr= 0x2D,
	OP_DecTop                   = 0x2E,
	OP_CastFieldObject          = 0x2F,
	OP_CastBool                 = 0x30,
	OP_CastInt                  = 0x31,
	OP_CastFloat                = 0x32,
	OP_CastString               = 0x33,
	OP_BoolNot                  = 0x34,
	OP_BoolComplement           = 0x35,
	OP_JumpOnFalse              = 0x36,
	OP_JumpOnTrueBack           = 0x37,
	OP_JumpOnFalseExpr          = 0x38,
	OP_JumpOnTrueExpr           = 0x39,
	OP_Jump                     = 0x3A,
	OP_JumpBack                 = 0x3B,
	OP_Inc                      = 0x3C,
	OP_Dec                      = 0x3D,
	OP_Size                     = 0x4E,
	OP_WaitTillMatch            = 0x4F,
	OP_WaitTill                 = 0x50,
	OP_Notify                   = 0x51,
	OP_EndOn                    = 0x52,
	OP_VoidCodepos              = 0x53,
	OP_Switch                   = 0x54,
	OP_EndSwitch                = 0x55,
	OP_Vector                   = 0x56,
	OP_NOP                      = 0x57,
	OP_DevBlockBegin            = 0x58,
	OP_DevBlockDeferred         = 0x59
};

#define LOCALDEPTH_NONE         0
#define LOCALDEPTH_BUILTIN      1
#define LOCALDEPTH_THREAD       2
#define LOCALDEPTH_CALL         3

#define SCR_CODEGEN_INTERN      0
#define SCR_CODEGEN_RELOCATE    1
#define SCR_CODEGEN_DISCARD     2

#define SCR_STRING_USAGE_CASE       1
#define SCR_STRING_USAGE_FUNCTION   2
#define SCR_STRING_USAGE_CANONICAL  2

#define SCR_FUNC_REFCOUNT       0
#define SCR_FUNC_DEFINITION     1
#define SCR_FUNC_FIRST_REF      2

#define SCR_DEV_OP_BUF_SIZE     0x100000
#define SCR_DEV_PATCH_CAPACITY  0x10000
#define SCR_BUILTIN_PARAM_LIMIT 0x100
#define SCR_LOCAL_SLOT_WIDTH    0x20
#define SCR_OPERAND_STACK_LIMIT 0x800

#define SCR_CASE_TEST_BIAS      0x007E0000u
#define SCR_CASE_TEST_MAX       0x00FDFFFFu
#define SCR_CASE_ENCODE_BIAS    0x00800000u
#define SCR_CASE_ENCODE_MASK    0x00FFFFFFu

#define scrCompileGlob_animTreeValue    scrCompileGlob_animTreeValue
#define scrCompilePub_developerBufPos   developerCodeStart
#define scrCompileGlob_codegenMode      developer_script_int
#define scrCompileGlob_currentFuncRoot  scrCompileGlob_currentFuncRoot
#define scrCompileGlob_loadCursor       scrCompileGlob_loadCursor
#define scrCompileGlob_codePos          scrCompileGlob_codePos
#define scrCompileGlob_codeRelocStart   scrCompileGlob_codeRelocStart
#define scrCompileGlob_lastOpcodePos    scrCompileGlob_lastOpcodePos
#define scrCompilePub_checksum          scrCompilePub_checksum
#define scrVarPub_programBuffer         scrVarPub_programBuffer
#define scrCompilePub_programLen        scrCompilePub_programLen
#define scrCompileGlob_devOpBuffer      scrCompileGlob_devOpBuffer
#define scrCompileGlob_devPatchMax      scrCompileGlob_devPatchMax
#define scrCompileGlob_devPatchTable    scrCompileGlob_devPatchTable
#define scrCompileGlob_stringFixups     scrCompileGlob_stringFixups
#define scrCompileGlob_breakAllowed     scrCompileGlob_breakAllowed
#define scrCompileGlob_breakAllowedDev  scrCompileGlob_breakAllowedDev
#define scrCompileGlob_breakList        scrCompileGlob_breakList
#define scrCompileGlob_contAllowed      scrCompileGlob_contAllowed
#define scrCompileGlob_contAllowedDev   scrCompileGlob_contAllowedDev
#define scrCompileGlob_contList         scrCompileGlob_contList
#define scrCompileGlob_caseAllowed      scrCompileGlob_caseAllowed
#define scrCompileGlob_caseAllowedDev   scrCompileGlob_caseAllowedDev
#define scrCompileGlob_caseList         scrCompileGlob_caseList
#define scrAnimPub_currentAnimTree      scrAnimPub_usingTreeNames
#define scrCompilePub_loadedScripts     scrCompilePub_loadedScripts
#define scrCompilePub_scriptCount       scrCompilePub_scriptCount
#define scrCompilePub_developerScript   scrVarPub_developerScript
#define scrCompilePub_scriptsAvailable  scrVarPub_developer

#define SCR_HANDLE( g )     ( *(unsigned short *)&(g) )

unsigned char scrCompileGlob_bDeferredCheck;
unsigned char scrCompileGlob_bOwnsStrings;

int     scrCompileGlob_cumulOffset;
int     scrCompileGlob_maxOffset;
int     scrCompileGlob_maxCallOffset;
/* ---- module-owned globals ---- */
int scrCompileGlob_devPatchMax;
void *scrCompileGlob_stringFixups;
unsigned char scrCompileGlob_breakAllowed;
unsigned char scrCompileGlob_breakAllowedDev;
int scrCompileGlob_breakList;
unsigned char scrCompileGlob_contAllowed;
unsigned char scrCompileGlob_contAllowedDev;
int scrCompileGlob_contList;
unsigned char scrCompileGlob_caseAllowed;
unsigned char scrCompileGlob_caseAllowedDev;
int scrCompileGlob_caseList;
int scrCompileGlob_loadCursor;
int scrCompileGlob_codePos;
int scrCompileGlob_codeRelocStart;
int scrCompileGlob_lastOpcodePos;
void *scrCompileGlob_devOpBuffer;
void *scrCompileGlob_devPatchTable;
int scrCompileGlob_animTreeValue;
int developer_script_int;
char *developerCodeStart;
int scrCompilePub_checksum;
int scrCompilePub_programLen;
int scrCompilePub_scriptCount;
int scrCompilePub_scriptfilename;
int scrCompilePub_sourceBuf;
unsigned short scrCompileGlob_currentFuncRoot;
unsigned short scrCompilePub_loadedScripts;
unsigned short scrCompilePub_scriptsPos;

typedef struct scrCodeOffsetPatch_s {
	char                           *codePos;
	struct scrCodeOffsetPatch_s    *next;
} scrCodeOffsetPatch_t;

typedef struct scrCaseRecord_s {
	unsigned int                    value;
	unsigned int                    codePos;
	unsigned int                    sourcePos;
	struct scrCaseRecord_s         *next;
} scrCaseRecord_t;

typedef struct scrCaseTableEntry_s {
	unsigned int                    value;
	unsigned int                    codePos;
} scrCaseTableEntry_t;

typedef struct scrStringFixup_s {
	unsigned short                 *codePos;
	struct scrStringFixup_s        *next;
} scrStringFixup_t;

typedef struct scrScriptLoad_s {
	unsigned short                  filename;
	unsigned short                  pad;
	unsigned int                    sourcePos;
} scrScriptLoad_t;

extern void         *Hunk_AllocateTempMemoryHighInternal( int size );
extern int           Hunk_CommitTempMemory( void );
extern int           Hunk_ClearTempMemoryHigh( void );

extern void          AddOpcodePos( unsigned int sourcePos );
extern void QDECL    CompileError( unsigned int sourcePos, const char *format, ... );
extern void QDECL    CompileError2( const char *codePos, const char *format, ... );

extern unsigned short SL_TransferToCanonicalString( unsigned short handle );
extern qboolean      Scr_LoadScript( const char *filename );

extern bool Scr_IsIdentifier( const char *name );

extern void         *Scr_GetFunction( const char **name, int *developerOnly );
extern void         *Scr_GetMethod( const char **name, int *developerOnly );

extern void          Scr_EmitAnimationInternal( char *animRef, unsigned short animName,
												unsigned short tree, unsigned int sourcePos );
extern unsigned short Scr_UsingTreeInternal( const char *name, int *animTreeValue );
extern void           Scr_UsingTree( const char *name, unsigned int sourcePos );

static void  EmitExpression( sval_arg_t node );
static void  EmitPrimitiveExpression( sval_arg_t node );
static void  EmitPrimitiveExpressionFieldObject( sval_arg_t node, sval_pos_t sourcePos );
static void  EmitExpressionFieldObject( sval_u node, sval_u sourcePos );
static void  EmitVariableExpression( sval_arg_t node );
static void  EmitVariableExpressionRef( sval_arg_t node, bool bCreate );
static void  EmitArrayPrimitiveExpressionRef( sval_u node, bool bCreate,
											  sval_u sourcePos );
static void  EmitArrayExpressionRef( sval_u node, bool bCreate, sval_u sourcePos );
static void  EmitStatement( sval_arg_t node );
static void  EmitStatementList( sval_u block );
static void  EmitCall( sval_u callNode, sval_u args, bool bDropTop );
static void  EmitMethod( sval_u objectNode, sval_u callNode, sval_u args,
						 sval_u methodSourcePos, bool bDropTop );
static void  EmitFunction( sval_u func, sval_u sourcePos );
static int   EmitExpressionList( sval_u list );
static void  AddExpressionListOpcodePos( sval_list_t *list );
static void  Scr_TransferToDeveloperBuffer( void );

static void  Scr_TransferStatementListToDeveloperBuffer( void );
static void  EmitDeveloperStatementList( sval_u block, sval_u sourcePos );

void         Scr_InitDeveloperOpcodes__Fv( void );
void         Scr_InsertDeveloperOpcodes__Fv( void );
void         Scr_ShutdownDeveloperOpcodes__Fv( void );

static void CompileRemoveRefToString( unsigned short string ) {
	if ( !scrCompileGlob_bOwnsStrings ) {
		SL_RemoveRefToString( string );
	}
}

static void EmitCanonicalString( unsigned short string ) {
	unsigned short     *out;
	scrStringFixup_t   *fixup;

	out = (unsigned short *)TempMalloc( 2 );
	scrCompileGlob_codePos = (int)out;

	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_DISCARD ) {
		CompileRemoveRefToString( string );
		return;
	}

	if ( scrCompileGlob_bOwnsStrings ) {
		SL_AddRefToString( string );
	}

	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_INTERN ) {
		*out = SL_TransferToCanonicalString( string );
		return;
	}

	*out = string;
	fixup = (scrStringFixup_t *)Z_MallocInternal( (int)sizeof( scrStringFixup_t ) );
	fixup->codePos = (unsigned short *)( (char *)scrCompileGlob_codePos
					+ ( (int)scrCompilePub_developerBufPos - scrCompileGlob_codeRelocStart ) );
	*fixup->codePos = 0;
	fixup->next = (scrStringFixup_t *)scrCompileGlob_stringFixups;
	scrCompileGlob_stringFixups = (void *)fixup;
}

static void CompileTransferRefToString( unsigned short string, unsigned char usage ) {
	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_DISCARD ) {
		CompileRemoveRefToString( string );
		return;
	}

	if ( scrCompileGlob_bOwnsStrings ) {
		SL_AddRefToString( string );
	}
	SL_TransferRefToString( string, usage );
}

static void EmitOpcode( unsigned char opcode, int stackDelta, int localDepthMode ) {
	if ( scrCompileGlob_bDeferredCheck && scrCompileGlob_codegenMode == SCR_CODEGEN_INTERN ) {
		scrCompileGlob_bDeferredCheck = 0;
		Scr_TransferStatementListToDeveloperBuffer();
	}

	scrCompileGlob_cumulOffset += stackDelta;
	if ( scrCompileGlob_maxOffset < scrCompileGlob_cumulOffset ) {
		scrCompileGlob_maxOffset = scrCompileGlob_cumulOffset;
	}

	if ( localDepthMode && scrCompileGlob_maxCallOffset < scrCompileGlob_cumulOffset ) {
		scrCompileGlob_maxCallOffset = scrCompileGlob_cumulOffset;
		if ( localDepthMode == LOCALDEPTH_CALL ) {
			scrCompileGlob_maxCallOffset = scrCompileGlob_cumulOffset + 1;
		}
	}

	scrCompileGlob_codePos       = (int)TempMalloc( 1 );
	scrCompileGlob_lastOpcodePos = scrCompileGlob_codePos;
	*(unsigned char *)scrCompileGlob_codePos = opcode;
	scrCompilePub_checksum = scrCompilePub_checksum * 31 + opcode;
}

static void EmitNOP( void ) {
	EmitOpcode( OP_NOP, 0, LOCALDEPTH_NONE );
}

static void EmitInteger( int value ) {
	int    *out = (int *)TempMalloc( 4 );

	scrCompileGlob_codePos = (int)out;
	*out = value;
}

static void EmitShort( short value ) {
	short  *out = (short *)TempMalloc( 2 );

	scrCompileGlob_codePos = (int)out;
	*out = value;
}

static void EmitByte( unsigned char value ) {
	unsigned char  *out = (unsigned char *)TempMalloc( 1 );

	scrCompileGlob_codePos = (int)out;
	*out = value;
}

static void EmitFloat( float value ) {
	float  *out = (float *)TempMalloc( 4 );

	scrCompileGlob_codePos = (int)out;
	*out = value;
}

static void EmitString( unsigned short value ) {
	unsigned short *out = (unsigned short *)TempMalloc( 2 );

	scrCompileGlob_codePos = (int)out;
	*out = value;
}

static void EmitBlankPos( void ) {
	int    *out = (int *)TempMalloc( 4 );

	scrCompileGlob_codePos = (int)out;
	*out = 0;
}

static void EmitCodepos( const char *codePos ) {
	const char **out = (const char **)TempMalloc( 4 );

	scrCompileGlob_codePos = (int)out;
	*out = codePos;
}

static void EmitBuiltinFunction( void *function ) {
	void  **out = (void **)TempMalloc( 4 );

	scrCompileGlob_codePos = (int)out;
	*out = function;
}

static void EmitBuiltinMethod( void *method ) {
	void  **out = (void **)TempMalloc( 4 );

	scrCompileGlob_codePos = (int)out;
	*out = method;
}

static void EmitGetFloat( float value ) {
	EmitOpcode( OP_GetFloat, 1, LOCALDEPTH_NONE );
	EmitFloat( value );
}

static void EmitGetInteger( int value ) {
	EmitOpcode( OP_GetInteger, 1, LOCALDEPTH_NONE );
	EmitInteger( value );
}

static void EmitFalse( void ) {
	EmitGetInteger( 0 );
}

static void EmitTrue( void ) {
	EmitGetInteger( 1 );
}

static void EmitIncTop( void ) {
	EmitOpcode( OP_GetUndefined, 1, LOCALDEPTH_NONE );
}

static void EmitSelf( void )  { EmitOpcode( OP_GetSelf,  1, LOCALDEPTH_NONE ); }
static void EmitLevel( void ) { EmitOpcode( OP_GetLevel, 1, LOCALDEPTH_NONE ); }
static void EmitGame( void )  { EmitOpcode( OP_GetGame,  1, LOCALDEPTH_NONE ); }
static void EmitAnim( void )  { EmitOpcode( OP_GetAnim,  1, LOCALDEPTH_NONE ); }

static void EmitEmptyArray( void ) {
	EmitOpcode( OP_EmptyArray, 1, LOCALDEPTH_NONE );
}

static void EmitAnimTree( unsigned int sourcePos ) {
	if ( !scrCompileGlob_animTreeValue ) {
		CompileError( sourcePos, "#using_animtree was not specified" );
		return;
	}
	EmitOpcode( OP_GetInteger, 1, LOCALDEPTH_NONE );
	EmitInteger( scrCompileGlob_animTreeValue );
}

static void EmitSetVariableField( sval_pos_t sourcePos ) {
	EmitOpcode( OP_SetVariableField, -1, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitSafeSetVariableField( sval_u expr, sval_u sourcePos ) {
	EmitOpcode( OP_SafeSetVariableField, 0, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitCanonicalString( (unsigned short)expr.stringValue );
}

static void EmitSafeSetWaittillVariableField( sval_u expr, sval_u sourcePos ) {
	EmitOpcode( OP_SafeSetWaittillField, 0, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitCanonicalString( (unsigned short)expr.stringValue );
}

static void EmitGetString( unsigned short string ) {
	EmitOpcode( OP_GetString, 1, LOCALDEPTH_NONE );
	EmitString( string );
	CompileTransferRefToString( string, SCR_STRING_USAGE_CASE );
}

static void EmitGetIString( unsigned short string ) {
	EmitOpcode( OP_GetIString, 1, LOCALDEPTH_NONE );
	EmitString( string );
	CompileTransferRefToString( string, SCR_STRING_USAGE_CASE );
}

static void EmitCastBool( sval_pos_t sourcePos ) {
	EmitOpcode( OP_CastBool, 0, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitCastInt( sval_pos_t sourcePos ) {
	EmitOpcode( OP_CastInt, 0, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitCastFloat( sval_pos_t sourcePos ) {
	EmitOpcode( OP_CastFloat, 0, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitCastString( sval_pos_t sourcePos ) {
	EmitOpcode( OP_CastString, 0, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitBoolNot( sval_pos_t sourcePos ) {
	EmitOpcode( OP_BoolNot, 0, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitBoolComplement( sval_pos_t sourcePos ) {
	EmitOpcode( OP_BoolComplement, 0, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitSize( sval_u node, sval_u sourcePos ) {
	EmitPrimitiveExpression( SVAL_ARG( node ) );
	EmitOpcode( OP_Size, 0, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
}

static void EmitSelfObject( void ) {
	EmitOpcode( OP_GetSelfObject, 0, LOCALDEPTH_NONE );
}

static void EmitLevelObject( void ) {
	EmitOpcode( OP_GetLevelObject, 0, LOCALDEPTH_NONE );
}

static void EmitAnimObject( void ) {
	EmitOpcode( OP_GetAnimObject, 0, LOCALDEPTH_NONE );
}

static void EmitLocalVariable( sval_u string ) {
	EmitOpcode( OP_EvalLocalVariable, 1, LOCALDEPTH_NONE );
	EmitCanonicalString( (unsigned short)string.stringValue );
}

static void EmitLocalVariableRef( sval_u string ) {
	EmitOpcode( OP_EvalLocalVariableRef, 0, LOCALDEPTH_NONE );
	EmitCanonicalString( (unsigned short)string.stringValue );
}

static void EmitGameRef( void ) {
	EmitOpcode( OP_GetGameRef, 0, LOCALDEPTH_NONE );
}

static void EmitClearLocalVariable( sval_u string ) {
	EmitOpcode( OP_ClearLocalVariable, 0, LOCALDEPTH_NONE );
	EmitCanonicalString( (unsigned short)string.stringValue );
}

static void EmitEvalArray( sval_pos_t arraySourcePos, sval_pos_t indexSourcePos ) {
	EmitOpcode( OP_EvalArray, -1, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( indexSourcePos ) );
	AddOpcodePos( SVAL_POSVAL( arraySourcePos ) );
}

static void EmitEvalArrayRef( bool bCreate, sval_pos_t arraySourcePos,
							  sval_pos_t indexSourcePos ) {
	if ( bCreate ) {
		EmitOpcode( OP_EvalArrayRef, -1, LOCALDEPTH_NONE );
	} else {
		EmitOpcode( OP_EvalArrayRefNoCreate, -1, LOCALDEPTH_NONE );
	}
	AddOpcodePos( SVAL_POSVAL( indexSourcePos ) );
	AddOpcodePos( SVAL_POSVAL( arraySourcePos ) );
}

static void EmitClearArray( sval_pos_t arraySourcePos, sval_pos_t indexSourcePos ) {
	EmitOpcode( OP_ClearArray, -1, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( indexSourcePos ) );
	AddOpcodePos( SVAL_POSVAL( arraySourcePos ) );
}

static void EmitAnimation( sval_u string, sval_u sourcePos ) {
	EmitOpcode( OP_GetAnimation, 1, LOCALDEPTH_NONE );
	EmitInteger( -1 );
	AddOpcodePos( sourcePos.sourcePosValue );

	if ( !scrAnimPub_currentAnimTree ) {
		CompileError( sourcePos.sourcePosValue, "#using_animtree was not specified" );
	} else {
		Scr_EmitAnimationInternal( (char *)scrCompileGlob_codePos,
								   (unsigned short)string.stringValue,
								   scrAnimPub_currentAnimTree,
								   sourcePos.sourcePosValue );
	}
	CompileRemoveRefToString( (unsigned short)string.stringValue );
}

static void EmitFieldVariable( sval_u objectNode, sval_u string, sval_u sourcePos ) {
	EmitPrimitiveExpressionFieldObject( SVAL_ARG( objectNode ), SVAL_POSARG( sourcePos ) );
	EmitOpcode( OP_EvalFieldVariable, 1, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitCanonicalString( (unsigned short)string.stringValue );
}

static void EmitFieldVariableRef( sval_u objectNode, sval_u string, sval_u sourcePos ) {
	EmitPrimitiveExpressionFieldObject( SVAL_ARG( objectNode ), SVAL_POSARG( sourcePos ) );
	EmitOpcode( OP_EvalFieldVariableRef, 0, LOCALDEPTH_NONE );
	EmitCanonicalString( (unsigned short)string.stringValue );
}

static void EmitClearFieldVariable( sval_u objectNode, sval_u string,
									sval_u objectSourcePos, sval_u opcodeSourcePos ) {
	EmitPrimitiveExpressionFieldObject( SVAL_ARG( objectNode ), SVAL_POSARG( objectSourcePos ) );
	EmitOpcode( OP_ClearFieldVariable, 0, LOCALDEPTH_NONE );
	AddOpcodePos( opcodeSourcePos.sourcePosValue );
	EmitCanonicalString( (unsigned short)string.stringValue );
}

static void EmitCallRef( sval_u nameNode, sval_u args, sval_u sourcePos ) {
	EmitCall( nameNode, args, qfalse );
	EmitOpcode( OP_DiscardRef, -1, LOCALDEPTH_NONE );
}

static void EmitMethodRef( sval_u objectNode, sval_u nameNode, sval_u args,
						   sval_u methodSourcePos ) {
	EmitMethod( objectNode, nameNode, args, methodSourcePos, qfalse );
	EmitOpcode( OP_DiscardRef, -1, LOCALDEPTH_NONE );
}

static void EmitDecTop( void ) {
	EmitOpcode( OP_DecTop, -1, LOCALDEPTH_NONE );
}

static void EmitCastFieldObject( sval_pos_t sourcePos ) {
	EmitOpcode( OP_CastFieldObject, -1, LOCALDEPTH_NONE );
	AddOpcodePos( SVAL_POSVAL( sourcePos ) );
}

static void EmitArrayVariable( sval_u objectNode, sval_u indexNode,
							   sval_u objectSourcePos, sval_u indexSourcePos ) {
	EmitExpression( SVAL_ARG( indexNode ) );
	EmitPrimitiveExpression( SVAL_ARG( objectNode ) );
	EmitEvalArray( SVAL_POSARG( objectSourcePos ), SVAL_POSARG( indexSourcePos ) );
}

static void EmitArrayVariableRef( sval_u arrayNode, sval_u indexNode,
								  sval_u arraySourcePos, sval_u indexSourcePos,
								  bool bCreate ) {
	EmitExpression( SVAL_ARG( indexNode ) );
	EmitArrayPrimitiveExpressionRef( arrayNode, bCreate, arraySourcePos );
	EmitEvalArrayRef( bCreate, SVAL_POSARG( arraySourcePos ), SVAL_POSARG( indexSourcePos ) );
}

static void EmitClearArrayVariable( sval_u arrayNode, sval_u indexNode,
									sval_u arraySourcePos, sval_u indexSourcePos ) {
	EmitExpression( SVAL_ARG( indexNode ) );
	EmitArrayPrimitiveExpressionRef( arrayNode, qfalse, arraySourcePos );
	EmitClearArray( SVAL_POSARG( arraySourcePos ), SVAL_POSARG( indexSourcePos ) );
}

static void EmitVariableExpression( sval_arg_t node ) {
	sval_t *n = SVAL_NODE( SVAL_VAL( node ) );

	switch ( n[0] ) {
	case SVAL_STRING_REF:
		EmitLocalVariable( SVAL_U( n[1] ) );
		break;
	case SVAL_ARRAY_REF:
		EmitArrayVariable( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_FIELD_REF:
		EmitFieldVariable( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	default:
		break;
	}
}

static int EmitExpressionList( sval_u list ) {
	sval_cell_t    *item;
	int             count = 0;

	for ( item = SVAL_LIST( list.value )->first; item; item = item->next ) {
		EmitExpression( SVAL_CELL( SVAL_ENTRY( item->value )->node ) );
		count++;
	}
	return count;
}

sval_cell_t *GetSingleParameter( sval_u list ) {
	sval_cell_t *item = SVAL_LIST( list.value )->first;
	if ( !item ) return NULL;
	return item->next ? NULL : item;
}

static void AddExpressionListOpcodePos( sval_list_t *list ) {
	sval_cell_t    *item;

	if ( !scrCompilePub_scriptsAvailable ) {
		return;
	}
	for ( item = list->first; item; item = item->next ) {
		AddOpcodePos( SVAL_ENTRY( item->value )->sourcePos );
	}
}

static unsigned short AddFilePrecache( unsigned short filename, unsigned int sourcePos ) {
	scrScriptLoad_t    *cursor;

	SL_AddRefToString( filename );

	cursor = (scrScriptLoad_t *)scrCompileGlob_loadCursor;
	cursor->filename  = filename;
	cursor->sourcePos = sourcePos;
	scrCompileGlob_loadCursor = (int)( cursor + 1 );

	return GetObject( GetVariable( scrCompilePub_scriptsPos, filename ) );
}

static void EmitFunction( sval_u func, sval_u sourcePos ) {
	sval_t             *n = SVAL_NODE( func.value );
	unsigned short      functionObject;
	unsigned short      functionName;
	unsigned short      functionHandle;
	unsigned short      scriptFilename;
	unsigned short      scriptFunctionName;
	unsigned short      canonical;
	unsigned short      loadedScript;
	unsigned short      scriptRoot;
	unsigned short      countSlot;
	unsigned short      referenceSlot;
	VariableValue       functionValue;
	VariableValue       countValue;
	VariableValue       referenceValue;

	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_DISCARD ) {
		CompileRemoveRefToString( (unsigned short)n[1] );
		if ( n[0] == SVAL_SCRIPT_FUNCTION_REF ) {
			CompileRemoveRefToString( (unsigned short)n[2] );
			scrCompilePub_scriptCount--;
		}
		return;
	}

	functionObject = 0;

	switch ( n[0] ) {
	case SVAL_FUNCTION_REF:
		functionName   = (unsigned short)n[1];
		functionHandle = FindVariable( scrCompileGlob_currentFuncRoot,
									   functionName );
		CompileTransferRefToString( functionName, SCR_STRING_USAGE_FUNCTION );
		if ( !functionHandle ) {
			CompileError( sourcePos.sourcePosValue, "unknown function" );
			return;
		}
		functionObject = FindObject( functionHandle );
		break;
	case SVAL_SCRIPT_FUNCTION_REF:
		scriptFilename = (unsigned short)n[1];

		canonical = Scr_CreateCanonicalFilename( SL_ConvertToString( scriptFilename ) );
		CompileRemoveRefToString( (unsigned short)n[1] );

		loadedScript = FindVariable( scrCompilePub_loadedScripts, canonical );
		scriptRoot   = AddFilePrecache( canonical, sourcePos.sourcePosValue );
		CompileRemoveRefToString( canonical );

		if ( loadedScript ) {
			scriptFunctionName = (unsigned short)n[2];
			functionHandle = FindVariable( scriptRoot, scriptFunctionName );
			CompileTransferRefToString( scriptFunctionName, SCR_STRING_USAGE_FUNCTION );
			if ( !functionHandle ) {
				CompileError( sourcePos.sourcePosValue, "unknown function" );
				return;
			}
		} else {
			functionHandle = GetVariable( scriptRoot, (unsigned short)n[2] );
			CompileTransferRefToString( (unsigned short)n[2], SCR_STRING_USAGE_FUNCTION );
		}

		GetVariableValue( functionHandle, &functionValue );
		if ( functionValue.type == VAR_CODEPOS ) {
			EmitCodepos( functionValue.u.codePosValue );
			return;
		}
		if ( functionValue.type == VAR_INTEGER ) {
			if ( scrCompileGlob_codegenMode != SCR_CODEGEN_RELOCATE ) {
				CompileError( sourcePos.sourcePosValue,
							  "normal script cannot reference /# ... #/ comment" );
			}
			EmitCodepos( (const char *)functionValue.u.intValue );
			return;
		}
		functionObject = GetObject( functionHandle );
		break;
	}

	EmitBlankPos();
	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_DISCARD ) {
		return;
	}

	countSlot = GetVariable( functionObject, SCR_FUNC_REFCOUNT );
	GetVariableValue( countSlot, &countValue );
	if ( countValue.type == VAR_UNDEFINED ) {
		countValue.type = VAR_INTEGER;
		countValue.u.intValue = 0;
	}

	referenceSlot = GetVariable( functionObject,
								 (unsigned int)countValue.u.intValue + SCR_FUNC_FIRST_REF );
	referenceValue.u.intValue = scrCompileGlob_codePos;
	if ( scrCompileGlob_codegenMode != SCR_CODEGEN_RELOCATE ) {
		referenceValue.type = VAR_CODEPOS;
	} else {
		referenceValue.type = VAR_INTEGER;
		referenceValue.u.codePosValue = scrCompilePub_developerBufPos
			+ ( scrCompileGlob_codePos - scrCompileGlob_codeRelocStart );
	}
	SetNewVariableValue( referenceSlot, &referenceValue );

	countValue.u.intValue++;
	SetVariableValue( countSlot, &countValue );
	AddOpcodePos( sourcePos.sourcePosValue );
}

static void EmitGetFunction( sval_u func, sval_u sourcePos ) {
	EmitOpcode( OP_GetFunction, 1, LOCALDEPTH_NONE );
	EmitFunction( func, sourcePos );
}

static void EmitPostScriptFunction( sval_u func, int argCount,
									bool bMethod, sval_u sourcePos ) {
	if ( !bMethod ) {
		EmitOpcode( OP_ScriptFunctionCall, -argCount - 1, LOCALDEPTH_CALL );
	} else {
		EmitOpcode( OP_ScriptMethodCall, -argCount - 2, LOCALDEPTH_CALL );
	}
	EmitFunction( func, sourcePos );
	EmitInteger( argCount );
}

static void EmitPostScriptFunctionPointer( sval_u expr, int argCount,
										   bool bMethod,
										   sval_u callSourcePos,
										   sval_u objectSourcePos ) {
	EmitExpression( SVAL_ARG( expr ) );
	if ( !bMethod ) {
		EmitOpcode( OP_ScriptFunctionCallPtr, -argCount - 2, LOCALDEPTH_CALL );
	} else {
		EmitOpcode( OP_ScriptMethodCallPtr, -argCount - 3, LOCALDEPTH_CALL );
	}
	AddOpcodePos( objectSourcePos.sourcePosValue );
	AddOpcodePos( callSourcePos.sourcePosValue );
	EmitInteger( argCount );
}

static void EmitPostScriptThread( sval_u func, int argCount,
								  bool bMethod, sval_u sourcePos ) {
	if ( !bMethod ) {
		EmitOpcode( OP_ScriptThreadCall, -argCount + 1, LOCALDEPTH_THREAD );
	} else {
		EmitOpcode( OP_ScriptMethodThreadCall, -argCount, LOCALDEPTH_THREAD );
	}
	EmitFunction( func, sourcePos );
	EmitInteger( argCount );
}

static void EmitPostScriptThreadPointer( sval_u expr, int argCount,
										 bool bMethod,
										 sval_u sourcePos ) {
	EmitExpression( SVAL_ARG( expr ) );
	if ( !bMethod ) {
		EmitOpcode( OP_ScriptThreadCallPtr, -argCount, LOCALDEPTH_THREAD );
	} else {
		EmitOpcode( OP_ScriptMethodThreadCallPtr, -argCount - 1, LOCALDEPTH_THREAD );
	}
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitInteger( argCount );
}

static void EmitPostScriptFunctionCall( sval_u func, int argCount,
										bool bMethod,
										sval_u callSourcePos ) {
	sval_t *callee = SVAL_NODE( func.value );

	switch ( callee[0] ) {
	case SVAL_SCRIPT_FUNCTION_NAME:
		EmitPostScriptFunction( SVAL_U( callee[1] ), argCount, bMethod, callSourcePos );
		break;
	case SVAL_FUNCTION_POINTER_CALL:
		EmitPostScriptFunctionPointer( SVAL_U( callee[1] ), argCount, bMethod,
									   callSourcePos, SVAL_U( callee[2] ) );
		break;
	}
}

static void EmitPostScriptThreadCall( sval_u func, int argCount,
									  bool bMethod,
									  sval_u callSourcePos,
									  sval_u methodSourcePos ) {
	sval_t *callee = SVAL_NODE( func.value );

	switch ( callee[0] ) {
	case SVAL_SCRIPT_FUNCTION_NAME:
		EmitPostScriptThread( SVAL_U( callee[1] ), argCount, bMethod, methodSourcePos );
		break;
	case SVAL_FUNCTION_POINTER_CALL:
		EmitPostScriptThreadPointer( SVAL_U( callee[1] ), argCount, bMethod,
									 SVAL_U( callee[2] ) );
		break;
	}
	AddOpcodePos( callSourcePos.sourcePosValue );
}

static void EmitPreFunctionCall( sval_u callNode ) {
	if ( SVAL_NODE( callNode.value )[0] == SVAL_FUNCTION_CALL ) {
		EmitOpcode( OP_PreScriptCall, 2, LOCALDEPTH_NONE );
	}
}

static void EmitPostFunctionCall( sval_u func, int argCount, bool bMethod ) {
	sval_t *n = SVAL_NODE( func.value );

	switch ( n[0] ) {
	case SVAL_FUNCTION_CALL:
		EmitPostScriptFunctionCall( SVAL_U( n[1] ), argCount, bMethod, SVAL_U( n[2] ) );
		break;
	case SVAL_METHOD_CALL:
		EmitPostScriptThreadCall( SVAL_U( n[1] ), argCount, bMethod,
								  SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	}
}

static unsigned short GetBuiltin( sval_u callNode ) {
	sval_t         *n = SVAL_NODE( callNode.value );
	sval_t         *callee;
	sval_t         *nameNode;

	if ( n[0] != SVAL_FUNCTION_CALL ) {
		return 0;
	}
	callee = SVAL_NODE( n[1] );
	if ( callee[0] != SVAL_SCRIPT_FUNCTION_NAME ) {
		return 0;
	}
	nameNode = SVAL_NODE( callee[1] );
	if ( nameNode[0] != SVAL_FUNCTION_REF ) {
		return 0;
	}

	if ( FindVariable( scrCompileGlob_currentFuncRoot, (unsigned short)nameNode[1] ) ) {
		return 0;
	}
	return (unsigned short)nameNode[1];
}

static void EmitCall( sval_u callNode, sval_u args, bool bDropTop ) {
	unsigned short  builtinName;
	const char     *builtinText;
	void           *function;
	int             developerOnly;
	int             savedChecksum;
	unsigned int    callSourcePos;
	void           *tempMark;
	int             argCount;

	builtinName = GetBuiltin( callNode );
	if ( builtinName ) {
		builtinText   = SL_ConvertToString( builtinName );
		developerOnly = 0;
		function      = Scr_GetFunction( &builtinText, &developerOnly );

		callSourcePos = SVAL_NODE( callNode.value )[2];
		savedChecksum = scrCompilePub_checksum;
		tempMark      = TempMalloc( 0 );
		if ( developerOnly ) {
			if ( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
				developerOnly = 0;
			} else {
				if ( !bDropTop ) {
					CompileError( callSourcePos, "developer command can only be used as a statement "
												 "if not in a /# ... #/ comment" );
				}
				if ( !scrCompilePub_developerScript ) {
					scrCompileGlob_codegenMode = SCR_CODEGEN_DISCARD;
				} else {
					if ( !scrCompileGlob_bDeferredCheck ) {
						EmitOpcode( OP_DevBlockBegin, 0, LOCALDEPTH_NONE );
						scrCompileGlob_codeRelocStart = scrCompileGlob_codePos;
					}
					scrCompileGlob_codegenMode = SCR_CODEGEN_RELOCATE;
				}
			}
		}

		argCount = EmitExpressionList( args );
		if ( argCount >= SCR_BUILTIN_PARAM_LIMIT ) {
			CompileRemoveRefToString( builtinName );
			CompileError( callSourcePos, "parameter count exceeds 256" );
		}
		if ( !function ) {
			CompileError( callSourcePos, "unknown (builtin) function '%s'", builtinText );
			CompileRemoveRefToString( builtinName );
		} else {
			CompileRemoveRefToString( builtinName );
			EmitOpcode( OP_CallBuiltin, -argCount + 1, LOCALDEPTH_BUILTIN );
			EmitByte( (unsigned char)argCount );
			EmitBuiltinFunction( function );
			AddOpcodePos( callSourcePos );
		}

		AddExpressionListOpcodePos( SVAL_LIST( args.value ) );
		if ( bDropTop ) {
			EmitDecTop();
		}
		if ( developerOnly ) {
			scrCompileGlob_codegenMode = SCR_CODEGEN_INTERN;
			if ( scrCompilePub_developerScript ) {
				scrCompileGlob_bDeferredCheck = 1;
			} else {
				TempMemorySetPos( tempMark );
			}
			scrCompilePub_checksum = savedChecksum;
		}
	} else {
		EmitPreFunctionCall( callNode );
		argCount = EmitExpressionList( args );
		EmitPostFunctionCall( callNode, argCount, 0 );
		AddExpressionListOpcodePos( SVAL_LIST( args.value ) );
		if ( bDropTop ) {
			EmitDecTop();
		}
	}
}

static void EmitMethod( sval_u objectNode, sval_u callNode, sval_u args,
						sval_u methodSourcePos, bool bDropTop ) {
	unsigned short  builtinName;
	const char     *builtinText;
	void           *method;
	int             developerOnly;
	int             savedChecksum;
	unsigned int    callSourcePos;
	void           *tempMark;
	int             argCount;

	builtinName = GetBuiltin( callNode );
	if ( builtinName ) {
		builtinText   = SL_ConvertToString( builtinName );
		developerOnly = 0;
		method        = Scr_GetMethod( &builtinText, &developerOnly );

		callSourcePos = SVAL_NODE( callNode.value )[2];
		savedChecksum = scrCompilePub_checksum;
		tempMark      = TempMalloc( 0 );
		if ( developerOnly ) {
			if ( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
				developerOnly = 0;
			} else {
				if ( !bDropTop ) {
					CompileError( callSourcePos, "developer command can only be used as a statement "
												 "if not in a /# ... #/ comment" );
				}
				if ( !scrCompilePub_developerScript ) {
					scrCompileGlob_codegenMode = SCR_CODEGEN_DISCARD;
				} else {
					if ( !scrCompileGlob_bDeferredCheck ) {
						EmitOpcode( OP_DevBlockBegin, 0, LOCALDEPTH_NONE );
						scrCompileGlob_codeRelocStart = scrCompileGlob_codePos;
					}
					scrCompileGlob_codegenMode = SCR_CODEGEN_RELOCATE;
				}
			}
		}

		argCount = EmitExpressionList( args );
		EmitPrimitiveExpression( SVAL_ARG( objectNode ) );
		if ( argCount >= SCR_BUILTIN_PARAM_LIMIT ) {
			CompileRemoveRefToString( builtinName );
			CompileError( callSourcePos, "parameter count exceeds 256" );
		}
		if ( !method ) {
			CompileError( callSourcePos, "unknown (builtin) method '%s'", builtinText );
			CompileRemoveRefToString( builtinName );
		} else {
			CompileRemoveRefToString( builtinName );
			EmitOpcode( OP_CallBuiltinMethod, -argCount, LOCALDEPTH_BUILTIN );
			EmitByte( (unsigned char)argCount );
			EmitBuiltinMethod( method );
			AddOpcodePos( callSourcePos );
		}

		AddOpcodePos( methodSourcePos.sourcePosValue );
		AddExpressionListOpcodePos( SVAL_LIST( args.value ) );
		if ( bDropTop ) {
			EmitDecTop();
		}
		if ( developerOnly ) {
			scrCompileGlob_codegenMode = SCR_CODEGEN_INTERN;
			if ( scrCompilePub_developerScript ) {
				scrCompileGlob_bDeferredCheck = 1;
			} else {
				TempMemorySetPos( tempMark );
			}
			scrCompilePub_checksum = savedChecksum;
		}
	} else {
		EmitPreFunctionCall( callNode );
		argCount = EmitExpressionList( args );
		EmitPrimitiveExpression( SVAL_ARG( objectNode ) );
		EmitPostFunctionCall( callNode, argCount, 1 );
		AddOpcodePos( methodSourcePos.sourcePosValue );
		AddExpressionListOpcodePos( SVAL_LIST( args.value ) );
		if ( bDropTop ) {
			EmitDecTop();
		}
	}
}

static void AdjustFunctionAddresses( void ) {
	unsigned short      functionSlot;
	unsigned short      functionObject;
	unsigned short      definitionSlot;
	unsigned short      referenceCountSlot;
	unsigned short      referenceSlot;
	VariableValue       definitionValue;
	VariableValue       referenceCountValue;
	VariableValue      *referenceValue;
	int                 index;

	definitionValue.type = VAR_UNDEFINED;
	definitionValue.u.intValue = 0;

	for ( functionSlot = FindNextSibling( scrCompileGlob_currentFuncRoot );
		  functionSlot;
		  functionSlot = FindNextSibling( functionSlot ) ) {

		functionObject = FindObject( functionSlot );

		definitionSlot = FindVariable( functionObject, SCR_FUNC_DEFINITION );
		if ( definitionSlot ) {
			GetVariableValue( definitionSlot, &definitionValue );
		}

		referenceCountSlot = FindVariable( functionObject, SCR_FUNC_REFCOUNT );
		if ( referenceCountSlot ) {
			GetVariableValue( referenceCountSlot, &referenceCountValue );

			for ( index = 0; index < referenceCountValue.u.intValue; index++ ) {
				referenceSlot  = FindVariable( functionObject,
											   (unsigned int)( index + SCR_FUNC_FIRST_REF ) );
				referenceValue = GetVariableValueAddress( referenceSlot );

				if ( definitionValue.type == VAR_INTEGER
				  && GetVarType( referenceSlot ) == VAR_CODEPOS ) {
					CompileError2( referenceValue->u.codePosValue,
								   "normal script cannot reference /# ... #/ comment" );
				} else if ( definitionSlot ) {
					*(unsigned int *)referenceValue->u.intValue =
						(unsigned int)definitionValue.u.intValue;
				} else {
					CompileError2( referenceValue->u.codePosValue, "unknown function" );
				}
			}
		}

		if ( definitionSlot ) {
			SetVariableValue( functionSlot, &definitionValue );
		}
	}
}

static void SpecifyThreadPosition( unsigned short functionObject,
								   unsigned int sourcePos ) {
	unsigned short  definitionSlot;
	VariableValue   definitionValue;

	definitionSlot = GetVariable( functionObject, SCR_FUNC_DEFINITION );
	GetVariableValue( definitionSlot, &definitionValue );

	if ( definitionValue.type != VAR_UNDEFINED ) {
		CompileError( sourcePos, "function already defined" );
		return;
	}

	definitionValue.type       = VAR_CODEPOS;
	definitionValue.u.intValue = 0;
	SetNewVariableValue( definitionSlot, &definitionValue );
}

static void SpecifyDeveloperThreadPosition( unsigned short functionObject,
											unsigned int sourcePos ) {
	unsigned short  definitionSlot;
	VariableValue   definitionValue;

	if ( !scrCompilePub_developerScript ) {
		return;
	}

	definitionSlot = GetVariable( functionObject, SCR_FUNC_DEFINITION );
	GetVariableValue( definitionSlot, &definitionValue );

	if ( definitionValue.type != VAR_UNDEFINED ) {
		CompileError( sourcePos, "function already defined" );
		return;
	}

	definitionValue.type       = VAR_INTEGER;
	definitionValue.u.intValue = 0;
	SetNewVariableValue( definitionSlot, &definitionValue );
}

static void SetThreadPosition( unsigned short functionObject ) {
	void *position;
	unsigned short definitionSlot;
	position = TempMalloc( 0 );
	definitionSlot = FindVariable( functionObject, SCR_FUNC_DEFINITION );
	GetVariableValueAddress( definitionSlot )->u.pointerValue = position;
}

static void SetDeveloperThreadPosition( unsigned short functionObject, sval_u sourcePos ) {
	int position;
	unsigned short definitionSlot;
	position = (int)TempMalloc( 0 ) + ( (int)scrCompilePub_developerBufPos - scrCompileGlob_codeRelocStart );
	definitionSlot = FindVariable( functionObject, SCR_FUNC_DEFINITION );
	GetVariableValueAddress( definitionSlot )->u.intValue = position;
}

static void EmitCallExpression( sval_u node, bool bDropTop ) {
	sval_t *n = SVAL_NODE( node.value );

	switch ( n[0] ) {
	case SVAL_FUNCTION_CALL_VALUE:
		EmitCall( SVAL_U( n[1] ), SVAL_U( n[2] ), bDropTop );
		break;
	case SVAL_METHOD_CALL_VALUE:
		EmitMethod( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ), bDropTop );
		break;
	}
}

static void EmitCallExpressionRef( sval_u node ) {
	sval_t *n = SVAL_NODE( node.value );

	switch ( n[0] ) {
	case SVAL_FUNCTION_CALL_VALUE:
		EmitCallRef( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	case SVAL_METHOD_CALL_VALUE:
		EmitMethodRef( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	}
}

static void EmitCallExpressionFieldObject( sval_u node ) {
	sval_t *n = SVAL_NODE( node.value );

	switch ( n[0] ) {
	case SVAL_FUNCTION_CALL_VALUE:
		EmitCall( SVAL_U( n[1] ), SVAL_U( n[2] ), qfalse );
		EmitCastFieldObject( SVAL_CELL( n[3] ) );
		break;
	case SVAL_METHOD_CALL_VALUE:
		EmitMethod( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ), qfalse );
		EmitCastFieldObject( SVAL_CELL( n[5] ) );
		break;
	}
}

static void EmitPrimitiveExpressionList( sval_u list, sval_u sourcePos ) {
	int     count;

	count = EmitExpressionList( list );
	switch ( count ) {
	case 1:
		return;
	case 3:
		EmitOpcode( OP_Vector, -2, LOCALDEPTH_NONE );
		AddExpressionListOpcodePos( SVAL_LIST( list.value ) );
		return;
	default:
		CompileError( sourcePos.sourcePosValue,
					  "expression list must have 1 or 3 parameters" );
		return;
	}
}

static void EmitArrayExpressionListRef( sval_list_t *list, bool bCreate,
										unsigned int sourcePos ) {
	sval_cell_t    *item;
	sval_entry_t   *entry;

	item = list->first;
	if ( item && item->next ) item = NULL;
	if ( item ) {
		entry = SVAL_ENTRY( item->value );
		EmitArrayExpressionRef( SVAL_U( entry->node ), bCreate, SVAL_U( entry->sourcePos ) );
		return;
	}

	if ( EmitExpressionList( SVAL_U( list ) ) == 3 ) {
		EmitOpcode( OP_Vector, -2, LOCALDEPTH_NONE );
		AddExpressionListOpcodePos( list );
		EmitOpcode( OP_DiscardRef, -1, LOCALDEPTH_NONE );
	} else {
		CompileError( sourcePos, "not an array, string, or vector" );
	}
}

static void EmitExpressionListFieldObject( sval_u list, sval_u sourcePos ) {
	sval_cell_t    *item;
	sval_entry_t   *entry;

	item = SVAL_LIST( list.value )->first;
	if ( item && item->next ) item = NULL;
	if ( item ) {
		entry = SVAL_ENTRY( item->value );
		EmitExpressionFieldObject( SVAL_U( entry->node ), SVAL_U( entry->sourcePos ) );
		return;
	}

	CompileError( sourcePos.sourcePosValue, "not an object" );
	EmitExpressionList( list );
}

static void EmitPrimitiveExpression( sval_arg_t node ) {
	sval_t *n = SVAL_NODE( SVAL_VAL( node ) );
	float   f;

	switch ( n[0] ) {
	case SVAL_EXPRESSION_LIST:
		EmitPrimitiveExpressionList( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_INTEGER_LITERAL:
		EmitGetInteger( (int)n[1] );
		break;
	case SVAL_FLOAT_LITERAL:
		EmitGetFloat( *(float *)&n[1] );
		break;
	case SVAL_NEG_INTEGER_LITERAL:
		EmitGetInteger( -(int)n[1] );
		break;
	case SVAL_NEG_FLOAT_LITERAL:
		f = -*(float *)&n[1];
		EmitGetFloat( f );
		break;
	case SVAL_STRING:
		EmitGetString( (unsigned short)n[1] );
		break;
	case SVAL_ISTRING:
		EmitGetIString( (unsigned short)n[1] );
		break;
	case SVAL_CALL_VALUE:
		EmitCallExpression( SVAL_U( n[1] ), qfalse );
		break;
	case SVAL_REFERENCE_EXPRESSION:
		EmitVariableExpression( SVAL_CELL( n[1] ) );
		break;
	case SVAL_UNDEFINED:
		EmitIncTop();
		break;
	case SVAL_SELF:
		EmitSelf();
		break;
	case SVAL_LEVEL:
		EmitLevel();
		break;
	case SVAL_GAME:
		EmitGame();
		break;
	case SVAL_ANIM:
		EmitAnim();
		break;
	case SVAL_SIZE:
		EmitSize( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_SCRIPT_FUNCTION_NAME:
		EmitGetFunction( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_EMPTY_ARRAY:
		EmitEmptyArray();
		break;
	case SVAL_ANIM_STRING:
		EmitAnimation( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_LITERAL_ZERO:
		EmitFalse();
		break;
	case SVAL_LITERAL_ONE:
		EmitTrue();
		break;
	case SVAL_ANIMTREE:
		EmitAnimTree( n[1] );
		break;
	default:
		break;
	}
}

static void EmitBoolOrExpression( sval_u leftNode, sval_u leftSourcePos,
								  sval_u rightNode, sval_u rightSourcePos ) {
	char   *patch;
	char   *end;

	EmitExpression( SVAL_ARG( leftNode ) );
	EmitOpcode( OP_JumpOnTrueExpr, -1, LOCALDEPTH_NONE );
	AddOpcodePos( leftSourcePos.sourcePosValue );
	EmitInteger( 0 );
	patch = (char *)scrCompileGlob_codePos;

	EmitExpression( SVAL_ARG( rightNode ) );
	EmitCastBool( SVAL_POSARG( rightSourcePos ) );

	end = (char *)TempMalloc( 0 );
	*(int *)patch = (int)( end - patch ) - 4;
}

static void EmitBoolAndExpression( sval_u leftNode, sval_u leftSourcePos,
								   sval_u rightNode, sval_u rightSourcePos ) {
	char   *patch;
	char   *end;

	EmitExpression( SVAL_ARG( leftNode ) );
	EmitOpcode( OP_JumpOnFalseExpr, -1, LOCALDEPTH_NONE );
	AddOpcodePos( leftSourcePos.sourcePosValue );
	EmitInteger( 0 );
	patch = (char *)scrCompileGlob_codePos;

	EmitExpression( SVAL_ARG( rightNode ) );
	EmitCastBool( SVAL_POSARG( rightSourcePos ) );

	end = (char *)TempMalloc( 0 );
	*(int *)patch = (int)( end - patch ) - 4;
}

static void EmitBinaryOperatorExpression( sval_u leftNode, sval_u rightNode,
										  sval_u opcode, sval_u sourcePos ) {
	EmitExpression( SVAL_ARG( leftNode ) );
	EmitExpression( SVAL_ARG( rightNode ) );
	EmitOpcode( (unsigned char)opcode.type, -1, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
}

static void EmitBinaryEqualsOperatorExpression( sval_u refNode, sval_u valueNode,
												sval_u opcode, sval_u sourcePos ) {
	scrCompileGlob_bOwnsStrings = 1;
	EmitVariableExpression( SVAL_ARG( refNode ) );
	scrCompileGlob_bOwnsStrings = 0;

	EmitExpression( SVAL_ARG( valueNode ) );
	EmitOpcode( (unsigned char)opcode.type, -1, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );

	EmitVariableExpressionRef( SVAL_ARG( refNode ), qtrue );
	EmitSetVariableField( SVAL_POSARG( sourcePos ) );
}

static void EmitExpression( sval_arg_t node ) {
	sval_t *n = SVAL_NODE( SVAL_VAL( node ) );

	switch ( n[0] ) {
	case SVAL_PRIMITIVE_EXPRESSION:
		EmitPrimitiveExpression( SVAL_CELL( n[1] ) );
		break;
	case SVAL_BOOL_OR:
		EmitBoolOrExpression( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_BOOL_AND:
		EmitBoolAndExpression( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_BINARY_OPERATOR:
		EmitBinaryOperatorExpression( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_CAST_BOOL:
		EmitExpression( SVAL_CELL( n[1] ) );
		EmitCastBool( SVAL_CELL( n[2] ) );
		break;
	case SVAL_CAST_INT:
		EmitExpression( SVAL_CELL( n[1] ) );
		EmitCastInt( SVAL_CELL( n[2] ) );
		break;
	case SVAL_CAST_FLOAT:
		EmitExpression( SVAL_CELL( n[1] ) );
		EmitCastFloat( SVAL_CELL( n[2] ) );
		break;
	case SVAL_CAST_STRING:
		EmitExpression( SVAL_CELL( n[1] ) );
		EmitCastString( SVAL_CELL( n[2] ) );
		break;
	case SVAL_BOOL_NOT:
		EmitExpression( SVAL_CELL( n[1] ) );
		EmitBoolNot( SVAL_CELL( n[2] ) );
		break;
	case SVAL_BOOL_COMPLEMENT:
		EmitExpression( SVAL_CELL( n[1] ) );
		EmitBoolComplement( SVAL_CELL( n[2] ) );
		break;
	default:
		break;
	}
}

static void EmitVariableExpressionRef( sval_arg_t node, bool bCreate ) {
	sval_t *n = SVAL_NODE( SVAL_VAL( node ) );

	switch ( n[0] ) {
	case SVAL_STRING_REF:
		EmitLocalVariableRef( SVAL_U( n[1] ) );
		break;
	case SVAL_ARRAY_REF:
		EmitArrayVariableRef( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ),
							  bCreate );
		break;
	case SVAL_FIELD_REF:
		EmitFieldVariableRef( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	default:
		break;
	}
}

static void EmitArrayPrimitiveExpressionRef( sval_u node, bool bCreate,
											 sval_u sourcePos ) {
	sval_t *n = SVAL_NODE( node.value );

	switch ( n[0] ) {
	case SVAL_EXPRESSION_LIST:
		EmitArrayExpressionListRef( SVAL_LIST( n[1] ), bCreate, sourcePos.sourcePosValue );
		break;
	case SVAL_CALL_VALUE:
		EmitCallExpressionRef( SVAL_U( n[1] ) );
		break;
	case SVAL_REFERENCE_EXPRESSION:
		EmitVariableExpressionRef( SVAL_CELL( n[1] ), bCreate );
		break;
	case SVAL_GAME:
		EmitGameRef();
		break;
	default:
		CompileError( sourcePos.sourcePosValue, "not an array, string, or vector" );
		EmitPrimitiveExpression( SVAL_ARG( node ) );
		break;
	}
}

static void EmitArrayExpressionRef( sval_u node, bool bCreate, sval_u sourcePos ) {
	sval_t *n = SVAL_NODE( node.value );

	if ( n[0] != SVAL_PRIMITIVE_EXPRESSION ) {
		CompileError( sourcePos.sourcePosValue, "not an array, string, or vector" );
		EmitExpression( SVAL_ARG( node ) );
		return;
	}
	EmitArrayPrimitiveExpressionRef( SVAL_U( n[1] ), bCreate, SVAL_U( n[2] ) );
}

static void EmitPrimitiveExpressionFieldObject( sval_arg_t node, sval_pos_t sourcePos ) {
	sval_t *n = SVAL_NODE( SVAL_VAL( node ) );

	switch ( n[0] ) {
	case SVAL_EXPRESSION_LIST:
		EmitExpressionListFieldObject( SVAL_U( n[1] ), SVAL_U( sourcePos ) );
		return;
	case SVAL_CALL_VALUE:
		EmitCallExpressionFieldObject( SVAL_U( n[1] ) );
		return;
	case SVAL_REFERENCE_EXPRESSION:
		EmitVariableExpression( SVAL_CELL( n[1] ) );
		EmitCastFieldObject( SVAL_CELL( n[2] ) );
		return;
	case SVAL_SELF:
		EmitSelfObject();
		return;
	case SVAL_LEVEL:
		EmitLevelObject();
		return;
	case SVAL_ANIM:
		EmitAnimObject();
		return;
	default:
		break;
	}

	CompileError( SVAL_POSVAL( sourcePos ), "not an object" );
	EmitPrimitiveExpression( node );
}

static void EmitExpressionFieldObject( sval_u node, sval_u sourcePos ) {
	sval_t *n = SVAL_NODE( node.value );

	if ( n[0] != SVAL_PRIMITIVE_EXPRESSION ) {
		CompileError( sourcePos.sourcePosValue, "not an object" );
		EmitExpression( SVAL_ARG( node ) );
		return;
	}

	EmitPrimitiveExpressionFieldObject( SVAL_CELL( n[1] ), SVAL_CELL( n[2] ) );
}

__declspec(noinline) static void ConnectBreakStatements( void ) {
	char                   *here;
	scrCodeOffsetPatch_t   *patch;

	here = (char *)TempMalloc( 0 );
	for ( patch = (scrCodeOffsetPatch_t *)scrCompileGlob_breakList;
		  patch; patch = patch->next ) {
		*(int *)patch->codePos = (int)( here - patch->codePos );
	}
}

static void ConnectContinueStatements( void ) {
	char                   *here;
	scrCodeOffsetPatch_t   *patch;

	EmitNOP();
	here = (char *)TempMalloc( 0 );
	for ( patch = (scrCodeOffsetPatch_t *)scrCompileGlob_contList;
		  patch; patch = patch->next ) {
		*(int *)patch->codePos = (int)( here - patch->codePos );
	}
}

static bool IsUndefinedPrimitiveExpression( sval_u node ) {
	return SVAL_NODE( node.value )[0] == SVAL_UNDEFINED ? qtrue : qfalse;
}

static bool IsUndefinedExpression( sval_u node ) {
	sval_t         *n = SVAL_NODE( node.value );
	unsigned char   result;

	if ( n[0] == SVAL_PRIMITIVE_EXPRESSION ) {
		/* a named result reproduces the original C++ bool return */
		result = IsUndefinedPrimitiveExpression( SVAL_U( n[1] ) );
		return result;
	}
	return 0;
}

static void EmitClearVariableExpression( sval_u node ) {
	sval_t *n = SVAL_NODE( node.value );

	switch ( n[0] ) {
	case SVAL_STRING_REF:
		EmitClearLocalVariable( SVAL_U( n[1] ) );
		break;
	case SVAL_ARRAY_REF:
		EmitClearArrayVariable( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_FIELD_REF:
		EmitClearFieldVariable( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	default:
		break;
	}
}

static void EmitAssignmentStatement( sval_u refNode, sval_u valueNode,
									 sval_u sourcePos ) {
	if ( IsUndefinedExpression( valueNode ) ) {
		EmitClearVariableExpression( refNode );
		return;
	}

	EmitExpression( SVAL_ARG( valueNode ) );
	EmitVariableExpressionRef( SVAL_ARG( refNode ), qtrue );
	EmitSetVariableField( SVAL_POSARG( sourcePos ) );
}

static void EmitExpressionStatement( sval_u node ) {
	EmitCallExpression( node, qtrue );
}

static void EmitReturnStatement( sval_u node ) {
	EmitExpression( SVAL_ARG( node ) );
	EmitOpcode( OP_Return, -1, LOCALDEPTH_NONE );
}

static void EmitEndStatement( void ) {
	EmitOpcode( OP_End, 0, LOCALDEPTH_NONE );
}

static void EmitWaitStatement( sval_u timeNode, sval_u timeSourcePos,
							   sval_u opcodeSourcePos ) {
	if ( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( opcodeSourcePos.sourcePosValue,
					  "wait not allowed in /# ... #/ comment" );
	}

	EmitExpression( SVAL_ARG( timeNode ) );
	EmitOpcode( OP_Wait, -1, LOCALDEPTH_NONE );
	AddOpcodePos( opcodeSourcePos.sourcePosValue );
	AddOpcodePos( timeSourcePos.sourcePosValue );
}

static void EmitIfStatement( sval_u conditionNode, sval_u bodyNode,
							 sval_u sourcePos ) {
	char   *falsePatch;
	char   *here;

	EmitExpression( SVAL_ARG( conditionNode ) );
	EmitOpcode( OP_JumpOnFalse, -1, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitInteger( 0 );
	falsePatch = (char *)scrCompileGlob_codePos;

	EmitStatement( SVAL_ARG( bodyNode ) );
	EmitNOP();
	here = (char *)TempMalloc( 0 );
	*(int *)falsePatch = (int)( here - falsePatch ) - 4;
}

static void EmitIfElseStatement( sval_u conditionNode, sval_u thenNode,
								 sval_u elseNode, sval_u sourcePos ) {
	char   *falsePatch;
	char   *endPatch;
	char   *here;

	EmitExpression( SVAL_ARG( conditionNode ) );
	EmitOpcode( OP_JumpOnFalse, -1, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitInteger( 0 );
	falsePatch = (char *)scrCompileGlob_codePos;

	EmitStatement( SVAL_ARG( thenNode ) );
	EmitOpcode( OP_Jump, 0, LOCALDEPTH_NONE );
	EmitInteger( 0 );
	endPatch = (char *)scrCompileGlob_codePos;

	here = (char *)TempMalloc( 0 );
	*(int *)falsePatch = (int)( here - falsePatch ) - 4;

	EmitStatement( SVAL_ARG( elseNode ) );
	EmitNOP();

	here = (char *)TempMalloc( 0 );
	*(int *)endPatch = (int)( here - endPatch );
}

static void EmitWhileStatement( sval_u conditionNode, sval_u bodyNode,
								sval_u conditionSourcePos,
								sval_u loopSourcePos ) {
	unsigned char           breakAllowed;
	unsigned char           breakAllowedDev;
	scrCodeOffsetPatch_t   *breakList;
	unsigned char           contAllowed;
	unsigned char           contAllowedDev;
	scrCodeOffsetPatch_t   *contList;
	char                   *loopStart;
	char                   *falsePatch;
	char                   *jumpPos;
	char                   *here;

	EmitNOP();
	breakAllowed    = scrCompileGlob_breakAllowed;
	breakAllowedDev = scrCompileGlob_breakAllowedDev;
	breakList       = (scrCodeOffsetPatch_t *)scrCompileGlob_breakList;
	scrCompileGlob_breakAllowed    = 0;
	scrCompileGlob_breakAllowedDev = 0;
	contAllowed     = scrCompileGlob_contAllowed;
	contAllowedDev  = scrCompileGlob_contAllowedDev;
	contList        = (scrCodeOffsetPatch_t *)scrCompileGlob_contList;
	scrCompileGlob_contAllowed     = 0;
	scrCompileGlob_contAllowedDev  = 0;

	loopStart = (char *)TempMalloc( 0 );
	EmitExpression( SVAL_ARG( conditionNode ) );
	EmitOpcode( OP_JumpOnFalse, -1, LOCALDEPTH_NONE );
	AddOpcodePos( conditionSourcePos.sourcePosValue );
	EmitInteger( 0 );
	falsePatch = (char *)scrCompileGlob_codePos;

	scrCompileGlob_breakAllowed    = 1;
	scrCompileGlob_breakAllowedDev = scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN;
	scrCompileGlob_breakList       = 0;
	scrCompileGlob_contAllowed     = 1;
	scrCompileGlob_contAllowedDev  = scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN;
	scrCompileGlob_contList        = 0;
	EmitStatement( SVAL_ARG( bodyNode ) );
	scrCompileGlob_breakAllowed    = 0;
	scrCompileGlob_breakAllowedDev = 0;
	scrCompileGlob_contAllowed     = 0;
	scrCompileGlob_contAllowedDev  = 0;
	ConnectContinueStatements();

	EmitOpcode( OP_JumpBack, 0, LOCALDEPTH_NONE );
	AddOpcodePos( loopSourcePos.sourcePosValue );
	jumpPos = (char *)TempMalloc( 0 );
	EmitInteger( (int)( loopStart - jumpPos ) );

	here = (char *)TempMalloc( 0 );
	*(int *)falsePatch = (int)( here - falsePatch ) - 4;
	ConnectBreakStatements();
	scrCompileGlob_breakAllowed    = breakAllowed;
	scrCompileGlob_breakAllowedDev = breakAllowedDev;
	scrCompileGlob_breakList       = (int)breakList;
	scrCompileGlob_contAllowed     = contAllowed;
	scrCompileGlob_contAllowedDev  = contAllowedDev;
	scrCompileGlob_contList        = (int)contList;
}

static void EmitDoWhileStatement( sval_u bodyNode, sval_u conditionNode,
								  sval_u conditionSourcePos,
								  sval_u loopSourcePos ) {
	unsigned char           breakAllowed;
	unsigned char           breakAllowedDev;
	scrCodeOffsetPatch_t   *breakList;
	unsigned char           contAllowed;
	unsigned char           contAllowedDev;
	scrCodeOffsetPatch_t   *contList;
	char                   *loopStart;
	char                   *jumpPos;

	EmitNOP();
	breakAllowed    = scrCompileGlob_breakAllowed;
	breakAllowedDev = scrCompileGlob_breakAllowedDev;
	breakList       = (scrCodeOffsetPatch_t *)scrCompileGlob_breakList;
	contAllowed     = scrCompileGlob_contAllowed;
	contAllowedDev  = scrCompileGlob_contAllowedDev;
	contList        = (scrCodeOffsetPatch_t *)scrCompileGlob_contList;
	scrCompileGlob_breakAllowed    = 1;
	scrCompileGlob_breakAllowedDev = scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN;
	scrCompileGlob_breakList       = 0;
	scrCompileGlob_contAllowed     = 1;
	scrCompileGlob_contAllowedDev  = scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN;
	scrCompileGlob_contList        = 0;

	loopStart = (char *)TempMalloc( 0 );
	EmitStatement( SVAL_ARG( bodyNode ) );
	scrCompileGlob_breakAllowed    = 0;
	scrCompileGlob_breakAllowedDev = 0;
	scrCompileGlob_contAllowed     = 0;
	scrCompileGlob_contAllowedDev  = 0;
	ConnectContinueStatements();

	EmitExpression( SVAL_ARG( conditionNode ) );
	EmitOpcode( OP_JumpOnTrueBack, -1, LOCALDEPTH_NONE );
	AddOpcodePos( loopSourcePos.sourcePosValue );
	AddOpcodePos( conditionSourcePos.sourcePosValue );
	jumpPos = (char *)TempMalloc( 0 );
	EmitInteger( (int)( loopStart - jumpPos ) );

	ConnectBreakStatements();
	scrCompileGlob_breakAllowed    = breakAllowed;
	scrCompileGlob_breakAllowedDev = breakAllowedDev;
	scrCompileGlob_breakList       = (int)breakList;
	scrCompileGlob_contAllowed     = contAllowed;
	scrCompileGlob_contAllowedDev  = contAllowedDev;
	scrCompileGlob_contList        = (int)contList;
}

static void EmitForStatement( sval_t initNode, sval_t conditionNode,
							  sval_t incrementNode, sval_t bodyNode,
							  unsigned int conditionSourcePos,
							  unsigned int loopSourcePos ) {
	unsigned char           breakAllowed;
	unsigned char           breakAllowedDev;
	scrCodeOffsetPatch_t   *breakList;
	unsigned char           contAllowed;
	unsigned char           contAllowedDev;
	scrCodeOffsetPatch_t   *contList;
	char                   *loopStart;
	char                   *falsePatch;
	char                   *jumpPos;
	char                   *here;

	breakAllowed    = scrCompileGlob_breakAllowed;
	breakAllowedDev = scrCompileGlob_breakAllowedDev;
	breakList       = (scrCodeOffsetPatch_t *)scrCompileGlob_breakList;
	scrCompileGlob_breakAllowed    = 0;
	scrCompileGlob_breakAllowedDev = 0;
	contAllowed     = scrCompileGlob_contAllowed;
	contAllowedDev  = scrCompileGlob_contAllowedDev;
	contList        = (scrCodeOffsetPatch_t *)scrCompileGlob_contList;
	scrCompileGlob_contAllowed     = 0;
	scrCompileGlob_contAllowedDev  = 0;

	EmitStatement( SVAL_CELL( initNode ) );
	EmitNOP();
	loopStart = (char *)TempMalloc( 0 );

	if ( SVAL_NODE( conditionNode )[0] == SVAL_FOR_CONDITION ) {
		EmitExpression( SVAL_CELL( SVAL_NODE( conditionNode )[1] ) );
		EmitOpcode( OP_JumpOnFalse, -1, LOCALDEPTH_NONE );
		AddOpcodePos( conditionSourcePos );
		EmitInteger( 0 );
		falsePatch = (char *)scrCompileGlob_codePos;
	} else {
		falsePatch = NULL;
	}

	scrCompileGlob_breakAllowed    = 1;
	scrCompileGlob_breakAllowedDev = scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN;
	scrCompileGlob_breakList       = 0;
	scrCompileGlob_contAllowed     = 1;
	scrCompileGlob_contAllowedDev  = scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN;
	scrCompileGlob_contList        = 0;
	EmitStatement( SVAL_CELL( bodyNode ) );
	scrCompileGlob_breakAllowed    = 0;
	scrCompileGlob_breakAllowedDev = 0;
	scrCompileGlob_contAllowed     = 0;
	scrCompileGlob_contAllowedDev  = 0;
	ConnectContinueStatements();
	EmitStatement( SVAL_CELL( incrementNode ) );

	EmitOpcode( OP_JumpBack, 0, LOCALDEPTH_NONE );
	AddOpcodePos( loopSourcePos );
	jumpPos = (char *)TempMalloc( 0 );
	EmitInteger( (int)( loopStart - jumpPos ) );

	if ( falsePatch ) {
		here = (char *)TempMalloc( 0 );
		*(int *)falsePatch = (int)( here - falsePatch ) - 4;
	}

	ConnectBreakStatements();
	scrCompileGlob_breakAllowed    = breakAllowed;
	scrCompileGlob_breakAllowedDev = breakAllowedDev;
	scrCompileGlob_breakList       = (int)breakList;
	scrCompileGlob_contAllowed     = contAllowed;
	scrCompileGlob_contAllowedDev  = contAllowedDev;
	scrCompileGlob_contList        = (int)contList;
}

static void EmitIncStatement( sval_u refNode, sval_u sourcePos ) {
	EmitVariableExpressionRef( SVAL_ARG( refNode ), qfalse );
	EmitOpcode( OP_Inc, 1, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitSetVariableField( SVAL_POSARG( sourcePos ) );
}

static void EmitDecStatement( sval_u refNode, sval_u sourcePos ) {
	EmitVariableExpressionRef( SVAL_ARG( refNode ), qfalse );
	EmitOpcode( OP_Dec, 1, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitSetVariableField( SVAL_POSARG( sourcePos ) );
}

static void EmitFormalParameterListRefInternal( sval_cell_t *item ) {
	for ( item = item->next; item; item = item->next ) {
		EmitSafeSetVariableField( SVAL_U( SVAL_ENTRY( item->value )->node ),
								  SVAL_U( SVAL_ENTRY( item->value )->sourcePos ) );
	}
}

static void EmitFormalWaittillParameterListRefInternal( sval_cell_t *item ) {
	for ( item = item->next; item; item = item->next ) {
		EmitSafeSetWaittillVariableField(
			SVAL_U( SVAL_ENTRY( item->value )->node ),
			SVAL_U( SVAL_ENTRY( item->value )->sourcePos ) );
	}
}

static void EmitWaittillStatement( sval_u objectNode, sval_u listNode,
								   sval_u objectSourcePos,
								   sval_u opcodeSourcePos ) {
	sval_cell_t    *eventItem;

	if ( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( opcodeSourcePos.sourcePosValue,
					  "waittill not allowed in developer script" );
	}

	eventItem = SVAL_LIST( listNode.value )->first->next;
	EmitExpression( SVAL_CELL( SVAL_ENTRY( eventItem->value )->node ) );
	EmitPrimitiveExpression( SVAL_ARG( objectNode ) );
	EmitOpcode( OP_WaitTill, -2, LOCALDEPTH_NONE );
	AddOpcodePos( opcodeSourcePos.sourcePosValue );
	AddOpcodePos( SVAL_ENTRY( eventItem->value )->sourcePos );
	AddOpcodePos( objectSourcePos.sourcePosValue );
	EmitFormalWaittillParameterListRefInternal( eventItem );
	EmitOpcode( OP_EndWaittill, 0, LOCALDEPTH_NONE );
}

static void EmitWaittillmatchStatement( sval_u objectNode, sval_u listNode,
										sval_u objectSourcePos,
										sval_u opcodeSourcePos ) {
	sval_cell_t    *eventItem;
	sval_cell_t    *item;
	int             matchCount;

	if ( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( opcodeSourcePos.sourcePosValue, "waittillmatch not allowed in developer script" );
	}

	matchCount = 0;
	item = SVAL_LIST( listNode.value )->first->next;
	for ( ;; ) {
		item = item->next;
		if ( !item ) {
			break;
		}
		EmitExpression( SVAL_CELL( SVAL_ENTRY( item->value )->node ) );
		matchCount++;
	}

	eventItem = SVAL_LIST( listNode.value )->first->next;
	EmitExpression( SVAL_CELL( SVAL_ENTRY( eventItem->value )->node ) );
	EmitPrimitiveExpression( SVAL_ARG( objectNode ) );
	EmitOpcode( OP_WaitTillMatch, -2 - matchCount, LOCALDEPTH_NONE );
	AddOpcodePos( opcodeSourcePos.sourcePosValue );
	AddOpcodePos( SVAL_ENTRY( eventItem->value )->sourcePos );
	AddOpcodePos( objectSourcePos.sourcePosValue );

	for ( ;; ) {
		eventItem = eventItem->next;
		if ( !eventItem ) {
			break;
		}
		AddOpcodePos( SVAL_ENTRY( eventItem->value )->sourcePos );
	}

	EmitByte( (unsigned char)matchCount );
	EmitOpcode( OP_EndWaittill, 0, LOCALDEPTH_NONE );
}

static void EmitNotifyStatement( sval_u objectNode, sval_u list,
								 sval_u objectSourcePos, sval_u opcodeSourcePos ) {
	sval_cell_t    *item;
	sval_cell_t    *lastItem;
	int             argCount;

	EmitOpcode( OP_VoidCodepos, 1, LOCALDEPTH_NONE );

	argCount = 0;
	lastItem = NULL;
	for ( item = SVAL_LIST( list.value )->first; item; item = item->next ) {
		lastItem = item;
		EmitExpression( SVAL_CELL( SVAL_ENTRY( item->value )->node ) );
		argCount++;
	}

	EmitPrimitiveExpression( SVAL_ARG( objectNode ) );
	EmitOpcode( OP_Notify, -argCount - 2, LOCALDEPTH_NONE );
	AddOpcodePos( opcodeSourcePos.sourcePosValue );
	AddOpcodePos( SVAL_ENTRY( lastItem->value )->sourcePos );
	AddOpcodePos( objectSourcePos.sourcePosValue );
}

static void EmitEndOnStatement( sval_u objectNode, sval_u eventNode,
								sval_u objectSourcePos, sval_u opcodeSourcePos ) {
	EmitExpression( SVAL_ARG( eventNode ) );
	EmitPrimitiveExpression( SVAL_ARG( objectNode ) );
	EmitOpcode( OP_EndOn, -2, LOCALDEPTH_NONE );
	AddOpcodePos( opcodeSourcePos.sourcePosValue );
	AddOpcodePos( objectSourcePos.sourcePosValue );
}

static int __cdecl CompareCaseInfo( const void *a, const void *b ) {
	const scrCaseTableEntry_t  *left  = (const scrCaseTableEntry_t *)a;
	const scrCaseTableEntry_t  *right = (const scrCaseTableEntry_t *)b;

	if ( left->value > right->value ) {
		return -1;
	}
	return left->value < right->value;
}

static void EmitCaseStatementInfo( unsigned int value, unsigned int sourcePos ) {
	scrCaseRecord_t    *record;

	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_DISCARD ) {
		return;
	}

	record = (scrCaseRecord_t *)
		Hunk_AllocateTempMemoryHighInternal( (int)sizeof( scrCaseRecord_t ) );
	record->value   = value;
	record->codePos = (unsigned int)TempMalloc( 0 );
	if ( scrCompileGlob_codegenMode == SCR_CODEGEN_RELOCATE ) {
		record->codePos += ( (int)scrCompilePub_developerBufPos - scrCompileGlob_codeRelocStart );
	}
	record->sourcePos = sourcePos;
	record->next      = (scrCaseRecord_t *)scrCompileGlob_caseList;
	scrCompileGlob_caseList = (int)record;
}

static void EmitCaseStatement( sval_u valueNode, sval_u sourcePos ) {
	sval_t         *n = SVAL_NODE( valueNode.value );
	unsigned int    caseValue;
	int             integerValue;
	unsigned short stringValue;

	switch ( n[0] ) {
	case SVAL_INTEGER_LITERAL:
		caseValue = (unsigned int)n[1];
		integerValue = (int)caseValue;
		if ( (unsigned int)( integerValue + SCR_CASE_TEST_BIAS ) > SCR_CASE_TEST_MAX ) {
			CompileError( sourcePos.sourcePosValue,
						  va( "case index %d out of range", integerValue ) );
			return;
		}
		caseValue = ( caseValue + SCR_CASE_ENCODE_BIAS )
				  & SCR_CASE_ENCODE_MASK;
		break;
	case SVAL_STRING:
		stringValue = (unsigned short)n[1];
		caseValue = stringValue;
		CompileTransferRefToString( stringValue, SCR_STRING_USAGE_CASE );
		break;
	default:
		CompileError( sourcePos.sourcePosValue, "case expression must be an int or string" );
		EmitPrimitiveExpression( SVAL_ARG( valueNode ) );
		return;
	}

	if ( !scrCompileGlob_caseAllowed ) {
		CompileError( sourcePos.sourcePosValue, "illegal case statement" );
		return;
	}
	if ( !scrCompileGlob_caseAllowedDev
		 && scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( sourcePos.sourcePosValue,
					  "cannot use /# ... #/ comments directly around a case statement" );
		return;
	}

	EmitCaseStatementInfo( caseValue, sourcePos.sourcePosValue );
}

static void EmitDefaultStatement( sval_u sourcePos ) {
	if ( !scrCompileGlob_caseAllowed ) {
		CompileError( sourcePos.sourcePosValue, "illegal default statement" );
		return;
	}
	EmitCaseStatementInfo( 0, sourcePos.sourcePosValue );
}

extern void         qsort_m( void *base, unsigned int count, unsigned int width,
							 int ( __cdecl *compare )( const void *, const void * ) );

static void EmitSwitchStatement( sval_u valueNode, sval_u bodyNode, sval_u sourcePos ) {
	unsigned char           caseAllowed;
	unsigned char           caseAllowedDev;
	scrCaseRecord_t        *caseList;
	unsigned char           breakAllowed;
	unsigned char           breakAllowedDev;
	scrCodeOffsetPatch_t   *breakList;
	char                   *tablePatch;
	scrCaseTableEntry_t    *table;
	scrCaseRecord_t        *record;
	int                     caseCount;
	int                     index;

	caseAllowed    = scrCompileGlob_caseAllowed;
	caseAllowedDev = scrCompileGlob_caseAllowedDev;
	caseList       = (scrCaseRecord_t *)scrCompileGlob_caseList;
	scrCompileGlob_caseAllowed     = 0;
	scrCompileGlob_caseAllowedDev  = 0;
	breakAllowed    = scrCompileGlob_breakAllowed;
	breakAllowedDev = scrCompileGlob_breakAllowedDev;
	breakList       = (scrCodeOffsetPatch_t *)scrCompileGlob_breakList;
	scrCompileGlob_breakAllowed    = 0;
	scrCompileGlob_breakAllowedDev = 0;

	EmitExpression( SVAL_ARG( valueNode ) );
	EmitOpcode( OP_Switch, -1, LOCALDEPTH_NONE );
	EmitInteger( 0 );
	tablePatch = (char *)scrCompileGlob_codePos;

	scrCompileGlob_caseAllowed     = 1;
	scrCompileGlob_caseAllowedDev  =
		(unsigned char)( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN );
	scrCompileGlob_caseList        = 0;
	scrCompileGlob_breakAllowed    = 1;
	scrCompileGlob_breakAllowedDev = scrCompileGlob_caseAllowedDev;
	scrCompileGlob_breakList       = 0;

	EmitStatement( SVAL_ARG( bodyNode ) );

	scrCompileGlob_caseAllowed     = 0;
	scrCompileGlob_caseAllowedDev  = 0;
	scrCompileGlob_breakAllowed    = 0;
	scrCompileGlob_breakAllowedDev = 0;

	EmitOpcode( OP_EndSwitch, 0, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
	EmitShort( 0 );

	table = (scrCaseTableEntry_t *)TempMalloc( 0 );
	*(int *)tablePatch = (int)( (char *)table - tablePatch );

	caseCount = 0;
	for ( record = (scrCaseRecord_t *)scrCompileGlob_caseList;
		  record; record = record->next ) {
		EmitInteger( (int)record->value );
		EmitInteger( (int)record->codePos );
		caseCount++;
	}

	*(unsigned short *)( (char *)table - 2 ) = (unsigned short)caseCount;
	qsort_m( table, (unsigned int)caseCount, sizeof( scrCaseTableEntry_t ), CompareCaseInfo );

	for ( index = 1; index < caseCount; index++, table++ ) {
		if ( table[0].value != table[1].value ) {
			continue;
		}
		for ( record = (scrCaseRecord_t *)scrCompileGlob_caseList;
			  record; record = record->next ) {
			if ( record->value == table[0].value ) {
				CompileError( record->sourcePos, "duplicate case expression" );
			}
		}
	}

	ConnectBreakStatements();

	scrCompileGlob_caseAllowed     = caseAllowed;
	scrCompileGlob_caseAllowedDev  = caseAllowedDev;
	scrCompileGlob_caseList        = (int)caseList;
	scrCompileGlob_breakAllowed    = breakAllowed;
	scrCompileGlob_breakAllowedDev = breakAllowedDev;
	scrCompileGlob_breakList       = (int)breakList;
}

static void EmitBreakStatement( sval_u sourcePos ) {
	scrCodeOffsetPatch_t   *patch;

	if ( !scrCompileGlob_breakAllowed ) {
		CompileError( sourcePos.sourcePosValue, "illegal break statement" );
		return;
	}
	if ( !scrCompileGlob_breakAllowedDev
		 && scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( sourcePos.sourcePosValue,
					  "cannot use /# ... #/ comments directly around a break statement" );
		return;
	}

	EmitOpcode( OP_Jump, 0, LOCALDEPTH_NONE );
	EmitInteger( 0 );

	patch = (scrCodeOffsetPatch_t *)
		Hunk_AllocateTempMemoryHighInternal( (int)sizeof( scrCodeOffsetPatch_t ) );
	patch->codePos = (char *)scrCompileGlob_codePos;
	patch->next    = (scrCodeOffsetPatch_t *)scrCompileGlob_breakList;
	scrCompileGlob_breakList = (int)patch;
}

static void EmitContinueStatement( sval_u sourcePos ) {
	scrCodeOffsetPatch_t   *patch;

	if ( !scrCompileGlob_contAllowed ) {
		CompileError( sourcePos.sourcePosValue, "illegal continue statement" );
		return;
	}
	if ( !scrCompileGlob_contAllowedDev
		 && scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( sourcePos.sourcePosValue,
					  "cannot use /# ... #/ comments directly around a continue statement" );
		return;
	}

	EmitOpcode( OP_Jump, 0, LOCALDEPTH_NONE );
	EmitInteger( 0 );

	patch = (scrCodeOffsetPatch_t *)
		Hunk_AllocateTempMemoryHighInternal( (int)sizeof( scrCodeOffsetPatch_t ) );
	patch->codePos = (char *)scrCompileGlob_codePos;
	patch->next    = (scrCodeOffsetPatch_t *)scrCompileGlob_contList;
	scrCompileGlob_contList = (int)patch;
}

static void EmitStatement( sval_arg_t node ) {
	sval_t *n = SVAL_NODE( SVAL_VAL( node ) );

	switch ( n[0] ) {
	case SVAL_ASSIGNMENT_STATEMENT:
		EmitAssignmentStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	case SVAL_CALL_STATEMENT:
		EmitExpressionStatement( SVAL_U( n[1] ) );
		break;
	case SVAL_RETURN_VALUE_STATEMENT:
		EmitReturnStatement( SVAL_U( n[1] ) );
		break;
	case SVAL_RETURN_STATEMENT:
		EmitEndStatement();
		break;
	case SVAL_WAIT_STATEMENT:
		EmitWaitStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	case SVAL_IF_STATEMENT:
		EmitIfStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	case SVAL_IF_ELSE_STATEMENT:
		EmitIfElseStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_WHILE_STATEMENT:
		EmitWhileStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_DO_WHILE_STATEMENT:
		EmitDoWhileStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_FOR_STATEMENT:
		EmitForStatement( n[1], n[2], n[3], n[4], n[5], n[6] );
		break;
	case SVAL_INC_STATEMENT:
		EmitIncStatement( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_DEC_STATEMENT:
		EmitDecStatement( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_REF_ASSIGNMENT_STATEMENT:
		EmitBinaryEqualsOperatorExpression( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ),
												SVAL_U( n[4] ) );
		break;
	case SVAL_STATEMENT_BLOCK:
		EmitStatementList( SVAL_U( n[1] ) );
		break;
	case SVAL_DEVELOPER_BLOCK:
		EmitDeveloperStatementList( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_WAITTILL_STATEMENT:
		EmitWaittillStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_WAITTILLMATCH_STATEMENT:
		EmitWaittillmatchStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_NOTIFY_STATEMENT:
		EmitNotifyStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_ENDON_STATEMENT:
		EmitEndOnStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ), SVAL_U( n[4] ) );
		break;
	case SVAL_SWITCH_STATEMENT:
		EmitSwitchStatement( SVAL_U( n[1] ), SVAL_U( n[2] ), SVAL_U( n[3] ) );
		break;
	case SVAL_CASE_STATEMENT:
		EmitCaseStatement( SVAL_U( n[1] ), SVAL_U( n[2] ) );
		break;
	case SVAL_DEFAULT_STATEMENT:
		EmitDefaultStatement( SVAL_U( n[1] ) );
		break;
	case SVAL_BREAK_STATEMENT:
		EmitBreakStatement( SVAL_U( n[1] ) );
		break;
	case SVAL_CONTINUE_STATEMENT:
		EmitContinueStatement( SVAL_U( n[1] ) );
		break;
	default:
		break;
	}
}

static void EmitStatementList( sval_u block ) {
	sval_cell_t    *item;

	for ( item = SVAL_BLOCKLIST( block.value )->head; item; item = item->next ) {
		EmitStatement( SVAL_CELL( item->value ) );
	}
}

static void Scr_TransferToDeveloperBuffer( void ) {
	char   *tempEnd;
	int     byteCount;
	int     usedBytes;

	tempEnd   = (char *)TempMalloc( 0 );
	byteCount = (int)( tempEnd - (char *)scrCompileGlob_codeRelocStart );
	usedBytes = scrCompilePub_developerBufPos - (char *)scrCompileGlob_devOpBuffer;

	if ( usedBytes + byteCount > SCR_DEV_OP_BUF_SIZE ) {
		Com_Error( ERR_DROP,
				   "max developer script size exceeded - increase DEV_OP_BUF_SIZE" );
	}

	Com_Memcpy( (void *)scrCompilePub_developerBufPos,
				(const void *)scrCompileGlob_codeRelocStart, (size_t)byteCount );
	scrCompilePub_developerBufPos += byteCount;
}

static void Scr_TransferStatementListToDeveloperBuffer( void ) {
	int         savedChecksum;
	int         codeOffset;
	int         oldCapacity;
	int         newCapacity;
	char      **newTable;

	savedChecksum = scrCompilePub_checksum;
	EmitOpcode( OP_DevBlockDeferred, 0, LOCALDEPTH_NONE );
	codeOffset = scrCompileGlob_codeRelocStart - scrVarPub_programBuffer;
	scrCompilePub_checksum = savedChecksum;

	if ( codeOffset >= scrCompileGlob_devPatchMax ) {
		newCapacity = scrCompileGlob_devPatchMax * 2;
		if ( newCapacity <= codeOffset ) {
			newCapacity = codeOffset * 2;
		}

		newTable = (char **)Z_MallocInternal( newCapacity * (int)sizeof( char * ) );
		oldCapacity = scrCompileGlob_devPatchMax;
		Com_Memcpy( newTable, (const void *)scrCompileGlob_devPatchTable,
					(size_t)oldCapacity * sizeof( char * ) );
		Com_Memset( &newTable[scrCompileGlob_devPatchMax], 0,
					(size_t)( newCapacity - scrCompileGlob_devPatchMax ) * sizeof( char * ) );

		scrCompileGlob_devPatchMax = newCapacity;
		free( (void *)scrCompileGlob_devPatchTable );
		scrCompileGlob_devPatchTable = (void *)newTable;
	}

	( (char **)scrCompileGlob_devPatchTable )[codeOffset] =
		(char *)scrCompilePub_developerBufPos;

	Scr_TransferToDeveloperBuffer();
	TempMemorySetPos( (void *)scrCompileGlob_codeRelocStart );
}

static void EmitDeveloperStatementList( sval_u block, sval_u sourcePos ) {
	int     savedChecksum;
	void   *tempMark;

	if ( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( sourcePos.sourcePosValue, "cannot recurse /#" );
	}

	savedChecksum = scrCompilePub_checksum;

	if ( !scrCompilePub_developerScript ) {
		tempMark = TempMalloc( 0 );
		scrCompileGlob_codegenMode = SCR_CODEGEN_DISCARD;
		EmitStatementList( block );
		TempMemorySetPos( tempMark );
	} else {
		if ( !scrCompileGlob_bDeferredCheck ) {
			EmitOpcode( OP_DevBlockBegin, 0, LOCALDEPTH_NONE );
			scrCompileGlob_codeRelocStart = scrCompileGlob_codePos;
		}
		scrCompileGlob_codegenMode = SCR_CODEGEN_RELOCATE;
		EmitStatementList( block );
		scrCompileGlob_bDeferredCheck = 1;
	}

	scrCompileGlob_codegenMode = SCR_CODEGEN_INTERN;
	scrCompilePub_checksum = savedChecksum;
}

void Scr_InitDeveloperOpcodes__Fv( void ) {
	if ( !scrCompilePub_developerScript ) {
		return;
	}

	scrCompileGlob_devOpBuffer   = Z_MallocInternal( SCR_DEV_OP_BUF_SIZE );
	scrCompileGlob_devPatchMax   = SCR_DEV_PATCH_CAPACITY;
	scrCompileGlob_devPatchTable =
		Z_MallocInternal( SCR_DEV_PATCH_CAPACITY * (int)sizeof( char * ) );
	Com_Memset( (void *)scrCompileGlob_devPatchTable, 0,
				SCR_DEV_PATCH_CAPACITY * sizeof( char * ) );

	scrCompilePub_developerBufPos = (char *)scrCompileGlob_devOpBuffer;
	Com_Memset( scrVmGlob_devCallStack, 0, sizeof( scrVmGlob_devCallStack ) );
	scrCompileGlob_stringFixups   = 0;
}

void Scr_InsertDeveloperOpcodes__Fv( void ) {
	int                 codeOffset;
	char               *patch;
	scrStringFixup_t   *fixup;
	scrStringFixup_t   *next;
	unsigned short      string;

	if ( !scrCompilePub_developerScript ) {
		return;
	}

	for ( codeOffset = 0; codeOffset < scrCompileGlob_devPatchMax; codeOffset++ ) {
		patch = ( (char **)scrCompileGlob_devPatchTable )[codeOffset];
		if ( patch ) {
			*patch = ( (char *)scrVarPub_programBuffer )[codeOffset];
			( (char *)scrVarPub_programBuffer )[codeOffset] = (char)OP_DevBlockBegin;
		}
	}

	while ( scrCompileGlob_stringFixups ) {
		fixup = (scrStringFixup_t *)scrCompileGlob_stringFixups;
		if ( *fixup->codePos ) {
			*fixup->codePos = SL_TransferToCanonicalString( *fixup->codePos );
		}
		next = fixup->next;
		free( fixup );
		scrCompileGlob_stringFixups = (void *)next;
	}
}

void Scr_ShutdownDeveloperOpcodes__Fv( void ) {
	if ( !scrCompilePub_developerScript ) {
		return;
	}

	if ( scrCompileGlob_devOpBuffer ) {
		free( (void *)scrCompileGlob_devOpBuffer );
		scrCompileGlob_devOpBuffer = 0;
	}
	if ( scrCompileGlob_devPatchTable ) {
		free( (void *)scrCompileGlob_devPatchTable );
		scrCompileGlob_devPatchTable = 0;
	}
}

static void EmitFormalParameterListRef( sval_u exprlist, sval_u sourcePos ) {
	EmitFormalParameterListRefInternal( SVAL_LIST( exprlist.value )->first );
	EmitOpcode( OP_CheckClearParams, 0, LOCALDEPTH_NONE );
	AddOpcodePos( sourcePos.sourcePosValue );
}

static void SpecifyThread( sval_u node ) {
	sval_t         *n = SVAL_NODE( node.value );

	switch ( n[0] ) {
	case SVAL_FUNCTION_DEFINITION:
		SpecifyThreadPosition( GetObject( GetVariable( scrCompileGlob_currentFuncRoot, (unsigned short)n[1] ) ), n[4] );
		break;
	case SVAL_DEVELOPER_FUNCTION_DEF:
		SpecifyDeveloperThreadPosition( GetObject( GetVariable( scrCompileGlob_currentFuncRoot, (unsigned short)n[1] ) ), n[4] );
		break;
	}
}

static void EmitThreadInternal( sval_u node, sval_u sourcePos ) {
	sval_t *n = SVAL_NODE( node.value );

	AddOpcodePos( sourcePos.sourcePosValue );

	scrCompileGlob_cumulOffset   = 0;
	scrCompileGlob_maxOffset     = 0;
	scrCompileGlob_maxCallOffset = 0;

	CompileTransferRefToString( (unsigned short)n[1], SCR_STRING_USAGE_FUNCTION );
	EmitFormalParameterListRef( SVAL_U( n[2] ), sourcePos );
	EmitStatementList( SVAL_U( n[3] ) );
	EmitOpcode( OP_End, 0, LOCALDEPTH_NONE );

	if ( scrCompileGlob_maxOffset
	   + SCR_LOCAL_SLOT_WIDTH * scrCompileGlob_maxCallOffset
	   >= SCR_OPERAND_STACK_LIMIT ) {
		CompileError( sourcePos.sourcePosValue, "function exceeds operand stack size" );
	}
}

static void EmitNormalThread( sval_t node, unsigned int sourcePos ) {
	sval_t         *n = SVAL_NODE( node );
	unsigned short  functionObject;

	functionObject = FindObject( FindVariable(
		scrCompileGlob_currentFuncRoot, (unsigned short)n[1] ) );
	SetThreadPosition( functionObject );
	EmitThreadInternal( SVAL_U( node ), SVAL_U( sourcePos ) );
}

static void EmitDeveloperThread( sval_u node, sval_u sourcePos ) {
	sval_t         *n = SVAL_NODE( node.value );
	int             savedChecksum;
	unsigned short  functionObject;

	if ( scrCompileGlob_codegenMode != SCR_CODEGEN_INTERN ) {
		CompileError( sourcePos.sourcePosValue, "cannot recurse /#" );
	}

	scrCompileGlob_codeRelocStart = (int)TempMalloc( 0 );
	savedChecksum = scrCompilePub_checksum;

	if ( !scrCompilePub_developerScript ) {
		scrCompileGlob_codegenMode = SCR_CODEGEN_DISCARD;
		EmitThreadInternal( node, sourcePos );
	} else {
		scrCompileGlob_codegenMode = SCR_CODEGEN_RELOCATE;
		functionObject = FindObject( FindVariable(
			scrCompileGlob_currentFuncRoot, (unsigned short)n[1] ) );
		SetDeveloperThreadPosition( functionObject, SVAL_U( n[4] ) );
		EmitThreadInternal( node, sourcePos );
		Scr_TransferToDeveloperBuffer();
	}

	scrCompileGlob_codegenMode = SCR_CODEGEN_INTERN;
	TempMemorySetPos( (void *)scrCompileGlob_codeRelocStart );
	scrCompilePub_checksum = savedChecksum;
}

static void EmitThread( sval_u node, sval_u sourcePos ) {
	sval_t         *n = SVAL_NODE( node.value );

	switch ( n[0] ) {
	case SVAL_FUNCTION_DEFINITION:
		EmitNormalThread( node.value, sourcePos.sourcePosValue );
		break;
	case SVAL_DEVELOPER_FUNCTION_DEF:
		EmitDeveloperThread( node, sourcePos );
		break;
	case SVAL_USING_ANIMTREE:
		Scr_UsingTree( SL_ConvertToString( (unsigned short)n[1] ), n[2] );
		CompileRemoveRefToString( (unsigned short)n[1] );
		break;
	}
}

static void EmitThreadList( sval_u block ) {
	sval_cell_t    *item;

	for ( item = SVAL_BLOCKLIST( block.value )->head; item; item = item->next ) {
		SpecifyThread( SVAL_U( SVAL_ENTRY( item->value )->node ) );
	}
	for ( item = SVAL_BLOCKLIST( block.value )->head; item; item = item->next ) {
		EmitThread( SVAL_U( SVAL_ENTRY( item->value )->node ),
					SVAL_U( SVAL_ENTRY( item->value )->sourcePos ) );
	}
}

void ScriptCompile( sval_t parseTree, unsigned short currentFunctionRoot ) {
	scrScriptLoad_t    *pendingLoads;
	int                 pendingCount;
	int                 index;
	const char         *filename;

	scrCompileGlob_currentFuncRoot = currentFunctionRoot;

	scrCompileGlob_codePos        = (int)TempMalloc( 0 );
	scrCompileGlob_bOwnsStrings   = 0;
	scrCompileGlob_animTreeValue  = 0;
	scrCompileGlob_codegenMode    = SCR_CODEGEN_INTERN;
	scrCompileGlob_bDeferredCheck = 0;

	pendingCount = scrCompilePub_scriptCount;
	pendingLoads = pendingCount
		? (scrScriptLoad_t *)_alloca( pendingCount * sizeof( scrScriptLoad_t ) )
		: NULL;
	scrCompileGlob_loadCursor = (int)pendingLoads;

	EmitOpcode( OP_End, 0, LOCALDEPTH_NONE );
	EmitThreadList( SVAL_U( SVAL_NODE( parseTree )[1] ) );

	scrCompilePub_programLen =
		(int)( (char *)TempMalloc( 0 ) - (char *)scrVarPub_programBuffer );

	AdjustFunctionAddresses();

	Hunk_CommitTempMemory();
	Hunk_ClearTempMemoryHigh();

	pendingCount = scrCompilePub_scriptCount;
	for ( index = 0; index < pendingCount; index++ ) {
		filename = SL_ConvertToString( pendingLoads[index].filename );
		if ( !Scr_LoadScript( filename ) ) {
			CompileError( pendingLoads[index].sourcePos,
						  "Could not find script '%s'",
						  SL_ConvertToString( pendingLoads[index].filename ) );
		}
		SL_RemoveRefToString( pendingLoads[index].filename );
	}
}

#ifdef __cplusplus
}
#endif
