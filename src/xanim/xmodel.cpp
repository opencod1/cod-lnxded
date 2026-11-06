#ifdef __cplusplus
extern "C" {
#endif

#include <malloc.h>

#include "../qcommon/qcommon.h"
#include "../qcommon/vc7_compat.h"

extern int currentPos;   /* script/scr_tempmemory.cpp: the script temp-memory cursor */
extern char *scrSave_readPos;   /* script/scr_variable.cpp: the save-game read cursor */
#include "xanim_local.h"

extern void *FS_GetDataForFile( const char *dir, const char *name, const char *ext );
extern void *Hunk_ReallocateTempMemory( int size );
float FloatNoSwap( float f );
extern unsigned short SL_GetStringOfLen( const char *text, unsigned char user,
                                         unsigned int size, int type );
extern void SL_FreeString( unsigned short handle, const char *text, unsigned int size );
extern void WriteString( unsigned short id );
extern void  __cdecl XAnimCalcRelDeltaParts( float *result, int parts, float weight,
                                 float time0, float time1 );
extern float * __cdecl XAnimCalcAbsDeltaParts( float *result, unsigned short *parts,
                                   float weight, float time );
extern int  __cdecl XAnimFreeInfo( unsigned short handle );
extern int  __cdecl XAnimGetNextNotifyTime( int entry, int node, float time );
struct XAnimInfo_s;
struct XModelSurfsData_s;
extern void __cdecl XAnimClearServerNotify( struct XAnimInfo_s *node );
extern void __cdecl XAnimDisplay( void *tree, int nodeIndex, int depth );
extern void __cdecl XAnimCalcTreeDelta_m( void *tree, int nodeIndex, float weight,
                                float *delta, int isFirst, int isChild );
extern void __cdecl XModelOptimize( struct XModelSurfsData_s *modelSurfs, void *(*alloc)( int size ) );

typedef struct XModelPartNameTable_s
{
    short           count;
    unsigned short  handles[1];
} XModelPartNameTable;

typedef struct XModelPartNameTableSlot_s
{
    XModelPartNameTable *partNameTable;
    unsigned char   parentPartDeltas[4];
} XModelPartNameTableSlot;

typedef struct XModelPartColl_s
{
    float           mins[3];
    float           maxs[3];
    float           center[3];
    float           radiusSq;
} XModelPartColl;

typedef struct XModelPartsData_s
{
    XModelPartNameTableSlot *partNameTableSlot;
    short           rootPartCount;
    short           pad06;
    XModelPartColl *partCollisions;
    short         (*baseRotations)[4];
    float         (*baseTranslations)[3];
    unsigned char  *partStateIndices;
} XModelPartsData;

typedef struct XSimpleBlendInfo_s
{
    float           position[3];
    unsigned int    boneMatrixOffset;
} XSimpleBlendInfo;

typedef struct XSurfaceWeightedPoint_s
{
    XSimpleBlendInfo blend;
    float           weight;
} XSurfaceWeightedPoint;

typedef struct XSurfaceRigidVert_s
{
    float           normal[3];
    float           position[3];
} XSurfaceRigidVert;

typedef struct XSurfaceBlendVert_s
{
    float           normal[3];
    int             additiveWeightCount;
    XSimpleBlendInfo blend;
    float           primaryWeight;
} XSurfaceBlendVert;

typedef struct XSurface_s
{
    unsigned char   tileMode;
    unsigned char   pad01;
    short           vertexCount;
    short           triangleCount;
    short           boneMatrixOffset;
    unsigned int    boneUsage[4];
    XSurfaceWeightedPoint *weightedPoints;
    unsigned short (*triangles)[3];
    void           *vertexData;
    float         (*texCoords)[2];
    void           *optimizedDataARB;
    void           *optimizedDataATI;
    void           *optimizedDataNV;
} XSurface;

typedef struct XStripInfo_s
{
    int             stripCount;
    const unsigned char  *stripVertexCounts;
    const unsigned short *stripIndices;
} XStripInfo;

typedef struct XModelSurfsData_s
{
    struct XModelSurfsData_s *next;
    short           surfaceCount;
    short           pad06;
    XSurface      **surfaces;
} XModelSurfsData;

typedef struct XModelSurfs_s
{
    const char     *name;
    XModelSurfsData *surfs;
    void          (*freeData)(struct XModelSurfs_s *);
} XModelSurfs;

typedef struct XModelPartsEntry_s
{
    const char     *name;
    XModelPartsData *data;
    void          (*freeData)(struct XModelPartsEntry_s *);
} XModelPartsEntry;

typedef struct XModelLodInfo_s
{
    float           distance;
    const char     *name;
    short           surfaceCount;
    short           pad0a;
    unsigned short *surfaceNameTable;
    XModelSurfs    *surfs;
} XModelLodInfo;

typedef struct XModelCollTriPlane_s
{
    float           normal[3];
    float           distance;
} XModelCollTriPlane;

typedef struct XModelCollTri_s
{
    XModelCollTriPlane planes[3];
} XModelCollTri;

typedef struct XModelCollSurf_s
{
    XModelCollTri  *collTris;
    int             numCollTris;
    float           expandedMins[3];
    float           expandedMaxs[3];
    int             basePoseIndex;
    int             contents;
    int             surfaceFlags;
} XModelCollSurf;

typedef struct XModelInfo_s
{
    XModelPartsEntry *parts;
    XModelLodInfo   lodRecords[3];
    XModelCollSurf *collisionSurfaces;
    int             collisionSurfaceCount;
    int             contents;
    float           mins[3];
    float           maxs[3];
    short           lodCount;
    short           modelFileCount;
} XModelInfo;

typedef struct XModel_s
{
    const char     *name;
    XModelInfo     *info;
    void          (*freeData)(struct XModel_s *);
} XModel;

typedef struct XModelConfigLod_s
{
    char            name[1024];
    float           distance;
} XModelConfigLod;

typedef struct XModelConfig_s
{
    XModelConfigLod lods[3];
    float           mins[3];
    float           maxs[3];
    int             modelFileCount;
} XModelConfig;

typedef struct DObjSkelMat_s
{
    float           axis[3][4];
    float           origin[4];
} DObjSkelMat;

typedef struct XAnimState_s {
    float          time;
    float          oldTime;
    unsigned short cycleCount;
    unsigned short oldCycleCount;
    float          weightBlendTimeRemaining;
    float          targetWeight;
    float          currentWeight;
    float          rateScale;
} XAnimState;

typedef struct XAnimInfo_s {
    unsigned short notifyChildIndex;
    short          notifyIndex;
    unsigned short notifyName;
    unsigned short notifyType;
    unsigned short freePrev;
    unsigned short freeNext;
    XAnimState     states[2];
} XAnimInfo;

typedef struct XAnimEntry_s {
    unsigned short childCount;
    unsigned short parentIndex;
    union {
        void *leafAsset;
        struct {
            unsigned short flags;
            unsigned short firstChildIndex;
        } parent;
    } u;
} XAnimEntry;

typedef struct XAnim_s {
    const char *name;
    int         nodeCount;
    XAnimEntry  entries[1];
} XAnim;

typedef struct XAnimTree_s {
    XAnim         *sourceTree;
    int            partRemapTableSelector;
    unsigned short poolNodeHandles[1];
} XAnimTree;

typedef struct XAnimParts_min_s {
    unsigned short  pad00[6];
    unsigned short *partNameHandles;
} XAnimParts_min;

typedef struct XAnimNotifyInfo_s {
    unsigned short name;
    unsigned short pad02;
    float          frameFrac;
} XAnimNotifyInfo;

typedef struct XAnimParts_s {
    unsigned short   frameCountMinusOne;
    unsigned char    looped;
    unsigned char    hasDeltaMotion;
    float            frameRate;
    float            frequency;
    unsigned short  *partNameHandles;
    void            *partStreams;
    XAnimNotifyInfo *notify;
} XAnimParts;

extern XAnimInfo xanim_pool[2048];

#define XANIM_LANE(h)   ( xanim_pool[h].states[xanim_activePoolSlot] )

extern const char *SL_ConvertToString( unsigned short handle );
extern void        SL_RemoveRefToStringOfLen( unsigned short handle,
                                              unsigned int size );
extern void        SL_RemoveRefToString( unsigned short handle );
extern void        SL_AddRefToString( unsigned short handle );

extern int __cdecl XAnimSetAnimInternal_m( int nodeIndex, float weight, float blendTime,
                               float rate, char force,
                               unsigned __int16 notifyName,
                               __int16 notifyType );

extern void __cdecl XAnimUpdateNotifyIndex_m( int node );
extern void __cdecl XAnimReseedTiming_m( int nodeIndex, int forceClear );
extern void __cdecl cand_XAnimSeedParentChain( int node, float blendTime );
extern void __cdecl XAnimSetAnimKnobInternal_m( XAnimTree *tree, int node,
                                   float weight, float blendTime, float rate,
                                   unsigned __int16 notifyName,
                                   __int16 notifyType, int animFlags );

typedef void *(*XModelAllocFn)(int size);

#define XMODEL_ASSET_VERSION    14
#define XMODEL_LOD_COUNT        3
#define XMODEL_MAX_BONES        127
#define XMODEL_NO_SINGLE_BONE   (-1)

#define XMODEL_BONE_MATRIX_SHIFT    6

typedef struct XModelDefaultData_s
{
    XModelPartNameTable         partNameTable;
    XModelPartNameTableSlot     partNameTableSlot;
    XSurface                    surfaces[1];
    XSurface                   *surfacePtrs[1];
    XModelInfo                  collision;
    XModelPartsData             parts;
    XModelSurfsData             surfs;
    XModelPartColl              partColl;
    XModel                      modelEntry;
    XModelPartsEntry            partsEntry;
    XModelSurfs                 surfsEntry;
    XSurfaceRigidVert           rigidVerts[3];
    float                       texCoords[3][2];
    unsigned short              unreferenced;
    unsigned short              triangle[3];
    unsigned char               partStateIndices[1];
    unsigned short              surfaceNames[1];
} XModelDefaultData;

XModelDefaultData               xmodel_default;

#define xmodel_defaultPartNameTable     xmodel_default.partNameTable
#define xmodel_defaultPartNameTableSlot xmodel_default.partNameTableSlot
#define xmodel_defaultSurfaces          xmodel_default.surfaces
#define xmodel_defaultSurfacePtrs       xmodel_default.surfacePtrs
#define xmodel_defaultCollision         xmodel_default.collision
#define xmodel_defaultParts             xmodel_default.parts
#define xmodel_defaultSurfs             xmodel_default.surfs
#define xmodel_defaultPartColl          xmodel_default.partColl
#define xmodel_defaultModelEntry        xmodel_default.modelEntry
#define xmodel_defaultPartsEntry        xmodel_default.partsEntry
#define xmodel_defaultSurfsEntry        xmodel_default.surfsEntry
#define xmodel_defaultRigidVerts        xmodel_default.rigidVerts
#define xmodel_defaultTexCoords         xmodel_default.texCoords
#define xmodel_defaultTriangle          xmodel_default.triangle
#define xmodel_defaultPartStateIndices  xmodel_default.partStateIndices
#define xmodel_defaultSurfaceNames      xmodel_default.surfaceNames

float                           xmodel_testLodDist;
unsigned char                   xmodel_testLodsEnabled;
int                             xmodel_animCheck;
int                             xmodel_enforceExist = 1;
XModelLodInfo                   xmodel_testLodDistances[XMODEL_LOD_COUNT];

static XModelSurfsData         *xmodel_surfsCloneList;

#define xmodel_enforceExist     xmodel_enforceExist
#define xmodel_animCheck        xmodel_animCheck

#define SL_REFSTRING(h)         ( (char *)GetRefString_var + 8 * (unsigned short)(h) )

static void XModelReadSurface(XSurface *surface, const unsigned char **pos,
                              XModelAllocFn alloc);
static XModelSurfs *XModelSurfsCloneSurfs(const XModelSurfs *entry,
                                          XModelAllocFn alloc);
static XModelPartsEntry *XModelCreateDefaultParts(void);
static XModelSurfs *XModelCreateDefaultSurfs(void);
void XModelCreateDefault(XModel *entry);
XModel *XModelCreateDefault_(void);
void XModelPartsFree(XModelPartsEntry *entry);
void XModelFree(XModel *entry);
void XModelSurfsFree(XModelSurfs *entry);
void XModelExpandQuatToAxis(float *quat);
int ReadQuat(const short *packed, short *out);

void __cdecl XModelEnforceExist(int enforce)
{
    xmodel_enforceExist = enforce;
}

int __cdecl XModelBad(const XModel *model)
{
    return model->info == &xmodel_defaultCollision;
}

void XModel_SetAnimCheck(int result)
{
 xmodel_animCheck=result;
}

int ReadQuat(const short *packed, short *out)
{
    int x, y, z;
    int lenSq;
    int w;

    out[0] = packed[0];
    out[1] = packed[1];
    out[2] = packed[2];
    x = out[0];
    y = out[1];
    z = out[2];
    lenSq = 1073676289 - z * z - y * y - x * x;
    if ( lenSq > 0 )
        w = (int)(unsigned int)floor(sqrt((double)lenSq) + 0.5);
    else
        w = 0;
    out[3] = (short)w;
    if ( 0 ) XModelBad( 0 );
    return w;
}

int ReadQuat2(const short *packed, short *out)
{
    short x = packed[0];
    int lenSq;
    int w;

    out[0] = x;
    lenSq = 1073676289 - x * x;
    if ( lenSq > 0 )
        w = (int)(unsigned int)floor(sqrt((double)lenSq) + 0.5);
    else
        w = 0;
    out[1] = (short)w;
    if ( 0 ) XModelBad( 0 );
    return w;
}

__inline void __cdecl XModelExpandQuatToAxis(float *quat)
{

    float x2, y2, z2;
    float lengthSq, scale, xx, yy, zz, x, y, xy, zw;
    float xz, xw, yz, yw;

    x2 = quat[0] * quat[0];
    y2 = quat[1] * quat[1];
    z2 = quat[2] * quat[2];
    lengthSq = quat[3] * quat[3] + z2 + y2 + x2;
    if (lengthSq != 0.0f)
    {
    scale = 2.0f / lengthSq;
    xx = x2 * scale;
    yy = scale * y2;
    zz = scale * z2;
    x  = scale * quat[0];
    xy = x * quat[1];
    xz = (float)(x * quat[2]);
    xw = (float)(x * quat[3]);
    y  = scale * quat[1];
    yz = (float)(y * quat[2]);
    yw = (float)(y * quat[3]);
    zw = quat[3] * quat[2] * scale;

    quat[0]  = (float)(1.0f - (zz + yy));
    quat[1]  = (float)(zw + xy);
    quat[2]  = xz - yw;
    quat[4]  = (float)(xy - zw);
    quat[5]  = (float)(1.0f - (zz + xx));
    quat[6]  = yz + xw;
    quat[8]  = yw + xz;
    quat[9]  = yz - xw;
    quat[10] = (float)(1.0f - (yy + xx));
    }
    else
    {

        quat[0]  = 1.0f; quat[1] = 0.0f; quat[2]  = 0.0f;
        quat[4]  = 0.0f; quat[5] = 1.0f; quat[6]  = 0.0f;
        quat[8]  = 0.0f; quat[9] = 0.0f; quat[10] = 1.0f;

        }
}

void XModelSurfsFree(XModelSurfs *entry)
{
    (void)entry;
}

void __cdecl XModelPartsFree(XModelPartsEntry *entry)
{
    const XModelPartNameTable *table =
        entry->data->partNameTableSlot->partNameTable;
    const unsigned short *handles = table->handles;
    int count = table->count;
    int i;

    for ( i = 0; i < count; ++i )
        SL_RemoveRefToString(handles[i]);
}

void __cdecl XModelFree(XModel *entry)
{
    XModelInfo *info = entry->info;
    int lodIndex;
    int i;

    for ( lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex )
    {
        if ( !info->lodRecords[lodIndex].surfaceNameTable )
            continue;
        for ( i = 0; i < info->lodRecords[lodIndex].surfaceCount; ++i )
            SL_RemoveRefToString(info->lodRecords[lodIndex].surfaceNameTable[i]);
        info->lodRecords[lodIndex].surfaceNameTable = 0;
    }
}

static void ReadBlend(XSurface *surface, XSimpleBlendInfo *blend,
                      const unsigned char **pos)
{
    short boneIndex;

    boneIndex = *(const short *)*pos;

    ((unsigned char *)surface->boneUsage)[boneIndex >> 3] |=
        (unsigned char)(1u << (boneIndex & 7));
    blend->boneMatrixOffset = (unsigned int)(boneIndex << XMODEL_BONE_MATRIX_SHIFT);

    *pos += 2;
    blend->position[0] = *(const float *)*pos; *pos += 4;
    blend->position[1] = *(const float *)*pos; *pos += 4;
    blend->position[2] = *(const float *)*pos; *pos += 4;

}

static void XSurfaceUnstrip(const XStripInfo *strips, unsigned short (*triangles)[3])
{
 const unsigned short *stripIndex=strips->stripIndices;
 unsigned short vertices[3];
 int strip;
 for(strip=0;strip<strips->stripCount;++strip){
 int vertexCount=strips->stripVertexCounts[strip];
 int stripVertex;
 vertices[0]=stripIndex[0];vertices[1]=stripIndex[1];vertices[2]=stripIndex[2];stripIndex+=3;
if(vertices[0]!=vertices[1]&&vertices[0]!=vertices[2]&&vertices[1]!=vertices[2]){(*triangles)[0]=vertices[0];(*triangles)[1]=vertices[1];(*triangles)[2]=vertices[2];++triangles;}
for(stripVertex=3;stripVertex<vertexCount;){
 vertices[0]=vertices[2];vertices[2]=*stripIndex++;
if(vertices[0]!=vertices[1]&&vertices[0]!=vertices[2]&&vertices[1]!=vertices[2]){(*triangles)[0]=vertices[0];(*triangles)[1]=vertices[1];(*triangles)[2]=vertices[2];++triangles;}
if(++stripVertex>=vertexCount)break;
 vertices[1]=vertices[2];vertices[2]=*stripIndex++;
if(vertices[0]!=vertices[1]&&vertices[0]!=vertices[2]&&vertices[1]!=vertices[2]){(*triangles)[0]=vertices[0];(*triangles)[1]=vertices[1];(*triangles)[2]=vertices[2];++triangles;}
++stripVertex;
}
}
}

static void XModelReadSurface(XSurface *surface, const unsigned char **pos,
                              XModelAllocFn alloc)
{
    int singleBoneIndex;
    int weightedPointCount;
    short compactWeightedVertexCount;
    int totalStripIndices;
    int stripScan;
    unsigned short *stripIndexOut;
    unsigned char *blendCursor;
    XSurfaceRigidVert *rigidVertex;
    float (*texCoords)[2];
    XSurfaceWeightedPoint *weighted;
    XStripInfo strips;
    short triangleAllocCount;
    int i;
    int j;

    surface->tileMode = *(*pos);              (*pos) += 1;
    surface->vertexCount = *(const short *)(*pos);   (*pos) += 2;
    surface->triangleCount = *(const short *)(*pos); (*pos) += 2;
    strips.stripCount = *(const short *)(*pos);             (*pos) += 2;
    singleBoneIndex = *(const short *)(*pos);        (*pos) += 2;

    Com_Memset(surface->boneUsage, 0, 16);

    if ( singleBoneIndex == XMODEL_NO_SINGLE_BONE )
    {
        weightedPointCount = *(const short *)(*pos);         (*pos) += 2;
        compactWeightedVertexCount = *(const short *)(*pos); (*pos) += 2;
        surface->boneMatrixOffset = XMODEL_NO_SINGLE_BONE;
        surface->vertexData =
            alloc(4 * (9 * (int)surface->vertexCount - (int)compactWeightedVertexCount));
        surface->weightedPoints =
            (XSurfaceWeightedPoint *)alloc(20 * (int)weightedPointCount);
        surface->texCoords = (float (*)[2])alloc(8 * (int)surface->vertexCount);
    }
    else
    {
        surface->boneMatrixOffset =
            (short)(singleBoneIndex << XMODEL_BONE_MATRIX_SHIFT);
        ((unsigned char *)surface->boneUsage)[singleBoneIndex >> 3] |=
            (unsigned char)(1u << (singleBoneIndex & 7));
        weightedPointCount = 0;
        surface->vertexData = alloc(24 * (int)surface->vertexCount);
        surface->weightedPoints = 0;
        surface->texCoords = (float (*)[2])alloc(8 * (int)surface->vertexCount);
    }

    totalStripIndices = 0;
    stripScan = 0;
    for ( j = 0; j < strips.stripCount; ++j )
    {
        unsigned char n = (*pos)[stripScan];

        totalStripIndices += n;
        stripScan += 1 + 2 * (int)n;
    }

    strips.stripVertexCounts = (unsigned char *)alloca((size_t)strips.stripCount);
    strips.stripIndices = (unsigned short *)alloca((size_t)(2 * totalStripIndices));

    stripIndexOut = (unsigned short *)strips.stripIndices;
    for ( j = 0; j < strips.stripCount; ++j )
    {
        unsigned char n = *(*pos);

        ((unsigned char *)strips.stripVertexCounts)[j] = n;
        (*pos) += 1;
        memcpy(stripIndexOut, (*pos), (size_t)(2 * (int)n));
        (*pos) += 2 * (int)n;
        stripIndexOut += n;
    }

    texCoords   = surface->texCoords;
    blendCursor = (unsigned char *)surface->vertexData;
    for ( i = 0; i < surface->vertexCount; ++i )
    {
        XSurfaceBlendVert *vert = (XSurfaceBlendVert *)blendCursor;

        vert->normal[0] = *(const float *)(*pos); (*pos) += 4;
        vert->normal[1] = *(const float *)(*pos); (*pos) += 4;
        vert->normal[2] = *(const float *)(*pos); (*pos) += 4;
        (*texCoords)[0] = *(const float *)(*pos); (*pos) += 4;
        (*texCoords)[1] = *(const float *)(*pos); (*pos) += 4;

        if ( singleBoneIndex == XMODEL_NO_SINGLE_BONE )
        {
            vert->additiveWeightCount = *(const short *)(*pos); (*pos) += 2;

            ReadBlend(surface, &vert->blend, pos);

            if ( vert->additiveWeightCount )
            {
                vert->primaryWeight = *(const float *)(*pos); (*pos) += 4;
                blendCursor += 36;
            }
            else
            {
                blendCursor += 32;
            }
            ++texCoords;
        }
        else
        {
            rigidVertex = (XSurfaceRigidVert *)blendCursor;
            rigidVertex->position[0] = *(const float *)(*pos); (*pos) += 4;
            rigidVertex->position[1] = *(const float *)(*pos); (*pos) += 4;
            rigidVertex->position[2] = *(const float *)(*pos); (*pos) += 4;
            blendCursor += 24;
            ++texCoords;
        }
    }

    weighted = surface->weightedPoints;
    for ( i = 0; i < weightedPointCount; ++i )
    {
        ReadBlend(surface, &weighted->blend, pos);
        weighted->weight = *(const float *)(*pos);
        (*pos) += 4;
        ++weighted;
    }

    triangleAllocCount=surface->triangleCount;
    if ((triangleAllocCount & 1)!=0){
      surface->triangleCount=++triangleAllocCount;
      surface->triangles=(unsigned short (*)[3])alloc(6*(int)triangleAllocCount);
      XSurfaceUnstrip(&strips,surface->triangles);
      surface->triangles[surface->triangleCount-1][0]=surface->triangles[surface->triangleCount-2][2];
      surface->triangles[surface->triangleCount-1][1]=surface->triangles[surface->triangleCount-2][2];
      surface->triangles[surface->triangleCount-1][2]=surface->triangles[surface->triangleCount-2][2];
    }else{
      surface->triangles=(unsigned short (*)[3])alloc(6*(int)triangleAllocCount);
      XSurfaceUnstrip(&strips,surface->triangles);
    }
}

static void __cdecl XModelCreateDefaultSurface(XSurface *surface)
{
    XSurfaceRigidVert *verts;
    float (*texCoords)[2];
    int i;

    surface->triangleCount = 1;
    surface->vertexCount = 3;
    Com_Memset(surface->boneUsage, 0, 16);
    surface->vertexData = xmodel_defaultRigidVerts;
    surface->texCoords = xmodel_defaultTexCoords;
    surface->boneMatrixOffset = 0;
    surface->weightedPoints = 0;
    surface->triangles = (unsigned short (*)[3])xmodel_defaultTriangle;
    xmodel_defaultTriangle[0] = 0;
    xmodel_defaultTriangle[1] = 1;
    xmodel_defaultTriangle[2] = 2;

    verts = (XSurfaceRigidVert *)surface->vertexData;
    texCoords = surface->texCoords;
    for ( i = 0; i < surface->vertexCount; ++i )
    {
        verts->normal[0] = 1.0f;
        verts->normal[1] = 0.0f;
        verts->normal[2] = 0.0f;
        (*texCoords)[0] = 0.0f;
        (*texCoords)[1] = 0.0f;
        verts->position[0] = 0.0f;
        verts->position[1] = 0.0f;
        verts->position[2] = 0.0f;
        ++verts;
        ++texCoords;
    }
}

static XModelPartsEntry *XModelCreateDefaultParts(void)
{
    xmodel_defaultParts.baseRotations = 0;
    xmodel_defaultParts.baseTranslations = 0;
    xmodel_defaultPartStateIndices[0] = 0;
    xmodel_defaultPartNameTable.handles[0] = 0;
    xmodel_defaultPartNameTable.count = 1;
    xmodel_defaultPartsEntry.freeData = 0;
    xmodel_defaultPartNameTableSlot.partNameTable = &xmodel_defaultPartNameTable;
    xmodel_defaultParts.partNameTableSlot = &xmodel_defaultPartNameTableSlot;
    xmodel_defaultParts.rootPartCount = 1;
    xmodel_defaultParts.partStateIndices = xmodel_defaultPartStateIndices;

    xmodel_defaultPartColl.mins[0] = -16.0f;
    xmodel_defaultPartColl.mins[1] = -16.0f;
    xmodel_defaultPartColl.mins[2] = -16.0f;
    xmodel_defaultPartColl.maxs[0] =  16.0f;
    xmodel_defaultPartColl.maxs[1] =  16.0f;
    xmodel_defaultPartColl.maxs[2] =  16.0f;
    xmodel_defaultParts.partCollisions = &xmodel_defaultPartColl;

    xmodel_defaultPartsEntry.data = &xmodel_defaultParts;
    xmodel_defaultPartsEntry.name = "DEFAULT";
    return &xmodel_defaultPartsEntry;
}

static XModelSurfs *XModelCreateDefaultSurfs(void)
{
    xmodel_defaultSurfs.surfaceCount = 1;
    xmodel_defaultSurfacePtrs[0] = &xmodel_defaultSurfaces[0];
    xmodel_defaultSurfs.surfaces = xmodel_defaultSurfacePtrs;
    XModelCreateDefaultSurface(&xmodel_defaultSurfaces[0]);

    xmodel_defaultSurfsEntry.surfs = &xmodel_defaultSurfs;
    xmodel_defaultSurfsEntry.freeData = 0;
    xmodel_defaultSurfsEntry.name = "DEFAULT";
    return &xmodel_defaultSurfsEntry;
}

void __cdecl XModelCreateDefault(XModel *entry)
{
    int lodIndex;

    xmodel_defaultCollision.parts = XModelCreateDefaultParts();

    for ( lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex )
    {
        xmodel_defaultCollision.lodRecords[lodIndex].surfs = 0;
        xmodel_defaultCollision.lodRecords[lodIndex].name = "";
        xmodel_defaultCollision.lodRecords[lodIndex].distance = 0.0f;
        xmodel_defaultCollision.lodRecords[lodIndex].surfaceCount = 1;
        xmodel_defaultCollision.lodRecords[lodIndex].surfaceNameTable = xmodel_defaultSurfaceNames;
        memset( xmodel_defaultSurfaceNames, 0, sizeof( xmodel_defaultSurfaceNames ) );
    }

    xmodel_defaultCollision.lodRecords[0].surfs = XModelCreateDefaultSurfs();
    entry->freeData = 0;
    entry->info = &xmodel_defaultCollision;
    xmodel_defaultCollision.lodCount = 1;
    xmodel_defaultCollision.modelFileCount = 0;
}

XModel *XModelCreateDefault_(void)
{
    XModelCreateDefault(&xmodel_defaultModelEntry);
    xmodel_defaultModelEntry.name = "DEFAULT";
    return &xmodel_defaultModelEntry;
}

static XModelSurfs *XModelSurfsCloneSurfs(const XModelSurfs *entry,
                                          XModelAllocFn alloc)
{
    XModelSurfsData *clone = (XModelSurfsData *)alloc(12);
    XModelSurfs *asset;

    clone->surfaceCount = entry->surfs->surfaceCount;
    clone->surfaces = (XSurface **)alloc(4 * (int)clone->surfaceCount);
    Com_Memcpy(clone->surfaces, entry->surfs->surfaces,
               (size_t)(4 * (int)clone->surfaceCount));

    clone->next = xmodel_surfsCloneList;
    xmodel_surfsCloneList = clone;

    asset = (XModelSurfs *)alloc(12);
    asset->surfs = clone;
    asset->freeData = XModelSurfsFree;
    asset->name = entry->name;
    return asset;
}

XModelSurfs *__cdecl XModelSurfsPrecache(const char *name, XModelAllocFn alloc)
{
    XModelSurfs *entry;
    void *fileBuffer;
    const unsigned char *cursor;
    XModelSurfsData *surfs;
    XSurface *surfaces;
    int version;
    short surfaceCount;
    int i;
    char path[1024];

    entry = (XModelSurfs *)FS_GetDataForFile("xmodelsurfs", name, "");
    if ( !entry )
    {
        if ( xmodel_enforceExist )
        {
            Com_Error(ERR_DROP,
                      "\x15" "Cannot precache 'xmodelsurfs/%s'.\n"
                      "you may need to get latest and run converter to fix",
                      name);
            return 0;
        }
        Com_Printf("ERROR: Cannot precache 'xmodelsurfs/%s'", name);
        return 0;
    }

    if ( entry->surfs )
        return XModelSurfsCloneSurfs(entry, alloc);

    sprintf(path, "xmodelsurfs/%s", name);
    if ( FS_ReadFile(path, &fileBuffer) < 0 )
    {
        Com_Error(ERR_DROP, "\x15" "Cannot find 'xmodelsurfs/%s'.", name);
        return 0;
    }

    cursor = (const unsigned char *)fileBuffer;
    version = *(const short *)cursor;
    cursor += 2;
    if ( version != XMODEL_ASSET_VERSION )
    {
        FS_FreeFile(fileBuffer);
        Com_Error(ERR_DROP,
                  "\x15" "xmodelsurfs '%s' out of date (version %d, expecting %d)",
                  name, version, XMODEL_ASSET_VERSION);
        return 0;
    }

    surfaceCount = *(const short *)cursor;
    cursor += 2;

    surfs = (XModelSurfsData *)alloc(12);
    surfs->surfaceCount = surfaceCount;
    surfs->surfaces = (XSurface **)alloc(4 * (int)surfaceCount);
    surfaces = (XSurface *)alloc(52 * (int)surfaceCount);

    for ( i = 0; i < surfaceCount; ++i )
    {
        surfs->surfaces[i] = &surfaces[i];
        XModelReadSurface(surfs->surfaces[i], &cursor, alloc);
    }

    FS_FreeFile(fileBuffer);

    entry->surfs = surfs;
    entry->freeData = XModelSurfsFree;
    surfs->next = xmodel_surfsCloneList;
    xmodel_surfsCloneList = surfs;
    return entry;
}

XModelPartsEntry *__cdecl XModelPartsPrecache(const char *name, XModelAllocFn alloc)
{
    XModelPartsEntry *entry;
    void *fileBuffer;
    const unsigned char *cursor;
    XModelPartNameTable *table;
    unsigned short *names;
    XModelPartNameTableSlot *slot;
    unsigned char *parentList;
    XModelPartsData *parts;
    XModelPartColl *partColls;
    short (*rotation)[4];
    float (*translation)[3];
    int version;
    short childPartCount;
    short rootPartCount;
    short totalPartCount;
    int i;
    vec3_t diff;
    char path[1024];

    entry = (XModelPartsEntry *)FS_GetDataForFile("xmodelparts", name, "");
    if ( !entry )
    {
        if ( xmodel_enforceExist )
        {
            Com_Error(ERR_DROP,
                      "\x15" "Cannot precache 'xmodelparts/%s'.\n"
                      "you may need to get latest and run converter to fix",
                      name);
            return 0;
        }
        Com_Printf("ERROR: Cannot precache 'xmodelparts/%s'", name);
        return 0;
    }

    if ( entry->data )
        return entry;

    sprintf(path, "xmodelparts/%s", name);
    if ( FS_ReadFile(path, &fileBuffer) < 0 )
    {
        Com_Error(ERR_DROP, "\x15" "Cannot find 'xmodelparts/%s'.", name);
        return 0;
    }

    cursor = (const unsigned char *)fileBuffer;
    version = *(const short *)cursor;
    cursor += 2;
    if ( version != XMODEL_ASSET_VERSION )
    {
        FS_FreeFile(fileBuffer);
        Com_Error(ERR_DROP,
                  "\x15" "xmodelparts '%s' out of date (version %d, expecting %d)",
                  name, version, XMODEL_ASSET_VERSION);
        return 0;
    }

    childPartCount = *(const short *)cursor;
    cursor += 2;
    rootPartCount = *(const short *)cursor;
    cursor += 2;
    totalPartCount = childPartCount + rootPartCount;

    table = (XModelPartNameTable *)alloc(2 * totalPartCount + 2);
    table->count = totalPartCount;
    names = table->handles;
    if ( totalPartCount >= XMODEL_MAX_BONES + 1 )
    {
        Com_Error(ERR_DROP, "\x15" "xmodel '%s' has more than %d bones",
                  name, XMODEL_MAX_BONES);
        return 0;
    }

    slot = (XModelPartNameTableSlot *)alloc(childPartCount + 7);
    slot->partNameTable = table;
    parentList = slot->parentPartDeltas;

    parts = (XModelPartsData *)alloc(24 * childPartCount + 104);
    parts->partNameTableSlot = slot;
    parts->baseRotations = (short (*)[4])((char *)parts + 24);
    parts->baseTranslations = childPartCount
        ? (float (*)[3])((char *)parts->baseRotations + 8 * childPartCount) : 0;
    parts->partStateIndices = (unsigned char *)alloc(totalPartCount);
    parts->rootPartCount = rootPartCount;

    partColls = (XModelPartColl *)alloc(40 * totalPartCount);

    rotation    = parts->baseRotations;
    translation = parts->baseTranslations;
    i = rootPartCount;
    while ( i < totalPartCount )
    {
        int parentIndex = *cursor++;
        *parentList = (unsigned char)(i - parentIndex);
        VectorCopy( (const float *)cursor, *translation );
        cursor += 12;
        (*translation)[0] = FloatNoSwap( (*translation)[0] );
        (*translation)[1] = FloatNoSwap( (*translation)[1] );
        (*translation)[2] = FloatNoSwap( (*translation)[2] );
        ReadQuat((const short *)cursor, *rotation);
        cursor += 6;
        ++i;
        ++rotation;
        ++translation;
        ++parentList;
    }

    for ( i = 0; i < totalPartCount; ++i )
    {
        XModelPartColl *coll = &partColls[i];
        float *maxs = coll->maxs;
        float *center = coll->center;
        size_t nameLength = strlen((const char *)cursor)+1;

        names[i] = (unsigned short)
            SL_GetStringOfLen((const char *)cursor, 0, nameLength, 10);
        cursor += nameLength;

        VectorCopy( (const float *)cursor, coll->mins );
        coll->mins[0] = FloatNoSwap( coll->mins[0] );
        coll->mins[1] = FloatNoSwap( coll->mins[1] );
        coll->mins[2] = FloatNoSwap( coll->mins[2] );
        cursor += 12;
        VectorCopy( (const float *)cursor, maxs );
        maxs[0] = FloatNoSwap( maxs[0] );
        maxs[1] = FloatNoSwap( maxs[1] );
        maxs[2] = FloatNoSwap( maxs[2] );
        cursor += 12;

        center[0] = maxs[0] + coll->mins[0];
        center[1] = maxs[1] + coll->mins[1];
        center[2] = maxs[2] + coll->mins[2];
        center[0] = center[0] * 0.5f;
        center[1] = center[1] * 0.5f;
        center[2] = center[2] * 0.5f;

        VectorSubtract( maxs, center, diff );
        coll->radiusSq = diff[2] * diff[2] + diff[1] * diff[1] + diff[0] * diff[0];
    }

    memcpy(parts->partStateIndices, cursor, (size_t)totalPartCount);
    FS_FreeFile(fileBuffer);

    parts->partCollisions = partColls;
    entry->data = parts;
    entry->freeData = XModelPartsFree;
    return entry;
}

static const unsigned char *XModelLoadConfigFile(const char *name,
                                                 const unsigned char *cursor,
                                                 XModelConfig *config)
{
    int version;
    int lodIndex;

    version = *(const short *)cursor;
    cursor += 2;
    if ( version != XMODEL_ASSET_VERSION )
    {
        Com_Error(ERR_DROP,
                  "\x15" "xmodel '%s' out of date (version %d, expecting %d)",
                  name, version, XMODEL_ASSET_VERSION);
        return 0;
    }

    config->mins[0] = *(const float *)cursor; cursor += 4;
    config->mins[1] = *(const float *)cursor; cursor += 4;
    config->mins[2] = *(const float *)cursor; cursor += 4;
    config->maxs[0] = *(const float *)cursor; cursor += 4;
    config->maxs[1] = *(const float *)cursor; cursor += 4;
    config->maxs[2] = *(const float *)cursor; cursor += 4;

    for ( lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex )
    {
        config->lods[lodIndex].distance = *(const float *)cursor;
        cursor += 4;
        strcpy(config->lods[lodIndex].name, (const char *)cursor);
        cursor += strlen((const char *)cursor) + 1;
    }

    config->modelFileCount = *(const int *)cursor;
    cursor += 4;
    return cursor;
}

static const unsigned char *XModelLoadCollData(const unsigned char *cursor,
                                               XModelInfo *info,
                                               XModelAllocFn alloc)
{
    int surfaceIndex;

    info->collisionSurfaceCount = *(const int *)cursor;
    cursor += 4;
    info->contents = 0;

    if ( !info->collisionSurfaceCount )
    {
        info->collisionSurfaces = 0;
        return cursor;
    }

    info->collisionSurfaces = (XModelCollSurf *)alloc(44 * info->collisionSurfaceCount);

    for ( surfaceIndex = 0; surfaceIndex < info->collisionSurfaceCount; ++surfaceIndex )
    {
        XModelCollSurf *surf = &info->collisionSurfaces[surfaceIndex];
        int triIndex;

        surf->numCollTris = *(const int *)cursor;
        cursor += 4;
        surf->collTris = (XModelCollTri *)alloc(48 * surf->numCollTris);

        for ( triIndex = 0; triIndex < surf->numCollTris; ++triIndex )
        {
            float *dst = (float *)&surf->collTris[triIndex];
            dst[0]=*(const float *)cursor;cursor+=4;
            dst[1]=*(const float *)cursor;cursor+=4;
            dst[2]=*(const float *)cursor;cursor+=4;
            dst[3]=*(const float *)cursor;cursor+=4;
            dst[4]=*(const float *)cursor;cursor+=4;
            dst[5]=*(const float *)cursor;cursor+=4;
            dst[6]=*(const float *)cursor;cursor+=4;
            dst[7]=*(const float *)cursor;cursor+=4;
            dst[8]=*(const float *)cursor;cursor+=4;
            dst[9]=*(const float *)cursor;cursor+=4;
            dst[10]=*(const float *)cursor;cursor+=4;
            dst[11]=*(const float *)cursor;cursor+=4;

        }

        surf->expandedMins[0]=*(const float *)cursor - 0.001f;cursor+=4;
        surf->expandedMins[1]=*(const float *)cursor - 0.001f;cursor+=4;
        surf->expandedMins[2]=*(const float *)cursor - 0.001f;cursor+=4;
        surf->expandedMaxs[0]=*(const float *)cursor + 0.001f;cursor+=4;
        surf->expandedMaxs[1]=*(const float *)cursor + 0.001f;cursor+=4;
        surf->expandedMaxs[2]=*(const float *)cursor + 0.001f;cursor+=4;
        surf->basePoseIndex=*(const int *)cursor;cursor+=4;
        surf->contents=*(const int *)cursor & 0xDFFF7FFB;cursor+=4;
        surf->surfaceFlags=*(const int *)cursor;cursor+=4;
        info->contents |= surf->contents;
    }

    return cursor;
}

int __cdecl XModelExists(const char *name)
{
    return FS_GetDataForFile("xmodel", name, "") != 0;
}

XModel *__cdecl XModelPrecache(const char *name, int loadSurfaces,
                               XModelAllocFn alloc, XModelAllocFn allocMesh)
{
    XModel *entry;
    XModelInfo *info;
    void *fileBuffer;
    const unsigned char *cursor;
    char *namePool;
    int nameBytes;
    int nameLengths[XMODEL_LOD_COUNT];
    int lodIndex;
    int i;
    XModelConfig config;
    char path[1024];

    entry = (XModel *)FS_GetDataForFile("xmodel", name, "");
    if ( !entry )
    {
        if ( xmodel_enforceExist )
        {
            Com_Error(ERR_DROP,
                      "\x15" "Cannot precache 'xmodel/%s'.\n"
                      "you may need to get latest and run converter to fix",
                      name);
            return 0;
        }
        Com_Printf("ERROR: Cannot precache 'xmodel/%s'", name);
        return XModelCreateDefault_();
    }

    info = entry->info;
    if ( !info )
    {
        sprintf(path, "xmodel/%s", name);
        if ( FS_ReadFile(path, &fileBuffer) < 0 )
        {
            Com_Error(ERR_DROP, "\x15" "Cannot find 'xmodel/%s'.", name);
            return 0;
        }

        cursor = XModelLoadConfigFile(name, (const unsigned char *)fileBuffer, &config);
        if ( !cursor )
        {
            FS_FreeFile(fileBuffer);
            return 0;
        }

        nameBytes = 0;
        for ( lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex )
        {
            nameLengths[lodIndex] = (int)strlen(config.lods[lodIndex].name) + 1;
            nameBytes += nameLengths[lodIndex];
        }

        info = (XModelInfo *)alloc(nameBytes + 104);
        cursor = XModelLoadCollData(cursor, info, alloc);

        info->lodCount = 0;
        namePool = (char *)info + 104;
        for ( lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex )
        {
            strcpy(namePool, config.lods[lodIndex].name);
            info->lodRecords[lodIndex].name = namePool;

            if ( *namePool )
            {
                ++info->lodCount;
                info->lodRecords[lodIndex].surfaceCount = *(const short *)cursor;
                cursor += 2;
                info->lodRecords[lodIndex].surfaceNameTable =
                    (unsigned short *)alloc(2 * info->lodRecords[lodIndex].surfaceCount);
                for ( i = 0; i < info->lodRecords[lodIndex].surfaceCount; ++i )
                {
                    const char *surfName = (const char *)cursor;

                    cursor += strlen(surfName) + 1;
                    info->lodRecords[lodIndex].surfaceNameTable[i] = (unsigned short)
                        SL_GetStringOfLen(surfName, 0, strlen(surfName) + 1, 8);
                }
            }
            else
            {
                info->lodRecords[lodIndex].surfaceNameTable = 0;
            }

            info->lodRecords[lodIndex].distance = config.lods[lodIndex].distance;
            namePool += nameLengths[lodIndex];
        }

        FS_FreeFile(fileBuffer);

        info->mins[0] = config.mins[0];
        info->mins[1] = config.mins[1];
        info->mins[2] = config.mins[2];
        info->maxs[0] = config.maxs[0];
        info->maxs[1] = config.maxs[1];
        info->maxs[2] = config.maxs[2];
        info->modelFileCount = (short)config.modelFileCount;

        entry->info = info;
        entry->freeData = XModelFree;
        info->lodRecords[0].surfs = 0;
        info->lodRecords[1].surfs = 0;
        info->lodRecords[2].surfs = 0;
    }
    else if ( info == &xmodel_defaultCollision )
    {
        return entry;
    }

    info->parts = XModelPartsPrecache(info->lodRecords[0].name, alloc);
    if ( info->parts )
    {
        if ( loadSurfaces )
        {
            for ( lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex )
            {
                XModelLodInfo *lod = &info->lodRecords[lodIndex];
                XModelSurfs *surfs;

                if ( !*lod->name )
                    break;
                surfs = XModelSurfsPrecache(lod->name, alloc);
                lod->surfs = surfs;
                if ( !surfs )
                {
                    XModelFree(entry);
                    XModelCreateDefault(entry);
                    return entry;
                }
#ifndef DEDICATED
                if ( xmodel_animCheck && loadSurfaces == 2 )
                    XModelOptimize( (struct XModelSurfsData_s *)surfs->surfs, allocMesh );
#endif
            }
        }
    }
    else
    {
        XModelFree(entry);
        XModelCreateDefault(entry);
    }

    return entry;
}

void __cdecl XModelClearData(unsigned int rangeEnd, unsigned int rangeStart)
{
    XModelSurfsData **link = &xmodel_surfsCloneList;
    XModelSurfsData *surfs = xmodel_surfsCloneList;

    while ( surfs )
    {
        if ( (unsigned int)surfs < rangeStart || (unsigned int)surfs >= rangeEnd )
        {
            int i;

            for ( i = 0; i < surfs->surfaceCount; ++i )
            {
                XSurface *surface = surfs->surfaces[i];

                if ( surface )
                {
                    unsigned int nv = (unsigned int)surface->optimizedDataNV;
                    unsigned int ati;

                    if ( nv >= rangeStart && nv < rangeEnd )
                        surface->optimizedDataNV = 0;
                    ati = (unsigned int)surface->optimizedDataATI;
                    if ( ati >= rangeStart && ati < rangeEnd )
                        surface->optimizedDataATI = 0;
                }
            }
            link = &surfs->next;
        }
        else
        {
            *link = surfs->next;
        }
        surfs = surfs->next;
    }
}

int __cdecl XModelNumBones(const XModel *model)
{
    return model->info->parts->data->partNameTableSlot->partNameTable->count;
}

unsigned short *__cdecl XModelBoneNames(const XModel *model)
{
    return model->info->parts->data->partNameTableSlot->partNameTable->handles;
}

int __cdecl XModelGetBoneIndex(const XModel *model, unsigned short name)
{
    const XModelPartNameTable *table =
        model->info->parts->data->partNameTableSlot->partNameTable;
    const unsigned short *handles = table->handles;
    int partIndex;

    for ( partIndex = table->count - 1; partIndex >= 0; --partIndex )
    {
        if ( name == handles[partIndex] )
            break;
    }
    return partIndex;
}

void __cdecl XModelGetBounds(const XModel *model, float *mins, float *maxs)
{
    const float *mn = model->info->mins;
    const float *mx = model->info->maxs;

    mins[0] = mn[0];
    mins[1] = mn[1];
    mins[2] = mn[2];
    maxs[0] = mx[0];
    maxs[1] = mx[1];
    maxs[2] = mx[2];
}

int __cdecl XModelGetSurfaces(int lodIndex, const XModel *model,
                              XSurface ***surfaces)
{
    const XModelSurfsData *surfs = model->info->lodRecords[lodIndex].surfs->surfs;

    *surfaces = surfs->surfaces;
    return model->info->lodRecords[lodIndex].surfs->surfs->surfaceCount;
}

const char *__cdecl XModelGetSurfaceName(int lodIndex, const XModel *model,
                                         int surfaceIndex)
{
    unsigned short handle =
        model->info->lodRecords[lodIndex].surfaceNameTable[surfaceIndex];

    if ( handle )
        return SL_REFSTRING(handle) + 4;
    return "DEFAULT";
}

XSurface *__cdecl XSurfaceCloneSurface(const XSurface *surface,
                                       XModelAllocFn alloc)
{
    XSurface *clone = (XSurface *)alloc(52);

    memcpy(clone, surface, 0x34);
    clone->optimizedDataATI = 0;
    clone->optimizedDataNV = 0;

    clone->texCoords = (float (*)[2])alloc(8 * clone->vertexCount);
    Com_Memcpy(clone->texCoords, surface->texCoords, 8 * clone->vertexCount);
    return clone;
}

int __cdecl XSurfaceGetNumVerts(const XSurface *surface)
{
    return surface->vertexCount;
}

int __cdecl XSurfaceGetNumTris(const XSurface *surface)
{
    return surface->triangleCount;
}

int __cdecl XSurfaceTileMode(const XSurface *surface)
{
    return surface->tileMode;
}

void __cdecl XSurfaceGetTris( unsigned int out, int surfacePtr,
                              unsigned short indexOffset )
{
  XSurface *surface = (XSurface *)surfacePtr;

  if ( indexOffset )
  {
    /* Same offset added to both packed 16-bit indices of a dword at once. */
    unsigned int        addBoth = indexOffset | ( indexOffset << 16 );
    const unsigned int *src = (const unsigned int *)surface->triangles;
    unsigned int       *dst = (unsigned int *)out;
    int                 pairs = surface->triangleCount >> 1; /* 2 tris == 3 dwords */

    do
    {
      *dst++ = *src++ + addBoth;
      *dst++ = *src++ + addBoth;
      *dst++ = *src++ + addBoth;
      --pairs;
    }
    while ( pairs );
  }
  else
  {
    memcpy( (void *)out, surface->triangles, 6 * surface->triangleCount );
  }
}

void *__cdecl XSurfaceGetBlendInfoArray(const XSurface *surface)
{
    return surface->vertexData;
}

float *__cdecl XSurfaceGetTexCoordArray(const XSurface *surface)
{
    return (float *)surface->texCoords;
}

XSurfaceWeightedPoint *__cdecl XSurfaceGetVertexInfoArray(const XSurface *surface)
{
    return surface->weightedPoints;
}

int __cdecl XSurfaceGetBoneIndex(const XSurface *surface)
{
    return surface->boneMatrixOffset;
}

void __cdecl XSurfaceRemapTextureCoordinates(XSurface *surface,
                                             const float *scale,
                                             const float *offset,
                                             int sourceUIndex, int sourceVIndex)
{
    float *texCoords = (float *)surface->texCoords;
    int i;

    for ( i = surface->vertexCount; i; --i )
    {
        float sourceU = texCoords[sourceUIndex];
        float sourceV = texCoords[sourceVIndex];

        texCoords[0] = scale[0] * sourceU + offset[0];
        texCoords[1] = scale[1] * sourceV + offset[1];
        texCoords += 2;
    }
}

const char *__cdecl XModelGetName(const XModel *model)
{
    return model->name;
}

int __cdecl XModelGetContents(const XModel *model)
{
    return model->info->contents;
}

void __cdecl XSurfaceTransformPoint43(const float *point,
                                      const DObjSkelMat *matrix, float *out)
{
    out[0] = matrix->axis[2][0] * point[2] + matrix->axis[1][0] * point[1]
           + point[0] * matrix->axis[0][0] + matrix->origin[0];
    out[1] = matrix->axis[0][1] * point[0] + matrix->axis[2][1] * point[2]
           + matrix->axis[1][1] * point[1] + matrix->origin[1];
    out[2] = matrix->axis[0][2] * point[0] + matrix->axis[2][2] * point[2]
           + matrix->axis[1][2] * point[1] + matrix->origin[2];
}

void __cdecl XSurfaceAccumulateWeightedPoint43(const float *point, float *out,
                                               const DObjSkelMat *matrix,
                                               float weight)
{
    out[0] += (( matrix->axis[1][0] * point[1] + matrix->axis[2][0] * point[2] )
             + point[0] * matrix->axis[0][0] + matrix->origin[0]) * weight;
    out[1] += (matrix->axis[1][1] * point[1] + matrix->axis[2][1] * point[2]
             + matrix->axis[0][1] * point[0] + matrix->origin[1]) * weight;
    out[2] += (matrix->axis[1][2] * point[1] + matrix->axis[2][2] * point[2]
             + matrix->axis[0][2] * point[0] + matrix->origin[2]) * weight;
}

void __cdecl XSurfaceTransformNormal43(const float *normal,
                                       const DObjSkelMat *matrix, float *out)
{
    out[0] = matrix->axis[2][0] * normal[2] + matrix->axis[1][0] * normal[1]
           + normal[0] * matrix->axis[0][0];
    out[1] = matrix->axis[0][1] * normal[0] + matrix->axis[2][1] * normal[2]
           + matrix->axis[1][1] * normal[1];
    out[2] = matrix->axis[0][2] * normal[0] + matrix->axis[2][2] * normal[2]
           + matrix->axis[1][2] * normal[1];
}

void __cdecl XSurfaceTransformVectorRows43(const float *vector,
                                           const DObjSkelMat *matrix, float *out)
{
    out[0] = matrix->axis[0][1] * vector[1] + matrix->axis[0][2] * vector[2]
           + vector[0] * matrix->axis[0][0];
    out[1] = matrix->axis[1][0] * vector[0] + matrix->axis[1][1] * vector[1]
           + matrix->axis[1][2] * vector[2];
    out[2] = matrix->axis[2][0] * vector[0] + matrix->axis[2][1] * vector[1]
           + matrix->axis[2][2] * vector[2];
}

void __cdecl XSurfaceGetVerts( const XSurface *surface, const char *matrixBase, float *positionsOut,
                               float *texCoordsOut, float *normalsOut )
{
    const char *vertexData;
    int         boneMatrixOffset;
    int         vertIndex;

    vertexData       = (const char *)XSurfaceGetBlendInfoArray( surface );
    boneMatrixOffset = XSurfaceGetBoneIndex( surface );
    if ( texCoordsOut )
        memcpy( texCoordsOut, XSurfaceGetTexCoordArray( surface ), 8 * XSurfaceGetNumVerts( surface ) );

    if ( boneMatrixOffset != -1 )
    {
        const DObjSkelMat       *mat  = (const DObjSkelMat *)( matrixBase + boneMatrixOffset );

        for ( vertIndex = XSurfaceGetNumVerts( surface ); vertIndex; --vertIndex )
        {
            if ( normalsOut )
            {
                XSurfaceTransformNormal43( ((const XSurfaceRigidVert *)vertexData)->normal, mat, normalsOut );
                normalsOut += 3;
            }
            XSurfaceTransformPoint43( ((const XSurfaceRigidVert *)vertexData)->position, mat, positionsOut );
            vertexData += sizeof( XSurfaceRigidVert );
            positionsOut += 3;
        }
    }
    else
    {
        const XSurfaceWeightedPoint *weighted = XSurfaceGetVertexInfoArray( surface );

        for ( vertIndex = XSurfaceGetNumVerts( surface ); vertIndex; --vertIndex )
        {
            const XSurfaceBlendVert *vert = (const XSurfaceBlendVert *)vertexData;
            int                      additiveCount;

            if ( normalsOut )
            {
                {
                const DObjSkelMat *nm = (const DObjSkelMat *)( matrixBase + vert->blend.boneMatrixOffset );
                XSurfaceTransformNormal43( vert->normal, nm, normalsOut );
                }
                normalsOut += 3;
            }
            {
            const DObjSkelMat *pm = (const DObjSkelMat *)( matrixBase + vert->blend.boneMatrixOffset );
            const float *pp = vert->blend.position;
            positionsOut[0] = ( pm->axis[1][0] * pp[1] + pm->axis[2][0] * pp[2] ) + *(volatile const float *)&pp[0] * pm->axis[0][0] + pm->origin[0];
            positionsOut[1] = ( pm->axis[0][1] * pp[0] + pm->axis[1][1] * pp[1] ) + pm->axis[2][1] * pp[2] + pm->origin[1];
            positionsOut[2] = ( pm->axis[0][2] * pp[0] + pm->axis[1][2] * pp[1] ) + pm->axis[2][2] * pp[2] + pm->origin[2];
            }
            additiveCount = vert->additiveWeightCount;
            if ( !additiveCount )
            {
                vertexData += sizeof( XSurfaceBlendVert ) - sizeof( float );
            }
            else
            {
                {
                float *out = positionsOut;
                out[0] *= vert->primaryWeight;
                out[1] *= vert->primaryWeight;
                out[2] *= vert->primaryWeight;
                }
                do
                {
                    {
                    const DObjSkelMat *am = (const DObjSkelMat *)( matrixBase + weighted->blend.boneMatrixOffset );
                    const float *ap = weighted->blend.position;
                    float aw = weighted->weight;
                    positionsOut[0] += ( ( am->axis[1][0] * ap[1] + am->axis[2][0] * ap[2] ) + ap[0] * am->axis[0][0] + am->origin[0] ) * aw;
                    positionsOut[1] += ( ( am->axis[0][1] * ap[0] + am->axis[2][1] * ap[2] ) + am->axis[1][1] * ap[1] + am->origin[1] ) * aw;
                    positionsOut[2] += ( ( am->axis[0][2] * ap[0] + am->axis[2][2] * ap[2] ) + am->axis[1][2] * ap[1] + am->origin[2] ) * aw;
                    }
                    --additiveCount;
                    ++weighted;
                }
                while ( additiveCount );
                vertexData += sizeof( XSurfaceBlendVert );
            }
            positionsOut += 3;
        }
    }
}

int __cdecl XModelGetNumLods(const XModel *model)
{
    return model->info->lodCount;
}

int __cdecl XModelGetModelFileCount(const XModel *model)
{
    return model->info->modelFileCount;
}

void __cdecl XModelSetTestLods(int lodIndex, float distance)
{
    if ( lodIndex == 0 )
        xmodel_testLodsEnabled = (unsigned char)(distance >= 0.0f);
    if ( distance < 0.0f )
        distance = 0.0f;
    xmodel_testLodDistances[lodIndex].distance = distance;
}

void __cdecl XModelSetTestLodDist(float distance)
{
    if ( distance > 0.0f )
        xmodel_testLodDist = distance;
    else
        xmodel_testLodDist = 0.0f;
}

int __cdecl XModelGetLodForDist(const XModel *model, float distance)
{
    const XModelLodInfo *lod;
    int lodCount;
    int lodIndex;

    if ( !xmodel_testLodsEnabled )
        lod = model->info->lodRecords;
    else
        lod = xmodel_testLodDistances;

    if ( xmodel_testLodDist != 0.0f )
        distance = xmodel_testLodDist;

    lodCount = model->info->lodCount;
    for ( lodIndex = 0; lodIndex < lodCount; ++lodIndex, ++lod )
    {
        if ( lod->distance == 0.0f )
            return lodIndex;
        if ( distance < lod->distance )
            return lodIndex;
    }
    return -1;
}

void __cdecl XModelGetBasePose(XModel *model, DObjSkelMat *basePose)
{
    extern void QuatMultiply(const float *,const float *,float *);
    const XModelPartsData *parts = model->info->parts->data;
    const XModelPartNameTableSlot *slot = parts->partNameTableSlot;
    const unsigned char *deltas = slot->parentPartDeltas;
    const short (*rotation)[4] = parts->baseRotations;
    const float (*translation)[3] = parts->baseTranslations;
    int totalPartCount = slot->partNameTable->count;
    float *row = (float *)basePose;
    int i;
    float q[4];

    for ( i = parts->rootPartCount; i; --i )
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 1.0f;
        row += 16;
    }

    for ( i = totalPartCount - parts->rootPartCount; i; --i )
    {
        q[0] = (float)(*rotation)[0] * 0.000030518509f;
        q[1] = (float)(*rotation)[1] * 0.000030518509f;
        q[2] = (float)(*rotation)[2] * 0.000030518509f;
        q[3] = (float)(*rotation)[3] * 0.000030518509f;
        QuatMultiply( q, &row[-16 * *deltas], row );
        ++rotation;
        row += 16;
        ++deltas;
    }

    for ( i = parts->rootPartCount; i; --i )
    {
        basePose->axis[0][0] = 1.0f; basePose->axis[0][1] = 0.0f; basePose->axis[0][2] = 0.0f;
        basePose->axis[1][0] = 0.0f; basePose->axis[1][1] = 1.0f; basePose->axis[1][2] = 0.0f;
        basePose->axis[2][0] = 0.0f; basePose->axis[2][1] = 0.0f; basePose->axis[2][2] = 1.0f;
        basePose->origin[2] = 0.0f;
        basePose->origin[1] = 0.0f;
        basePose->origin[0] = 0.0f;
        ++basePose;
    }

    deltas = slot->parentPartDeltas;
    for ( i = totalPartCount - parts->rootPartCount; i; --i )
    {
        const DObjSkelMat *parent;

        XModelExpandQuatToAxis( (float *)basePose );
        parent = basePose - *deltas;

        row = basePose->origin;
        row[0] = parent->axis[2][0] * (*translation)[2] + parent->axis[1][0] * (*translation)[1] + (*translation)[0] * parent->axis[0][0] + parent->origin[0];
        row[1] = ( parent->axis[2][1] * (*translation)[2] + parent->axis[1][1] * (*translation)[1] ) + parent->axis[0][1] * (*translation)[0] + parent->origin[1];
        row[2] = ( parent->axis[2][2] * (*translation)[2] + parent->axis[1][2] * (*translation)[1] ) + parent->axis[0][2] * (*translation)[0] + parent->origin[2];
        ++basePose;
        ++translation;
        ++deltas;
    }
}

