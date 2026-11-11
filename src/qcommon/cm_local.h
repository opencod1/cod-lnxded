/*
 * Every struct is corroborated by opencoduo (coduo-server-master/
 * dedicated-engine/src/physics_collision/): CoD1 and CoD:UO load each other's
 * .bsp files, so the on-disk and in-memory collision records are necessarily
 * the same shape.
 */

#ifndef __CM_LOCAL_H__
#define __CM_LOCAL_H__

#include "qcommon.h"
#include "cm_patch_local.h"

/*
=============================================================================

						ON-DISK BSP RECORDS

=============================================================================
*/

#define CM_LUMPS            33
#define CM_HEADER_SIZE      272
#define CM_BSP_VERSION      59

typedef struct dheader_t
{
	int ident;
	int version;
	lump_t lumps[CM_LUMPS];
} dheader_t;

enum
{
	LUMP_MATERIALS      = 0,    /* CMod_LoadShaders                 */
	LUMP_PLANES         = 2,    /* CMod_LoadPlanes                  */
	LUMP_BRUSHSIDES     = 3,    /* CMod_LoadBrushes, second arg     */
	LUMP_BRUSHES        = 4,    /* CMod_LoadBrushes, first  arg     */
	LUMP_COLLISIONVERTS = 25,   /* CMod_LoadLeafCurvesAndTerrain    */
	LUMP_COLLISIONINDEX = 26,
	LUMP_LEAFSURFACES_D = 24,   /* the 16-byte curve/terrain records */
	LUMP_NODES          = 20,
	LUMP_LEAFS          = 21,
	LUMP_LEAFBRUSHES    = 22,
	LUMP_LEAFSURFACES   = 23,
	LUMP_MODELS         = 27,
	LUMP_VISIBILITY     = 28,
	LUMP_ENTITIES       = 29
};

typedef struct dmaterial_t
{
	char material[64];
	int surfaceFlags;
	int contentFlags;
} dmaterial_t;

/*
 * The same two 16-bit fields mean different things in the two branches, which
 * is why they are named neutrally here:
 *   isTerrain == 0  -- a curved patch:  a = width, b = height, and the vertex
 *                      run starts at collisionVerts[secondIndex].
 *   isTerrain != 0  -- a terrain patch: a = vertex count, b = index count,
 *                      vertices at collisionVerts[firstIndex] and indices at
 *                      collisionIndexes[secondIndex].
 */
typedef struct dcollisionsurface_t
{
	short materialIndex;
	byte isTerrain;
	byte pad;
	short a;
	short b;
	int firstIndex;
	int secondIndex;
} dcollisionsurface_t;

/*
=============================================================================

						IN-MEMORY COLLISION RECORDS

=============================================================================
*/

typedef struct cbrushside_t
{
	cplane_t        *plane;
	int materialNum;
} cbrushside_t;

/*
 * The six axialMaterialNum entries are written in the same interleaving, so
 * entries 0..2 belong to the mins planes and 3..5 to the maxs planes.
 *
 * Identical to opencoduo's coduo_collision_brush_t.
 */
typedef struct cbrush_t
{
	int contents;
	vec3_t mins;
	vec3_t maxs;
	int numSides;
	cbrushside_t    *sides;
	int checkcount;
	short axialMaterialNum[2][3];
} cbrush_t;

typedef struct cLeaf_t
{
	short cluster;
	short area;
	int firstLeafBrush;
	unsigned short numLeafBrushes;
	unsigned short firstLeafSurface;
	unsigned short numLeafSurfaces;
	short cellnum;
} cLeaf_t;

typedef struct cmodel_t
{
	vec3_t mins;
	vec3_t maxs;
	cLeaf_t leaf;
} cmodel_t;

typedef struct cNode_t
{
	cplane_t        *plane;
	short children[2];
} cNode_t;

typedef struct cArea_t
{
	int floodnum;
	int floodvalid;
} cArea_t;

/*
 * Exactly one of pc/tc is non-NULL; the other branch stores 0 explicitly.
 */
typedef struct cPatch_t
{
	int checkcount;
	int materialNum;
	int contents;
	vec3_t mins;
	vec3_t maxs;
	patchCollide_t  *pc;
	void            *tc;
} cPatch_t;

typedef struct leafList_t
{
	int count;
	int maxcount;
	qboolean overflowed;
	int             *list;
	vec3_t bounds[2];
	int lastLeaf;
	void ( *storeLeafs )( struct leafList_t *ll, int nodenum );
} leafList_t;

typedef struct sphere_t
{
	qboolean use;
	float radius;
	float halfheight;
	vec3_t offset;
} sphere_t;

