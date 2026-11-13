//===========================================================================
// bg_animation.c
//
//	Incorporates several elements related to the new flexible animation system.
//
//	This includes scripting elements, support routines for new animation set
//	reference system and other bits and pieces.
//
//	animation_t flags beyond bg_public.h's ANIMFL_*: 0x001 the animation came
//	from the runtime anim list, 0x100 there is no animation behind this index.
//
//===========================================================================

#define DECL_ORDER_BG
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>

#include "g_public.h"
#include "bg_public.h"

void QDECL Com_Error( int level, const char *fmt, ... );
void Com_BeginParseSession( const char *name );
void Com_EndParseSession( void );
int Com_GetCurrentParseLine( void );
char *Com_Parse( char **data_p );
char *Com_ParseExt( char **data_p, qboolean allowLineBreaks );
// parse through Com_Parse / Com_ParseOnLine, not Com_ParseExt: only the
// wrappers consume a token pushed back by Com_UngetToken
char *Com_ParseOnLine( char **data_p );
void Com_UngetToken( void );
void Com_BitSet( int array[], int bitNum );
void QDECL Com_Printf( const char *fmt, ... );
int Q_stricmp( const char *s1, const char *s2 );
int Q_strncmp( const char *s1, const char *s2, int n );
void Q_strcat( char *dest, int size, const char *src );
void Q_strncpyz( char *dest, const char *src, int destsize );
float AngleMod( float a );
float AngleNormalize360( float angle );
float AngleSubtract( float a1, float a2 );
void AnglesSubtract( vec3_t v1, vec3_t v2, vec3_t v3 );
float AngleNormalize180( float angle );
vec_t Distance( const vec3_t p1, const vec3_t p2 );

int trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode );
void trap_FS_Read( void *buffer, int len, fileHandle_t f );
void trap_FS_FCloseFile( fileHandle_t f );
int trap_XAnimIsPrimitive( scr_anim_t anim );
int trap_XAnimIsLooped( scr_anim_t anim );
const char *trap_XAnimGetAnimName( scr_anim_t anim );
int trap_XAnimGetLength( void *tree, unsigned short animIndex );
int trap_XAnimGetAnimTreeSize( void *tree );
void trap_XAnimGetRelDelta( scr_anim_t anim, float *deltaRot, float *deltaMove,
							float startTime, float endTime );
// the scr_anim_t traps take the handle by value; ClearGoalWeight and SetTime
// take the anim index
float trap_XAnimGetTime( void *tree, scr_anim_t anim );
float trap_XAnimGetWeight( void *tree, scr_anim_t anim );
void trap_XAnimSetAnimRate( void *tree, scr_anim_t anim, float rate );
void trap_XAnimClearGoalWeight( void *tree, scr_anim_t anim, float goalWeight );
void trap_XAnimSetTime( void *tree, scr_anim_t anim, float time );

// XModelGet doesn't exist on the client, and the client's DObjCreate takes no
// scrNotifyId; qhandle_t is cg_public.h's, so trap_R_RegisterModel returns int here
void *trap_XModelGet( const char *name );
void trap_DObjCreate( void *models, unsigned short modelCount, void *tree,
					  int handle, unsigned short scrNotifyId );
void trap_SafeDObjFree( int handle, unsigned int releaseTree );
qboolean trap_DObjExists( gentity_t *ent );
void *trap_XAnimCreateTree( void *anims );

#define BG_DEAD_STATEMENTS() \
	{ \
		int dead; \
		dead = bg_debugAnim.integer; \
		dead = bg_debugAnim.integer + 7; \
		dead = bg_debugAnim.integer + 14; \
	}

#define BG_ANIM_HANDLE(anim) (anim)
#define BG_ANIM_KNOB_HANDLE(anim) (anim)
void trap_XAnimSetCompleteGoalWeight( void *tree, scr_anim_t anim, float goalWeight,
									  float goalTime, float rate, unsigned short notifyIndex,
									  int notifyFlags );
void trap_XAnimSetCompleteGoalWeightKnobAll( void *tree, scr_anim_t anim,
											 scr_anim_t childAnim, float goalWeight,
											 float goalTime, float rate,
											 unsigned short notifyIndex, int notifyFlags );

qboolean G_DObjSetLocalTag( gentity_t *ent, int *partBits, const char *tagName,
							const vec3_t origin, const vec3_t angles );
qboolean G_DObjSetControlTagAngles( gentity_t *ent, int *partBits, const char *tagName,
									const vec3_t angles );

#define BG_DOBJ_PARM                gentity_t *ent
#define BG_DObjSetLocalTag          G_DObjSetLocalTag
#define BG_DObjSetControlTagAngles  G_DObjSetControlTagAngles
#define BG_DOBJ                     ent

// the script import forwarders (g_scr_imports_lnxded.c); these names are functions on Linux
int Scr_GetAnimsIndex( int anims );
void Scr_FindAnim( const char *treeName, const char *animName, scr_anim_t *anim );
scr_animtree_t Scr_FindAnimTree( const char *treeName );

// animation clock, written by G_InitGame and G_RunFrame
#ifdef GAMEDLL
bgGameClock_t bg;
#else
int bgs_time;
int bgs_animTime;
int bgs_frametime;
#endif

extern vmCvar_t bg_debugAnim;
extern vmCvar_t bg_swingSpeed;

// all the animation state; G_InitGame clears it in one go
bgs_t bgs;

// the pair of movetype bits every "is this player on a ladder" test uses
#define ANIM_MT_CLIMBING_MASK       ( ( 1 << ANIM_MT_CLIMBUP ) | ( 1 << ANIM_MT_CLIMBDOWN ) )

// one entry of the runtime animation list BG_AnimParseAnimScript is handed;
// file-private, so the callers outside this file pass it as void *
typedef struct animScriptAnim_t
{
	scr_anim_t anim;
	int hash;
	char name[64];
} animScriptAnim_t;

void BG_UpdateConditionValue( int client, int condition, int value, qboolean checkConversion );

#define MAX_ANIM_DEFINES 16

// this is used globally within this file to reduce redundant params
static animScriptData_t *globalScriptData = NULL;

static char *globalFilename = "mp/playeranim.script";   // to prevent redundant params
static qboolean animScriptLoaded = qfalse;

// these are used globally during script parsing
static int numDefines[NUM_ANIM_CONDITIONS];
static char defineStrings[10000];                                       // stores the actual strings
static int defineStringsOffset;
static animStringItem_t defineStr[NUM_ANIM_CONDITIONS][MAX_ANIM_DEFINES];
static int defineBits[NUM_ANIM_CONDITIONS][MAX_ANIM_DEFINES][2];

static scriptAnimMoveTypes_t parseMovetype;
static int parseEvent;
static animScriptAnim_t *globalAnims;
static int *globalNumAnims;
static char globalScriptText[100000];

animStringItem_t weaponStrings[MAX_WEAPONS];
qboolean weaponStringsInited = qfalse;

animStringItem_t animStateStr[] =
{
	{"RELAXED", -1},
	{"QUERY", -1},
	{"ALERT", -1},
	{"COMBAT", -1},

	{NULL, -1},
};

static animStringItem_t animMoveTypesStr[] =
{
	{"** UNUSED **", -1},
	{"IDLE", -1},
	{"IDLECR", -1},
	{"IDLEPRONE", -1},
	{"WALK", -1},
	{"WALKBK", -1},
	{"WALKCR", -1},
	{"WALKCRBK", -1},
	{"WALKPRONE", -1},
	{"WALKPRONEBK", -1},
	{"RUN", -1},
	{"RUNBK", -1},
	{"RUNCR", -1},
	{"RUNCRBK", -1},
	{"TURNRIGHT", -1},
	{"TURNLEFT", -1},
	{"CLIMBUP", -1},
	{"CLIMBDOWN", -1},

	{NULL, -1},
};

static animStringItem_t animEventTypesStr[] =
{
	{"PAIN", -1},
	{"DEATH", -1},
	{"FIREWEAPON", -1},
	{"JUMP", -1},
	{"JUMPBK", -1},
	{"LAND", -1},
	{"DROPWEAPON", -1},
	{"RAISEWEAPON", -1},
	{"CLIMBMOUNT", -1},
	{"CLIMBDISMOUNT", -1},
	{"RELOAD", -1},
	{"CROUCH_TO_PRONE", -1},
	{"PRONE_TO_CROUCH", -1},
	{"MELEEATTACK", -1},

	{NULL, -1},
};

animStringItem_t animBodyPartsStr[] =
{
	{"** UNUSED **", -1},
	{"LEGS", -1},
	{"TORSO", -1},
	{"BOTH", -1},

	{NULL, -1},
};

//------------------------------------------------------------
// conditions

static animStringItem_t animConditionPositionsStr[] =
{
	{"** UNUSED **", -1},
	{"BEHIND", -1},
	{"INFRONT", -1},
	{"RIGHT", -1},
	{"LEFT", -1},

	{NULL, -1},
};

static animStringItem_t animConditionMountedStr[] =
{
	{"** UNUSED **", -1},
	{"MG42", -1},

	{NULL, -1},
};

// the weapon classes, as the animation script spells them
animStringItem_t animWeaponClassStr[] =
{
	{"RIFLE", -1},
	{"MG", -1},
	{"SMG", -1},
	{"PISTOL", -1},
	{"GRENADE", -1},
	{"ROCKETLAUNCHER", -1},
	{"TURRET", -1},
	{"NON-PLAYER", -1},

	{NULL, -1},
};

animStringItem_t animWeaponPositionStr[] =
{
	{"HIP", -1},
	{"ADS", -1},

	{NULL, -1},
};

animStringItem_t animStrafeStateStr[] =
{
	{"NOT", -1},
	{"LEFT", -1},
	{"RIGHT", -1},

	{NULL, -1},
};

typedef struct animConditionTable_t
{
	animScriptConditionTypes_t type;
	animStringItem_t            *values;
} animConditionTable_t;

static animStringItem_t animConditionsStr[] =
{
	{"WEAPONS", -1},
	{"WEAPONCLASS", -1},
	{"MOUNTED", -1},
	{"MOVETYPE", -1},
	{"UNDERHAND", -1},
	{"CROUCHING", -1},
	{"FIRING", -1},
	{"WEAPON_POSITION", -1},
	{"STRAFING", -1},

	{NULL, -1},
};

static animConditionTable_t animConditionsTable[] =
{
	{ANIM_CONDTYPE_BITFLAGS,        weaponStrings},
	{ANIM_CONDTYPE_BITFLAGS,        animWeaponClassStr},
	{ANIM_CONDTYPE_VALUE,           animConditionMountedStr},
	{ANIM_CONDTYPE_BITFLAGS,        animMoveTypesStr},
	{ANIM_CONDTYPE_VALUE,           NULL},
	{ANIM_CONDTYPE_VALUE,           NULL},
	{ANIM_CONDTYPE_VALUE,           NULL},
	{ANIM_CONDTYPE_VALUE,           animWeaponPositionStr},
	{ANIM_CONDTYPE_VALUE,           animStrafeStateStr},
};

//------------------------------------------------------------

/*
================
BG_StringHashValue

  return a hash value for the given string
================
*/
static int BG_StringHashValue( const char *fname ) {
	int i;
	int hash;
	char letter;

	hash = 0;
	i = 0;
	while ( fname[i] != '\0' ) {
		letter = tolower( fname[i] );
		hash += (int)( letter ) * ( i + 119 );
		i++;
	}
	if ( hash == -1 ) {
		hash = 0;   // never return -1
	}
	return hash;
}

