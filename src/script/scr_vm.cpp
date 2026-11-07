#ifdef __cplusplus
extern "C" {
#endif

#include "../qcommon/qcommon.h"

#ifdef __cplusplus
class ScriptErrorClass { };
#define SCR_RAISES              throw ( ScriptErrorClass )
#endif

#include "scr_local.h"

#include <setjmp.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include <math.h>

#define SCR_VM_STACK_COUNT      2048
#define SCR_VM_MAX_CALL_DEPTH   32

#define SCR_TIME_MASK           0x00FFFFFFu
#define SCR_MAX_WAIT_SECONDS    16777
#define SCR_WAIT_SCALE          1000.0f
#define SCR_SHIFT_MASK          0x1F
#define SCR_FLOAT_EQ_EPSILON    0.000001f

#define SCR_STRING_MT_TYPE      14
#define SCR_VECTOR_ALLOC_SIZE   ( 2 + 3 * 4 )
#define SCR_STRING_MT_TYPE_ADD  6

#define SCR_NAME_NOTIFY_LIST    0x20000u
#define SCR_NAME_STACK          0x20001u

#define SCR_STACK_ENTRY_SIZE    5
#define SCR_STACK_HEADER_SIZE   12
#define SCR_STACK_BUFFER_SIZE( n )  ( SCR_STACK_ENTRY_SIZE * (n) + SCR_STACK_HEADER_SIZE )
#define SCR_STACK_MT_TYPE           1

typedef struct VariableStackBuffer_s {
	unsigned int    time;
	const char     *codePos;
	unsigned short  valueCount;
	unsigned short  thread;
	unsigned char   values[1];
} VariableStackBuffer;

VariableValue           scrVmPub_stack[SCR_VM_STACK_COUNT];
VariableValue          *scrVmPub_top;
VariableValue          *scrVmPub_maxstack;

int                     scrVmPub_outparamcount;
int                     scrVmPub_inparamcount;

#define scrVmGlob_funcCount         scrVmGlob_funcCount
#define scrVmPub_terminal_error     scrVmPub_terminal_error

const char             *scrVarPub_error_message;
const char             *scrVmGlob_dialog_error_message;

int                     scrVmGlob_leftType;
int                     scrVmGlob_rightType;

int                     scrVmGlob_loopTick;
signed __int32 scrVmGlob_funcCount;
unsigned char scrVmPub_terminal_error;

const char             *scrVmGlob_callStack[SCR_VM_MAX_CALL_DEPTH];
const char             *scrVmGlob_devCallStack[SCR_VM_MAX_CALL_DEPTH];
unsigned char           scrVmGlob_devOpcode[SCR_VM_MAX_CALL_DEPTH];

#define scrVmGlob_callStack     scrVmGlob_callStack
#define scrVmGlob_devCallStack  scrVmGlob_devCallStack
#define scrVmGlob_devOpcode     scrVmGlob_devOpcode

unsigned short          scrVarPub_pauseArrayId;
unsigned short scrVarPub_levelId;
ScriptArrayRootStorage scrVarPub_gameId;
unsigned short scrVarPub_animId;
unsigned short scr_timeArrayId;

unsigned int            scrVarPub_time;

#define SCR_PROGRAM_BASE        ( (const char *)scrVarPub_programBuffer )
#define SCR_DEV_PATCH_TABLE     ( (unsigned char **)scrCompileGlob_devPatchTable )
#define SCR_DEVELOPER           scrVarPub_developer

#define SCR_SET_ENTITY_FIELD    scrImport_SetObjectField
#define SCR_GET_ENTITY_FIELD    scrImport_GetObjectField
/* the import table declares these unprototyped; spell the call type out for C++ */
#define SCR_OBJECT_FIELD_FN( fn )  ( (int (*)( unsigned int, int, int ))(fn) )

extern int              scr_loading;
extern int              scrVarPub_error_index;

#if __GNUC__ == 2
static __inline int Scr_ReadTsc( void ) {
	int lo;

	__asm__ ( "rdtsc" : "=a" ( lo ) : "d" ( lo ) );
	return lo;
}
#else
#define Scr_ReadTsc()   ( (int)__builtin_ia32_rdtsc() )
#endif

extern int  Scr_GetAnims( int slot );
extern float *AllocVector__FPCf( const float *v );

extern void RuntimeError( const char *codePos, int offset, const char *message,
                          const char *dialogMessage );
extern void Scr_PrintPrevCodePos( const char *codePos, int offset );
extern qboolean Scr_IsInOpcodeMemory( const char *pos );
extern void Scr_DumpScriptVariables( void );
extern void Scr_SetObjectField( int classnum, int entnum, int offset );
extern void Scr_GetObjectField( int classnum, int entnum, int offset );
extern unsigned short   Scr_EvalArrayIndex_m( unsigned short id, VariableValue *index );
extern unsigned short   EvalArrayRef( unsigned short id, VariableValue *index );
extern void             ClearArray( unsigned short id, VariableValue *index );
extern void             GetEmptyArray( VariableValue *value );

void                    VM_ArchiveStack( int count, const char *codePos, unsigned short thread,
										 unsigned short currentObject, VariableValue *stackBase,
										 unsigned int time );
unsigned short          VM_ConcatenateStrings( VariableValue *values );
void                    VM_Notify( unsigned short objectId, unsigned short name, VariableValue *params );

static unsigned short   VM_Execute( VariableValue *stackTop, const char *codePos,
									unsigned short thread, unsigned short currentObject,
									VariableValue *stackBase );

#ifdef __cplusplus
ScriptErrorClass        g_script_error;

#define SCR_ERROR_CAUGHT()      ( scrVmGlob_funcCount )
#define SCR_THROW_ERROR()       throw g_script_error
#define VM_TRY                  try
#define VM_CATCH                catch ( ScriptErrorClass ) { }
#define VM_ERROR_FRAME_DECL
#define VM_ERROR_FRAME_PUSH()
#define VM_ERROR_FRAME_POP()
#else
/* plain C build: VM_Execute's setjmp frame stands in for the catch */
static jmp_buf         *scrVmErrorFrame;

#define SCR_ERROR_CAUGHT()      ( scrVmErrorFrame != NULL && scrVmGlob_funcCount != 0 )
#define SCR_THROW_ERROR()       longjmp( *scrVmErrorFrame, 1 )
#define VM_TRY                  if ( setjmp( frame ) == 0 )
#define VM_CATCH
#define VM_ERROR_FRAME_DECL     jmp_buf frame; jmp_buf * volatile savedFrame = scrVmErrorFrame;
#define VM_ERROR_FRAME_PUSH()   ( scrVmErrorFrame = &frame )
#define VM_ERROR_FRAME_POP()    ( scrVmErrorFrame = savedFrame )
#endif

#define VAR_NODE( id )          ( &scrVarNodes[ (id) ] )
#define VAR_TYPEOF( id )        GetVarType( id )
#define VAR_NAMEOF( id )        ( scrVarNodes[ (id) ].status >> VAR_STATUS_NAME_SHIFT )

#define SCR_REFSTRING( h )      ( (scrStringEntry_t *)( (scrMemBlock_t *)GetRefString_var + (h) ) )

typedef enum {
	OP_End                          = 0,
	OP_Return                       = 1,
	OP_GetUndefined                 = 2,
	OP_GetInteger                   = 3,
	OP_GetFloat                     = 4,
	OP_GetString                    = 5,
	OP_GetIString                   = 6,
	OP_GetSelfObject                = 7,
	OP_GetLevelObject               = 8,
	OP_GetAnimObject                = 9,
	OP_GetSelf                      = 10,
	OP_GetLevel                     = 11,
	OP_GetGame                      = 12,
	OP_GetAnim                      = 13,
	OP_GetAnimation                 = 14,
	OP_GetGameRef                   = 15,
	OP_GetFunction                  = 16,
	OP_GetLocal                     = 17,
	OP_SetLocalRef                  = 18,
	OP_ClearLocal                   = 19,
	OP_EvalArray                    = 20,
	OP_EvalArrayRef                 = 21,
	OP_EvalArrayRefNoCreate         = 22,
	OP_ClearArray                   = 23,
	OP_EmptyArray                   = 24,
	OP_GetField                     = 25,
	OP_SetFieldRef                  = 26,
	OP_ClearField                   = 27,
	OP_StoreTemp                    = 28,
	OP_SetLocal                     = 29,
	OP_SetLocalAndClear             = 30,
	OP_ClearParams                  = 31,
	OP_CheckClearParams             = 32,
	OP_StoreRef                     = 33,
	OP_CallBuiltin                  = 34,
	OP_CallBuiltinMethod            = 35,
	OP_Wait                         = 36,
	OP_ThreadMarker                 = 37,
	OP_CallFunction                 = 38,
	OP_CallPointer                  = 39,
	OP_MethodCallFunction           = 40,
	OP_MethodCallPointer            = 41,
	OP_ThreadCallFunction           = 42,
	OP_ThreadCallPointer            = 43,
	OP_MethodThreadCallFunction     = 44,
	OP_MethodThreadCallPointer      = 45,
	OP_DecTop                       = 46,
	OP_CastFieldObject              = 47,
	OP_CastBool                     = 48,
	OP_CastInt                      = 49,
	OP_CastFloat                    = 50,
	OP_CastString                   = 51,
	OP_BoolNot                      = 52,
	OP_BitNot                       = 53,
	OP_JumpOnFalse                  = 54,
	OP_JumpOnTrueBack               = 55,
	OP_JumpOnFalseExpr              = 56,
	OP_JumpOnTrueExpr               = 57,
	OP_Jump                         = 58,
	OP_JumpBack                     = 59,
	OP_Inc                          = 60,
	OP_Dec                          = 61,
	OP_BitOr                        = 62,
	OP_BitXor                       = 63,
	OP_BitAnd                       = 64,
	OP_Equality                     = 65,
	OP_Inequality                   = 66,
	OP_Less                         = 67,
	OP_Greater                      = 68,
	OP_LessEqual                    = 69,
	OP_GreaterEqual                 = 70,
	OP_ShiftLeft                    = 71,
	OP_ShiftRight                   = 72,
	OP_Plus                         = 73,
	OP_Minus                        = 74,
	OP_Multiply                     = 75,
	OP_Divide                       = 76,
	OP_Modulus                      = 77,
	OP_SizeOf                       = 78,
	OP_WaitTillMatch                = 79,
	OP_WaitTill                     = 80,
	OP_Notify                       = 81,
	OP_EndOn                        = 82,
	OP_VoidCodePos                  = 83,
	OP_Switch                       = 84,
	OP_EndSwitch                    = 85,
	OP_Vector                       = 86,
	OP_NOP                          = 87,
	OP_DevBlockBegin                = 88,
	OP_DevBlockEnd                  = 89
} scrOpcode_t;

typedef void (*scrBuiltinFunc_t)( void );
typedef void (*scrBuiltinMethod_t)( int entnum );

#define SCR_OPERAND_CODEPOS     4
#define SCR_OPERAND_CALL        8
#define SCR_OPERAND_POINTERCALL 4
#define SCR_SWITCH_ENTRY        8

/* ---- VM_Execute's local expansions ---- */

#if __GNUC__ == 2
#define VM_FISTP( i, f, bias )  { ( i ) = (int)( (double)( f ) + ( bias ) ); }
#else
#define VM_FISTP( i, f, bias )  { ( i ) = Q_FISTP( (double)( f ) + ( bias ) ); }
#endif
static __inline int FastRound( float f ) {
	return (int)( f + 9.313225746154785e-10f );
}
#define VM_FAST_ROUND( out, value ) ( out ) = FastRound( value )

/* VM_ReleaseInParams: the builtin's parameters, through scrVmPub_top */
#define VM_RELEASE_TOP()    RemoveRefToValue__FP13VariableValue( scrVmPub_top )

#define VM_RELEASE_IN_PARAMS() \
	while ( scrVmPub_outparamcount ) { \
		RemoveRefToValue__FP13VariableValue( scrVmPub_top ); \
		scrVmPub_top--; \
		scrVmPub_outparamcount--; }

#define VM_STACK_OVERFLOW_MESSAGE   "script stack overflow (too many embedded function calls)"

#ifdef __cplusplus
#define VM_VOLATILE
#else
#define VM_VOLATILE             volatile
#endif

/* xanim.cpp (an XAnim begins with its debug name; XAnimTree with its XAnim) */
extern const char *XAnimGetAnimName( const void *anims, int nodeIndex );
extern const char *XAnimGetAnimTreeDebugName_m( const void *anims );
extern void *XAnimRuntimeTreeSourceTree( void *tree );

typedef struct scr_anim_s {
	unsigned short  index;
	unsigned short  tree;
} scr_anim_t;

typedef struct scr_animtree_s {
	void           *anims;
} scr_animtree_t;

typedef scr_animtree_t scr_animtree_pool_t[128];

#define SCR_LOADING_SCRIPTS ( scrVarPub_loadingScripts )
#define SCR_LOADING_ANIMS   ( scrVarPub_loadingAnims )

unsigned char   scr_inited;

int             scr_loading;

extern float CM_Q_fabs( float v );

extern const char *scrMemTree_constBase;
extern int scrMemTree_constLen;

static void VM_Init__Fv( void ) {
	scrVmPub_maxstack = &scrVmPub_stack[SCR_VM_STACK_COUNT - 1];
	scrVmPub_top      = &scrVmPub_stack[0];

	scrVmGlob_funcCount = 0;
	scrVarPub_error_message = NULL;
	scrVmGlob_dialog_error_message = NULL;
	scrVarPub_error_index = 0;
	scrVmPub_terminal_error = 0;
	scrVmPub_outparamcount = 0;
	scrVmPub_inparamcount = 0;

	scrVarPub_tempVariable = AllocValue();

	scr_timeArrayId        = 0;
	scrVarPub_pauseArrayId = 0;
	scrVarPub_levelId      = 0;
	scrVarPub_gameId.handle       = 0;
	scrVarPub_animId       = 0;
	scrVmPub_stack[0].type = VAR_CODEPOS;
	scr_loading            = 0;
}

void Scr_Init( int developer, int developerScript ) {
	scrVarPub_developer = developer;
	scrVarPub_developerScript = developerScript;

	Var_Init();
	VM_Init__Fv();

	SCR_LOADING_SCRIPTS = 0;
	SCR_LOADING_ANIMS = 0;
	scrCompilePub_scriptsPos = 0;
	scrCompilePub_loadedScripts = 0;
	scrAnimPub_treeRoot = 0;

	scr_inited = qtrue;
}

void Scr_Shutdown( void ) {
	if ( scr_inited ) {
		scr_inited = qfalse;
	}
}

void Scr_Abort( void ) {
	scr_timeArrayId = 0;
	scr_inited = qfalse;
}

void Scr_SetLoading( int bLoading ) {
	scr_loading = bLoading;
}

static void Scr_ErrorNoArg_m( void ) {
	if ( SCR_ERROR_CAUGHT() ) {
		SCR_THROW_ERROR();
	}
	Com_Error( ERR_DROP, "\x15%s", scrVarPub_error_message );
}

int Scr_GetNumScriptThreads( void ) {
	return 0;
}

static bool IsZero( const char *s ) {
 while (*s <= ' ') {
  if (!*s) return 0;
  ++s;
 }
 if (*s == '-' || *s == '+') ++s;
 if (*s == '0') return 1;
 if (*s != '.') return 0;
 if (s[1] == '0') return 1;
 return 0;
}

bool CastBool( VariableValue *value ) {
	unsigned short  handle;

	if ( value->type == VAR_FLOAT ) {
		value->type = VAR_INTEGER;
		value->u.intValue = ( value->u.floatValue != 0.0f ) ? 1 : 0;
		return qtrue;
	}

	if ( value->type == VAR_STRING ) {
		handle = value->u.stringValue;
		value->u.intValue = atoi( SL_ConvertToString( handle ) ) != 0;

		if ( value->u.intValue || IsZero( SL_ConvertToString( handle ) ) ) {
			value->type = VAR_INTEGER;
			SL_RemoveRefToString( handle );
			return qtrue;
		}

		scrVarPub_error_message =
			va( "cannot cast \"%s\" to bool", SL_ConvertToString( handle ) );
		SL_RemoveRefToString( handle );
		value->type = VAR_UNDEFINED;
		return qfalse;
	}

	scrVarPub_error_message =
		va( "cannot cast %s to bool", var_typename[value->type] );
	RemoveRefToValue__FP13VariableValue( value );
	value->type = VAR_UNDEFINED;
	return qfalse;
}

bool CastInt( VariableValue *value ) {
	unsigned short  handle;
	int             n;

	if (value->type == VAR_INTEGER) {
		return qtrue;

 }
 if (value->type == VAR_FLOAT) {
		value->type = VAR_INTEGER;
		value->u.intValue = (int)value->u.floatValue;
		return qtrue;

 }
 if (value->type == VAR_STRING) {
		handle = value->u.stringValue;
		n = atoi( SL_ConvertToString( handle ) );
		value->u.intValue = n;

		if ( n != 0 || IsZero( SL_ConvertToString( handle ) ) ) {
			value->type = VAR_INTEGER;
			SL_RemoveRefToString( handle );
			return qtrue;
		}
		scrVarPub_error_message =
			va( "cannot cast \"%s\" to int", SL_ConvertToString( handle ) );
		SL_RemoveRefToString( handle );
		value->type = VAR_UNDEFINED;
		return qfalse;

	}

	scrVarPub_error_message =
		va( "cannot cast %s to int", var_typename[value->type] );
	RemoveRefToValue__FP13VariableValue(value);
 value->type = VAR_UNDEFINED;
	return qfalse;
}

bool CastFloat( VariableValue *value ) {
	unsigned short  handle;

	if (value->type == VAR_FLOAT) {
		return qtrue;

 }
 if (value->type == VAR_INTEGER) {
		value->type = VAR_FLOAT;
		value->u.floatValue = (float)value->u.intValue;
		return qtrue;

 }
 if (value->type == VAR_STRING) {
		handle = value->u.stringValue;
		value->u.floatValue = (float)atof( SL_ConvertToString( handle ) );

		if ( value->u.floatValue != 0 || IsZero( SL_ConvertToString( handle ) ) ) {
			value->type = VAR_FLOAT;
			SL_RemoveRefToString( handle );
			return qtrue;
		}
		scrVarPub_error_message =
			va( "cannot cast \"%s\" to float", SL_ConvertToString( handle ) );
		SL_RemoveRefToString( handle );
		value->type = VAR_UNDEFINED;
		return qfalse;

	}

	scrVarPub_error_message =
		va( "cannot cast %s to float", var_typename[value->type] );
	RemoveRefToValue__FP13VariableValue(value);
 value->type = VAR_UNDEFINED;
	return qfalse;
}

bool CastString( VariableValue *value ) {
	const float *v;

	if (value->type == VAR_STRING) {
		return qtrue;

 }
 if (value->type == VAR_INTEGER) {
		value->type = VAR_STRING;
 value->u.stringValue = SL_GetStringForInt(value->u.intValue);
		return qtrue;

 }
 if (value->type == VAR_FLOAT) {
		value->type = VAR_STRING;
 value->u.stringValue = SL_GetStringForFloat(value->u.floatValue);
		return qtrue;

 }
 if (value->type == VAR_VECTOR) {
		v = value->u.vectorValue;
		value->type = VAR_STRING;
 value->u.stringValue = SL_GetStringForVector(v);
		RemoveRefToVector( v );
		return qtrue;

	}

	scrVarPub_error_message =
		va( "cannot cast %s to string", var_typename[value->type] );
	RemoveRefToValue__FP13VariableValue(value);
 value->type = VAR_UNDEFINED;
	return qfalse;
}

static bool CastIString( VariableValue *value ) {
	if ( value->type == VAR_ISTRING ) {
		return qtrue;
	}
	scrVarPub_error_message =
		va( "cannot cast %s to istring", var_typename[value->type] );
	RemoveRefToValue__FP13VariableValue( value );
	value->type = VAR_UNDEFINED;
	return qfalse;
}

static bool CastVector( VariableValue *value ) {
	if ( value->type == VAR_VECTOR ) {
		return qtrue;
	}
	scrVarPub_error_message =
		va( "cannot cast %s to vector", var_typename[value->type] );
	RemoveRefToValue__FP13VariableValue( value );
	value->type = VAR_UNDEFINED;
	return qfalse;
}

static bool CastPointer( VariableValue *value ) {
	if ( value->type == VAR_OBJECT ) {
		return qtrue;
	}
	scrVarPub_error_message =
		va( "cannot cast %s to object", var_typename[value->type] );
	RemoveRefToValue__FP13VariableValue( value );
	value->type = VAR_UNDEFINED;
	return qfalse;
}

static void CastVector2( VariableValue *values ) {
	float   v[3];
	int     i;

	for ( i = 2; i >= 0; i-- ) {
		if ( CastFloat( &values[i] ) ) {
			v[2 - i] = values[i].u.floatValue;
		} else {
			scrVarPub_error_index = i;
			Scr_ErrorNoArg_m();
		}
	}

	values[0].type = VAR_VECTOR;
	values[0].u.vectorValue = AllocVector__FPCf( v );
}

static void ClearVector( VariableValue *values ) {
	int i;

	for ( i = 2; i >= 0; --i ) {
		RemoveRefToValue__FP13VariableValue( &values[i] );
	}
	values[0].type = VAR_UNDEFINED;
}

static void UnmatchingTypesError( VariableValue *left, VariableValue *right ) {
	scrVarPub_error_message = va( "pair has unmatching types '%s' and '%s'",
								  var_typename[scrVmGlob_leftType],
								  var_typename[scrVmGlob_rightType] );
	RemoveRefToValue__FP13VariableValue( left );
 left->type = VAR_UNDEFINED;
	RemoveRefToValue__FP13VariableValue( right );
 right->type = VAR_UNDEFINED;
}

bool CastWeakerPair( VariableValue *left, VariableValue *right ) {
	int             leftType = left->type;
	int             rightType = right->type;
	const float    *v;

	scrVmGlob_leftType = leftType;
	scrVmGlob_rightType = rightType;
	if ( leftType == rightType ) {
		return 1;
	}
	if ( leftType < rightType ) {
		switch ( leftType ) {
		case VAR_STRING:
			switch ( rightType ) {
			case VAR_VECTOR:
				v = right->u.vectorValue;
				right->type = VAR_STRING;
				right->u.stringValue = SL_GetStringForVector( v );
				RemoveRefToVector( v );
				return 1;
			case VAR_FLOAT:
				right->type = VAR_STRING;
				right->u.stringValue = SL_GetStringForFloat( right->u.floatValue );
				return 1;
			case VAR_INTEGER:
				right->type = VAR_STRING;
				right->u.stringValue = SL_GetStringForInt( right->u.intValue );
				return 1;
			}
			/* fall through */
		case VAR_FLOAT:
			if ( scrVmGlob_rightType == VAR_INTEGER ) {
				right->type = VAR_FLOAT;
				right->u.floatValue = (float)right->u.intValue;
				return 1;
			}
			break;
		}
	} else {
		switch ( rightType ) {
		case VAR_STRING:
			switch ( leftType ) {
			case VAR_VECTOR:
				v = left->u.vectorValue;
				left->type = VAR_STRING;
				left->u.stringValue = SL_GetStringForVector( v );
				RemoveRefToVector( v );
				return 1;
			case VAR_FLOAT:
				left->type = VAR_STRING;
				left->u.stringValue = SL_GetStringForFloat( left->u.floatValue );
				return 1;
			case VAR_INTEGER:
				left->type = VAR_STRING;
				left->u.stringValue = SL_GetStringForInt( left->u.intValue );
				return 1;
			}
			/* fall through */
		case VAR_FLOAT:
			if ( scrVmGlob_leftType == VAR_INTEGER ) {
				left->type = VAR_FLOAT;
				left->u.floatValue = (float)left->u.intValue;
				return 1;
			}
			break;
		}
	}
	UnmatchingTypesError( left, right );
	return 0;
}

bool CheckEquality( VariableValue *left, VariableValue *right ) {
	unsigned short  ls, rs;
	const float    *lv, *rv;
	float           d;
 int result;

	if ( !CastWeakerPair( left, right ) ) {
		return qfalse;
	}

	switch ( left->type ) {
	case VAR_UNDEFINED:
		left->type = VAR_INTEGER;
		left->u.intValue = 1;
		return qtrue;

	case VAR_INTEGER:
		left->u.intValue = left->u.uintValue == right->u.uintValue;
		return qtrue;

	case VAR_FLOAT:
		left->type = VAR_INTEGER;
		left->u.intValue = (float)fabs( left->u.floatValue - right->u.floatValue ) < 0.000001f;
		return qtrue;

	case VAR_STRING:
	case VAR_ISTRING:
		left->type = VAR_INTEGER;
 result = (left->u.stringValue == right->u.stringValue);
 SL_RemoveRefToString(left->u.stringValue);
 SL_RemoveRefToString(right->u.stringValue);
 left->u.intValue = result;
		return qtrue;

	case VAR_VECTOR:
		left->type = VAR_INTEGER;
 lv = left->u.vectorValue;
 rv = right->u.vectorValue;
 result = (lv[0] == rv[0] && lv[1] == rv[1] && lv[2] == rv[2]);
 RemoveRefToVector(left->u.vectorValue);
 RemoveRefToVector(right->u.vectorValue);
 left->u.intValue = result;
		return qtrue;

	case VAR_OBJECT:
		left->type = VAR_INTEGER;
 result = (left->u.halfword.lo == right->u.halfword.lo);
 RemoveRefToObject(left->u.halfword.lo);
 RemoveRefToObject(right->u.halfword.lo);
 left->u.intValue = result;
		return qtrue;

	case VAR_ANIMATION:
		left->type = VAR_INTEGER;
		left->u.intValue = left->u.uintValue == right->u.uintValue;
		return qtrue;

	default:
		break;
	}

	UnmatchingTypesError( left, right );
	return qfalse;
}

static unsigned short VM_Execute( VariableValue * VM_VOLATILE top, const char * VM_VOLATILE codePos,
								  unsigned short VM_VOLATILE thread, unsigned short currentObject,
								  VariableValue *stackBase ) {
	unsigned short              fieldValueId;
	int                         caseCount;
	VariableValue               tempValue;
	VariableValue              *startTop;
	unsigned int                caseValue;
	char                        opcode;
	int                         devDepth = 0;
	const char                 *target;
	unsigned short              id;
	int                         count;
	float                      *vec;
	float                       waitTime;

	VM_ERROR_FRAME_DECL

	VM_ERROR_FRAME_PUSH();

	retry:
		VM_TRY {
	next_opcode:
		opcode = *codePos++;

	interrupt_return:
		switch ( opcode ) {

		case OP_End:
			KillThread( thread );
			while ( top->type != VAR_CODEPOS ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
			}
			scrVmGlob_funcCount--;
			if ( top == stackBase ) {
				stackBase[1].type = VAR_UNDEFINED;
				VM_ERROR_FRAME_POP();
				return thread;
			}
			RemoveRefToObject( thread );
			codePos = top->u.codePosValue;
			top--;
			thread = top->u.halfword.lo;
			top->type = VAR_UNDEFINED;
			if ( IsFieldObject( GetSelf( thread ) ) ) {
				goto next_opcode;
			}

		thread_end:
			/* shared with OP_Return and the infinite loop check, when the caller's self is dead.
			   Every frame down to stackBase is killed, with no self check on the lower frames. */
			KillThread( thread );
			while ( top->type != VAR_CODEPOS ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
			}
			scrVmGlob_funcCount--;
			if ( top == stackBase ) {
				stackBase[1].type = VAR_UNDEFINED;
				VM_ERROR_FRAME_POP();
				return thread;
			}
			RemoveRefToObject( thread );
			codePos = top->u.codePosValue;
			top--;
			thread = top->u.halfword.lo;
			top->type = VAR_UNDEFINED;
			goto thread_end;

		case OP_Return:
			KillThread( thread );
			tempValue = *top;
			top--;
			while ( top->type != VAR_CODEPOS ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
			}
			scrVmGlob_funcCount--;
			if ( top == stackBase ) {
				stackBase[1] = tempValue;
				VM_ERROR_FRAME_POP();
				return thread;
			}
			RemoveRefToObject( thread );
			codePos = top->u.codePosValue;
			top--;
			thread = top->u.halfword.lo;
			*top = tempValue;
			if ( IsFieldObject( GetSelf( thread ) ) ) {
				goto next_opcode;
			}
			goto thread_end;

		case OP_GetUndefined:
			top++;
			top->type = VAR_UNDEFINED;
			goto next_opcode;

		case OP_GetInteger:
			top++;
			top->type = VAR_INTEGER;
			top->u.intValue = *(const int *)codePos;
			codePos += 4;
			goto next_opcode;

		case OP_GetFloat:
			top++;
			top->type = VAR_FLOAT;
			top->u.floatValue = *(const float *)codePos;
			codePos += 4;
			goto next_opcode;

		case OP_GetString:
			top++;
			top->type = VAR_STRING;
			top->u.stringValue = *(const unsigned short *)codePos;
			SL_AddRefToString( top->u.stringValue );
			codePos += 2;
			goto next_opcode;

		case OP_GetIString:
			top++;
			top->type = VAR_ISTRING;
			top->u.stringValue = *(const unsigned short *)codePos;
			SL_AddRefToString( top->u.stringValue );
			codePos += 2;
			goto next_opcode;

		case OP_GetSelfObject:
			fieldValueId = GetSelf( thread );
			goto next_opcode;

		case OP_GetLevelObject:
			fieldValueId = scrVarPub_levelId;
			goto next_opcode;

		case OP_GetAnimObject:
			fieldValueId = scrVarPub_animId;
			goto next_opcode;

		case OP_GetSelf:
			top++;
			top->type = VAR_OBJECT;
			top->u.halfword.lo = GetSelf( thread );
			AddRefToObject( top->u.halfword.lo );
			goto next_opcode;

		case OP_GetLevel:
			top++;
			top->type = VAR_OBJECT;
			top->u.halfword.lo = scrVarPub_levelId;
			AddRefToObject( scrVarPub_levelId );
			goto next_opcode;

		case OP_GetGame:
			top++;
			GetVariableValue( scrVarPub_gameId.handle, top );
			AddRefToValue__FP13VariableValue( top );
			goto next_opcode;

		case OP_GetAnim:
			top++;
			top->type = VAR_OBJECT;
			top->u.halfword.lo = scrVarPub_animId;
			AddRefToObject( scrVarPub_animId );
			goto next_opcode;

		case OP_GetAnimation:
			top++;
			top->type = VAR_ANIMATION;
			top->u.intValue = *(const int *)codePos;
			codePos += 4;
			goto next_opcode;

		case OP_GetGameRef:
			fieldValueId = scrVarPub_gameId.handle;
			goto next_opcode;

		case OP_GetFunction:
			top++;
			top->type = VAR_FUNCTION;
			top->u.intValue = *(const int *)codePos;
			codePos += 4;
			goto next_opcode;

		case OP_GetLocal:
			top++;
			GetVariableValue( GetVariable( thread, *(const unsigned short *)codePos ), top );
			AddRefToValue__FP13VariableValue( top );
			codePos += 2;
			goto next_opcode;

		case OP_SetLocalRef:
			fieldValueId = GetVariable( thread, *(const unsigned short *)codePos );
			codePos += 2;
			goto next_opcode;

		case OP_ClearLocal:
			SafeRemoveVariable( thread, *(const unsigned short *)codePos );
			codePos += 2;
			goto next_opcode;

		case OP_EvalArray:
			top--;
			EvalArray( top, top + 1 );
			goto next_opcode;

		case OP_EvalArrayRef:
			fieldValueId = EvalArrayRef( fieldValueId, top );
			top--;
			goto next_opcode;

		case OP_EvalArrayRefNoCreate:
			fieldValueId = Scr_EvalArrayIndex_m( fieldValueId, top );
			top--;
			goto next_opcode;

		case OP_ClearArray:
			ClearArray( fieldValueId, top );
			top--;
			goto next_opcode;

		case OP_EmptyArray:
			top++;
			GetEmptyArray( top );
			goto next_opcode;

		case OP_GetField:
			top++;
			GetVariableFieldValue( GetVariableField( fieldValueId, *(const unsigned short *)codePos ), top );
			codePos += 2;
			goto next_opcode;

		case OP_SetFieldRef:
			fieldValueId = GetVariableField( fieldValueId, *(const unsigned short *)codePos );
			codePos += 2;
			goto next_opcode;

		case OP_ClearField:
			ClearVariableField( fieldValueId, *(const unsigned short *)codePos );
			codePos += 2;
			goto next_opcode;

		case OP_StoreTemp:
			fieldValueId = scrVarPub_tempVariable;
			SetVariableValue( scrVarPub_tempVariable, top );
			top--;
			goto next_opcode;

		case OP_SetLocal:
			if ( top->type != VAR_CODEPOS ) {
				SetVariableFieldValue( GetVariable( thread, *(const unsigned short *)codePos ), top );
				top--;
			}
			codePos += 2;
			goto next_opcode;

		case OP_SetLocalAndClear:
			if ( top->type != VAR_CODEPOS ) {
				SetVariableFieldValue( GetVariable( thread, *(const unsigned short *)codePos ), top );
				top--;
			} else {
				SafeRemoveVariable( thread, *(const unsigned short *)codePos );
			}
			codePos += 2;
			goto next_opcode;

		case OP_ClearParams:
			while ( top->type != VAR_CODEPOS ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
			}
			goto next_opcode;

		case OP_CheckClearParams:
			if ( top->type == VAR_CODEPOS ) {
				goto next_opcode;
			}
			Scr_Error( "function called with too many parameters" );

		case OP_StoreRef:
			SetVariableFieldValue( fieldValueId, top );
			top--;
			goto next_opcode;

		case OP_CallBuiltin:
			scrVmPub_outparamcount = *(const unsigned char *)codePos;
			codePos++;
			scrVmPub_top = top;
			( *(const scrBuiltinFunc_t *)codePos )();
			codePos += sizeof( scrBuiltinFunc_t );
			top = scrVmPub_top;
			if ( scrVmPub_outparamcount ) {
				count = scrVmPub_outparamcount;
				scrVmPub_outparamcount = 0;
				scrVmPub_top -= count;
				do {
					RemoveRefToValue__FP13VariableValue( top );
					top--;
				} while ( --count );
			}
			if ( scrVmPub_inparamcount ) {
				scrVmPub_inparamcount = 0;
			} else {
				top++;
				top->type = VAR_UNDEFINED;
			}
			goto next_opcode;

		case OP_CallBuiltinMethod:
			scrVmPub_outparamcount = *(const unsigned char *)codePos;
			codePos++;
			scrVmPub_top = top - 1;
			if ( top->type == VAR_OBJECT ) {
				fieldValueId = top->u.halfword.lo;
				if ( VAR_TYPEOF( fieldValueId ) == VAR_ENTITY ) {
					caseCount = GetEntnum( fieldValueId );
					RemoveRefToObject( fieldValueId );
					( *(const scrBuiltinMethod_t *)codePos )( caseCount );
					codePos += sizeof( scrBuiltinMethod_t );
					top = scrVmPub_top;
					if ( scrVmPub_outparamcount ) {
						count = scrVmPub_outparamcount;
						scrVmPub_outparamcount = 0;
						scrVmPub_top -= count;
						do {
							RemoveRefToValue__FP13VariableValue( top );
							top--;
						} while ( --count );
					}
builtin_return:
					if ( scrVmPub_inparamcount ) {
						scrVmPub_inparamcount = 0;
					} else {
						top++;
						top->type = VAR_UNDEFINED;
					}
					goto next_opcode;
				}
				caseCount = VAR_TYPEOF( fieldValueId );
				RemoveRefToObject( fieldValueId );
				scrVarPub_error_index = -1;
				Scr_Error( va( "%s is not an entity", var_typename[caseCount] ) );
			}
			caseCount = top->type;
			RemoveRefToValue__FP13VariableValue( top );
			scrVarPub_error_index = -1;
			Scr_Error( va( "%s is not an entity", var_typename[caseCount] ) );

		case OP_Wait:
			if ( devDepth ) {
				Scr_Error( "wait not allowed in /# ... #/ comment (call as a thread to fix)" );
			}
			if ( CastFloat( top ) ) {
				waitTime = top->u.floatValue;
				if ( waitTime >= 0.0f ) {
					if ( waitTime < (float)SCR_MAX_WAIT_SECONDS ) {
						VM_FAST_ROUND( caseCount, waitTime * SCR_WAIT_SCALE );
						caseCount = ( caseCount + scrVarPub_time ) & SCR_TIME_MASK;
						GetObjectVariable( GetArray( GetVariable( scr_timeArrayId, caseCount ) ),
												currentObject );
						top--;
						VM_ArchiveStack( top - stackBase, codePos, thread, currentObject, stackBase, caseCount );
						stackBase[1].type = VAR_UNDEFINED;
						VM_ERROR_FRAME_POP();
						return currentObject;
					}
					Scr_Error( va( "wait of %.0f seconds is too long", waitTime ) );
				}
				Scr_Error( va( "negative wait of %g is not allowed", waitTime ) );
			}
			Scr_ErrorNoArg_m();

		case OP_ThreadMarker:
			top++;
			AddRefToObject( thread );
			top->type = VAR_OBJECT;
			top->u.halfword.lo = thread;
			top++;
			top->type = VAR_UNDEFINED;
			goto next_opcode;

		case OP_CallFunction:
			RemoveRefToObject( thread );
			if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
				scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
				scrVmGlob_funcCount++;
				fieldValueId = GetSelf( thread );
				AddRefToObject( fieldValueId );
				thread = AllocThread( fieldValueId );
				( top - *(const int *)( codePos + 4 ) )->type = VAR_CODEPOS;
				( top - *(const int *)( codePos + 4 ) )->u.codePosValue = codePos + 8;
				codePos = *(const char * const *)codePos;
				goto next_opcode;
			}
			Scr_Error( VM_STACK_OVERFLOW_MESSAGE );

		case OP_CallPointer:
			RemoveRefToObject( thread );
			if ( top->type == VAR_FUNCTION ) {
				if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
					scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
					target = top->u.codePosValue;
					scrVmGlob_funcCount++;
					top--;
					fieldValueId = GetSelf( thread );
					AddRefToObject( fieldValueId );
					thread = AllocThread( fieldValueId );
					( top - *(const int *)codePos )->type = VAR_CODEPOS;
					( top - *(const int *)codePos )->u.codePosValue = codePos + 4;
					codePos = target;
					goto next_opcode;
				}
				scrVarPub_error_index = 1;
				Scr_Error( VM_STACK_OVERFLOW_MESSAGE );
			}
			Scr_Error( va( "%s is not a function pointer", var_typename[top->type] ) );

		case OP_MethodCallFunction:
			RemoveRefToObject( thread );
			if ( top->type == VAR_OBJECT ) {
				if ( IsFieldObject( top->u.halfword.lo ) ) {
					if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
						scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
						scrVmGlob_funcCount++;
						thread = AllocThread( top->u.halfword.lo );
						top--;
						( top - *(const int *)( codePos + 4 ) )->type = VAR_CODEPOS;
						( top - *(const int *)( codePos + 4 ) )->u.codePosValue = codePos + 8;
						codePos = *(const char * const *)codePos;
						goto next_opcode;
					}
					Scr_Error( VM_STACK_OVERFLOW_MESSAGE );
				}
				scrVarPub_error_index = 1;
				Scr_Error( va( "%s is not an object", var_typename[ VAR_TYPEOF( top->u.halfword.lo ) ] ) );
			}
			Scr_Error( va( "%s is not an object", var_typename[top->type] ) );

		case OP_MethodCallPointer:
			RemoveRefToObject( thread );
			if ( top->type == VAR_FUNCTION ) {
				target = top->u.codePosValue;
				top--;
				if ( top->type == VAR_OBJECT ) {
					if ( IsFieldObject( top->u.halfword.lo ) ) {
						if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
							scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
							scrVmGlob_funcCount++;
							thread = AllocThread( top->u.halfword.lo );
							top--;
							( top - *(const int *)codePos )->type = VAR_CODEPOS;
							( top - *(const int *)codePos )->u.codePosValue = codePos + 4;
							codePos = target;
							goto next_opcode;
						}
						scrVarPub_error_index = 1;
						Scr_Error( VM_STACK_OVERFLOW_MESSAGE );
					}
					scrVarPub_error_index = 2;
					Scr_Error( va( "%s is not an object", var_typename[ VAR_TYPEOF( top->u.halfword.lo ) ] ) );
				}
				scrVarPub_error_index = 2;
				Scr_Error( va( "%s is not an object", var_typename[top->type] ) );
			}
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			Scr_Error( va( "%s is not a function pointer", var_typename[top[1].type] ) );

		case OP_ThreadCallFunction:
			if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
				scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
				scrVmGlob_funcCount++;
				fieldValueId = GetSelf( thread );
				AddRefToObject( fieldValueId );
				fieldValueId = AllocThread( fieldValueId );
				startTop = top - *(const int *)( codePos + 4 );
				caseCount = startTop->type;
				startTop->type = VAR_CODEPOS;
				RemoveRefToObject( VM_Execute( top, *(const char * const *)codePos, fieldValueId, fieldValueId, startTop ) );
				startTop->type = caseCount;
				top = startTop + 1;
				codePos += 8;
				goto next_opcode;
			}
			scrVarPub_error_index = 1;
			Scr_Error( VM_STACK_OVERFLOW_MESSAGE );

		case OP_ThreadCallPointer:
			if ( top->type == VAR_FUNCTION ) {
				if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
					scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
					scrVmGlob_funcCount++;
					target = top->u.codePosValue;
					top--;
					fieldValueId = GetSelf( thread );
					AddRefToObject( fieldValueId );
					fieldValueId = AllocThread( fieldValueId );
					startTop = top - *(const int *)codePos;
					caseCount = startTop->type;
					startTop->type = VAR_CODEPOS;
					RemoveRefToObject( VM_Execute( top, target, fieldValueId, fieldValueId, startTop ) );
					startTop->type = caseCount;
					top = startTop + 1;
					codePos += 4;
					goto next_opcode;
				}
				scrVarPub_error_index = 1;
				Scr_Error( VM_STACK_OVERFLOW_MESSAGE );
			}
			Scr_Error( va( "%s is not a function pointer", var_typename[top->type] ) );

		case OP_MethodThreadCallFunction:
			if ( top->type == VAR_OBJECT ) {
				if ( IsFieldObject( top->u.halfword.lo ) ) {
					if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
						scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
						scrVmGlob_funcCount++;
						fieldValueId = AllocThread( top->u.halfword.lo );
						top--;
						startTop = top - *(const int *)( codePos + 4 );
						caseCount = startTop->type;
						startTop->type = VAR_CODEPOS;
						RemoveRefToObject( VM_Execute( top, *(const char * const *)codePos, fieldValueId, fieldValueId, startTop ) );
						startTop->type = caseCount;
						top = startTop + 1;
						codePos += 8;
						goto next_opcode;
					}
					scrVarPub_error_index = 1;
					Scr_Error( VM_STACK_OVERFLOW_MESSAGE );
				}
				scrVarPub_error_index = 2;
				Scr_Error( va( "%s is not an object", var_typename[ VAR_TYPEOF( top->u.halfword.lo ) ] ) );
			}
			scrVarPub_error_index = 2;
			Scr_Error( va( "%s is not an object", var_typename[top->type] ) );

		case OP_MethodThreadCallPointer:
			if ( top->type == VAR_FUNCTION ) {
				target = top->u.codePosValue;
				top--;
				if ( top->type == VAR_OBJECT ) {
					if ( IsFieldObject( top->u.halfword.lo ) ) {
						if ( scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH ) {
							scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
							scrVmGlob_funcCount++;
							fieldValueId = AllocThread( top->u.halfword.lo );
							top--;
							startTop = top - *(const int *)codePos;
							caseCount = startTop->type;
							startTop->type = VAR_CODEPOS;
							RemoveRefToObject( VM_Execute( top, target, fieldValueId, fieldValueId, startTop ) );
							startTop->type = caseCount;
							top = startTop + 1;
							codePos += 4;
							goto next_opcode;
						}
						scrVarPub_error_index = 1;
						Scr_Error( VM_STACK_OVERFLOW_MESSAGE );
					}
					scrVarPub_error_index = 2;
					Scr_Error( va( "%s is not an object", var_typename[ VAR_TYPEOF( top->u.halfword.lo ) ] ) );
				}
				scrVarPub_error_index = 2;
				Scr_Error( va( "%s is not an object", var_typename[top->type] ) );
			}
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			Scr_Error( va( "%s is not a function pointer", var_typename[top[1].type] ) );

		case OP_DecTop:
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			goto next_opcode;

		case OP_CastFieldObject:
			fieldValueId = CastFieldObject( top );
			top--;
			goto next_opcode;

		case OP_CastBool:
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue = top->u.intValue != 0;
				goto next_opcode;
			}
			if ( CastBool( top ) ) {
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_CastInt:
			if ( CastInt( top ) ) {
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_CastFloat:
			if ( CastFloat( top ) ) {
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_CastString:
			if ( CastString( top ) ) {
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_BoolNot:
			if ( top->type == VAR_INTEGER || CastBool( top ) ) {
				top->u.intValue = top->u.intValue == 0;
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_BitNot:
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue = ~top->u.intValue;
				goto next_opcode;
			}
			Scr_Error( va( "~ cannot be applied to \"%s\"", var_typename[top->type] ) );

		case OP_JumpOnFalse:
			if ( top->type == VAR_INTEGER || CastBool( top ) ) {
				if ( !top->u.intValue ) {
					codePos += *(const int *)codePos;
				}
				codePos += 4;
				top--;
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_JumpOnTrueBack:
			if ( top->type == VAR_INTEGER || CastBool( top ) ) {
				if ( top->u.intValue ) {
					top--;
					goto jump_back;
				}
				codePos += 4;
				top--;
				goto next_opcode;
			}
			scrVarPub_error_index = 1;
			Scr_ErrorNoArg_m();

		case OP_JumpOnFalseExpr:
			if ( top->type == VAR_INTEGER || CastBool( top ) ) {
				if ( top->u.intValue ) {
					top--;
				} else {
					codePos += *(const int *)codePos;
				}
				goto jump_expr_next;
			}
			Scr_ErrorNoArg_m();

		case OP_JumpOnTrueExpr:
			if ( top->type == VAR_INTEGER || CastBool( top ) ) {
				if ( top->u.intValue ) {
					codePos += *(const int *)codePos;
				} else {
					top--;
				}
			jump_expr_next:
				codePos += 4;
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_Jump:
			codePos += *(const int *)codePos;
			goto next_opcode;

		case OP_JumpBack:
		jump_back:
			if ( (int)( Scr_ReadTsc() - scrVmGlob_loopTick ) >= 0 ) {
				codePos += *(const int *)codePos;
				goto next_opcode;
			}
			if ( scr_loading ) {
				Com_Printf( "WARNING: potential infinite loop in script.\n" );
				Scr_PrintPrevCodePos( codePos, 0 );
				codePos += *(const int *)codePos;
				scrVmGlob_loopTick = Scr_ReadTsc();
				goto next_opcode;
			}
			if ( !SCR_DEVELOPER ) {
				Com_Printf( "ERROR: potential infinite loop in script - killing thread.\n" );
				Scr_PrintPrevCodePos( codePos, 0 );
				scrVmGlob_loopTick = Scr_ReadTsc();

				goto thread_end;
			}
			Scr_TerminalError( "potential infinite loop in script" );

		case OP_Inc:
			top++;
			GetVariableFieldValue( fieldValueId, top );
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue++;
				goto next_opcode;
			}
			Scr_Error( va( "++ must be applied to an int (applied to %s)", var_typename[top->type] ) );

		case OP_Dec:
			top++;
			GetVariableFieldValue( fieldValueId, top );
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue--;
				goto next_opcode;
			}
			Scr_Error( va( "-- must be applied to an int (applied to %s)", var_typename[top->type] ) );

		case OP_BitOr:
			top--;
			CastWeakerPair( top, top + 1 );
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue |= top[1].u.intValue;
				goto next_opcode;
			}
			goto unmatching_types;

		case OP_BitXor:
			top--;
			CastWeakerPair( top, top + 1 );
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue ^= top[1].u.intValue;
				goto next_opcode;
			}
			goto unmatching_types;

		case OP_BitAnd:
			top--;
			CastWeakerPair( top, top + 1 );
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue &= top[1].u.intValue;
				goto next_opcode;
			}
			goto unmatching_types;

		case OP_Equality:
			top--;
			if ( CheckEquality( top, top + 1 ) ) {
				goto next_opcode;
			}
			Scr_ErrorNoArg_m();

		case OP_Inequality:
			top--;
			if ( CastWeakerPair( top, top + 1 ) ) {
				switch ( top->type ) {
				case VAR_UNDEFINED:
					top->type = VAR_INTEGER;
					top->u.intValue = 0;
					goto next_opcode;
				case VAR_INTEGER:
					top->u.intValue = top->u.intValue != top[1].u.intValue;
					goto next_opcode;
				case VAR_FLOAT:
					top->type = VAR_INTEGER;
					top->u.intValue = (float)fabs( top->u.floatValue - top[1].u.floatValue ) >= SCR_FLOAT_EQ_EPSILON;
					goto next_opcode;
				case VAR_STRING:
				case VAR_ISTRING:
					top->type = VAR_INTEGER;
					caseCount = top->u.stringValue != top[1].u.stringValue;
					SL_RemoveRefToString( top->u.stringValue );
					SL_RemoveRefToString( top[1].u.stringValue );
					top->u.intValue = caseCount;
					goto next_opcode;
				case VAR_VECTOR:
					top->type = VAR_INTEGER;
					caseCount = top->u.vectorValue[0] != top[1].u.vectorValue[0]
							 || top->u.vectorValue[1] != top[1].u.vectorValue[1]
							 || top->u.vectorValue[2] != top[1].u.vectorValue[2];
					RemoveRefToVector( top->u.vectorValue );
					RemoveRefToVector( top[1].u.vectorValue );
					top->u.intValue = caseCount;
					goto next_opcode;
				case VAR_OBJECT:
					top->type = VAR_INTEGER;
					caseCount = top->u.halfword.lo != top[1].u.halfword.lo;
					RemoveRefToObject( top->u.halfword.lo );
					RemoveRefToObject( top[1].u.halfword.lo );
					top->u.intValue = caseCount;
					goto next_opcode;
				case VAR_ANIMATION:
					top->type = VAR_INTEGER;
					top->u.intValue = top->u.intValue != top[1].u.intValue;
					goto next_opcode;
				default:
					goto unmatching_types;
				}
			}
			goto unmatching_types;

		case OP_Less:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				top->u.intValue = top->u.intValue < top[1].u.intValue;
				goto next_opcode;
			case VAR_FLOAT:
				top->type = VAR_INTEGER;
				top->u.intValue = top->u.floatValue < top[1].u.floatValue;
				goto next_opcode;
			default:
				goto unmatching_types;
			}

		case OP_Greater:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				top->u.intValue = top->u.intValue > top[1].u.intValue;
				goto next_opcode;
			case VAR_FLOAT:
				top->type = VAR_INTEGER;
				top->u.intValue = top->u.floatValue > top[1].u.floatValue;
				goto next_opcode;
			default:
				goto unmatching_types;
			}

		case OP_LessEqual:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				top->u.intValue = top->u.intValue <= top[1].u.intValue;
				goto next_opcode;
			case VAR_FLOAT:
				top->type = VAR_INTEGER;
				top->u.intValue = top->u.floatValue <= top[1].u.floatValue;
				goto next_opcode;
			default:
				goto unmatching_types;
			}

		case OP_GreaterEqual:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				top->u.intValue = top->u.intValue >= top[1].u.intValue;
				goto next_opcode;
			case VAR_FLOAT:
				top->type = VAR_INTEGER;
				top->u.intValue = top->u.floatValue >= top[1].u.floatValue;
				goto next_opcode;
			default:
				goto unmatching_types;
			}

		case OP_ShiftLeft:
			top--;
			CastWeakerPair( top, top + 1 );
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue <<= top[1].u.intValue;
				goto next_opcode;
			}
			goto unmatching_types;

		case OP_ShiftRight:
			top--;
			CastWeakerPair( top, top + 1 );
			if ( top->type == VAR_INTEGER ) {
				top->u.intValue >>= top[1].u.intValue;
				goto next_opcode;
			}
			goto unmatching_types;

		case OP_Plus:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				top->u.intValue += top[1].u.intValue;
				goto next_opcode;
			case VAR_FLOAT:
				top->u.floatValue += top[1].u.floatValue;
				goto next_opcode;
			case VAR_STRING:
				{
					unsigned short stringValue = VM_ConcatenateStrings( top );

					SL_RemoveRefToString( top->u.stringValue );
					SL_RemoveRefToString( top[1].u.stringValue );
					top->u.stringValue = stringValue;
				}
				goto next_opcode;
			case VAR_VECTOR:
				vec = AllocVector();
				vec[0] = top->u.vectorValue[0] + top[1].u.vectorValue[0];
				vec[1] = top->u.vectorValue[1] + top[1].u.vectorValue[1];
				vec[2] = top->u.vectorValue[2] + top[1].u.vectorValue[2];
				RemoveRefToVector( top->u.vectorValue );
				RemoveRefToVector( top[1].u.vectorValue );
				top->u.vectorValue = vec;
				goto next_opcode;
			default:
				goto unmatching_types;
			}

		case OP_Minus:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				top->u.intValue -= top[1].u.intValue;
				goto next_opcode;
			case VAR_FLOAT:
				top->u.floatValue -= top[1].u.floatValue;
				goto next_opcode;
			case VAR_VECTOR:
				vec = AllocVector();
				vec[0] = top->u.vectorValue[0] - top[1].u.vectorValue[0];
				vec[1] = top->u.vectorValue[1] - top[1].u.vectorValue[1];
				vec[2] = top->u.vectorValue[2] - top[1].u.vectorValue[2];
				RemoveRefToVector( top->u.vectorValue );
				RemoveRefToVector( top[1].u.vectorValue );
				top->u.vectorValue = vec;
				goto next_opcode;
			default:
				goto unmatching_types;
			}

		case OP_Multiply:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				top->u.intValue *= top[1].u.intValue;
				goto next_opcode;
			case VAR_FLOAT:
				top->u.floatValue *= top[1].u.floatValue;
				goto next_opcode;
			default:
				goto unmatching_types;
			}

		case OP_Divide:
			top--;
			CastWeakerPair( top, top + 1 );
			switch ( top->type ) {
			case VAR_INTEGER:
				if ( top[1].u.intValue ) {
					top->u.intValue /= top[1].u.intValue;
					goto next_opcode;
				}
				top->u.intValue = 0;
				Scr_Error( "divide by 0" );
			case VAR_FLOAT:
				if ( top[1].u.floatValue != 0.0f ) {
					top->u.floatValue /= top[1].u.floatValue;
					goto next_opcode;
				}
				top->u.floatValue = 0.0f;
				Scr_Error( "divide by 0" );
			default:
				goto unmatching_types;
			}

		case OP_Modulus:
			top--;
			CastWeakerPair( top, top + 1 );
			if ( top->type == VAR_INTEGER ) {
				if ( top[1].u.intValue ) {
					top->u.intValue %= top[1].u.intValue;
					goto next_opcode;
				}
				top->u.intValue = 0;
				Scr_Error( "divide by 0" );
			}
			goto unmatching_types;

		case OP_SizeOf:
			GetSizeValue( top );
			goto next_opcode;

		case OP_WaitTillMatch:
		case OP_WaitTill:
			if ( devDepth ) {
				Scr_Error( "waittill not allowed in /# ... #/ comment (call as a thread to fix)" );
			}
			if ( top->type == VAR_OBJECT ) {
				if ( IsFieldObject( top->u.halfword.lo ) ) {
					if ( top[-1].type == VAR_STRING ) {
						unsigned short stringValue = top[-1].u.stringValue;

						GetObjectVariable( GetArray( GetVariable( GetArray( GetVariable( top->u.halfword.lo, SCR_NAME_NOTIFY_LIST ) ),
																  stringValue ) ), currentObject );
						tempValue.type = VAR_OBJECT;
						tempValue.u.halfword.lo = top->u.halfword.lo;
						SetNewVariableValue( GetObjectVariable(
							GetArray( GetObjectVariable( scrVarPub_pauseArrayId, GetSelf( currentObject ) ) ),
							currentObject ), &tempValue );
						SetThreadNotifyName( currentObject, stringValue );
						SL_RemoveRefToString( stringValue );
						top -= 2;
						VM_ArchiveStack( top - stackBase, codePos, thread, currentObject, stackBase, 0 );
						stackBase[1].type = VAR_UNDEFINED;
						VM_ERROR_FRAME_POP();
						return currentObject;
					}
					scrVarPub_error_index = 1;
					Scr_Error( "first parameter of waittill must evaluate to a string" );
				}
				scrVarPub_error_index = 2;
				Scr_Error( va( "%s is not an object", var_typename[ VAR_TYPEOF( top->u.halfword.lo ) ] ) );
			}
			scrVarPub_error_index = 2;
			Scr_Error( va( "%s is not an object", var_typename[top->type] ) );

		case OP_Notify:
			if ( top->type == VAR_OBJECT ) {
				if ( IsFieldObject( top->u.halfword.lo ) ) {
					if ( top[-1].type == VAR_STRING ) {
						VM_Notify( top->u.halfword.lo, top[-1].u.stringValue, top - 2 );
						while ( top->type != VAR_CODEPOS ) {
							RemoveRefToValue__FP13VariableValue( top );
							top--;
						}
						top--;
						goto next_opcode;
					}
					scrVarPub_error_index = 1;
					Scr_Error( "first parameter of notify must evaluate to a string" );
				}
				scrVarPub_error_index = 2;
				Scr_Error( va( "%s is not an object", var_typename[ VAR_TYPEOF( top->u.halfword.lo ) ] ) );
			}
			scrVarPub_error_index = 2;
			Scr_Error( va( "%s is not an object", var_typename[top->type] ) );

		case OP_EndOn:
			if ( top->type == VAR_OBJECT ) {
				if ( IsFieldObject( top->u.halfword.lo ) ) {
					if ( top[-1].type == VAR_STRING ) {
						do {
						unsigned short stringValue = top[-1].u.stringValue;
						unsigned short idl;

						AddRefToObject( currentObject );
						idl = AllocThread( currentObject );
						GetObjectVariable( GetArray( GetVariable( GetArray( GetVariable( top->u.halfword.lo,
																						 SCR_NAME_NOTIFY_LIST ) ),
																stringValue ) ), idl );
						RemoveRefToObject( idl );
						tempValue.type = VAR_OBJECT;
						tempValue.u.halfword.lo = top->u.halfword.lo;
						SetNewVariableValue( GetObjectVariable( GetArray( GetObjectVariable( scrVarPub_pauseArrayId,
																							 currentObject ) ), idl ),
											 &tempValue );
						SetThreadNotifyName( idl, stringValue );
						SL_RemoveRefToString( stringValue );
						top -= 2;
						} while ( 0 );
						goto next_opcode;
					}
					Scr_Error( "first parameter of endof must evaluate to a string" );
				}
				scrVarPub_error_index = 1;
				Scr_Error( va( "%s is not an object", var_typename[ VAR_TYPEOF( top->u.halfword.lo ) ] ) );
			}
			scrVarPub_error_index = 1;
			Scr_Error( va( "%s is not an object", var_typename[top->type] ) );

		case OP_VoidCodePos:
			top++;
			top->type = VAR_CODEPOS;
			top->u.intValue = 0;
			goto next_opcode;

		case OP_Switch:
			codePos += *(const short *)codePos;
			caseCount = *(const short *)( codePos - 2 );
			switch ( top->type ) {
			case VAR_INTEGER:
				if ( IsValidArrayIndex( top->u.intValue ) ) {
					caseValue = GetInternalVariableIndex( top->u.intValue );
					break;
				}
				Scr_Error( va( "switch index %d out of range", top->u.intValue ) );
			case VAR_STRING:
				caseValue = top->u.stringValue;
				SL_RemoveRefToString( top->u.stringValue );
				break;
			default:
				Scr_Error( va( "cannot switch on %s", var_typename[top->type] ) );
				break;
			}
			top--;
			if ( caseCount ) {
				do {
					if ( *(const unsigned int *)codePos == caseValue ) {
						codePos = *(const char * const *)( codePos + 4 );
						goto next_opcode;
					}
					codePos += SCR_SWITCH_ENTRY;
				} while ( --caseCount );
				if ( !*(const unsigned int *)( codePos - SCR_SWITCH_ENTRY ) ) {
					codePos = *(const char * const *)( codePos - 4 );
				}
			}
			goto next_opcode;

		case OP_EndSwitch:
			codePos += *(const short *)codePos * SCR_SWITCH_ENTRY + 2;
			goto next_opcode;

		case OP_Vector:
			top -= 2;
			CastVector2( top );
			goto next_opcode;

		case OP_NOP:
			goto next_opcode;

		case OP_DevBlockBegin:
			scrVmGlob_devCallStack[ scrVmGlob_funcCount ] = codePos;
			codePos = (const char *)SCR_DEV_PATCH_TABLE[ codePos - 1 - SCR_PROGRAM_BASE ];
			scrVmGlob_devOpcode[ scrVmGlob_funcCount ] = *codePos;
			codePos++;
			devDepth++;
			goto next_opcode;

		case OP_DevBlockEnd:
			codePos = scrVmGlob_devCallStack[ scrVmGlob_funcCount ];
			opcode = scrVmGlob_devOpcode[ scrVmGlob_funcCount ];
			scrVmGlob_devCallStack[ scrVmGlob_funcCount ] = NULL;
			devDepth--;
			goto interrupt_return;

		default:
		unmatching_types:
			if ( !scrVarPub_error_message ) {
				UnmatchingTypesError( top, top + 1 );
			}
			Scr_ErrorNoArg_m();
		}
		}
		VM_CATCH

		if ( scrVmPub_terminal_error ) {
			RuntimeError( codePos, scrVarPub_error_index, scrVarPub_error_message,
						  scrVmGlob_dialog_error_message );
		}

		switch ( opcode ) {
		case OP_EvalArrayRef:
		case OP_EvalArrayRefNoCreate:
			ClearVariableValue( scrVarPub_tempVariable );
			fieldValueId = scrVarPub_tempVariable;
		case OP_ClearArray:
			if ( scrVarPub_error_index < 0 ) {
				scrVarPub_error_index = 1;
			}
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			break;

		case OP_CastFieldObject:
			RemoveRefToValue__FP13VariableValue( top );
			ClearVariableValue( scrVarPub_tempVariable );
			fieldValueId = GetObject( scrVarPub_tempVariable );
			top--;
			break;

		case OP_SetLocal:
		case OP_SetLocalAndClear:
			VM_RELEASE_IN_PARAMS();
			top--;
		case OP_GetField:
		case OP_ClearField:
			scrVarPub_error_index = 0;
			codePos += 2;
			break;

		case OP_StoreRef:
			VM_RELEASE_IN_PARAMS();
			top--;
			scrVarPub_error_index = 0;
			break;

		case OP_CallBuiltin:
			if ( scrVarPub_error_index > 0 ) {
				int i = scrVarPub_error_index - 1;

				scrVarPub_error_index = scrVmPub_outparamcount - i;
			}
			codePos += sizeof( scrBuiltinFunc_t );
			VM_RELEASE_IN_PARAMS();
			top = scrVmPub_top + 1;
			top->type = VAR_UNDEFINED;
			break;

		case OP_CallBuiltinMethod:
			if ( scrVarPub_error_index > 0 ) {
				int i = scrVarPub_error_index - 2;

				scrVarPub_error_index = scrVmPub_outparamcount - i;
			} else if ( scrVarPub_error_index < 0 ) {
				scrVarPub_error_index = 1;
			}
			codePos += sizeof( scrBuiltinMethod_t );
			VM_RELEASE_IN_PARAMS();
			top = scrVmPub_top + 1;
			top->type = VAR_UNDEFINED;
			break;

		case OP_Inc:
		case OP_Dec:
			scrVarPub_error_index = 0;
			break;

		case OP_SizeOf:
			RemoveRefToValue__FP13VariableValue( top );
			top->type = VAR_UNDEFINED;
			break;

		case OP_EvalArray:
			RemoveRefToValue__FP13VariableValue( top );
			RemoveRefToValue__FP13VariableValue( top + 1 );
			top->type = VAR_UNDEFINED;
			break;

		case OP_CheckClearParams:
			do {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
			} while ( top->type != VAR_CODEPOS );
			break;

		case OP_CallFunction:
			codePos += 4;
			scrVmPub_outparamcount = *(const int *)codePos;
			codePos += 4;
			while ( scrVmPub_outparamcount ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
				scrVmPub_outparamcount--;
			}
			top--;
			top->type = VAR_UNDEFINED;
			break;

		case OP_MethodCallFunction:
			codePos += 4;
		case OP_CallPointer:
		case OP_MethodCallPointer:
			scrVmPub_outparamcount = *(const int *)codePos + 1;
			codePos += 4;
			while ( scrVmPub_outparamcount ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
				scrVmPub_outparamcount--;
			}
			top--;
			top->type = VAR_UNDEFINED;
			break;

		case OP_MethodThreadCallFunction:
			codePos += 4;
		case OP_ThreadCallPointer:
		case OP_MethodThreadCallPointer:
			scrVmPub_outparamcount = *(const int *)codePos + 1;
			codePos += 4;
			while ( scrVmPub_outparamcount ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
				scrVmPub_outparamcount--;
			}
			top++;
			top->type = VAR_UNDEFINED;
			break;

		case OP_Wait:
			top--;
			scrVarPub_error_index = 1;
			break;

		case OP_BitNot:
			RemoveRefToValue__FP13VariableValue( top );
			top->type = VAR_UNDEFINED;
			break;

		case OP_JumpOnFalse:
		case OP_JumpOnTrueBack:
		case OP_JumpOnFalseExpr:
		case OP_JumpOnTrueExpr:
			codePos += 4;
			top--;
			break;

		case OP_Vector:
			ClearVector( top );
			break;

		case OP_WaitTillMatch:
		case OP_WaitTill:
		case OP_EndOn:
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			break;

		case OP_Notify:
			while ( top->type != VAR_CODEPOS ) {
				RemoveRefToValue__FP13VariableValue( top );
				top--;
			}
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			break;

		case OP_Switch:
			RemoveRefToValue__FP13VariableValue( top );
			top--;
			codePos += caseCount * SCR_SWITCH_ENTRY;
			break;

		default:
			break;
		}

		RuntimeError( codePos, scrVarPub_error_index, scrVarPub_error_message,
					  scrVmGlob_dialog_error_message );
		scrVarPub_error_message = NULL;
		scrVmGlob_dialog_error_message = NULL;
		scrVarPub_error_index = 0;
		goto retry;
}

