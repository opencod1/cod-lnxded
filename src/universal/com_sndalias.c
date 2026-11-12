#include "../qcommon/qcommon.h"

extern cvar_t   *fs_homepath;
extern cvar_t   *fs_basepath;
extern char     fs_gamedir[MAX_OSPATH];

extern char     **FS_ListFilteredFiles( const char *path, const char *extension,
										char *filter, int *numfiles );
extern int      FS_FOpenFileRead_Internal( const char *qpath, fileHandle_t *file,
										   qboolean uniqueFILE, int filter_flag );
extern qboolean FS_FileExists( const char *file );
extern qboolean FS_TouchFile( const char *qpath );
extern void     FS_BuildOSPath3( const char *base, const char *game,
								 const char *qpath, char *fs_path,
								 int allowOverflow );
extern void     FS_BuildOSPath( const char *base, const char *game,
								const char *qpath, char *fs_path );
extern void     FS_Remove( const char *osPath );
extern char     **FS_ListFiles( const char *path, const char *extension, int *numfiles );

extern char     *Com_Parse( char **data_p );
extern char     *Com_ParseOnLine( char **data_p );
extern void     Com_SkipRestOfLine( char **data_p );
extern void     Com_SetCSV( qboolean enabled );
extern void     Com_UngetToken( void );

extern void     Hunk_SetLowTempMark( void );
extern void     Hunk_ClearToLowTempMark( void );

extern void     *MSS_LoadSoundFile( const char *name, int source );
extern void     MSS_StopSounds( int flag );

typedef enum {
	SND_COL_UNKNOWN     = 0,
	SND_COL_NAME        = 1,
	SND_COL_SEQUENCE    = 2,
	SND_COL_FILE        = 3,
	SND_COL_SUBTITLE    = 4,
	SND_COL_VOL_MIN     = 5,
	SND_COL_VOL_MAX     = 6,
	SND_COL_PITCH_MIN   = 7,
	SND_COL_PITCH_MAX   = 8,
	SND_COL_DIST_MIN    = 9,
	SND_COL_DIST_MAX    = 10,
	SND_COL_CHANNEL     = 11,
	SND_COL_TYPE        = 12,
	SND_COL_LOOP        = 13,
	SND_COL_PROBABILITY = 14,
	SND_COL_LOADSPEC    = 15,
	SND_COL_MASTERSLAVE = 16,

	SND_COL_COUNT       = 17
} sndAliasColumn_t;

typedef enum {
	SND_TYPE_UNKNOWN  = 0,
	SND_TYPE_LOADED   = 1,
	SND_TYPE_STREAMED = 2
} sndAliasType_t;

typedef enum {
	SND_CHANNEL_AUTO       = 0,
	SND_CHANNEL_MENU       = 1,
	SND_CHANNEL_WEAPON     = 2,
	SND_CHANNEL_VOICE      = 3,
	SND_CHANNEL_ITEM       = 4,
	SND_CHANNEL_BODY       = 5,
	SND_CHANNEL_LOCAL      = 6,
	SND_CHANNEL_MUSIC      = 7,
	SND_CHANNEL_ANNOUNCER  = 8,
	SND_CHANNEL_SHELLSHOCK = 9,

	SND_CHANNEL_COUNT      = 10
} sndAliasChannel_t;

typedef struct snd_alias_s {
	const char          *name;
	const char          *file;
	const char          *subtitle;
	void                *soundData;
	int                 pickSequence;
	float               volMin;
	float               volMax;
	float               pitchMin;
	float               pitchMax;
	float               distMin;
	float               distMax;
	int                 channel;
	int                 type;
	byte                loop;
	byte                isMaster;
	byte                isSlave;
	byte                streamExists;
	float               slavePercent;
	float               probability;
	struct snd_alias_s  *hashNext;
} snd_alias_t;

typedef struct snd_aliasBuild_s {
	char                    sourceFile[64];
	char                    name[64];
	char                    subtitle[4096];
	int                     sequence;
	char                    file[64];
	const char              *compactFile;
	float                   volMin;
	float                   volMax;
	float                   pitchMin;
	float                   pitchMax;
	float                   distMin;
	float                   distMax;
	int                     channel;
	int                     type;
	byte                    loop;
	byte                    isMaster;
	byte                    isSlave;
	byte                    pad_10EB;
	float                   slavePercent;
	float                   probability;
	int                     loadspec;
	struct snd_aliasBuild_s *dupFileNode;
	struct snd_aliasBuild_s *next;
} snd_aliasBuild_t;

#include "com_sndalias.h"

#define SND_ALIAS_MAX_COLUMNS       256
#define SND_ALIAS_HASH_MULTIPLIER   31337
#define SND_ALIAS_LOADSPEC_MAX      65535

#define SUBTITLE_FILE               "soundaliases/subtitle.st"
#define SUBTITLE_PREFIX             "SUBTITLE_"
#define SUBTITLE_PREFIX_LEN         9

static const char *snd_aliasColumnNames[] = {
	NULL,        "name",      "sequence",    "file",
	"subtitle",  "vol_min",   "vol_max",     "pitch_min",
	"pitch_max", "dist_min",  "dist_max",    "channel",
	"type",      "loop",      "probability", "loadspec",
	"masterslave"
};

static const char *snd_aliasChannelNames[] = {
	"auto", "menu",  "weapon",    "voice", "item",
	"body", "local", "music",     "announcer", "shellshock"
};

static char                snd_subtitleReference[1024];
static struct {
	const char          *currentFile;
	byte                aliasSetLoaded[SND_ALIAS_LOADED_SLOTS];
	snd_aliasGlobals_t  aliasGlobals;
	snd_aliasBuild_t    *aliasBuildHead;
	char                aliasLocalizedName[64];
	int                 aliasTableChecksum[SND_ALIAS_LOCALE_COUNT];
} snd_aliasState;
#define snd_currentFile         snd_aliasState.currentFile
#define snd_aliasSetLoaded      snd_aliasState.aliasSetLoaded
#define snd_aliasGlobals        snd_aliasState.aliasGlobals
#define snd_aliasBuildHead      snd_aliasState.aliasBuildHead
#define snd_aliasLocalizedName  snd_aliasState.aliasLocalizedName
#define snd_aliasTableChecksum  snd_aliasState.aliasTableChecksum

static void  Com_LoadedSoundList( int source );
static void  Com_StreamedSoundList( int source );
int   Com_LoadSoundAliasFile( const char *sourceName, const char *csvPath,
									 int count, int source );
void  Com_MakeSoundAliasesPermanent( int count, int source );
static snd_aliasBuild_t *Com_SortTempSoundAliases_r( snd_aliasBuild_t *head, int *count );

