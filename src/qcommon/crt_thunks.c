#include <ctype.h>
#include <stdlib.h>
#include "vc7_compat.h"
#include "q_platform.h"
#include "crt_cpp_runtime.h"

unsigned short __ImageBase;
int __security_cookie;

long j__atol( const char *string ) {
	const unsigned char *p = (const unsigned char *)string;
	unsigned long total = 0;
	int c, sign;

	while ( isspace( *p ) )
		p++;

	c = *p++;
	sign = c;
	if ( c == '-' || c == '+' )
		c = *p++;

	while ( c >= '0' && c <= '9' ) {
		total = 10 * total + (unsigned long)( c - '0' );
		c = *p++;
	}

	return (long)( sign == '-' ? 0ul - total : total );
}

void j__free( void *block ) {
	free( block );
}

#define CUTOFF 8
#define STKSIZ ( 8 * sizeof( void * ) - 2 )

static void __cdecl swap_m( char *a, char *b, unsigned int width ) {
	char tmp;

	if ( a != b ) {
		while ( width-- ) {
			tmp = *a;
			*a++ = *b;
			*b++ = tmp;
		}
	}
}

static void __cdecl shortsort_m( char *lo, char *hi, unsigned int width,
								 int ( __cdecl *comp )( const void *, const void * ) ) {
	char *p, *max;

	while ( hi > lo ) {
		max = lo;
		for ( p = lo + width; p <= hi; p += width ) {
			if ( comp( p, max ) > 0 ) {
				max = p;
			}
		}
		swap_m( max, hi, width );
		hi -= width;
	}
}

void qsort_m( void *base, unsigned int num, unsigned int width,
			  int ( __cdecl *comp )( const void *, const void * ) ) {
	char *lo, *hi;
	char *mid;
	char *loguy, *higuy;
	unsigned int size;
	char *lostk[STKSIZ], *histk[STKSIZ];
	int stkptr;

	if ( num < 2 || width == 0 )
		return;

	stkptr = 0;

	lo = base;
	hi = (char *)base + width * ( num - 1 );

recurse:

	size = ( hi - lo ) / width + 1;

	if ( size <= CUTOFF ) {
		shortsort_m( lo, hi, width, comp );
	} else {
		mid = lo + ( size / 2 ) * width;

		if ( comp( lo, mid ) > 0 ) {
			swap_m( lo, mid, width );
		}
		if ( comp( lo, hi ) > 0 ) {
			swap_m( lo, hi, width );
		}
		if ( comp( mid, hi ) > 0 ) {
			swap_m( mid, hi, width );
		}

		loguy = lo;
		higuy = hi;

		for ( ;; ) {
			if ( mid > loguy ) {
				do {
					loguy += width;
				} while ( loguy < mid && comp( loguy, mid ) <= 0 );
			}
			if ( mid <= loguy ) {
				do {
					loguy += width;
				} while ( loguy <= hi && comp( loguy, mid ) <= 0 );
			}

			do {
				higuy -= width;
			} while ( higuy > mid && comp( higuy, mid ) > 0 );

			if ( higuy < loguy )
				break;

			swap_m( loguy, higuy, width );

			if ( mid == higuy )
				mid = loguy;
		}

		higuy += width;
		if ( mid < higuy ) {
			do {
				higuy -= width;
			} while ( higuy > mid && comp( higuy, mid ) == 0 );
		}
		if ( mid >= higuy ) {
			do {
				higuy -= width;
			} while ( higuy > lo && comp( higuy, mid ) == 0 );
		}

		if ( higuy - lo >= hi - loguy ) {
			if ( lo < higuy ) {
				lostk[stkptr] = lo;
				histk[stkptr] = higuy;
				++stkptr;
			}

			if ( loguy < hi ) {
				lo = loguy;
				goto recurse;
			}
		} else {
			if ( loguy < hi ) {
				lostk[stkptr] = loguy;
				histk[stkptr] = hi;
				++stkptr;
			}

			if ( lo < higuy ) {
				hi = higuy;
				goto recurse;
			}
		}
	}

	--stkptr;
	if ( stkptr >= 0 ) {
		lo = lostk[stkptr];
		hi = histk[stkptr];
		goto recurse;
	} else
		return;
}

int putenv_m( const char *envstring ) {
	return _putenv( (char *)envstring );
}

void *crt_operator_new( unsigned int size ) {
	return malloc( size );
}

void std_String_base_Xran( void ) {
	abort();
}

void std_String_base_Xlen( void ) {
	abort();
}