void VM_ArchiveStack( int count, const char *codePos, unsigned short thread,
					  unsigned short currentObject, VariableValue *stackBase,
					  unsigned int time ) {
	VariableStackBuffer    *buf;
	unsigned char          *out;
	VariableValue           value;
	int size;

	size = SCR_STACK_BUFFER_SIZE( count );
	buf = (VariableStackBuffer *)MT_Alloc( size, SCR_STACK_MT_TYPE );
	buf->thread = thread;
	AddRefToObject( currentObject );
	buf->valueCount = (unsigned short)count;
	buf->time = time;
	buf->codePos = codePos;
	out = buf->values;
	scrVmGlob_funcCount--;
	while ( count ) {
		count--;
		stackBase++;
		*out = (unsigned char)stackBase->type;
		if ( stackBase->type == VAR_CODEPOS ) {
			scrVmGlob_funcCount--;
		}
		out++;
		*(VariableUnion *)out = stackBase->u;
		out += 4;
	}
	value.type = VAR_STACK;
	value.u.pointerValue = buf;
	SetNewVariableValue( GetVariable( currentObject, SCR_NAME_STACK ), &value );
}

static void VM_TerminateStackInternal( unsigned short id, const VariableStackBuffer *buf ) {
	const unsigned char    *p;
	int                     count;
	unsigned short          thread;
	VariableUnion           u;
	unsigned char           type;

	RemoveVariable( id, SCR_NAME_STACK );
	RemoveRefToObject( id );

	count  = buf->valueCount;
	p      = (const unsigned char *)buf + SCR_STACK_ENTRY_SIZE * count + SCR_STACK_HEADER_SIZE;
	thread = buf->thread;
	KillThread( thread );
	RemoveRefToObject( thread );

	/* step back over the payload dword, then the type byte; the frame marker is the rarely taken else */
	while ( count ) {
		p -= 4;
		u = *(const VariableUnion *)p;
		p--;
		type = *p;
		count--;
		if ( type != VAR_CODEPOS ) {
			RemoveRefToValue( type, u );
		} else {
			p -= 4;
			u = *(const VariableUnion *)p;
			p--;
			count--;
			thread = u.halfword.lo;
			KillThread( thread );
			RemoveRefToObject( thread );
		}
	}

	MT_Free( (void *)buf, SCR_STACK_BUFFER_SIZE( buf->valueCount ) );
}

