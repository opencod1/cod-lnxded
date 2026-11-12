#include "../qcommon/cm_local.h"

void ClearBounds( vec3_t mins, vec3_t maxs );
void AddPointToBounds( const vec3_t v, vec3_t mins, vec3_t maxs );

int cm_boxOnTerrainWarned = 0;

extern void *Hunk_AllocAlignInternal( int size, int align );
extern void PerpendicularVector( vec3_t dst, const vec3_t src );
vec_t DistanceSquared( const vec3_t p1, const vec3_t p2 );
qboolean PlaneFromPoints( vec4_t plane, const vec3_t a, const vec3_t b,
						  const vec3_t c );

typedef struct terrainPlane_t
{
	vec3_t normal;
	float dist;
} terrainPlane_t;

typedef struct terrainVertexSphere_t
{
	int checkcount;
	vec3_t origin;
} terrainVertexSphere_t;

typedef struct terrainEdgeCylinder_t
{
	int checkcount;
	vec3_t origin;
	vec3_t radialAxes[2];
	vec3_t axis;
	float length;
} terrainEdgeCylinder_t;

typedef struct terrainFacet_t
{
	terrainPlane_t surfacePlane;
	terrainPlane_t edgePlanes[2];
	terrainVertexSphere_t   *vertexSpheres[3];
	terrainEdgeCylinder_t   *edgeCylinders[3];
} terrainFacet_t;

typedef struct terrainCollide_t
{
	unsigned short facetCount;
	byte capsuleOffsetSign;
	byte pad_0x03;
} terrainCollide_t;

#define CM_TC( p )          ( ( const terrainCollide_t * ) (const void *) (p) )
#define CM_TC_FACETS( p )   ( ( const terrainFacet_t * ) (const void *) \
							  ( ( const char * ) (p) + 4 ) )
#define CM_TC_FACETS_W( p ) ( ( terrainFacet_t * ) (void *) \
							  ( ( char * ) (p) + 4 ) )

#define TERRAIN_CLIP_EPSILON    0.125f
#define TERRAIN_BARY_MIN        ( -0.001f )
#define TERRAIN_BARY_MAX        1.001f
#define TERRAIN_HIT_EPSILON     0.00001f

#define CM_CHECKCOUNT           cm_checkcount

static int __cdecl FindEdge( short ( *edges )[2], int numEdges, short p1, short p2 )
{
	int i;

	for ( i = 0; i < numEdges; i++ ) {
		if ( edges[i][0] == p2 && edges[i][1] == p1 ) {
			return i;
		}
		if ( edges[i][0] == p1 && edges[i][1] == p2 ) {
			return i;
		}
	}
	return -1;
}

/*
 * Two big _WORD scratch arrays live on the stack.  vertMap[] first stores, per
 * edge, the third (opposite) vertex of the triangle that created that edge;
 * after the memset it is reused as a vertex -> sphere-index map.  edgeVerts[]
 * holds the two endpoint vertices of each edge.
 */
