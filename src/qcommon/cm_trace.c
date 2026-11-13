#include "cm_local.h"

void CM_TraceThroughPatchCollide( traceWork_t *tw, const patchCollide_t *pc );
qboolean CM_SightTraceThroughPatchCollide( traceWork_t *tw,
										   const patchCollide_t *pc );
qboolean CM_PositionTestInPatchCollide( traceWork_t *tw,
										const patchCollide_t *pc );
void CM_TraceThroughTerrainCollide( traceWork_t *tw, void *tc );
qboolean CM_SightTraceThroughTerrainCollide( traceWork_t *tw, void *tc );
qboolean CM_PositionTestInTerrainCollide( traceWork_t *tw, void *tc );

vec_t VectorNormalize2( const vec3_t v, vec3_t out );
void VectorInverse( vec3_t v );

typedef struct cmSphereRecord_t
{
	sphere_t sphere;
	vec3_t extents;
} cmSphereRecord_t;

#define CM_TEMP_BOX_HANDLE      BOX_MODEL_HANDLE
#define CM_TEMP_CAPSULE_HANDLE  CAPSULE_MODEL_HANDLE

#define SURFACE_CLIP_EPSILON    0.125f

#define CM_DotProductR( x, y, a, b, c ) \
	( ( rfloat )( x )[a] * ( y )[a] + ( rfloat )( x )[b] * ( y )[b] + \
	  ( rfloat )( x )[c] * ( y )[c] )
#define CM_VectorSubtractR( a, b, c ) \
	( ( c )[0] = ( rfloat )( a )[0] - ( b )[0], \
	  ( c )[1] = ( rfloat )( a )[1] - ( b )[1], \
	  ( c )[2] = ( rfloat )( a )[2] - ( b )[2] )
#define CM_VectorAddR( a, b, c ) \
	( ( c )[0] = ( rfloat )( a )[0] + ( b )[0], \
	  ( c )[1] = ( rfloat )( a )[1] + ( b )[1], \
	  ( c )[2] = ( rfloat )( a )[2] + ( b )[2] )

#ifdef COD1_X87_LOCALS
#define CM_BRUSH_DOT( x, y, a, b, c )   DotProduct( x, y )
#define CM_BRUSH_SUBTRACT( a, b, c )    VectorSubtract( a, b, c )
#define CM_BRUSH_ADD( a, b, c )         VectorAdd( a, b, c )
#define CM_SIGHT_ENTER_FRAC             enterFrac
#define CM_TRACE_ENTER_FRAC             enterFrac
#else
#define CM_BRUSH_DOT( x, y, a, b, c )   CM_DotProductR( x, y, a, b, c )
#define CM_BRUSH_SUBTRACT( a, b, c )    CM_VectorSubtractR( a, b, c )
#define CM_BRUSH_ADD( a, b, c )         CM_VectorAddR( a, b, c )
#define CM_SIGHT_ENTER_FRAC             ( ( rfloat )d1 / f )
#define CM_TRACE_ENTER_FRAC             ( ( ( rfloat )d1 - SURFACE_CLIP_EPSILON ) / f )
#endif

static void CM_TraceThroughBrush( traceWork_t *tw, const cbrush_t *brush );
static qboolean CM_TraceSphereThroughSphere( traceWork_t *tw,
											 const vec3_t start,
											 const vec3_t end,
											 const vec3_t sphereOrigin,
											 float sphereRadius );
static qboolean CM_TraceCylinderThroughCylinder( traceWork_t *tw,
												 const vec3_t cylinderOrigin,
												 float cylinderHalfHeight,
												 float cylinderRadius );
static int CM_SightTraceThroughBrush( const traceWork_t *tw,
									  const cbrush_t *brush );
/* decl order: cm_trace.c */
void CM_BoxTrace( trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask, qboolean capsule );
int CM_BoxSightTrace( int oldHitNum, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask, qboolean capsule );
void CM_TransformedBoxTraceExternal( trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask, const vec3_t origin, const vec3_t angles, qboolean capsule );
void RotatePoint( vec3_t point, vec3_t matrix[3] );
void TransposeMatrix( vec3_t in[3], vec3_t out[3] );
void CreateRotationMatrix( const vec3_t angles, vec3_t matrix[3] );
void CM_ProjectPointOntoVector( const vec3_t point, const vec3_t vStart, const vec3_t vDir, vec3_t vProj );
float CM_VectorDistanceSquared( const vec3_t p1, const vec3_t p2 );
float SquareRootFloat( float number );
void CM_TraceThroughPatch( traceWork_t *tw, const cPatch_t *patch );
qboolean CM_SightTraceThroughPatch( const traceWork_t *tw, const cPatch_t *patch );
qboolean CM_SightTraceSphereThroughSphere( const traceWork_t *tw, const vec3_t start, const vec3_t end, const vec3_t sphereOrigin, float sphereRadius );
/* end decl order: cm_trace.c */
qboolean CM_SightTraceSphereThroughSphere( const traceWork_t *tw,
												  const vec3_t start,
												  const vec3_t end,
												  const vec3_t sphereOrigin,
												  float sphereRadius );
static qboolean CM_SightTraceCylinderThroughCylinder( const traceWork_t *tw,
													  const vec3_t origin,
													  float halfheight,
													  float radius );

static float CM_Q_fabs( float v ) {
	return fabs( v );
}

void RotatePoint( vec3_t point, vec3_t matrix[3] ) {
	vec3_t tvec;

	VectorCopy( point, tvec );
	point[0] = DotProduct( matrix[0], tvec );
	point[1] = DotProduct( matrix[1], tvec );
	point[2] = DotProduct( matrix[2], tvec );
}

void TransposeMatrix( vec3_t in[3], vec3_t out[3] ) {
	int i, j;

	for ( i = 0; i < 3; i++ ) {
		for ( j = 0; j < 3; j++ ) {
			out[i][j] = in[j][i];
		}
	}
}

void CreateRotationMatrix( const vec3_t angles, vec3_t matrix[3] ) {
	AngleVectors( angles, matrix[0], matrix[1], matrix[2] );
	VectorInverse( matrix[1] );
}

void CM_ProjectPointOntoVector( const vec3_t point, const vec3_t vStart,
								const vec3_t vDir, vec3_t vProj ) {
	vec3_t pVec;

	VectorSubtract( point, vStart, pVec );
	VectorMA( vStart, DotProduct( pVec, vDir ), vDir, vProj );
}

float CM_DistanceFromLineSquared( const vec3_t p, const vec3_t lp1,
								  const vec3_t lp2, const vec3_t dir ) {
	vec3_t proj, t;
	int j;

	CM_ProjectPointOntoVector( p, lp1, dir, proj );

	for ( j = 0; j < 3; j++ ) {
		if ( ( proj[j] > lp1[j] && proj[j] > lp2[j] ) ||
			 ( proj[j] < lp1[j] && proj[j] < lp2[j] ) ) {
			break;
		}
	}

	if ( j < 3 ) {
		if ( fabs( proj[j] - lp1[j] ) < fabs( proj[j] - lp2[j] ) ) {
			VectorSubtract( p, lp1, t );
		} else {
			VectorSubtract( p, lp2, t );
		}
		return DotProduct( t, t );
	}

	VectorSubtract( p, proj, t );
	return DotProduct( t, t );
}

float CM_VectorDistanceSquared( const vec3_t p1, const vec3_t p2 ) {
	vec3_t dir;

	VectorSubtract( p2, p1, dir );
	return DotProduct( dir, dir );
}

float SquareRootFloat( float number ) {
	int i;
	float x, y;
	const float f = 1.5F;

	x = number * 0.5F;
	y = number;
	i = *( int * )&y;
	i = 0x5F3759DF - ( i >> 1 );
	y = *( float * )&i;
	y = y * ( f - ( x * y * y ) );
	y = y * ( f - ( x * y * y ) );
	return number * y;
}

void CM_TestBoxInBrush( traceWork_t *tw, const cbrush_t *brush ) {
	int			i;
	const cplane_t	*plane;
	float		dist;
	float		d1;
	const cbrushside_t	*side;
	float		t;
	vec3_t		startp;

	if ( tw->bounds[0][0] > brush->bounds[1][0] ||
		 tw->bounds[0][1] > brush->bounds[1][1] ||
		 tw->bounds[0][2] > brush->bounds[1][2] ||
		 tw->bounds[1][0] < brush->bounds[0][0] ||
		 tw->bounds[1][1] < brush->bounds[0][1] ||
		 tw->bounds[1][2] < brush->bounds[0][2] ) {
		return;
	}

	side = brush->sides;
	i = brush->numSides;

	if ( tw->sphere.use ) {
		for ( ; i != 0; i--, side++ ) {
			plane = side->plane;

			dist = plane->dist + tw->sphere.radius;
			t = DotProduct( plane->normal, tw->sphere.offset );
			if ( t > 0 ) {
				VectorSubtract( tw->start, tw->sphere.offset, startp );
			} else {
				VectorAdd( tw->start, tw->sphere.offset, startp );
			}
			d1 = DotProduct( startp, plane->normal ) - dist;
			if ( d1 > 0 ) {
				return;
			}
		}
	} else {
		for ( ; i != 0; i--, side++ ) {
			plane = side->plane;

			dist = plane->dist - DotProduct( tw->offsets[ plane->signbits ], plane->normal );
			d1 = DotProduct( tw->start, plane->normal ) - dist;
			if ( d1 > 0 ) {
				return;
			}
		}
	}

	tw->trace.startsolid = tw->trace.allsolid = qtrue;
	tw->trace.fraction = 0;
	tw->trace.contents = brush->contents;
}