typedef struct traceWork_t
{
	vec3_t start;
	vec3_t end;
	vec3_t delta;
	float deltaLengthSquared;
	vec3_t mins;
	vec3_t maxs;
	vec3_t offsets[8];
	float maxsSum;
	vec3_t bounds[2];
	int contents;
	qboolean isPoint;
	trace_t trace;
	sphere_t sphere;
	vec3_t sphereExtents;
} traceWork_t;

/*
=============================================================================

						COLLISION GLOBALS

=============================================================================
*/

#define MAX_SUBMODELS       512     /* CMod_LoadSubmodels; also the two box
                                     * handles 511 and 510 */
#define CM_MAX_WORLD_SECTORS    1024

typedef struct worldSector_t
{
	int axis;
	int staticModelContents;
	int sightStaticModelContents;
	int entityContents;
	float dist;
	struct cmEntityLink_t   *entities;
	struct cmStaticModelLink_t *staticModels;
	struct worldSector_t    *parent;
	struct worldSector_t    *children[2];
} worldSector_t;

#define BOX_MODEL_HANDLE    511
#define CAPSULE_MODEL_HANDLE 510

/*
 * WHERE THE STORAGE ACTUALLY LIVES
 * --------------------------------
 */
typedef struct clipMap_s {
	char                    name[MAX_QPATH];
	int                     numStaticModels;
	struct cmStaticModel_t *staticModels;
	int                     numMaterials;
	dmaterial_t            *materials;
	int                     numBrushSides;
	cbrushside_t           *brushsides;
	int                     numPlanes;
	cplane_t               *planes;
	int                     numNodes;
	cNode_t                *nodes;
	int                     numLeafs;
	cLeaf_t                *leafs;
	int                     numLeafBrushes;
	int                    *leafbrushes;
	int                     numLeafSurfaces;
	int                    *leafsurfaces;
	int                     numSubModels;
	cmodel_t               *cmodels;
	int                     numBrushes;
	cbrush_t               *brushes;
	int                     numClusters;
	int                     clusterBytes;
	byte                   *visibility;
	qboolean                vised;
	int                     numEntityChars;
	char                   *entityString;
	int                     numAreas;
	cArea_t                *areas;
	int                    *areaPortals;
	int                     numPatches;
	cPatch_t               *patches;
	int                     floodvalid;
	int                     checkcount;
	float                   worldMins[3];
	float                   worldMaxs[3];
	cbrush_t               *box_brush;
	cmodel_t                box_model;
	worldSector_t           sectors;
	worldSector_t          *freeSectors;
	worldSector_t           listHeadNull;
	worldSector_t           pool[CM_MAX_WORLD_SECTORS];
} clipMap_t;

extern clipMap_t        cm;
extern byte             *cmod_base;
extern cvar_t           *cm_noCurves;
extern cvar_t           *cm_playerCurveClip;

#define cm_mapName          cm.name
#define cm_numStaticModels  cm.numStaticModels
#define cm_staticModels     cm.staticModels
#define cm_numMaterials     cm.numMaterials
#define cm_materials        cm.materials
#define cm_numBrushSides    cm.numBrushSides
#define cm_brushsides       cm.brushsides
#define cm_numPlanes        cm.numPlanes
#define cm_planes           cm.planes
#define cm_numNodes         cm.numNodes
#define cm_nodes            cm.nodes
#define cm_numLeafs         cm.numLeafs
#define cm_leafs            cm.leafs
#define cm_numLeafBrushes   cm.numLeafBrushes
#define cm_leafbrushes      cm.leafbrushes
#define cm_numLeafSurfaces  cm.numLeafSurfaces
#define cm_leafsurfaces     cm.leafsurfaces
#define cm_numSubModels     cm.numSubModels
#define cm_cmodels          cm.cmodels
#define cm_numBrushes       cm.numBrushes
#define cm_brushes          cm.brushes
#define cm_numClusters      cm.numClusters
#define cm_clusterBytes     cm.clusterBytes
#define cm_visibility       cm.visibility
#define cm_vised            cm.vised
#define cm_entityStringLen  cm.numEntityChars
#define cm_entityString     cm.entityString
#define cm_numAreas         cm.numAreas
#define cm_areas            cm.areas
#define cm_areaPortals      cm.areaPortals
#define cm_numPatches       cm.numPatches
#define cm_patches          cm.patches
#define cm_floodvalid       cm.floodvalid
#define cm_checkcount       cm.checkcount
#define sv_worldMinsX       cm.worldMins[0]
#define sv_worldMinsY       cm.worldMins[1]
#define sv_worldMinsZ       cm.worldMins[2]
#define sv_worldMaxsX       cm.worldMaxs[0]
#define sv_worldMaxsY       cm.worldMaxs[1]
#define sv_worldMaxsZ       cm.worldMaxs[2]
#define box_brush           cm.box_brush
#define cm_boxModel         cm.box_model

