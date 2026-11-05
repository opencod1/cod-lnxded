#include "g_local.h"

void target_location_linkup( gentity_t *ent ) {
	int i;
	int n;

	if ( level.locationLinked ) {
		return;
	}

	level.locationLinked = qtrue;

	level.locationHead = NULL;

	trap_SetConfigstring( CS_LOCATIONS, "unknown" );

	for ( i = 0, ent = g_entities, n = 1 ; i < level.num_entities ; i++, ent++ ) {
		if ( ent->classname == scr_const.target_location ) {
			// lets overload some variables!
			ent->health = n; // use for location marking
			trap_SetConfigstring( CS_LOCATIONS + n, SL_ConvertToString( ent->message ) );
			n++;
			ent->nextTrain = level.locationHead;
			level.locationHead = ent;
		}
	}

	// All linked together now
}

/*QUAKED target_location (0 0.5 0) (-8 -8 -8) (8 8 8)
Set "message" to the name of this location.
Set "count" to 0-7 for color.
0:white 1:red 2:green 3:yellow 4:blue 5:cyan 6:magenta 7:white
*/
void SP_target_location( gentity_t *self ) {
	Scr_SetString( &self->classname, scr_const.target_location );

	self->think = target_location_linkup;
	self->nextthink = level.time + 200;         // Let them all spawn first

	G_SetOrigin( self, self->r.currentOrigin );
}