/*
=================
BG_AnimParseError
=================
*/
void QDECL BG_AnimParseError( const char *msg, ... ) {
	va_list argptr;
	char text[1024];

	va_start( argptr, msg );
	vsprintf( text, msg, argptr );
	va_end( argptr );

	if ( globalFilename ) {
		Com_Error( ERR_DROP, "\x15" "%s: (%s, line %i)", text, globalFilename, Com_GetCurrentParseLine() + 1 );
	} else {
		Com_Error( ERR_DROP, "\x15" "%s", text );
	}
}

/*
=================
BG_AnimationIndexForString

  With a runtime animation list attached -- the first parse, from
  GScr_LoadScripts -- the name is registered into it on demand; without one,
  which is the BG_FinalizePlayerAnims re-parse, the script data's own animation
  table is the only source and an unknown name is a parse error.
=================
*/
int BG_AnimationIndexForString( char *string ) {
	int i, hash;
	animation_t *anim;
	animScriptAnim_t *newAnim;

	if ( !globalAnims ) {
		hash = BG_StringHashValue( string );
		for ( i = 0, anim = globalScriptData->animations; i < globalScriptData->numAnimations; i++, anim++ ) {
			if ( hash == anim->hash && !Q_stricmp( string, anim->name ) ) {
				return i;
			}
		}

		BG_AnimParseError( "BG_AnimationIndexForString: unknown player animation '%s'", string );
	} else {
		hash = BG_StringHashValue( string );
		for ( i = 0, newAnim = globalAnims; i < *globalNumAnims; i++, newAnim++ ) {
			if ( hash == newAnim->hash && !Q_stricmp( string, newAnim->name ) ) {
				return i;
			}
		}
		newAnim = &globalAnims[*globalNumAnims];
		Scr_FindAnim( "multiplayer", string, &newAnim->anim );
		strcpy( newAnim->name, string );
		newAnim->hash = hash;
		( *globalNumAnims )++;
		return *globalNumAnims - 1;
	}

	return -1;      // shutup compiler
}

/*
=================
BG_AnimationForString
=================
*/
animation_t *BG_AnimationForString( char *string ) {
	int i, hash;
	animation_t *anim;

	hash = BG_StringHashValue( string );

	for ( i = 0, anim = globalScriptData->animations; i < globalScriptData->numAnimations; i++, anim++ ) {
		if ( hash == anim->hash && !Q_stricmp( string, anim->name ) ) {
			return anim;
		}
	}

	Com_Error( ERR_DROP, "\x15" "BG_AnimationForString: unknown player animation '%s'", string );
	return NULL;    // shutup compiler
}

/*
=================
BG_IndexForString

  errors out if no match found
=================
*/
int BG_IndexForString( char *token, animStringItem_t *strings, qboolean allowFail ) {
	int i, hash;
	animStringItem_t *strav;

	hash = BG_StringHashValue( token );

	for ( i = 0, strav = strings; strav->string; strav++, i++ ) {
		if ( strav->hash == -1 ) {
			strav->hash = BG_StringHashValue( strav->string );
		}
		if ( hash == strav->hash && !Q_stricmp( token, strav->string ) ) {
			return i;
		}
	}

	if ( !allowFail ) {
		BG_AnimParseError( "BG_IndexForString: unknown token '%s'", token );
	}

	return -1;
}

/*
===============
BG_CopyStringIntoBuffer
===============
*/
char *BG_CopyStringIntoBuffer( const char *string, char *buffer, unsigned int bufSize, int *offset ) {
	char *pch;

	// check for overloaded buffer
	if ( *offset + strlen( string ) + 1 >= bufSize ) {
		BG_AnimParseError( "BG_CopyStringIntoBuffer: out of buffer space" );
	}

	pch = &buffer[*offset];

	// safe to do a strcpy since we've already checked for overrun
	strcpy( pch, string );

	// move the offset along
	*offset += strlen( string ) + 1;

	return pch;
}

/*
============
BG_InitWeaponStrings

  Builds the list of weapon names from the parsed weapon files.  Slot 0 is the
  "none" entry the script uses for an unarmed player.
============
*/
void BG_InitWeaponStrings( void ) {
	int i;

	memset( weaponStrings, 0, sizeof( weaponStrings ) );

	weaponStrings[0].string = "none";
	weaponStrings[0].hash = BG_StringHashValue( weaponStrings[0].string );

	for ( i = 1; i <= BG_GetNumWeapons(); i++ ) {
		weaponStrings[i].string = BG_GetInfoForWeapon( i )->szInternalName;
		weaponStrings[i].hash = BG_StringHashValue( weaponStrings[i].string );
	}

	weaponStringsInited = qtrue;
}

/*
=================
BG_LoadAnimForAnimIndex

  Finds the runtime animation list entry that carries this animation index.
=================
*/
static animScriptAnim_t *BG_LoadAnimForAnimIndex( unsigned int animIndex ) {
	int i;
	animScriptAnim_t *anim;

	if ( animIndex >= (unsigned int)globalScriptData->numAnimations ) {
		Com_Error( ERR_DROP, "\x15" "Player animation index %i out of 0 to %i range",
				   animIndex, globalScriptData->numAnimations );
	}

	for ( i = 0, anim = globalAnims; i < *globalNumAnims; i++, anim++ ) {
		if ( animIndex == anim->anim.index ) {
			return anim;
		}
	}

	return NULL;
}

/*
=================
BG_SetupAnimNoteTypes

  Marks every animation the RELOAD event script plays, through
  animation_t.noteType.
=================
*/
static void BG_SetupAnimNoteTypes( animScriptData_t *scriptData ) {
	int i, j;
	animScript_t *script;
	animScriptItem_t *item;
	animScriptCommand_t *command;

	for ( i = 0; i < scriptData->numAnimations; i++ ) {
		scriptData->animations[i].noteType = 0;
	}

	script = &scriptData->scriptEvents[ANIM_ET_RELOAD];
	for ( i = 0; i < script->numItems; i++ ) {
		item = script->items[i];
		for ( j = 0; j < item->numCommands; j++ ) {
			command = &item->commands[j];
			if ( command->bodyPart[0] ) {
				scriptData->animations[command->animIndex[0]].noteType = 1;
			}
			if ( command->bodyPart[1] ) {
				scriptData->animations[command->animIndex[1]].noteType = 1;
			}
		}
	}
}

/*
=================
BG_FinalizePlayerAnims

  Builds the animation table out of the script anim tree, then parses the
  script itself on top of it.
=================
*/
void BG_FinalizePlayerAnims( void ) {
	animScriptData_t *scriptData;
	animScriptAnim_t *listAnim;
	animation_t *anim;
	int numAnims;
	int tree;
	scr_anim_t treeAnim;
	int i;
	int len;
	float deltaRot[2];
	vec3_t deltaPos;
#if __GNUC__ == 2
	int deadX;
	int deadY;
	int deadZ;
	int deadPad;

	deadPad = bg_debugAnim.integer + 0;
	deadPad = bg_debugAnim.integer + 7;
	deadPad = bg_debugAnim.integer + 14;
	deadPad = bg_debugAnim.integer + 21;
	deadPad = bg_debugAnim.integer + 28;
	deadPad = bg_debugAnim.integer + 35;
	deadPad = bg_debugAnim.integer + 42;
	deadPad = bg_debugAnim.integer + 49;
	deadPad = bg_debugAnim.integer + 56;
	deadPad = bg_debugAnim.integer + 63;
	deadPad = bg_debugAnim.integer + 70;
	deadPad = bg_debugAnim.integer + 77;
	deadPad = bg_debugAnim.integer + 84;
	deadPad = bg_debugAnim.integer + 91;
#endif

	scriptData = globalScriptData;
	tree = scriptData->animTreeIndex;
	treeAnim.anims = (unsigned short)Scr_GetAnimsIndex( tree );

	numAnims = trap_XAnimGetAnimTreeSize( (void *)tree );
	globalScriptData->numAnimations = numAnims;

	scriptData->animations[0].flags |= 0x101;
	Q_strncpyz( scriptData->animations[0].name, "root", sizeof( scriptData->animations[0].name ) );
	scriptData->animations[0].hash = 0;

	for ( anim = &scriptData->animations[1], i = 1; i < numAnims; i++, anim++ ) {
		treeAnim.index = (unsigned short)i;
		listAnim = BG_LoadAnimForAnimIndex( i );
#if __GNUC__ == 2
		deadX = (int)( anim + 1 );
		deadY = deadX ^ deadZ;
		deadZ = deadY ^ 1;
#endif
		if ( !listAnim ) {
			anim->flags |= 0x100;
			Q_strncpyz( anim->name, "unused", sizeof( anim->name ) );
			anim->hash = 0;
			continue;
		}

		if ( !trap_XAnimIsPrimitive( treeAnim ) ) {
			anim->flags |= 0x001;
			Q_strncpyz( anim->name, listAnim->name, sizeof( anim->name ) );
			anim->hash = listAnim->hash;
			if ( !anim->blendTime ) {
				anim->blendTime = -1;
			}
			anim->duration = 0;
			anim->moveSpeed = 0;
			continue;
		}

		Q_strncpyz( anim->name, trap_XAnimGetAnimName( treeAnim ), sizeof( anim->name ) );
		anim->hash = BG_StringHashValue( anim->name );
		if ( !anim->blendTime ) {
			anim->blendTime = -1;
		}

		anim->duration = trap_XAnimGetLength( (void *)tree, (unsigned short)i );
		if ( anim->duration ) {
			trap_XAnimGetRelDelta( treeAnim, deltaRot, deltaPos, 0.0f, 1.0f );
			len = (int)(float)sqrt( deltaPos[0] * deltaPos[0] + deltaPos[1] * deltaPos[1] + deltaPos[2] * deltaPos[2] );
			if ( len ) {
				anim->moveSpeed = 1000 * len / anim->duration;
			} else {
				anim->moveSpeed = 0;
			}
		} else {
			anim->moveSpeed = 0;
		}

		if ( anim->duration < 500 ) {
			anim->duration = 500;
		}

		if ( trap_XAnimIsLooped( treeAnim ) ) {
			anim->flags |= ANIMFL_LOOPED;
		}
	}

	BG_AnimParseAnimScript( globalScriptData, NULL, NULL );
	BG_SetupAnimNoteTypes( globalScriptData );
}

