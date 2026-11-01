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
	int reserved_0x5C;
	int reserved_0x60;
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
void CM_ClipMoveToEntities( moveclip_t *clip );
void CM_PointTraceToEntities( pointtrace_t *clip );
qboolean CM_ClipSightTraceToEntities( sightclip_t *clip );
qboolean CM_PointSightTraceToEntities( sightpointtrace_t *clip );

#endif  /* __CM_PUBLIC_H__ */