void VM_TerminateStack( unsigned short id ) {
	unsigned short child = FindVariable( id, SCR_NAME_STACK );

	if ( child != 0 ) {
		VM_TerminateStackInternal( id, (const VariableStackBuffer *)
								   GetVariableValueAddress( child )->u.pointerValue );
		return;
	}
	KillThread( id );
	RemoveRefToObject( id );
}

void VM_CancelNotify( unsigned short notifyListId, unsigned short startLocalId ) {
	unsigned short  name;
	unsigned short  waitRoot;
	unsigned short  bucket;

	name = GetThreadNotifyName( startLocalId );
	ClearThreadNotifyName( startLocalId );

	waitRoot = FindObject( FindVariable( notifyListId, SCR_NAME_NOTIFY_LIST ) );
	bucket   = FindObject( FindVariable( waitRoot, name ) );

	RemoveObjectVariable( bucket, startLocalId );

	if ( GetArraySize( bucket ) == 0 ) {
		RemoveVariable( waitRoot, name );
		if ( GetArraySize( waitRoot ) == 0 ) {
			RemoveVariable( notifyListId, SCR_NAME_NOTIFY_LIST );
		}
	}
}

void VM_Terminate( unsigned short id ) {
	unsigned short          self;
	unsigned short          bucket;
	VariableStackBuffer    *buf;
	unsigned short          stackChild;
	unsigned short          entry;
	unsigned int            time;

	stackChild = FindVariable( id, SCR_NAME_STACK );
	if ( stackChild == 0 ) {
		return;
	}
	buf  = (VariableStackBuffer *)GetVariableValueAddress( stackChild )->u.pointerValue;
	self = GetSelf( id );

	entry = FindObjectVariable( scrVarPub_pauseArrayId, self );
	if ( entry != 0 ) {
		bucket = FindObject( entry );
		entry = FindObjectVariable( bucket, id );
		if ( entry != 0 ) {
			VM_CancelNotify( GetVariableValueAddress( entry )->u.halfword.lo, id );
			AddRefToObject( id );
			RemoveObjectVariable( bucket, id );
			if ( GetArraySize( bucket ) == 0 ) {
				RemoveObjectVariable( scrVarPub_pauseArrayId, self );
			}
			VM_TerminateStackInternal( id, buf );
			return;
		}
	}

	{
		unsigned short timeBucket;

		time = buf->time;
		timeBucket = FindObject( FindVariable( scr_timeArrayId, time ) );
		AddRefToObject( id );
		RemoveObjectVariable( timeBucket, id );
		if ( GetArraySize( timeBucket ) == 0 && time != scrVarPub_time ) {
			RemoveVariable( scr_timeArrayId, time );
		}
		VM_TerminateStackInternal( id, buf );
	}
}