static int Com_HashAliasName( const char *name ) {
	unsigned int hash;

	hash = 0;
	while ( *name ) {
		hash = (unsigned int) tolower( *(const signed char *) name )
			   + hash * SND_ALIAS_HASH_MULTIPLIER;
		name++;
	}
	return (int) ( hash & ( SND_ALIAS_HASH_SIZE - 1 ) );
}

static qboolean Com_IsValidAliasName( const char *name ) {
	if ( *name < ' ' || ( !isalpha( *name ) && *name != '_' ) ) {
		return qfalse;
	}

	for ( name++ ; *name ; name++ ) {
		if ( *name < ' ' || ( !isalnum( *name ) && *name != '_' ) ) {
			return qfalse;
		}
	}
	return qtrue;
}

static snd_alias_t *Com_FindSoundAlias( const char *name, int source ) {
	snd_alias_t *alias;
	int         hash;

	if ( !name ) {
		return NULL;
	}

	hash = Com_HashAliasName( name );
	for ( alias = snd_aliasHashTable[source][hash] ;
		  alias ;
		  alias = alias->hashNext ) {
		if ( !Q_stricmp( name, alias->name ) ) {
			return alias;
		}
	}
	return NULL;
}

static void Com_LoadSoundAliasDefaults( snd_aliasBuild_t *node, qboolean defaultLoadspec ) {
	strcpy( node->sourceFile, snd_currentFile );
	node->volMin = 1.0f;
	node->volMax = 1.0f;
	node->pitchMin = 1.0f;
	node->pitchMax = 1.0f;
	node->distMin = 120.0f;
	node->distMax = 0.0f;
	node->probability = 1.0f;
	node->slavePercent = 1.0f;
	node->name[0] = '\0';
	node->sequence = 0;
	node->file[0] = '\0';
	node->subtitle[0] = '\0';
	node->channel = SND_CHANNEL_AUTO;
	node->type = SND_TYPE_LOADED;
	node->loop = 0;
	node->loadspec = (defaultLoadspec != qfalse);
	node->isMaster = 0;
	node->isSlave = 0;
	node->next = NULL;
}

static int Com_SoundAliasChannelForName( const char *name ) {
	char buffer[16384];
	int length;
	int i;

	for ( i = 0 ; i < SND_CHANNEL_COUNT ; i++ ) {
		if ( !Q_stricmp( name, snd_aliasChannelNames[i] ) ) {
			return i;
		}
	}

	length = 0;
	for ( i = 0 ; i < SND_CHANNEL_COUNT ; i++ ) {
		length += sprintf( buffer + length, "%s", snd_aliasChannelNames[i] );
		if ( i < SND_CHANNEL_ANNOUNCER ) {
			length += sprintf( buffer + length, ", " );
		} else if ( i == SND_CHANNEL_ANNOUNCER ) {
			length += sprintf( buffer + length, " or " );
		}
	}

	Com_Error( ERR_DROP,
			   "\x15Sound alias file %s: Unknown sound channel '%s'; should be %s\n",
			   snd_currentFile, name, buffer );
	return SND_CHANNEL_AUTO;
}

static int Com_SoundAliasTypeForName( const char *name ) {
	if ( !Q_stricmp( name, "streamed" ) ) {
		return SND_TYPE_STREAMED;
	}
	if ( !Q_stricmp( name, "loaded" ) ) {
		return SND_TYPE_LOADED;
	}

	Com_Error( ERR_DROP,
			   "\x15Sound alias file %s: Unknown sound type '%s'; should be streamed or loaded\n",
			   snd_currentFile, name );
	return SND_TYPE_UNKNOWN;
}

static byte Com_SoundAliasLoop( const char *value ) {
	if ( !Q_stricmp( value, "looping" ) ) {
		return qtrue;
	}
	if ( !Q_stricmp( value, "nonlooping" ) ) {
		return qfalse;
	}

	Com_Error( ERR_DROP,
			   "\x15Sound alias file %s: Unknown sound looping type '%s'; "
			   "should be looping or nonlooping\n",
			   snd_currentFile, value );
	return qfalse;
}

static int Com_SoundAliasLoadSpec( const char *sourceName, const char *value ) {
	char spec[SND_ALIAS_LOADSPEC_MAX + 1];
	unsigned int sourceLen;
	char *cursor;
	char *match;
	char *s;

	sourceLen = strlen( sourceName );
	spec[SND_ALIAS_LOADSPEC_MAX] = '\0';
	strncpy( spec, value, SND_ALIAS_LOADSPEC_MAX + 1 );
	if ( spec[SND_ALIAS_LOADSPEC_MAX] ) {
		Com_Error( ERR_DROP,
				   "\x15Sound alias file %s: loadspec is > %i characters\n",
				   snd_currentFile, SND_ALIAS_LOADSPEC_MAX );
	}

	for ( s = spec; *s; s++ ) {
		*s = tolower( *s );
	}
	cursor = spec;

	if ( spec[0] == '!' ) {
		do {
			cursor++;
		} while ( *cursor <= ' ' && *cursor );

		if ( !strcmp( cursor, sourceName ) || !strcmp( cursor, "all_mp" ) ) {
			return 0;
		}
		return 1;
	}

	for ( ;; ) {
		match = strstr( cursor, sourceName );
		if ( !match ) {
			if ( !strcmp( cursor, "all_mp" ) ) {
				return 1;
			}
			return 0;
		}
		if ( ( match == spec || *( match - 1 ) <= ' ' ) && match[sourceLen] <= ' ' ) {
			return 1;
		}
		cursor = match + 1;
	}
}

static void Com_SoundAliasMasterSlave( const char *value, snd_aliasBuild_t *node ) {
	if ( !_stricmp( value, "master" ) ) {
		node->isMaster = 1;
		node->isSlave  = 0;
	} else {
		node->isMaster     = 0;
		node->isSlave      = 1;
		node->slavePercent = (float) atof( value );
	}
}

