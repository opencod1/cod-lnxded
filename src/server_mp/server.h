#ifndef __SERVER_H__
#define __SERVER_H__

#ifdef __QCOMMON_H__
#error "server.h must be included before qcommon.h -- see the header comment"
#endif

#include "../qcommon/qcommon.h"

/* game_mp/g_local.h's value; sizes the attachment arrays of the gentity_t and
   clientSession_t copies below. */
#ifndef MAX_ATTACHED_MODELS
#define MAX_ATTACHED_MODELS     6
#endif

#define PROTOCOL_VERSION        1

#define MAX_MASTER_SERVERS      5
#define MAX_ENT_CLUSTERS        16

#define SV_TIME_WRAP_LIMIT              0x70000000
#define SV_SNAPSHOT_COUNTER_LIMIT       0x7FFFFFFE
#define SV_CACHED_SNAP_ENTITIES_LIMIT   0x7FFFBFFE
#define SV_CACHED_SNAP_CLIENTS_LIMIT    0x7FFFEFFE
#define SV_ARCHIVED_SNAP_FRAMES_LIMIT   0x7FFFFB4E
#define SV_ARCHIVED_SNAP_BUFFER_LIMIT   0x7DFFFFFE
#define SV_CACHED_SNAP_FRAMES_LIMIT     0x7FFFFDFE

#define SV_CACHED_SNAPSHOT_FRAMES_BYTES     0x00440000
#define SV_CACHED_SNAPSHOT_ENTITIES_BYTES   0x02130000
#define SV_ARCHIVED_SNAPSHOT_FRAMES_BYTES   0x00002580
#define SV_ARCHIVED_SNAPSHOT_BUFFER_BYTES   0x02000000
#define SV_CACHED_SNAPSHOT_CLIENTS_BYTES    0x00003800

#define CS_SCRIPT_KV_BASE       140
#define CS_SCRIPT_KV_COUNT      64

#define CS_SERVERINFO           0
#define CS_SYSTEMINFO           1

typedef enum clientConnectState_e {
	CS_FREE      = 0x0,
	CS_ZOMBIE    = 0x1,
	CS_CONNECTED = 0x2,
	CS_PRIMED    = 0x3,
	CS_ACTIVE    = 0x4,
} clientConnectState_t;

typedef enum sessionState_e {
	STATE_PLAYING      = 0x0,
	STATE_DEAD         = 0x1,
	STATE_SPECTATOR    = 0x2,
	STATE_INTERMISSION = 0x3,
} sessionState_t;

typedef enum clientConnected_e {
	CON_DISCONNECTED = 0x0,
	CON_CONNECTING   = 0x1,
	CON_CONNECTED    = 0x2,
} clientConnected_t;

#define GAME_INIT               0
#define GAME_SHUTDOWN           1
#define GAME_CLIENT_CONNECT     2
#define GAME_CLIENT_BEGIN       3
#define GAME_CLIENT_USERINFO_CHANGED 4
#define GAME_CLIENT_DISCONNECT  5
#define GAME_CLIENT_COMMAND     6
#define GAME_CLIENT_THINK       7
#define GAME_UPDATE_CVARS       9
#define GAME_RUN_FRAME          10
#define GAME_CONSOLE_COMMAND_SV 11
#define GAME_SCRIPT_FAR_HOOK    12
#define GAME_GET_MATCH_STATE    16
#define GAME_GET_ARCHIVE_TIME   18
#define GAME_GET_CLIENT_SCORE   20

typedef struct trajectory_t {
	int trType;
	int trTime;
	int trDuration;
	vec3_t trBase;
	vec3_t trDelta;
} trajectory_t;

typedef struct entityState_s {
	int number;
	int eType;
	int eFlags;
	trajectory_t pos;
	trajectory_t apos;
	int time;
	int time2;
	vec3_t origin2;
	vec3_t angles2;
	int otherEntityNum;
	int attackerEntityNum;
	int groundEntityNum;
	int constantLight;
	int loopSound;
	int surfType;
	int index;
	int clientNum;
	int iHeadIcon;
	int iHeadIconTeam;
	int solid;
	int eventParm;
	int eventSequence;
	int events[4];
	unsigned int eventParms[4];
	int weapon;
	int legsAnim;
	int torsoAnim;
	int leanf;
	int scale;
	int dmgFlags;
	int animMovetype;
	float fTorsoHeight;
	float fTorsoPitch;
	float fWaistPitch;
} entityState_t;