void VM_Notify( unsigned short objectId, unsigned short name, VariableValue *params ) {
	unsigned short          bucket;
	unsigned short          notifyListId;
	unsigned short          entry;
	unsigned short          thread;
	unsigned short          stackChild;
	VariableValue          *stackEntry;
	VariableStackBuffer    *buf;
	VariableStackBuffer    *grown;
	VariableValue          *p;
	VariableValue           archived;
	VariableValue           supplied;
	const unsigned char    *pat;
	unsigned char          *out;
	int                     size;
	int                     newCount;
	int                     len;
	int                     bufSize;
	unsigned short          self;
	unsigned short          pauseBucket;
	unsigned char           noParams;

	notifyListId = FindVariable( objectId, SCR_NAME_NOTIFY_LIST );
	if ( !notifyListId ) {
		return;
	}
	notifyListId = FindObject( notifyListId );

	bucket = FindVariable( notifyListId, name );
	if ( !bucket ) {
		return;
	}
	bucket = FindObject( bucket );
	AddRefToObject( bucket );

	for ( ;; ) {
		entry = FindNextSibling( bucket );
next:
		if ( !entry ) {
			break;
		}
		thread = GetVariableKeyObject( entry );
		self = GetSelf( thread );
		pauseBucket = FindObject( FindObjectVariable( scrVarPub_pauseArrayId, self ) );

		stackChild = FindVariable( thread, SCR_NAME_STACK );
		if ( !stackChild ) {
			ClearThreadNotifyName( thread );
			AddRefToObject( thread );
			RemoveObjectVariable( bucket, thread );
			if ( !GetArraySize( bucket ) ) {
				RemoveVariable( notifyListId, name );
				if ( !GetArraySize( notifyListId ) ) {
					RemoveVariable( objectId, SCR_NAME_NOTIFY_LIST );
				}
			}
			RemoveObjectVariable( pauseBucket, thread );
			if ( !GetArraySize( pauseBucket ) ) {
				RemoveObjectVariable( scrVarPub_pauseArrayId, self );
			}
			AddRefToObject( self );
			KillThread( thread );
			RemoveRefToObject( thread );
			VM_Terminate( self );
			RemoveRefToObject( self );
			continue;
		}

		stackEntry = GetVariableValueAddress( stackChild );
		buf = (VariableStackBuffer *)stackEntry->u.pointerValue;

		if ( buf->codePos[-1] == 79 ) {
			size = (signed char)buf->codePos[0];
			pat = buf->values + SCR_STACK_ENTRY_SIZE * ( buf->valueCount - size );

			for ( p = params; size; p-- ) {
				if ( p->type == VAR_CODEPOS ) {
					goto skip;
				}
				size--;
				archived.type = *pat;
				if ( archived.type == VAR_CODEPOS ) {
					break;
				}
				pat++;
				archived.u.intValue = *(const int *)pat;
				pat += 4;
				AddRefToValue__FP13VariableValue( &archived );

				supplied = *p;
				AddRefToValue__FP13VariableValue( &supplied );

				if ( !CheckEquality( &archived, &supplied ) ) {
					RuntimeError( buf->codePos,
								  (signed char)buf->codePos[0] - size + 2,
								  scrVarPub_error_message,
								  (char *)scrVmGlob_dialog_error_message );
					scrVarPub_error_message = NULL;
					scrVmGlob_dialog_error_message = NULL;
					goto skip;
				}
				if ( !archived.u.intValue ) {
					goto skip;
				}
			}
			buf->codePos++;
			noParams = 1;
		} else {
			noParams = params->type == VAR_CODEPOS;
		}

		ClearThreadNotifyName( thread );
		RemoveObjectVariable( bucket, thread );
		if ( !GetArraySize( bucket ) ) {
			RemoveVariable( notifyListId, name );
			if ( !GetArraySize( notifyListId ) ) {
				RemoveVariable( objectId, SCR_NAME_NOTIFY_LIST );
			}
		}

		buf->time = scrVarPub_time;
		GetObjectVariable( GetArray( GetVariable( scr_timeArrayId, scrVarPub_time ) ),
						   thread );

		RemoveObjectVariable( pauseBucket, thread );
		if ( !GetArraySize( pauseBucket ) ) {
			RemoveObjectVariable( scrVarPub_pauseArrayId, self );
		}

		if ( !noParams ) {
			size = buf->valueCount;
			p = params;
			newCount = size;
			do {
				newCount++;
				p--;
			} while ( p->type != VAR_CODEPOS );

			len = SCR_STACK_ENTRY_SIZE * size;
			bufSize = len + SCR_STACK_HEADER_SIZE;
			if ( !MT_Realloc( bufSize, SCR_STACK_BUFFER_SIZE( newCount ) ) ) {
				grown = (VariableStackBuffer *)MT_Alloc( SCR_STACK_BUFFER_SIZE( newCount ),
														 SCR_STACK_MT_TYPE );
				grown->time    = buf->time;
				grown->codePos = buf->codePos;
				grown->thread  = buf->thread;
				Com_Memcpy( grown->values, buf->values, len );
				MT_Free( buf, bufSize );
				buf = grown;
				stackEntry->u.pointerValue = buf;
			}
			buf->valueCount = (unsigned short)newCount;

			out = (unsigned char *)buf + bufSize;
			newCount -= size;
			do {
				p++;
				AddRefToValue__FP13VariableValue( p );
				*out = (unsigned char)p->type;
				out++;
				*(VariableUnion *)out = p->u;
				out += 4;
			} while ( --newCount );
		}
		continue;
skip:
		entry = FindNextSibling( entry );
		goto next;
	}

	RemoveRefToObject( bucket );
}