void *__cdecl CM_GenerateTerrainCollide( int numIndexes, const short *indexes,
										 int numVerts, const vec3_t *points,
										 vec3_t *bounds )
{
	short edgeVerts[0x10000][2];    /* the two endpoint vertices of each edge */
	short vertMap[0x10000];         /* per-edge opposite vertex */
	short sphereIndex[0x10000];
	terrainCollide_t *tc;
	terrainFacet_t *facets;
	terrainVertexSphere_t *vertSpheres;
	terrainEdgeCylinder_t *edgeCylinders;
	int numFacets;
	int numEdges;
	int numSpheres;
	int i, f, k, j;
	/* edge holds every FindEdge result: the pass-1 lookup and the three
	 * pass-2 edge-cylinder lookups. */
	int edge;
	byte hasUpFacing;
	byte hasDownFacing;

	numFacets = numIndexes / 3;
	if ( numIndexes % 3 ) {
		Com_Error( ERR_DROP, "\x15" "CM_GenerateTerrainCollide: numIndexes % 3 != 0, corrupt bsp?" );
	}
	if ( (unsigned int) numVerts >= 0x10000 ) {
		Com_Error( ERR_DROP, "\x15" "CM_GenerateTerrainCollide: too many vertices" );
	}

	/* ---- Pass 1: build the unique edge list, dropping every interior edge
	 * whose two triangles are near-coplanar (no cylinder on a flat seam). ---- */
	numEdges = 0;
	for ( f = 0; f < numIndexes; f += 3 ) {
		for ( k = 0; k < 3; k++ ) {
			short p1;
			short p2;
			short opp;
			p1 = indexes[f + k];
			p2 = indexes[f + ( k + 1 ) % 3];
			opp = indexes[f + ( k + 2 ) % 3];

			if ( p1 == p2 ) {
				Com_Error( ERR_DROP, "\x15" "CM_GenerateTerrainCollide: degenerate triangle, corrupt bsp?" );
			}

			edge = FindEdge( ( short ( * )[2] ) edgeVerts, numEdges, p2, p1 );
			if ( edge < 0 ) {
				if ( (unsigned int)numEdges >= 0x10000 ) {
					Com_Error( ERR_DROP, "\x15" "CM_GenerateTerrainCollide: too many edges" );
				}
				edgeVerts[numEdges][0] = p1;
				edgeVerts[numEdges][1] = p2;
				vertMap[numEdges] = opp;
				numEdges++;
			} else {
				vec3_t dP1, dP2, dOther, n;
				float side, lenSq[2], maxLenSq;

				VectorSubtract( points[p1], points[opp], dP1 );
				VectorSubtract( points[p2], points[opp], dP2 );
				VectorSubtract( points[vertMap[edge]], points[opp], dOther );
				CrossProduct( dP2, dP1, n );

				side = ( n[1] * dOther[1] + n[2] * dOther[2] ) + n[0] * dOther[0];
				if ( side > 0.0f ) {
					lenSq[0] = DistanceSquared( points[p1], points[vertMap[edge]] );
					lenSq[1] = DistanceSquared( points[p2], points[vertMap[edge]] );
					maxLenSq = ( lenSq[0] > lenSq[1] ) ? lenSq[0] : lenSq[1];

					if ( maxLenSq * 0.0000000064000001f
						 > ( n[2] * n[2] + n[1] * n[1] ) + n[0] * n[0] ) {
						/* swap-remove the interior edge */
						numEdges--;
						edgeVerts[edge][0] = edgeVerts[numEdges][0];
						edgeVerts[edge][1] = edgeVerts[numEdges][1];
						vertMap[edge] = vertMap[numEdges];
					}
				}
			}
		}
	}

	/* ---- vertMap now becomes a vertex -> sphere-index map: every vertex that
	 * survives as an edge endpoint is assigned one sphere. ---- */
	memset( sphereIndex, 0xFF, sizeof( sphereIndex ) );
	numSpheres = 0;
	for ( i = 0; i < numEdges; i++ ) {
		short *sp;

		sp = &sphereIndex[edgeVerts[i][0]];
		if ( *sp < 0 ) {
			*sp = numSpheres++;
		}
		sp = &sphereIndex[edgeVerts[i][1]];
		if ( *sp < 0 ) {
			*sp = numSpheres++;
		}
	}

	/* ---- Allocate the collide and its two side arrays. ---- */
	tc = Hunk_AllocInternal( 72 * numFacets + 4 );
	vertSpheres = Hunk_AllocInternal( 16 * numSpheres );
	edgeCylinders = Hunk_AllocInternal( 56 * numEdges );

	hasDownFacing = 0;
	hasUpFacing = 0;
	tc->facetCount = ( unsigned short ) numFacets;
	facets = CM_TC_FACETS_W( tc );

	for ( f = 0; f < tc->facetCount; f++ ) {
		const short *tri = &indexes[3 * f];
		terrainFacet_t *facet;
		short i0;
		short i1;
		short i2;
		const float *b;
		const float *a;
		const float *c;
		vec3_t edge1, edge2;
		float len1, len2, cosAngle, scale, negCos, inv1, inv2;
		i0 = tri[0];
		i1 = tri[1];
		i2 = tri[2];
		c = points[i2];
		b = points[i1];
		a = points[i0];
		facet = &facets[f];

		/* Surface plane -- ( a, b, c ) MUST be ( i0, i1, i2 ) in this order. */
		PlaneFromPoints( ( float * ) &facet->surfacePlane, a, b, c );
		if ( facet->surfacePlane.normal[2] < -0.001f ) {
			hasDownFacing = 1;
		} else if ( facet->surfacePlane.normal[2] > 0.001f ) {
			hasUpFacing = 1;
		}

		/* Two edge planes for the barycentric inside test.  edge1 = b - a and
		 * edge2 = c - a, each normalised, then de-skewed by the cosine of the
		 * angle between them. */
		VectorSubtract( b, a, edge1 );
		len1 = VectorNormalize( edge1 );
		VectorSubtract( c, a, edge2 );
		len2 = VectorNormalize( edge2 );
		cosAngle = ( edge2[2] * edge1[2] + edge2[1] * edge1[1] )
				   + edge2[0] * edge1[0];
		scale = 1.0f / ( 1.0f - cosAngle * cosAngle );
		VectorScale( edge1, scale, edge1 );
		VectorScale( edge2, scale, edge2 );
		negCos = -cosAngle;

		inv1 = 1.0f / len1;
		facet->edgePlanes[0].normal[0] = ( negCos * edge2[0] + edge1[0] ) * inv1;
		facet->edgePlanes[0].normal[1] = ( negCos * edge2[1] + edge1[1] ) * inv1;
		facet->edgePlanes[0].normal[2] = ( negCos * edge2[2] + edge1[2] ) * inv1;
		facet->edgePlanes[0].dist =
			( ( facet->edgePlanes[0].normal[1] * a[1]
			    + facet->edgePlanes[0].normal[2] * a[2] )
			  + facet->edgePlanes[0].normal[0] * a[0] );

		inv2 = 1.0f / len2;
		facet->edgePlanes[1].normal[0] = ( negCos * edge1[0] + edge2[0] ) * inv2;
		facet->edgePlanes[1].normal[1] = ( negCos * edge1[1] + edge2[1] ) * inv2;
		facet->edgePlanes[1].normal[2] = ( negCos * edge1[2] + edge2[2] ) * inv2;
		facet->edgePlanes[1].dist =
			( facet->edgePlanes[1].normal[1] * a[1]
			  + facet->edgePlanes[1].normal[2] * a[2] )
			+ facet->edgePlanes[1].normal[0] * a[0];

		/* Vertex spheres for i0, i1, i2. */
		facet->vertexSpheres[0] = ( sphereIndex[i0] >= 0 ) ? &vertSpheres[sphereIndex[i0]] : NULL;
		facet->vertexSpheres[1] = ( sphereIndex[i1] >= 0 ) ? &vertSpheres[sphereIndex[i1]] : NULL;
		facet->vertexSpheres[2] = ( sphereIndex[i2] >= 0 ) ? &vertSpheres[sphereIndex[i2]] : NULL;

		edge = FindEdge( ( short ( * )[2] ) edgeVerts, numEdges, i1, i2 );
		facet->edgeCylinders[0] = ( edge >= 0 ) ? &edgeCylinders[edge] : NULL;
		edge = FindEdge( ( short ( * )[2] ) edgeVerts, numEdges, i2, i0 );
		facet->edgeCylinders[1] = ( edge >= 0 ) ? &edgeCylinders[edge] : NULL;
		edge = FindEdge( ( short ( * )[2] ) edgeVerts, numEdges, i0, i1 );
		facet->edgeCylinders[2] = ( edge >= 0 ) ? &edgeCylinders[edge] : NULL;
	}

	tc->capsuleOffsetSign = ( hasDownFacing && !hasUpFacing ) ? 1 : 0;

	/* ---- Fold every vertex into the patch bounds and seed its sphere. ---- */
	ClearBounds( bounds[0], bounds[1] );
	for ( j = 0; j < numVerts; j++ ) {
		const float *p = points[j];
		short s;

		AddPointToBounds( p, bounds[0], bounds[1] );

		s = ( short ) sphereIndex[j];
		if ( s >= 0 ) {
			vertSpheres[s].checkcount = 0;
			VectorCopy( p, vertSpheres[s].origin );
		}
	}

	/* ---- Build each surviving edge's cylinder. ---- */
	for ( f = 0; f < numEdges; f++ ) {
		terrainEdgeCylinder_t *cyl = &edgeCylinders[f];
		int ea = edgeVerts[f][0];
		int eb = edgeVerts[f][1];

		cyl->checkcount = 0;
		VectorCopy( points[ea], cyl->origin );
		VectorSubtract( points[eb], points[ea], cyl->axis );
		cyl->length = VectorNormalize( cyl->axis );
		PerpendicularVector( cyl->radialAxes[0], cyl->axis );
		CrossProduct( cyl->axis, cyl->radialAxes[0], cyl->radialAxes[1] );
	}

	return tc;
}

