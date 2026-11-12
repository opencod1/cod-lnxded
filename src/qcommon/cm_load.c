#define DECL_ORDER_CM_LOAD	/* decl order */
#include "cm_local.h"

extern qboolean FS_MakeReadOnly( const char *path, qboolean readOnly );
extern void Sys_LoadingKeepAlive( void );
extern void __cdecl Z_FreeInternal( void *block );

clipMap_t cm;
byte *cmod_base;

cvar_t *cm_noCurves;
cvar_t *cm_playerCurveClip;

static unsigned int cm_lastChecksum;

static void *cm_lumpData;

#define CM_LittleLong( x )  LittleLong( x )

typedef struct {
	int planeNum;
	int children[2];
	int mins[3];
	int maxs[3];
} dnode_t;

typedef struct {
	float normal[3];
	float dist;
} dplane_t;

void CMod_LoadShaders( lump_t *l ) {
	dmaterial_t *in;
	int count;

	in = (dmaterial_t *)( cmod_base + l->fileofs );
	if ( l->filelen % sizeof( dmaterial_t ) ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadShaders: funny lump size" );
	}
	count = l->filelen / sizeof( dmaterial_t );
	if ( count < 1 ) {
		Com_Error( ERR_DROP, "\x15" "Map with no shaders" );
	}

	cm_materials = (dmaterial_t *)Hunk_AllocInternal(
		( count + 1 ) * sizeof( dmaterial_t ) ) + 1;
	cm_numMaterials = count;

	Com_Memcpy( cm_materials, in, count * sizeof( dmaterial_t ) );
	if ( LittleLong( 1 ) != 1 ) {
		dmaterial_t *out;
		int i;

		out = cm_materials;
		for ( i = 0; i < count; i++, out++ ) {
			out->contentFlags = LittleLong( out->contentFlags );
			out->surfaceFlags = LittleLong( out->surfaceFlags );
		}
	}
}

typedef struct {
	float mins[3], maxs[3];
	int unknown[2];
	int firstSurface, numSurfaces;
	int firstBrush, numBrushes;
} dmodel_t;

static void CMod_LoadSubmodels( lump_t *l ) {
	const dmodel_t *in;
	cmodel_t *out;
	int *indexes;
	int count, i, j, n;

	in = (const dmodel_t *)( cmod_base + l->fileofs );
	if ( (unsigned int)l->filelen % 48 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadSubmodels: funny lump size" );
	}
	count = (unsigned int)l->filelen / 48;
	if ( count < 1 ) {
		Com_Error( ERR_DROP, "\x15" "Map with no models" );
	}

	cm_cmodels = (cmodel_t *)Hunk_AllocInternal( count * sizeof( cmodel_t ) );
	cm_numSubModels = count;

	if ( count > MAX_SUBMODELS ) {
		Com_Error( ERR_DROP, "\x15" "MAX_SUBMODELS exceeded" );
	}

	for ( i = 0; i < count; i++, in++ ) {
		out = &cm_cmodels[i];

		for ( j = 0; j < 3; j++ ) {
			out->mins[j] = in->mins[j] - 1.0f;
			out->maxs[j] = in->maxs[j] + 1.0f;
		}

		if ( i == 0 ) {
			continue;
		}

		n = in->numBrushes;
		out->leaf.numLeafBrushes = (unsigned short)n;
		if ( out->leaf.numLeafBrushes != n ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadSubmodels: numLeafBrushes exceeded" );
		}

		indexes = (int *)Hunk_AllocInternal( n * sizeof( int ) );
		out->leaf.firstLeafBrush = indexes - cm_leafbrushes;
		for ( j = 0; j < n; j++ ) {
			indexes[j] = in->firstBrush + j;
		}

		j = in->numSurfaces;
		out->leaf.numLeafSurfaces = (unsigned short)j;
		if ( out->leaf.numLeafSurfaces != j ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadSubmodels: numLeafSurfaces exceeded" );
		}
		j = in->firstSurface;
		out->leaf.firstLeafSurface = (unsigned short)j;
		if ( out->leaf.firstLeafSurface != j ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadSubmodels: firstLeafSurface exceeded" );
		}
	}
}

