#ifdef __cplusplus
extern "C" {
#endif

#include "../qcommon/qcommon.h"
#include "scr_local.h"

#include <ctype.h>

qboolean Scr_IsInOpcodeMemory( const char *pos ) {
	return ( (unsigned int)pos >= (unsigned int)scrVarPub_programBuffer
		  && (unsigned int)pos <  (unsigned int)scrVarPub_programBuffer + (unsigned int)scrCompilePub_programLen )
		? qtrue : qfalse;
}

qboolean Scr_IsInOpcodeBuffer_m( const char *pos ) {
	return ( (unsigned int)pos >= (unsigned int)scrCompileGlob_devOpBuffer
		  && (unsigned int)pos <  (unsigned int)developerCodeStart )
		? qtrue : qfalse;
}

qboolean Scr_IsInDeveloperOpcodeMemory( const char *pos ) {
	return ( (unsigned int)pos >= (unsigned int)scrVarPub_programBuffer
		  && (unsigned int)pos <  (unsigned int)scrVarPub_endScriptBuffer )
		? qtrue : qfalse;
}

qboolean Scr_IsIdentifier( const char *name ) {
	while ( *name ) {
		if ( !isalnum( *name ) && *name != '_' ) {
			return qfalse;
		}
		name++;
	}
	return qtrue;
}

qboolean Scr_IsIdentifier__FPCc( const char *name ) {
	return (qboolean)Scr_IsIdentifier( name );
}

#ifdef __cplusplus
}
#endif