void CM_TestInLeaf( traceWork_t *tw, const cLeaf_t *leaf ) {
	int i;
	cbrush_t *b;
	cPatch_t *patch;

	for ( i = 0; i < ( int )leaf->numLeafBrushes; i++ ) {
		int brushnum = cm_leafbrushes[leaf->firstLeafBrush + i];

		b = &cm_brushes[brushnum];
		if ( b->checkcount != cm_checkcount ) {
			b->checkcount = cm_checkcount;
			if ( b->contents & tw->contents ) {
				CM_TestBoxInBrush( tw, b );
				if ( tw->trace.allsolid ) {
					return;
				}
			}
		}
	}

	if ( !cm_noCurves->integer ) {
		for ( i = 0; i < ( int )leaf->numLeafSurfaces; i++ ) {
			patch = &cm_patches[cm_leafsurfaces[leaf->firstLeafSurface + i]];
			if ( patch->checkcount != cm_checkcount ) {
				patch->checkcount = cm_checkcount;
				if ( patch->contents & tw->contents ) {
					if ( patch->pc ) {
						if ( CM_PositionTestInPatchCollide( tw, patch->pc ) ) {
							tw->trace.allsolid = 1;
							tw->trace.startsolid = 1;
							tw->trace.fraction = 0.0f;
							return;
						}
					} else {
						if ( CM_PositionTestInTerrainCollide( tw, patch->tc ) ) {
							tw->trace.allsolid = 1;
							tw->trace.startsolid = 1;
							tw->trace.fraction = 0.0f;
							return;
						}
					}
				}
			}
		}
	}
}

void CM_TestCapsuleInCapsule( traceWork_t *tw ) {
	vec3_t top, bottom;
	vec3_t p1, p2, tmp;
	vec3_t offset, symetricSize[2];
	float radius, halfwidth, halfheight, offs, r;
	rfloat zdelta, cylinderHalfHeight;
	int i;

	VectorAdd( tw->start, tw->sphere.offset, top );
	VectorSubtract( tw->start, tw->sphere.offset, bottom );
	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( cm_boxModel.mins[i] + cm_boxModel.maxs[i] ) * 0.5f;
		symetricSize[0][i] = cm_boxModel.mins[i] - offset[i];
		symetricSize[1][i] = cm_boxModel.maxs[i] - offset[i];
	}
	halfwidth = symetricSize[1][0];
	halfheight = symetricSize[1][2];
	radius = ( halfwidth > halfheight ) ? halfheight : halfwidth;
	offs = halfheight - radius;

	r = ( tw->sphere.radius + radius ) * ( tw->sphere.radius + radius );
	VectorCopy( offset, p1 );
	p1[2] += offs;
	VectorSubtract( p1, top, tmp );
	if ( DotProduct( tmp, tmp ) < r ) {
		tw->trace.startsolid = tw->trace.allsolid = qtrue;
		tw->trace.fraction = 0.0f;
	}
	VectorSubtract( p1, bottom, tmp );
	if ( DotProduct( tmp, tmp ) < r ) {
		tw->trace.startsolid = tw->trace.allsolid = qtrue;
		tw->trace.fraction = 0.0f;
	}
	VectorCopy( offset, p2 );
	p2[2] -= offs;
	VectorSubtract( p2, top, tmp );
	if ( DotProduct( tmp, tmp ) < r ) {
		tw->trace.startsolid = tw->trace.allsolid = qtrue;
		tw->trace.fraction = 0.0f;
	}
	VectorSubtract( p2, bottom, tmp );
	if ( DotProduct( tmp, tmp ) < r ) {
		tw->trace.startsolid = tw->trace.allsolid = qtrue;
		tw->trace.fraction = 0.0f;
	}

	zdelta = tw->start[2] - offset[2];
	cylinderHalfHeight = offs + tw->sphere.halfheight - tw->sphere.radius;
	if ( zdelta <= cylinderHalfHeight && zdelta >= -cylinderHalfHeight ) {
		top[2] = p1[2] = 0;
		VectorSubtract( top, p1, tmp );
		if ( DotProduct( tmp, tmp ) < r ) {
			tw->trace.fraction = 0.0f;
			tw->trace.startsolid = tw->trace.allsolid = qtrue;
		}
	}
}

void CM_TestBoundingBoxInCapsule( traceWork_t *tw ) {
	rfloat offset[3];
	vec3_t size[2];
	int i;

	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( ( rfloat )cm_boxModel.mins[i] + cm_boxModel.maxs[i] ) *
					0.5f;
		size[0][i] = cm_boxModel.mins[i] - offset[i];
		size[1][i] = cm_boxModel.maxs[i] - offset[i];
		tw->start[i] -= offset[i];
		tw->end[i] -= offset[i];
	}

	tw->sphere.use = qtrue;
	tw->sphere.radius = ( size[1][0] > size[1][2] ) ? size[1][2] : size[1][0];
	tw->sphere.halfheight = size[1][2];
	VectorSet( tw->sphere.offset, 0, 0, size[1][2] - tw->sphere.radius );

	CM_TempBoxModel( tw->mins, tw->maxs, box_brush->contents, qfalse );
	CM_TestBoxInBrush( tw, box_brush );
}

void CM_PositionTest( traceWork_t *tw ) {
	int leafs[1024];
	leafList_t ll;

	int i;

	VectorAdd( tw->start, tw->mins, ll.bounds[0] );
	VectorAdd( tw->start, tw->maxs, ll.bounds[1] );

	for ( i = 0 ; i < 3 ; i++ ) {
		ll.bounds[0][i] -= 1;
		ll.bounds[1][i] += 1;
	}

	ll.count = 0;
	ll.maxcount = 1024;
	ll.list = leafs;
	ll.storeLeafs = CM_StoreLeafs;
	ll.lastLeaf = 0;
	ll.overflowed = qfalse;

	cm_checkcount++;
	CM_BoxLeafnums_r( &ll, 0 );
	cm_checkcount++;

	for ( i = 0; i < ll.count; i++ ) {
		CM_TestInLeaf( tw, &cm_leafs[leafs[i]] );
		if ( tw->trace.allsolid ) {
			break;
		}
	}
}

qboolean CM_TraceMayIntersectBox( const traceWork_t *tw, const vec3_t mins,
								  const vec3_t maxs ) {
	vec3_t traceCenter;
	vec3_t center;
	vec3_t delta;
	vec3_t cross;
	vec3_t size;
	vec3_t traceSize;
	float projected;

	if ( tw->bounds[0][0] > maxs[0] || tw->bounds[1][0] < mins[0] ) {
		return qfalse;
	}
	if ( tw->bounds[0][1] > maxs[1] || tw->bounds[1][1] < mins[1] ) {
		return qfalse;
	}
	if ( tw->bounds[0][2] > maxs[2] || tw->bounds[1][2] < mins[2] ) {
		return qfalse;
	}

	if ( !tw->isPoint ) {
		return qtrue;
	}

	VectorSubtract( maxs, mins, size );
	VectorAdd( mins, maxs, center );
	VectorAdd( tw->end, tw->start, traceCenter );
	VectorSubtract( traceCenter, center, delta );
	VectorSubtract( tw->bounds[1], tw->bounds[0], traceSize );

	/* cross = tw->delta x delta, one axis at a time */
	cross[0] = tw->delta[1] * delta[2] - tw->delta[2] * delta[1];
	projected = size[1] * traceSize[2] + size[2] * traceSize[1];
	if ( cross[0] * cross[0] > projected * projected ) {
		return qfalse;
	}

	cross[1] = tw->delta[2] * delta[0] - tw->delta[0] * delta[2];
	projected = size[0] * traceSize[2] + size[2] * traceSize[0];
	if ( cross[1] * cross[1] > projected * projected ) {
		return qfalse;
	}

	cross[2] = tw->delta[0] * delta[1] - tw->delta[1] * delta[0];
	projected = size[0] * traceSize[1] + size[1] * traceSize[0];
	if ( cross[2] * cross[2] > projected * projected ) {
		return qfalse;
	}

	return qtrue;
}

void CM_TraceThroughPatch( traceWork_t *tw, const cPatch_t *patch ) {
	float oldFrac;

	if ( !CM_TraceMayIntersectBox( tw, patch->mins, patch->maxs ) ) {
		return;
	}

	oldFrac = tw->trace.fraction;

	if ( patch->pc ) {
		CM_TraceThroughPatchCollide( tw, patch->pc );
	} else {
		CM_TraceThroughTerrainCollide( tw, patch->tc );
	}

	if ( tw->trace.fraction < oldFrac ) {
		tw->trace.surfaceFlags = cm_materials[patch->materialNum].surfaceFlags;
		tw->trace.contents = patch->contents;
		tw->trace.material = ( int )&cm_materials[patch->materialNum];
	}
}