void Scr_NotifyId( unsigned short id, unsigned short name, unsigned int paramCount ) {
	VariableValue  *base;
	int             savedType;
	int             savedIn;

	while (scrVmPub_outparamcount) { VM_RELEASE_TOP(); --scrVmPub_top; --scrVmPub_outparamcount; }

	base    = scrVmPub_top - paramCount;
	paramCount = scrVmPub_inparamcount - paramCount;

	savedType  = base->type;
	base->type = VAR_CODEPOS;
	scrVmPub_inparamcount = 0;

	VM_Notify( id, name, scrVmPub_top );

	base->type = savedType;
	while ( scrVmPub_top != base ) {
		RemoveRefToValue__FP13VariableValue( scrVmPub_top );
		scrVmPub_top--;
	}
	scrVmPub_inparamcount = paramCount;
}

void Scr_NotifyNum( int entnum, int classnum, unsigned short name,
					unsigned int paramCount ) {
	VariableValue  *base;
	unsigned short  id;
	int             savedType;
	int             savedIn;

	while (scrVmPub_outparamcount) { VM_RELEASE_TOP(); --scrVmPub_top; --scrVmPub_outparamcount; }

	base    = scrVmPub_top - paramCount;
	paramCount = scrVmPub_inparamcount - paramCount;

	id = FindEntityId( entnum, classnum );
	if ( id != 0 ) {
		savedType  = base->type;
		base->type = VAR_CODEPOS;
		scrVmPub_inparamcount = 0;
		VM_Notify( id, name, scrVmPub_top );
		base->type = savedType;
	}

	while ( scrVmPub_top != base ) {
		RemoveRefToValue__FP13VariableValue( scrVmPub_top );
		scrVmPub_top--;
	}
	scrVmPub_inparamcount = paramCount;
}