void __cdecl CM_TracePointThroughTerrainCollide(traceWork_t *tw, void *tcVoid)
{
	const terrainCollide_t *tc = CM_TC( tcVoid );
	const terrainFacet_t *facet;
	int i;
	float d1, d2, frac, e0;
	rfloat d1u, d2u, fracU, hitFrac, e0u, e1;
	rfloat hitZ;
	vec3_t hit;

	for ( i = 0; i < tc->facetCount; i++ ) {
		facet = &CM_TC_FACETS( tc )[i];

		d2u = ( rfloat ) tw->end[2] * facet->surfacePlane.normal[2]
			  + ( ( rfloat ) tw->end[1] * facet->surfacePlane.normal[1]
				  + ( rfloat ) tw->end[0] * facet->surfacePlane.normal[0] )
			  - facet->surfacePlane.dist;
		d2 = d2u;
		if ( d2u >= 0.0f ) {
			continue;
		}

		d1u = ( ( rfloat ) tw->start[2] * facet->surfacePlane.normal[2]
				+ ( rfloat ) tw->start[1] * facet->surfacePlane.normal[1] )
			  + ( rfloat ) tw->start[0] * facet->surfacePlane.normal[0]
			  - facet->surfacePlane.dist;
		d1 = d1u;
		if ( d1u <= 0.0f ) {
			continue;
		}

		fracU = ( ( rfloat ) d1 - TERRAIN_CLIP_EPSILON ) / ( ( rfloat ) d1 - d2 );
		frac = fracU;
		if ( fracU >= tw->trace.fraction ) {
			continue;
		}

		hitFrac = ( rfloat ) d1 / ( ( rfloat ) d1 - d2 );
		hit[0] = tw->start[0] + ( rfloat ) tw->delta[0] * hitFrac;
		hit[1] = tw->start[1] + ( rfloat ) tw->delta[1] * hitFrac;
		hitZ = tw->start[2] + ( rfloat ) tw->delta[2] * hitFrac;
		hit[2] = hitZ;
		e0u = ( hitZ * facet->edgePlanes[0].normal[2]
				+ ( rfloat ) hit[1] * facet->edgePlanes[0].normal[1] )
			  + ( rfloat ) hit[0] * facet->edgePlanes[0].normal[0]
			  - facet->edgePlanes[0].dist;
		/* The low-bound test reads the unrounded e0, the high-bound test
		 * the stored float. */
		e0 = e0u;
		if ( e0u < TERRAIN_BARY_MIN ) {
			continue;
		}
		if ( e0 > TERRAIN_BARY_MAX ) {
			continue;
		}

		/* e1 = (z+y)+x with the stored float hit.z, never rounded. */
		e1 = ( ( rfloat ) hit[2] * facet->edgePlanes[1].normal[2]
			   + ( rfloat ) hit[1] * facet->edgePlanes[1].normal[1] )
			 + ( rfloat ) hit[0] * facet->edgePlanes[1].normal[0]
			 - facet->edgePlanes[1].dist;
		if ( e1 < TERRAIN_BARY_MIN ) {
			continue;
		}
		if ( e0 + e1 > TERRAIN_BARY_MAX ) {
			continue;
		}

		tw->trace.fraction = frac;
		VectorCopy( facet->surfacePlane.normal, tw->trace.normal );
	}
}