static void CM_TraceThroughBrush( traceWork_t *tw, const cbrush_t *brush ) {
	int i, j, pass;
	const cplane_t *plane;
	rfloat dist;
	float enterFrac, leaveFrac;
	float d1;
	rfloat d2;
	qboolean startout;
	float f;
	const cbrushside_t *side, *leadside;
	rfloat t;
	rfloat leaveDenom;
	rfloat startp[3];
	vec3_t endp;
	float sign;
	const float *bounds;
	cplane_t axialPlane;
	cbrushside_t axialSide;

	enterFrac = 0.0f;
	leaveFrac = tw->trace.fraction;
	startout = qtrue;
	leadside = NULL;
	sign = -1.0f;
	bounds = brush->bounds[0];
	pass = 0;

	if ( tw->sphere.use ) {
		for ( ;; ) {
			for ( j = 0; j < 3; j++ ) {
				d1 = ( tw->start[j] - bounds[j] ) * sign - tw->sphereExtents[j];
				d2 = ( ( rfloat )tw->end[j] - bounds[j] ) * sign - tw->sphereExtents[j];

				if ( d1 > 0.0f ) {
					f = FCAST( d1 - d2 );
					if ( d2 > 0.0f ) {
						if ( f <= 0.0f ) {
							return;
						}
						if ( d2 >= SURFACE_CLIP_EPSILON ) {
							return;
						}
						startout = qfalse;
					}
					if ( ( rfloat )d1 - SURFACE_CLIP_EPSILON > enterFrac * f ) {
						enterFrac = FCAST( ( ( rfloat )d1 - SURFACE_CLIP_EPSILON ) / f );
						if ( CM_TRACE_ENTER_FRAC >= leaveFrac ) {
							return;
						}
					} else if ( leadside != NULL ) {
						continue;
					}
					axialSide.materialNum = brush->axialMaterialNum[pass][j];
					VectorClear( axialPlane.normal );
					axialPlane.normal[j] = sign;
					axialSide.plane = &axialPlane;
					leadside = &axialSide;
				} else if ( d2 > 0.0f ) {
					leaveDenom = d1 - d2;
					startout = qfalse;
					if ( leaveFrac * leaveDenom < d1 ) {
						leaveFrac = FCAST( d1 / leaveDenom );
						if ( enterFrac >= leaveFrac ) {
							return;
						}
					}
				}
			}
			if ( pass ) {
				break;
			}
			sign = 1.0f;
			bounds = brush->bounds[1];
			pass = 1;
		}

		side = brush->sides;
		for ( i = brush->numSides; i != 0; i--, side++ ) {
			plane = side->plane;

			dist = ( rfloat )plane->dist + tw->sphere.radius;
			t = CM_BRUSH_DOT( plane->normal, tw->sphere.offset, 2, 0, 1 );
			if ( t > 0.0f ) {
				CM_BRUSH_SUBTRACT( tw->start, tw->sphere.offset, startp );
				VectorSubtract( tw->end, tw->sphere.offset, endp );
			} else {
				CM_BRUSH_ADD( tw->start, tw->sphere.offset, startp );
				VectorAdd( tw->end, tw->sphere.offset, endp );
			}

			d1 = FCAST( CM_BRUSH_DOT( startp, plane->normal, 2, 1, 0 ) - dist );
			d2 = CM_BRUSH_DOT( endp, plane->normal, 2, 1, 0 ) - dist;

			if ( d1 > 0.0f ) {
				f = FCAST( d1 - d2 );
				if ( d2 > 0.0f ) {
					if ( f <= 0.0f ) {
						return;
					}
					if ( d2 >= SURFACE_CLIP_EPSILON ) {
						return;
					}
					startout = qfalse;
				}
				if ( ( rfloat )d1 - SURFACE_CLIP_EPSILON > enterFrac * f ) {
					enterFrac = FCAST( ( ( rfloat )d1 - SURFACE_CLIP_EPSILON ) / f );
					if ( CM_TRACE_ENTER_FRAC >= leaveFrac ) {
						return;
					}
				} else if ( leadside != NULL ) {
					continue;
				}
				leadside = side;
			} else if ( d2 > 0.0f ) {
				leaveDenom = d1 - d2;
				startout = qfalse;
				if ( leaveFrac * leaveDenom < d1 ) {
					leaveFrac = FCAST( d1 / leaveDenom );
					if ( enterFrac >= leaveFrac ) {
						return;
					}
				}
			}
		}
	} else {
		for ( ;; ) {
			for ( j = 0; j < 3; j++ ) {
				d1 = ( tw->start[j] - bounds[j] ) * sign - tw->maxs[j];
				d2 = ( ( rfloat )tw->end[j] - bounds[j] ) * sign - tw->maxs[j];

				if ( d1 > 0.0f ) {
					f = FCAST( d1 - d2 );
					if ( d2 > 0.0f ) {
						if ( f <= 0.0f ) {
							return;
						}
						if ( d2 >= SURFACE_CLIP_EPSILON ) {
							return;
						}
						startout = qfalse;
					}
					if ( ( rfloat )d1 - SURFACE_CLIP_EPSILON > enterFrac * f ) {
						enterFrac = FCAST( ( ( rfloat )d1 - SURFACE_CLIP_EPSILON ) / f );
						if ( CM_TRACE_ENTER_FRAC >= leaveFrac ) {
							return;
						}
					} else if ( leadside != NULL ) {
						continue;
					}
					axialSide.materialNum = brush->axialMaterialNum[pass][j];
					VectorClear( axialPlane.normal );
					axialPlane.normal[j] = sign;
					axialSide.plane = &axialPlane;
					leadside = &axialSide;
				} else if ( d2 > 0.0f ) {
					leaveDenom = d1 - d2;
					startout = qfalse;
					if ( leaveFrac * leaveDenom < d1 ) {
						leaveFrac = FCAST( d1 / leaveDenom );
						if ( enterFrac >= leaveFrac ) {
							return;
						}
					}
				}
			}
			if ( pass ) {
				break;
			}
			sign = 1.0f;
			bounds = brush->bounds[1];
			pass = 1;
		}

		side = brush->sides;
		for ( i = brush->numSides; i != 0; i--, side++ ) {
			plane = side->plane;

			dist = plane->dist - DotProduct( tw->offsets[plane->signbits], plane->normal );
			d1 = DotProduct( tw->start, plane->normal ) - dist;
			d2 = DotProduct( tw->end, plane->normal ) - dist;

			if ( d1 > 0.0f ) {
				f = FCAST( d1 - d2 );
				if ( d2 > 0.0f ) {
					if ( f <= 0.0f ) {
						return;
					}
					if ( d2 >= SURFACE_CLIP_EPSILON ) {
						return;
					}
					startout = qfalse;
				}
				if ( ( rfloat )d1 - SURFACE_CLIP_EPSILON > enterFrac * f ) {
					enterFrac = FCAST( ( ( rfloat )d1 - SURFACE_CLIP_EPSILON ) / f );
					if ( CM_TRACE_ENTER_FRAC >= leaveFrac ) {
						return;
					}
				} else if ( leadside != NULL ) {
					continue;
				}
				leadside = side;
			} else if ( d2 > 0.0f ) {
				leaveDenom = d1 - d2;
				startout = qfalse;
				if ( leaveFrac * leaveDenom < d1 ) {
					leaveFrac = FCAST( d1 / leaveDenom );
					if ( enterFrac >= leaveFrac ) {
						return;
					}
				}
			}
		}
	}

	tw->trace.contents = brush->contents;

	if ( leadside == NULL ) {
		tw->trace.startsolid = 1;
		if ( startout ) {
			tw->trace.fraction = 0.0f;
			tw->trace.allsolid = 1;
		}
		return;
	}

	tw->trace.fraction = enterFrac;
	VectorCopy( leadside->plane->normal, tw->trace.normal );
	tw->trace.surfaceFlags = cm_materials[leadside->materialNum].surfaceFlags;
	tw->trace.material = ( int )&cm_materials[leadside->materialNum];
}

void CM_TraceThroughLeaf( traceWork_t *tw, const cLeaf_t *leaf ) {
	int i;
	int brushnum, patchnum;
	cbrush_t *b;
	cPatch_t *patch;

	for ( i = 0; i < ( int )leaf->numLeafBrushes; i++ ) {
		brushnum = cm_leafbrushes[leaf->firstLeafBrush + i];
		b = &cm_brushes[brushnum];

		if ( b->checkcount == cm_checkcount ) {
			continue;
		}
		b->checkcount = cm_checkcount;

		if ( !( b->contents & tw->contents ) ) {
			continue;
		}

		CM_TraceThroughBrush( tw, b );
		if ( tw->trace.fraction == 0.0f ) {
			return;
		}
	}

	if ( cm_noCurves->integer ) {
		return;
	}

	for ( i = 0; i < ( int )leaf->numLeafSurfaces; i++ ) {
		patch = &cm_patches[cm_leafsurfaces[leaf->firstLeafSurface + i]];

		if ( patch->checkcount == cm_checkcount ) {
			continue;
		}
		patch->checkcount = cm_checkcount;

		if ( !( patch->contents & tw->contents ) ) {
			continue;
		}

		CM_TraceThroughPatch( tw, patch );
		if ( tw->trace.fraction == 0.0f ) {
			return;
		}
	}
}

static qboolean CM_TraceSphereThroughSphere( traceWork_t *tw,
											 const vec3_t start,
											 const vec3_t end,
											 const vec3_t sphereOrigin,
											 float sphereRadius ) {
	vec3_t delta, normal;
	float deltaLenSq, radiusSquared, startDist;
	float deltaDot, disc, dist;
	float baseFrac, enterFrac;

	VectorSubtract( start, sphereOrigin, delta );

	radiusSquared = ( sphereRadius + tw->sphere.radius ) *
					( sphereRadius + tw->sphere.radius );
	startDist = DotProduct( delta, delta ) - radiusSquared;

	if ( startDist <= 0.0f ) {
		tw->trace.fraction = 0.0f;
		tw->trace.startsolid = 1;
		VectorNormalize2( delta, tw->trace.normal );
		tw->trace.contents = CM_SetTempBoxModelContents();

		VectorSubtract( end, sphereOrigin, delta );
		if ( DotProduct( delta, delta ) <= radiusSquared ) {
			tw->trace.allsolid = 1;
		}
		return qfalse;
	}

	deltaDot = DotProduct( tw->delta, delta );
	if ( deltaDot >= 0.0f ) {
		return qtrue;
	}

	deltaLenSq = tw->deltaLengthSquared;
	disc = deltaDot * deltaDot - deltaLenSq * startDist;
	if ( disc < 0.0f ) {
		return qtrue;
	}

	dist = VectorNormalize2( delta, normal );
	baseFrac = ( -deltaDot - sqrt( disc ) ) / deltaLenSq;
	enterFrac = baseFrac + ( dist * SURFACE_CLIP_EPSILON ) / deltaDot;

	if ( enterFrac < tw->trace.fraction ) {
		tw->trace.fraction = enterFrac > 0.0f ? enterFrac : 0.0f;
		VectorCopy( normal, tw->trace.normal );
		tw->trace.contents = CM_SetTempBoxModelContents();
		return qfalse;
	}

	return qtrue;
}

