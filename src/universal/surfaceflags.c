#include "../qcommon/qcommon.h"

#include <string.h>

typedef struct {
	const char  *name;
	int nonOpaque;
	int surfaceFlags;
	int contents;
} surfaceType_t;

int Com_SurfaceTypeFromName( const char *name ) {
	return -1;
}

const char *Com_SurfaceTypeToName( int type ) {
	return "default";
}

int Com_AddToString( const char *src, char *msg, int len, int maxlen, int mayAddQuotes ) {
	int addQuotes;
	int i;

	addQuotes = 0;
	if ( mayAddQuotes ) {
		if ( src[0] ) {
			for ( i = 0 ; i < maxlen - len && src[i] ; i++ ) {
				if ( src[i] <= ' ' ) {
					addQuotes = 1;
					break;
				}
			}
		} else {
			addQuotes = 1;
		}
		if ( addQuotes && len < maxlen ) {
			msg[len++] = '"';
		}
	}

	for ( i = 0 ; len < maxlen && src[i] ; i++ ) {
		msg[len++] = src[i];
	}

	if ( addQuotes && len < maxlen ) {
		msg[len++] = '"';
	}

	return len;
}