extern qboolean CM_TraceBox( const float *start, const float *end,
                             const float *mins, const float *maxs,
                             float fraction );
float *__cdecl DObjMatrixInverseTransformVector43( float *mat, float *point, float *out );   /* dobj.cpp */

int __cdecl XModelTraceLine(
        int          model,
        trace_t     *work,
        const float *basePose,
        const float *start,
        const float *end,
        int          contentmask)
{
  unsigned char *collLod;
  unsigned char *surf;
  const float   *tris;
  const float   *tri;
  const float   *m;
  int            surfIndex;
  int            numTris, triIndex;
  int            boneIndex, hitBone;
  float          localStart[3];
  float          localEnd[3];
  float          delta[3];
  float          mid[3];
  float         dEndX, dStartX, denom, fracX, t, mid2X, uX, vX;
  float          dStart, dEnd, frac, u;
  float          fraction;
  float          normal[3];
  float         *normalOut;

  hitBone  = -1;
  collLod  = *(unsigned char **)(model + 4);
  for ( surfIndex = 0; surfIndex < *(int *)(collLod+0x44); surfIndex++ )
  {
    surf = *(unsigned char **)(collLod + 0x40) + 44 * surfIndex;

    if ( ( *(int *)(surf + 0x24) & contentmask ) == 0 )
      continue;

    fraction  = *(float *)work;
    boneIndex = *(int *)(surf + 0x20);
    m         = basePose + ( boneIndex << 4 );

    {
      float dx, dy, dz;
      dx = (float)start[0] - m[12];
      dy = (float)start[1] - m[13];
      dz = (float)start[2] - m[14];
      localStart[0] = dx * m[0] + dz * m[2]  + dy * m[1];
      localStart[1] = dx * m[4] + ( dy * m[5] + dz * m[6] );
      localStart[2] = dx * m[8] + dz * m[10] + dy * m[9];
      dx = (float)end[0] - m[12];
      dy = (float)end[1] - m[13];
      dz = (float)end[2] - m[14];
      localEnd[0] = ( dx * m[0] ) + dz * m[2] + dy * m[1];
      localEnd[1] = dz * m[6] + dy * m[5]  + dx * m[4];
      localEnd[2] = dx * m[8] + dz * m[10] + dy * m[9];
    }

    delta[0] = localEnd[0] - localStart[0];
    delta[1] = localEnd[1] - localStart[1];
    delta[2] = localEnd[2] - localStart[2];

    if ( CM_TraceBox( localStart, localEnd,
                      (const float *)( surf + 0x08 ),
                      (const float *)( surf + 0x14 ),
                      fraction ) != qfalse )
      continue;

    numTris = *(int *)(surf + 4);
    tris    = *(const float **)surf;

    for(triIndex=0;triIndex<*(int *)(surf+4);++triIndex)
    {
      tri = *(const float **)surf + 12 * triIndex;

      dEndX = localEnd[0] * tri[0] + localEnd[2] * tri[2] + localEnd[1] * tri[1] - tri[3];
      if ( dEndX >= 0.0f )
        continue;
      dEnd = (float)dEndX;

      dStartX = localStart[0] * tri[0] + localStart[2] * tri[2] + localStart[1] * tri[1] - tri[3];
      if ( dStartX <= 0.0f )
        continue;
      dStart = (float)dStartX;

      fracX = ( dStart - 0.125f ) / ( dStart - dEnd );
      if ( fracX >= *(float *)work )
        continue;
      frac = (float)fracX;

      t      = dStart / ( dStart - dEnd );
      mid[0] = (float)( delta[0] * t + localStart[0] );
      mid[1] = (float)( delta[1] * t + localStart[1] );
      mid2X  = t * delta[2] + localStart[2];
      mid[2] = (float)mid2X;

      uX = mid[2] * tri[6] + (float)mid[1] * tri[5] + (float)mid[0] * tri[4]
           - tri[7];
      if ( uX < -0.001f )
        continue;
      u = (float)uX;
      if ( u > 1.001f )
        continue;

      /* never stored; uses the float mid[2] */
      vX = (float)mid[2] * tri[10] + (float)mid[1] * tri[9]
           + (float)mid[0] * tri[8] - tri[11];
      if ( vX < -0.001f || u + vX > 1.001f )
        continue;

      *(unsigned char *)( (unsigned char *)work + 47 ) = 0;
      *(unsigned char *)( (unsigned char *)work + 46 ) = 0;
      *(float *)work                  = frac;
      *(int *)( (unsigned char *)work + 28 )           = *(int *)( surf + 0x28 );
      *(int *)( (unsigned char *)work + 32 )           = *(int *)( surf + 0x24 );
      hitBone                         = boneIndex;
      *(float *)( (unsigned char *)work + 16 )         = tri[0];
      *(float *)( (unsigned char *)work + 20 )         = tri[1];
      *(float *)( (unsigned char *)work + 24 )         = tri[2];
    }
  }

  if ( hitBone < 0 )
    return -1;

  m  = basePose + ( hitBone << 4 );
  normalOut = normal;
  normalOut[0] = m[8]  * *(float *)( (unsigned char *)work + 24 ) + m[4] * *(float *)( (unsigned char *)work + 20 )
       + m[0] * *(float *)( (unsigned char *)work + 16 );
  normalOut[1] = m[9]  * *(float *)( (unsigned char *)work + 24 ) + m[5] * *(float *)( (unsigned char *)work + 20 )
       + m[1] * *(float *)( (unsigned char *)work + 16 );
  normalOut[2] = m[10] * *(float *)( (unsigned char *)work + 24 ) + m[6] * *(float *)( (unsigned char *)work + 20 )
       + m[2] * *(float *)( (unsigned char *)work + 16 );
  VectorCopy( normal, ((float *)( (unsigned char *)work + 16 )) );

  return hitBone;
}