static qboolean CM_TraceCylinderThroughCylinder( traceWork_t *tw,
												 const vec3_t cylinderOrigin,
												 float cylinderHalfHeight,
												 float cylinderRadius ) {
	vec3_t delta, normal;
	float radiusSquared, startDist;
	float halfheight, deltaDot, lengthSquared, disc;
	float dist, epsFrac, baseFrac, hitFrac, z;

	VectorSubtract( tw->start, cylinderOrigin, delta );

	radiusSquared = ( cylinderRadius + tw->sphere.radius ) *
					( cylinderRadius + tw->sphere.radius );
	startDist = ( delta[0] * delta[0] + delta[1] * delta[1] ) - radiusSquared;

	if ( startDist <= 0.0f ) {
		halfheight = tw->sphere.halfheight - tw->sphere.radius +
					 cylinderHalfHeight;

		if ( delta[2] > halfheight || delta[2] < -halfheight ) {
			return qtrue;
		}

		tw->trace.fraction = 0.0f;
		tw->trace.startsolid = 1;
		delta[2] = 0.0f;
		VectorNormalize2( delta, tw->trace.normal );
		tw->trace.contents = CM_SetTempBoxModelContents();

		VectorSubtract( tw->end, cylinderOrigin, delta );
		if ( delta[2] <= halfheight && delta[2] >= -halfheight ) {
			tw->trace.allsolid = 1;
		}
		return qfalse;
	}

	deltaDot = tw->delta[0] * delta[0] + tw->delta[1] * delta[1];
	if ( deltaDot >= 0.0f ) {
		return qtrue;
	}

	lengthSquared = tw->delta[0] * tw->delta[0] + tw->delta[1] * tw->delta[1];
	disc = deltaDot * deltaDot - lengthSquared * startDist;
	if ( disc < 0.0f ) {
		return qtrue;
	}

	delta[2] = 0.0f;
	dist = VectorNormalize2( delta, normal );
	epsFrac = ( dist * SURFACE_CLIP_EPSILON ) / deltaDot;
	baseFrac = ( -deltaDot - sqrt( disc ) ) / lengthSquared;
	hitFrac = baseFrac + epsFrac;

	if ( hitFrac < tw->trace.fraction ) {
		halfheight = tw->sphere.halfheight - tw->sphere.radius + cylinderHalfHeight;
		z = tw->start[2] + ( hitFrac - epsFrac ) * tw->delta[2] - cylinderOrigin[2];

		if ( z > halfheight || z < -halfheight ) {
			return qtrue;
		}

		tw->trace.fraction = hitFrac > 0.0f ? hitFrac : 0.0f;
		VectorCopy( normal, tw->trace.normal );
		tw->trace.contents = CM_SetTempBoxModelContents();
		return qfalse;
	}

	return qtrue;
}

void CM_TraceCapsuleThroughCapsule( traceWork_t *tw ) {
	vec3_t topOrigin, bottomOrigin, startTop, startBottom, endTop, endBottom;
	vec3_t center, symetricSize[2];
	float radius, halfwidth, halfheight, offs;
	int i;

	if ( tw->bounds[0][0] > cm_boxModel.maxs[0] + 1.0f ) {
		return;
	}
	if ( tw->bounds[0][1] > cm_boxModel.maxs[1] + 1.0f ) {
		return;
	}
	if ( tw->bounds[0][2] > cm_boxModel.maxs[2] + 1.0f ) {
		return;
	}
	if ( cm_boxModel.mins[0] - 1.0f > tw->bounds[1][0] ) {
		return;
	}
	if ( cm_boxModel.mins[1] - 1.0f > tw->bounds[1][1] ) {
		return;
	}
	if ( cm_boxModel.mins[2] - 1.0f > tw->bounds[1][2] ) {
		return;
	}

	VectorAdd( tw->start, tw->sphere.offset, startTop );
	VectorSubtract( tw->start, tw->sphere.offset, startBottom );
	VectorAdd( tw->end, tw->sphere.offset, endTop );
	VectorSubtract( tw->end, tw->sphere.offset, endBottom );

	for ( i = 0; i < 3; i++ ) {
		center[i] = ( cm_boxModel.mins[i] + cm_boxModel.maxs[i] ) * 0.5f;
		symetricSize[0][i] = cm_boxModel.mins[i] - center[i];
		symetricSize[1][i] = cm_boxModel.maxs[i] - center[i];
	}

	halfwidth = symetricSize[1][0];
	halfheight = symetricSize[1][2];
	radius = halfwidth > halfheight ? halfheight : halfwidth;
	offs = halfheight - radius;

	topOrigin[0] = center[0];
	topOrigin[1] = center[1];
	topOrigin[2] = center[2] + offs;

	bottomOrigin[0] = center[0];
	bottomOrigin[1] = center[1];
	bottomOrigin[2] = center[2] - offs;

	if ( startBottom[2] > topOrigin[2] ) {
		if ( !CM_TraceSphereThroughSphere( tw, startBottom, endBottom,
										   topOrigin, radius ) ) {
			return;
		}
		if ( tw->delta[2] >= 0.0f ) {
			return;
		}
	} else if ( startTop[2] < bottomOrigin[2] ) {
		if ( !CM_TraceSphereThroughSphere( tw, startTop, endTop,
										   bottomOrigin, radius ) ) {
			return;
		}
		if ( tw->delta[2] <= 0.0f ) {
			return;
		}
	}

	if ( CM_TraceCylinderThroughCylinder( tw, center, offs, radius ) ) {
		if ( endBottom[2] > topOrigin[2] ) {
			if ( startBottom[2] <= topOrigin[2] ) {
				CM_TraceSphereThroughSphere( tw, startBottom, endBottom,
											 topOrigin, radius );
			}
		} else if ( endTop[2] < bottomOrigin[2] &&
					startTop[2] >= bottomOrigin[2] ) {
			CM_TraceSphereThroughSphere( tw, startTop, endTop,
										 bottomOrigin, radius );
		}
	}
}

void CM_TraceBoundingBoxThroughCapsule( traceWork_t *tw ) {
	vec3_t offset, size[2];
	int i;

	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( cm_boxModel.mins[i] + cm_boxModel.maxs[i] ) * 0.5f;
		size[0][i] = cm_boxModel.mins[i] - offset[i];
		size[1][i] = cm_boxModel.maxs[i] - offset[i];
		tw->start[i] -= offset[i];
		tw->end[i] -= offset[i];
	}

	tw->sphere.use = qtrue;
	tw->sphere.radius = ( size[1][0] > size[1][2] ) ? size[1][2] : size[1][0];
	tw->sphere.halfheight = size[1][2];
	VectorSet( tw->sphere.offset, 0, 0, size[1][2] - tw->sphere.radius );
	tw->sphereExtents[0] = tw->sphere.radius;
	tw->sphereExtents[1] = tw->sphere.radius;
	tw->sphereExtents[2] = tw->sphere.halfheight;

	CM_TempBoxModel( tw->mins, tw->maxs, box_brush->contents, qfalse );
	CM_TraceThroughBrush( tw, box_brush );
}

void CM_TraceThroughTree( traceWork_t *tw, int num, float p1f, float p2f,
						  const vec3_t p1, const vec3_t p2 ) {
	const cNode_t *node;
	const cplane_t *plane;
	float t1, t2, offset;
	float idist, frac, frac2, midf;
	vec3_t mid;
	int side;

	if ( tw->trace.fraction <= p1f ) {
		return;
	}

	if ( num < 0 ) {
		CM_TraceThroughLeaf( tw, &cm_leafs[-1 - num] );
		return;
	}

	node = cm_nodes + num;
	plane = node->plane;

	if ( plane->type < 3 ) {
		t1 = p1[plane->type] - plane->dist;
		t2 = p2[plane->type] - plane->dist;
		offset = tw->maxs[plane->type];
	} else {
		t1 = DotProduct( plane->normal, p1 ) - plane->dist;
		t2 = DotProduct( plane->normal, p2 ) - plane->dist;
		offset = tw->isPoint ? 0.0f : 2048.0f;
	}

	if ( t1 >= offset + 1.0f && t2 >= offset + 1.0f ) {
		CM_TraceThroughTree( tw, node->children[0], p1f, p2f, p1, p2 );
		return;
	}
	if ( t1 < -offset - 1.0f && t2 < -offset - 1.0f ) {
		CM_TraceThroughTree( tw, node->children[1], p1f, p2f, p1, p2 );
		return;
	}

	if ( t1 < t2 ) {
		idist = 1.0f / ( t1 - t2 );
		side = 1;
		frac2 = ( t1 + offset + SURFACE_CLIP_EPSILON ) * idist;
		frac = ( t1 - offset + SURFACE_CLIP_EPSILON ) * idist;
	} else if ( t1 > t2 ) {
		idist = 1.0f / ( t1 - t2 );
		side = 0;
		frac2 = ( t1 - offset - SURFACE_CLIP_EPSILON ) * idist;
		frac = ( t1 + offset + SURFACE_CLIP_EPSILON ) * idist;
	} else {
		side = 0;
		frac = 1.0f;
		frac2 = 0.0f;
	}

	if ( frac < 0.0f ) {
		frac = 0.0f;
	}
	if ( frac > 1.0f ) {
		frac = 1.0f;
	}

	midf = p1f + ( p2f - p1f ) * frac;
	mid[0] = p1[0] + frac * ( p2[0] - p1[0] );
	mid[1] = p1[1] + frac * ( p2[1] - p1[1] );
	mid[2] = p1[2] + frac * ( p2[2] - p1[2] );

	CM_TraceThroughTree( tw, node->children[side], p1f, midf, p1, mid );

	if ( frac2 < 0.0f ) {
		frac2 = 0.0f;
	}
	if ( frac2 > 1.0f ) {
		frac2 = 1.0f;
	}

	midf = p1f + ( p2f - p1f ) * frac2;
	mid[0] = p1[0] + frac2 * ( p2[0] - p1[0] );
	mid[1] = p1[1] + frac2 * ( p2[1] - p1[1] );
	mid[2] = p1[2] + frac2 * ( p2[2] - p1[2] );

	CM_TraceThroughTree( tw, node->children[side ^ 1], midf, p2f, mid, p2 );
}