static void CMod_LoadNodes( lump_t *l ) {
	const dnode_t *in;
	cNode_t *out;
	int count, i, j, child;

	in = (const dnode_t *)( cmod_base + l->fileofs );
	if ( (unsigned int)l->filelen % 36 ) {
		Com_Error( ERR_DROP, "\x15" "MOD_LoadBmodel: funny lump size" );
	}
	count = (unsigned int)l->filelen / 36;
	if ( count < 1 ) {
		Com_Error( ERR_DROP, "\x15" "Map has no nodes" );
	}

	cm_nodes = (cNode_t *)Hunk_AllocInternal( count * sizeof( cNode_t ) );
	cm_numNodes = count;

	out = cm_nodes;
	for ( i = 0; i < count; i++, out++, in++ ) {
		out->plane = cm_planes + in->planeNum;
		for ( j = 0; j < 2; j++ ) {
			child = in->children[j];
			out->children[j] = (short)child;
			if ( out->children[j] != child ) {
				Com_Error( ERR_DROP, "\x15" "CMod_LoadNodes: children exceeded" );
			}
		}
	}
}

typedef struct {
	int contents;
	float bounds[2][3];
	int numSides;
	cbrushside_t *sides;
	int checkcount;
	short axialMaterialNum[2][3];
} cbrushBounds_t;

static void CMod_LoadBrushes( lump_t *brushLump, lump_t *sidesLump ) {
	const short *in;
	const int *sideIn;
	cbrush_t *out;
	cbrushside_t *side;
	int i;
	int numBrushes, numSides;
	int axis, end, materialNum;

	in = (const short *)( cmod_base + brushLump->fileofs );
	if ( brushLump->filelen & 3 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: funny lump size" );
	}
	numBrushes = (unsigned int)brushLump->filelen >> 2;

	sideIn = (const int *)( cmod_base + sidesLump->fileofs );
	if ( sidesLump->filelen & 7 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: funny lump size" );
	}

	numSides = ( (unsigned int)sidesLump->filelen >> 3 ) - 6 * numBrushes;
	if ( numSides < 0 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: bad side count" );
	}

	cm_brushsides = numSides ? (cbrushside_t *)Hunk_AllocInternal(
		numSides * sizeof( cbrushside_t ) ) : NULL;
	cm_numBrushSides = numSides;
	side = cm_brushsides;

	cm_brushes = (cbrush_t *)Hunk_AllocInternal(
		( numBrushes + 1 ) * sizeof( cbrush_t ) );
	cm_numBrushes = numBrushes;

	out = cm_brushes;

	for ( i = 0; i < numBrushes; i++, out++, in += 2 ) {
		out->numSides = in[0] - 6;
		if ( out->numSides < 0 ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: brush has less than 6 sides" );
		}
		out->sides = out->numSides ? side : NULL;

		for ( axis = 0; axis < 3; axis++ ) {
			for ( end = 0; end < 2; end++, sideIn += 2 ) {
				( (cbrushBounds_t *)out )->bounds[end][axis] = *(const float *)&sideIn[0];

				materialNum = sideIn[1];
				if ( materialNum < 0 || materialNum >= cm_numMaterials ) {
					Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: bad shaderNum: %i",
							   materialNum );
				}
				out->axialMaterialNum[end][axis] = (short)materialNum;
				if ( out->axialMaterialNum[end][axis] != materialNum ) {
					Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: axialShaderNum exceeded" );
				}
			}
		}

		{
			for ( axis = 0; axis < out->numSides; axis++, sideIn += 2, side++ ) {
				side->plane = cm_planes + sideIn[0];
				side->materialNum = sideIn[1];
				if ( side->materialNum < 0 || side->materialNum >= cm_numMaterials ) {
					Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: bad shaderNum: %i",
							   side->materialNum );
				}
			}
		}

		materialNum = in[1];
		if ( materialNum < 0 || materialNum >= cm_numMaterials ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadBrushes: bad shaderNum: %i", materialNum );
		}
		out->contents = cm_materials[materialNum].contentFlags & 0xDFFF7FFB;
	}
}