static void Com_LoadSoundAliasField( const char *sourceName, const char *value, int column, byte *seen,
									 snd_aliasBuild_t *node ) {
	float f;
	int   i;

	if ( column == SND_COL_UNKNOWN ) {
		return;
	}

	if ( seen[column] ) {
		Com_Error( ERR_DROP,
				   "\x15Sound alias file %s: Duplicate entries for the '%s' column\n",
				   snd_currentFile, snd_aliasColumnNames[column] );
	}
	seen[column] = 1;

	switch ( column ) {
	case SND_COL_NAME:
		if ( strlen( value ) >= sizeof( node->name ) - 1 ) {
			Com_Error( ERR_DROP,
					   "\x15Sound alias file %s: Alias name '%s' is longer than %i characters\n",
					   snd_currentFile, value, sizeof( node->name ) - 1 );
		}
		if ( Com_IsValidAliasName( value ) == qfalse ) {
			Com_Error( ERR_DROP,
					   "\x15Sound alias file %s: Alias name '%s' is invalid\n",
					   snd_currentFile, value );
		}
		strcpy( node->name, value );
		break;

	case SND_COL_SEQUENCE:
		node->sequence = atoi( value );
		break;

	case SND_COL_FILE:
		if ( strlen( value ) >= sizeof( node->file ) - 1 ) {
			Com_Error( ERR_DROP,
					   "\x15Sound alias file %s: Sound file '%s' is longer than %i characters\n",
					   snd_currentFile, value, sizeof( node->file ) - 1 );
		}
		strcpy( node->file, value );
		break;

	case SND_COL_SUBTITLE:
		if ( strlen( value ) >= sizeof( node->subtitle ) - 1 ) {
			Com_Error( ERR_DROP,
					   "\x15Sound alias file %s: Subtitle '%s' is longer than %i characters\n",
					   snd_currentFile, value, sizeof( node->subtitle ) - 1 );
		}
		for ( i = 0 ; value[i] ; i++ ) {
			if ( value[i] < 0 ) {
				Com_Error( ERR_DROP,
						   "\x15Sound alias file %s: Subtitle '%s' has invalid character "
						   "'%c' ascii %i\n",
						   snd_currentFile, value, value[i], (unsigned char) value[i] );
			}
		}
		strcpy( node->subtitle, value );
		break;

	case SND_COL_VOL_MIN:
		f = (float) atof( value );
		node->volMin = f;
		if ( !seen[SND_COL_VOL_MAX] ) {
			node->volMax = f;
		}
		break;

	case SND_COL_VOL_MAX:
		node->volMax = (float) atof( value );
		break;

	case SND_COL_PITCH_MIN:
		f = (float) atof( value );
		node->pitchMin = f;
		if ( !seen[SND_COL_PITCH_MAX] ) {
			node->pitchMax = f;
		}
		break;

	case SND_COL_PITCH_MAX:
		node->pitchMax = (float) atof( value );
		break;

	case SND_COL_DIST_MIN:
		node->distMin = (float) atof( value );
		break;

	case SND_COL_DIST_MAX:
		node->distMax = (float) atof( value );
		break;

	case SND_COL_CHANNEL:
		node->channel = Com_SoundAliasChannelForName( value );
		break;

	case SND_COL_TYPE:
		node->type = Com_SoundAliasTypeForName( value );
		break;

	case SND_COL_LOOP:
		node->loop = (byte) Com_SoundAliasLoop( value );
		break;

	case SND_COL_PROBABILITY:
		node->probability = (float) atof( value );
		break;

	case SND_COL_LOADSPEC:
		node->loadspec = Com_SoundAliasLoadSpec( sourceName, value );
		break;

	case SND_COL_MASTERSLAVE:
		Com_SoundAliasMasterSlave( value, node );
		break;

	default:
		break;
	}
}

static void Com_FinishBuildingSoundAlias( snd_aliasBuild_t *node ) {
	float tmp;

	if ( node->pitchMin > node->pitchMax ) {
		tmp = node->pitchMax;
		node->pitchMax = node->pitchMin;
		node->pitchMin = tmp;
	}
	if ( node->pitchMin <= 0.0f ) {
		Com_Error( ERR_DROP, "\x15sound alias '%s' has pitch_min %g <= 0\n",
				   node->name, node->pitchMin );
	}

	if ( node->volMin > node->volMax ) {
		tmp = node->volMax;
		node->volMax = node->volMin;
		node->volMin = tmp;
	}
	if ( node->volMin < 0.0f ) {
		Com_Error( ERR_DROP, "\x15sound alias '%s' has vol_min < 0\n",
				   node->name, node->volMin );
	}

	if ( !( node->distMax != 0.0f ) ) {
		node->distMax = node->distMin * 5.0f;
	}
	if ( node->distMax < node->distMin ) {
		Com_Error( ERR_DROP, "\x15sound alias '%s' has dist_min %g <= dist_max %g\n",
				   node->name, node->distMin, node->distMax );
	}
	if ( node->distMin <= 0.0f ) {
		Com_Error( ERR_DROP, "\x15sound alias '%s' has dist_min <= 0\n",
				   node->name, node->distMin );
	}
}

static snd_aliasBuild_t *Com_AddBuildSoundAlias( const snd_aliasBuild_t *node ) {
	snd_aliasBuild_t *clone;
	snd_aliasBuild_t **head;

	head = &snd_aliasBuildHead;
	clone = (snd_aliasBuild_t *) Hunk_AllocateTempMemoryInternal( sizeof( *clone ) );
	memcpy( clone, node, sizeof( *clone ) );
	clone->next = *head;
	*head = clone;
	return clone;
}

static void Com_AddSoundAlias( const snd_aliasBuild_t *node, snd_alias_t *alias,
							   const char *name, const char *file,
							   const char *subtitle, int source ) {
	int bucket;

	alias->name         = name;
	alias->file         = file;
	alias->subtitle     = subtitle;
	alias->soundData    = NULL;
	alias->pickSequence = 0;
	alias->volMin       = node->volMin;
	alias->volMax       = node->volMax;
	alias->pitchMin     = node->pitchMin;
	alias->pitchMax     = node->pitchMax;
	alias->distMin      = node->distMin;
	alias->distMax      = node->distMax;
	alias->channel      = node->channel;
	alias->type         = node->type;
	alias->loop         = node->loop;
	alias->isMaster     = node->isMaster;
	alias->isSlave      = node->isSlave;
	alias->slavePercent = node->slavePercent;
	alias->probability  = node->probability;

	bucket = Com_HashAliasName( name );
	alias->hashNext = snd_aliasHashTable[source][bucket];
	snd_aliasHashTable[source][bucket] = alias;
}