void __cdecl CM_TraceSphereThroughTerrainCollide( traceWork_t *tw,
												 const terrainCollide_t *tc )
{
#ifdef COD1_X87_LOCALS
	terrainEdgeCylinder_t *cyl;
	terrainVertexSphere_t *vert;
	int i, e;
	unsigned int outside;
	rfloat capOffset, t, off, e1, hitFrac, disc, frac, inv, axialAt, vlenSq;
	float capDelta, radius, negRadius, d1, d2, delta, invNz, baseE0, baseE1, e0;
	float radiusDelta, vdot;
	vec3_t hit, d, local, n;

	capOffset = tw->sphere.halfheight - tw->sphere.radius;
	if ( tc->capsuleOffsetSign ) {
		capDelta = capOffset * -2.0f;
		tw->start[2] += capOffset;
		tw->end[2] += capOffset;
	} else {
		capDelta = capOffset + capOffset;
		tw->start[2] -= capOffset;
		tw->end[2] -= capOffset;
	}

	radius = tw->sphere.radius + TERRAIN_CLIP_EPSILON;
	negRadius = -radius;

	for ( i = 0; i < tc->facetCount; i++ ) {
		d2 = ( tw->end[2] * CM_TC_FACETS( tc )[i].surfacePlane.normal[2]
			   + tw->end[1] * CM_TC_FACETS( tc )[i].surfacePlane.normal[1] )
			 + tw->end[0] * CM_TC_FACETS( tc )[i].surfacePlane.normal[0]
			 - CM_TC_FACETS( tc )[i].surfacePlane.dist;
		if ( d2 >= radius ) {
			continue;
		}
		d1 = ( CM_TC_FACETS( tc )[i].surfacePlane.normal[2] * tw->start[2]
			   + CM_TC_FACETS( tc )[i].surfacePlane.normal[1] * tw->start[1] )
			 + CM_TC_FACETS( tc )[i].surfacePlane.normal[0] * tw->start[0]
			 - CM_TC_FACETS( tc )[i].surfacePlane.dist;
		delta = d1 - d2;
		if ( delta <= 0.0f ) {
			continue;
		}

		if ( d1 <= negRadius ) {
			t = capDelta * CM_TC_FACETS( tc )[i].surfacePlane.normal[2] + d1;
			if ( t <= negRadius ) {
				continue;
			}
			invNz = 1.0f / CM_TC_FACETS( tc )[i].surfacePlane.normal[2];
			off = ( negRadius - d1 ) * invNz;
			baseE0 = DotProduct( tw->start, CM_TC_FACETS( tc )[i].edgePlanes[0].normal )
					 - CM_TC_FACETS( tc )[i].edgePlanes[0].dist;
			baseE1 = DotProduct( tw->start, CM_TC_FACETS( tc )[i].edgePlanes[1].normal )
					 - CM_TC_FACETS( tc )[i].edgePlanes[1].dist;
			e0 = off * CM_TC_FACETS( tc )[i].edgePlanes[0].normal[2] + baseE0;
			if ( e0 >= 0.0f ) {
				e1 = off * CM_TC_FACETS( tc )[i].edgePlanes[1].normal[2] + baseE1;
				if ( e1 >= 0.0f && e0 + e1 <= 1.0f ) {
					VectorCopy( CM_TC_FACETS( tc )[i].surfacePlane.normal, tw->trace.normal );
					tw->trace.fraction = 0.0f;
					tw->trace.startsolid = 1;
					return;
				}
			}
			if ( t < radius ) {
				off = capDelta;
			} else {
				off = ( radius - d1 ) * invNz;
			}
			e0 = off * CM_TC_FACETS( tc )[i].edgePlanes[0].normal[2] + baseE0;
			if ( e0 < 0.0f ) {
				continue;
			}
			e1 = off * CM_TC_FACETS( tc )[i].edgePlanes[1].normal[2] + baseE1;
			if ( e1 < 0.0f ) {
				continue;
			}
			if ( e0 + e1 > 1.0f ) {
				continue;
			}
			VectorCopy( CM_TC_FACETS( tc )[i].surfacePlane.normal, tw->trace.normal );
			tw->trace.fraction = 0.0f;
			tw->trace.startsolid = 1;
			return;
		}

		if ( d1 < radius ) {
			hitFrac = 0.0f;
			VectorCopy( tw->start, hit );
		} else {
			hitFrac = ( d1 - radius ) / delta;
			if ( hitFrac > tw->trace.fraction ) {
				continue;
			}
			VectorMA( tw->start, hitFrac, tw->delta, hit );
		}
		e0 = DotProduct( hit, CM_TC_FACETS( tc )[i].edgePlanes[0].normal )
			 - CM_TC_FACETS( tc )[i].edgePlanes[0].dist;
		e1 = DotProduct( hit, CM_TC_FACETS( tc )[i].edgePlanes[1].normal )
			 - CM_TC_FACETS( tc )[i].edgePlanes[1].dist;
		outside = ( e0 + e1 > 1.0f );
		outside |= ( e0 < 0.0f ) << 1;
		outside |= ( e1 < 0.0f ) << 2;
		if ( !outside ) {
			VectorCopy( CM_TC_FACETS( tc )[i].surfacePlane.normal, tw->trace.normal );
			if ( hitFrac <= TERRAIN_HIT_EPSILON ) {
				tw->trace.fraction = 0.0f;
				tw->trace.startsolid = 1;
				return;
			}
			tw->trace.fraction = hitFrac - TERRAIN_HIT_EPSILON;
			continue;
		}

		for ( e = 0; e < 3; e++ ) {
			if ( outside & ( 1 << e ) ) {
				cyl = CM_TC_FACETS( tc )[i].edgeCylinders[e];
				if ( !cyl ) {
					continue;
				}
				if ( cyl->checkcount == CM_CHECKCOUNT ) {
					continue;
				}
				cyl->checkcount = CM_CHECKCOUNT;
				VectorSubtract( tw->start, cyl->origin, d );
				local[0] = DotProduct( d, cyl->radialAxes[0] );
				local[1] = DotProduct( d, cyl->radialAxes[1] );
				local[2] = DotProduct( d, cyl->axis );
				radiusDelta = local[0] * local[0] + local[1] * local[1] - radius * radius;
				if ( radiusDelta <= 0.0f ) {
					if ( local[2] < 0.0f ) {
						continue;
					}
					if ( local[2] > cyl->length ) {
						continue;
					}
					VectorCopy( CM_TC_FACETS( tc )[i].surfacePlane.normal, tw->trace.normal );
					tw->trace.fraction = 0.0f;
					tw->trace.startsolid = 1;
					return;
				}
				/* d[0..1] now hold the velocity in the cylinder frame. */
				d[0] = DotProduct( tw->delta, cyl->radialAxes[0] );
				d[1] = DotProduct( tw->delta, cyl->radialAxes[1] );
				vdot = d[0] * local[0] + d[1] * local[1];
				if ( vdot >= 0.0f ) {
					continue;
				}
				vlenSq = d[0] * d[0] + d[1] * d[1];
				disc = vdot * vdot - vlenSq * radiusDelta;
				if ( disc <= 0.0f ) {
					continue;
				}
				t = ( -sqrt( disc ) - vdot ) / vlenSq;
				if ( t < tw->trace.fraction ) {
					axialAt = DotProduct( cyl->axis, tw->delta ) * t + local[2];
					if ( axialAt < 0.0f ) {
						continue;
					}
					if ( axialAt > cyl->length ) {
						continue;
					}
					inv = 1.0f / radius;
					n[0] = ( d[0] * t + local[0] ) * inv;
					n[1] = ( d[1] * t + local[1] ) * inv;
					VectorScale( cyl->radialAxes[0], n[0], tw->trace.normal );
					VectorMA( tw->trace.normal, n[1], cyl->radialAxes[1], tw->trace.normal );
					if ( tw->trace.fraction <= TERRAIN_HIT_EPSILON ) {
						tw->trace.fraction = 0.0f;
						tw->trace.startsolid = 1;
						return;
					}
					tw->trace.fraction = t - TERRAIN_HIT_EPSILON;
				}
			} else {
				vert = CM_TC_FACETS( tc )[i].vertexSpheres[e];
				if ( !vert ) {
					continue;
				}
				if ( vert->checkcount == CM_CHECKCOUNT ) {
					continue;
				}
				vert->checkcount = CM_CHECKCOUNT;
				VectorSubtract( tw->start, vert->origin, d );
				radiusDelta = DotProduct( d, d ) - radius * radius;
				if ( radiusDelta <= 0.0f ) {
					VectorCopy( CM_TC_FACETS( tc )[i].surfacePlane.normal, tw->trace.normal );
					tw->trace.fraction = 0.0f;
					tw->trace.startsolid = 1;
					return;
				}
				vdot = DotProduct( tw->delta, d );
				if ( vdot >= 0.0f ) {
					continue;
				}
				vlenSq = tw->deltaLengthSquared;
				disc = vdot * vdot - vlenSq * radiusDelta;
				if ( disc < 0.0f ) {
					continue;
				}
				frac = ( -sqrt( disc ) - vdot ) / vlenSq;
				if ( frac < tw->trace.fraction ) {
					inv = 1.0f / radius;
					tw->trace.normal[0] = ( frac * tw->delta[0] + d[0] ) * inv;
					tw->trace.normal[1] = ( frac * tw->delta[1] + d[1] ) * inv;
					tw->trace.normal[2] = ( frac * tw->delta[2] + d[2] ) * inv;
					if ( tw->trace.fraction <= TERRAIN_HIT_EPSILON ) {
						tw->trace.fraction = 0.0f;
						tw->trace.startsolid = 1;
						return;
					}
					tw->trace.fraction = frac - TERRAIN_HIT_EPSILON;
				}
			}
		}
	}
#else
	const terrainFacet_t *facets = CM_TC_FACETS( tc );
	int numFacets = ( int ) tc->facetCount;
	double capOffset = ( double ) tw->sphere.halfheight - tw->sphere.radius;
	float capDelta, radius, negRadius;
	int i;

	if ( tc->capsuleOffsetSign ) {
		capDelta = ( float ) ( capOffset * -2.0 );
		tw->start[2] = ( float ) ( capOffset + tw->start[2] );
		tw->end[2] = ( float ) ( capOffset + tw->end[2] );
	} else {
		capDelta = ( float ) ( capOffset + capOffset );
		tw->start[2] = ( float ) ( tw->start[2] - capOffset );
		tw->end[2] = ( float ) ( tw->end[2] - capOffset );
	}

	radius = tw->sphere.radius + TERRAIN_CLIP_EPSILON;
	negRadius = -radius;

	for ( i = 0; i < numFacets; i++ ) {
		const terrainFacet_t *facet = &facets[i];
		const terrainPlane_t *surf = &facet->surfacePlane;
		double d1u, d2u;
		float d1, delta;

		d2u = ( ( double ) tw->end[2] * surf->normal[2]
				+ ( double ) tw->end[1] * surf->normal[1] )
			  + ( double ) tw->end[0] * surf->normal[0] - surf->dist;
		if ( d2u >= radius ) {
			continue;
		}

		d1u = ( ( double ) tw->start[2] * surf->normal[2]
				+ ( double ) tw->start[1] * surf->normal[1] )
			  + ( double ) tw->start[0] * surf->normal[0] - surf->dist;
		d1 = ( float ) d1u;
		delta = ( float ) ( d1u - d2u );
		if ( 0.0f >= delta ) {
			continue;
		}

		if ( d1 <= negRadius ) {
			double capDist, off, e0u, e1u;
			float invNz, baseE0, baseE1, e0;

			capDist = ( double ) capDelta * surf->normal[2] + d1;
			if ( capDist <= negRadius ) {
				continue;
			}

			invNz = 1.0f / surf->normal[2];
			off = ( ( double ) negRadius - d1 ) * invNz;

			baseE0 = ( tw->start[0] * facet->edgePlanes[0].normal[0]
					   + tw->start[1] * facet->edgePlanes[0].normal[1] )
					 + tw->start[2] * facet->edgePlanes[0].normal[2]
					 - facet->edgePlanes[0].dist;
			baseE1 = ( tw->start[0] * facet->edgePlanes[1].normal[0]
					   + tw->start[1] * facet->edgePlanes[1].normal[1] )
					 + tw->start[2] * facet->edgePlanes[1].normal[2]
					 - facet->edgePlanes[1].dist;

			e0u = off * facet->edgePlanes[0].normal[2] + baseE0;
			e0 = ( float ) e0u;
			if ( e0u >= 0.0 ) {
				e1u = off * facet->edgePlanes[1].normal[2] + baseE1;
				if ( e1u >= 0.0 && e0 + e1u <= 1.0 ) {
					goto startSolid;
				}
			}

			if ( capDist < radius ) {
				off = capDelta;
			} else {
				off = ( ( double ) radius - d1 ) * invNz;
			}

			e0u = off * facet->edgePlanes[0].normal[2] + baseE0;
			e0 = ( float ) e0u;
			if ( !( e0u < 0.0 ) ) {
				e1u = off * facet->edgePlanes[1].normal[2] + baseE1;
				if ( !( e1u < 0.0 ) && !( e0 + e1u > 1.0 ) ) {
					goto startSolid;
				}
			}
			continue;

startSolid:
			VectorCopy( surf->normal, tw->trace.normal );
			tw->trace.fraction = 0.0f;
			tw->trace.startsolid = 1;
			return;
		} else {
			double hitFrac, e1u;
			double hit[3];
			float e0;
			unsigned int outside;
			int e;

			if ( d1 < radius ) {
				hitFrac = 0.0;
				hit[0] = tw->start[0];
				hit[1] = tw->start[1];
				hit[2] = tw->start[2];
			} else {
				hitFrac = ( ( double ) d1 - radius ) / delta;
				if ( hitFrac > tw->trace.fraction ) {
					continue;
				}
				hit[0] = hitFrac * tw->delta[0] + tw->start[0];
				hit[1] = hitFrac * tw->delta[1] + tw->start[1];
				hit[2] = hitFrac * tw->delta[2] + tw->start[2];
			}

			e0 = ( float ) ( ( ( hit[0] * facet->edgePlanes[0].normal[0]
								 + hit[1] * facet->edgePlanes[0].normal[1] )
							   + hit[2] * facet->edgePlanes[0].normal[2] )
							 - facet->edgePlanes[0].dist );
			e1u = ( ( hit[2] * facet->edgePlanes[1].normal[2]
					  + hit[1] * facet->edgePlanes[1].normal[1] )
					+ hit[0] * facet->edgePlanes[1].normal[0] )
				  - facet->edgePlanes[1].dist;

			outside = 0;
			if ( e0 + e1u > 1.0 ) {
				outside |= 1;
			}
			if ( e0 < 0.0f ) {
				outside |= 2;
			}
			if ( e1u < 0.0 ) {
				outside |= 4;
			}

			if ( !outside ) {
				VectorCopy( surf->normal, tw->trace.normal );
				if ( hitFrac <= TERRAIN_HIT_EPSILON ) {
					tw->trace.fraction = 0.0f;
					tw->trace.startsolid = 1;
					return;
				}
				tw->trace.fraction = ( float ) ( hitFrac - TERRAIN_HIT_EPSILON );
				continue;
			}

			for ( e = 0; e < 3; e++ ) {
				if ( ( outside >> e ) & 1 ) {
					terrainEdgeCylinder_t *cyl = facet->edgeCylinders[e];
					double dx, dy, dz, rdU;
					float radial0, radial1, axial, radiusDelta;

					if ( !cyl || cyl->checkcount == CM_CHECKCOUNT ) {
						continue;
					}
					cyl->checkcount = CM_CHECKCOUNT;

					dx = ( double ) tw->start[0] - cyl->origin[0];
					dy = ( double ) tw->start[1] - cyl->origin[1];
					dz = ( double ) tw->start[2] - cyl->origin[2];
					radial0 = ( float ) ( ( dx * cyl->radialAxes[0][0]
											+ dz * cyl->radialAxes[0][2] )
										  + dy * cyl->radialAxes[0][1] );
					radial1 = ( float ) ( ( dx * cyl->radialAxes[1][0]
											+ dz * cyl->radialAxes[1][2] )
										  + dy * cyl->radialAxes[1][1] );
					axial = ( float ) ( ( dz * cyl->axis[2] + dy * cyl->axis[1] )
										+ dx * cyl->axis[0] );
					rdU = ( ( double ) radial0 * radial0
							+ ( double ) radial1 * radial1 )
						  - ( double ) radius * radius;
					radiusDelta = ( float ) rdU;

					if ( !( rdU <= 0.0 ) ) {
						float vel0, vel1, vdot, frac;
						double vdotU, vlenSq, disc, fracU, axialU;

						vel0 = ( tw->delta[0] * cyl->radialAxes[0][0]
								 + tw->delta[1] * cyl->radialAxes[0][1] )
							   + tw->delta[2] * cyl->radialAxes[0][2];
						vel1 = ( tw->delta[0] * cyl->radialAxes[1][0]
								 + tw->delta[1] * cyl->radialAxes[1][1] )
							   + tw->delta[2] * cyl->radialAxes[1][2];
						vdotU = ( double ) vel0 * radial0
								+ ( double ) vel1 * radial1;
						vdot = ( float ) vdotU;
						if ( vdotU >= 0.0 ) {
							continue;
						}

						vlenSq = ( double ) vel0 * vel0 + ( double ) vel1 * vel1;
						disc = ( double ) vdot * vdot - vlenSq * radiusDelta;
						if ( disc <= 0.0 ) {
							continue;
						}

						fracU = ( -sqrt( disc ) - vdot ) / vlenSq;
						frac = ( float ) fracU;
						if ( !( fracU < tw->trace.fraction ) ) {
							continue;
						}

						axialU = ( ( ( double ) cyl->axis[2] * tw->delta[2]
									 + ( double ) tw->delta[0] * cyl->axis[0] )
								   + ( double ) cyl->axis[1] * tw->delta[1] )
								 * frac + axial;
						if ( axialU < 0.0 || axialU > cyl->length ) {
							continue;
						}

						{
							double inv = 1.0 / radius;
							double n0 = ( ( double ) vel0 * frac + radial0 ) * inv;
							float n1 = ( float ) ( ( ( double ) vel1 * frac + radial1 )
												   * inv );

							tw->trace.normal[0] = ( float ) ( n0 * cyl->radialAxes[0][0] );
							tw->trace.normal[1] = ( float ) ( n0 * cyl->radialAxes[0][1] );
							tw->trace.normal[2] = ( float ) ( n0 * cyl->radialAxes[0][2] );
							tw->trace.normal[0] = n1 * cyl->radialAxes[1][0]
												  + tw->trace.normal[0];
							tw->trace.normal[1] = n1 * cyl->radialAxes[1][1]
												  + tw->trace.normal[1];
							tw->trace.normal[2] = n1 * cyl->radialAxes[1][2]
												  + tw->trace.normal[2];
						}

						if ( tw->trace.fraction <= TERRAIN_HIT_EPSILON ) {
							tw->trace.fraction = 0.0f;
							tw->trace.startsolid = 1;
							return;
						}
						tw->trace.fraction = frac - TERRAIN_HIT_EPSILON;
					} else if ( !( axial < 0.0f ) && !( axial > cyl->length ) ) {
						VectorCopy( surf->normal, tw->trace.normal );
						tw->trace.fraction = 0.0f;
						tw->trace.startsolid = 1;
						return;
					}
				} else {
					terrainVertexSphere_t *vert = facet->vertexSpheres[e];
					vec3_t d;
					double dz, rd, vdotU, disc, fracU, inv;
					float radiusDelta, vdot;

					if ( !vert || vert->checkcount == CM_CHECKCOUNT ) {
						continue;
					}
					vert->checkcount = CM_CHECKCOUNT;

					d[0] = tw->start[0] - vert->origin[0];
					d[1] = tw->start[1] - vert->origin[1];
					dz = ( double ) tw->start[2] - vert->origin[2];
					d[2] = ( float ) dz;
					rd = ( ( dz * d[2] + ( double ) d[1] * d[1] )
						   + ( double ) d[0] * d[0] )
						 - ( double ) radius * radius;
					radiusDelta = ( float ) rd;
					if ( rd <= 0.0 ) {
						VectorCopy( surf->normal, tw->trace.normal );
						tw->trace.fraction = 0.0f;
						tw->trace.startsolid = 1;
						return;
					}

					vdotU = ( ( double ) tw->delta[0] * d[0]
							  + ( double ) tw->delta[1] * d[1] )
							+ ( double ) tw->delta[2] * d[2];
					vdot = ( float ) vdotU;
					if ( vdotU >= 0.0 ) {
						continue;
					}

					disc = ( double ) vdot * vdot
						   - ( double ) tw->deltaLengthSquared * radiusDelta;
					if ( disc < 0.0 ) {
						continue;
					}

					fracU = ( -sqrt( disc ) - vdot ) / tw->deltaLengthSquared;
					if ( !( fracU < tw->trace.fraction ) ) {
						continue;
					}

					inv = 1.0 / radius;
					tw->trace.normal[0] = ( float ) ( ( fracU * tw->delta[0] + d[0] ) * inv );
					tw->trace.normal[1] = ( float ) ( ( fracU * tw->delta[1] + d[1] ) * inv );
					tw->trace.normal[2] = ( float ) ( ( fracU * tw->delta[2] + d[2] ) * inv );

					if ( tw->trace.fraction <= TERRAIN_HIT_EPSILON ) {
						tw->trace.fraction = 0.0f;
						tw->trace.startsolid = 1;
						return;
					}
					tw->trace.fraction = ( float ) ( fracU - TERRAIN_HIT_EPSILON );
				}
			}
		}
	}
#endif
}