/*
=================
BG_ParseConditionBits

  convert the string into a single int containing bit flags, stopping at a ','
  or end of line
=================
*/
static void BG_ParseConditionBits( char **text_pp, animStringItem_t *stringTable, int condIndex, int result[2] ) {
	qboolean endFlag = qfalse;
	int indexFound;
	int tempBits[2];
	char currentString[64];
	qboolean minus = qfalse;
	char *token;

	currentString[0] = '\0';
	memset( result, 0, sizeof( result ) );
	memset( tempBits, 0, sizeof( tempBits ) );

	while ( !endFlag ) {

		token = Com_ParseOnLine( text_pp );
		if ( !token || !token[0] ) {
			Com_UngetToken();   // go back to the previous token
			endFlag = qtrue;    // done parsing indexes
			if ( !strlen( currentString ) ) {
				break;
			}
		}

		if ( !Q_stricmp( token, "," ) ) {
			endFlag = qtrue;    // end of indexes
		}

		if ( !Q_stricmp( token, "none" ) ) {
			Com_BitSet( result, 0 );
			continue;
		}

		if ( !Q_stricmp( token, "none," ) ) {
			Com_BitSet( result, 0 );
			endFlag = qtrue;    // end of indexes
			continue;
		}

		if ( !Q_stricmp( token, "NOT" ) ) {
			token = "MINUS"; // NOT is equivalent to MINUS
		}

		if ( !endFlag && Q_stricmp( token, "AND" ) && Q_stricmp( token, "MINUS" ) ) { // must be an index
			// check for a comma (end of indexes)
			if ( token[strlen( token ) - 1] == ',' ) {
				endFlag = qtrue;
				token[strlen( token ) - 1] = '\0';
			}
			// append this to the currentString
			if ( strlen( currentString ) ) {
				Q_strcat( currentString, sizeof( currentString ), " " );
			}
			Q_strcat( currentString, sizeof( currentString ), token );
		}

		if ( !Q_stricmp( token, "AND" ) || !Q_stricmp( token, "MINUS" ) || endFlag ) {
			// process the currentString
			if ( !strlen( currentString ) ) {
				if ( endFlag ) {
					BG_AnimParseError( "BG_ParseConditionBits: unexpected end of condition" );
				} else {
					// check for minus indexes to follow
					if ( !Q_stricmp( token, "MINUS" ) ) {
						minus = qtrue;
						continue;
					}
					BG_AnimParseError( "BG_ParseConditionBits: unexpected '%s'", token );
				}
			}
			if ( !Q_stricmp( currentString, "all" ) ) {
				tempBits[0] = ~0x0;
				tempBits[1] = ~0x0;
			} else {
				// first check this string with our defines
				indexFound = BG_IndexForString( currentString, defineStr[condIndex], qtrue );
				if ( indexFound >= 0 ) {
					// we have precalculated the bitflags for the defines
					tempBits[0] = defineBits[condIndex][indexFound][0];
					tempBits[1] = defineBits[condIndex][indexFound][1];
				} else {
					// convert the string into an index
					indexFound = BG_IndexForString( currentString, stringTable, qfalse );
					// convert the index into a bitflag
					Com_BitSet( tempBits, indexFound );
				}
			}
			// perform operation
			if ( minus ) {    // subtract
				result[0] &= ~tempBits[0];
				result[1] &= ~tempBits[1];
			} else {
				result[0] |= tempBits[0];
				result[1] |= tempBits[1];
			}
			// clear the currentString
			currentString[0] = '\0';
			// check for minus indexes to follow
			if ( !Q_stricmp( token, "MINUS" ) ) {
				minus = qtrue;
			}
		}

	}
}

/*
=================
BG_ParseConditions

  returns qtrue if everything went ok, error drops otherwise
=================
*/
static qboolean BG_ParseConditions( char **text_pp, animScriptItem_t *scriptItem ) {
	int conditionIndex, conditionValue[2];
	char    *token;

	conditionValue[0] = 0;
	conditionValue[1] = 0;

	while ( 1 ) {

		token = Com_ParseOnLine( text_pp );
		if ( !token || !token[0] ) {
			break;
		}

		// special case, "default" has no conditions
		if ( !Q_stricmp( token, "default" ) ) {
			return qtrue;
		}

		conditionIndex = BG_IndexForString( token, animConditionsStr, qfalse );

		switch ( animConditionsTable[conditionIndex].type ) {
		case ANIM_CONDTYPE_BITFLAGS:
			BG_ParseConditionBits( text_pp, animConditionsTable[conditionIndex].values, conditionIndex, conditionValue );
			break;
		case ANIM_CONDTYPE_VALUE:
			if ( animConditionsTable[conditionIndex].values ) {
				token = Com_ParseOnLine( text_pp );
				if ( !token || !token[0] ) {
					BG_AnimParseError( "BG_ParseConditions: expected condition value, found end of line" );
				}
				// check for a comma (condition divider)
				if ( token[strlen( token ) - 1] == ',' ) {
					token[strlen( token ) - 1] = '\0';
				}
				conditionValue[0] = BG_IndexForString( token, animConditionsTable[conditionIndex].values, qfalse );
			} else {
				conditionValue[0] = 1;  // not used, just check for a positive condition
			}
			break;
		default:
			break;
		}

		// now append this condition to the item
		scriptItem->conditions[scriptItem->numConditions].index = conditionIndex;
		scriptItem->conditions[scriptItem->numConditions].value[0] = conditionValue[0];
		scriptItem->conditions[scriptItem->numConditions].value[1] = conditionValue[1];
		scriptItem->numConditions++;
	}

	if ( scriptItem->numConditions == 0 ) {
		BG_AnimParseError( "BG_ParseConditions: no conditions found" );
	}

	return qtrue;
}

/*
=================
BG_ParseCommands

  As well as filling in the script item, this is where an animation picks up
  everything the client has to be able to derive from it later: the movetype
  bit set, the ladder/strafe/firing/death flags and the per-instance blendtime.
  All of that is skipped when a runtime animation list is attached.
=================
*/
void BG_ParseCommands( char **input, animScriptItem_t *scriptItem, animScriptData_t *scriptData ) {
	char    *token;
	animScriptCommand_t *command = NULL;
	animation_t *anim;
	int partIndex = 0;
	qboolean found;
	int i;

	for ( ;; ) {

		// parse the body part
		token = ( partIndex < 1 ) ? Com_Parse( input ) : Com_ParseOnLine( input );
		if ( !token || !token[0] ) {
			break;
		}
		if ( !Q_stricmp( token, "}" ) ) {
			// unget the bracket and get out of here
			*input -= strlen( token );
			break;
		}

		// new command?
		if ( partIndex == 0 ) {
			// have we exceeded the maximum number of commands?
			if ( scriptItem->numCommands >= MAX_ANIMSCRIPT_ANIMCOMMANDS ) {
				BG_AnimParseError( "BG_ParseCommands: exceeded maximum number of animations (%i)", MAX_ANIMSCRIPT_ANIMCOMMANDS );
			}
			command = &scriptItem->commands[scriptItem->numCommands++];
			memset( command, 0, sizeof( command ) );
		}

		command->bodyPart[partIndex] = BG_IndexForString( token, animBodyPartsStr, qtrue );
		if ( command->bodyPart[partIndex] > 0 ) {
			// parse the animation
			token = Com_ParseOnLine( input );
			if ( !token || !token[0] ) {
				BG_AnimParseError( "BG_ParseCommands: expected animation" );
			}
			command->animIndex[partIndex] = BG_AnimationIndexForString( token );
			command->animDuration[partIndex] = scriptData->animations[command->animIndex[partIndex]].duration;

			if ( !globalAnims ) {
				// if this is a locomotion, set the movetype of the animation so we can
				// reverse engineer the movetype from the animation, on the client
				if ( parseMovetype != ANIM_MT_UNUSED && command->bodyPart[partIndex] != ANIM_BP_TORSO ) {
					scriptData->animations[command->animIndex[partIndex]].movetype |= 1 << parseMovetype;

					if ( parseMovetype == ANIM_MT_CLIMBUP || parseMovetype == ANIM_MT_CLIMBDOWN ) {
						if ( scriptData->animations[command->animIndex[partIndex]].moveSpeed ) {
							scriptData->animations[command->animIndex[partIndex]].flags |= ANIMFL_LADDER;
						}
					}

					for ( i = 0; i < scriptItem->numConditions; i++ ) {
						if ( scriptItem->conditions[i].index != ANIM_COND_STRAFING ) {
							continue;
						}
						if ( scriptItem->conditions[i].value[0] == STRAFING_LEFT ) {
							scriptData->animations[command->animIndex[partIndex]].flags |= ANIMFL_STRAFELEFT;
						} else if ( scriptItem->conditions[i].value[0] == STRAFING_RIGHT ) {
							scriptData->animations[command->animIndex[partIndex]].flags |= ANIMFL_STRAFERIGHT;
						}
						break;
					}
				}
				// if this is a fireweapon event, then this is a firing animation
				if ( parseEvent == ANIM_ET_FIREWEAPON ) {
					scriptData->animations[command->animIndex[partIndex]].flags |= ANIMFL_FIRING;
					scriptData->animations[command->animIndex[partIndex]].blendTime = 30;
				} else if ( parseEvent == ANIM_ET_DEATH ) {
					scriptData->animations[command->animIndex[partIndex]].moveSpeed = 0;
					scriptData->animations[command->animIndex[partIndex]].flags |= ANIMFL_DEATH;
				}
			}

			// check for parameters attached to this animation instance
			do {
				found = qfalse;
				token = Com_ParseOnLine( input );
				if ( token && token[0] ) {
					if ( !Q_stricmp( token, "duration" ) ) {
						found = qtrue;
						token = Com_ParseOnLine( input );
						if ( !token || !token[0] ) {
							BG_AnimParseError( "BG_ParseCommands: expected duration value" );
						}
						command->animDuration[partIndex] = (short)atoi( token );
					} else if ( !Q_stricmp( token, "turretanim" ) ) {
						found = qtrue;
						if ( !globalAnims ) {
							scriptData->animations[command->animIndex[partIndex]].flags |= ANIMFL_TURRET;
						}
						if ( command->bodyPart[partIndex] != ANIM_BP_BOTH ) {
							BG_AnimParseError( "BG_ParseCommands: Turret animations can only be played on the 'both' body part" );
						}
					} else if ( !Q_stricmp( token, "blendtime" ) ) {
						found = qtrue;
						token = Com_ParseOnLine( input );
						if ( !token || !token[0] ) {
							BG_AnimParseError( "BG_ParseCommands: expected blendtime value" );
						}
						if ( !globalAnims ) {
							scriptData->animations[command->animIndex[partIndex]].blendTime = atoi( token );
						}
					} else {
						Com_UngetToken();
					}
				} else {
					Com_UngetToken();
				}
			} while ( found );

			if ( command->bodyPart[partIndex] != ANIM_BP_BOTH && partIndex++ < 1 ) {
				continue;   // allow parsing of another bodypart
			}
		} else {
			// unget the token
			*input -= strlen( token );
		}

		// parse optional parameters (sounds, etc)
		while ( 1 ) {
			token = Com_ParseOnLine( input );
			if ( !token || !token[0] ) {
				break;
			}

			if ( !Q_stricmp( token, "sound" ) ) {

				token = Com_ParseOnLine( input );
				if ( !token || !token[0] ) {
					BG_AnimParseError( "BG_ParseCommands: expected sound" );
				}
				// NOTE: only sound scripts are supported at this stage
				if ( strstr( token, ".wav" ) ) {
					BG_AnimParseError( "BG_ParseCommands: wav files not supported, only sound scripts" );
				}
				command->soundIndex = globalScriptData->soundIndex( token );

			} else {
				// unknown??
				BG_AnimParseError( "BG_ParseCommands: unknown parameter '%s'", token );
			}
		}

		partIndex = 0;
	}
}

/*
=================
BG_AnimParseAnimScript

  Parse the animation script for this model, converting it into run-time
  structures
=================
*/

typedef enum
{
	PARSEMODE_DEFINES,
	PARSEMODE_ANIMATION,
	PARSEMODE_CANNED_ANIMATIONS,
	PARSEMODE_STATECHANGES,
	PARSEMODE_EVENTS
} animScriptParseMode_t;

static animStringItem_t animParseModesStr[] =
{
	{"defines", -1},
	{"animations", -1},
	{"canned_animations", -1},
	{"statechanges", -1},
	{"events", -1},

	{NULL, -1},
};

