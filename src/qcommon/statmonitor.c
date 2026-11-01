#include "qcommon.h"

#include "../client_mp/cl_refapi.h"   /* re_RegisterShaderNoMip */

#define MAX_STATMONITOR_ENTRIES 64

static statmonitor_t stats[MAX_STATMONITOR_ENTRIES];
static int statCount;

void StatMon_Warning( int type, int duration, const char *materialName ) {
	if ( !com_statmon->integer ) {
		return;
	}

	if ( type < 0 || (unsigned)type >= MAX_STATMONITOR_ENTRIES ) {
		Com_Error( ERR_DROP, "\x15" "StatMon_UpdateEntry: invalid entry '%i'\n", type );
	}

	stats[type].endtime = Sys_Milliseconds() + duration;

	if ( !stats[type].material && cls_rendererStarted ) {
		stats[type].material = (void *)re_RegisterShaderNoMip( materialName, 1 );
	}

	if ( type >= statCount ) {
		statCount = type + 1;
	}
}

void StatMon_GetStatsArray( const statmonitor_t **array, int *count ) {
	*array = stats;
	*count = statCount;
}

void StatMon_Reset( void ) {
	memset( stats, 0, sizeof( stats ) );
	statCount = 0;
}