int Com_LoadSoundAliasFile( const char *sourceName, const char *csvPath,
								   int count, int source ) {
	void                *buffer;
	char                *data_p;
	char                *token;
	int                 columnMap[SND_ALIAS_MAX_COLUMNS];
	snd_aliasBuild_t    node;
	byte                seen[SND_COL_COUNT];
	int                 i;
	int                 columnCount;
	int                 column;
	qboolean            hasName, hasFile;

	if ( FS_ReadFile( csvPath, &buffer ) < 0 ) {
		return count;
	}

	Com_BeginParseSession( csvPath );
	Com_SetCSV( qtrue );
	data_p = (char *) buffer;
	columnCount = 0;

	for ( ;; ) {
		token = Com_Parse( &data_p );
		if ( !data_p ) {
			break;
		}

		if ( !token[0] || token[0] == '#' ) {
			Com_SkipRestOfLine( &data_p );
			continue;
		}

		if ( columnCount == 0 ) {
			hasName = qfalse;
			hasFile = qfalse;

			for ( ;; ) {
				columnMap[columnCount] = SND_COL_UNKNOWN;
				for ( column = SND_COL_NAME ; column < SND_COL_COUNT ; column++ ) {
					if ( !Q_stricmp( snd_aliasColumnNames[column], token ) ) {
						columnMap[columnCount] = column;
						if ( column == SND_COL_NAME ) {
							hasName = qtrue;
						} else if ( column == SND_COL_FILE ) {
							hasFile = qtrue;
						}
						break;
					}
				}

				columnCount++;
				if ( columnCount == SND_ALIAS_MAX_COLUMNS || !data_p || *data_p == '\n' ) {
					break;
				}
				token = Com_ParseOnLine( &data_p );
			}

			if ( !hasName || !hasFile ) {
				Com_Error( ERR_DROP,
						   "\x15Sound alias file %s: missing 'name' and/or 'file' columns\n",
						   snd_currentFile );
			}
		} else {
			memset( seen, 0, sizeof( seen ) );
			Com_LoadSoundAliasDefaults( &node, source );

			i = 0;
			for ( ;; ) {
				if ( token[0] ) {
					Com_LoadSoundAliasField( sourceName, token, columnMap[i], seen, &node );
				}
				if ( ++i == columnCount ) {
					break;
				}
				token = Com_ParseOnLine( &data_p );
			}

			if ( !seen[SND_COL_NAME] || !seen[SND_COL_FILE] ) {
				Com_Error( ERR_DROP,
						   "\x15Sound alias file %s: alias entry missing name and/or file\n",
						   snd_currentFile );
			}

			if ( node.loadspec ) {
				Com_FinishBuildingSoundAlias( &node );
				Com_AddBuildSoundAlias( &node );
				count++;
			}
		}

		Com_SkipRestOfLine( &data_p );
	}

	Com_EndParseSession();
	return count;
}

static snd_aliasBuild_t *Com_SortTempSoundAliases_r( snd_aliasBuild_t *head, int *count ) {
	int                 leftCount, rightCount;
	int                 i;
	snd_aliasBuild_t    *rightHead;
	snd_aliasBuild_t    *left, *right;
	snd_aliasBuild_t    **tail;
	int                 cmp;
	int                 fileCmp;

	if ( *count == 1 ) {
		head->next = NULL;
		return head;
	}

	leftCount  = *count / 2;
	rightCount = *count - leftCount;

	rightHead = head;
	for ( i = 0 ; i < leftCount ; i++ ) {
		rightHead = rightHead->next;
	}

	left  = Com_SortTempSoundAliases_r( head, &leftCount );
	right = Com_SortTempSoundAliases_r( rightHead, &rightCount );

	/* the merged list reuses head */
	*count = 0;
	head = NULL;
	tail = &head;

	while ( leftCount && rightCount ) {
		cmp = Q_stricmp( left->name, right->name );
		if ( !cmp ) {
			cmp = left->sequence - right->sequence;
			if ( !cmp ) {
				fileCmp = Q_stricmp( left->sourceFile, right->sourceFile );
				cmp = fileCmp;
				if ( !fileCmp ) {
					Com_Error( ERR_DROP,
						   "\x15sound alias file %s: duplicate alias '%s'\n",
						   left->sourceFile, left->name );
				} else {
					if ( fileCmp < 0 ) {
						left = left->next;
						leftCount--;
					} else {
						right = right->next;
						rightCount--;
					}
					continue;
				}
			}
		}

		if ( cmp < 0 ) {
			*tail = left;
			left = left->next;
			leftCount--;
		} else {
			*tail = right;
			right = right->next;
			rightCount--;
		}
		( *count )++;
		tail = &( *tail )->next;
	}

	if ( leftCount ) {
		*tail = left;
		*count += leftCount;
	} else {
		*tail = right;
		*count += rightCount;
	}

	return head;
}

void Com_MakeSoundAliasesPermanent( int count, int source ) {
	snd_aliasBuild_t    *node, *scan, *head;
	snd_alias_t         *table;
	char                *stringBase, *stringCursor;
	const char          *currentName;
	const char          *file;
	const char          *subtitle;
	int                 stringBytes, sharedBytes;
	int                 recordIndex;
	int                 byteIndex;
	size_t              length;
	size_t              blockSize;

	snd_aliasBuildHead = Com_SortTempSoundAliases_r( snd_aliasBuildHead, &count );

	stringBytes = 0;
	sharedBytes = 0;
	currentName = NULL;

	for ( node = snd_aliasBuildHead ; node ; node = node->next ) {
		length = strlen( node->name ) + 1;
		if ( !currentName || Q_stricmp( currentName, node->name ) ) {
			stringBytes += (int) length;
			currentName = node->name;
		} else {
			sharedBytes += (int) length;
		}

		if ( node->subtitle[0] ) {
			stringBytes += (int) strlen( node->subtitle ) + 1;
		}

		length = strlen( node->file ) + 1;
		for ( scan = snd_aliasBuildHead ; scan != node ; scan = scan->next ) {
			if ( !Q_stricmp( scan->file, node->file ) ) {
				sharedBytes += (int) length;
				node->dupFileNode = scan;
				goto nextNode;
			}
		}
		node->dupFileNode = NULL;
		stringBytes += (int) length;
nextNode:
		;
	}

	Com_DPrintf( "Sound alias strings use %.1f KB; %.1f KB saved by string sharing\n",
				 stringBytes / 1024.0f, sharedBytes / 1024.0f );

	blockSize = (size_t) count * sizeof( snd_alias_t ) + (size_t) stringBytes;
	table = (snd_alias_t *) Z_MallocInternal( (int) blockSize );

	stringCursor = (char *) &table[count];
	stringBase   = stringCursor;
	currentName  = NULL;
	recordIndex  = 0;

	for ( node = snd_aliasBuildHead ; node ; node = node->next ) {
		if ( !currentName || Q_stricmp( currentName, node->name ) ) {
			currentName = stringCursor;
			strcpy( stringCursor, node->name );
			stringCursor += strlen( stringCursor ) + 1;
		}

		if ( node->subtitle[0] ) {
			subtitle = stringCursor;
			strcpy( stringCursor, node->subtitle );
			stringCursor += strlen( stringCursor ) + 1;
		} else {
			subtitle = NULL;
		}

		if ( node->dupFileNode ) {
			file = node->dupFileNode->compactFile;
		} else {
			file = stringCursor;
			strcpy( stringCursor, node->file );
			stringCursor += strlen( stringCursor ) + 1;
		}
		node->compactFile = file;

		Com_AddSoundAlias( node, &table[recordIndex], currentName, file, subtitle, source );
		recordIndex++;
	}

	snd_aliasTable[source]      = table;
	snd_aliasTableCount[source] = count;

	snd_aliasTableChecksum[source] = (int) ( (unsigned int) count * (unsigned int) stringBytes );
	for ( byteIndex = 0 ; byteIndex < stringBytes ; byteIndex++ ) {
		snd_aliasTableChecksum[source] =
			(int) ( (unsigned int) snd_aliasTableChecksum[source] * SND_ALIAS_HASH_MULTIPLIER );
		snd_aliasTableChecksum[source] =
			(int) ( (unsigned int) snd_aliasTableChecksum[source]
					+ (unsigned int) (signed char) stringBase[byteIndex] );
	}
}

