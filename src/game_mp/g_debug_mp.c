// g_debug_mp.c -- debug drawing helpers built on trap_AddDebugLine

#include <math.h>

#include "g_local.h"

// the 12 edges of a box, as index pairs into the 8 corners G_DebugBox builds
static const int boxEdges[12][2] = {
	{ 0, 1 }, { 0, 2 }, { 0, 4 }, { 1, 3 },
	{ 1, 5 }, { 2, 3 }, { 2, 6 }, { 3, 7 },
	{ 4, 5 }, { 4, 6 }, { 5, 7 }, { 6, 7 }
};

void G_DebugLine( const vec3_t start, const vec3_t end, const vec3_t color, int depthTest, int duration ) {
	trap_AddDebugLine( start, end, color, depthTest, duration );
}

void G_DebugBox( const vec3_t mins, const vec3_t maxs, const vec3_t color, int depthTest, int duration ) {
	vec3_t corners[8];
	int i, j;

	for ( i = 0 ; i < 8 ; i++ ) {
		for ( j = 0 ; j < 3 ; j++ ) {
			corners[i][j] = ( i & ( 1 << j ) ) ? maxs[j] : mins[j];
		}
	}

	for ( i = 0 ; i < sizeof( boxEdges ) / sizeof( boxEdges[0] ) ; i++ ) {
		trap_AddDebugLine( corners[boxEdges[i][0]], corners[boxEdges[i][1]], color, depthTest, duration );
	}
}

/*
==================
G_DebugCircle

flat draws the circle on the ground; otherwise it is turned to face client 0's
eye, which is all a listen server ever needs.
==================
*/
void G_DebugCircle( const vec3_t org, float radius, const vec3_t color, int depthTest, qboolean flat, int duration ) {
	vec3_t dir;
	vec3_t viewOrigin;

	if ( flat ) {
		dir[0] = 0;
		dir[1] = 0;
		dir[2] = 1;
	} else {
		VectorCopy( level.clients->ps.origin, viewOrigin );
		viewOrigin[2] += level.clients->ps.viewHeightCurrent;
		VectorSubtract( org, viewOrigin, dir );
	}

	G_DebugCircleEx( org, radius, dir, color, depthTest, duration );
}

void G_DebugCircleEx( const vec3_t org, float radius, const vec3_t dir, const vec3_t color, int depthTest, int duration ) {
	vec3_t points[16];
	vec3_t axis, vRight, vUp;
	float angle, s, c;
	int i;

	VectorNormalize2( dir, axis );
	PerpendicularVector( vRight, axis );
	CrossProduct( axis, vRight, vUp );

	for ( i = 0 ; i < sizeof( points ) / sizeof( points[0] ) ; i++ ) {
		angle = i * ( M_PI * 2 / 16 );
		SinCos( angle, &s, &c );
		s *= radius;
		c *= radius;
		VectorMA( org, s, vUp, points[i] );
		VectorMA( points[i], c, vRight, points[i] );
	}

	for ( i = 0 ; i < sizeof( points ) / sizeof( points[0] ) ; i++ ) {
		trap_AddDebugLine( points[i], points[( i + 1 ) & 15], color, depthTest, duration );
	}
}

/*
==================
G_DebugArc

16 points around org in the xy plane, from startAngle to endAngle, joined by 15
segments -- unlike G_DebugCircleEx the ring is not closed.
==================
*/
void G_DebugArc( const vec3_t org, float radius, float startAngle, float endAngle, const vec3_t color, int depthTest, int duration ) {
	vec3_t points[16];
	float step, angle, s, c;
	int i;

	step = ( endAngle - startAngle ) / 15;
	if ( step < 0 ) {
		startAngle -= 360.0f;
		step = ( endAngle - startAngle ) / 15;
	}

	for ( i = 0 ; i < sizeof( points ) / sizeof( points[0] ) ; i++ ) {
		angle = ( startAngle + i * step ) * M_PI / 180;
		SinCos( angle, &s, &c );
		points[i][0] = c * radius + org[0];
		points[i][1] = s * radius + org[1];
		points[i][2] = org[2];
	}

	for ( i = 0 ; i < sizeof( points ) / sizeof( points[0] ) - 1 ; i++ ) {
		G_DebugLine( points[i], points[i + 1], color, depthTest, duration );
	}
}

/*
==================
Q_rint

Round to the nearest integer.  The bias is 0.5 - 2^-30, so x.0 stays x
and x.5 rounds up.
==================
*/
float Q_rint( float in ) {
	return floor( in + 0.5f );
}
