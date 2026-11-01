/*
 * unix/unix_shared.c -- time, paths and directory listing for the Linux
 * dedicated server.
 *
 * Portions derived from the Return to Castle Wolfenstein multiplayer GPL source:
 * Copyright (C) 1999-2010 id Software LLC, a ZeniMax Media company.  GPLv3.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <errno.h>
#include <stdio.h>
#include <dirent.h>
#include <unistd.h>
#include <pwd.h>
#include <math.h>

#include "unix_local.h"

unsigned __int32 sys_timeBase;
signed __int32 sys_timeBaseInit;

int curtime;

/*
================
gettimeofday() relative to the first call's second.  The first call returns
just the sub-second milliseconds, as id's does.
================
*/
int Sys_Milliseconds( void ) {
	struct timeval tp;

	gettimeofday( &tp, NULL );

	if ( !sys_timeBase ) {
		sys_timeBase = tp.tv_sec;
		sys_timeBaseInit = 1;
		return tp.tv_usec / 1000;
	}

	curtime = ( tp.tv_sec - sys_timeBase ) * 1000 + tp.tv_usec / 1000;

	return curtime;
}

void Sys_SnapVector( float *v ) {
	v[0] = (float)lrintf( v[0] );
	v[1] = (float)lrintf( v[1] );
	v[2] = (float)lrintf( v[2] );
}

/*
==================
Sys_Mkdir
==================
*/
void Sys_Mkdir( const char *path ) {
	mkdir( path, 0777 );
}

/*
==================
Sys_Cwd
==================
*/
char *Sys_Cwd( void ) {
	static char cwd[MAX_OSPATH];

	if ( !getcwd( cwd, sizeof( cwd ) - 1 ) ) {
		cwd[0] = 0;
	}
	cwd[MAX_OSPATH - 1] = 0;

	return cwd;
}

/*
==================
Sys_DefaultCDPath / Sys_DefaultBasePath / Sys_DefaultHomePath
==================
*/
static char cdPath[MAX_OSPATH];
static char homePath[MAX_OSPATH];

void Sys_SetDefaultCDPath( const char *path ) {
	Q_strncpyz( cdPath, path, sizeof( cdPath ) );
}

char *Sys_DefaultCDPath( void ) {
	return cdPath;
}

char *Sys_DefaultBasePath( void ) {
	return Sys_Cwd();
}

char *Sys_DefaultInstallPath( void ) {
	return Sys_Cwd();
}

char *Sys_DefaultHomePath( void ) {
	char *p;

	if ( homePath[0] ) {
		return homePath;
	}

	if ( ( p = getenv( "HOME" ) ) != NULL ) {
		Q_strncpyz( homePath, p, sizeof( homePath ) );
		Q_strcat( homePath, sizeof( homePath ), "/.callofduty" );
		if ( mkdir( homePath, 0777 ) ) {
			if ( errno != EEXIST ) {
				Sys_Error( "Unable to create directory \"%s\", error is %s(%d)\n",
				           homePath, strerror( errno ), errno );
			}
		}
		return homePath;
	}

	return "";
}

char *Sys_GetCurrentUser( void ) {
	struct passwd *p;

	if ( ( p = getpwuid( getuid() ) ) == NULL ) {
		return "player";
	}
	return p->pw_name;
}

/*
==================================================

DIRECTORY SCANNING

==================================================
*/

#define MAX_FOUND_FILES 0x1000

static qboolean Sys_SkipDirName( const char *name ) {
	return !Q_stricmp( name, "." ) || !Q_stricmp( name, ".." ) || !Q_stricmp( name, "CVS" );
}

static void Sys_ListFilteredFiles( const char *basedir, char *subdirs, char *filter,
                                   char **list, int *numfiles ) {
	char search[MAX_OSPATH], newsubdirs[MAX_OSPATH];
	char filename[MAX_OSPATH];
	DIR *fdir;
	struct dirent *d;
	struct stat st;

	if ( *numfiles >= MAX_FOUND_FILES - 1 ) {
		return;
	}

	if ( strlen( subdirs ) ) {
		Com_sprintf( search, sizeof( search ), "%s/%s", basedir, subdirs );
	} else {
		Com_sprintf( search, sizeof( search ), "%s", basedir );
	}

	if ( ( fdir = opendir( search ) ) == NULL ) {
		return;
	}

	while ( ( d = readdir( fdir ) ) != NULL ) {
		Com_sprintf( filename, sizeof( filename ), "%s/%s", search, d->d_name );
		if ( stat( filename, &st ) == -1 ) {
			continue;
		}

		if ( S_ISDIR( st.st_mode ) ) {
			if ( !Sys_SkipDirName( d->d_name ) ) {
				if ( strlen( subdirs ) ) {
					Com_sprintf( newsubdirs, sizeof( newsubdirs ), "%s/%s", subdirs, d->d_name );
				} else {
					Com_sprintf( newsubdirs, sizeof( newsubdirs ), "%s", d->d_name );
				}
				Sys_ListFilteredFiles( basedir, newsubdirs, filter, list, numfiles );
			}
		}
		if ( *numfiles >= MAX_FOUND_FILES - 1 ) {
			break;
		}
		Com_sprintf( filename, sizeof( filename ), "%s/%s", subdirs, d->d_name );
		if ( !Com_FilterPath( filter, filename, qfalse ) ) {
			continue;
		}
		list[*numfiles] = CopyStringInternal( filename );
		( *numfiles )++;
	}

	closedir( fdir );
}