void CM_Trace( trace_t *results, const vec3_t start, const vec3_t end,
			   const vec3_t mins, const vec3_t maxs, clipHandle_t model,
			   const vec3_t origin, int brushmask, qboolean capsule,
			   const cmSphereRecord_t *sphere ) {
	cmodel_t *cmod;
	traceWork_t tw;
	vec3_t offset;
	int i;

	( void )origin;

	cmod = CM_ClipHandleToModel( model );

	cm_checkcount++;
	Com_Memset( &tw, 0, sizeof( tw ) );
	tw.trace.fraction = results->fraction;

	if ( !mins ) {
		mins = vec3_origin;
	}
	if ( !maxs ) {
		maxs = vec3_origin;
	}

	tw.contents = brushmask;

	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( mins[i] + maxs[i] ) * 0.5f;
		tw.mins[i] = mins[i] - offset[i];
		tw.maxs[i] = maxs[i] - offset[i];
		tw.start[i] = start[i] + offset[i];
		tw.end[i] = end[i] + offset[i];
		tw.delta[i] = tw.end[i] - tw.start[i];
	}
	tw.deltaLengthSquared = DotProduct( tw.delta, tw.delta );

	if ( sphere ) {
		*( cmSphereRecord_t * )&tw.sphere = *sphere;
	} else {
		tw.sphere.use = capsule;
		tw.sphere.radius = tw.maxs[0] > tw.maxs[2] ? tw.maxs[2] : tw.maxs[0];
		tw.sphere.halfheight = tw.maxs[2];
		tw.sphere.offset[0] = 0.0f;
		tw.sphere.offset[1] = 0.0f;
		tw.sphere.offset[2] = tw.maxs[2] - tw.sphere.radius;
	}

	tw.maxsSum = tw.maxs[0] + tw.maxs[1] + tw.maxs[2];

	tw.offsets[0][0] = tw.mins[0];  tw.offsets[0][1] = tw.mins[1];  tw.offsets[0][2] = tw.mins[2];
	tw.offsets[1][0] = tw.maxs[0];  tw.offsets[1][1] = tw.mins[1];  tw.offsets[1][2] = tw.mins[2];
	tw.offsets[2][0] = tw.mins[0];  tw.offsets[2][1] = tw.maxs[1];  tw.offsets[2][2] = tw.mins[2];
	tw.offsets[3][0] = tw.maxs[0];  tw.offsets[3][1] = tw.maxs[1];  tw.offsets[3][2] = tw.mins[2];
	tw.offsets[4][0] = tw.mins[0];  tw.offsets[4][1] = tw.mins[1];  tw.offsets[4][2] = tw.maxs[2];
	tw.offsets[5][0] = tw.maxs[0];  tw.offsets[5][1] = tw.mins[1];  tw.offsets[5][2] = tw.maxs[2];
	tw.offsets[6][0] = tw.mins[0];  tw.offsets[6][1] = tw.maxs[1];  tw.offsets[6][2] = tw.maxs[2];
	tw.offsets[7][0] = tw.maxs[0];  tw.offsets[7][1] = tw.maxs[1];  tw.offsets[7][2] = tw.maxs[2];

	if ( tw.sphere.use ) {
		for ( i = 0; i < 3; i++ ) {
			if ( tw.start[i] < tw.end[i] ) {
				tw.bounds[0][i] = tw.start[i] -
								  ( float )fabs( tw.sphere.offset[i] ) -
								  tw.sphere.radius;
				tw.bounds[1][i] = tw.end[i] +
								  ( float )fabs( tw.sphere.offset[i] ) +
								  tw.sphere.radius;
			} else {
				tw.bounds[0][i] = tw.end[i] -
								  ( float )fabs( tw.sphere.offset[i] ) -
								  tw.sphere.radius;
				tw.bounds[1][i] = tw.start[i] +
								  ( float )fabs( tw.sphere.offset[i] ) +
								  tw.sphere.radius;
			}
		}
	} else {
		for ( i = 0; i < 3; i++ ) {
			if ( tw.start[i] < tw.end[i] ) {
				tw.bounds[0][i] = tw.start[i] + tw.mins[i];
				tw.bounds[1][i] = tw.end[i] + tw.maxs[i];
			} else {
				tw.bounds[0][i] = tw.end[i] + tw.mins[i];
				tw.bounds[1][i] = tw.start[i] + tw.maxs[i];
			}
		}
	}

	if ( start[0] == end[0] && start[1] == end[1] && start[2] == end[2] ) {
		if ( model ) {
			if ( model == CM_TEMP_CAPSULE_HANDLE ) {
				if ( box_brush->contents & tw.contents ) {
					if ( tw.sphere.use ) {
						CM_TestCapsuleInCapsule( &tw );
					} else {
						CM_TestBoundingBoxInCapsule( &tw );
					}
				}
			} else {
				CM_TestInLeaf( &tw, &cmod->leaf );
			}
		} else {
			CM_PositionTest( &tw );
		}
	} else {
		tw.isPoint = ( tw.maxs[0] + tw.maxs[1] + tw.maxs[2] == 0.0f );

		if ( tw.sphere.use ) {
			for ( i = 0; i < 3; i++ ) {
				tw.sphereExtents[i] = tw.sphere.radius +
									  CM_Q_fabs( tw.sphere.offset[i] );
			}
		}

		if ( model ) {
			if ( model == CM_TEMP_CAPSULE_HANDLE ) {
				if ( box_brush->contents & tw.contents ) {
					if ( tw.sphere.use ) {
						CM_TraceCapsuleThroughCapsule( &tw );
					} else {
						CM_TraceBoundingBoxThroughCapsule( &tw );
					}
				}
			} else {
				CM_TraceThroughLeaf( &tw, &cmod->leaf );
			}
		} else {
			CM_TraceThroughTree( &tw, 0, 0.0f, tw.trace.fraction,
								 tw.start, tw.end );
		}
	}

	tw.trace.endpos[0] = start[0] + tw.delta[0] * tw.trace.fraction;
	tw.trace.endpos[1] = start[1] + tw.delta[1] * tw.trace.fraction;
	tw.trace.endpos[2] = start[2] + tw.delta[2] * tw.trace.fraction;

	*results = tw.trace;
}

void CM_BoxTrace( trace_t *results, const vec3_t start, const vec3_t end,
				  const vec3_t mins, const vec3_t maxs, clipHandle_t model,
				  int brushmask, qboolean capsule ) {
	results->fraction = 1.0f;
	CM_Trace( results, start, end, mins, maxs, model, vec3_origin,
			  brushmask, capsule, NULL );
}

void CM_TransformedBoxTrace( trace_t *results, const vec3_t start,
							 const vec3_t end, const vec3_t mins,
							 const vec3_t maxs, clipHandle_t model,
							 int brushmask, const vec3_t origin,
							 const vec3_t angles, qboolean capsule ) {
	trace_t trace;
	vec3_t start_l, end_l;
	qboolean rotated;
	vec3_t offset;
	vec3_t symetricSize[2];
	vec3_t matrix[3], transpose[3];
	int i;
	float halfwidth;
	float halfheight;
	float t;
	cmSphereRecord_t sphere;
	float x, y, z;

	if ( !mins ) {
		mins = vec3_origin;
	}
	if ( !maxs ) {
		maxs = vec3_origin;
	}

	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( mins[i] + maxs[i] ) * 0.5f;
		symetricSize[0][i] = mins[i] - offset[i];
		symetricSize[1][i] = maxs[i] - offset[i];
		start_l[i] = start[i] + offset[i];
		end_l[i] = end[i] + offset[i];
	}

	VectorSubtract( start_l, origin, start_l );
	VectorSubtract( end_l, origin, end_l );

	if ( model != CM_TEMP_BOX_HANDLE &&
		 ( angles[0] || angles[1] || angles[2] ) ) {
		rotated = qtrue;
	} else {
		rotated = qfalse;
	}

	halfwidth = symetricSize[1][0];
	halfheight = symetricSize[1][2];

	sphere.sphere.use = capsule;
	sphere.sphere.radius = ( halfwidth > halfheight ) ? halfheight : halfwidth;
	sphere.sphere.halfheight = halfheight;
	t = halfheight - sphere.sphere.radius;

	if ( rotated ) {
		CreateRotationMatrix( angles, matrix );
		RotatePoint( start_l, matrix );
		RotatePoint( end_l, matrix );
		sphere.sphere.offset[0] = matrix[0][2] * t;
		sphere.sphere.offset[1] = -matrix[1][2] * t;
		sphere.sphere.offset[2] = matrix[2][2] * t;
	} else {
		VectorSet( sphere.sphere.offset, 0, 0, t );
	}

	trace.fraction = results->fraction;
	CM_Trace( &trace, start_l, end_l, symetricSize[0], symetricSize[1], model,
			  origin, brushmask, capsule, &sphere );

	if ( rotated && trace.fraction < results->fraction ) {
		TransposeMatrix( matrix, transpose );
		RotatePoint( trace.normal, transpose );
	}

	trace.endpos[0] = start[0] + trace.fraction * ( end[0] - start[0] );
	trace.endpos[1] = start[1] + trace.fraction * ( end[1] - start[1] );
	trace.endpos[2] = start[2] + trace.fraction * ( end[2] - start[2] );

	*results = trace;
}

