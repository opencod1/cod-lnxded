/*
 * universal/com_sndalias.h -- the sound alias system's state as ONE object.
 *
 * Include AFTER qcommon/qcommon.h (needs `byte`).
 */
#ifndef COM_SNDALIAS_H
#define COM_SNDALIAS_H

struct snd_alias_s;
struct snd_aliasBuild_s;

#define SND_ALIAS_LOCALE_COUNT      3       /* 0 = menu/UI, 1 = in-game, 2 = localized/map */
#define SND_ALIAS_LOADED_SLOTS      SND_ALIAS_LOCALE_COUNT
#define SND_ALIAS_HASH_SIZE         256
#define SND_ALIAS_HASH_SLICE_BYTES  ( SND_ALIAS_HASH_SIZE * (int) sizeof( struct snd_alias_s * ) )

#define SND_LOCALE_MENU             0
#define SND_LOCALE_INGAME           1
#define SND_LOCALE_LOCALIZED        2

typedef struct snd_aliasGlobals_s {
	struct snd_alias_s *aliasHashTable[SND_ALIAS_LOCALE_COUNT][SND_ALIAS_HASH_SIZE];
	struct snd_alias_s *aliasTable[SND_ALIAS_LOCALE_COUNT];
	int                 aliasTableCount[SND_ALIAS_LOCALE_COUNT];
} snd_aliasGlobals_t;

#define snd_aliasHashTable      snd_aliasGlobals.aliasHashTable
#define snd_aliasTable          snd_aliasGlobals.aliasTable
#define snd_aliasTableCount     snd_aliasGlobals.aliasTableCount

/* ---- generated spellings -> the one real object ------------------------- */

#define snd_currentFilename     ( (char *) (void *) &snd_currentFile )

#define snd_aliasLoaded         snd_aliasSetLoaded
#define snd_aliasLoaded_ui      ( snd_aliasSetLoaded[SND_LOCALE_INGAME] )

#define snd_aliasHash           snd_aliasHashTable

#define snd_aliasList           snd_aliasTable
#define snd_aliasList_uiOwned   ( snd_aliasTable[SND_LOCALE_LOCALIZED] )

#define snd_aliasCount          snd_aliasTableCount

#define snd_tempBuildHead       snd_aliasBuildHead

#define snd_subtitleStr         snd_aliasLocalizedName

#define snd_aliasChecksum       snd_aliasTableChecksum

#define snd_subtitleBuf         snd_subtitleReference

#endif /* COM_SNDALIAS_H */