typedef struct entityShared_t {
	qboolean linked;
	int svFlags;
	int singleClient;
	qboolean bmodel;
	vec3_t mins;
	vec3_t maxs;
	int contents;
	vec3_t absmin;
	vec3_t absmax;
	vec3_t currentOrigin;
	vec3_t currentAngles;
	int ownerNum;
	int eventTime;
} entityShared_t;

typedef struct clientSession_t {
	sessionState_t sessionState;
	int forceSpectatorClient;
	int statusIcon;
	int archiveTime;
	int score;
	int deaths;
	unsigned short pers;
	byte pad_0x1A[2];               /* alignment before connected (game_mp/g_local.h) */
	clientConnected_t connected;
	usercmd_t cmd;
	usercmd_t oldcmd;
	qboolean localClient;
	qboolean predictItemPickup;
	qboolean pmoveFixed;
	char netname[32];
	int handicap;
	int maxHealth;
	int enterTime;
	int connectTime;
	int voteCount;
	int teamVoteCount;
	int complaints;
	int complaintClient;
	int complaintEndTime;
	int viewmodel;
	qboolean teamInfo;
	int clientNum;
	int sessionTeam;
	int modelIndex;
	int attachModelIndex[MAX_ATTACHED_MODELS];
	int attachTagIndex[MAX_ATTACHED_MODELS];
	char name[32];
} clientSession_t;

typedef struct gclient_s {
	playerState_t ps;
	clientSession_t sess;
	int spectatorClient;
	qboolean noclip;
	qboolean ufo;
	qboolean frozen;
	int lastCmdTime;
	int buttons;
	int oldbuttons;
	int latched_buttons;
	int wbuttons;
	int oldwbuttons;
	int latched_wbuttons;
	vec3_t oldOrigin;
	/* From +0x220C to the end the game DLL's names (game_mp/g_local.h gclient_s,
	   which gives their sources and accesses). */
	float fGunPitch;
	float fGunYaw;
	int damage_blood;
	vec3_t damage_from;
	qboolean damage_fromWorld;
	int accurateCount;
	int accuracy_shots;
	int accuracy_hits;
	int inactivityTime;
	qboolean inactivityWarning;
	int switchTeamTime;
	float currentAimSpreadScale;
	struct gentity_s *persistantPowerup;
	int portalID;
	int dropWeaponTime;
	byte reserved_0x2250[12];       /* unnamed in the game DLL too (see g_local.h) */
	int PCSpecialPickedUpCount;
	struct gentity_s *lookatEnt;
	int iLastCompassPlayerInfoEnt;
	int pingTime;
	/* bg_weapon.c's saved view and weapon angle state */
	int viewKickStartTime;
	float viewKickYaw;
	float viewKickPitch;
	vec3_t previousViewAngles;
	vec3_t swayOffsets;
	vec3_t swayAngles;
	vec3_t moveOffset;
	float idleScale;
	float recoilPitch;
	float recoilYaw;
	float recoilRoll;
	float recoilPitchSpeed;
	float recoilYawSpeed;
	int recoilState;
} gclient_t;

/* The game DLL's gentity_s (game_mp/g_local.h, which gives the sources and
   accesses for every name below); the engine uses only s, r, client and the
   frame latch. */