void CM_TransformedBoxTraceExternal( trace_t *results, const vec3_t start,
									 const vec3_t end, const vec3_t mins,
									 const vec3_t maxs, clipHandle_t model,
									 int brushmask, const vec3_t origin,
									 const vec3_t angles, qboolean capsule ) {
	results->fraction = 1.0f;
	CM_TransformedBoxTrace( results, start, end, mins, maxs, model, brushmask,
							origin, angles, capsule );
}

qboolean CM_SightTraceThroughPatch( const traceWork_t *tw,
									const cPatch_t *patch ) {
	if ( !CM_TraceMayIntersectBox( tw, patch->mins, patch->maxs ) ) {
		return qtrue;
	}

	if ( patch->pc ) {
		return CM_SightTraceThroughPatchCollide( ( traceWork_t * )tw,
												 patch->pc );
	}
	return CM_SightTraceThroughTerrainCollide( ( traceWork_t * )tw,
											   patch->tc );
}

static int CM_SightTraceThroughBrush( const traceWork_t *tw,
									  const cbrush_t *brush ) {
	float enterFrac, leaveFrac;
	int i, j, pass;
	const cplane_t *plane;
	rfloat dist;
	float d1;
	rfloat d2;
	float f;
	const cbrushside_t *side;
	rfloat startp[3];
	vec3_t endp;
	float sign;
	const float *bounds;
	rfloat t;

	enterFrac = 0.0f;
	leaveFrac = 1.0f;
	sign = -1.0f;
	bounds = brush->bounds[0];
	pass = 0;

	if ( tw->sphere.use ) {
		for ( ;; ) {
			for ( j = 0; j < 3; j++ ) {
				d1 = ( tw->start[j] - bounds[j] ) * sign - tw->sphereExtents[j];
				d2 = ( ( rfloat )tw->end[j] - bounds[j] ) * sign - tw->sphereExtents[j];

				if ( d1 > 0.0f ) {
					f = FCAST( d1 - d2 );
					if ( d2 > 0.0f ) {
						return 0;
					}
					if ( enterFrac * f < d1 ) {
						enterFrac = FCAST( ( rfloat )d1 / f );
						if ( CM_SIGHT_ENTER_FRAC >= leaveFrac ) {
							return 0;
						}
					}
				} else if ( d2 > 0.0f ) {
					if ( leaveFrac * ( d1 - d2 ) < d1 ) {
						leaveFrac = FCAST( d1 / ( d1 - d2 ) );
						if ( enterFrac >= leaveFrac ) {
							return 0;
						}
					}
				}
			}
			if ( pass ) {
				break;
			}
			sign = 1.0f;
			bounds = brush->bounds[1];
			pass = 1;
		}

		side = brush->sides;
		for ( i = brush->numSides; i != 0; i--, side++ ) {
			plane = side->plane;

			dist = ( rfloat )plane->dist + tw->sphere.radius;
			t = CM_BRUSH_DOT( plane->normal, tw->sphere.offset, 0, 1, 2 );
			if ( t > 0.0f ) {
				CM_BRUSH_SUBTRACT( tw->start, tw->sphere.offset, startp );
				VectorSubtract( tw->end, tw->sphere.offset, endp );
			} else {
				CM_BRUSH_ADD( tw->start, tw->sphere.offset, startp );
				VectorAdd( tw->end, tw->sphere.offset, endp );
			}

			d1 = FCAST( CM_BRUSH_DOT( startp, plane->normal, 0, 2, 1 ) - dist );
			d2 = CM_BRUSH_DOT( endp, plane->normal, 0, 2, 1 ) - dist;

			if ( d1 > 0.0f ) {
				f = FCAST( d1 - d2 );
				if ( d2 > 0.0f ) {
					return 0;
				}
				if ( enterFrac * f < d1 ) {
					enterFrac = FCAST( ( rfloat )d1 / f );
					if ( CM_SIGHT_ENTER_FRAC >= leaveFrac ) {
						return 0;
					}
				}
			} else if ( d2 > 0.0f ) {
				if ( leaveFrac * ( d1 - d2 ) < d1 ) {
					leaveFrac = FCAST( d1 / ( d1 - d2 ) );
					if ( enterFrac >= leaveFrac ) {
						return 0;
					}
				}
			}
		}
	} else {
		for ( ;; ) {
			for ( j = 0; j < 3; j++ ) {
				d1 = ( tw->start[j] - bounds[j] ) * sign - tw->maxs[j];
				d2 = ( ( rfloat )tw->end[j] - bounds[j] ) * sign - tw->maxs[j];

				if ( d1 > 0.0f ) {
					f = FCAST( d1 - d2 );
					if ( d2 > 0.0f ) {
						return 0;
					}
					if ( enterFrac * f < d1 ) {
						enterFrac = FCAST( ( rfloat )d1 / f );
						if ( CM_SIGHT_ENTER_FRAC >= leaveFrac ) {
							return 0;
						}
					}
				} else if ( d2 > 0.0f ) {
					if ( leaveFrac * ( d1 - d2 ) < d1 ) {
						leaveFrac = FCAST( d1 / ( d1 - d2 ) );
						if ( enterFrac >= leaveFrac ) {
							return 0;
						}
					}
				}
			}
			if ( pass ) {
				break;
			}
			sign = 1.0f;
			bounds = brush->bounds[1];
			pass = 1;
		}

		side = brush->sides;
		for ( i = brush->numSides; i != 0; i--, side++ ) {
			plane = side->plane;

			dist = plane->dist - CM_BRUSH_DOT( tw->offsets[plane->signbits], plane->normal, 2, 1, 0 );
			d1 = FCAST( CM_BRUSH_DOT( tw->start, plane->normal, 1, 0, 2 ) - dist );
			d2 = CM_BRUSH_DOT( tw->end, plane->normal, 0, 1, 2 ) - dist;

			if ( d1 > 0.0f ) {
				f = FCAST( d1 - d2 );
				if ( d2 > 0.0f ) {
					return 0;
				}
				if ( enterFrac * f < d1 ) {
					enterFrac = FCAST( ( rfloat )d1 / f );
					if ( CM_SIGHT_ENTER_FRAC >= leaveFrac ) {
						return 0;
					}
				}
			} else if ( d2 > 0.0f ) {
				if ( leaveFrac * ( d1 - d2 ) < d1 ) {
					leaveFrac = FCAST( d1 / ( d1 - d2 ) );
					if ( enterFrac >= leaveFrac ) {
						return 0;
					}
				}
			}
		}
	}

	return ( int )( brush - cm_brushes ) + 1;
}

int CM_SightTraceThroughLeaf( const traceWork_t *tw, const cLeaf_t *leaf ) {
	int i, hit;
	int brushnum, patchnum;
	cbrush_t *b;
	cPatch_t *patch;

	for ( i = 0; i < ( int )leaf->numLeafBrushes; i++ ) {
		brushnum = cm_leafbrushes[leaf->firstLeafBrush + i];
		b = &cm_brushes[brushnum];

		if ( b->checkcount == cm_checkcount ) {
			continue;
		}
		b->checkcount = cm_checkcount;

		if ( !( b->contents & tw->contents ) ) {
			continue;
		}

		hit = CM_SightTraceThroughBrush( tw, b );
		if ( hit ) {
			return hit;
		}
	}

	if ( !cm_noCurves->integer ) {
		for ( i = 0; i < ( int )leaf->numLeafSurfaces; i++ ) {
			patch = &cm_patches[cm_leafsurfaces[leaf->firstLeafSurface + i]];

			if ( patch->checkcount == cm_checkcount ) {
				continue;
			}
			patch->checkcount = cm_checkcount;

			if ( !( patch->contents & tw->contents ) ) {
				continue;
			}

			if ( !CM_SightTraceThroughPatch( tw, patch ) ) {
				return cm_numBrushes + 1 + ( int )( patch - cm_patches );
			}
		}
	}

	return 0;
}