#ifndef DEDICATED
void Com_LoadSoundAliasSounds( int source ) {
	extern cvar_t *mss_errorOnMissing;

	snd_alias_t     *table;
	snd_alias_t     *alias;
	int             i, j;
	int             missing;
	qboolean        warned;

	missing = 0;
	table   = snd_aliasTable[source];

	for ( i = 0 ; i < snd_aliasTableCount[source] ; i++ ) {
		alias  = &table[i];
		warned = qfalse;

		if ( alias->type == SND_TYPE_LOADED ) {
			for ( j = 0 ; j < i ; j++ ) {
				if ( table[j].file != alias->file ) {
					continue;
				}
				if ( table[j].type == SND_TYPE_LOADED ) {
					alias->soundData = table[j].soundData;
					goto nextAlias;
				}
				if ( !warned && _stricmp( alias->file, "temp.wav" ) ) {
					warned = qtrue;
					Com_Printf( "WARNING: sound file '%s' used as streamed in alias '%s' "
								"and loaded in alias '%s'\n",
								alias->file, table[j].name, alias->name );
				}
			}

			alias->soundData = MSS_LoadSoundFile( alias->file, source );
			if ( alias->soundData ) {
				goto nextAlias;
			}
			Com_Printf( "WARNING: loaded sound file 'sound/%s' couldn't be read\n",
						alias->file );
			missing++;
		} else {
			for ( j = 0 ; j < i ; j++ ) {
				if ( table[j].file != alias->file ) {
					continue;
				}
				if ( table[j].type == SND_TYPE_STREAMED ) {
					alias->streamExists = table[j].streamExists;
					goto nextAlias;
				}
				if ( !warned && _stricmp( alias->file, "temp.wav" ) ) {
					warned = qtrue;
					Com_Printf( "WARNING: sound file '%s' used as streamed in alias '%s' "
								"and loaded in alias '%s'\n",
								alias->file, alias->name, table[j].name );
				}
			}

			alias->streamExists = (byte) FS_TouchFile( va( "sound/%s", alias->file ) );
			if ( alias->streamExists ) {
				goto nextAlias;
			}
			Com_Printf( "WARNING: streamed sound 'sound/%s' not found\n", alias->file );
			missing++;
		}

nextAlias:
		;
	}

	if ( missing && mss_errorOnMissing->integer ) {
		Com_Error( source != 0 ? ERR_DROP : ERR_FATAL,
				   va( "\x15%i sound file(s) are missing or in a bad format\n", missing ) );
	}
}

void Com_UnloadSoundAliasSounds( int source ) {
	snd_alias_t *table;
	int i, j;

	MSS_StopSounds( 0 );

	table = snd_aliasTable[source];
	for ( i = 0 ; i < snd_aliasTableCount[source] ; i++ ) {
		if ( table[i].type != SND_TYPE_LOADED ) {
			continue;
		}
		for ( j = 0 ; j < i ; j++ ) {
			if ( table[j].file == table[i].file && table[j].type == SND_TYPE_LOADED ) {
				break;
			}
		}
		table[i].soundData = NULL;
	}
}
#endif

void Com_LoadSoundAliases( const char *name, int source ) {
	char    normalized[64];
	char    **files;
	int     numFiles;
	int     i;
	int     count;
	size_t  length;

	count = 0;

	if ( source != SND_LOCALE_INGAME || _stricmp( snd_aliasLocalizedName, name ) ) {
		if ( !_strnicmp( name, "maps/", 5 ) ) {
			strcpy( normalized, name + 5 );
			length = strlen( normalized );
			if ( !_stricmp( normalized + length - 4, ".bsp" ) ) {
				normalized[length - 4] = '\0';
			}
		} else {
			strcpy( normalized, name );
		}
		_strlwr( normalized );

		files = FS_ListFiles( "soundaliases", "csv", &numFiles );
		if ( !numFiles ) {
			Com_Printf( "WARNING: can't find any sound alias files (soundaliases/*.csv)\n" );
			return;
		}

		Hunk_SetLowTempMark();
		for ( i = 0 ; i < numFiles ; i++ ) {
			snd_currentFile = files[i];
			count = Com_LoadSoundAliasFile( normalized, va( "soundaliases/%s", files[i] ),
											count, source );
		}
		if ( count ) {
			Com_MakeSoundAliasesPermanent( count, source );
		}
		Hunk_ClearToLowTempMark();

		FS_FreeFileList( files );

		if ( source == SND_LOCALE_LOCALIZED ) {
			strcpy( snd_aliasLocalizedName, name );
		}
	} else {
		snd_aliasTable[SND_LOCALE_INGAME]      = snd_aliasTable[SND_LOCALE_LOCALIZED];
		snd_aliasTableCount[SND_LOCALE_INGAME] = snd_aliasTableCount[SND_LOCALE_LOCALIZED];
		Com_Memcpy( snd_aliasHashTable[SND_LOCALE_INGAME],
					snd_aliasHashTable[SND_LOCALE_LOCALIZED],
					SND_ALIAS_HASH_SLICE_BYTES );
	}

	snd_aliasSetLoaded[source] = 1;

#ifndef DEDICATED
	if ( source == SND_LOCALE_MENU || source == SND_LOCALE_INGAME ) {
		Com_LoadSoundAliasSounds( source );
	}
#endif
}