qboolean __cdecl CM_PositionTestSphereWithTerrainCollide( traceWork_t *tw,
														  const terrainCollide_t *tc )
{
#ifdef COD1_X87_LOCALS
	const terrainFacet_t *facets;
	const terrainEdgeCylinder_t *cyl;
	const terrainVertexSphere_t *vert;
	int i, e;
	unsigned int outside;
	rfloat capOffset, capDist, off, e0, distSq;
	float capDelta, radius, negRadius, surfDist, invNz, baseE0, baseE1, e1, along;
	vec3_t proj, d;

	capOffset = tw->sphere.halfheight - tw->sphere.radius;
	if ( tc->capsuleOffsetSign ) {
		capDelta = capOffset * -2.0f;
		tw->start[2] += capOffset;
		tw->end[2] += capOffset;
	} else {
		capDelta = capOffset + capOffset;
		tw->start[2] -= capOffset;
		tw->end[2] -= capOffset;
	}

	radius = tw->sphere.radius;
	negRadius = -radius;

	facets = CM_TC_FACETS( tc );
	for ( i = 0; i < tc->facetCount; i++ ) {
		surfDist = ( ( ( tw->start[2] ) * ( facets[i].surfacePlane.normal[2] ) ) + tw->start[1] * ( ( facets[i].surfacePlane.normal[1] ) ) ) + tw->start[0] * facets[i].surfacePlane.normal[0]
				   - facets[i].surfacePlane.dist;
		if ( surfDist >= radius ) {
			continue;
		}

		if ( surfDist <= negRadius ) {
			capDist = capDelta * facets[i].surfacePlane.normal[2] + surfDist;
			if ( capDist <= negRadius ) {
				continue;
			}
			invNz = 1.0f / facets[i].surfacePlane.normal[2];
			off = ( negRadius - surfDist ) * invNz;
			baseE0 = DotProduct( tw->start, facets[i].edgePlanes[0].normal )
					 - facets[i].edgePlanes[0].dist;
			baseE1 = DotProduct( tw->start, facets[i].edgePlanes[1].normal )
					 - facets[i].edgePlanes[1].dist;
			e0 = off * facets[i].edgePlanes[0].normal[2] + baseE0;
			if ( e0 >= 0.0f ) {
				e1 = off * facets[i].edgePlanes[1].normal[2] + baseE1;
				if ( e1 >= 0.0f && e0 + e1 <= 1.0f ) {
					return qtrue;
				}
			}
			if ( capDist < radius ) {
				off = capDelta;
			} else {
				off = ( radius - surfDist ) * invNz;
			}
			e0 = off * facets[i].edgePlanes[0].normal[2] + baseE0;
			if ( e0 < 0.0f ) {
				continue;
			}
			e1 = off * facets[i].edgePlanes[1].normal[2] + baseE1;
			if ( e1 < 0.0f ) {
				continue;
			}
			if ( e0 + e1 > 1.0f ) {
				continue;
			}
			return qtrue;
		}

		VectorMA( tw->start, -surfDist, facets[i].surfacePlane.normal, proj );
		e0 = ( proj[2] * facets[i].edgePlanes[0].normal[2]
			   + proj[1] * facets[i].edgePlanes[0].normal[1] )
			 + proj[0] * facets[i].edgePlanes[0].normal[0]
			 - facets[i].edgePlanes[0].dist;
		e1 = ( proj[2] * facets[i].edgePlanes[1].normal[2]
			   + proj[1] * facets[i].edgePlanes[1].normal[1] )
			 + proj[0] * facets[i].edgePlanes[1].normal[0]
			 - facets[i].edgePlanes[1].dist;
		outside = 0;
		outside |= ( e1 + e0 > 1.0f );
		outside |= ( e0 < 0.0f ) << 1;
		outside |= ( e1 < 0.0f ) << 2;
		if ( !outside ) {
			return qtrue;
		}

		for ( e = 0; e < 3; e++ ) {
			if ( outside & ( 1 << e ) ) {
				cyl = CM_TC_FACETS( tc )[i].edgeCylinders[e];
				if ( !cyl ) {
					continue;
				}
				VectorSubtract( tw->start, cyl->origin, d );
				along = ( d[2] * cyl->axis[2] + d[1] * cyl->axis[1] ) + d[0] * cyl->axis[0];
				if ( !( along >= 0.0f ) ) {
					continue;
				}
				if ( !( along <= cyl->length ) ) {
					continue;
				}
				VectorMA( d, -along, cyl->axis, d );
				distSq = ( d[2] * d[2] + d[1] * d[1] ) + d[0] * d[0];
				if ( distSq < tw->sphere.radius * tw->sphere.radius ) {
					return qtrue;
				}
			} else {
				vert = CM_TC_FACETS( tc )[i].vertexSpheres[e];
				if ( !vert ) {
					continue;
				}
				VectorSubtract( tw->start, vert->origin, d );
				distSq = ( d[2] * d[2] + d[1] * d[1] ) + d[0] * d[0];
				if ( distSq < tw->sphere.radius * tw->sphere.radius ) {
					return qtrue;
				}
			}
		}
	}

	return qfalse;
#else
	const terrainFacet_t *facets = CM_TC_FACETS( tc );
	int numFacets = ( int ) tc->facetCount;
	float radius = tw->sphere.radius;
	float negRadius = -radius;
	double capOffset = ( double ) tw->sphere.halfheight - radius;
	float capDelta;
	int i;

	if ( tc->capsuleOffsetSign ) {
		capDelta = ( float ) ( capOffset * -2.0 );
		tw->start[2] = ( float ) ( capOffset + tw->start[2] );
		tw->end[2] = ( float ) ( capOffset + tw->end[2] );
	} else {
		capDelta = ( float ) ( capOffset + capOffset );
		tw->start[2] = ( float ) ( tw->start[2] - capOffset );
		tw->end[2] = ( float ) ( tw->end[2] - capOffset );
	}

	for ( i = 0; i < numFacets; i++ ) {
		const terrainFacet_t *facet = &facets[i];
		const terrainPlane_t *surf = &facet->surfacePlane;
		double sd;
		float surfDist;

		sd = ( ( double ) tw->start[2] * surf->normal[2]
			   + ( double ) tw->start[1] * surf->normal[1] )
			 + ( double ) tw->start[0] * surf->normal[0] - surf->dist;
		surfDist = ( float ) sd;

		if ( sd >= radius ) {
			continue;
		}

		if ( surfDist <= negRadius ) {
			double capDist, enterOffset, leaveOffset, e0u, e1u;
			float invNormalZ, baseE0, baseE1, e0;

			capDist = ( double ) capDelta * surf->normal[2] + surfDist;
			if ( negRadius >= capDist ) {
				continue;
			}

			invNormalZ = 1.0f / surf->normal[2];
			enterOffset = ( ( double ) negRadius - surfDist ) * invNormalZ;

			baseE0 = ( tw->start[0] * facet->edgePlanes[0].normal[0]
					   + tw->start[1] * facet->edgePlanes[0].normal[1] )
					 + tw->start[2] * facet->edgePlanes[0].normal[2]
					 - facet->edgePlanes[0].dist;
			baseE1 = ( tw->start[0] * facet->edgePlanes[1].normal[0]
					   + tw->start[1] * facet->edgePlanes[1].normal[1] )
					 + tw->start[2] * facet->edgePlanes[1].normal[2]
					 - facet->edgePlanes[1].dist;

			e0u = enterOffset * facet->edgePlanes[0].normal[2] + baseE0;
			e0 = ( float ) e0u;
			if ( e0u >= 0.0 ) {
				e1u = enterOffset * facet->edgePlanes[1].normal[2] + baseE1;
				if ( e1u >= 0.0 && e0 + e1u <= 1.0 ) {
					return qtrue;
				}
			}

			if ( radius > capDist ) {
				leaveOffset = capDelta;
			} else {
				leaveOffset = ( ( double ) radius - surfDist ) * invNormalZ;
			}

			e0u = leaveOffset * facet->edgePlanes[0].normal[2] + baseE0;
			e0 = ( float ) e0u;
			if ( !( 0.0 > e0u ) ) {
				e1u = leaveOffset * facet->edgePlanes[1].normal[2] + baseE1;
				if ( !( 0.0 > e1u ) && !( e0 + e1u > 1.0 ) ) {
					return qtrue;
				}
			}
		} else {
			float px, py, pz, e1;
			double pzu, e0u, e1u;
			unsigned int outside;
			int e;

			px = tw->start[0] - surfDist * surf->normal[0];
			py = tw->start[1] - surfDist * surf->normal[1];
			pzu = tw->start[2] - ( double ) surfDist * surf->normal[2];
			pz = ( float ) pzu;

			e0u = ( pzu * facet->edgePlanes[0].normal[2]
					+ ( double ) py * facet->edgePlanes[0].normal[1] )
				  + ( double ) px * facet->edgePlanes[0].normal[0]
				  - facet->edgePlanes[0].dist;
			e1u = ( ( double ) pz * facet->edgePlanes[1].normal[2]
					+ ( double ) py * facet->edgePlanes[1].normal[1] )
				  + ( double ) px * facet->edgePlanes[1].normal[0]
				  - facet->edgePlanes[1].dist;
			e1 = ( float ) e1u;

			outside = 0;
			if ( e1u + e0u > 1.0 ) {
				outside |= 1;
			}
			if ( e0u < 0.0 ) {
				outside |= 2;
			}
			if ( e1 < 0.0f ) {
				outside |= 4;
			}

			if ( !outside ) {
				return qtrue;
			}

			for ( e = 0; e < 3; e++ ) {
				double distSq;

				if ( ( outside >> e ) & 1 ) {
					const terrainEdgeCylinder_t *cyl = facet->edgeCylinders[e];
					float dx, dy, dz, along;
					double dzu, alongU, r0, r1, r2;

					if ( !cyl ) {
						continue;
					}

					dx = tw->start[0] - cyl->origin[0];
					dy = tw->start[1] - cyl->origin[1];
					dzu = ( double ) tw->start[2] - cyl->origin[2];
					dz = ( float ) dzu;
					alongU = ( dzu * cyl->axis[2] + ( double ) dy * cyl->axis[1] )
							 + ( double ) dx * cyl->axis[0];
					along = ( float ) alongU;
					if ( !( alongU >= 0.0 ) || !( along <= cyl->length ) ) {
						continue;
					}

					r0 = -along * ( double ) cyl->axis[0] + dx;
					r1 = -along * ( double ) cyl->axis[1] + dy;
					r2 = -along * ( double ) cyl->axis[2] + dz;
					distSq = ( r2 * r2 + r1 * r1 ) + r0 * r0;
				} else {
					const terrainVertexSphere_t *vert = facet->vertexSpheres[e];
					double dx, dy, dz;

					if ( !vert ) {
						continue;
					}

					dx = ( double ) tw->start[0] - vert->origin[0];
					dy = ( double ) tw->start[1] - vert->origin[1];
					dz = ( double ) tw->start[2] - vert->origin[2];
					distSq = ( dz * dz + dy * dy ) + dx * dx;
				}

				if ( distSq < ( double ) radius * radius ) {
					return qtrue;
				}
			}
		}
	}

	return qfalse;
#endif
}

