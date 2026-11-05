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