void Com_UnloadSoundAliases( int source ) {
	if ( !snd_aliasSetLoaded[source] ) {
		return;
	}

	if ( source == SND_LOCALE_LOCALIZED ) {
		snd_aliasLocalizedName[0] = '\0';
	}
#ifndef DEDICATED
	else {
		Com_UnloadSoundAliasSounds( source );
	}
#endif

	if ( snd_aliasTable[source] ) {
		if ( source != SND_LOCALE_INGAME || !snd_aliasTable[SND_LOCALE_LOCALIZED] ) {
			Z_Free( snd_aliasTable[source] );
		}
		snd_aliasTable[source]      = NULL;
		snd_aliasTableCount[source] = 0;
		memset( snd_aliasHashTable[source], 0, SND_ALIAS_HASH_SLICE_BYTES );
	}

	snd_aliasSetLoaded[source] = 0;

}

const char *Com_SoundAliasString( const char *name, int source ) {
	snd_alias_t *alias;

	alias = Com_FindSoundAlias( name, source );
	if ( !alias ) {
		return NULL;
	}
	return alias->name;
}

snd_alias_t *Com_PickSoundAlias( const char *name, int source ) {
	snd_alias_t *alias;
	snd_alias_t *first;
	snd_alias_t *selected;
	int         count;
	int         maxPickSequence;
	float       totalWeight;

	alias = Com_FindSoundAlias( name, source );
	if ( !alias ) {
		return NULL;
	}

	first           = alias;
	selected        = alias;
	totalWeight     = selected->probability;
	count           = 1;
	maxPickSequence = selected->pickSequence;

	while ( alias != snd_aliasTable[source] ) {
		alias--;
		if ( alias->name != selected->name ) {
			break;
		}
		count++;
		totalWeight += alias->probability;
		if ( (float)rand() * totalWeight < alias->probability * RAND_DIVISOR ) {
			selected = alias;
		}
		if ( maxPickSequence < alias->pickSequence ) {
			maxPickSequence = alias->pickSequence;
		}
	}

	if ( count > 2 && maxPickSequence == selected->pickSequence ) {
		totalWeight = 0.0f;
		alias = first;
		while ( count ) {
			if ( maxPickSequence != alias->pickSequence ) {
				totalWeight += alias->probability;
				if ( (float)rand() * totalWeight < alias->probability * RAND_DIVISOR ) {
					selected = alias;
				}
			}
			alias--;
			count--;
		}
	}

	selected->pickSequence = maxPickSequence + 1;
	return selected;
}

snd_alias_t *Com_GetSoundAlias( int index, int source ) {
	if ( index <= 0 || index > snd_aliasTableCount[source] ) {
		return NULL;
	}
	return &snd_aliasTable[source][index - 1];
}

int Com_SoundAliasIndex( const snd_alias_t *alias, int source ) {
	int index;

	index = (int) ( alias + 1 - snd_aliasTable[source] );
	if ( index <= 0 || index > snd_aliasTableCount[source] ) {
		return 0;
	}
	return index;
}

int Com_SoundAliasChecksum( int source ) {
	return snd_aliasTableChecksum[source];
}

qboolean Com_StringEdReferenceExists( const char *reference ) {
	void        *buffer;
	char        *data_p;
	char        *token;
	qboolean    found;

	found = qfalse;

	if ( Q_strncmp( reference, SUBTITLE_PREFIX, SUBTITLE_PREFIX_LEN ) ) {
		return qfalse;
	}

	if ( FS_ReadFile( SUBTITLE_FILE, &buffer ) < 0 ) {
		Com_Printf( "WARNING: Could not read local copy of StringEd file %s\n",
					SUBTITLE_FILE );
		return qfalse;
	}

	Com_BeginParseSession( SUBTITLE_FILE );
	data_p = (char *) buffer;

	for ( ;; ) {
		token = Com_Parse( &data_p );
		if ( !data_p ) {
			break;
		}
		if ( !strcmp( token, "REFERENCE" ) ) {
			token = Com_ParseOnLine( &data_p );
			if ( !Q_stricmp( reference + SUBTITLE_PREFIX_LEN, token ) ) {
				found = qtrue;
				break;
			}
		}
		Com_SkipRestOfLine( &data_p );
	}

	Com_EndParseSession();
	FS_FreeFile( buffer );
	return found;
}

const char *Com_GetSubtitleStringEdReference( const char *englishText ) {
	void    *buffer;
	char    *data_p;
	char    *token;

	if ( FS_ReadFile( SUBTITLE_FILE, &buffer ) < 0 ) {
		Com_Printf( "WARNING: Could not read local copy of StringEd file %s\n",
					SUBTITLE_FILE );
		return NULL;
	}

	Com_BeginParseSession( SUBTITLE_FILE );
	data_p = (char *) buffer;

	for ( ;; ) {
		token = Com_Parse( &data_p );
		if ( !data_p ) {
			break;
		}

		if ( !strcmp( token, "REFERENCE" ) ) {
			token = Com_ParseOnLine( &data_p );
			strcpy( snd_subtitleReference, token );
			Com_SkipRestOfLine( &data_p );

			do {
				token = Com_Parse( &data_p );
				if ( !data_p ) {
					Com_Error( ERR_DROP, "\x15StringEd file %s has bad syntax",
							   SUBTITLE_FILE );
				}
			} while ( strcmp( token, "LANG_ENGLISH" ) );

			token = Com_ParseOnLine( &data_p );
			if ( !Q_stricmp( englishText, token ) ) {
				Com_EndParseSession();
				FS_FreeFile( buffer );
				return snd_subtitleReference;
			}
		}

		Com_SkipRestOfLine( &data_p );
	}

	Com_EndParseSession();
	FS_FreeFile( buffer );
	return NULL;
}

static void Com_WriteStringEdReferenceToFile( const char *reference,
											  const char *englishText,
											  fileHandle_t f ) {
	const char  *text;

	text = "REFERENCE           ";
	FS_Write( text, strlen( text ), f );
	FS_Write( reference, strlen( reference ), f );
	text = "\r\nLANG_ENGLISH        \"";
	FS_Write( text, strlen( text ), f );
	FS_Write( englishText, strlen( englishText ), f );
	text = "\"\r\n\r\n";
	FS_Write( text, strlen( text ), f );
}