/*
==================
Sys_ListFiles

extension "/" lists directories only; otherwise files whose name ends in
extension.  wantsubs lists directories instead of files.
==================
*/
char **Sys_ListFiles( const char *directory, const char *extension,
                      const char *filter, int *numfiles, int wantsubs ) {
	struct dirent *d;
	DIR *fdir;
	qboolean dironly = wantsubs;
	char search[MAX_OSPATH];
	int nfiles;
	char **listCopy;
	char *list[MAX_FOUND_FILES];
	int i;
	struct stat st;
	int extLen;

	if ( filter ) {
		nfiles = 0;
		Sys_ListFilteredFiles( directory, "", (char *)filter, list, &nfiles );

		list[nfiles] = NULL;
		*numfiles = nfiles;

		if ( !nfiles ) {
			return NULL;
		}

		listCopy = Z_MallocInternal( ( nfiles + 1 ) * sizeof( *listCopy ) );
		for ( i = 0 ; i < nfiles ; i++ ) {
			listCopy[i] = list[i];
		}
		listCopy[i] = NULL;

		return listCopy;
	}

	if ( !extension ) {
		extension = "";
	}

	if ( extension[0] == '/' && extension[1] == 0 ) {
		extension = "";
		dironly = qtrue;
	}

	extLen = strlen( extension );

	nfiles = 0;

	if ( ( fdir = opendir( directory ) ) == NULL ) {
		*numfiles = 0;
		return NULL;
	}

	while ( ( d = readdir( fdir ) ) != NULL ) {
		Com_sprintf( search, sizeof( search ), "%s/%s", directory, d->d_name );
		if ( stat( search, &st ) == -1 ) {
			continue;
		}
		if ( ( dironly && !S_ISDIR( st.st_mode ) ) ||
		     ( !dironly && S_ISDIR( st.st_mode ) ) ) {
			continue;
		}
		if ( S_ISDIR( st.st_mode ) && Sys_SkipDirName( d->d_name ) ) {
			continue;
		}

		if ( *extension ) {
			int nameLen = strlen( d->d_name );

			if ( nameLen < extLen ||
			     Q_stricmp( d->d_name + nameLen - extLen, extension ) ) {
				continue;   // didn't match
			}
		}

		list[nfiles] = CopyStringInternal( d->d_name );
		nfiles++;
		if ( nfiles == MAX_FOUND_FILES - 1 ) {
			break;
		}
	}

	list[nfiles] = NULL;

	closedir( fdir );

	*numfiles = nfiles;

	if ( !nfiles ) {
		return NULL;
	}

	listCopy = Z_MallocInternal( ( nfiles + 1 ) * sizeof( *listCopy ) );
	for ( i = 0 ; i < nfiles ; i++ ) {
		listCopy[i] = list[i];
	}
	listCopy[i] = NULL;

	return listCopy;
}

void Sys_FreeFileList( char **list ) {
	int i;

	if ( !list ) {
		return;
	}

	for ( i = 0 ; list[i] ; i++ ) {
		Z_FreeInternal( list[i] );
	}

	Z_FreeInternal( list );
}

int Sys_DirectoryHasContents_m( const char *path ) {
	DIR *fdir;
	struct dirent *d;
	struct stat st;
	char name[MAX_OSPATH];
	int found = 0;

	if ( ( fdir = opendir( path ) ) == NULL ) {
		return 0;
	}

	while ( ( d = readdir( fdir ) ) != NULL ) {
		Com_sprintf( name, sizeof( name ), "%s/%s", path, d->d_name );
		if ( stat( name, &st ) == -1 ) {
			continue;
		}
		if ( !S_ISDIR( st.st_mode ) || !Sys_SkipDirName( d->d_name ) ) {
			found = 1;
			break;
		}
	}

	closedir( fdir );
	return found;
}
