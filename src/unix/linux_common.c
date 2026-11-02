#include <sys/types.h>
#include <dirent.h>

#include "unix_local.h"

int Sys_DirectoryHasContents_m( const char *path ) {
	DIR *fdir;
	struct dirent *d;
	int found = 0;

	if ( ( fdir = opendir( path ) ) == NULL ) {
		return 0;
	}

	while ( ( d = readdir( fdir ) ) != NULL ) {
		if ( strcmp( d->d_name, "." ) && strcmp( d->d_name, ".." ) ) {
			found = 1;
			break;
		}
	}

	closedir( fdir );
	return found;
}

void Com_Memset( void *dest, int val, size_t count ) {
	memset( dest, val, count );
}

void Com_Memcpy( void *dest, const void *src, size_t count ) {
	memcpy( dest, src, count );
}