void BG_AnimParseAnimScript( animScriptData_t *scriptData, void *anims, int *numAnims ) {
	#define MAX_INDENT_LEVELS   3

	char    *text_p, *token;
	animScriptParseMode_t parseMode;
	animScript_t        *currentScript;
	animScriptItem_t tempScriptItem;
	animScriptItem_t *currentScriptItem = NULL;
	int indexes[MAX_INDENT_LEVELS], indentLevel, oldState, newParseMode;
	int i, defineType;
	fileHandle_t f;
	int len;

	// the script is read once and kept for the life of the module
	if ( !animScriptLoaded ) {
		len = trap_FS_FOpenFile( globalFilename, &f, FS_READ );
		if ( len <= 0 ) {
			Com_Error( ERR_DROP, "\x15" "Couldn't load player animation script %s\n", globalFilename );
		}
		if ( (unsigned int)len >= sizeof( globalScriptText ) - 1 ) {
			Com_Error( ERR_DROP, "\x15" "Couldn't load player animation script %s\n", globalFilename );
		}
		trap_FS_Read( globalScriptText, len, f );
		globalScriptText[len] = 0;
		trap_FS_FCloseFile( f );
		animScriptLoaded = qtrue;
	}

	// the scriptData passed into here must be the one this binary is using
	globalScriptData = scriptData;
	globalAnims = anims;
	globalNumAnims = numAnims;

	// start at the defines
	parseMode = PARSEMODE_DEFINES;

	if ( !weaponStringsInited ) {
		BG_InitWeaponStrings();
	}

	// init the global defines
	memset( defineStr, 0, sizeof( defineStr ) );
	memset( defineStrings, 0, sizeof( defineStrings ) );
	memset( numDefines, 0, sizeof( numDefines ) );
	defineStringsOffset = 0;

	for ( i = 0; i < MAX_INDENT_LEVELS; i++ )
		indexes[i] = -1;
	indentLevel = 0;
	currentScript = NULL;

	text_p = globalScriptText;
	Com_BeginParseSession( "BG_AnimParseAnimScript" );

	while ( 1 ) {

		token = Com_Parse( &text_p );
		if ( !token || !token[0] ) {
			if ( indentLevel ) {
				BG_AnimParseError( "BG_AnimParseAnimScript: unexpected end of file: %s" );
			}
			break;
		}

		// check for a new section
		newParseMode = BG_IndexForString( token, animParseModesStr, qtrue );
		if ( newParseMode >= 0 ) {
			if ( indentLevel ) {
				BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );
			}

			parseMode = newParseMode;
			parseMovetype = ANIM_MT_UNUSED;
			parseEvent = -1;
			continue;
		}

		switch ( parseMode ) {

		case PARSEMODE_DEFINES:

			if ( !Q_stricmp( token, "set" ) ) {

				// read in the define type
				token = Com_ParseOnLine( &text_p );
				if ( !token || !token[0] ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: expected condition type string" );
				}
				defineType = BG_IndexForString( token, animConditionsStr, qfalse );
				if ( animConditionsTable[defineType].type != ANIM_CONDTYPE_BITFLAGS ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: can not make a define of type '%s'", token );
				}

				// read in the define
				token = Com_ParseOnLine( &text_p );
				if ( !token || !token[0] ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: expected condition define string" );
				}

				// copy the define to the strings list
				defineStr[defineType][numDefines[defineType]].string =
					BG_CopyStringIntoBuffer( token, defineStrings, sizeof( defineStrings ), &defineStringsOffset );
				defineStr[defineType][numDefines[defineType]].hash =
					BG_StringHashValue( defineStr[defineType][numDefines[defineType]].string );

				// expecting an =
				token = Com_ParseOnLine( &text_p );
				if ( !token ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: expected '=', found end of line" );
				}
				if ( Q_stricmp( token, "=" ) ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: expected '=', found '%s'", token );
				}

				// parse the bits
				BG_ParseConditionBits( &text_p, animConditionsTable[defineType].values, defineType,
									   defineBits[defineType][numDefines[defineType]] );
				numDefines[defineType]++;
			}

			break;

		case PARSEMODE_ANIMATION:
		case PARSEMODE_CANNED_ANIMATIONS:

			if ( !Q_stricmp( token, "{" ) ) {

				// about to increment indent level, check that we have enough information to do this
				if ( indentLevel >= MAX_INDENT_LEVELS ) { // too many indentations
					BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );
				}
				if ( indexes[indentLevel] < 0 ) {     // we havent found out what this new group is yet
					BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );
				}
				indentLevel++;

			} else if ( !Q_stricmp( token, "}" ) ) {

				// reduce the indentLevel
				indentLevel--;
				if ( indentLevel < 0 ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );
				}
				if ( indentLevel == 1 ) {
					currentScript = NULL;
				}
				// make sure we read a new index before next indent
				indexes[indentLevel] = -1;

			} else if ( indentLevel == 0 && indexes[indentLevel] < 0 ) {

				if ( Q_stricmp( token, "state" ) ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: expected 'state'" );
				}

				// read in the state type
				token = Com_ParseOnLine( &text_p );
				if ( !token ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: expected state type" );
				}
				indexes[indentLevel] = BG_IndexForString( token, animStateStr, qfalse );

				// check for the open bracket
				token = Com_Parse( &text_p );
				if ( !token || Q_stricmp( token, "{" ) ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: expected '{'" );
				}
				indentLevel++;

			} else if ( indentLevel == 1 && indexes[indentLevel] < 0 ) {

				// we are expecting a movement type
				indexes[indentLevel] = BG_IndexForString( token, animMoveTypesStr, qfalse );
				if ( parseMode == PARSEMODE_ANIMATION ) {
					currentScript = &scriptData->scriptAnims[indexes[0]][indexes[1]];
					parseMovetype = indexes[1];
				} else if ( parseMode == PARSEMODE_CANNED_ANIMATIONS ) {
					currentScript = &scriptData->scriptCannedAnims[indexes[0]][indexes[1]];
				}
				memset( currentScript, 0, sizeof( *currentScript ) );

			} else if ( indentLevel == 2 && indexes[indentLevel] < 0 ) {

				// we are expecting a condition specifier
				// move the text_p backwards so we can read in the last token again
				text_p -= strlen( token );
				// sanity check that
				if ( Q_strncmp( text_p, token, strlen( token ) ) ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: internal error" );
				}
				memset( &tempScriptItem, 0, sizeof( tempScriptItem ) );
				indexes[indentLevel] = BG_ParseConditions( &text_p, &tempScriptItem );
				// do we have enough room in this script for another item?
				if ( currentScript->numItems >= MAX_ANIMSCRIPT_ITEMS ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: exceeded maximum items per script (%i)", MAX_ANIMSCRIPT_ITEMS );
				}
				// are there enough items left in the global list?
				if ( scriptData->numScriptItems >= MAX_ANIMSCRIPT_ITEMS_PER_MODEL ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: exceeded maximum global items (%i)", MAX_ANIMSCRIPT_ITEMS_PER_MODEL );
				}
				// it was parsed ok, so grab an item from the global list to use
				currentScript->items[currentScript->numItems] = &scriptData->scriptItems[scriptData->numScriptItems++];
				currentScriptItem = currentScript->items[currentScript->numItems];
				currentScript->numItems++;
				// copy the data across from the temp script item
				*currentScriptItem = tempScriptItem;

			} else if ( indentLevel == 3 ) {

				// we are reading the commands, so parse this line as if it were a command
				text_p -= strlen( token );
				if ( Q_strncmp( text_p, token, strlen( token ) ) ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: internal error" );
				}
				BG_ParseCommands( &text_p, currentScriptItem, scriptData );

			} else {

				// huh ??
				BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );

			}

			break;

		case PARSEMODE_STATECHANGES:
		case PARSEMODE_EVENTS:

			if ( !Q_stricmp( token, "{" ) ) {

				if ( indentLevel >= MAX_INDENT_LEVELS ) { // too many indentations
					BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );
				}
				if ( indexes[indentLevel] < 0 ) {     // we havent found out what this new group is yet
					BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );
				}
				indentLevel++;

			} else if ( !Q_stricmp( token, "}" ) ) {

				indentLevel--;
				if ( indentLevel < 0 ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );
				}
				if ( indentLevel == 0 ) {
					currentScript = NULL;
				}
				indexes[indentLevel] = -1;

			} else if ( indentLevel == 0 && indexes[indentLevel] < 0 ) {

				if ( parseMode == PARSEMODE_STATECHANGES ) {

					if ( Q_stricmp( token, "statechange" ) ) {
						BG_AnimParseError( "BG_AnimParseAnimScript: expected 'statechange', got '%s'", token );
					}

					// read in the old state type
					token = Com_ParseOnLine( &text_p );
					if ( !token ) {
						BG_AnimParseError( "BG_AnimParseAnimScript: expected <state type>" );
					}
					oldState = BG_IndexForString( token, animStateStr, qfalse );

					// read in the new state type
					token = Com_ParseOnLine( &text_p );
					if ( !token ) {
						BG_AnimParseError( "BG_AnimParseAnimScript: expected <state type>" );
					}
					indexes[indentLevel] = BG_IndexForString( token, animStateStr, qfalse );

					currentScript = &scriptData->scriptStateChange[oldState][indexes[indentLevel]];

					// check for the open bracket
					token = Com_Parse( &text_p );
					if ( !token || Q_stricmp( token, "{" ) ) {
						BG_AnimParseError( "BG_AnimParseAnimScript: expected '{'" );
					}
					indentLevel++;

				} else {

					// read in the event type
					indexes[indentLevel] = BG_IndexForString( token, animEventTypesStr, qfalse );
					currentScript = &scriptData->scriptEvents[indexes[0]];

					parseEvent = indexes[indentLevel];

				}

				memset( currentScript, 0, sizeof( *currentScript ) );

			} else if ( indentLevel == 1 && indexes[indentLevel] < 0 ) {

				// we are expecting a condition specifier
				text_p -= strlen( token );
				if ( Q_strncmp( text_p, token, strlen( token ) ) ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: internal error" );
				}
				memset( &tempScriptItem, 0, sizeof( tempScriptItem ) );
				indexes[indentLevel] = BG_ParseConditions( &text_p, &tempScriptItem );
				if ( currentScript->numItems >= MAX_ANIMSCRIPT_ITEMS ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: exceeded maximum items per script (%i)", MAX_ANIMSCRIPT_ITEMS );
				}
				if ( scriptData->numScriptItems >= MAX_ANIMSCRIPT_ITEMS_PER_MODEL ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: exceeded maximum global items (%i)", MAX_ANIMSCRIPT_ITEMS_PER_MODEL );
				}
				currentScript->items[currentScript->numItems] = &scriptData->scriptItems[scriptData->numScriptItems++];
				currentScriptItem = currentScript->items[currentScript->numItems];
				currentScript->numItems++;
				*currentScriptItem = tempScriptItem;

			} else if ( indentLevel == 2 ) {

				text_p -= strlen( token );
				if ( Q_strncmp( text_p, token, strlen( token ) ) ) {
					BG_AnimParseError( "BG_AnimParseAnimScript: internal error" );
				}
				BG_ParseCommands( &text_p, currentScriptItem, scriptData );

			} else {

				// huh ??
				BG_AnimParseError( "BG_AnimParseAnimScript: unexpected '%s'", token );

			}

			break;

		default:
			break;
		}

	}

	globalFilename = NULL;

	Com_EndParseSession();
}

//------------------------------------------------------------------------
//
// run-time gameplay functions, these are called during gameplay, so they must be
// cpu efficient.
//

/*
===============
BG_EvaluateConditions

  returns qfalse if the set of conditions fails, qtrue otherwise
===============
*/
static qboolean BG_EvaluateConditions( clientInfo_t *ci, animScriptItem_t *scriptItem ) {
	int i;
	animScriptCondition_t *cond;

	for ( i = 0, cond = scriptItem->conditions; i < scriptItem->numConditions; i++, cond++ )
	{
		switch ( animConditionsTable[cond->index].type ) {
		case ANIM_CONDTYPE_BITFLAGS:
			if ( !( ci->conditions[cond->index][0] & cond->value[0] ) &&
				 !( ci->conditions[cond->index][1] & cond->value[1] ) ) {
				return qfalse;
			}
			break;
		case ANIM_CONDTYPE_VALUE:
			if ( !( ci->conditions[cond->index][0] == cond->value[0] ) ) {
				return qfalse;
			}
			break;
		default:
			break;
		}
	}

	// all conditions must have passed
	return qtrue;
}