void VM_TerminateNotifyList( unsigned short id ) {
	unsigned short  notifyListId;
	unsigned short  startLocalId;

	for ( ;; ) {
		notifyListId = FindVariable( id, SCR_NAME_NOTIFY_LIST );
		if ( !notifyListId ) {
			return;
		}
		notifyListId = FindObject( notifyListId );
		notifyListId = FindNextSibling( notifyListId );
		if ( !notifyListId ) {
			return;
		}
		notifyListId = FindObject( notifyListId );
		notifyListId = FindNextSibling( notifyListId );
		if ( !notifyListId ) {
			return;
		}
		startLocalId = GetVariableKeyObject( notifyListId );
		AddRefToObject( startLocalId );
		VM_TerminateStack( startLocalId );
	}
}

static void VM_TerminateTime( unsigned short bucketId ) {
	unsigned short          entry;
	unsigned short          thread;

	AddRefToObject( bucketId );

	while ( ( entry = FindNextSibling( bucketId ) ) != 0 ) {
		thread = GetVariableKeyObject( entry );
		AddRefToObject( thread );
		RemoveObjectVariable( bucketId, thread );
		VM_TerminateStack( thread );
	}

	RemoveRefToObject( bucketId );
}

void VM_Resume( unsigned short timeId ) {
	const char                 *pos;
	unsigned short              localId;
	unsigned short              startLocalId;
	unsigned short              id;
	const VariableStackBuffer  *stackValue;
	VariableValue              *top;
	const unsigned char        *buf;
	int                         size;
	unsigned short               owner = timeId;

	scrVmGlob_loopTick = Scr_ReadTsc();
	AddRefToObject( owner );

	while ( ( id = FindNextSibling( owner ) ) != 0 ) {
		startLocalId = GetVariableKeyObject( id );
		RemoveObjectVariable( owner, startLocalId );

		stackValue = (const VariableStackBuffer *)
			GetVariableValueAddress( FindVariable( startLocalId, SCR_NAME_STACK ) )->u.pointerValue;
		RemoveVariable( startLocalId, SCR_NAME_STACK );

		buf = stackValue->values;
		top = scrVmPub_stack;
		pos = stackValue->codePos;
		size = stackValue->valueCount;
		localId = stackValue->thread;

		while ( size ) {
			top++;
			top->type = *buf;
			buf++;
			size--;
			top->u.codePosValue = *(const char * const *)buf;
			buf += 4;
			if ( top->type == VAR_CODEPOS ) {
				scrVmGlob_callStack[scrVmGlob_funcCount] = top->u.codePosValue;
				scrVmGlob_funcCount++;
			}
		}
		scrVmGlob_callStack[scrVmGlob_funcCount] = pos;
		scrVmGlob_funcCount++;

		MT_Free( (void *)stackValue, SCR_STACK_BUFFER_SIZE( stackValue->valueCount ) );

		goto check_self;

	kill_thread:
		KillThread( localId );
		RemoveRefToObject( localId );

		while ( top->type != VAR_CODEPOS ) {
			RemoveRefToValue__FP13VariableValue( top );
			top--;
		}
		scrVmGlob_funcCount--;
		if ( top == scrVmPub_stack ) {
			goto next_time;
		}
		top--;
		localId = top->u.halfword.lo;
		top--;
		goto kill_thread;

	check_self:
		if ( !IsFieldObject( GetSelf( localId ) ) ) {
			goto kill_thread;
		}
		RemoveRefToObject( VM_Execute( top, pos, localId, startLocalId, scrVmPub_stack ) );
		RemoveRefToValue__FP13VariableValue( &scrVmPub_stack[1] );
	next_time:
		;
	}

	RemoveRefToObject( owner );
	ClearVariableValue( scrVarPub_tempVariable );
}