static void CMod_LoadLeafs( lump_t *l ) {
	int i;
	cLeaf_t *out;
	const int *in;
	int count;
	int cellValue, clusterValue, areaValue, brushCountValue, firstSurfaceValue, surfaceCountValue;

	in = (const int *)( cmod_base + l->fileofs );
	if ( (unsigned int)l->filelen % 36 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafs: funny lump size" );
	}
	count = (unsigned int)l->filelen / 36;
	if ( count < 1 ) {
		Com_Error( ERR_DROP, "\x15" "Map with no leafs" );
	}

	cm_leafs = (cLeaf_t *)Hunk_AllocInternal( count * sizeof( cLeaf_t ) );
	cm_numLeafs = count;

	out = cm_leafs;
	for ( i = 0; i < count; i++, in += 9, out++ ) {
		cellValue = in[6];
		out->cellnum = (short)cellValue;
		if ( out->cellnum != cellValue ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafs: cellnum exceeded" );
		}
		clusterValue = in[0];
		out->cluster = (short)clusterValue;
		if ( out->cluster != clusterValue ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafs: cluster exceeded" );
		}
		areaValue = in[1];
		out->area = (short)areaValue;
		if ( out->area != areaValue ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafs: area exceeded" );
		}
		out->firstLeafBrush = in[4];
		brushCountValue = in[5];
		out->numLeafBrushes = (unsigned short)brushCountValue;
		if ( out->numLeafBrushes != brushCountValue ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafs: numLeafBrushes exceeded" );
		}
		firstSurfaceValue = in[2];
		out->firstLeafSurface = (unsigned short)firstSurfaceValue;
		if ( out->firstLeafSurface != firstSurfaceValue ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafs: firstLeafSurface exceeded" );
		}
		surfaceCountValue = in[3];
		out->numLeafSurfaces = (unsigned short)surfaceCountValue;
		if ( out->numLeafSurfaces != surfaceCountValue ) {
			Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafs: numLeafSurfaces exceeded" );
		}

		if ( clusterValue >= cm_numClusters ) {
			cm_numClusters = clusterValue + 1;
		}
		if ( areaValue >= cm_numAreas ) {
			cm_numAreas = areaValue + 1;
		}
	}

	cm_areas = (cArea_t *)Hunk_AllocInternal(
		cm_numAreas * sizeof( cArea_t ) );
	cm_areaPortals = (int *)Hunk_AllocInternal(
		cm_numAreas * cm_numAreas * sizeof( int ) );
}

static void CMod_LoadPlanes( lump_t *l ) {
	int i, j;
	cplane_t *out;
	const dplane_t *in;
	int count;
	byte bits;

	in = (const dplane_t *)( cmod_base + l->fileofs );
	if ( l->filelen & 15 ) {
		Com_Error( ERR_DROP, "\x15" "MOD_LoadBmodel: funny lump size" );
	}
	count = (unsigned int)l->filelen >> 4;
	if ( count < 1 ) {
		Com_Error( ERR_DROP, "\x15" "Map with no planes" );
	}

	cm_planes = (cplane_t *)Hunk_AllocInternal( count * sizeof( cplane_t ) );
	cm_numPlanes = count;

	out = cm_planes;
	for ( i = 0; i < count; i++, in++, out++ ) {
		bits = 0;
		for ( j = 0; j < 3; j++ ) {
			out->normal[j] = in->normal[j];
			if ( out->normal[j] < 0 ) {
				bits |= 1 << j;
			}
		}

		out->dist = in->dist;
		out->type = ( out->normal[0] == 1.0 ? 0 : ( out->normal[1] == 1.0 ? 1 : ( out->normal[2] == 1.0 ? 2 : 3 ) ) );
		out->signbits = bits;
	}
}