/*
===============
BG_FirstValidItem

  scroll through the script items, returning the first script found to pass all
  conditions

  returns NULL if no match found
===============
*/
static animScriptItem_t *BG_FirstValidItem( int client, animScript_t *script ) {
	animScriptItem_t **ppScriptItem;
	int i;

	for ( i = 0, ppScriptItem = script->items; i < script->numItems; i++, ppScriptItem++ )
	{
		if ( BG_EvaluateConditions( &bg_clientinfo[client], *ppScriptItem ) ) {
			return *ppScriptItem;
		}
	}

	return NULL;
}

/*
===============
BG_PlayAnim
===============
*/
int BG_PlayAnim( playerState_t *ps, int animNum, animBodyPart_t bodyPart, int forceDuration,
				 qboolean setTimer, qboolean isContinue, qboolean force ) {
	int duration;
	qboolean wasSet = qfalse;

	if ( forceDuration ) {
		duration = forceDuration;
	} else {
		duration = globalScriptData->animations[animNum].duration + 50;   // account for lerping between anims
	}

	switch ( bodyPart ) {
	case ANIM_BP_BOTH:
	case ANIM_BP_LEGS:

		if ( ps->legsTimer < 50 || force ) {
			if ( !isContinue || ( ps->legsAnim & ~ANIM_TOGGLEBIT ) != animNum ) {
				wasSet = qtrue;
				ps->legsAnim = ( ( ps->legsAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | animNum;
				if ( setTimer ) {
					ps->legsTimer = duration;
				}
			} else if ( setTimer && ( globalScriptData->animations[animNum].flags & ANIMFL_LOOPED ) ) {
				ps->legsTimer = duration;
			}
		}

		if ( bodyPart != ANIM_BP_BOTH ) {
			break;
		}
		animNum = 0;

	case ANIM_BP_TORSO:

		if ( ps->torsoTimer < 50 || force ) {
			if ( !isContinue || ( ps->torsoAnim & ~ANIM_TOGGLEBIT ) != animNum ) {
				ps->torsoAnim = ( ( ps->torsoAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT ) | animNum;
				if ( setTimer ) {
					ps->torsoTimer = duration;
				}
			} else if ( setTimer && ( globalScriptData->animations[animNum].flags & ANIMFL_LOOPED ) ) {
				ps->torsoTimer = duration;
			}
		}

		break;
	default:
		break;
	}

	if ( !wasSet ) {
		return -1;
	}

	return duration;
}

/*
===============
BG_PlayAnimName
===============
*/
int BG_PlayAnimName( playerState_t *ps, char *animName, animBodyPart_t bodyPart,
					 qboolean setTimer, qboolean isContinue, qboolean force ) {
	return BG_PlayAnim( ps, BG_AnimationIndexForString( animName ), bodyPart, 0, setTimer, isContinue, force );
}

/*
===============
BG_ExecuteCommand

  returns the duration of the animation, -1 if no anim was set
===============
*/
int BG_ExecuteCommand( playerState_t *ps, animScriptCommand_t *scriptCommand,
					   qboolean setTimer, qboolean isContinue, qboolean force ) {
	int duration = -1;
	qboolean playedLegsAnim = qfalse;

	if ( scriptCommand->bodyPart[0] ) {
		duration = scriptCommand->animDuration[0] + 50;
		if ( scriptCommand->bodyPart[0] == ANIM_BP_LEGS || scriptCommand->bodyPart[0] == ANIM_BP_BOTH ) {
			playedLegsAnim = ( BG_PlayAnim( ps, scriptCommand->animIndex[0], scriptCommand->bodyPart[0],
											duration, setTimer, isContinue, force ) > -1 );
		} else {
			BG_PlayAnim( ps, scriptCommand->animIndex[0], scriptCommand->bodyPart[0],
						 duration, setTimer, isContinue, force );
		}
	}
	if ( scriptCommand->bodyPart[1] ) {
		duration = scriptCommand->animDuration[0] + 50;
		if ( scriptCommand->bodyPart[0] == ANIM_BP_LEGS || scriptCommand->bodyPart[0] == ANIM_BP_BOTH ) {
			playedLegsAnim = ( BG_PlayAnim( ps, scriptCommand->animIndex[1], scriptCommand->bodyPart[1],
											duration, setTimer, isContinue, force ) > -1 );
		} else {
			BG_PlayAnim( ps, scriptCommand->animIndex[1], scriptCommand->bodyPart[1],
						 duration, setTimer, isContinue, force );
		}
	}

	if ( scriptCommand->soundIndex ) {
		// playSound takes the sound alias name
		globalScriptData->playSound( ps->clientNum, (const char *)scriptCommand->soundIndex );
	}

	if ( !playedLegsAnim ) {
		return -1;
	}

	return duration;
}

/*
================
BG_AnimScriptAnimation

  runs the normal locomotive animations

  returns 1 if an animation was set, -1 if no animation was found, 0 otherwise
================
*/
int BG_AnimScriptAnimation( playerState_t *ps, int state, scriptAnimMoveTypes_t movetype,
							qboolean isContinue ) {
	animScript_t        *script = NULL;
	animScriptItem_t    *scriptItem = NULL;
	animScriptCommand_t *scriptCommand;

	if ( ps->pm_type >= PM_DEAD ) {
		return -1;
	}

	// try finding a match in all states below the given state
	while ( !scriptItem && state >= 0 ) {
		script = &globalScriptData->scriptAnims[state][movetype];
		if ( !script->numItems ) {
			state--;
			continue;
		}
		// find the first script item, that passes all the conditions for this event
		scriptItem = BG_FirstValidItem( ps->clientNum, script );
		if ( !scriptItem ) {
			state--;
			continue;
		}
	}

	if ( !scriptItem ) {
		return -1;
	}
	if ( !scriptItem->numCommands ) {
		return -1;
	}

	// save this as our current movetype
	BG_UpdateConditionValue( ps->clientNum, ANIM_COND_MOVETYPE, movetype, qtrue );

	// pick the correct animation for this character (animations must be constant for
	// each character, otherwise they'll constantly change)
	scriptCommand = &scriptItem->commands[ps->clientNum % scriptItem->numCommands];

	// run it
	return ( BG_ExecuteCommand( ps, scriptCommand, qfalse, isContinue, qfalse ) != -1 );
}

/*
================
BG_AnimScriptStateChange

  returns the duration in milliseconds that this model should be paused.  -1 if
  no anim found
================
*/
int BG_AnimScriptStateChange( playerState_t *ps, aistateEnum_t newState, aistateEnum_t oldState ) {
	animScript_t        *script;
	animScriptItem_t    *scriptItem;
	animScriptCommand_t *scriptCommand;

	if ( ps->pm_type >= PM_DEAD ) {
		return -1;
	}

	script = &globalScriptData->scriptStateChange[oldState][newState];
	if ( !script->numItems ) {
		return -1;
	}

	// find the first script item, that passes all the conditions for this event
	scriptItem = BG_FirstValidItem( ps->clientNum, script );
	if ( !scriptItem ) {
		return -1;
	}
	if ( !scriptItem->numCommands ) {
		return -1;
	}

	// pick a random command
	scriptCommand = &scriptItem->commands[rand() % scriptItem->numCommands];

	// run it
	return BG_ExecuteCommand( ps, scriptCommand, qtrue, qfalse, qfalse );
}

/*
================
BG_AnimScriptEvent

  returns the duration in milliseconds that this model should be paused.  -1 if
  no event found
================
*/
int BG_AnimScriptEvent( playerState_t *ps, scriptAnimEventTypes_t event, qboolean isContinue,
						qboolean force ) {
	animScript_t        *script;
	animScriptItem_t    *scriptItem;
	animScriptCommand_t *scriptCommand;

	if ( event != ANIM_ET_DEATH && ps->pm_type >= PM_DEAD ) {
		return -1;
	}

	script = &globalScriptData->scriptEvents[event];
	if ( !script->numItems ) {
		return -1;
	}

	// find the first script item, that passes all the conditions for this event
	scriptItem = BG_FirstValidItem( ps->clientNum, script );
	if ( !scriptItem ) {
		return -1;
	}
	if ( !scriptItem->numCommands ) {
		return -1;
	}

	// pick a random command
	scriptCommand = &scriptItem->commands[rand() % scriptItem->numCommands];

	// run it
	return BG_ExecuteCommand( ps, scriptCommand, qtrue, isContinue, force );
}

/*
===============
BG_GetAnimString
===============
*/
char *BG_GetAnimString( int client, int anim ) {
	if ( (unsigned int)anim >= (unsigned int)globalScriptData->numAnimations ) {
		BG_AnimParseError( "BG_GetAnimString: anim index is out of range" );
	}

	return globalScriptData->animations[anim].name;
}

/*
==============
BG_UpdateConditionValue
==============
*/
void BG_UpdateConditionValue( int client, int condition, int value, qboolean checkConversion ) {
	if ( checkConversion ) {
		// we may need to convert to bitflags
		if ( animConditionsTable[condition].type == ANIM_CONDTYPE_BITFLAGS ) {
			// we want the explicit value passed in, and COM_BitSet ORs on top of
			// whatever is there, so clear it first
			bg_clientinfo[client].conditions[condition][0] = 0;
			bg_clientinfo[client].conditions[condition][1] = 0;

			Com_BitSet( bg_clientinfo[client].conditions[condition], value );
			return;
		}
	}

	bg_clientinfo[client].conditions[condition][0] = value;
}

/*
==============
BG_GetConditionValue
==============
*/
static int BG_GetConditionValue( clientInfo_t *ci, int condition, qboolean checkConversion ) {
	int value, i;

	value = ci->conditions[condition][0];

	if ( checkConversion ) {
		// we may need to convert to a value
		if ( animConditionsTable[condition].type == ANIM_CONDTYPE_BITFLAGS ) {
			for ( i = 0; i < 8 * sizeof( ci->conditions[0] ); i++ ) {
				if ( Com_BitCheck( ci->conditions[condition], i ) ) {
					return i;
				}
			}
			// nothing found
			return 0;
		}
	}

	return value;
}

/*
================
BG_GetAnimScriptEvent

  returns the animation index the event would play, -1 if no event found
================
*/
int BG_GetAnimScriptEvent( playerState_t *ps, scriptAnimEventTypes_t event ) {
	animScript_t        *script;
	animScriptItem_t    *scriptItem;
	animScriptCommand_t *scriptCommand;

	if ( event != ANIM_ET_DEATH && ps->pm_type >= PM_DEAD ) {
		return -1;
	}

	script = &globalScriptData->scriptEvents[event];
	if ( !script->numItems ) {
		return -1;
	}

	scriptItem = BG_FirstValidItem( ps->clientNum, script );
	if ( !scriptItem ) {
		return -1;
	}
	if ( !scriptItem->numCommands ) {
		return -1;
	}

	scriptCommand = &scriptItem->commands[rand() % scriptItem->numCommands];

	return scriptCommand->animIndex[0];
}

/*
===============
BG_GetAnimationForIndex

  returns the animation_t for the given index
===============
*/
animation_t *BG_GetAnimationForIndex( int client, int index ) {
	if ( (unsigned int)index >= (unsigned int)globalScriptData->numAnimations ) {
		Com_Error( ERR_DROP, "\x15" "BG_GetAnimationForIndex: index out of bounds" );
	}

	return &globalScriptData->animations[index];
}

/*
=================
BG_AnimUpdatePlayerStateConditions

  Refreshes the conditions the prediction path owns.  Crouching is handled by
  BG_AnimPlayerConditions, from the entity state.
=================
*/
void BG_AnimUpdatePlayerStateConditions( pmove_t *pmove ) {
	playerState_t *ps = pmove->ps;

	// WEAPON
	BG_UpdateConditionValue( ps->clientNum, ANIM_COND_WEAPONS, ps->weapon, qtrue );

	// WEAPONCLASS
	BG_UpdateConditionValue( ps->clientNum, ANIM_COND_WEAPONCLASS,
							 BG_GetInfoForWeapon( ps->weapon )->weaponClass, qtrue );

	// WEAPON_POSITION
	if ( ps->eFlags & EF_AIMING_DOWN_SIGHT ) {
		BG_UpdateConditionValue( ps->clientNum, ANIM_COND_WEAPON_POSITION, WEAPON_POSITION_ADS, qtrue );
	} else {
		BG_UpdateConditionValue( ps->clientNum, ANIM_COND_WEAPON_POSITION, WEAPON_POSITION_HIP, qtrue );
	}

	// MOUNTED
	if ( ps->eFlags & EF_TURRET_ACTIVE ) {
		BG_UpdateConditionValue( ps->clientNum, ANIM_COND_MOUNTED, MOUNTED_MG42, qtrue );
	} else {
		BG_UpdateConditionValue( ps->clientNum, ANIM_COND_MOUNTED, MOUNTED_UNUSED, qtrue );
	}

	// UNDERHAND
	BG_UpdateConditionValue( ps->clientNum, ANIM_COND_UNDERHAND, ps->viewangles[0] > 0, qtrue );

	// FIRING
	if ( pmove->cmd.buttons & BUTTON_ATTACK ) {
		BG_UpdateConditionValue( ps->clientNum, ANIM_COND_FIRING, qtrue, qtrue );
	} else {
		BG_UpdateConditionValue( ps->clientNum, ANIM_COND_FIRING, qfalse, qtrue );
	}
}

qboolean BG_IsCrouchingAnim( clientInfo_t *ci, int anim ) {
	animation_t *animation;

	animation = BG_GetAnimationForIndex( 0, anim & ~ANIM_TOGGLEBIT );

	if ( animation->movetype
		 & ( ( 1 << ANIM_MT_IDLECR ) | ( 1 << ANIM_MT_WALKCR ) | ( 1 << ANIM_MT_WALKCRBK ) ) ) {
		return qtrue;
	}
	return qfalse;
}

/*
===============
BG_IsProneAnim
===============
*/
qboolean BG_IsProneAnim( clientInfo_t *ci, int anim ) {
	animation_t *animation;

	animation = BG_GetAnimationForIndex( 0, anim & ~ANIM_TOGGLEBIT );

	if ( ( animation->movetype & ( ( 1 << ANIM_MT_IDLEPRONE ) | ( 1 << ANIM_MT_WALKPRONE ) | ( 1 << ANIM_MT_WALKPRONEBK ) ) ) ) {
		return qtrue;
	}
	return qfalse;
}

/*
==================
BG_SetNewAnimation

  Switches one slot to a new animation: picks the blend time, hands the anim
  tree the goal weights, and phases looping locomotion per client so a row of
  players does not march in lockstep.

  `corpse` is entityState_t.eFlags bit 0x800; it only changes how a death
  animation is started.
==================
*/
static void BG_SetNewAnimation( clientInfo_t *ci, lerpFrame_t *lf, int newAnimation, qboolean corpse ) {
	scr_anim_t sa;
	animation_t *anim;
	animation_t *oldAnim;
	int oldAnimation;
	float startTime;
	qboolean isLegs;
	void *tree;
	int blendTime;
	qboolean firstAnim;
	int treeIndex;

	startTime = 0;
	oldAnim = lf->animation;
	oldAnimation = lf->animationNumber;
	isLegs = ( lf == &ci->legs );
	firstAnim = !oldAnim;

	lf->animationNumber = newAnimation;
	newAnimation &= ~ANIM_TOGGLEBIT;
	if ( (unsigned int)newAnimation >= (unsigned int)bgs_animScriptData.numAnimations ) {
		Com_Error( ERR_DROP, "\x15" "Player animation index out of range (%i): %i",
				   bgs_animScriptData.numAnimations, newAnimation );
	}

	tree = ci->animTree;
	treeIndex = bgs_animScriptData.animTreeIndex;
	sa.anims = (unsigned short)Scr_GetAnimsIndex( treeIndex );

	if ( newAnimation ) {
		anim = &bgs_animScriptData.animations[newAnimation];
		lf->animation = anim;
		lf->animationTime = anim->blendTime;
	} else {
		anim = NULL;
		lf->animation = NULL;
		lf->animationTime = 200;
	}

	if ( firstAnim && isLegs ) {
		// nothing was playing on the legs, so start the new one cold
		lf->animationTime = 0;
	} else if ( !anim || lf->animationTime <= 0 ) {
		if ( anim && isLegs
			 && ( BG_IsCrouchingAnim( ci, newAnimation ) != BG_IsCrouchingAnim( ci, oldAnimation )
				  || BG_IsProneAnim( ci, newAnimation ) != BG_IsProneAnim( ci, oldAnimation ) ) ) {
			// the stance changed under the legs
			if ( anim->moveSpeed
				 || ( anim->movetype & ( ( 1 << ANIM_MT_TURNRIGHT ) | ( 1 << ANIM_MT_TURNLEFT ) ) ) ) {
				blendTime = 200;
			} else {
				blendTime = 250;
			}
		} else if ( anim && anim->moveSpeed ) {
			blendTime = 120;
		} else if ( oldAnim && oldAnim->moveSpeed ) {
			blendTime = 250;
		} else {
			blendTime = 170;
		}
		if ( lf->animationTime < blendTime ) {
			lf->animationTime = blendTime;
		}
	}

	if ( anim && anim->moveSpeed ) {
		sa.index = (unsigned short)newAnimation;
		if ( trap_XAnimIsLooped( sa ) ) {
			sa.index = (unsigned short)( oldAnimation & ~ANIM_TOGGLEBIT );
			if ( oldAnim && oldAnim->moveSpeed && trap_XAnimIsLooped( sa ) ) {
				// carry the phase of the loop we are leaving
				startTime = trap_XAnimGetTime( tree, BG_ANIM_HANDLE(sa) );
			} else {
				startTime = (float)( ( bgs_time / 100 + ci->clientNum * 360 ) % 1000 ) * 0.001f;
			}
		}
	}

	if ( oldAnim ) {
		sa.index = (unsigned short)( oldAnimation & ~ANIM_TOGGLEBIT );
		trap_XAnimClearGoalWeight( tree, BG_ANIM_HANDLE(sa),
								   lf->animationTime * 0.001f );
	}

	if ( newAnimation ) {
		if ( !isLegs ) {
			// the weapon hangs off the torso, so its DObj has to be rebuilt
			ci->gunHandLeft = 0;
			ci->dobjNeedsUpdate = 1;
		}

		sa.index = (unsigned short)newAnimation;

		if ( anim->flags & ANIMFL_DEATH ) {
			if ( trap_XAnimIsLooped( sa ) ) {
				Com_Error( ERR_DROP, "death animation '%s' is looping", anim->name );
			}
			if ( corpse ) {
				trap_XAnimSetCompleteGoalWeight( tree, BG_ANIM_HANDLE(sa), 1.0f,
												 lf->animationTime * 0.001f, 1.0f, 0, 0 );
			} else {
				trap_XAnimSetCompleteGoalWeightKnobAll( tree, BG_ANIM_KNOB_HANDLE(sa), BG_ANIM_KNOB_HANDLE(bgs_rootAnim),
														1.0f, 0, 1.0f, 0, 0 );
				trap_XAnimSetTime( tree, BG_ANIM_HANDLE(sa), 1.0f );
			}
		} else {
			trap_XAnimSetCompleteGoalWeight( tree, BG_ANIM_HANDLE(sa), 1.0f, lf->animationTime * 0.001f,
											 1.0f, (unsigned short)anim->noteType, 1 );
			if ( anim->moveSpeed ) {
				trap_XAnimSetTime( tree, BG_ANIM_HANDLE(sa), startTime );
			}
		}

		if ( !isLegs ) {
			// hand the torso the whole body and leave the legs tree just alive
			trap_XAnimSetCompleteGoalWeight( tree, BG_ANIM_HANDLE(bgs_animScriptData.torsoAnim), 1.0f,
											 lf->animationTime * 0.001f, 1.0f,
											 (unsigned short)anim->noteType, 0 );
			trap_XAnimSetCompleteGoalWeight( tree, BG_ANIM_HANDLE(bgs_animScriptData.legsAnim), 0.01f,
											 lf->animationTime * 0.001f, 1.0f,
											 (unsigned short)anim->noteType, 0 );
		}
	} else if ( !isLegs ) {
		// no torso animation: give the legs tree the body back
		trap_XAnimSetCompleteGoalWeight( tree, BG_ANIM_HANDLE(bgs_animScriptData.torsoAnim), 0.0f,
										 lf->animationTime * 0.001f, 1.0f, 0, 0 );
		trap_XAnimSetCompleteGoalWeight( tree, BG_ANIM_HANDLE(bgs_animScriptData.legsAnim), 1.0f,
										 lf->animationTime * 0.001f, 1.0f, 0, 0 );
	}

	if ( bg_debugAnim.integer == 1 ) {
		const char *part = isLegs ? "legs " : "torso";

		Com_Printf( "Anim-%s: %i, %s\n", part, newAnimation,
					bgs_animScriptData.animations[newAnimation].name );
	}
}

/*
==================
BG_RunLerpFrameRate

  Drives one animation slot's playback rate from how far the entity actually
  moved since the last frame, so a walk cycle does not slide.
==================
*/
static void BG_RunLerpFrameRate( clientInfo_t *ci, lerpFrame_t *lf, int newAnimation, entityState_t *es ) {
	qboolean ladder;
	void *tree;
	animation_t *animation;
	scr_anim_t sa;
	int animNum;
	float dist;
	float speed;
	float scale;
	float maxScale;

	ladder = ( lf->animation && ( lf->animation->flags & ANIMFL_LADDER ) );

	tree = ci->animTree;
	sa.anims = (unsigned short)Scr_GetAnimsIndex( bgs_animScriptData.animTreeIndex );
	if ( 0 ) {
	}

	animNum = newAnimation & ~ANIM_TOGGLEBIT;
	if ( newAnimation != lf->animationNumber || ( !lf->animation && animNum ) ) {
		BG_SetNewAnimation( ci, lf, newAnimation, ( (unsigned)es->eFlags >> 11 ) & 1 );
	}

	if ( !animNum ) {
		return;
	}

	animation = lf->animation;

	if ( animation->moveSpeed && lf->oldFrameSnapshotTime ) {
		if ( bgs_animTime != lf->oldFrameSnapshotTime ) {
			if ( ladder ) {
				dist = (float)fabs( lf->oldFramePos[2] - es->pos.trBase[2] );
			} else {
				dist = Distance( lf->oldFramePos, es->pos.trBase );
			}
			speed = dist / ( (float)( bgs_animTime - lf->oldFrameSnapshotTime ) * 0.001f );
			scale = speed / (float)animation->moveSpeed;
			lf->animSpeedScale = scale;

			lf->oldFrameSnapshotTime = bgs_animTime;
			VectorCopy( es->pos.trBase, lf->oldFramePos );

			if ( scale < 0.1f ) {
				if ( scale < 0.01f && ladder ) {
					lf->animSpeedScale = 0.0f;
				} else {
					lf->animSpeedScale = 0.1f;
				}
			} else if ( scale > 2.0f ) {
				if ( !( animation->flags & ANIMFL_LADDER ) ) {
					if ( animation->moveSpeed > 150 ) {
						lf->animSpeedScale = 2.0f;
					} else {
						if ( animation->moveSpeed < 20 ) {
							maxScale = 3.0f;
						} else {
							maxScale = 3.0f - (float)( animation->moveSpeed - 20 ) / 130.0f;
						}
						if ( scale > maxScale ) {
							lf->animSpeedScale = maxScale;
						}
					}
				} else {
					maxScale = 4.0f;
					if ( scale > maxScale ) {
						lf->animSpeedScale = maxScale;
					}
				}
			}

			if ( bg_debugAnim.integer == 2 ) {
				Com_Printf( "MoveSpeed: %s, %i, %4.4f : %1.4f\n",
							bgs_animScriptData.animations[animNum].name,
							bgs_animScriptData.animations[animNum].moveSpeed,
							speed, lf->animSpeedScale );
			}
		}
	} else {
		lf->animSpeedScale = 1.0f;
		lf->oldFrameSnapshotTime = bgs_animTime;
		VectorCopy( es->pos.trBase, lf->oldFramePos );
	}

	if ( lf->animationNumber ) {
		sa.index = (unsigned short)(lf->animationNumber & ~ANIM_TOGGLEBIT);
		trap_XAnimSetAnimRate( tree, BG_ANIM_HANDLE(sa),
							   lf->animSpeedScale );
	}
}

/*
==================
BG_PlayerAnimation_VerifyAnim

  The anim tree drops an animation once its goal weight has run out; forget it
  here so the next BG_SetNewAnimation restarts it instead of blending from a
  frame that is no longer playing.
==================
*/
static void BG_PlayerAnimation_VerifyAnim( lerpFrame_t *lf, void *tree ) {
	scr_anim_t sa;

	sa.anims = (unsigned short)Scr_GetAnimsIndex( bgs_animScriptData.animTreeIndex );

	if ( lf->animationNumber ) {
		sa.index = (unsigned short)( lf->animationNumber & ~ANIM_TOGGLEBIT );
		if ( trap_XAnimGetWeight( tree, sa ) == 0.0f ) {
			lf->animationNumber = 0;
			lf->animation = NULL;
			lf->animationTime = 150;
		}
	}
}

/*
==================
BG_SwingAngles
==================
*/
static void BG_SwingAngles( float destination, float swingTolerance, float clampTolerance,
					 float speed, float *angle, qboolean *swinging ) {
	float swing;
	float move;
	float scale;

	if ( !*swinging ) {
		// see if a swing should be started
		swing = AngleSubtract( *angle, destination );
		if ( swing > swingTolerance || swing < -swingTolerance ) {
			*swinging = qtrue;
		}
	}

	if ( !*swinging ) {
		return;
	}

	// modify the speed depending on the delta
	// so it doesn't seem so linear
	swing = AngleSubtract( destination, *angle );
	scale = fabs( swing );
	scale *= 0.05f;
	if ( scale < 0.5f ) {
		scale = 0.5f;
	}

	// swing towards the destination angle
	if ( swing >= 0 ) {
		move = bgs_frametime * scale * speed;
		if ( move >= swing ) {
			move = swing;
			*swinging = qfalse;
		} else {
			*swinging = qtrue;
		}
		*angle = AngleMod( *angle + move );
	} else if ( swing < 0 ) {
		move = bgs_frametime * scale * -speed;
		if ( move <= swing ) {
			move = swing;
			*swinging = qfalse;
		} else {
			*swinging = qtrue;
		}
		*angle = AngleMod( *angle + move );
	}

	// clamp to no more than tolerance
	swing = AngleSubtract( destination, *angle );
	if ( swing > clampTolerance ) {
		*angle = AngleMod( destination - ( clampTolerance - 1 ) );
	} else if ( swing < -clampTolerance ) {
		*angle = AngleMod( destination + ( clampTolerance - 1 ) );
	}
}

/*
==================
BG_PlayerAngles

  Drifts the legs and torso towards the view.  The legs follow the entity's
  lean offset, and the swing speed comes from bg_swingSpeed.
==================
*/
static const float bg_controllerLeanDegrees = 50.0f;

static void BG_PlayerAngles( entityState_t *es, clientInfo_t *ci ) {
	vec3_t legsAngles;
	vec3_t torsoAngles;
	vec3_t headAngles;
	float lean;
	float clampTolerance;
	float dest;
	animation_t *animation;

	GetLeanFraction( ci->leanFraction );
	lean = ci->leanAmount;
	headAngles[PITCH] = ci->viewPitch;
	headAngles[YAW] = ci->viewYaw;
	headAngles[ROLL] = ci->viewRoll;
	headAngles[YAW] = AngleMod( headAngles[YAW] );
	VectorClear( legsAngles );
	VectorClear( torsoAngles );

	if ( es->eFlags & EF_TURRET_ACTIVE ) {
		// always centred
		ci->torso.yawing = qtrue;
		ci->torso.pitching = qtrue;
		ci->legs.yawing = qtrue;
	} else if ( ci->conditions[ANIM_COND_MOVETYPE][0] & ANIM_MT_CLIMBING_MASK ) {
		ci->torso.yawing = qtrue;
		ci->torso.pitching = qtrue;
		ci->legs.yawing = qtrue;
	} else if ( !( ci->conditions[ANIM_COND_MOVETYPE][0] & ( ( 1 << ANIM_MT_IDLE ) | ( 1 << ANIM_MT_IDLECR ) ) ) ) {
		ci->torso.yawing = qtrue;
		ci->torso.pitching = qtrue;
		ci->legs.yawing = qtrue;
	} else if ( BG_GetConditionValue( ci, ANIM_COND_FIRING, qtrue ) ) {
		ci->torso.yawing = qtrue;
		ci->torso.pitching = qtrue;
	}

	// --------- yaw -------------
	legsAngles[YAW] = headAngles[YAW] + lean;

	if ( es->eFlags & EF_DEAD ) {
		legsAngles[YAW] = headAngles[YAW];
		torsoAngles[YAW] = headAngles[YAW];
		clampTolerance = 90;
	} else if ( ci->conditions[ANIM_COND_MOVETYPE][0] & ANIM_MT_CLIMBING_MASK ) {
		torsoAngles[YAW] = legsAngles[YAW];
		clampTolerance = 0;
	} else if ( es->eFlags & EF_PRONE ) {
		torsoAngles[YAW] = headAngles[YAW];
		clampTolerance = 90;
	} else if ( !( es->eFlags & EF_FIRING ) ) {
		if ( es->eFlags & EF_AIMING_DOWN_SIGHT ) {
			torsoAngles[YAW] = headAngles[YAW];
		} else {
			torsoAngles[YAW] = headAngles[YAW] + lean * 0.3f;
		}
		clampTolerance = 90;
	} else {
		torsoAngles[YAW] = headAngles[YAW];
		clampTolerance = 45;
	}
	BG_SwingAngles( torsoAngles[YAW], 0, clampTolerance, bg_swingSpeed.value,
					&ci->torso.yawAngle, &ci->torso.yawing );

	clampTolerance = 150;
	if ( es->eFlags & EF_DEAD ) {
		BG_SwingAngles( legsAngles[YAW], 0, clampTolerance, bg_swingSpeed.value,
						&ci->legs.yawAngle, &ci->legs.yawing );
	} else if ( es->eFlags & EF_PRONE ) {
		// prone legs are pinned; the body already points where it lies
		ci->legs.yawing = qfalse;
		ci->legs.yawAngle = lean + headAngles[YAW];
	} else {
		animation = &bgs_animScriptData.animations[es->legsAnim & ~ANIM_TOGGLEBIT];
		if ( animation->flags & ( ANIMFL_STRAFELEFT | ANIMFL_STRAFERIGHT ) ) {
			// a strafe animation already carries the offset in the model
			ci->legs.yawing = qfalse;
			legsAngles[YAW] = headAngles[YAW];
			BG_SwingAngles( legsAngles[YAW], 0, clampTolerance, bg_swingSpeed.value,
							&ci->legs.yawAngle, &ci->legs.yawing );
		} else if ( ci->legs.yawing ) {
			BG_SwingAngles( legsAngles[YAW], 0, clampTolerance, bg_swingSpeed.value,
							&ci->legs.yawAngle, &ci->legs.yawing );
		} else {
			BG_SwingAngles( legsAngles[YAW], 40, clampTolerance, bg_swingSpeed.value,
							&ci->legs.yawAngle, &ci->legs.yawing );
		}
	}

	if ( es->eFlags & EF_TURRET_ACTIVE ) {
		ci->torso.yawAngle = headAngles[YAW];
		ci->legs.yawAngle = headAngles[YAW];
	} else if ( ci->conditions[ANIM_COND_MOVETYPE][0] & ANIM_MT_CLIMBING_MASK ) {
		ci->torso.yawAngle = lean + headAngles[YAW];
		ci->legs.yawAngle = lean + headAngles[YAW];
	}

	// --------- pitch -------------
	if ( es->eFlags & EF_DEAD ) {
		dest = 0;
	} else if ( ( es->eFlags & EF_TURRET_ACTIVE )
				|| ( ci->conditions[ANIM_COND_MOVETYPE][0] & ANIM_MT_CLIMBING_MASK ) ) {
		dest = 0;
	} else {
		// only show a fraction of the pitch angle in the torso
		dest = headAngles[PITCH];
		if ( dest > 180 ) {
			dest += -360;
		}
		dest = dest * 0.6f;
	}
	BG_SwingAngles( dest, 0, 45, 0.15f, &ci->torso.pitchAngle, &ci->torso.pitching );
}

/*
=================
BG_AnimPlayerConditions

  The server-side half of BG_AnimUpdatePlayerStateConditions: the same nine
  conditions rebuilt from the entity state once the player state has been
  snapshotted, plus the two the animation itself carries.
=================
*/
static void BG_AnimPlayerConditions( entityState_t *es, clientInfo_t *ci ) {
	int legsAnim;

	BG_UpdateConditionValue( es->clientNum, ANIM_COND_WEAPONS, es->weapon, qtrue );

	BG_UpdateConditionValue( es->clientNum, ANIM_COND_WEAPONCLASS,
							 BG_GetInfoForWeapon( es->weapon )->weaponClass, qtrue );

	if ( es->eFlags & EF_AIMING_DOWN_SIGHT ) {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_WEAPON_POSITION, WEAPON_POSITION_ADS, qtrue );
	} else {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_WEAPON_POSITION, WEAPON_POSITION_HIP, qtrue );
	}

	if ( es->eFlags & EF_TURRET_ACTIVE ) {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_MOUNTED, MOUNTED_MG42, qtrue );
	} else {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_MOUNTED, MOUNTED_UNUSED, qtrue );
	}

	BG_UpdateConditionValue( es->clientNum, ANIM_COND_UNDERHAND, ci->viewPitch > 0, qtrue );

	if ( es->eFlags & EF_CROUCHING ) {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_CROUCHING, qtrue, qtrue );
	} else {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_CROUCHING, qfalse, qtrue );
	}

	if ( es->eFlags & EF_FIRING ) {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_FIRING, qtrue, qtrue );
	} else {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_FIRING, qfalse, qtrue );
	}

	// reverse engineer the movetype and the strafe direction out of the
	// animation BG_ParseCommands tagged them onto
	legsAnim = es->legsAnim & ~ANIM_TOGGLEBIT;

	if ( bgs_animScriptData.animations[legsAnim].movetype ) {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_MOVETYPE,
								 bgs_animScriptData.animations[legsAnim].movetype, qfalse );
	}

	if ( bgs_animScriptData.animations[legsAnim].flags & ANIMFL_STRAFELEFT ) {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_STRAFING, STRAFING_LEFT, qtrue );
	} else if ( bgs_animScriptData.animations[legsAnim].flags & ANIMFL_STRAFERIGHT ) {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_STRAFING, STRAFING_RIGHT, qtrue );
	} else {
		BG_UpdateConditionValue( es->clientNum, ANIM_COND_STRAFING, STRAFING_NOT, qtrue );
	}
}