static void IncInParam( void ) {
	while ( scrVmPub_outparamcount != 0 ) {
		RemoveRefToValue__FP13VariableValue( scrVmPub_top );
		scrVmPub_top--;
		scrVmPub_outparamcount--;
	}

	scrVmPub_top++;
	scrVmPub_inparamcount++;

	if ( scrVmPub_top > scrVmPub_maxstack ) {
		Com_Error( ERR_DROP, "\x15Internal script stack overflow" );
	}

}

unsigned short VM_execute( unsigned short self, const char *codePos, int paramCount ) {
	VariableValue  *base;
	unsigned short  thread;
	int             savedIn;
	int             savedType;

	while (scrVmPub_outparamcount) { VM_RELEASE_TOP(); --scrVmPub_top; --scrVmPub_outparamcount; }

	base    = scrVmPub_top - paramCount;
	savedIn = scrVmPub_inparamcount - paramCount;

	AddRefToObject( self );
	thread = AllocThread( self );

	if (scrVmGlob_funcCount < SCR_VM_MAX_CALL_DEPTH) {
	scrVmGlob_callStack[ scrVmGlob_funcCount ] = codePos;
	scrVmGlob_funcCount++;

	savedType  = base->type;
	base->type = VAR_CODEPOS;
	scrVmPub_inparamcount = 0;

	thread = VM_Execute( scrVmPub_top, codePos, thread, thread, base );

	base->type = savedType;
	scrVmPub_top = base + 1;
	scrVmPub_inparamcount = savedIn + 1;
	ClearVariableValue( scrVarPub_tempVariable );
	return thread;

	} else {
		KillThread( thread );
		scrVmPub_inparamcount = savedIn + 1;
		while ( savedIn ) {
			RemoveRefToValue__FP13VariableValue( scrVmPub_top );
			--savedIn;
			scrVmPub_top--;
		}
		scrVmPub_top++;
		scrVmPub_top->type = VAR_UNDEFINED;
		RuntimeError( codePos, 0, "script stack overflow (too many embedded function calls)", NULL );
		return thread;

	}
}

unsigned short Scr_ExecThread( int posOffset, int paramCount ) {
	unsigned short thread;

	if ( scrVmGlob_funcCount == 0 ) {
		scrVmGlob_loopTick = Scr_ReadTsc();
	}
	Scr_IsInOpcodeMemory( SCR_PROGRAM_BASE + posOffset );
	thread = VM_execute( scrVarPub_levelId, SCR_PROGRAM_BASE + posOffset, paramCount );
	RemoveRefToValue__FP13VariableValue( scrVmPub_top );
	scrVmPub_top->type = VAR_UNDEFINED;
	scrVmPub_top--;
	scrVmPub_inparamcount--;
	return thread;
}

unsigned short Scr_ExecEntThreadNum( int entnum, int classnum, int posOffset,
									 int paramCount ) {
	unsigned short thread;
	unsigned short entityId;

	if ( scrVmGlob_funcCount == 0 ) {
		scrVmGlob_loopTick = Scr_ReadTsc();
	}
	Scr_IsInOpcodeMemory( SCR_PROGRAM_BASE + posOffset );
	thread = VM_execute( Scr_GetEntityId(entnum,classnum), SCR_PROGRAM_BASE + posOffset, paramCount );
	RemoveRefToValue__FP13VariableValue( scrVmPub_top );
	scrVmPub_top->type = VAR_UNDEFINED;
	scrVmPub_top--;
	scrVmPub_inparamcount--;
	return thread;
}

void Scr_AddExecThread( int posOffset, int paramCount ) {
	unsigned short thread;

	if ( scrVmGlob_funcCount == 0 ) {
		scrVmGlob_loopTick = Scr_ReadTsc();
	}
	Scr_IsInOpcodeMemory( SCR_PROGRAM_BASE + posOffset );
	RemoveRefToObject( VM_execute( scrVarPub_levelId, SCR_PROGRAM_BASE + posOffset, paramCount ) );
}

void Scr_AddExecEntThreadNum( int entnum, int classnum, int posOffset, int paramCount ) {
	unsigned short thread;
	unsigned short entityId;

	if ( scrVmGlob_funcCount == 0 ) {
		scrVmGlob_loopTick = Scr_ReadTsc();
	}
	Scr_IsInOpcodeMemory( SCR_PROGRAM_BASE + posOffset );
	RemoveRefToObject( VM_execute( Scr_GetEntityId(entnum,classnum), SCR_PROGRAM_BASE + posOffset, paramCount ) );
}

void Scr_FreeThread( unsigned short thread ) {
	RemoveRefToObject( thread );
}

static void VM_SetTime( void ) {
	unsigned short child;

	if ( scr_timeArrayId == 0 ) {
		return;
	}
	child = FindVariable( scr_timeArrayId, scrVarPub_time );
	if ( child == 0 ) {
		return;
	}
	VM_Resume( FindObject( child ) );
	SafeRemoveVariable( scr_timeArrayId, scrVarPub_time );
}

void Scr_InitSystem( int unused, int time ) {
	scr_timeArrayId = AllocObject();
	scrVarPub_pauseArrayId = Scr_AllocArray();
	scrVarPub_levelId = AllocObject();
	scrVarPub_animId = AllocObject();

	scrVarPub_time = (unsigned int)time & SCR_TIME_MASK;
}

void Scr_ShutdownSystem( void ) {
	unsigned short  id;

	for ( id = FindNextSibling( scr_timeArrayId ); id; id = FindNextSibling( id ) ) {
		VM_TerminateTime( FindObject( id ) );
	}

	while ( ( id = FindNextSibling( scrVarPub_pauseArrayId ) ) != 0 ) {
		unsigned short self;

		id = FindNextSibling( FindObject( id ) );
		self = GetVariableValueAddress( id )->u.halfword.lo;
		AddRefToObject( self );
		VM_TerminateNotifyList( self );
		RemoveRefToObject( self );
	}

	ClearObject( scrVarPub_levelId );
	RemoveRefToObject( scrVarPub_levelId );
	scrVarPub_levelId = 0;

	ClearObject( scrVarPub_animId );
	RemoveRefToObject( scrVarPub_animId );
	scrVarPub_animId = 0;

	ClearObject( scr_timeArrayId );
	RemoveRefToObject( scr_timeArrayId );
	scr_timeArrayId = 0;

	RemoveRefToObject( scrVarPub_pauseArrayId );
	scrVarPub_pauseArrayId = 0;
}

qboolean Scr_IsSystemActive( void ) {
	return scr_timeArrayId != 0 ? qtrue : qfalse;
}

int Scr_GetBool( unsigned int index ) SCR_RAISES {
	VariableValue *v;

	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		v = scrVmPub_top - index;
		if ( v->type == VAR_INTEGER ) {
			return v->u.intValue != 0;
		}
		if ( CastBool( v ) ) {
			return ( scrVmPub_top - index )->u.intValue;
		}
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return 0;
}

int Scr_GetInt( unsigned int index ) SCR_RAISES {
	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		if ( CastInt( scrVmPub_top - index ) ) {
			return ( scrVmPub_top - index )->u.intValue;
		}
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return 0;
}