typedef struct gentity_s {
	entityState_t s;
	entityShared_t r;
	int worldflags;
	gclient_t       *client;
	void            *turret;
	byte inuse;
	byte physicsObject;
	byte soundCloseEnd;
	byte soundOpening;
	byte soundClosing;
	byte soundOpenEnd;
	byte soundLoop;
	byte soundOpenLoop;
	byte soundCloseLoop;
	byte soundLocked;
	byte soundOpeningQuiet;
	byte soundOpenQuietEnd;
	byte soundClosingQuiet;
	byte soundCloseQuietEnd;
	byte noise_index;
	byte watertype;
	byte waterlevel;
	byte takedamage;
	byte active;
	byte nopickup;
	byte moverState;
	byte model;
	unsigned short classname;
	int spawnflags;
	int flags;
	int eventTime;
	qboolean freeAfterEvent;
	qboolean unlinkAfterEvent;
	float physicsBounce;
	int clipmask;
	int lastFrameNum;
	struct gentity_s *parent;
	struct gentity_s *nextTrain;
	struct gentity_s *prevTrain;
	vec3_t pos1;
	vec3_t pos2;
	vec3_t pos3;
	unsigned short message;
	byte pad_0x1CA[2];              /* alignment */
	int timestamp;
	float angle;
	unsigned short target;
	unsigned short targetname;
	unsigned short team;
	byte pad_0x1DA[2];              /* alignment */
	struct gentity_s *target_ent;
	float speed;
	float closespeed;
	vec3_t movedir;
	int gDuration;
	int gDurationBack;
	int nextthink;
	void ( *think )( struct gentity_s *self );
	void ( *reached )( struct gentity_s *self );
	void ( *blocked )( struct gentity_s *self, struct gentity_s *other );
	void ( *touch )( struct gentity_s *self, struct gentity_s *other, int touchMode );
	void ( *use )( struct gentity_s *self, struct gentity_s *other, struct gentity_s *activator );
	void ( *pain )( struct gentity_s *self, struct gentity_s *attacker, int damage, const float *point, int mod, const float *dir, int hitLoc );
	void ( *die )( struct gentity_s *self, struct gentity_s *inflictor, struct gentity_s *attacker, int damage, int mod, int weapon, const float *dir, int hitLoc );
	byte reserved_0x21C[4];         /* unnamed in the game DLL too */
	void ( *controller )( struct gentity_s *self, unsigned int *partBits );
	int painDebounceTime;
	int fly_sound_debounce_time;
	int last_move_time;
	int health;
	int maxHealth;
	int damage;
	int splashDamage;
	int splashMinDamage;
	int splashRadius;
	int methodOfDeath;
	int splashMethodOfDeath;
	int count;
	struct gentity_s *chain;
	struct gentity_s *enemy;
	struct gentity_s *activator;
	struct gentity_s *teamchain;
	struct gentity_s *teammaster;
	float wait;
	float random;
	int radius;
	float delay;
	int TargetFlag;
	float duration;
	vec3_t rotate;
	vec3_t TargetAngles;
	struct gitem_s *item;
	vec3_t dl_color;
	int key;
	float harc;
	float varc;
	int missionLevel;
	qboolean is_dead;
	int start_size;
	int end_size;
	byte reserved_0x2C4[4];         /* unnamed in the game DLL too */
	unsigned short spawnitem;
	byte pad_0x2CA[2];              /* alignment */
	int clipCount;
	int grenadeExplodeTime;
	int grenadeFired;
	int mg42ClampTime;
	unsigned short track;
	byte reserved_0x2DE[6];         /* unnamed in the game DLL too */
	struct entityLinkInfo_s *linkInfo;
	struct gentity_s *firstChild;
	byte attachModelIndex[MAX_ATTACHED_MODELS];
	unsigned short attachTagName[MAX_ATTACHED_MODELS];
	byte pad_0x2FE[2];              /* alignment */
	int spawnCount;
	struct gentity_s *nextFree;
	int voiceChatSquelch;
	int voiceChatPreviousTime;
	int lastBurnedFrameNumber;
} gentity_t;

typedef struct svEntity_t {
	struct worldSector_t *worldSector;
	struct svEntity_t *nextEntityInWorldSector;
	entityState_t baseline;
	int baselineSvFlags;
	int baselineSingleClient;
	float baselineAbsmin[3];
	float baselineAbsmax[3];
	int numClusters;
	int clusternums[MAX_ENT_CLUSTERS];
	int lastCluster;
	int areanum;
	int areanum2;
	int linkcontents;
	float linkmin[2];
	float linkmax[2];
} svEntity_t;

typedef struct server_t {
	serverState_t state;
	qboolean restarting;
	int serverId;
	int checksumFeed;
	int timeResidual;
	int nextFrameTime;
	struct cmodel_t *models[256];
	char            *configstrings[MAX_CONFIGSTRINGS];
	svEntity_t svEntities[MAX_GENTITIES];

	const char      *entityParsePoint;

	gentity_t       *gentities;
	int gentitySize;
	int num_entities;
	playerState_t   *gameClients;
	int gameClientSize;

	int bpsWindow[MAX_BPS_WINDOW];
	int bpsWindowSteps;
	int bpsTotalBytes;
	int bpsMaxBytes;
	int ubpsWindow[MAX_BPS_WINDOW];
	int ubpsTotalBytes;
	int ubpsMaxBytes;
	float ucompAve;
	int ucompNum;
} server_t;

typedef struct clientSnapshot_t {
	playerState_t ps;
	int num_entities;
	int num_clients;
	int first_entity;
	int first_client;
	unsigned int messageSent;
	unsigned int messageAcked;
	int messageSize;
} clientSnapshot_t;

