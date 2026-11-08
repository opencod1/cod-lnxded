/*
 * vc7_compat.h -- one source, two compilers.
 */
#ifndef __VC7_COMPAT_H__
#define __VC7_COMPAT_H__

#define FCAST( x ) ( ( float )( x ) )
typedef float rfloat;

#if defined( __GNUC__ ) && __GNUC__ < 3
#define COD1_X87_LOCALS 1
#endif

#endif /* __VC7_COMPAT_H__ */