/* decl order: cm_terrain.c */
void __attribute__(( cdecl )) CM_TraceThroughTerrainCollide(traceWork_t *tw, void *tc);
qboolean __attribute__(( cdecl )) CM_SightTraceThroughTerrainCollide(traceWork_t *tw, void *tc);
qboolean __attribute__(( cdecl )) CM_PositionTestInTerrainCollide(traceWork_t *tw, void *tc);
void __attribute__(( cdecl )) CM_TraceSquareThroughTerrainCollide(traceWork_t *tw, void *tc);
/* end decl order: cm_terrain.c */
void __cdecl CM_TraceSquareThroughTerrainCollide(traceWork_t *tw, void *tc)
{
	float savedStartZ, savedEndZ, savedRadius;

	if ( !cm_boxOnTerrainWarned ) {
		cm_boxOnTerrainWarned = 1;
		Com_DPrintf( "^1Box collision on terrain currently being faked with capsule collision\n" );
	}

	tw->sphere.use = 1;
	savedStartZ = tw->start[2];
	savedEndZ = tw->end[2];
	savedRadius = tw->sphere.radius;

	tw->sphere.radius = tw->maxs[0];

	CM_TraceSphereThroughTerrainCollide( tw, tc );

	tw->sphere.use = 0;
	tw->start[2] = savedStartZ;
	tw->end[2] = savedEndZ;
	tw->sphere.radius = savedRadius;
}