float *MatrixTransformVector( const float *in, float *m, float *out );   /* universal/com_math.c */

int __cdecl XModelGetStaticBounds( int model, const float *axis, float *mins,
                                   float *maxs )
{
  const XModelInfo *info = ( (const XModel *)model )->info;
  int   surfIndex;
  int   i;
  float corner[3];
  float transformed[3];

  if ( !info->collisionSurfaceCount )
    return 0;

  mins[0] = 3.4028235e38f;
  mins[1] = 3.4028235e38f;
  mins[2] = 3.4028235e38f;
  maxs[0] = -3.4028235e38f;
  maxs[1] = -3.4028235e38f;
  maxs[2] = -3.4028235e38f;

  for ( surfIndex = 0; surfIndex < info->collisionSurfaceCount; ++surfIndex )
  {
    const XModelCollSurf *surf = &info->collisionSurfaces[surfIndex];

    /* Rotate all 8 corners of the surface's expanded AABB and grow bounds. */
    for ( i = 0; i < 8; ++i )
    {
      corner[0] = ( i & 1 ) ? surf->expandedMins[0] : surf->expandedMaxs[0];
      corner[1] = ( i & 2 ) ? surf->expandedMins[1] : surf->expandedMaxs[1];
      corner[2] = ( i & 4 ) ? surf->expandedMins[2] : surf->expandedMaxs[2];
      MatrixTransformVector( corner, (float *)axis, transformed );

      if ( mins[0] > transformed[0] )
        mins[0] = transformed[0];
      if ( maxs[0] < transformed[0] )
        maxs[0] = transformed[0];
      if ( mins[1] > transformed[1] )
        mins[1] = transformed[1];
      if ( maxs[1] < transformed[1] )
        maxs[1] = transformed[1];
      if ( mins[2] > transformed[2] )
        mins[2] = transformed[2];
      if ( maxs[2] < transformed[2] )
        maxs[2] = transformed[2];
    }
  }
  return 1;
}

#ifdef __cplusplus
}
#endif