/*
==================
BG_GetSurfIndex

  Surfaces are a client-side concept; the game module has none.
==================
*/
static short BG_GetSurfIndex( const char *name ) {
	return 0;
}

/*
==================
BG_GetXModel
==================
*/
static void *BG_GetXModel( const char *name ) {
	return trap_XModelGet( name );
}

/*
==================
BG_DObjCreate
==================
*/
static void BG_DObjCreate( DObjModel *models, unsigned short numModels, void *tree, int handle ) {
	trap_DObjCreate( models, numModels, tree, handle, 0 );
}

/*
==================
BG_Player_DoControllers

  Bends the spine, neck, head and pelvis so the model looks where the player
  looks and leans where the player leans.  Everything is written straight into
  the DObj pose -- there is no per-client controller array.

==================
*/

#pragma optimize("p",on)
void BG_Player_DoControllers( BG_DOBJ_PARM, entityState_t *es, int *partBits, clientInfo_t *ci )
{
	vec3_t origin;
	vec3_t tagAngles;
	vec3_t angles;
	vec3_t torsoAngles;
	vec3_t headAngles;
	float lean;

	if ( es->eFlags & EF_TURRET_ACTIVE ) {
		return;
	}

	VectorClear( angles );
	VectorClear( torsoAngles );
	headAngles[0] = ci->viewPitch;
	headAngles[1] = ci->viewYaw;
	headAngles[2] = ci->viewRoll;
	angles[1] = ci->legs.yawAngle;
	torsoAngles[1] = ci->torso.yawAngle;

	if ( !( ci->conditions[ANIM_COND_MOVETYPE][0] & ANIM_MT_CLIMBING_MASK ) ) {
		torsoAngles[0] = ci->torso.pitchAngle;
		if ( es->eFlags & EF_PRONE ) {
			torsoAngles[0] = AngleNormalize180( torsoAngles[0] );
			if ( torsoAngles[0] > 0 ) {
				torsoAngles[0] *= 0.5f;
			} else {
				torsoAngles[0] *= 0.25f;
			}
		}
	}

	AnglesSubtract( headAngles, torsoAngles, headAngles );
	AnglesSubtract( torsoAngles, angles, torsoAngles );

	VectorSet( origin, 0, 0, es->fTorsoHeight );

	lean = GetLeanFraction( ci->leanFraction );

	if ( lean != 0.0f ) {
		torsoAngles[2] = lean * 50.0f * 0.925f;
		if ( es->eFlags & EF_CROUCHING ) {
			if ( lean > 0 ) {
				torsoAngles[2] *= 1.5f;
			} else {
				torsoAngles[2] *= 1.8f;
			}
		}

		if ( es->eFlags & EF_PRONE ) {
			origin[1] = -lean * 2.5f;
		} else if ( es->eFlags & EF_CROUCHING ) {
			origin[1] = -lean * 1.5f;
		} else {
			origin[1] = -lean;
		}

		headAngles[2] = lean * 50.0f * 0.925f;
		if ( es->eFlags & EF_CROUCHING ) {
			if ( lean > 0 ) {
				headAngles[2] *= 1.5f;
			} else {
				headAngles[2] *= 1.8f;
			}
		} else if ( es->eFlags & EF_PRONE ) {
			headAngles[2] *= 0.5f;
		}
	} else {
		torsoAngles[2] = 0;
		headAngles[2] = 0;
	}

	if ( !( es->eFlags & EF_DEAD ) ) {
		angles[1] = AngleSubtract( angles[1], ci->viewYaw );
	}
	if ( !( es->eFlags & EF_PRONE ) ) {
		angles[2] += lean * 50.0f * 0.075f;
	} else {
		angles[0] += es->fTorsoPitch;
	}
	BG_DObjSetLocalTag( BG_DOBJ, partBits, "tag_origin", origin, angles );

	if ( es->eFlags & EF_PRONE ) {
		tagAngles[0] = 0;
		tagAngles[1] = torsoAngles[2] * -1.2f;
		tagAngles[2] = torsoAngles[2] * 0.3f;
		if ( es->fTorsoPitch != 0 || es->fWaistPitch != 0 ) {
			tagAngles[0] += AngleSubtract( es->fTorsoPitch, es->fWaistPitch );
		}
		BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "back_low", tagAngles );

		tagAngles[0] = 0;
		tagAngles[1] = torsoAngles[1] * 0.1f - torsoAngles[2] * 0.2f;
		tagAngles[2] = torsoAngles[2] * 0.2f;
		BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "back_mid", tagAngles );

		tagAngles[0] = torsoAngles[0];
		tagAngles[1] = torsoAngles[1] * 0.8f - torsoAngles[2] * -1.0f;
		tagAngles[2] = torsoAngles[2] * -0.2f;
		BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "back_up", tagAngles );
	} else {
		tagAngles[0] = torsoAngles[0] * 0.2f;
		tagAngles[1] = torsoAngles[1] * 0.4f;
		tagAngles[2] = torsoAngles[2] * 0.5f;
		if ( es->fTorsoPitch != 0 || es->fWaistPitch != 0 ) {
			tagAngles[0] += AngleSubtract( es->fTorsoPitch, es->fWaistPitch );
		}
		BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "back_low", tagAngles );

		tagAngles[0] = torsoAngles[0] * 0.3f;
		tagAngles[1] = torsoAngles[1] * 0.4f;
		tagAngles[2] = torsoAngles[2] * 0.5f;
		BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "back_mid", tagAngles );

		tagAngles[0] = torsoAngles[0] * 0.5f;
		tagAngles[1] = torsoAngles[1] * 0.2f;
		tagAngles[2] = torsoAngles[2] * -0.6f;
		BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "back_up", tagAngles );
	}

	tagAngles[0] = headAngles[0] * 0.3f;
	tagAngles[1] = headAngles[1] * 0.3f;
	tagAngles[2] = 0;
	BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "neck", tagAngles );

	tagAngles[0] = headAngles[0] * 0.7f;
	tagAngles[1] = headAngles[1] * 0.7f;
	tagAngles[2] = headAngles[2] * -0.3f;
	BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "head", tagAngles );

	VectorClear( headAngles );
	if ( es->fWaistPitch != 0 || es->fTorsoPitch != 0 ) {
		headAngles[0] = AngleSubtract( es->fWaistPitch, es->fTorsoPitch );
	}
	BG_DObjSetControlTagAngles( BG_DOBJ, partBits, "pelvis", headAngles );
}
#pragma optimize("p",off)