static void CMod_LoadLeafBrushes( lump_t *l ) {
	const int *in;
	int *out;
	int count, i;

	in = (const int *)( cmod_base + l->fileofs );
	if ( l->filelen & 3 ) {
		Com_Error( ERR_DROP, "\x15" "MOD_LoadBmodel: funny lump size" );
	}
	count = (unsigned int)l->filelen >> 2;

	cm_leafbrushes = (int *)Hunk_AllocInternal( count * sizeof( int ) + sizeof( int ) );
	cm_numLeafBrushes = count;

	out = cm_leafbrushes;
	for ( i = 0; i < count; i++, in++, out++ ) {
		*out = *in;
	}
}

static void CMod_LoadLeafSurfaces( lump_t *l ) {
	const int *in;
	int *out;
	int count, i;

	in = (const int *)( cmod_base + l->fileofs );
	if ( l->filelen & 3 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafSurfaces: funny lump size" );
	}
	count = (unsigned int)l->filelen >> 2;

	cm_leafsurfaces = (int *)Hunk_AllocInternal( count * sizeof( int ) );
	cm_numLeafSurfaces = count;

	out = cm_leafsurfaces;
	for ( i = 0; i < count; i++, in++, out++ ) {
		*out = *in;
	}
}

static __inline short CM_LittleShort( short l ) {
	return l;
}

#define MAX_TERRAIN_VERTS       0x2000
#define MAX_TERRAIN_INDEXES     0xC000

