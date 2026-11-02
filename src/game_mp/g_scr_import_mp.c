#include "g_local.h"

typedef void ( *scrImportSourceIO_t )( void *buffer, int len );

/*
=============
Scr_FarHook

Copies the engine's block of script entry points over the import pointers
and returns the entry points the script VM calls into the module with.
=============
*/

// 102 pointers, Scr_GetBool through MT_Free
#define SCR_IMPORT_BLOCK_SIZE       0x198

typedef enum scrExport_e {
	SCR_EXP_GET_FUNCTION        = 0,
	SCR_EXP_GET_METHOD          = 1,
	SCR_EXP_SET_OBJECT_FIELD    = 2,
	SCR_EXP_GET_OBJECT_FIELD    = 3,
	SCR_EXP_LOAD_READ           = 4,

	SCR_EXP_COUNT               = 5
} scrExport_t;

typedef void ( *xfunction_t )( void );
typedef void ( *xmethod_t )( unsigned int entnum );
xfunction_t Scr_GetFunction( const char **pName, int *pDeveloper );
xmethod_t   Scr_GetMethod( const char **pName, int *pDeveloper );
extern void ( *scr_gameExports[SCR_EXP_COUNT] )( void );

void *Scr_FarHook( void *scrImports ) {
	if ( scrImports ) {
		memcpy( &scr_imports, scrImports, SCR_IMPORT_BLOCK_SIZE );
	}

	scr_gameExports[SCR_EXP_GET_FUNCTION] = (void ( * )( void ))Scr_GetFunction;
	scr_gameExports[SCR_EXP_GET_METHOD] = (void ( * )( void ))Scr_GetMethod;
	scr_gameExports[SCR_EXP_SET_OBJECT_FIELD] = (void ( * )( void ))Scr_SetObjectField;
	scr_gameExports[SCR_EXP_GET_OBJECT_FIELD] = (void ( * )( void ))Scr_GetObjectField;
	scr_gameExports[SCR_EXP_LOAD_READ] = (void ( * )( void ))Scr_LoadRead;

	return scr_gameExports;
}