void Com_SetStringEdReference( const char *referenceTag, const char *englishText ) {
	void            *buffer;
	char            *data_p;
	char            *copyFrom;
	char            *token;
	const char      *reference;
	fileHandle_t    f;
	qboolean        replaced;
	char            tempPath[MAX_OSPATH];
	char            realPath[MAX_OSPATH];

	replaced  = qfalse;
	reference = referenceTag + SUBTITLE_PREFIX_LEN;
	f = FS_FOpenFileWrite( "soundaliases/temp.st" );
	if ( !f ) {
		Com_Printf( "WARNING: Could not open output file %s for writing\n",
					"soundaliases/temp.st" );
		return;
	}

	if ( FS_ReadFile( SUBTITLE_FILE, &buffer ) < 0 ) {
		Com_Printf( "WARNING: Could not read local copy of StringEd file %s\n",
					SUBTITLE_FILE );
		FS_FCloseFile( f );
		return;
	}

	Com_BeginParseSession( SUBTITLE_FILE );
	data_p   = (char *) buffer;
	copyFrom = (char *) buffer;

	for ( ;; ) {
		token = Com_Parse( &data_p );
		if ( !data_p ) {
			break;
		}

		if ( !strcmp( token, "ENDMARKER" ) ) {
			if ( copyFrom < data_p ) {
				FS_Write( copyFrom, (int) ( data_p - copyFrom ) - 11, f );
			}
			break;
		}

		if ( !strcmp( token, "REFERENCE" ) ) {
			token = Com_ParseOnLine( &data_p );
			if ( !strcmp( token, reference ) ) {
				if ( copyFrom < data_p ) {
					FS_Write( copyFrom, (int) ( data_p - copyFrom ), f );
				}
				Com_WriteStringEdReferenceToFile( reference, englishText, f );
				replaced = qtrue;

				for ( ;; ) {
					copyFrom = data_p;
					token = Com_Parse( &data_p );
					if ( !data_p ) {
						copyFrom = NULL;
						break;
					}
					if ( !strcmp( token, "REFERENCE" ) || !strcmp( token, "ENDMARKER" ) ) {
						Com_UngetToken();
						break;
					}
				}
			}
		}

		Com_SkipRestOfLine( &data_p );
	}

	if ( !replaced ) {
		Com_WriteStringEdReferenceToFile( reference, englishText, f );
	}

	Com_EndParseSession();
	FS_FreeFile( buffer );

	copyFrom = "\r\nENDMARKER\r\n\r\n\r\n";
	FS_Write( copyFrom, strlen( copyFrom ), f );
	FS_FCloseFile( f );

	FS_BuildOSPath( fs_basepath->string, fs_gamedir, "soundaliases/temp.st", tempPath );
	FS_BuildOSPath( fs_basepath->string, fs_gamedir, SUBTITLE_FILE, realPath );
	FS_CopyFile( tempPath, realPath );
	FS_Remove( tempPath );
}

static void Com_ProcessSoundAliasFileLocalization( const char *filename, const char *stringEdPath ) {
	void                *buffer;
	FILE                *probe;
	char                *data_p;
	char                *lineStart;
	char                *token;
	fileHandle_t        f;
	char                osPath[MAX_OSPATH];
	char                cells[SND_COL_COUNT][1024];
	char                tag[1024];
	char                tempPath[MAX_OSPATH];
	char                realPath[MAX_OSPATH];
	byte                seen[SND_COL_COUNT];
	int                 columnMap[SND_ALIAS_MAX_COLUMNS];
	snd_aliasBuild_t    node;
	const char          *existing;
	const char          *cell;
	char                *formatted;
	int                 columnCount;
	int                 column;
	int                 i;
	int                 localized;
	qboolean            hasName, hasFile;
	qboolean            translate;
	const char          *tempFile = "soundaliases/temp.csv";
	int                 len, k;
	char                c;

	FS_BuildOSPath( fs_basepath->string, fs_gamedir, filename, osPath );
	Com_Printf( "Processing sound alias file %s..\n", osPath );

	probe = fopen( osPath, "r+" );
	if ( !probe ) {
		Com_Printf( "WARNING: Can not write to sound alias file %s\n", osPath );
		return;
	}
	fclose( probe );

	if ( FS_ReadFile( filename, &buffer ) < 0 ) {
		Com_Printf( "WARNING: Could not read sound alias file %s\n", filename );
		return;
	}

	f = FS_FOpenFileWrite( tempFile );
	if ( !f ) {
		Com_Printf( "WARNING: Could not open output file %s for writing\n",
					tempFile );
		return;
	}

	Com_BeginParseSession( filename );
	Com_SetCSV( qtrue );
	data_p      = (char *) buffer;
	columnCount = 0;
	localized   = 0;

	/* guarded do/while as in the Linux 1.1 build; a plain while loop colours lineStart differently */
	if ( data_p ) {
		do {
			while ( *data_p == '\r' ) {
				data_p++;
			}
			if ( *data_p == '\n' ) {
				data_p++;
				FS_Write( "\r\n", 2, f );
			}

			lineStart = data_p;
			token = Com_Parse( &data_p );
			if ( !data_p ) {
				break;
			}
			Q_stricmp( token, "#Chateau" );

			if ( !token[0] || token[0] == '#' ) {
				Com_SkipRestOfLine( &data_p );
				if ( *lineStart == '\n' ) {
					FS_Write( "\r", 1, f );
				}
				FS_Write( lineStart, (int) ( data_p - lineStart ), f );
			} else {
				if ( columnCount == 0 ) {
					hasName = qfalse;
					hasFile = qfalse;

					for ( ;; ) {
						columnMap[columnCount] = SND_COL_UNKNOWN;
						for ( column = SND_COL_NAME ; column < SND_COL_COUNT ; column++ ) {
							if ( !Q_stricmp( snd_aliasColumnNames[column], token ) ) {
								columnMap[columnCount] = column;
								if ( column == SND_COL_NAME ) {
									hasName = qtrue;
								} else if ( column == SND_COL_FILE ) {
									hasFile = qtrue;
								}
								break;
							}
						}

						columnCount++;
						if ( columnCount == SND_ALIAS_MAX_COLUMNS || !data_p || *data_p == '\n' ) {
							break;
						}
						token = Com_ParseOnLine( &data_p );
					}

					if ( !hasName || !hasFile ) {
						Com_Error( ERR_DROP,
								   "\x15Sound alias file %s: missing 'name' and/or 'file' columns\n",
								   snd_currentFile );
					}

					Com_SkipRestOfLine( &data_p );
					if ( *lineStart == '\n' ) {
						FS_Write( "\r", 1, f );
					}
					FS_Write( lineStart, (int) ( data_p - lineStart ), f );
				} else {
					memset( seen, 0, sizeof( seen ) );
					Com_LoadSoundAliasDefaults( &node, qfalse );

					i = 0;
					for ( ;; ) {
						column = columnMap[i];
						strcpy( cells[column], token );
						if ( token[0] ) {
							Com_LoadSoundAliasField( "", token, column, seen, &node );
						}
						if ( ++i == columnCount ) {
							break;
						}
						token = Com_ParseOnLine( &data_p );
					}

					if ( !seen[SND_COL_NAME] || !seen[SND_COL_FILE] ) {
						Com_Error( ERR_DROP,
								   "\x15Sound alias file %s: alias entry missing name and/or file\n",
								   snd_currentFile );
					}

					translate = qfalse;
					if ( seen[SND_COL_SUBTITLE] ) {
						len = (int) strlen( cells[SND_COL_SUBTITLE] );
						for ( k = 0 ; k < len ; k++ ) {
							c = cells[SND_COL_SUBTITLE][k];
							if ( ( c < 'A' || c > 'Z' ) && ( c < '0' || c > '9' ) && c != '_' ) {
								break;
							}
						}
						if ( k < len || Q_strncmp( cells[SND_COL_SUBTITLE], SUBTITLE_PREFIX, SUBTITLE_PREFIX_LEN )
							 || !Com_StringEdReferenceExists( cells[SND_COL_SUBTITLE] ) ) {
							translate = qtrue;
						}
					}

					if ( translate ) {
						for ( i = 0 ; i < columnCount ; i++ ) {
							column = columnMap[i];

							if ( column && seen[column] ) {
								if ( column == SND_COL_SUBTITLE ) {
									existing = Com_GetSubtitleStringEdReference( cells[SND_COL_SUBTITLE] );
									if ( existing ) {
										Com_sprintf( tag, sizeof( tag ), "%s%s", SUBTITLE_PREFIX, existing );
										formatted = Q_strupr( tag );
									} else {
										if ( seen[SND_COL_SEQUENCE] ) {
											Com_sprintf( tag, sizeof( tag ), "%s%s_%s", SUBTITLE_PREFIX,
														 cells[SND_COL_NAME], cells[SND_COL_SEQUENCE] );
										} else {
											Com_sprintf( tag, sizeof( tag ), "%s%s", SUBTITLE_PREFIX,
														 cells[SND_COL_NAME] );
										}
										formatted = Q_strupr( tag );
										Com_SetStringEdReference( tag, cells[SND_COL_SUBTITLE] );
										localized++;
									}
									FS_Write( formatted, strlen( formatted ), f );
								} else {
									if ( i == columnCount - 1 ) {
										if ( strchr( cells[columnMap[i]], ',' ) || strchr( cells[columnMap[i]], ' ' )
											 || strchr( cells[columnMap[i]], '\n' ) || strchr( cells[columnMap[i]], '\r' ) ) {
											formatted = va( "\"%s\"", cells[columnMap[i]] );
										} else {
											formatted = va( "%s", cells[columnMap[i]] );
										}
									} else {
										if ( strchr( cells[columnMap[i]], ',' ) || strchr( cells[columnMap[i]], ' ' )
											 || strchr( cells[columnMap[i]], '\n' ) || strchr( cells[columnMap[i]], '\r' ) ) {
											formatted = va( "\"%s\",", cells[columnMap[i]] );
										} else {
											formatted = va( "%s,", cells[columnMap[i]] );
										}
									}
									FS_Write( formatted, strlen( formatted ), f );
								}
							} else if ( i != columnCount - 1 ) {
								FS_Write( ",", 1, f );
							}
						}

						FS_Write( "\r\n", 2, f );
						Com_SkipRestOfLine( &data_p );
					} else {
						Com_SkipRestOfLine( &data_p );
						FS_Write( lineStart, (int) ( data_p - lineStart ), f );
					}
				}
			}
		} while ( data_p );
	}

	Com_EndParseSession();
	FS_FCloseFile( f );

	FS_BuildOSPath( fs_basepath->string, fs_gamedir, tempFile, tempPath );
	FS_BuildOSPath( fs_basepath->string, fs_gamedir, filename, realPath );
	if ( localized ) {
		FS_CopyFile( tempPath, realPath );
	}
	FS_Remove( tempPath );
	Com_Printf( "Localized %i sound alias subtitles\n", localized );
}