static void CMod_LoadLeafCurvesAndTerrain( lump_t *surfLump, lump_t *vertLump,
										   lump_t *indexLump ) {
	const dcollisionsurface_t *in;
	const float *verts;
	const short *indexes;
	cPatch_t *out;
	int count, i, j, n;
	vec3_t points[MAX_TERRAIN_VERTS];
	short heightIndexes[MAX_TERRAIN_INDEXES];

	in = (const dcollisionsurface_t *)( cmod_base + surfLump->fileofs );
	if ( surfLump->filelen & 15 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: funny lump size" );
	}
	count = (unsigned int)surfLump->filelen >> 4;

	verts = (const float *)( cmod_base + vertLump->fileofs );
	if ( (unsigned int)vertLump->filelen % 12 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: funny lump size" );
	}

	indexes = (const short *)( cmod_base + indexLump->fileofs );
	if ( indexLump->filelen & 1 ) {
		Com_Error( ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: funny lump size" );
	}

	cm_numPatches = count;
	cm_patches = (cPatch_t *)Hunk_AllocInternal( cm_numPatches * sizeof( cPatch_t ) );

	out = cm_patches;
	for ( i = 0; i < count; i++, in++, out++ ) {
		int materialNum;

		materialNum = CM_LittleShort( in->materialIndex );
		out->checkcount = 0;
		out->materialNum = materialNum;
		out->contents = cm_materials[materialNum].contentFlags;

		if ( in->isTerrain ) {
			const float *src;
			int numVerts;
			int numIndexes;

			n = numVerts = CM_LittleShort( in->a );
			if ( (unsigned int)n > MAX_TERRAIN_VERTS ) {
				Com_Error( ERR_DROP,
						   "\x15" "CMod_LoadLeafpatchesAndTerrain: more than %i verts in terrain\n",
						   MAX_TERRAIN_VERTS );
			}
			src = verts + 3 * LittleLong( in->firstIndex );
			for ( j = 0; j < n; j++, src += 3 ) {
				points[j][0] = LittleFloat( src[0] );
				points[j][1] = LittleFloat( src[1] );
				points[j][2] = LittleFloat( src[2] );
			}

			numIndexes = CM_LittleShort( in->b );
			if ( (unsigned int)numIndexes > MAX_TERRAIN_INDEXES ) {
				Com_Error( ERR_DROP,
						   "\x15" "CMod_LoadLeafpatchesAndTerrain: more than %i indexes in terrain\n",
						   MAX_TERRAIN_INDEXES );
			}
			{
				const short *isrc = indexes + LittleLong( in->secondIndex );
				for ( j = 0; j < numIndexes; j++, isrc++ ) {
					heightIndexes[j] = CM_LittleShort( *isrc );
				}
			}

			out->pc = NULL;
			out->tc = CM_GenerateTerrainCollide( numIndexes, heightIndexes,
												 numVerts, points,
												 &out->mins );
		} else {
			const float *src;
			int width, height;

			width = CM_LittleShort( in->a );
			height = CM_LittleShort( in->b );
			n = width * height;
			if ( (unsigned int)n > MAX_TERRAIN_VERTS ) {
				Com_Error( ERR_DROP,
						   "\x15" "CMod_LoadLeafpatchesAndTerrain: more than %i verts in curve\n",
						   MAX_TERRAIN_VERTS );
			}
			src = verts + 3 * LittleLong( in->secondIndex );
			for ( j = 0; j < n; j++, src += 3 ) {
				points[j][0] = LittleFloat( src[0] );
				points[j][1] = LittleFloat( src[1] );
				points[j][2] = LittleFloat( src[2] );
			}

			out->pc = CM_GeneratePatchCollide( width, height, LittleLong( in->firstIndex ),
												   points, &out->mins );
			out->tc = NULL;
		}

		if ( ( count & 3 ) == 3 ) {
			Sys_LoadingKeepAlive();
		}
	}
}

static void CMod_LoadEntityString( lump_t *l ) {
	cm_entityString = (char *)Hunk_AllocInternal( l->filelen );
	cm_entityStringLen = l->filelen;
	Com_Memcpy( cm_entityString, cmod_base + l->fileofs, l->filelen );
}

static void CMod_LoadVisibility( lump_t *l ) {
	const int *in;
	unsigned int len;

	len = l->filelen;
	if ( !len ) {
		cm_clusterBytes = ( cm_numClusters + 31 ) & ~31;
		cm_visibility = (byte *)Hunk_AllocInternal( cm_clusterBytes );
		Com_Memset( cm_visibility, 255, cm_clusterBytes );
		return;
	}

	in = (const int *)( cmod_base + l->fileofs );
	cm_vised = qtrue;
	cm_visibility = (byte *)Hunk_AllocInternal( len );
	cm_numClusters = CM_LittleLong( in[0] );
	cm_clusterBytes = CM_LittleLong( in[1] );
	Com_Memcpy( cm_visibility, in + 2, len - 8 );
}

void CM_LoadMap( const char *name, qboolean clientload, int *checksum ) {
	dheader_t header;
	char mapName[MAX_QPATH];
	void *buf;
	int length;
	int i;

	if ( !name || !name[0] ) {
		Com_Error( ERR_DROP, "\x15" "CM_LoadMap: NULL name" );
	}

	Q_strncpyz( mapName, name, sizeof( mapName ) );

	cm_noCurves = Cvar_Get( "cm_noCurves", "0", CVAR_CHEAT );
	cm_playerCurveClip = Cvar_Get( "cm_playerCurveClip", "1", CVAR_CHEAT | CVAR_ARCHIVE );

	Com_DPrintf( "CM_LoadMap( %s, %i )\n", mapName, clientload );

	if ( clientload && com_sv_running->integer ) {
		*checksum = cm_lastChecksum;
		return;
	}

	Com_Memset( &cm, 0, sizeof(cm) );

	length = FS_ReadFile( mapName, &buf );
	if ( !buf ) {
		Com_Error( ERR_DROP, va( "EXE_ERR_COULDNT_LOAD\x15%s", mapName ) );
	}

	cm_lastChecksum = Com_BlockChecksum( buf, length );
	*checksum = cm_lastChecksum;

	header = *(dheader_t *)buf;
	for ( i = 0; i < sizeof( dheader_t ) / 4; i++ ) {
		( (int *)&header )[i] = CM_LittleLong( ( (int *)&header )[i] );
	}

	if ( header.version != CM_BSP_VERSION ) {
		Com_Error( ERR_DROP, va(
			"EXE_ERR_WRONG_MAP_VERSION_NUM\x15%s\x15(%i \x14" "EXE_ERR_SHOULD_BE\x15 %i)",
			mapName, header.version, CM_BSP_VERSION ) );
	}

	cmod_base = (byte *)buf;

	CMod_LoadShaders( &header.lumps[LUMP_MATERIALS] );
	CMod_LoadPlanes( &header.lumps[LUMP_PLANES] );
	CMod_LoadBrushes( &header.lumps[LUMP_BRUSHES], &header.lumps[LUMP_BRUSHSIDES] );
	CMod_LoadNodes( &header.lumps[LUMP_NODES] );
	CMod_LoadLeafs( &header.lumps[LUMP_LEAFS] );
	CMod_LoadLeafBrushes( &header.lumps[LUMP_LEAFBRUSHES] );
	CMod_LoadLeafSurfaces( &header.lumps[LUMP_LEAFSURFACES] );
	CMod_LoadLeafCurvesAndTerrain( &header.lumps[LUMP_LEAFSURFACES_D],
								   &header.lumps[LUMP_COLLISIONVERTS],
								   &header.lumps[LUMP_COLLISIONINDEX] );
	CMod_LoadSubmodels( &header.lumps[LUMP_MODELS] );
	CMod_LoadVisibility( &header.lumps[LUMP_VISIBILITY] );
	CMod_LoadEntityString( &header.lumps[LUMP_ENTITIES] );

	FS_FreeFile( buf );

	CM_InitBoxHull();
	CM_FloodAreaConnections();
	CM_ClearWorld();
	CM_LoadStaticModels();

	if ( !clientload ) {
		Q_strncpyz( cm_mapName, mapName, sizeof( cm_mapName ) );
	}
}

void CM_SaveLump( int lump, const void *data, int length, unsigned int *checksum ) {
	dheader_t header;
	void *buf;
	byte *out;
	qboolean wasReadOnly;
	int ofs, i;

	FS_ReadFile( cm_mapName, &buf );
	if ( !buf ) {
		Com_Error( ERR_DROP, va( "EXE_ERR_COULDNT_LOAD\x15%s", cm_mapName ) );
	}

	header = *(dheader_t *)buf;
	for(i=0;i<sizeof(dheader_t)/4;i++){ ((int *)&header)[i]=CM_LittleLong(((int *)&header)[i]); }

	ofs = CM_HEADER_SIZE;
	for ( i = 0; i < CM_LUMPS; i++ ) {
		if ( i == lump ) {
			header.lumps[i].filelen = length;
		}
		ofs += ( header.lumps[i].filelen + 3 ) & ~3;
	}

	out = (byte *)Z_MallocInternal( ofs );

	ofs = CM_HEADER_SIZE;
	for ( i = 0; i < CM_LUMPS; i++ ) {
		if ( header.lumps[i].filelen ) {
			Com_Memcpy( out + ofs, i != lump ? (const byte *)buf + header.lumps[i].fileofs : data,
						header.lumps[i].filelen );
		}
		header.lumps[i].fileofs = ofs;
		ofs += ( header.lumps[i].filelen + 3 ) & ~3;
	}

	for(i=0;i<sizeof(dheader_t)/4;i++){ ((int *)&header)[i]=CM_LittleLong(((int *)&header)[i]); }
	Com_Memcpy( out, &header, CM_HEADER_SIZE );

	wasReadOnly = FS_MakeReadOnly( cm_mapName, qfalse );
	FS_WriteFile( cm_mapName, out, ofs );

	if ( wasReadOnly ) {
		FS_MakeReadOnly( cm_mapName, qtrue );
	}

	if ( checksum ) {
		*checksum = Com_BlockChecksum( out, ofs );
	}

	Z_FreeInternal( out );
	FS_FreeFile( buf );
}

int CM_LoadLump_m( int lump, void **data ) {
	dheader_t header;
	fileHandle_t f;
	int len;
	int i;

	FS_FOpenFileRead( cm_mapName, &f, qfalse );
	if ( !f ) {
		Com_Error( ERR_DROP, va( "EXE_ERR_COULDNT_LOAD\x15%s", cm_mapName ) );
	}

	FS_Read( &header, CM_HEADER_SIZE, f );
	for ( i = 0; i < sizeof( dheader_t ) / 4; i++ ) {
		( (int *)&header )[i] = CM_LittleLong( ( (int *)&header )[i] );
	}

	len = header.lumps[lump].filelen;
	if ( !len ) {
		FS_FCloseFile( f );
		return 0;
	}

	FS_Seek( f, header.lumps[lump].fileofs - CM_HEADER_SIZE, FS_SEEK_CUR );
	cm_lumpData = Hunk_AllocateTempMemoryInternal( len );
	FS_Read( cm_lumpData, len, f );
	FS_FCloseFile( f );

	*data = cm_lumpData;
	return len;
}

extern void Hunk_FreeTempMemory( void *buf );

void CM_FreeLump_m( void ) {
	Hunk_FreeTempMemory( cm_lumpData );
}

__declspec(noinline) cmodel_t *CM_ClipHandleToModel( clipHandle_t handle ) {
	if ( handle < 0 ) {
		Com_Error( ERR_DROP, "\x15" "CM_ClipHandleToModel: bad handle %i", handle );
	}
	if ( handle < cm_numSubModels ) {
		return &cm_cmodels[handle];
	}
	if ( handle == BOX_MODEL_HANDLE || handle == CAPSULE_MODEL_HANDLE ) {
		return &cm_boxModel;
	}
	if ( handle < MAX_SUBMODELS ) {
		Com_Error( ERR_DROP, "\x15" "CM_ClipHandleToModel: bad handle %i < %i < %i",
				   cm_numSubModels, handle, MAX_SUBMODELS );
	}
	Com_Error( ERR_DROP, "\x15" "CM_ClipHandleToModel: bad handle %i",
			   handle + MAX_SUBMODELS );

	return NULL;
}

clipHandle_t CM_InlineModel( int index ) {
	if ( index < 0 || index >= cm_numSubModels ) {
		Com_Error( ERR_DROP, "\x15" "CM_InlineModel: bad number" );
	}
	return index;
}

int CM_NumClusters( void ) {
	return cm_numClusters;
}

int CM_NumInlineModels( void ) {
	return cm_numSubModels;
}

const char *CM_EntityString( void ) {
	return cm_entityString;
}

int CM_LeafCluster( int leafnum ) {
	return cm_leafs[leafnum].cluster;
}

int CM_LeafArea( int leafnum ) {
	return cm_leafs[leafnum].area;
}

void CM_InitBoxHull( void ) {
	int i;

	box_brush = &cm_brushes[cm_numBrushes];
	box_brush->numSides = 0;
	box_brush->sides = NULL;
	box_brush->contents = -1;
	box_brush->axialMaterialNum[0][0] = -1;
	box_brush->axialMaterialNum[0][1] = -1;
	box_brush->axialMaterialNum[0][2] = -1;
	box_brush->axialMaterialNum[1][0] = -1;
	box_brush->axialMaterialNum[1][1] = -1;
	box_brush->axialMaterialNum[1][2] = -1;

	cm_boxModel.leaf.numLeafBrushes = 1;
	cm_boxModel.leaf.firstLeafBrush = cm_numLeafBrushes;
	cm_leafbrushes[cm_numLeafBrushes] = cm_numBrushes;
}

clipHandle_t CM_TempBoxModel( const vec3_t mins, const vec3_t maxs,
							  int contents, qboolean capsule ) {
	VectorCopy( mins, cm_boxModel.mins );
	VectorCopy( maxs, cm_boxModel.maxs );

	VectorCopy( mins, box_brush->mins );
	VectorCopy( maxs, box_brush->maxs );
	box_brush->contents = contents;

	if ( capsule ) {
		return CAPSULE_MODEL_HANDLE;
	}
	return BOX_MODEL_HANDLE;
}

int CM_SetTempBoxModelContents( void ) {
	return box_brush->contents;
}

void CM_ModelBounds( clipHandle_t model, vec3_t mins, vec3_t maxs ) {
	cmodel_t *cmod;

	cmod = CM_ClipHandleToModel( model );
	VectorCopy( cmod->mins, mins );
	VectorCopy( cmod->maxs, maxs );
}