typedef struct reliableCommands_t {
	char command[MAX_STRING_CHARS];
	int cmdTime;
	int cmdType;
} reliableCommands_t;

typedef struct client_t {
	int state;
	qboolean sendAsActive;
	const char      *dropReason;
	char userinfo[MAX_INFO_STRING];

	reliableCommands_t reliableCommands[MAX_RELIABLE_COMMANDS];
	int reliableSequence;
	int reliableAcknowledge;
	int reliableSent;
	int messageAcknowledge;

	int gamestateMessageNum;
	int challenge;

	usercmd_t lastUsercmd;
	int lastClientCommand;
	char lastClientCommandString[MAX_STRING_CHARS];
	gentity_t       *gentity;
	char name[MAX_NAME_LENGTH];

	char downloadName[MAX_QPATH];
	fileHandle_t download;
	int downloadSize;
	int downloadCount;
	int downloadClientBlock;
	int downloadCurrentBlock;
	int downloadXmitBlock;
	byte            *downloadBlocks[MAX_DOWNLOAD_WINDOW];
	int downloadBlockSize[MAX_DOWNLOAD_WINDOW];
	qboolean downloadEOF;
	int downloadSendTime;

	int deltaMessage;
	int nextReliableTime;
	int lastPacketTime;
	int lastConnectTime;
	int nextSnapshotTime;
	qboolean rateDelayed;
	int timeoutCount;

	clientSnapshot_t frames[PACKET_BACKUP];
	int ping;
	int rate;
	int snapshotMsec;
	int pureAuthentic;

	netchan_t netchan;

	unsigned short scriptId;
	int bIsTestClient;
	int serverId;
} client_t;

typedef struct challenge_t {
	netadr_t adr;
	int challenge;
	int time;
	int pingTime;
	int firstTime;
	int firstPing;
	qboolean connected;
} challenge_t;

typedef struct archivedSnapshot_s {
	int start;
	int len;
} archivedSnapshot_t;

typedef struct cachedSnapshot_s {
	int archivedFrame;
	int time;
	int num_entities;
	int first_entity;
	int num_clients;
	int first_client;
	int usesDelta;
} cachedSnapshot_t;

typedef struct archivedEntity_s {
	entityState_t s;
	int svFlags;
	int singleClient;
	float absmin[3];
	float absmax[3];
} archivedEntity_t;

typedef struct cachedClient_s {
	int havePlayerState;
	byte cs[92];
	playerState_t ps;
} cachedClient_t;

#define SV_NUM_ARCHIVED_SNAPSHOT_FRAMES     1200
#define SV_NUM_CACHED_SNAPSHOT_FRAMES       512
#define SV_NUM_CACHED_SNAPSHOT_ENTITIES     0x4000
#define SV_NUM_CACHED_SNAPSHOT_CLIENTS      4096

#define SV_SNAPSHOT_CLIENT_SIZE 92

typedef struct serverStatic_t {
	qboolean initialized;
	int time;
	int snapFlagServerBit;

	client_t        *clients;
	int numSnapshotEntities;
	int numSnapshotClients;
	int nextSnapshotEntities;
	int nextSnapshotClients;

	entityState_t   *snapshotEntities;
	void            *snapshotClients;
	qboolean archiveEnabled;
	int nextArchivedSnapshotFrames;

	archivedSnapshot_t  *archivedSnapshotFrames;
	byte                *archivedSnapshotBuffer;
	int nextArchivedSnapshotBuffer;
	int nextCachedSnapshotEntities;
	int nextCachedSnapshotClients;
	int nextCachedSnapshotFrames;
	void                *cachedSnapshotFrames;
	void                *cachedSnapshotEntities;
	void                *cachedSnapshotClients;

	int nextHeartbeatTime;
	challenge_t challenges[MAX_CHALLENGES];
	netadr_t redirectAddress;
	netadr_t authorizeAddress;
	void            *pOOBProf;
} serverStatic_t;

#define SVS_CACHED_ENTITIES     ( (archivedEntity_t *)svs.cachedSnapshotFrames )
#define SVS_CACHED_CLIENTS      ( (cachedClient_t *)svs.cachedSnapshotEntities )
#define SVS_CACHED_FRAMES       ( (cachedSnapshot_t *)svs.cachedSnapshotClients )

extern server_t sv;
extern serverStatic_t svs;

