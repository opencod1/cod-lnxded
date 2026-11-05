#ifndef BG_DECL_ORDER_H
#define BG_DECL_ORDER_H

struct entityState_s;
struct gentity_s;

int BG_PlayAnimName( playerState_t *ps, char *animName, animBodyPart_t bodyPart, qboolean setTimer, qboolean isContinue, qboolean force );
char *BG_GetAnimString( int client, int anim );
void BG_UpdateConditionValue( int client, int condition, int value, qboolean checkConversion );
animation_t *BG_GetAnimationForIndex( int client, int index );
void BG_FindAnims( void );
void BG_FindAnimTrees( void );
void BG_LoadAnimTreeInstances( void );
void BG_PlayerAnimation( struct gentity_s *ent , struct entityState_s *es, clientInfo_t *ci );
int BG_PlayAnim( playerState_t *ps, int animNum, animBodyPart_t bodyPart, int forceDuration, qboolean setTimer, qboolean isContinue, qboolean force );
qboolean BG_IsCrouchingAnim( clientInfo_t *ci, int anim );
qboolean BG_IsProneAnim( clientInfo_t *ci, int anim );
gitem_t *BG_FindItem( const char *pickupName );
gitem_t *BG_FindItemForWeapon( int weaponIndex );
void BG_AddPredictableEventToPlayerstate( int newEvent, int eventParm, playerState_t *ps );
int BG_CheckProne( int clientNum, const vec3_t origin, const float radius, const float height, const float yaw, float *groundOffset, float *pitchDown, float *pitchUp, const qboolean skipInitialTrace, const qboolean allowFallback, const vec3_t groundNormal, void ( *traceFunc )( trace_t *, const vec3_t, const vec3_t, const vec3_t, const vec3_t, int, int ), void ( *traceDownFunc )( trace_t *, const vec3_t, const vec3_t, const vec3_t, const vec3_t, int, int ), qboolean useAltContentMask );
qboolean BG_PlayerTouchesItem( playerState_t *ps, struct entityState_s *item, int atTime );
void PM_SetProneMovementOverride( void );
void Pmove( pmove_t *pmove );
float BG_GetSpeed( const playerState_t *ps, int time );
int PM_GetEffectiveStance( const playerState_t *ps );
int PM_GetViewHeightLerpTime( const playerState_t *ps, int viewheight, int viewHeightLerpDown );
void PM_ClipVelocity( const vec3_t in, const vec3_t normal, vec3_t out, float overbounce );
void PM_AddTouchEnt( int entityNum );
void PM_AddEvent( int newEvent );
int BG_GetStackSlotForWeapon( const playerState_t *ps, int weapon, int preferredSlot );
float BG_GetMinSpreadForWeapon( const playerState_t *ps, int weaponIndex, int time );
qboolean PM_InteruptWeaponWithProneMove( void );
void BG_CalculateWeaponAngles( pmWeaponAngleState_t *state, vec3_t angles );
#ifdef DECL_ORDER_BG_WEAPON
static void BG_CalculateView_DamageKick( bgViewAngleState_t *state, vec3_t angles );
#endif
void BG_CalculateViewAngles( bgViewAngleState_t *state, vec3_t angles );
qboolean BG_IsAimDownSightWeapon( int weaponIndex );
qboolean BG_SetPlayerWeaponForSlot( playerState_t *ps, int slot, int weapon );
int BG_IsPlayerWeaponInSlot( const playerState_t *ps, int weapon, qboolean includeAltWeapons );
int BG_GetEmptySlotForWeapon( const playerState_t *ps, int weapon );
qboolean BG_IsPlayerWeaponAnAlt( int weapon, int altWeapon );
int BG_AmmoForWeapon( int weaponIndex );
int BG_ClipForWeapon( int weaponIndex );
int BG_WeaponIsClipOnly( int weaponIndex );
int BG_WeaponAmmo( const playerState_t *ps, int weapon );
void PM_ClearAimDownSightFlag( void );
int PM_WeaponAmmoAvailable( int weapon );
int BG_GetWeaponSlotForName( const char *name );
const char *BG_GetWeaponSlotNameForIndex( weapSlot_t weaponSlot );
weaponInfo_t *BG_GetInfoForWeapon( int weaponIndex );
int BG_GetWeaponForInfo( const weaponInfo_t *weaponInfo );
int BG_GetNumWeapons( void );
int BG_GetNumAmmoTypes( void );
int BG_GetAmmoTypeMax( int ammoIndex );
int BG_GetNumAmmoClips( void );
int BG_GetAmmoClipSize( int clipIndex );
int BG_GetSharedAmmoCapSize( int sharedAmmoCapIndex );
const char *BG_GetAmmoTypeName( int ammoIndex );
const char *BG_GetAmmoClipName( int clipIndex );
int BG_GetAmmoTypeForName( const char *name );
int BG_GetAmmoClipForName( const char *name );
byte BG_GetWeaponIndexForName( const char *name );
const char *BG_GetWeaponTypeName( weapType_t weaponType );
#ifdef DECL_ORDER_BG_WEAPON
static void PM_ContinueWeaponAnim( int anim );
#endif
#ifdef DECL_ORDER_BG_WEAPON
static void SetConfigString2( void *dest, const char *value );
#endif
int compare_weaponfile_names( const void *a, const void *b );
void PM_WeaponUseAmmo( int weapon, int amount );
qboolean PM_WeaponClipEmpty( int weapon );
float BG_GetHorizontalBobFactor( const playerState_t *ps, float phase, float amplitude, float maxAmplitude );

#endif
