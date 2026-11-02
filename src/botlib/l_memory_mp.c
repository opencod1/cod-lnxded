/*****************************************************************************
 * name:		l_memory_mp.c
 *
 * desc:		memory allocation
 *
 *****************************************************************************/

#include "../qcommon/qcommon.h"
#include "l_memory.h"

#define MEM_ID      0x12345678l
#define HUNK_ID     0x87654321l

/* only the MEMDEBUG allocators update these */
int allocatedmemory;
int totalmemorysize;
int numblocks;

extern void *Hunk_AllocAlignInternal( int size, int align );

/*
=================
GetMemory
=================
*/
void *GetMemory( unsigned long size ) {
	void *ptr;
	unsigned long *memid;

	ptr = Z_MallocInternal( size + sizeof( unsigned long ) );
	if ( !ptr ) {
		return NULL;
	}
	memid = (unsigned long *) ptr;
	*memid = MEM_ID;

	return (void *) ( (char *) ptr + sizeof( unsigned long ) );
}

/*
=================
GetClearedMemory
=================
*/
void *GetClearedMemory( unsigned long size ) {
	void *ptr;

	ptr = GetMemory( size );
	memset( ptr, 0, size );
	return ptr;
}

void *GetHunkMemory( unsigned long size ) {
	void *ptr;
	unsigned long *memid;

	ptr = (void *) Hunk_AllocAlignInternal( size + sizeof( unsigned long ), 32 );
	if ( !ptr ) {
		return NULL;
	}
	memid = (unsigned long *) ptr;
	*memid = HUNK_ID;

	return (void *) ( (char *) ptr + sizeof( unsigned long ) );
}

/*
=================
GetClearedHunkMemory
=================
*/
void *GetClearedHunkMemory( unsigned long size ) {
	void *ptr;

	ptr = GetHunkMemory( size );
	memset( ptr, 0, size );
	return ptr;
}

/*
=================
FreeMemory

Hunk blocks fail the MEM_ID test and are left alone: hunk memory is only
ever released as a whole.
=================
*/
void FreeMemory( void *ptr ) {
	unsigned long *memid;

	memid = (unsigned long *) ( (char *) ptr - sizeof( unsigned long ) );

	if ( *memid == MEM_ID ) {
		free( memid );
	}
}

/*
=================
PrintUsedMemorySize
PrintMemoryLabels

Only MEMDEBUG builds keep track of the blocks, so both are empty here.
=================
*/
void PrintUsedMemorySize( void ) {
}

void PrintMemoryLabels( void ) {
}
