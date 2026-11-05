#ifndef G_DECL_ORDER_H
#define G_DECL_ORDER_H

struct DObjAnimMat_s;
struct XAnimTree_s;
struct XAnim_s;
struct XModel_s;
struct g_hudelem_s;
struct gentity_s;
struct matrix43_s;
struct scr_classStruct_s;
struct weaponFireInfo_s;

void G_SetClientContents( struct gentity_s *ent );
void ClientThink( int clientNum );
int GetFollowPlayerState( int clientNum, playerState_t *ps );
void G_SetClientSound( struct gentity_s *ent );
void ClientIntermissionThink( struct gentity_s *ent );
void IntermissionClientEndFrame( struct gentity_s *ent );
void GScr_AddFieldsForClient( unsigned short classnum );
void Scr_SetClientField( gclient_t *client, unsigned int fieldnum );
void Scr_GetClientField( gclient_t *client, unsigned int fieldnum );
void G_AddLean( struct gentity_s *ent, vec3_t pos );
void ClientBegin( int clientNum );
void G_SetPlayerSize( void );
void PlayerCmd_takeWeapon( unsigned int entnum );
void PlayerCmd_takeAllWeapons( unsigned int entnum );
void PlayerCmd_getCurrentWeapon( unsigned int entnum );
void PlayerCmd_hasWeapon( unsigned int entnum );
void PlayerCmd_giveStartAmmo( unsigned int entnum );
#ifdef DECL_ORDER_G_CLIENT_SCRIPT_CMD_MP
static void PlayerCmd_setAngles( unsigned int entnum );
#endif
void PlayerCmd_useButtonPressed( unsigned int entnum );
void PlayerCmd_attackButtonPressed( unsigned int entnum );
void PlayerCmd_meleeButtonPressed( unsigned int entnum );
void PlayerCmd_isOnGround( unsigned int entnum );
void PlayerCmd_pingPlayer( unsigned int entnum );
void Cmd_Score_f( struct gentity_s *ent );
void G_setfog( const char *fogString );
qboolean Cmd_FollowCycle_f( struct gentity_s *ent, int dir );
qboolean G_IsPlaying( struct gentity_s *ent );
qboolean CheatsOk( struct gentity_s *ent );
char *ConcatArgs( int start );
void SanitizeString( char *in, char *out );
void Cmd_God_f( struct gentity_s *ent );
void Cmd_Notarget_f( struct gentity_s *ent );
void Cmd_Noclip_f( struct gentity_s *ent );
void Cmd_UFO_f( struct gentity_s *ent );
void Cmd_Kill_f( struct gentity_s *ent );
void G_SayTo( struct gentity_s *ent, struct gentity_s *other, int mode, int color, const char *name, const char *message );
void Cmd_GameCommand_f( struct gentity_s *ent );
void Cmd_Where_f( struct gentity_s *ent );
void Cmd_EntityCount_f( struct gentity_s *ent );
unsigned short G_GetHitLocationString( int hitLoc );
int G_GetHitLocationIndexFromString( unsigned short name );
int G_IndexForMeansOfDeath( const char *name );
void AddScore( struct gentity_s *ent, int score );
void LookAtKiller( struct gentity_s *self, struct gentity_s *inflictor, struct gentity_s *attacker );
void G_DamageClient( struct gentity_s *targ, struct gentity_s *inflictor, struct gentity_s *attacker, const vec3_t dir, const vec3_t point, int damage, int dflags, int mod, int hitLoc );
void G_DebugLine( const vec3_t start, const vec3_t end, const vec3_t color, int depthTest, int duration );
void G_DebugBox( const vec3_t mins, const vec3_t maxs, const vec3_t color, int depthTest, int duration );
void G_DebugCircle( const vec3_t org, float radius, const vec3_t color, int depthTest, qboolean flat, int duration );
void G_DebugArc( const vec3_t org, float radius, float startAngle, float endAngle, const vec3_t color, int depthTest, int duration );
#ifdef DECL_ORDER_G_HUD_MP
static void HECmd_ScaleOverTime( int elemnum );
#endif
void GScr_AddFieldsForHudElems( void );
void Scr_GetHudElemField( int elemnum, int fieldnum );
void Scr_SetHudElemField( int elemnum, int fieldnum );
void Scr_FreeHudElemConstStrings( struct g_hudelem_s *elem );
void HudElem_ClientDisconnect( struct gentity_s *ent );
void HudElem_DestroyAll( void );
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_GetColor( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_SetAlpha( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_GetAlpha( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_SetFontScale( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_SetAlignX( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_GetAlignX( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_SetAlignY( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_GetAlignY( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_SetFont( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_GetFont( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_SetLocalizedString( struct g_hudelem_s *elem, int fieldnum );
#endif
#ifdef DECL_ORDER_G_HUD_MP
static void HudElem_SetBoolean( struct g_hudelem_s *elem, int fieldnum );
#endif
struct g_hudelem_s *HudElem_Alloc( int clientNum, int team );
void HudElem_Free( struct g_hudelem_s *elem );
void RespawnItem( struct gentity_s *ent );
struct gentity_s *Drop_Item( struct gentity_s *ent, gitem_t *item, float angle, qboolean novelocity );
void Fill_Clip( playerState_t *ps, int weapon );
void Touch_Item_Auto( struct gentity_s *ent, struct gentity_s *other, int touchMode );
void ClearRegisteredItems( void );
qboolean IsItemRegistered( int itemIndex );
void SaveRegisteredItems( void );
void DroppedItemClearOwner( struct gentity_s *ent );
void Use_Item( struct gentity_s *ent, struct gentity_s *other, struct gentity_s *activator );
void SendScoreboardMessageToAllIntermissionClients( void );
void CalculateRanks( void );
void G_RunThink( struct gentity_s *ent );
void G_UpdateCvars( void );
#ifdef DECL_ORDER_G_MAIN_MP
static int __attribute__(( cdecl )) G_CompareActivateEntScores( const void *a, const void *b );
#endif
void G_RegisterCvars( void );
void G_FreeEntities( void );
void ExitLevel( void );
void G_UpdateObjectiveToClients( void );
void G_UpdateHudElemsToClients( void );
void DebugDumpAnims( void );
void G_XAnimUpdateEnt( struct gentity_s *ent );
void G_XAnimUpdate( void );
void G_InitTurrets( void );
void G_ClientStopUsingTurret( struct gentity_s *self );
qboolean G_IsTurretUsable( struct gentity_s *turret, struct gentity_s *player );
void SP_info_camp( struct gentity_s *self );
void SP_info_null( struct gentity_s *self );
void SP_info_notnull( struct gentity_s *self );
void SP_light( struct gentity_s *self );
void SP_misc_teleporter_dest( struct gentity_s *ent );
void SP_misc_model( struct gentity_s *ent );
void use_corona( struct gentity_s *ent, struct gentity_s *other, struct gentity_s *activator );
void SP_corona( struct gentity_s *ent );
void turret_think( struct gentity_s *self );
void turret_controller( struct gentity_s *self, unsigned int *partBits );
void SP_turret( struct gentity_s *ent );
void misc_spawner_think( struct gentity_s *ent );
void misc_spawner_use( struct gentity_s *self, struct gentity_s *other, struct gentity_s *activator );
void SP_misc_spawner( struct gentity_s *ent );
void miscGunnerEnemyScan( struct gentity_s *self );
void Concussive_think( struct gentity_s *ent );
struct gentity_s *Concussive_fx( const vec3_t origin );
void G_MissileDie( struct gentity_s *self, struct gentity_s *inflictor, struct gentity_s *attacker, int damage, int mod, int weapon, const float *dir, int hitLoc );
void DynaSink( struct gentity_s *ent );
void G_RunMover( struct gentity_s *ent );
void G_Activate( struct gentity_s *ent, struct gentity_s *activator );
void G_TryDoor( struct gentity_s *ent, struct gentity_s *other, struct gentity_s *activator );
void MatchTeam( struct gentity_s *teamLeader, int moverState, int time );
void Use_Func_Rotate( struct gentity_s *ent, struct gentity_s *other, struct gentity_s *activator );
void Blocked_Door( struct gentity_s *ent, struct gentity_s *other );
struct gentity_s *G_TestEntityPosition( struct gentity_s *ent, const vec3_t origin );
void G_CreateRotationMatrix( const vec3_t angles, vec3_t matrix[3] );
void G_TransposeMatrix( const vec3_t matrix[3], vec3_t transpose[3] );
void G_RotatePoint( vec3_t point, const vec3_t matrix[3] );
void MatchTeamReverseAngleOnSlaves( struct gentity_s *teamLeader, int moverState, int time );
void ReturnToPos1( struct gentity_s *ent );
void ReturnToPos2( struct gentity_s *ent );
void GotoPos3( struct gentity_s *ent );
void ReturnToPos1Rotate( struct gentity_s *ent );
void Touch_DoorTrigger( struct gentity_s *ent, struct gentity_s *other, int touchMode );
void Think_SpawnNewDoorTrigger( struct gentity_s *ent );
void Think_SpawnNewAutoDoorTrigger( struct gentity_s *ent );
void Think_MatchTeam( struct gentity_s *ent );
void finishSpawningKeyedMover( struct gentity_s *ent );
void Door_reverse_sounds( struct gentity_s *ent );
void DoorSetSounds( struct gentity_s *ent, qboolean isRotating );
void Use_Static( struct gentity_s *ent, struct gentity_s *other, struct gentity_s *activator );
void Static_Pain( struct gentity_s *ent, struct gentity_s *attacker, int damage, const float *point, int mod, const float *dir, int hitLoc );
void SP_func_leaky( struct gentity_s *ent );
void SP_func_static( struct gentity_s *ent );
void SP_func_rotating( struct gentity_s *ent );
void SP_func_bobbing( struct gentity_s *ent );
void use_trigger_use( struct gentity_s *ent, struct gentity_s *other, struct gentity_s *activator );
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_GrenadeExplosionEffect( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_SetTeamScore( void );
#endif
void Scr_LoadLevel( void );
void GScr_FreeScripts( void );
void Scr_SetOrigin( struct gentity_s *ent, int fieldnum );
void Scr_SetAngles( struct gentity_s *ent, int fieldnum );
void Scr_SetHealth( struct gentity_s *ent, int fieldnum );
unsigned short GScr_AllocString( const char *string );
void GScr_AddEntity( struct gentity_s *ent );
void G_InitObjectives( void );
int GScr_GetScriptMenuIndex( const char *name );
void Scr_LocalizationError( int iParm, const char *error );
int GScr_GetStatusIconIndex( const char *name );
int GScr_GetHeadIconIndex( const char *name );
const char *Scr_GetGameTypeNameForScript( const char *gameType );
qboolean Scr_IsValidGameType( const char *gameType );
void Scr_LoadGameType( void );
void Scr_StartupGameType( void );
void Scr_PlayerConnect( struct gentity_s *ent );
void Scr_PlayerDisconnect( struct gentity_s *ent );
void Scr_PlayerDamage( struct gentity_s *self, struct gentity_s *inflictor, struct gentity_s *attacker, int damage, int dflags, int mod, int weapon, const vec3_t point, const vec3_t dir, int hitLoc );
void Scr_PlayerKilled( struct gentity_s *self, struct gentity_s *inflictor, struct gentity_s *attacker, int damage, int mod, int weapon, const float *dir, int hitLoc );
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void *Hunk_AllocXAnimCreate( int size );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void print( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void println( void );
#endif
void Scr_MakeGameMessage( int clientNum, const char *command );
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void iprintln( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void iprintlnbold( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_print3d( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_line( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_Assert( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_IsDefined( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_IsAlive( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetCvar( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetCvarInt( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetCvarFloat( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetTime( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_GetEntByNum( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_GetWeaponModel( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetAnimLength( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_AnimHasNotetrack( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetBrushModelCenter( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_Spawn( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_attach( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_detachAll( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_GetAttachSize( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_GetAttachModelName( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_GetAttachTagName( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_Unlink( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_EnableLinkTo( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_GetOrigin( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_GetEye( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_UseBy( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_LockDoor( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_UnlockDoor( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_IsDoorLocked( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_PlaySound( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_PlayLoopSound( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_StopLoopSound( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_Delete( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_SetModel( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_GetNormalHealth( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_SetNormalHealth( unsigned int entnum );
#endif
void ScrCmd_Show( unsigned int entnum );
void ScrCmd_Hide( unsigned int entnum );
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ScrCmd_SetContents( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_SetHintString( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetEntityNumber( unsigned int entnum );
#endif
void GScr_EnableGrenadeTouchDamage( unsigned int entnum );
void GScr_DisableGrenadeTouchDamage( unsigned int entnum );
void GScr_EnableGrenadeBounce( unsigned int entnum );
void GScr_DisableGrenadeBounce( unsigned int entnum );
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void ClearObjective( objective_t *objective );
#endif
qboolean ObjectiveStateIndexFromString( int *outState, unsigned short stateName );
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_Objective_Delete( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_Objective_Position( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_Objective_OnEntity( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_Objective_Team( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_LogPrint( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_WorldEntNumber( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_getStartTime( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_RandomInt( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_RandomFloat( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_RandomIntRange( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_RandomFloatRange( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_sin( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_cos( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_tan( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_asin( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_acos( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_atan( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_Distance( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_DistanceSquared( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_Length( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_LengthSquared( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_Closer( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_VectorDot( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_VectorNormalize( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_VectorToAngles( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_AnglesToUp( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_AnglesToRight( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_AnglesToForward( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_MusicPlay( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_MusicStop( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_SoundFade( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_PrecacheModel( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_PrecacheShellShock( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_PrecacheItem( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_PrecacheShader( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_PrecacheString( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_AmbientStop( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_RadiusDamage( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_SetPlayerIgnoreRadiusDamage( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void Scr_LoadFX( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_IsPlayer( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_IsPlayerNumber( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_SetWinningPlayer( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_Announcement( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_ClientAnnouncement( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetTeamScore( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_SetClientNameMode( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_GetTeamPlayersAlive( void );
#endif
void GScr_GetNumParts( void );
void GScr_GetPartName( void );
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_Earthquake( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_StopShellShock( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_LocalToWorldCoords( unsigned int entnum );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_MapRestart( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_ExitLevel( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_AddTestClient( void );
#endif
#ifdef DECL_ORDER_G_SCR_MAIN_MP
static void GScr_SetArchive( void );
#endif
void ( *Scr_GetMethod( const char **pName, int *pDeveloper ) )( unsigned int entnum );
void GScr_AddVector( const float *value );
int Scr_LoadRead( int len );
void SP_script_brushmodel( struct gentity_s *ent );
void SP_script_model( struct gentity_s *ent );
void SP_script_origin( struct gentity_s *ent );
void ScriptEntCmdGetCommandTimes( float *totalTime, float *accelTime, float *decelTime );
void ScriptEntCmd_MoveX( int entnum );
void ScriptEntCmd_MoveY( int entnum );
void ScriptEntCmd_MoveZ( int entnum );
void ScriptEntCmd_RotatePitch( int entnum );
void ScriptEntCmd_RotateYaw( int entnum );
void ScriptEntCmd_RotateRoll( int entnum );
void ScriptEntCmd_Solid( int entnum );
void ScriptEntCmd_NotSolid( int entnum );
void Scr_AddEntity( struct gentity_s *ent );
struct gentity_s *Scr_GetEntity( unsigned int num );
unsigned short Scr_ExecEntThread( struct gentity_s *ent, int handle, unsigned int paramcount );
void Scr_AddExecEntThread( struct gentity_s *ent, int handle, unsigned int paramcount );
void Scr_Notify( struct gentity_s *ent, unsigned short event, unsigned int paramcount );
void Scr_FreeEntityConstStrings( struct gentity_s *ent );
void Scr_FreeEntity( struct gentity_s *ent );
void GScr_SetDynamicEntityField( struct gentity_s *ent, int fieldnum );
void Scr_FreeHudElem( struct g_hudelem_s *elem );
void Scr_AddHudElem( struct g_hudelem_s *elem );
struct g_hudelem_s *Scr_GetHudElem( unsigned int num );
qboolean G_SpawnFloat( const char *key, const char *defaultString, float *out );
qboolean G_SpawnInt( const char *key, const char *defaultString, int *out );
qboolean G_SpawnVector( const char *key, const char *defaultString, float *out );
void G_DuplicateEntityFields( struct gentity_s *dest, struct gentity_s *source );
void G_DuplicateScriptFields( struct gentity_s *dest, struct gentity_s *source );
void G_SpawnEntitiesFromString( void );
unsigned short G_NewString( const char *string );
void GScr_AddFieldsForEntity( void );
void GScr_AddFieldsForRadiant( void );
void Scr_GetGenericField( void *base, int type, int ofs );
void Scr_SetGenericField( void *base, int type, int ofs );
#ifdef DECL_ORDER_G_SPAWN_MP
static void Scr_ReadOnlyField( struct gentity_s *ent, int fieldnum );
#endif
void Scr_SetEntityField( int entnum, unsigned int fieldnum );
void Scr_SetObjectField( int classnum, int objectNum, int fieldnum );
void Scr_GetEntityField( int entnum, unsigned int fieldnum );
void Scr_GetObjectField( int classnum, int objectNum, int fieldnum );
void G_SpawnGEntityFromSpawnVars( void );
char *G_AddSpawnVarToken( const char *string );
void G_ProcessIPBans( void );
void Svcmd_AddIP_f( void );
void trap_Printf( const char *fmt );
void trap_Error( const char *fmt );
void trap_Error_Localized( const char *fmt );
int trap_Milliseconds( void );
int trap_Argc( void );
void trap_Argv( int n, char *buffer, int bufferLength );
int trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode );
void trap_FS_Read( void *buffer, int len, fileHandle_t f );
int trap_FS_Write( const void *buffer, int len, fileHandle_t f );
void trap_FS_Rename( const char *from, const char *to );
void trap_FS_FCloseFile( fileHandle_t f );
int trap_FS_GetFileList( const char *path, const char *extension, char *listbuf, int bufsize );
void trap_SendConsoleCommand( int exec_when, const char *text );
void trap_Cvar_Register( vmCvar_t *cvar, const char *var_name, const char *value, int flags );
void trap_Cvar_Update( vmCvar_t *cvar );
void trap_Cvar_Set( const char *var_name, const char *value );
int trap_Cvar_VariableIntegerValue( const char *var_name );
float trap_Cvar_VariableValue( const char *var_name );
void trap_Cvar_VariableStringBuffer( const char *var_name, char *buffer, int bufsize );
void trap_LocateGameData( struct gentity_s *gEnts, int numGEntities, int sizeofGEntity_t, playerState_t *clients, int sizeofGameClient );
void trap_DropClient( int clientNum, const char *reason );
void trap_SendServerCommand( int clientNum, int reliable, const char *command );
void trap_SetConfigstring( int num, const char *string );
void trap_GetConfigstring( int num, char *buffer, int bufferSize );
const char *trap_GetConfigstringConst( int num );
void trap_GetUserinfo( int num, char *buffer, int bufferSize );
void trap_SetUserinfo( int num, const char *buffer );
void trap_GetServerinfo( char *buffer, int bufferSize );
void trap_SetBrushModel( struct gentity_s *ent );
void trap_Trace( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask );
void trap_TraceCapsule( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask );
void trap_SightTrace( int *hitOut, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int passOwnerNum, int contentmask );
void trap_SightTraceCapsule( int *hitOut, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int passOwnerNum, int contentmask );
int trap_SightTraceToEntity( const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int entityNum, int contentmask );
void trap_CM_BoxTrace( trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask );
void trap_CM_CapsuleTrace( trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask );
int trap_CM_BoxSightTrace( const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask );
int trap_CM_CapsuleSightTrace( const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask );
void trap_LocationalTrace( trace_t *results, const vec3_t start, const vec3_t end, int passEntityNum, int contentmask, const byte *dobjTracePartState );
int trap_PointContents( const vec3_t point, int passEntityNum, int contentmask );
int trap_InPVS( const vec3_t p1, const vec3_t p2 );
int trap_InPVSIgnorePortals( const vec3_t p1, const vec3_t p2 );
int trap_InSnapshot( const vec3_t origin, int entityNum );
void trap_AdjustAreaPortalState( struct gentity_s *ent, qboolean open );
int trap_AreasConnected( int area1, int area2 );
void trap_LinkEntity( struct gentity_s *ent );
void trap_UnlinkEntity( struct gentity_s *ent );
int trap_EntitiesInBox( const vec3_t mins, const vec3_t maxs, int *entityList, int maxcount, int contentmask );
int trap_EntityContact( const vec3_t mins, const vec3_t maxs, const struct gentity_s *ent );
int trap_EntityContactCapsule( const vec3_t mins, const vec3_t maxs, const struct gentity_s *ent );
void trap_GetUsercmd( int clientNum, usercmd_t *cmd );
qboolean trap_GetEntityToken( char *buffer, int bufferSize );
int trap_Com_SoundAliasString( const char *name );
int trap_Com_PickSoundAlias( const char *name );
int trap_Com_SoundAliasIndex( void *alias );
struct gentity_s *trap_AddTestClient( void );
qboolean trap_GetArchivedPlayerState( int clientNum, int *frameTime, playerState_t *ps );
int trap_SurfaceTypeFromName( const char *name );
const char *trap_SurfaceTypeToName( int surfaceType );
void trap_SnapVector( float *v );
void trap_AddDebugString( const vec3_t origin, const vec3_t color, float scale, const char *text );
void trap_AddDebugLine( const vec3_t start, const vec3_t end, const vec3_t color, int depthTest, int duration );
void trap_SetArchive( qboolean enable );
void *trap_Z_MallocInternal( int size );
void trap_Z_FreeInternal( void *ptr );
struct XAnimTree_s *trap_XAnimCreateTree( struct XAnim_s *anims );
struct XAnimTree_s *trap_XAnimCreateSmallTree( struct XAnim_s *anims );
void trap_XAnimFreeSmallTree( struct XAnimTree_s *tree );
int trap_XModelExists( const char *name );
struct XModel_s *trap_XModelGet( const char *name );
void trap_DObjCreate( DObjModel *models, unsigned short modelCount, struct XAnimTree_s *tree, int handle, unsigned short scrNotifyId );
void trap_SafeDObjFree( int handle, unsigned int releaseTree );
qboolean trap_DObjExists( struct gentity_s *ent );
struct XAnim_s *trap_XAnimGetAnims( const struct XAnimTree_s *tree );
scr_anim_t trap_XAnimGetRoot( const struct XAnimTree_s *tree );
void trap_XAnimClearTreeGoalWeights( struct XAnimTree_s *tree, scr_anim_t anim, float goalWeight );
void trap_XAnimClearGoalWeight( struct XAnimTree_s *tree, int animIndex, float goalWeight );
void trap_XAnimClearTreeGoalWeightsStrict( struct XAnimTree_s *tree, scr_anim_t anim, float goalWeight );
void trap_XAnimSetCompleteGoalWeightKnob( struct XAnimTree_s *tree, unsigned short animIndex, float goalWeight, float goalTime, float rate, unsigned short notifyIndex, int notifyFlags );
void trap_XAnimSetCompleteGoalWeightKnobAll( struct XAnimTree_s *tree, scr_anim_t anim, scr_anim_t childAnim, float goalWeight, float goalTime, float rate, unsigned short notifyIndex, int notifyFlags );
void trap_XAnimSetAnimRate( struct XAnimTree_s *tree, scr_anim_t anim, float rate );
void trap_XAnimSetTime( struct XAnimTree_s *tree, int animIndex, float time );
void trap_XAnimSetGoalWeightKnob( struct XAnimTree_s *tree, unsigned short animIndex, float goalWeight, float goalTime, float rate, unsigned short notifyIndex, int notifyFlags );
void trap_XAnimClearTree( struct XAnimTree_s *tree );
int trap_XAnimHasTime( scr_anim_t anim );
int trap_XAnimIsPrimitive( scr_anim_t anim );
int trap_XAnimGetLength( struct XAnimTree_s *tree, unsigned short animIndex );
float trap_XAnimGetLengthSeconds( scr_anim_t anim );
void trap_XAnimSetCompleteGoalWeight( struct XAnimTree_s *tree, scr_anim_t anim, float goalWeight, float goalTime, float rate, unsigned short notifyIndex, int notifyFlags );
void trap_XAnimSetGoalWeight( struct XAnimTree_s *tree, scr_anim_t anim, float goalWeight, float goalTime, float rate, unsigned short notifyIndex, int notifyFlags );
void trap_XAnimCalcAbsDelta( struct XAnimTree_s *tree, scr_anim_t anim, float *deltaRot, float *deltaMove );
void trap_XAnimCalcDelta( struct XAnimTree_s *tree, unsigned short animIndex, float *deltaPos, void *deltaQuat, int animIndexEnd );
void trap_XAnimGetRelDelta( scr_anim_t anim, float *deltaRot, float *deltaMove, float startTime, float endTime );
void trap_XAnimGetAbsDelta( scr_anim_t anim, float *deltaPos, void *deltaQuat, float time );
int trap_XAnimIsLooped( scr_anim_t anim );
int trap_XAnimNotetrackExists( scr_anim_t anim, unsigned short notetrack );
float trap_XAnimGetTime( struct XAnimTree_s *tree, scr_anim_t anim );
float trap_XAnimGetWeight( struct XAnimTree_s *tree, scr_anim_t anim );
void trap_DObjDumpInfo( struct gentity_s *ent );
qboolean trap_DObjCreateSkelForBone( struct gentity_s *ent, int boneIndex );
qboolean trap_DObjCreateSkelForBones( struct gentity_s *ent, const int *partBits );
int trap_DObjUpdateServerTime( struct gentity_s *ent, float serverTime, int stopOnNotetrack );
void trap_DObjInitServerTime( struct gentity_s *ent, float serverTime );
void trap_DObjGetHierarchyBits( struct gentity_s *ent, int boneIndex, int *partBits );
int trap_DObjCalcAnim( struct gentity_s *ent, void *partBits );
int trap_DObjCalcSkel( struct gentity_s *ent, void *partBits );
void trap_XAnimLoadAnimTree( int tree );
void trap_XAnimSaveAnimTree( struct XAnimTree_s *tree );
void trap_XAnimCloneAnimTree( const struct XAnimTree_s *from, struct XAnimTree_s *to );
int trap_DObjNumBones( struct gentity_s *ent );
int trap_DObjGetBoneIndex( struct gentity_s *ent, const char *boneName );
float *trap_DObjGetMatrixArray( struct gentity_s *ent );
void trap_DObjDisplayAnim( struct gentity_s *ent );
int trap_XAnimHasFinished( struct XAnimTree_s *tree, scr_anim_t anim );
int trap_XAnimGetNumChildren( scr_anim_t anim );
scr_anim_t trap_XAnimGetChildAt( scr_anim_t anim, int childIndex );
int trap_XModelNumBones( struct XModel_s *model );
unsigned short *trap_XModelGetBoneNames( struct XModel_s *model );
struct DObjAnimMat_s *trap_DObjGetRotTransArray( struct gentity_s *ent );
qboolean trap_DObjSetRotTransIndex( struct gentity_s *ent, const int *partBits, int boneIndex );
qboolean trap_DObjSetControlRotTransIndex( struct gentity_s *ent, const int *partBits, int boneIndex );
const char *trap_XAnimGetAnimName( scr_anim_t anim );
struct XAnimTree_s *trap_DObjGetTree( struct gentity_s *ent );
int trap_XAnimGetAnimTreeSize( struct XAnim_s *anims );
void trap_XModelDebugBoxes( struct gentity_s *ent );
void *trap_GetWeaponInfoMemory( int size, int *pPrevOwner );
void trap_FreeWeaponInfoMemory( int iSource );
void trap_FreeClientScriptPers( void );
void *trap_Hunk_AllocInternal( int size );
void *trap_Hunk_AllocLowInternal( int size );
void *trap_Hunk_AllocAlignInternal( int size, int align );
void *trap_Hunk_AllocLowAlignInternal( int size, int align );
void *trap_Hunk_AllocateTempMemoryInternal( int size );
void trap_Hunk_FreeTempMemoryInternal( void *buf );
void dllEntry( int ( __attribute__(( cdecl )) *syscallptr )( int arg,... ) );
int PASSFLOAT( float x );
int trap_RealTime( void *qtime );
void trap_ResetEntityParsePoint( void );
void target_location_linkup( struct gentity_s *ent );
void SP_target_location( struct gentity_s *self );
qboolean OnSameTeam( struct gentity_s *ent1, struct gentity_s *ent2 );
struct gentity_s *Team_GetLocation( struct gentity_s *ent );
void CheckTeamStatus( void );
void G_GrenadeTouchTriggerDamage( struct gentity_s *attacker, const vec3_t start, const vec3_t end, int damage, int mod );
void G_Trigger( struct gentity_s *self, struct gentity_s *other );
void InitTrigger( struct gentity_s *self );
void InitSentientTrigger( struct gentity_s *self );
void multi_wait( struct gentity_s *ent );
void multi_trigger( struct gentity_s *ent, struct gentity_s *activator );
void Use_Multi( struct gentity_s *ent, struct gentity_s *other, struct gentity_s *activator );
void Touch_Multi( struct gentity_s *self, struct gentity_s *other, int touchMode );
void hurt_think( struct gentity_s *ent );
void hurt_use( struct gentity_s *self, struct gentity_s *other, struct gentity_s *activator );
void SP_trigger_once( struct gentity_s *ent );
void Use_trigger_damage( struct gentity_s *self, struct gentity_s *other, struct gentity_s *activator );
void Pain_trigger_damage( struct gentity_s *self, struct gentity_s *attacker, int damage, const float *point, int mod, const float *dir, int hitLoc );
void Die_trigger_damage( struct gentity_s *self, struct gentity_s *inflictor, struct gentity_s *attacker, int damage, int mod, int weapon, const float *dir, int hitLoc );
void explosive_indicator_think( struct gentity_s *ent );
void SP_trigger_lookat( struct gentity_s *ent );
int G_FindConfigstringIndex( const char *name, int start, int max, qboolean create, const char *fieldname );
int G_ModelIndex( const char *name );
const char *G_ModelName( int modelIndex );
int G_TagIndex( const char *name );
void G_SetModel( struct gentity_s *ent, const char *modelName );
void G_SafeDObjFree( struct gentity_s *ent );
int G_DObjUpdateServerTime( struct gentity_s *ent, int stopOnNotetrack );
qboolean G_DObjSetLocalTag( struct gentity_s *ent, int *partBits, const char *tagName, const vec3_t origin, const vec3_t angles );
qboolean G_DObjSetControlTagAngles( struct gentity_s *ent, int *partBits, const char *tagName, const vec3_t angles );
void G_DObjCalcPose( struct gentity_s *ent );
void G_DObjCalcBone( struct gentity_s *ent, int boneIndex );
float *G_DObjGetLocalTagMatrix( struct gentity_s *ent, const char *tagName );
qboolean G_DObjGetWorldTagMatrix( struct gentity_s *ent, const char *tagName, void *outMatrix );
int G_ShellShockIndex( const char *name );
byte G_SoundAliasIndex( const char *name );
struct gentity_s *G_Find( struct gentity_s *from, int fieldofs, unsigned short match );
struct gentity_s *G_FindStr( struct gentity_s *from, int fieldofs, const char *match );
void G_SetMovedir( vec3_t angles, vec3_t movedir );
void G_InitGentity( struct gentity_s *e );
struct gentity_s *G_SpawnPlayerClone( void );
struct gentity_s *G_TempEntity( const vec3_t origin, int event );
void G_PlaySoundAliasAtPoint( const vec3_t origin, byte alias );
void G_PlaySoundAlias( struct gentity_s *ent, byte alias );
char *vtos( const vec3_t v );
void G_AddPredictableEvent( struct gentity_s *ent, int event, int eventParm );
void G_AddEvent( struct gentity_s *ent, int event, int eventParm );
void G_SetOrigin( struct gentity_s *ent, const vec3_t origin );
void G_SetAngle( struct gentity_s *ent, const vec3_t angles );
qboolean infront( struct gentity_s *self, struct gentity_s *other );
void G_SetConstString( unsigned short *dest, const char *string );
qboolean G_EntDetach( struct gentity_s *ent, const char *modelName, const char *tagName );
void G_EntDetachAll( struct gentity_s *ent );
qboolean G_EntLinkTo( struct gentity_s *child, struct gentity_s *parent, const char *tagName );
qboolean G_EntLinkToWithOffset( struct gentity_s *child, struct gentity_s *parent, const char *tagName, const vec3_t originOffset, const vec3_t anglesOffset );
void G_EntUnlink( struct gentity_s *ent );
qboolean G_EntIsLinkedTo( struct gentity_s *child, struct gentity_s *parent );
void G_UpdateTagInfo( struct gentity_s *ent, qboolean updateBoneIndex );
void G_UpdateTagInfoOfChildren( struct gentity_s *parent, qboolean updateBoneIndex );
void G_CalcTagParentAxis( struct gentity_s *child, struct matrix43_s *outAxis );
void G_CalcTagParentRelAxis( struct gentity_s *child, struct matrix43_s *outAxis );
void G_GeneralLink( struct gentity_s *ent );
void Think_GeneralLink( struct gentity_s *ent );
unsigned short G_GetGameId( struct gentity_s *ent );
char *vtosf( const vec3_t v );
void G_FreeEntityRefs( struct gentity_s *ent );
int DebugLine( const vec3_t start, const vec3_t end, int color );
void Bullet_Fire( struct gentity_s *attacker, float spread, int damage, struct weaponFireInfo_s *fireInfo, struct gentity_s *self );
qboolean LogAccuracyHit( struct gentity_s *target, struct gentity_s *attacker );
void CalcMuzzlePoint( struct gentity_s *ent, vec3_t muzzlePoint );
void SnapVectorTowards( vec3_t v, const vec3_t to );
struct gentity_s *weapon_grenadelauncher_fire( struct gentity_s *self, int weapon, const struct weaponFireInfo_s *fireInfo );
void CalcMuzzlePoints( struct gentity_s *ent, struct weaponFireInfo_s *fireInfo );
void FireWeaponMelee( struct gentity_s *ent );
void Bullet_Endpos( float spread, vec3_t end, const struct weaponFireInfo_s *fireInfo );
int Scr_GetBool( unsigned int num );
int Scr_GetInt( unsigned int num );
scr_anim_t Scr_GetAnim( unsigned int num, void *anims );
scr_animtree_t Scr_GetAnimTree( unsigned int num );
float Scr_GetFloat( unsigned int num );
const char *Scr_GetString( unsigned int num );
unsigned short Scr_GetConstString( unsigned int num );
const char *Scr_GetDebugString( unsigned int num );
const char *Scr_GetIString( unsigned int num );
unsigned short Scr_GetConstIString( unsigned int num );
void Scr_GetVector( unsigned int num, vec3_t out );
int Scr_GetFunc( int a1 );
unsigned int Scr_GetEntityNum( unsigned int num, int *classnum );
int Scr_GetType( unsigned int num );
int Scr_GetPointerType( unsigned int num );
unsigned int Scr_GetNumParam( void );
void Scr_AddBool( int value );
void Scr_AddInt( int value );
void Scr_AddFloat( float value );
int Scr_AddAnim( int a1 );
void Scr_AddUndefined( void );
void Scr_AddEntityNum( int entnum, int classnum );
void Scr_AddStruct( void );
void Scr_AddObject( unsigned short id );
void Scr_AddString( const char *string );
int Scr_AddIString( int a1 );
void Scr_AddConstString( unsigned short id );
void Scr_AddVector( const float *value );
void Scr_AddArray( void );
void Scr_AddArrayStringIndexed( unsigned short id );
void Scr_MakeArray( void );
int Scr_AddExecThread( int a1, int a2 );
void Scr_AddExecEntThreadNum( int entnum, int classnum, int handle, unsigned int paramcount );
unsigned short Scr_ExecThread( unsigned int handle, unsigned int paramcount );
unsigned short Scr_ExecEntThreadNum( int entnum, int classnum, int handle, unsigned int paramcount );
int Scr_IsThreadAlive( unsigned short thread );
void Scr_Error( const char *error );
int Scr_ErrorWithDialogMessage( int a1, int a2 );
void Scr_ParamError( unsigned int num, const char *error );
void Scr_ObjectError( const char *error );
void Scr_SetDynamicEntityField( int entnum, int classnum, unsigned short fieldnum );
void Scr_FreeEntityNum( int entnum, int classnum );
unsigned short Scr_GetEntityId( int entnum, int classnum );
void Scr_SetClassMap( struct scr_classStruct_s *classMap, unsigned int count );
void Scr_RemoveClassMap( void );
void Scr_AddClassField( unsigned short classnum, const char *name, unsigned short fieldnum );
void Scr_AddFields( const char *path, const char *extension );
unsigned short Scr_FindField( const char *name, int *type );
int Scr_GetOffset( unsigned short classnum, const char *name );
void Scr_CopyEntityNum( int sourceEntnum, int destEntnum, int classnum );
int Scr_Init( int a1, int a2 );
int Scr_Shutdown( void );
int Scr_Abort( void );
void Scr_SetLoading( int loading );
void Scr_InitSystem( int classnum, int time );
void Scr_AllocGameVariable( void );
int Scr_GetChecksum( int a1 );
int Scr_HasSourceFiles( void );
int Scr_SaveSource( int a1 );
int Scr_LoadSource( int a1 );
int Scr_SkipSource( int a1 );
int Scr_SavePre( int a1 );
int Scr_SavePost( int a1 );
int Scr_SaveShutdown( void );
int Scr_LoadPre( int a1, int a2 );
int Scr_LoadShutdown( void );
void Scr_SetString( unsigned short *dest, unsigned short id );
unsigned short Scr_AllocString( const char *string, unsigned int user );
void Scr_NotifyNum( int entnum, int classnum, unsigned short event, unsigned int paramcount );
void Scr_NotifyId( unsigned short id, unsigned short event, unsigned int paramcount );
const char *SL_ConvertToString( unsigned short id );
unsigned short SL_GetString( const char *string, unsigned char user );
unsigned short SL_GetLowercaseString( const char *string, unsigned char user );
unsigned short SL_FindLowercaseString( const char *string );
unsigned short Scr_CreateCanonicalFilename( const char *filename );
void Scr_SetTime( int time );
void Scr_RunCurrentThreads( void );
void Scr_ResetTimeout( void );
int Scr_LoadScript( const char *scriptName );
scr_animtree_t Scr_FindAnimTree( const char *treeName );
void Scr_FindAnim( const char *treeName, const char *animName, scr_anim_t *anim );
int Scr_GetFunctionHandle( const char *scriptName, const char *label );
void Scr_FreeThread( unsigned short thread );
unsigned short Scr_ConvertThreadToSave( unsigned short thread );
unsigned short Scr_ConvertThreadFromLoad( unsigned short handle );
void Scr_BeginLoadScripts( void );
int Scr_BeginLoadAnimTrees( void );
void Scr_EndLoadScripts( void );
void Scr_EndLoadAnimTrees( void );
void Scr_PrecacheAnimTrees( void *( *allocFn )( int size ) );
void Scr_FreeScripts( unsigned char sys );
void Scr_FreeGameVariable( int bComplete );
void Scr_ShutdownSystem( unsigned char sys );
int Scr_IsSystemActive( unsigned char sys );
int Scr_GetAnimsIndex( int anims );
int Scr_GetAnims( int a1 );
void *MT_Alloc( int size, int type );
void MT_Free( void *p, int size );
void *Scr_FarHook( void *scrImports );

#endif
