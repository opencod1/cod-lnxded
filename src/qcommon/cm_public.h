#ifndef __CM_PUBLIC_H__
#define __CM_PUBLIC_H__

/*
=============================================================================

			SERVER-SIDE WORK RECORDS PASSED THROUGH THE SECTOR TREE

=============================================================================
*/

typedef struct moveclip_t
{
	vec3_t mins;
	vec3_t maxs;
	vec3_t expandedHalfSize;
	vec3_t start;
	vec3_t end;
	trace_t trace;
	int passEntityNum;
	int passOwnerNum;
	int contentmask;
	qboolean capsule;
} moveclip_t;

typedef struct pointtrace_t
{
	vec3_t start;
	vec3_t end;
	trace_t trace;
	int passEntityNum;
	int passOwnerNum;
	int contentmask;
	qboolean useDObj;
	const byte      *dobjTracePartState;
} pointtrace_t;

typedef struct sightclip_t
{
	vec3_t mins;
	vec3_t maxs;
	vec3_t expandedHalfSize;
	vec3_t start;
	vec3_t end;
	int passEntityNum;
	int passOwnerNum;
	int passEntityOwnerNum;
	int passOwnerOwnerNum;
	int contentmask;
	qboolean capsule;
} sightclip_t;

typedef struct sightpointtrace_t
{
	vec3_t start;
	vec3_t end;
	int passEntityNum;
	int passOwnerNum;
	int passEntityOwnerNum;
	int passOwnerOwnerNum;
	int contentmask;
} sightpointtrace_t;

/* cm_world.c: the sector walkers the server's traces call. */
#ifdef DECL_ORDER_CM_WORLD	/* decl order: cm_world.c */
struct cmStaticModelLink_t;
void CM_LinkStaticModel( struct cmStaticModelLink_t *link );
int CM_AreaEntities( const vec3_t mins, const vec3_t maxs, int *entityList, int maxcount, int contentmask );
void CM_PointTraceStaticModels( trace_t *results, const vec3_t start, const vec3_t end, int contentmask );
qboolean CM_SightTraceStaticModels( const vec3_t start, const vec3_t end, int contentmask );
void CM_ClipMoveToEntities( moveclip_t *clip );
void CM_PointTraceToEntities( pointtrace_t *clip );
qboolean CM_ClipSightTraceToEntities( sightclip_t *clip );
qboolean CM_PointSightTraceToEntities( sightpointtrace_t *clip );
qboolean CM_TraceBox( const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, float fraction );
cplane_t *CM_GetPlaneNum( int num );
#endif	/* decl order: cm_world.c */
void CM_ClipMoveToEntities( moveclip_t *clip );
void CM_PointTraceToEntities( pointtrace_t *clip );
qboolean CM_ClipSightTraceToEntities( sightclip_t *clip );
qboolean CM_PointSightTraceToEntities( sightpointtrace_t *clip );

#endif  /* __CM_PUBLIC_H__ */