void BG_PlayerAnimation( BG_DOBJ_PARM, entityState_t *es, clientInfo_t *ci ) {
	void *tree;

	BG_PlayerAngles( es, ci );
	BG_AnimPlayerConditions( es, ci );

	tree = ci->animTree;
	BG_PlayerAnimation_VerifyAnim( &ci->legs, tree );
	BG_PlayerAnimation_VerifyAnim( &ci->torso, tree );

	BG_RunLerpFrameRate( ci, &ci->legs, es->legsAnim, es );
	BG_RunLerpFrameRate( ci, &ci->torso, es->torsoAnim, es );
}

/*
==================
BG_UpdatePlayerDObj

  Rebuilds the player's DObj out of the model and attach names ClientEndFrame
  copied into the clientInfo_t, but only when the weapon changed or the torso
  animation asked for it.

  The client also registers every model through trap_R_RegisterModel, keeps the
  handle in DObjModel.boneName, and appends the held weapon's world model.
==================
*/
void BG_UpdatePlayerDObj( BG_DOBJ_PARM, entityState_t *es, clientInfo_t *ci ) {
	DObjModel models[MAX_ATTACHED_MODELS + 2];  // body, attachments, the client's weapon
	int weapon;
	int i;
	void *tree;
	qboolean dobjExists;
	int modelCount;

	BG_DEAD_STATEMENTS();
	dobjExists = trap_DObjExists( BG_DOBJ );

	weapon = es->weapon;
	if ( es->eFlags & EF_TURRET_ACTIVE ) {
		// on a turret the player holds nothing
		weapon = 0;
	}

	if ( !ci->infoValid || !ci->modelName[0] ) {
		trap_SafeDObjFree( es->number, qtrue );
		return;
	}

	if ( dobjExists ) {
		if ( ci->dobjWeapon == weapon && !ci->dobjNeedsUpdate ) {
			return;
		}
		trap_SafeDObjFree( es->number, qfalse );
	}

	tree = ci->animTree;

	models[0].boneName = 0;
	models[0].model = BG_GetXModel( ci->modelName );
	models[0].tagName = NULL;
	modelCount = 1;

	for ( i = 0 ; i < MAX_ATTACHED_MODELS ; i++ ) {
		if ( !ci->attachModelNames[i][0] ) {
			continue;
		}
		models[modelCount].boneName = 0;
		models[modelCount].model = BG_GetXModel( ci->attachModelNames[i] );
		models[modelCount].tagName = ci->attachTagNames[i];
		modelCount++;
	}

	BG_DObjCreate( models, (unsigned short)modelCount, tree, es->number );

	ci->dobjWeapon = weapon;
	ci->dobjNeedsUpdate = 0;
}

