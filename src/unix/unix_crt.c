#include <ctype.h>

char *strlwr( char *s ) {
	char *p;

	for ( p = s; *p; p++ ) {
		*p = (char)tolower( (unsigned char)*p );
	}
	return s;
}

char *strupr( char *s ) {
	char *p;

	for ( p = s; *p; p++ ) {
		*p = (char)toupper( (unsigned char)*p );
	}
	return s;
}