extern cvar_t   *sv_gametype;
extern cvar_t   *sv_mapname;
extern cvar_t   *sv_privateClients;
extern cvar_t   *sv_hostname;
extern cvar_t   *sv_maxclients;
extern cvar_t   *sv_maxRate;
extern cvar_t   *sv_minPing;
extern cvar_t   *sv_maxPing;
extern cvar_t   *sv_floodProtect;
extern cvar_t   *sv_allowAnonymous;
extern cvar_t   *sv_showCommands;
extern cvar_t   *sv_serverid;
extern cvar_t   *sv_pure;
extern cvar_t   *sv_rconPassword;
extern cvar_t   *sv_privatePassword;
extern cvar_t   *sv_fps;
extern cvar_t   *sv_timeout;
extern cvar_t   *sv_zombietime;
extern cvar_t   *sv_allowDownload;
extern cvar_t   *sv_reconnectlimit;
extern cvar_t   *sv_showloss;
extern cvar_t   *sv_padPackets;
extern cvar_t   *sv_killserver;
extern cvar_t   *sv_onlyVisibleClients;
extern cvar_t   *sv_showAverageBPS;
extern cvar_t   *sv_mapRotation;
extern cvar_t   *sv_mapRotationCurrent;

extern cvar_t   *sv_master[MAX_MASTER_SERVERS];

extern netadr_t sv_masterAdr[MAX_MASTER_SERVERS];

extern vm_t     *vm;

extern int xanim_activePoolSlot;
extern int xmodel_enforceExist;
extern int sv_rollingServerId;
#include "../client_mp/cl_refapi.h"
extern int sv_rconLastTime;

void Scr_SetLoading( int bLoading );

#define SV_HUNK_LOW_PERM        hunk_low.permanent
#define SV_HUNK_LOW_TEMP        hunk_low.temp
#define SV_HUNK_GAME_BASE       hunk_low.mark

void SV_SetConfigstring( unsigned int index, const char *val );
void SV_GetConfigstring( unsigned int index, char *buffer, int bufferSize );
const char *SV_GetConfigstringConst( int start, int max, const char *key );
void SV_SetConfigValueForKey( int start, int max, const char *key, const char *value );
void SV_SetUserinfo( int index, const char *userinfo );
void SV_GetUserinfo( int index, char *buffer, int bufferSize );
void SV_CreateBaseline( void );
void SV_BoundMaxClients( int minimum );
void SV_Startup( void );
void SV_ChangeMaxClients( void );
void SV_SetExpectedHunkUsage( const char *mapname );
void SV_ClearServer( void );
void SV_EnableArchivedSnapshot( qboolean enable );
void SV_InitArchivedSnapshot( void );
void SV_SpawnServer( const char *server );
void SV_Init( void );
void SV_FinalMessage( const char *message );
void SV_FreeClients( void );
void SV_Shutdown( const char *finalmsg );

int SV_CanReplaceServerCommand( client_t *client, const char *cmd );
void SV_AddServerCommand( client_t *client, int isReliable, const char *cmd );
void QDECL SV_SendServerCommand( client_t *client, int isReliable, const char *fmt, ... );
void SV_MasterHeartbeat( const char *hbname );
void SV_MasterGameCompleteStatus( void );
void SV_MasterShutdown( void );
char *SV_ExpandNewlines( const char *string );
int SV_GetClientScore( client_t *client );
void SV_FlushRedirect( char *outputbuf );
void SV_ConnectionlessPacket( netadr_t from, msg_t *msg );
void SV_PacketEvent( netadr_t from, msg_t *msg );
void SV_CalcPings( void );
void SV_FreeClientScriptId( client_t *client );
void SV_CheckTimeouts( void );
qboolean SV_CheckPaused( void );
void SV_RunFrame( void );
void SV_BotUserMove( client_t *client );
void SV_Frame( int msec );

