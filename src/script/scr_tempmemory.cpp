#ifdef __cplusplus
extern "C" {
#endif

#include "scr_local.h"

int currentPos = 0;
#define scrTempMemory_currentPos currentPos

extern void *Hunk_ReallocateTempMemory( int size );

void TempMemoryReset( void ) {
	scrTempMemory_currentPos = 0;
}

void *TempMalloc( int len ) {
	int   newPos;
	char *result;

	newPos = scrTempMemory_currentPos + len;
	result = (char *)Hunk_ReallocateTempMemory( scrTempMemory_currentPos + len ) + scrTempMemory_currentPos;
	scrTempMemory_currentPos = newPos;
	return result;
}

void TempMemorySetPos( void *pos ) {
	scrTempMemory_currentPos -= (char *)TempMalloc( 0 ) - (char *)pos;
	Hunk_ReallocateTempMemory( scrTempMemory_currentPos );
}

#ifdef __cplusplus
}
#endif
