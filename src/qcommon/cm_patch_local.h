/*
 * ---------------------------------------------------------------------------
 * EVIDENCE
 * ---------------------------------------------------------------------------
 *
 *  2. opencoduo (coduo-server-master/dedicated-engine/src/physics_collision/
 *     cm_terrain_private.h) asserts exactly these three shapes at exactly
 *     these sizes, field by field, against the CoD:UO Linux binary.  UO is the
 *     same engine revision and loads CoD1 .bsp files, so the in-memory
 *     collision records are necessarily the same shape.
 *
 *  3. The CoD 1.1 access WIDTHS and OFFSETS:
 *
 *     The three arrays are dword-wide at every site observed; borderInward and
 *     borderNoAdjust are qboolean (int), not byte.  CM_PositionTestInPatchCollide
 *     steps borderInward by 4 (`v12 += 4`), which settles it.
 */

#ifndef __CM_PATCH_LOCAL_H__
#define __CM_PATCH_LOCAL_H__

#include "qcommon.h"

typedef struct patchPlane_t
{
	float plane[4];
	int signbits;
} patchPlane_t;

#define MAX_PATCH_PLANES        4096    /* CM_FindPlane2's overflow guard */
#define MAX_FACET_BORDERS       26      /* borderPlanes[] bound; 26*4 = 104 */

typedef struct facet_s
{
	int surfacePlane;
	int numBorders;
	int borderPlanes[MAX_FACET_BORDERS];
	qboolean borderInward[MAX_FACET_BORDERS];
	qboolean borderNoAdjust[MAX_FACET_BORDERS];
} facet_t;                                      /*  =0x140 */

typedef struct patchCollide_s
{
	int numPlanes;
	patchPlane_t    *planes;
	int numFacets;
	facet_t         *facets;
} patchCollide_t;                   /*  =0x10 */

#endif  /* __CM_PATCH_LOCAL_H__ */