qboolean CM_SightTraceSphereThroughSphere( const traceWork_t *tw,
												  const vec3_t start,
												  const vec3_t end,
												  const vec3_t sphereOrigin,
												  float sphereRadius ) {
	vec3_t delta, normal;
	float radiusSquared, startDist;
	float deltaDot, deltaLenSq, disc, dist, epsNum;
#ifdef COD1_X87_LOCALS
	float frac;
#endif

	( void )end;

	VectorSubtract( start, sphereOrigin, delta );

	radiusSquared = ( sphereRadius + tw->sphere.radius ) *
					( sphereRadius + tw->sphere.radius );
	startDist = DotProduct( delta, delta ) - radiusSquared;

	if ( startDist <= 0.0f ) {
		return qfalse;
	}

	deltaDot = DotProduct( tw->delta, delta );
	if ( deltaDot >= 0.0f ) {
		return qtrue;
	}

	deltaLenSq = tw->deltaLengthSquared;
	disc = deltaDot * deltaDot - deltaLenSq * startDist;
	if ( disc < 0.0f ) {
		return qtrue;
	}

#ifdef COD1_X87_LOCALS
	/* GCC rounds the quotient to a float and adds the epsilon term after it */
	dist = VectorNormalize2( delta, normal );
	frac = ( -deltaDot - sqrt( disc ) ) / deltaLenSq;
	if ( frac + deltaDot * SURFACE_CLIP_EPSILON / dist < tw->trace.fraction ) {
		return qfalse;
	}
#elif defined( COD1_X87_LOCALS )
	epsNum = deltaDot * SURFACE_CLIP_EPSILON;
	dist = VectorNormalize2( delta, normal );

	deltaDot = FCAST( ( -deltaDot - sqrt( disc ) ) / deltaLenSq );
	if ( deltaDot + epsNum / dist < tw->trace.fraction ) {
		return qfalse;
	}
#else
	epsNum = deltaDot * SURFACE_CLIP_EPSILON;
	dist = VectorNormalize2( delta, normal );

	if ( ( -deltaDot - sqrt( ( double )disc ) ) / deltaLenSq +
		 ( double )epsNum / dist < tw->trace.fraction ) {
		return qfalse;
	}
#endif
	return qtrue;
}

static qboolean CM_SightTraceCylinderThroughCylinder( const traceWork_t *tw,
													  const vec3_t origin,
													  float halfheightIn,
													  float radiusIn ) {
	vec3_t delta, normal;
	float radiusSquared, startDist;
	float halfheight, deltaDot, lengthSquared, disc;
	float dist, epsFrac, baseFrac, hitFrac, z;

	VectorSubtract( tw->start, origin, delta );

	radiusSquared = ( radiusIn + tw->sphere.radius ) *
					( radiusIn + tw->sphere.radius );
	startDist = ( delta[0] * delta[0] + delta[1] * delta[1] ) - radiusSquared;

	if ( startDist <= 0.0f ) {
		halfheight = tw->sphere.halfheight - tw->sphere.radius + halfheightIn;

		if ( delta[2] > halfheight || delta[2] < -halfheight ) {
			return qtrue;
		}
		return qfalse;
	}

	deltaDot = tw->delta[0] * delta[0] + tw->delta[1] * delta[1];
	if ( deltaDot >= 0.0f ) {
		return qtrue;
	}

	lengthSquared = tw->deltaLengthSquared;
	disc = deltaDot * deltaDot - lengthSquared * startDist;
	if ( disc < 0.0f ) {
		return qtrue;
	}

	delta[2] = 0.0f;
	dist = VectorNormalize2( delta, normal );
	epsFrac = ( deltaDot * SURFACE_CLIP_EPSILON ) / dist;
	baseFrac = ( -deltaDot - sqrt( disc ) ) / lengthSquared;
	hitFrac = baseFrac + epsFrac;

	if ( hitFrac < tw->trace.fraction ) {
		halfheight = tw->sphere.halfheight - tw->sphere.radius + halfheightIn;
		z = ( ( hitFrac - epsFrac ) * tw->delta[2] + tw->start[2] ) - origin[2];

		return z > halfheight || z < -halfheight;
	}

	return qtrue;
}

int CM_SightTraceCapsuleThroughCapsule( const traceWork_t *tw ) {
	vec3_t topOrigin, bottomOrigin, startTop, startBottom, endTop, endBottom;
	vec3_t center, symetricSize[2];
	float radius, halfwidth, halfheight, offs;
	int i;

	if ( tw->bounds[0][0] > cm_boxModel.maxs[0] + 1.0f ||
		 tw->bounds[0][1] > cm_boxModel.maxs[1] + 1.0f ||
		 tw->bounds[0][2] > cm_boxModel.maxs[2] + 1.0f ||
		 cm_boxModel.mins[0] - 1.0f > tw->bounds[1][0] ||
		 cm_boxModel.mins[1] - 1.0f > tw->bounds[1][1] ||
		 cm_boxModel.mins[2] - 1.0f > tw->bounds[1][2] ) {
		return 0;
	}

	VectorAdd( tw->start, tw->sphere.offset, startTop );
	VectorSubtract( tw->start, tw->sphere.offset, startBottom );
	VectorAdd( tw->end, tw->sphere.offset, endTop );
	VectorSubtract( tw->end, tw->sphere.offset, endBottom );

	for ( i = 0; i < 3; i++ ) {
		center[i] = ( cm_boxModel.mins[i] + cm_boxModel.maxs[i] ) * 0.5f;
		symetricSize[0][i] = cm_boxModel.mins[i] - center[i];
		symetricSize[1][i] = cm_boxModel.maxs[i] - center[i];
	}

	halfwidth = symetricSize[1][0];
	halfheight = symetricSize[1][2];
	radius = halfwidth > halfheight ? halfheight : halfwidth;
	offs = halfheight - radius;

	topOrigin[0] = center[0];
	topOrigin[1] = center[1];
	topOrigin[2] = center[2] + offs;

	bottomOrigin[0] = center[0];
	bottomOrigin[1] = center[1];
	bottomOrigin[2] = center[2] - offs;

	if ( startBottom[2] > topOrigin[2] ) {
		if ( !CM_SightTraceSphereThroughSphere( tw, startBottom, endBottom,
												topOrigin, radius ) ) {
			return -1;
		}
		if ( tw->delta[2] >= 0.0f ) {
			return 0;
		}
	} else if ( startTop[2] < bottomOrigin[2] ) {
		if ( !CM_SightTraceSphereThroughSphere( tw, startTop, endTop,
												bottomOrigin, radius ) ) {
			return -1;
		}
		if ( tw->delta[2] <= 0.0f ) {
			return 0;
		}
	}

	if ( !CM_SightTraceCylinderThroughCylinder( tw, center, offs,
												radius ) ) {
		return -1;
	}

	if ( endBottom[2] > topOrigin[2] ) {
		if ( startBottom[2] <= topOrigin[2] &&
			 !CM_SightTraceSphereThroughSphere( tw, startBottom, endBottom,
												topOrigin, radius ) ) {
			return -1;
		}
	} else if ( endTop[2] < bottomOrigin[2] &&
				startTop[2] >= bottomOrigin[2] &&
				!CM_SightTraceSphereThroughSphere( tw, startTop, endTop,
												   bottomOrigin, radius ) ) {
		return -1;
	}

	return 0;
}

int CM_SightTraceBoundingBoxThroughCapsule( traceWork_t *tw ) {
	vec3_t offset, size[2];
	int i;

	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( cm_boxModel.mins[i] + cm_boxModel.maxs[i] ) * 0.5f;
		size[0][i] = cm_boxModel.mins[i] - offset[i];
		size[1][i] = cm_boxModel.maxs[i] - offset[i];
		tw->start[i] -= offset[i];
		tw->end[i] -= offset[i];
	}

	tw->sphere.use = qtrue;
	tw->sphere.radius = ( size[1][0] > size[1][2] ) ? size[1][2] : size[1][0];
	tw->sphere.halfheight = size[1][2];
	VectorSet( tw->sphere.offset, 0, 0, size[1][2] - tw->sphere.radius );
	tw->sphereExtents[0] = tw->sphere.radius;
	tw->sphereExtents[1] = tw->sphere.radius;
	tw->sphereExtents[2] = tw->sphere.halfheight;

	CM_TempBoxModel( tw->mins, tw->maxs, box_brush->contents, qfalse );
	return CM_SightTraceThroughBrush( tw, box_brush );
}

int CM_SightTraceThroughTree( const traceWork_t *tw, int num, float p1f,
							  float p2f, const vec3_t p1, const vec3_t p2 ) {
	const cNode_t *node;
	const cplane_t *plane;
	float t1, t2, offset;
	float idist, frac, frac2, midf;
	vec3_t mid;
	int side, hit;

	if ( num < 0 ) {
		return CM_SightTraceThroughLeaf( tw, &cm_leafs[-1 - num] );
	}

	node = cm_nodes + num;
	plane = node->plane;

	if ( plane->type < 3 ) {
		t1 = p1[plane->type] - plane->dist;
		t2 = p2[plane->type] - plane->dist;
		offset = tw->maxs[plane->type];
	} else {
		t1 = DotProduct( plane->normal, p1 ) - plane->dist;
		t2 = ( node->plane->normal[0] * p2[0] + plane->normal[1] * p2[1]
			   + plane->normal[2] * p2[2] ) - plane->dist;
		offset = tw->isPoint ? 0.0f : 2048.0f;
	}

	if ( t1 >= offset + 1.0f && t2 >= offset + 1.0f ) {
		return CM_SightTraceThroughTree( tw, node->children[0], p1f, p2f,
										 p1, p2 );
	}
	if ( t1 < -offset - 1.0f && t2 < -offset - 1.0f ) {
		return CM_SightTraceThroughTree( tw, node->children[1], p1f, p2f,
										 p1, p2 );
	}

	if ( t1 < t2 ) {
		idist = 1.0f / ( t1 - t2 );
		side = 1;
		frac = ( t1 + offset + SURFACE_CLIP_EPSILON ) * idist;
		frac2 = ( t1 - offset + SURFACE_CLIP_EPSILON ) * idist;
	} else if ( t1 > t2 ) {
		idist = 1.0f / ( t1 - t2 );
		side = 0;
		frac = ( t1 - offset - SURFACE_CLIP_EPSILON ) * idist;
		frac2 = ( t1 + offset + SURFACE_CLIP_EPSILON ) * idist;
	} else {
		side = 0;
		frac2 = 1.0f;
		frac = 0.0f;
	}

	if ( frac2 < 0.0f ) {
		frac2 = 0.0f;
	}
	if ( frac2 > 1.0f ) {
		frac2 = 1.0f;
	}

	midf = p1f + ( p2f - p1f ) * frac2;
	mid[0] = p1[0] + frac2 * ( p2[0] - p1[0] );
	mid[1] = p1[1] + frac2 * ( p2[1] - p1[1] );
	mid[2] = p1[2] + frac2 * ( p2[2] - p1[2] );

	hit = CM_SightTraceThroughTree( tw, node->children[side], p1f, midf, p1, mid );
	if ( hit ) {
		return hit;
	}

	if ( frac < 0.0f ) {
		frac = 0.0f;
	}
	if ( frac > 1.0f ) {
		frac = 1.0f;
	}

	midf = p1f + ( p2f - p1f ) * frac;
	mid[0] = p1[0] + frac * ( p2[0] - p1[0] );
	mid[1] = p1[1] + frac * ( p2[1] - p1[1] );
	mid[2] = p1[2] + frac * ( p2[2] - p1[2] );

	return CM_SightTraceThroughTree( tw, node->children[side ^ 1], midf, p2f, mid, p2 );
}