void __cdecl CM_TraceThroughTerrainCollide(traceWork_t *tw, void *tc)
{
	if ( tw->isPoint ) {
		CM_TracePointThroughTerrainCollide( tw, tc );
		return;
	}

	if ( tw->sphere.use ) {
		float savedStartZ = tw->start[2];
		float savedEndZ = tw->end[2];

		CM_TraceSphereThroughTerrainCollide( tw, tc );

		tw->start[2] = savedStartZ;
		tw->end[2] = savedEndZ;
		return;
	}

	CM_TraceSquareThroughTerrainCollide( tw, tc );

	if ( 0 )
		Com_Printf( "" );
}

qboolean __cdecl CM_SightTraceThroughTerrainCollide(traceWork_t *tw, void *tc)
{
	traceWork_t sightWork;

	sightWork = *tw;
	sightWork.trace.fraction = 1.0f;

	CM_TraceThroughTerrainCollide( &sightWork, tc );

	return sightWork.trace.fraction == 1.0f;
}

qboolean __cdecl CM_PositionTestInTerrainCollide(traceWork_t *tw, void *tc)
{
	float savedStartZ, savedEndZ;
	qboolean result;

	if ( tw->isPoint ) {
		return qfalse;
	}

	savedStartZ = tw->start[2];
	savedEndZ = tw->end[2];

	result = CM_PositionTestSphereWithTerrainCollide( tw, tc );

	tw->start[2] = savedStartZ;
	tw->end[2] = savedEndZ;

	return result;
}
