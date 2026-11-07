/*
 * The target is i386 only (ILP32): structure layouts, the game-module syscall
 * ABI and the script VM all assume 4-byte pointers.
 */

#ifndef __Q_PLATFORM_H__
#define __Q_PLATFORM_H__

#ifndef __cplusplus
typedef unsigned char bool;
#endif

#ifdef GAMEDLL
#define LNXDED_GAME_LOCAL static
#else
#define LNXDED_GAME_LOCAL
#endif

#if !defined( GAMEDLL ) || defined( DECL_ORDER_OFF )
#undef DECL_ORDER_Q
#undef DECL_ORDER_BG
#endif

#define PATH_SEP    '/'

#if !defined( __i386__ )
#error "opencod-lnxded targets 32-bit x86 (ILP32) only: build with -m32"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <alloca.h>
#include <ctype.h>

#define __int8      char
#define __int16     short
#define __int32     int
#define __int64     long long

/* Calling conventions.  Meaningful on i386 GCC, and kept so that function
   pointer types (syscalls, qsort callbacks) agree with their definitions. */
#ifndef __cdecl
#define __cdecl     __attribute__(( cdecl ))
#endif
#ifndef __stdcall
#define __stdcall   __attribute__(( stdcall ))
#endif
#ifndef __fastcall
#define __fastcall  __attribute__(( fastcall ))
#endif

#define __declspec( x )         Q_DECLSPEC_##x
#define Q_DECLSPEC_noinline     __attribute__(( noinline ))
#define Q_DECLSPEC_naked        __attribute__(( naked ))
#define Q_DECLSPEC_noreturn     __attribute__(( noreturn ))
#define Q_DECLSPEC_dllexport    __attribute__(( visibility( "default" ) ))
#define Q_DECLSPEC_dllimport

#define __forceinline           __inline__ __attribute__(( always_inline ))

#define _stricmp    strcasecmp
#define _strnicmp   strnicmp
#define stricmp     strcasecmp
#define _vsnprintf  vsnprintf
#define _snprintf   snprintf
#define _alloca     alloca
#define _isatty     isatty
#define _putenv     putenv
#define _isalnum    isalnum

#include <math.h>
#define Q_FISTP( x )    ( (int)lrint( x ) )

#define Q_FSINCOS( a, sinOut, cosOut ) do { \
	long double q_s_, q_c_; \
	__asm__( "fsincos" : "=t"( q_c_ ), "=u"( q_s_ ) : "0"( (long double)( a ) ) ); \
	*( sinOut ) = (float)q_s_; \
	*( cosOut ) = (float)q_c_; \
} while ( 0 )

static __inline int strnicmp( const char *s1, const char *s2, int n ) {
	char c1, c2;

	while ( *s1 && n ) {
		n--;
		c1 = (char)tolower( *s1 );
		c2 = (char)tolower( *s2 );
		s1++;
		s2++;
		if ( c1 < c2 ) {
			return -1;
		}
		if ( c1 > c2 ) {
			return 1;
		}
	}
	if ( *s1 != *s2 && n ) {
		return -1;
	}
	return 0;
}

static __inline char *strlwr( char *s ) {
	char *p;

	p = s;
	if ( p ) {
		while ( *p ) {
			*p = tolower( *p );
			p++;
		}
	}
	return s;
}

static __inline char *strupr( char *s ) {
	char *p;

	p = s;
	if ( p ) {
		while ( *p ) {
			*p = toupper( *p );
			p++;
		}
	}
	return s;
}
#define _strlwr     strlwr
#define _strupr     strupr

#endif /* __Q_PLATFORM_H__ */