static void COM_WriteFinalStringEdFile( const char *src, const char *dst ) {
	FILE    *in, *out;
	size_t  length;
	void    *data;

	in = fopen( src, "rb" );
	if ( !in ) {
		return;
	}

	fseek( in, 0, SEEK_END );
	length = ftell( in );
	fseek( in, 0, SEEK_SET );

	data = malloc( length );
	if ( fread( data, 1, length, in ) != length ) {
		Com_Error( ERR_FATAL, "\x15Short read in COM_WriteFinalStringEdFile()\n" );
	}
	fclose( in );

	out = fopen( dst, "wb" );
	if ( !out ) {
		free( data );
		return;
	}

	if ( fwrite( data, 1, length, out ) != length ) {
		Com_Error( ERR_FATAL, "\x15Short write in COM_WriteFinalStringEdFile()\n" );
	}
	fclose( out );
	free( data );
}

void Com_WriteLocalizedSoundAliasFiles( void ) {
	char    masterPath[MAX_OSPATH];
	char    localPath[MAX_OSPATH];
	char    csvPath[MAX_OSPATH];
	char    **files;
	FILE    *probe;
	int     numFiles;
	int     i;

	FS_BuildOSPath( fs_homepath->string,
					"../source_data/string_resources/subtitle.st", "",
					masterPath );
	masterPath[strlen( masterPath ) - 1] = '\0';

	probe = fopen( masterPath, "r+" );
	if ( !probe ) {
		Com_Printf( "WARNING: Can not write to StringEd file %s\n", masterPath );
		return;
	}
	fclose( probe );

	FS_BuildOSPath( fs_basepath->string, fs_gamedir, SUBTITLE_FILE, localPath );
	FS_CopyFile( masterPath, localPath );

	if ( !FS_FileExists( SUBTITLE_FILE ) ) {
		Com_Printf( "WARNING: Could not make local copy of StringEd file %s\n",
					SUBTITLE_FILE );
		return;
	}

	Com_Printf( "Localizing sound alias subtitle text...\n" );
	Com_Printf( "Writing to StringEd file %s\n", masterPath );

	files = FS_ListFiles( "soundaliases", "csv", &numFiles );
	if ( !numFiles ) {
		Com_Printf( "WARNING: can't find any sound alias files (soundaliases/*.csv)\n" );
		return;
	}

	for ( i = 0 ; i < numFiles ; i++ ) {
		Hunk_SetLowTempMark();
		Com_sprintf( csvPath, sizeof( csvPath ), "soundaliases/%s", files[i] );
		Com_ProcessSoundAliasFileLocalization( csvPath, localPath );
		Hunk_ClearToLowTempMark();
	}

	FS_FreeFileList( files );
	COM_WriteFinalStringEdFile( localPath, masterPath );
	FS_Remove( localPath );
	Com_Printf( "done\n" );
}