/* cm_load.c */
void CM_LoadMap( const char *name, qboolean clientload, int *checksum );
#ifdef DECL_ORDER_CM_LOAD	/* decl order: cm_load.c */
void CMod_LoadShaders( lump_t *l );
void CM_FreeLump_m( void );
clipHandle_t CM_InlineModel( int index );
clipHandle_t CM_TempBoxModel( const vec3_t mins, const vec3_t maxs, int contents, qboolean capsule );
int CM_SetTempBoxModelContents( void );
void CM_ModelBounds( clipHandle_t model, vec3_t mins, vec3_t maxs );
int CM_NumClusters( void );
int CM_NumInlineModels( void );
const char *CM_EntityString( void );
int CM_LeafCluster( int leafnum );
int CM_LeafArea( int leafnum );
__attribute__(( noinline )) cmodel_t *CM_ClipHandleToModel( clipHandle_t handle );
void CM_InitBoxHull( void );
#endif	/* decl order: cm_load.c */
cmodel_t *CM_ClipHandleToModel( clipHandle_t handle );
clipHandle_t CM_InlineModel( int index );
int CM_NumClusters( void );
int CM_NumInlineModels( void );
const char *CM_EntityString( void );
int CM_LeafCluster( int leafnum );
int CM_LeafArea( int leafnum );
void CM_InitBoxHull( void );
clipHandle_t CM_TempBoxModel( const vec3_t mins, const vec3_t maxs,
							  int contents, qboolean capsule );
int CM_SetTempBoxModelContents( void );
void CM_ModelBounds( clipHandle_t model, vec3_t mins, vec3_t maxs );

/* cm_test.c */
#ifdef DECL_ORDER_CM_TEST	/* decl order: cm_test.c */
int CM_TransformedPointContents( const vec3_t p, clipHandle_t model, const vec3_t origin, const vec3_t angles );
byte *CM_ClusterPVS( int cluster );
int CM_PointLeafnum( const vec3_t p );
int CM_BoxLeafnums( const vec3_t mins, const vec3_t maxs, int *list, int listsize, int *lastLeaf );
void CM_ChangeAreaPortalState( int area1, int area2, qboolean open );
qboolean CM_AreasConnected( int area1, int area2 );
int CM_BoxBrushes( const vec3_t mins, const vec3_t maxs, cbrush_t **list, int listsize );
void CM_StoreLeafs( leafList_t *ll, int nodenum );
void CM_StoreBrushes( leafList_t *ll, int nodenum );
void CM_BoxLeafnums_r( leafList_t *ll, int nodenum );
int CM_PointLeafnum_r( const vec3_t p, int num );
void CM_FloodArea_r( int areaNum, int floodnum );
#endif	/* decl order: cm_test.c */
int CM_PointLeafnum_r( const vec3_t p, int num );
int CM_PointLeafnum( const vec3_t p );
void CM_StoreLeafs( leafList_t *ll, int nodenum );
void CM_StoreBrushes( leafList_t *ll, int nodenum );
void CM_BoxLeafnums_r( leafList_t *ll, int nodenum );
int CM_BoxLeafnums( const vec3_t mins, const vec3_t maxs,
					int *list, int listsize, int *lastLeaf );
int CM_BoxBrushes( const vec3_t mins, const vec3_t maxs,
				   cbrush_t **list, int listsize );
int CM_PointContents( const vec3_t p, clipHandle_t model );
int CM_TransformedPointContents( const vec3_t p, clipHandle_t model,
								 const vec3_t origin, const vec3_t angles );
byte *CM_ClusterPVS( int cluster );
void CM_FloodArea_r( int areaNum, int floodnum );
void CM_FloodAreaConnections( void );
void CM_ChangeAreaPortalState( int area1, int area2, qboolean open );
qboolean CM_AreasConnected( int area1, int area2 );

/* cm_patch.c / cm_terrain.c -- the two collide builders.
  */
patchCollide_t *CM_GeneratePatchCollide( int width, int height, int maxError,
										 const vec3_t *points, vec3_t *bounds );
void *CM_GenerateTerrainCollide( int numIndexes, const short *indexes,
								 int numVerts, const vec3_t *points,
								 vec3_t *bounds );

/* cm_world.c */
void CM_ClearWorld( void );
qboolean CM_TraceBox( const vec3_t start, const vec3_t end,
					  const vec3_t mins, const vec3_t maxs, float fraction );

/* cm_staticmodel.c */
void CM_LoadStaticModels( void );

/* universal/com_math.c */
#ifndef GAMEDLL
int BoxOnPlaneSide( const vec3_t emins, const vec3_t emaxs, cplane_t *p );
#endif

/* universal/com_memory_core.c */
void *Hunk_AllocAlignInternal( int size, int align );

#endif  /* __CM_LOCAL_H__ */