scr_anim_t Scr_GetAnim( unsigned int index, void **tree ) SCR_RAISES {
	VariableValue  *value;
	scr_anim_t      anim;

	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		value = scrVmPub_top - index;
		if ( value->type == VAR_ANIMATION ) {
			memcpy( &anim, &value->u, sizeof( anim ) );
			if ( !tree || (void *)Scr_GetAnims( anim.tree ) == (void *)XAnimRuntimeTreeSourceTree( tree ) ) {
				return anim;
			}
			scrVarPub_error_message = va(
				"anim '%s' in animtree '%s' does not belong to the entity's animtree '%s'",
				XAnimGetAnimName( (void *)Scr_GetAnims( anim.tree ), anim.index ),
				XAnimGetAnimTreeDebugName_m( (void *)Scr_GetAnims( anim.tree ) ),
				XAnimGetAnimTreeDebugName_m( (void *)XAnimRuntimeTreeSourceTree( tree ) ) );
		} else {
			scrVarPub_error_message = va( "cannot cast %s to anim", var_typename[value->type] );
		}
		RemoveRefToValue__FP13VariableValue( scrVmPub_top - index );
		( scrVmPub_top - index )->type = VAR_UNDEFINED;
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	anim.index = 0;
	anim.tree = 0;
	return anim;
}

scr_animtree_t Scr_GetAnimTree( unsigned int index ) SCR_RAISES {
	VariableValue  *value;
	int             type;
	scr_animtree_t  result;

	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		value = scrVmPub_top - index;
		type = value->type;
		if ( type == VAR_INTEGER ) {
			if ( value->u.uintValue <= (unsigned int)scrAnimPub_treeCount[ xanim_activePoolSlot ] ) {
				result = ( (scr_animtree_pool_t *)scrAnimPub_trees )[ xanim_activePoolSlot ][ value->u.intValue ];
				if ( result.anims ) {
					return result;
				}
			}
			scrVarPub_error_message = "bad anim tree";
		} else {
			scrVarPub_error_message = va( "cannot cast %s to animtree", var_typename[type] );
		}
		RemoveRefToValue__FP13VariableValue( scrVmPub_top - index );
		( scrVmPub_top - index )->type = VAR_UNDEFINED;
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return ( (scr_animtree_pool_t *)scrAnimPub_trees )[ xanim_activePoolSlot ][0];
}

float Scr_GetFloat( unsigned int index ) SCR_RAISES {
	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		if ( CastFloat( scrVmPub_top - index ) ) {
			return ( scrVmPub_top - index )->u.floatValue;
		}
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return 0.0f;
}

unsigned short Scr_GetConstString( unsigned int index ) SCR_RAISES {
	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		if ( CastString( scrVmPub_top - index ) ) {
			return ( scrVmPub_top - index )->u.stringValue;
		}
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return 0;
}

const char *Scr_GetString( unsigned int index ) SCR_RAISES {
	return SL_ConvertToString( Scr_GetConstString( index ) );
}

const char *Scr_GetDebugString( unsigned int index ) SCR_RAISES {
	VariableValue  *value;
	int             type;
	const char     *typeName;
	scr_anim_t      anim;

	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		value = scrVmPub_top - index;
		type  = value->type;
		typeName = var_typename[ type != VAR_OBJECT ? type : GetVarType( value->u.halfword.lo ) ];

		if ( CastString( scrVmPub_top - index ) ) {
			return SL_ConvertToString( ( scrVmPub_top - index )->u.stringValue );
		}

		scrVarPub_error_message = NULL;
		scrVmGlob_dialog_error_message = NULL;
		scrVarPub_error_index = 0;

		if ( type == VAR_ANIMATION ) {
			memcpy( &anim, &( scrVmPub_top - index )->u, sizeof( anim ) );
			return XAnimGetAnimName( (void *)Scr_GetAnims( anim.tree ), anim.index );
		}
		if ( type == VAR_ISTRING ) {
			return SL_ConvertToString( ( scrVmPub_top - index )->u.stringValue );
		}
		return typeName;
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return NULL;
}

unsigned short Scr_GetConstIString( unsigned int index ) SCR_RAISES {
	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		if ( CastIString( scrVmPub_top - index ) ) {
			return ( scrVmPub_top - index )->u.stringValue;
		}
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return 0;
}

const char *Scr_GetIString( unsigned int index ) SCR_RAISES {
	return SL_ConvertToString( Scr_GetConstIString( index ) );
}

void Scr_GetVector( unsigned int index, float *vectorValue ) SCR_RAISES {
	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		if ( CastVector( scrVmPub_top - index ) ) {
			VectorCopy( ( scrVmPub_top - index )->u.vectorValue, vectorValue );
			return;
		}
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
}

int Scr_GetFunc(unsigned int index) SCR_RAISES {
 if(index < (unsigned int)scrVmPub_outparamcount) {
  if((scrVmPub_top-index)->type==VAR_FUNCTION) return (int)((scrVmPub_top-index)->u.codePosValue-SCR_PROGRAM_BASE);
  scrVarPub_error_message="not a function";
  scrVarPub_error_index=index+1;
  Scr_ErrorNoArg_m();
 }
 Scr_Error(va("parameter %d does not exist",index+1));
 return 0;
}

int Scr_GetEntityNum( unsigned int index, unsigned int *classnum ) SCR_RAISES {
	unsigned short id;

	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		if ( CastPointer( scrVmPub_top - index ) ) {
			id = ( scrVmPub_top - index )->u.halfword.lo;
			if ( GetVarType( id ) == VAR_ENTITY ) {
				*classnum = GetEntityType( id );
				return GetEntnum( id );
			}
			scrVarPub_error_message = va( "cannot cast %s to entity", var_typename[ GetVarType( id ) ] );
		}
		scrVarPub_error_index = index + 1;
		Scr_ErrorNoArg_m();
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return 0;
}

int Scr_GetType(unsigned int index) SCR_RAISES {
 if(index < (unsigned int)scrVmPub_outparamcount) return (scrVmPub_top-index)->type;
 Scr_Error(va("parameter %d does not exist",index+1));
 return 0;
}

int Scr_GetPointerType( unsigned int index ) SCR_RAISES {
	if ( index < (unsigned int)scrVmPub_outparamcount ) {
		if ( ( scrVmPub_top - index )->type == VAR_OBJECT ) {
			return GetVarType( ( scrVmPub_top - index )->u.halfword.lo );
		}
		Scr_Error( va( "parameter %d is not a pointer", index + 1 ) );
	}
	Scr_Error( va( "parameter %d does not exist", index + 1 ) );
	return 0;
}

int Scr_GetNumParam( void ) {
	return scrVmPub_outparamcount;
}

void Scr_AddBool( qboolean value ) {
	IncInParam();
	scrVmPub_top->type = VAR_INTEGER;
	scrVmPub_top->u.intValue = value;
}

void Scr_AddInt( int value ) {
	IncInParam();
	scrVmPub_top->type = VAR_INTEGER;
	scrVmPub_top->u.intValue = value;
}

void Scr_AddFloat( float value ) {
	IncInParam();
	scrVmPub_top->type = VAR_FLOAT;
	scrVmPub_top->u.floatValue = value;
}

void Scr_AddAnim( unsigned int value ) {
	IncInParam();
	scrVmPub_top->type = VAR_ANIMATION;
	scrVmPub_top->u.uintValue = value;
}

void Scr_AddUndefined( void ) {
	IncInParam();
	scrVmPub_top->type = VAR_UNDEFINED;
}

void Scr_AddObject( unsigned short id ) {
	IncInParam();
	scrVmPub_top->type = VAR_OBJECT;
	scrVmPub_top->u.halfword.lo = id;
	AddRefToObject( id );
}

void Scr_AddEntityNum( int entnum, int classnum ) {
	unsigned short id = Scr_GetEntityId( entnum, classnum );

	IncInParam();
	scrVmPub_top->type = VAR_OBJECT;
	scrVmPub_top->u.halfword.lo = id;
	AddRefToObject( id );
}

void Scr_AddStruct( void ) {
	unsigned short          id = AllocObject();

	Scr_AddObject( id );
	RemoveRefToObject( id );
}

void Scr_AddString( const char *text ) {
	IncInParam();
	scrVmPub_top->type = VAR_STRING;
	scrVmPub_top->u.stringValue = SL_GetString( text, 0 );
}

void Scr_AddIString( const char *text ) {
	IncInParam();
	scrVmPub_top->type = VAR_ISTRING;
	scrVmPub_top->u.stringValue = SL_GetString( text, 0 );
}

void Scr_AddConstString( unsigned short handle ) {
	IncInParam();
	scrVmPub_top->type = VAR_STRING;
	scrVmPub_top->u.stringValue = handle;
	SL_AddRefToString( handle );
}

void Scr_AddVector( const float *v ) {
	IncInParam();
	scrVmPub_top->type = VAR_VECTOR;
	scrVmPub_top->u.vectorValue = AllocVector__FPCf( v );
}

void Scr_MakeArray( void ) {
	IncInParam();
	scrVmPub_top->type = VAR_OBJECT;
	scrVmPub_top->u.halfword.lo = Scr_AllocArray();
}

void Scr_AddArray( void ) {
	unsigned short  id;

	scrVmPub_top--;
	scrVmPub_inparamcount--;

	id = GetArrayVariable( scrVmPub_top->u.halfword.lo, GetArraySize( scrVmPub_top->u.halfword.lo ) );
	SetNewVariableValue( id, scrVmPub_top + 1 );
}

void Scr_AddArrayStringIndexed( unsigned short name ) {
	unsigned short id;

	scrVmPub_top--;
	scrVmPub_inparamcount--;
	id = GetVariable( scrVmPub_top->u.halfword.lo, name );
	SetNewVariableValue( id, scrVmPub_top + 1 );
}

void Scr_Error( const char *error ) SCR_RAISES {
	scrVarPub_error_message = error;
	Scr_ErrorNoArg_m();
}

void Scr_ErrorWithDialogMessage( const char *error, const char *dialogError ) SCR_RAISES {
	scrVarPub_error_message = error;
	scrVmGlob_dialog_error_message = dialogError;
	Scr_ErrorNoArg_m();
}

void Scr_TerminalError( const char *error ) SCR_RAISES {
	Scr_DumpScriptThreads();
	Scr_DumpScriptVariables();
	scrVmPub_terminal_error = 1;
	Scr_Error( error );
}

void Scr_ParamError( unsigned int index, const char *error ) SCR_RAISES {
	scrVarPub_error_index = index + 1;
	Scr_Error( error );
}

void Scr_ObjectError( const char *error ) SCR_RAISES {
	scrVarPub_error_index = -1;
	Scr_Error( error );
}

__declspec(noinline) void SetEntityFieldValue__FUiiiP13VariableValue( unsigned int classnum, int entnum,
												 int offset, VariableValue *value ) {
	scrVmPub_outparamcount = 1;
	scrVmPub_top = value;

	Scr_SetObjectField( classnum, entnum, offset );

	while ( scrVmPub_outparamcount ) {
		RemoveRefToValue__FP13VariableValue( scrVmPub_top );
		--scrVmPub_top;
		--scrVmPub_outparamcount;
	}
}

void GetEntityFieldValue__FUiiiP13VariableValue( unsigned int classnum, int entnum,
												 int offset, VariableValue *value ) {
	scrVmPub_top = value - 1;
	value->type = VAR_UNDEFINED;

	Scr_GetObjectField( classnum, entnum, offset );

	scrVmPub_inparamcount = 0;
}

void Scr_SetDynamicEntityField( int entnum, int classnum, unsigned short name ) {
	unsigned short entityId = Scr_GetEntityId( entnum, classnum );
	unsigned short id = GetVariableField( entityId, name );

	SetVariableFieldValue( id, scrVmPub_top );
	scrVmPub_top--;
	scrVmPub_inparamcount = 0;
}

void Scr_SetTime(int time) {
 unsigned short child;
 time &= 0xFFFFFF;
 if((int)((unsigned int)time-scrVarPub_time)>0) {
  do {
   if(scr_timeArrayId != 0) {
    child=FindVariable(scr_timeArrayId,scrVarPub_time);
    if(child != 0) {
     VM_Resume(FindObject(child));
     SafeRemoveVariable(scr_timeArrayId,scrVarPub_time);
    }
   }
   ++scrVarPub_time;
   scrVarPub_time &= 0xFFFFFF;
  } while(scrVarPub_time != (unsigned int)time);
 } else scrVarPub_time=(unsigned int)time;
}

void Scr_RunCurrentThreads( void ) {
	VM_SetTime();
}

void Scr_ResetTimeout( void ) {
	scrVmGlob_loopTick = Scr_ReadTsc();
}

unsigned short VM_ConcatenateStrings( VariableValue *values ) {
	unsigned int    len;
	const char     *a = SL_ConvertToString( values[0].u.stringValue );
	const char     *b = SL_ConvertToString( values[1].u.stringValue );
	unsigned int    la = (unsigned int)strlen( a );
	char           *buffer;

	len = (unsigned int)strlen( b ) + la + 1;
	buffer = (char *)_alloca( len );

	strcpy( buffer, a );
	strcpy( buffer + la, b );
	return SL_GetStringOfLen( buffer, 0, len, SCR_STRING_MT_TYPE );
}

#ifdef __cplusplus
}
#endif