void SV_AddOperatorCommands( void );
void SV_DropClient( client_t *drop, const char *reason );
#ifdef DECL_ORDER_SV_CLIENT_MP	/* decl order: sv_client_mp.c */
void SV_FreeClientScriptPers( void );
void SV_ClientEnterWorld( client_t *cl, usercmd_t *cmd );
void SV_DelayDropClient( client_t *cl, const char *reason );
void SV_ClientThink( client_t *cl, usercmd_t *cmd );
static void SV_CloseDownload( client_t *cl );
void SV_StopDownload_f( client_t *cl );
void SV_DoneDownload_f( client_t *cl );
void SV_RetransmitDownload_f( client_t *cl );
void SV_BeginDownload_f( client_t *cl );
static void SV_Disconnect_f( client_t *cl );
static void SV_ResetPureClient_f( client_t *cl );
static void SV_UpdateUserinfo_f( client_t *cl );
#endif	/* decl order: sv_client_mp.c */
void SV_ClientThink( client_t *cl, usercmd_t *cmd );
void SV_ExecuteClientMessage( client_t *cl, msg_t *msg );
void SV_SendClientGameState( client_t *client );
void SV_ClientEnterWorld( client_t *cl, usercmd_t *cmd );
int MSG_ReadBitsCompress( const byte *input, byte *outputBuf, int readsize );
void SV_SendClientMessages( void );
void SV_SendClientSnapshot( client_t *client );
void SV_ArchiveSnapshot( void );
void SV_ShutdownGameProgs( void );
void SV_InitGameProgs( int matchState );
void SVC_Status( netadr_t from );
void SVC_GameCompleteStatus( netadr_t from );
void SVC_Info( netadr_t from );
void SVC_RemoteCommand( netadr_t from, msg_t *msg );
void SV_GetChallenge( netadr_t from );
void SV_DirectConnect( netadr_t from );
void SV_AuthorizeIpPacket( netadr_t from );
#ifdef DECL_ORDER_SV_NET_CHAN_MP	/* decl order: sv_net_chan_mp.c */
void SV_Netchan_Transmit( client_t *client, byte *data, int length );
void SV_Netchan_TransmitNextFragment( netchan_t *chan );
void SV_Netchan_AddOOBProfilePacket( int iSize );
void SV_Netchan_SendOOBPacket( int length, const void *data, netadr_t to );
void SV_Netchan_UpdateProfileStats( void );
void SV_Netchan_Decode( client_t *client, byte *data, int length );
#endif	/* decl order: sv_net_chan_mp.c */
void SV_Netchan_Decode( client_t *client, byte *data, int len );

void MSG_BeginReading( msg_t *msg );
int MSG_ReadByte( msg_t *msg );
int MSG_ReadShort( msg_t *msg );
int MSG_ReadLong( msg_t *msg );
char *MSG_ReadStringLine( msg_t *msg );
void MSG_WriteReliableCommandToBuffer( const char *pszCommand, char *pszBuffer, int iBufferSize );

qboolean Netchan_Process( netchan_t *chan, msg_t *msg );
qboolean NET_CompareBaseAdr( netadr_t a, netadr_t b );
qboolean NET_StringToAdr( const char *s, netadr_t *a );
char *NET_AdrToString( netadr_t a );
qboolean QDECL NET_OutOfBandPrint( netsrc_t sock, netadr_t adr, const char *format, ... );
void NetProf_PrepProfiling( void **pProf );
void NetProf_AddPacket( netProfileStream_t *pStream, int iSize, int bFragment );

int SV_GameSystemCalls( int *parms );
void NET_Sleep( int msec );
void *Hunk_AllocAlignInternal( int size, int align );
void Cmd_TokenizeString2( const char *text_in, int max_tokens );
void CL_MapLoading( void );
#ifdef DECL_ORDER_SV_CCMDS_MP	/* decl order: sv_ccmds_mp.c */
void SV_RemoveOperatorCommands( void );
void SV_Heartbeat_f( void );
static void SV_KickNum_f( void );
static void SV_Serverinfo_f( void );
static void SV_Systeminfo_f( void );
static void SV_DumpUser_f( void );
static void SV_KillServer_f( void );
static void SV_GameCompleteStatus_f( void );
void SV_ScriptUsage_f( void );
void SV_StringUsage_f( void );
#endif	/* decl order: sv_ccmds_mp.c */
void SV_Heartbeat_f( void );
void SV_DelayDropClient( client_t *cl, const char *reason );
void SV_RemoveOperatorCommands( void );
void CIN_StopCinematic( int handle );
void CM_LoadMap( const char *name, qboolean clientload, int *checksum );
void Com_LoadSoundAliases( const char *name, int localized );
void FS_ClearPakReferences( int flags );
const char *FS_LoadedPakChecksums( void );
const char *FS_LoadedPakNames( void );
const char *FS_ReferencedPakChecksums( void );
const char *FS_ReferencedPakNames( void );
void Info_SetValueForKey_Big( char *s, const char *key, const char *value );
void RemoveRefToObject( unsigned short id );
void Scr_FreeValue( unsigned short id );

#endif