int CM_SightTrace( int oldHitNum, const vec3_t start, const vec3_t end,
				   const vec3_t mins, const vec3_t maxs, clipHandle_t model,
				   const vec3_t origin, int brushmask, qboolean capsule,
				   const cmSphereRecord_t *sphere ) {
	cmodel_t *cmod;
	traceWork_t tw;
	vec3_t offset;
	int i, hit;

	( void )origin;

	cmod = CM_ClipHandleToModel( model );

	cm_checkcount++;
	Com_Memset( &tw, 0, sizeof( tw ) );
	tw.trace.fraction = 1.0f;

	if ( !mins ) {
		mins = vec3_origin;
	}
	if ( !maxs ) {
		maxs = vec3_origin;
	}

	tw.contents = brushmask;

	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( mins[i] + maxs[i] ) * 0.5f;
		tw.mins[i] = mins[i] - offset[i];
		tw.maxs[i] = maxs[i] - offset[i];
		tw.start[i] = start[i] + offset[i];
		tw.end[i] = end[i] + offset[i];
		tw.delta[i] = tw.end[i] - tw.start[i];
	}
	tw.deltaLengthSquared = DotProduct( tw.delta, tw.delta );

	if ( sphere ) {
		*( cmSphereRecord_t * )&tw.sphere = *sphere;
	} else {
		tw.sphere.use = capsule;
		tw.sphere.radius = tw.maxs[0] > tw.maxs[2] ? tw.maxs[2] : tw.maxs[0];
		tw.sphere.halfheight = tw.maxs[2];
		tw.sphere.offset[0] = 0.0f;
		tw.sphere.offset[1] = 0.0f;
		tw.sphere.offset[2] = tw.maxs[2] - tw.sphere.radius;
	}

	tw.maxsSum = tw.maxs[0] + tw.maxs[1] + tw.maxs[2];

	tw.offsets[0][0] = tw.mins[0];  tw.offsets[0][1] = tw.mins[1];  tw.offsets[0][2] = tw.mins[2];
	tw.offsets[1][0] = tw.maxs[0];  tw.offsets[1][1] = tw.mins[1];  tw.offsets[1][2] = tw.mins[2];
	tw.offsets[2][0] = tw.mins[0];  tw.offsets[2][1] = tw.maxs[1];  tw.offsets[2][2] = tw.mins[2];
	tw.offsets[3][0] = tw.maxs[0];  tw.offsets[3][1] = tw.maxs[1];  tw.offsets[3][2] = tw.mins[2];
	tw.offsets[4][0] = tw.mins[0];  tw.offsets[4][1] = tw.mins[1];  tw.offsets[4][2] = tw.maxs[2];
	tw.offsets[5][0] = tw.maxs[0];  tw.offsets[5][1] = tw.mins[1];  tw.offsets[5][2] = tw.maxs[2];
	tw.offsets[6][0] = tw.mins[0];  tw.offsets[6][1] = tw.maxs[1];  tw.offsets[6][2] = tw.maxs[2];
	tw.offsets[7][0] = tw.maxs[0];  tw.offsets[7][1] = tw.maxs[1];  tw.offsets[7][2] = tw.maxs[2];

	if ( tw.sphere.use ) {
		for ( i = 0; i < 3; i++ ) {
			if ( tw.start[i] < tw.end[i] ) {
				tw.bounds[0][i] = tw.start[i] -
								  ( float )fabs( tw.sphere.offset[i] ) -
								  tw.sphere.radius;
				tw.bounds[1][i] = tw.end[i] +
								  ( float )fabs( tw.sphere.offset[i] ) +
								  tw.sphere.radius;
			} else {
				tw.bounds[0][i] = tw.end[i] -
								  ( float )fabs( tw.sphere.offset[i] ) -
								  tw.sphere.radius;
				tw.bounds[1][i] = tw.start[i] +
								  ( float )fabs( tw.sphere.offset[i] ) +
								  tw.sphere.radius;
			}
		}
	} else {
		for ( i = 0; i < 3; i++ ) {
			if ( tw.start[i] < tw.end[i] ) {
				tw.bounds[0][i] = tw.start[i] + tw.mins[i];
				tw.bounds[1][i] = tw.end[i] + tw.maxs[i];
			} else {
				tw.bounds[0][i] = tw.end[i] + tw.mins[i];
				tw.bounds[1][i] = tw.start[i] + tw.maxs[i];
			}
		}
	}

	tw.isPoint = ( tw.maxs[0] + tw.maxs[1] + tw.maxs[2] == 0.0f );

	if ( tw.sphere.use ) {
		for ( i = 0; i < 3; i++ ) {
			tw.sphereExtents[i] = tw.sphere.radius +
								  CM_Q_fabs( tw.sphere.offset[i] );
		}
	}

	if ( model ) {
		if ( model == CM_TEMP_CAPSULE_HANDLE ) {
			if ( box_brush->contents & tw.contents ) {
				if ( tw.sphere.use ) {
					hit = CM_SightTraceCapsuleThroughCapsule( &tw );
				} else {
					hit = CM_SightTraceBoundingBoxThroughCapsule( &tw );
				}
			} else {
				hit = 0;
			}
		} else {
			hit = CM_SightTraceThroughLeaf( &tw, &cmod->leaf );
		}
		return hit;
	}

	hit = 0;

	if ( oldHitNum > 0 ) {
		oldHitNum--;

		if ( oldHitNum < cm_numBrushes ) {
			hit = CM_SightTraceThroughBrush( &tw, &cm_brushes[oldHitNum] );
		} else {
			oldHitNum -= cm_numBrushes;
			if ( oldHitNum < cm_numPatches ) {
				hit = CM_SightTraceThroughPatch( &tw, &cm_patches[oldHitNum] );
			}
		}
	}

	if ( !hit ) {
		hit = CM_SightTraceThroughTree( &tw, 0, 0.0f, 1.0f, tw.start, tw.end );
	}
	return hit;
}

int CM_BoxSightTrace( int oldHitNum, const vec3_t start, const vec3_t end,
					  const vec3_t mins, const vec3_t maxs, clipHandle_t model,
					  int brushmask, qboolean capsule ) {
	return CM_SightTrace( oldHitNum, start, end, mins, maxs, model,
						  vec3_origin, brushmask, capsule, NULL );
}

int CM_TransformedBoxSightTrace( int oldHitNum, const vec3_t start,
								 const vec3_t end, const vec3_t mins,
								 const vec3_t maxs, clipHandle_t model,
								 int brushmask, const vec3_t origin,
								 const vec3_t angles, qboolean capsule ) {
	vec3_t start_l, end_l;
	qboolean rotated;
	vec3_t offset;
	vec3_t symetricSize[2];
	vec3_t matrix[3];
	int i;
	float halfwidth;
	float halfheight;
	float t;
	cmSphereRecord_t sphere;

	if ( !mins ) {
		mins = vec3_origin;
	}
	if ( !maxs ) {
		maxs = vec3_origin;
	}

	for ( i = 0; i < 3; i++ ) {
		offset[i] = ( mins[i] + maxs[i] ) * 0.5f;
		symetricSize[0][i] = mins[i] - offset[i];
		symetricSize[1][i] = maxs[i] - offset[i];
		start_l[i] = start[i] + offset[i];
		end_l[i] = end[i] + offset[i];
	}

	VectorSubtract( start_l, origin, start_l );
	VectorSubtract( end_l, origin, end_l );

	if ( model != CM_TEMP_BOX_HANDLE &&
		 ( angles[0] || angles[1] || angles[2] ) ) {
		rotated = qtrue;
	} else {
		rotated = qfalse;
	}

	halfwidth = symetricSize[1][0];
	halfheight = symetricSize[1][2];

	sphere.sphere.use = capsule;
	sphere.sphere.radius = ( halfwidth > halfheight ) ? halfheight : halfwidth;
	sphere.sphere.halfheight = halfheight;
	t = halfheight - sphere.sphere.radius;

	if ( rotated ) {
		CreateRotationMatrix( angles, matrix );
		RotatePoint( start_l, matrix );
		RotatePoint( end_l, matrix );
		sphere.sphere.offset[0] = matrix[0][2] * t;
		sphere.sphere.offset[1] = -matrix[1][2] * t;
		sphere.sphere.offset[2] = matrix[2][2] * t;
	} else {
		VectorSet( sphere.sphere.offset, 0, 0, t );
	}

	return CM_SightTrace( oldHitNum, start_l, end_l, symetricSize[0],
						  symetricSize[1], model, origin, brushmask, capsule,
						  &sphere );
}