/*
==================
BG_FindAnims
==================
*/
void BG_FindAnims( void ) {
	Scr_FindAnim( "multiplayer", "root", &bgs_rootAnim );
	Scr_FindAnim( "multiplayer", "torso", &bgs_torsoAnim );
	Scr_FindAnim( "multiplayer", "legs", &bgs_legsAnim );
	Scr_FindAnim( "multiplayer", "turning", &bgs_turningAnim );
}

/*
==================
BG_FindAnimTree
==================
*/
static void *BG_FindAnimTree( const char *treeName, qboolean errorIfMissing ) {
	void *tree;

	tree = Scr_FindAnimTree( treeName ).anims;
	if ( !tree && errorIfMissing ) {
		Com_Error( ERR_DROP, "\x15" "Could not find animation tree '%s'", treeName );
	}

	return tree;
}

/*
==================
BG_FindAnimTrees

  Publishes the player anim tree and the three script animations the run-time
  code blends against.
==================
*/
void BG_FindAnimTrees( void ) {
	void *tree;

	tree = BG_FindAnimTree( "multiplayer", qtrue );

	bgs_animTree = tree;
	bgs_animScriptData.animTreeIndex = (int)tree;

	bgs_animScriptData.torsoAnim = bgs_torsoAnim;
	bgs_animScriptData.legsAnim = bgs_legsAnim;
	bgs_animScriptData.turningAnim = bgs_turningAnim;
}

/*
==================
BG_LoadAnimTreeInstances

  Creates every client's anim tree instance.
==================
*/
void BG_LoadAnimTreeInstances( void ) {
	void *tree;
	int i;

	tree = bgs_animTree;

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		bg_clientinfo[i].animTree = trap_XAnimCreateTree( tree );
	}
}
