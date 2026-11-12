#ifdef __cplusplus
extern "C" {
#endif

#include "../qcommon/qcommon.h"

#include "../script/scr_local.h"
#include "xanim_local.h"
/* ---- module-owned globals ---- */
int dobj_defaultTracePartRemapHandle = 0;

typedef struct DObjSkelMat_s {
    float axis[3][4];
    float origin[3];
    float pad3C;
} DObjSkelMat;

typedef struct DObjAnimMat_s {
    float quat[4];
    float weight;
    float trans[3];
} DObjAnimMat;

typedef struct XAnimEvalStorage_s {
    int evaluatedPartBits[4];
    int controlPartBits[4];
    int blockedPartBits[4];
    DObjSkelMat   basePose[1];
} XAnimEvalStorage;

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
    void            *deltaMotion;
    unsigned char   *compressedRotationBits;
} XAnimParts;

typedef struct DObjModel_s {
    void       *model;
    const char *tagName;
    short       negativeModelIndex;
    short       reserved0A;
} DObjModel;

typedef struct DObj_s {
    XAnimTree     *tree;
    void          *evalStorage;
    int            skelCacheKey;
    unsigned char *partRemapTable;
    unsigned short unknownState10;
    unsigned short scrNotifyId;
    unsigned short tracePartRemapHandle;
    unsigned char  childCount;
    unsigned char  partCount;
    unsigned int   childRefs[8];
    short          childModelIndices[8];
    unsigned char  childParentPartIndices[8];
    unsigned char  childPartBaseIndices[8];
} DObj;

typedef struct XModelPartNameTable_s {
    short          count;
    unsigned short handles[1];
} XModelPartNameTable;

typedef struct XModelPartNameTableSlot_s {
    XModelPartNameTable *partNameTable;
    unsigned char        parentPartDeltas[1];
} XModelPartNameTableSlot;

typedef struct XModelPartColl_s {
    float mins[3];
    float maxs[3];
    float center[3];
    float radiusSq;
} XModelPartColl;

typedef struct XModelPartsData_s {
    XModelPartNameTableSlot *partNameTableSlot;
    short           rootPartCount;
    short           pad06;
    XModelPartColl *partCollisions;
    short         (*baseRotations)[4];
    float         (*baseTranslations)[3];
    unsigned char  *partStateIndices;
} XModelPartsData;

typedef struct XModelPartsEntry_s {
    const char      *name;
    XModelPartsData *data;
    void           (*freeData)(struct XModelPartsEntry_s *);
} XModelPartsEntry;

typedef struct XModelLodInfo_s {
    int pad[3];
    unsigned short *surfaceNameTable;
    int surfs;
} XModelLodInfo;

typedef struct XModelInfo_s {
    XModelPartsEntry *parts;
    XModelLodInfo     lodRecords[3];
} XModelInfo;

typedef struct XModel_s {
    const char       *name;
    XModelPartsEntry **info;
    void            (*freeData)(struct XModel_s *);
} XModel;

#define DOBJ_CHILD_MODEL(d,i)   ( (XModel *)(d)->childRefs[i] )

#define SL_REFSTRING(h)     ( (char *)(void *)GetRefString_var \
                              + 8 * (unsigned int)(unsigned short)(h) )
#define SL_STRING(h)        ( (h) ? SL_REFSTRING(h) + 4 : (char *)0 )

#define DOBJ_TRACE_REMAP_PREFIX     16
#define DOBJ_TRACE_REMAP_STRING_TYPE 12
#define XANIM_FILENAME_STRING_TYPE   7
#define DOBJ_CHILD_PARENT_NONE      0xFF

#define DOBJ_BIT_SET(bits,i)    ( ((unsigned char *)(bits))[(i) >> 3] \
                                  |= (unsigned char)(1 << ((i) & 7)) )
#define DOBJ_BIT_TEST(bits,i)   ( ( ((const unsigned char *)(bits))[(i) >> 3] \
                                    & (1 << ((i) & 7)) ) != 0 )

extern XAnimInfo xanim_pool[2048];

extern int AllocVariable__Fv();
extern int ClearObjectInternal__FUs();
extern void *FS_GetDataForFile( const char *dir, const char *name, const char *ext );
extern int FreeVariable__FUs();
extern unsigned short GetVariableIndexInternal( unsigned short parentId,
                                                unsigned int name );
extern int RemoveRefToObject__FUs();
extern unsigned short SL_GetLowercaseStringOfLen( const char *text,
                                                  unsigned char user,
                                                  unsigned int size, int type );
extern unsigned short SL_GetStringOfLen( const char *text, unsigned char user,
                                         unsigned int size, int type );
extern const char *SL_ConvertToString( unsigned short handle );
extern void        SL_RemoveRefToStringOfLen( unsigned short handle,
                                              unsigned int size );
extern void        SL_RemoveRefToString( unsigned short handle );
extern void __cdecl XAnimClearTree( XAnimTree *tree );
extern void ReadQuat( const short *packed, short *out );
extern void ReadQuat2( const short *packed, short *out );
extern int __cdecl XModelGetLodForDist( const void *model, float distance );
extern int __cdecl XModelGetBoneIndex( const XModel *model, unsigned short name );
extern int __cdecl XModelGetContents( const XModel *model );
extern int XModelTraceLine( int model, int work, const float *basePose,
                       const float *start, const float *end, int contentmask );

void XAnimInitSmallTreePool()
{
  int nameBuf[5];

  Com_Memset(nameBuf, 0, 20);
  *(unsigned short *)&dobj_defaultTracePartRemapHandle = SL_GetStringOfLen((char *)nameBuf, 0, 0x11u, 12);
}

void Scr_FreeGameStringRef_m( void )
{
    if ( *(unsigned short *)&dobj_defaultTracePartRemapHandle ) {
        SL_RemoveRefToStringOfLen( *(unsigned short *)&dobj_defaultTracePartRemapHandle, 0x11 );
        *(unsigned short *)&dobj_defaultTracePartRemapHandle = 0;
    }
}

static inline int QuatToMatrix_m( const float *quat, float *mat )
{
  float  xx;
  float  yy;
  float  zz;
  float  lengthSq;
  float  scale2;
  float  xx2;
  float  yy2;
  float  zz2;
  float  xs;
  float  xy;
  float  xz;
  float  wx;
  float  ys;
  float  yz;
  float  wy;
  float  wz;
  int    result;

  xx = quat[0] * quat[0];
  yy = quat[1] * quat[1];
  zz = quat[2] * quat[2];
  lengthSq = quat[3] * quat[3] + zz + yy + xx;
  /* Degenerate (zero-length) quaternion -> identity. */
  if ( lengthSq != 0.0f )
  {
    scale2 = 2.0f / lengthSq;
    result = 0;
    xx2 = xx * scale2;
    yy2 = scale2 * yy;
    zz2 = scale2 * zz;
    xs  = scale2 * quat[0];
    xy  = xs * quat[1];
    xz  = xs * quat[2];
    wx  = xs * quat[3];
    ys  = scale2 * quat[1];
    yz  = ys * quat[2];
    wy  = ys * quat[3];
    wz  = quat[3] * quat[2] * scale2;
    mat[3]  = 0.0f;
    mat[7]  = 0.0f;
    mat[11] = 0.0f;
    mat[0]  = 1.0f - ( zz2 + yy2 );
    mat[1]  = wz + xy;
    mat[2]  = xz - wy;
    mat[4]  = xy - wz;
    mat[5]  = 1.0f - ( zz2 + xx2 );
    mat[6]  = yz + wx;
    mat[8]  = wy + xz;
    mat[9]  = yz - wx;
    mat[10] = 1.0f - ( yy2 + xx2 );
  }
  else
  {
    result = 0;
    mat[0]  = 1.0f;
    mat[1]  = 0.0f;
    mat[2]  = 0.0f;
    mat[4]  = 0.0f;
    mat[5]  = 1.0f;
    mat[6]  = 0.0f;
    mat[8]  = 0.0f;
    mat[9]  = 0.0f;
    mat[10] = 1.0f;
    mat[3]  = 0.0f;
    mat[7]  = 0.0f;
    mat[11] = 0.0f;
  }
  return result;
}

const char *__cdecl DObjGetBoneName( DObj *dobj, int boneIndex );

void __cdecl DObjDumpInfo( DObj *dobj )
{
    int i;
    int boneBase;
    int numModels;
    int numBones;
    int j;

    if ( !dobj ) {
        Com_Printf( "No Dobj\n" );
        return;
    }

    Com_Printf( "\nModels:\n" );
    numModels = dobj->childCount;
    boneBase  = 0;
    for ( i = 0; i < numModels; ++i ) {
        const XModel *model = DOBJ_CHILD_MODEL( dobj, i );

        Com_Printf( "%d: '%s'\n", boneBase, model->name );
        boneBase += (*model->info)->data->partNameTableSlot->partNameTable->count;
    }

    Com_Printf( "\nBones:\n" );
    numBones = dobj->partCount;
    for ( j = 0; j < numBones; ++j ) {
        Com_Printf( "Bone %d: '%s'\n", j, DObjGetBoneName( dobj, j ) );
    }

    if ( dobj->tracePartRemapHandle ) {
        const unsigned char *pair;

        Com_Printf( "\nPart duplicates:\n" );
        pair = (const unsigned char *)
                   SL_ConvertToString( dobj->tracePartRemapHandle )
               + DOBJ_TRACE_REMAP_PREFIX;

        while ( pair[0] ) {
            Com_Printf( "%d ('%s') -> %d ('%s')\n",
                        pair[0] - 1, DObjGetBoneName( dobj, pair[0] - 1 ),
                        pair[1] - 1, DObjGetBoneName( dobj, pair[1] - 1 ) );
            pair += 2;
        }
    } else {
        Com_Printf( "\nNo part duplicates.\n" );
    }

    Com_Printf( "\n" );
}

static float *__cdecl DObjMatrixTransformVector43InPlace( float *vec, float *mat )
{
  float outX;
  float outY;

  outX = mat[8] * vec[2] + mat[4] * vec[1] + vec[0] * mat[0] + mat[12];
  outY = ( mat[9] * vec[2] + mat[5] * vec[1] ) + mat[1] * vec[0] + mat[13];
  vec[2] = ( mat[10] * vec[2] + mat[6] * vec[1] ) + mat[2] * vec[0] + mat[14];
  vec[0] = outX;
  vec[1] = outY;
  return mat;
}

static float *__cdecl DObjQuatMultiplyIntoFirst( float *q, float *by )
{
  float temp[3];

  temp[0] = q[3] * by[0] + by[1] * q[2] + by[3] * q[0] - by[2] * q[1];
  temp[1] = by[3] * q[1] - by[0] * q[2] + q[3] * by[1] + by[2] * q[0];
  temp[2] = by[3] * q[2] + q[1] * by[0] - by[1] * q[0] + q[3] * by[2];
  q[3] = by[3] * q[3] - q[0] * by[0] - q[1] * by[1] - by[2] * q[2];
  q[0] = temp[0];
  q[1] = temp[1];
  q[2] = temp[2];
  return q;
}

static float *__cdecl DObjQuatMultiplyIntoSecond( float *by, float *q )
{
  float temp[3];

  temp[0] = by[3] * q[0] + q[1] * by[2] + q[3] * by[0] - q[2] * by[1];
  temp[1] = q[3] * by[1] - q[0] * by[2] + by[3] * q[1] + q[2] * by[0];
  temp[2] = q[3] * by[2] + by[1] * q[0] - q[1] * by[0] + by[3] * q[2];
  q[3] = q[3] * by[3] - by[0] * q[0] - by[1] * q[1] - q[2] * by[2];
  q[0] = temp[0];
  q[1] = temp[1];
  q[2] = temp[2];
  return q;
}

static int __cdecl DObjFindPartIndex( DObj *dobj, unsigned short nameHandle )
{
    int childIndex;
    int childCount = dobj->childCount;
    int partBase = 0;

    for ( childIndex = 0; childIndex < childCount; ++childIndex ) {
        XModel *model     = DOBJ_CHILD_MODEL( dobj, childIndex );
        int     localPart = XModelGetBoneIndex( model, nameHandle );

        if ( localPart >= 0 )
            return partBase + localPart;
        partBase += (*model->info)->data->partNameTableSlot->partNameTable->count;
    }
    return -1;
}

extern void *__cdecl _alloca(unsigned int);
void __cdecl DObjMeldModel_m( DObj *dobj )
{
    int                  childIndex;
    int                  partBase;
    XModel              *model;
    int                  localPart;
    int                  numParts;
    const unsigned short *handles;
    unsigned char       *remap;
    unsigned int         remapOffset;
    unsigned char        remappedRootPart;
    XModelPartNameTable *names;

    remap = (unsigned char*)_alloca(2*dobj->partCount+DOBJ_TRACE_REMAP_PREFIX+1);

    Com_Memset( remap, 0, DOBJ_TRACE_REMAP_PREFIX );

    partBase    = (*DOBJ_CHILD_MODEL( dobj, 0 )->info)->data->partNameTableSlot->partNameTable->count;
    remapOffset = DOBJ_TRACE_REMAP_PREFIX;

    childIndex = 1;
    while ( childIndex < (int)dobj->childCount ) {
        model = DOBJ_CHILD_MODEL( dobj, childIndex );

        if ( dobj->childParentPartIndices[childIndex] == DOBJ_CHILD_PARENT_NONE ) {
            names    = (*model->info)->data->partNameTableSlot->partNameTable;
            handles  = names->handles;
            numParts = names->count;
            remappedRootPart = 0;
            for ( localPart = 0; localPart < numParts; ++localPart ) {
                int target = DObjFindPartIndex( dobj, handles[localPart] );
                int source = partBase + localPart;

                if ( target != source ) {
                    if ( localPart == 0 ) {
                        remappedRootPart = 1;
                    }
                    remap[remapOffset] = (unsigned char)( source + 1 );
                    DOBJ_BIT_SET( remap, source );
                    ++remapOffset;
                    remap[remapOffset] = (unsigned char)( target + 1 );
                    ++remapOffset;
                }
            }

            if ( !remappedRootPart ) {
                Com_Printf( "WARNING: Attempting to meld model, but root part "
                            "'%s' of model '%s' not found in model '%s' or any "
                            "of its descendants\n",
                            SL_ConvertToString( handles[0] ),
                            model->name,
                            DOBJ_CHILD_MODEL( dobj, 0 )->name );
            }
        }

        ++childIndex;
        partBase += (*model->info)->data->partNameTableSlot->partNameTable->count;
    }

    if ( remapOffset > DOBJ_TRACE_REMAP_PREFIX ) {
        remap[remapOffset] = 0;
        ++remapOffset;
        dobj->tracePartRemapHandle =
            SL_GetStringOfLen( (const char *)remap, 0, remapOffset,
                               DOBJ_TRACE_REMAP_STRING_TYPE );
    } else {
        dobj->tracePartRemapHandle = (unsigned short)dobj_defaultTracePartRemapHandle;
    }
}

void __cdecl DObjGetHierarchyBits( DObj *dobj, int boneIndex, unsigned int *partBits )
{
    const char              *traceRemap;
    const unsigned char     *parentPartDeltas;
    XModelPartsData         *parts;
    XModel                  *model;
    int                      childBases[8];
    int                      childIndex;
    int                      childEnd;
    int                      numModels;
    int                      localPart;
    int                      slot;
    int                      parentLocal;
    const unsigned char     *pair;

    for ( childIndex = 0; childIndex < 4; ++childIndex )
        partBits[childIndex] = 0;
    numModels = dobj->childCount;

    if ( !dobj->tracePartRemapHandle ) {
        DObjMeldModel_m( dobj );
    }
    traceRemap = SL_ConvertToString( dobj->tracePartRemapHandle );

    childBases[0] = 0;
    childIndex    = 0;
    slot          = 0;
    parts         = (*DOBJ_CHILD_MODEL( dobj, 0 )->info)->data;
    childEnd      = parts->partNameTableSlot->partNameTable->count;

    while ( childEnd <= boneIndex ) {
        ++childIndex;
        ++slot;
        if ( childIndex == numModels ) {
            return;
        }
        model = DOBJ_CHILD_MODEL( dobj, childIndex );
        childBases[slot] = childEnd;
        parts    = (*model->info)->data;
        childEnd = childBases[childIndex] + parts->partNameTableSlot->partNameTable->count;
    }

    parentPartDeltas = parts->partNameTableSlot->parentPartDeltas;

    for ( ;; ) {
        localPart = boneIndex - childBases[childIndex];

        for ( ;; ) {
            DOBJ_BIT_SET( partBits, boneIndex );

            if ( !( traceRemap[boneIndex >> 3] & ( 1 << ( boneIndex & 7 ) ) ) ) {
                parentLocal = localPart - parts->rootPartCount;
                if ( parentLocal >= 0 ) {
                    boneIndex -= parentPartDeltas[parentLocal];
                    break;
                }
                boneIndex = dobj->childParentPartIndices[childIndex];
                if ( boneIndex == DOBJ_CHILD_PARENT_NONE ) {
                    return;
                }
            } else {
                for ( pair = (const unsigned char *)traceRemap + DOBJ_TRACE_REMAP_PREFIX;
                      boneIndex != (int)pair[0] - 1; pair += 2 ) {
                }
                boneIndex = (int)pair[1] - 1;
            }

            do {
                --childIndex;
                localPart = boneIndex - childBases[childIndex];
            } while ( localPart < 0 );

            parts            = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
            parentPartDeltas = parts->partNameTableSlot->parentPartDeltas;
        }
    }
}

void __cdecl DObjBackfillParentPartBits( DObj *dobj, unsigned char *partBits )
{
    int                      childBases[8];
    int                      childIndex;
    const unsigned char     *remapPairs;
    const unsigned char     *parentPartDeltas;
    const char              *traceRemap;
    XModelPartsData         *parts;
    int                      childEnd;
    int                      boneIndex;
    int                      localPart;
    int                      parentPart;
    const unsigned char     *pair;

    boneIndex = (int)dobj->partCount - 1;

    if ( !dobj->tracePartRemapHandle ) {
        DObjMeldModel_m( dobj );
    }
    traceRemap = SL_ConvertToString( dobj->tracePartRemapHandle );
    remapPairs = (const unsigned char *)traceRemap + DOBJ_TRACE_REMAP_PREFIX;

    childBases[0] = 0;
    childIndex    = 0;
    parts         = (*DOBJ_CHILD_MODEL( dobj, 0 )->info)->data;
    childEnd      = parts->partNameTableSlot->partNameTable->count;

    while ( childEnd <= boneIndex ) {
        ++childIndex;
        childBases[childIndex] = childEnd;
        parts     = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
        childEnd += parts->partNameTableSlot->partNameTable->count;
    }
    parentPartDeltas = parts->partNameTableSlot->parentPartDeltas;

    for ( ;; ) {
        localPart = boneIndex - childBases[childIndex];
        if ( localPart < 0 ) {
            --childIndex;
            if ( childIndex < 0 ) {
                return;
            }
            parts            = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
            parentPartDeltas = parts->partNameTableSlot->parentPartDeltas;
            continue;
        }

        if ( !partBits[boneIndex >> 3] & ( 1 << ( boneIndex & 7 ) ) ) {
            --boneIndex;
            continue;
        }

        if ( !( traceRemap[boneIndex >> 3] & ( 1 << ( boneIndex & 7 ) ) ) ) {
            localPart -= parts->rootPartCount;
            if ( localPart >= 0 ) {
                parentPart = boneIndex - parentPartDeltas[localPart];
            } else {
                parentPart = dobj->childParentPartIndices[childIndex];
                if ( parentPart == DOBJ_CHILD_PARENT_NONE ) {
                    --boneIndex;
                    continue;
                }
            }
        } else {
            for ( pair = remapPairs; boneIndex != (int)pair[0] - 1; pair += 2 ) {
            }
            parentPart = (int)pair[1] - 1;
        }

        DOBJ_BIT_SET( partBits, parentPart );
        --boneIndex;
    }
}

int DObjSkelIsBoneUpToDate( DObj *dobj, int boneIndex )
{
    XAnimEvalStorage *storage = (XAnimEvalStorage *)dobj->evalStorage;
    return ( ((const char *)storage->blockedPartBits)[boneIndex >> 3]
             & ( 1 << ( boneIndex & 7 ) ) ) != 0;
}

int DObjSkelAreBonesUpToDate( DObj *dobj, const int *partBits )
{
    XAnimEvalStorage *storage = (XAnimEvalStorage *)dobj->evalStorage;
    int               i;

    for ( i = 0; i < 4; i++ )
    {
        if ( partBits[i] & ~storage->blockedPartBits[i] )
            return 0;
    }
    return 1;
}

void __cdecl DObjCalcSkel( DObj *dobj, const unsigned int *partBits )
{
    XAnimEvalStorage    *storage;
    unsigned int        *storageBits;
    unsigned int         blockedOrNotRequested[4];
    unsigned int         buildBits[4];
    unsigned int         skipQuatBits[4];
    const unsigned char *traceRemap;
    const unsigned int  *traceBits;
    const unsigned char *remapPair;
    const unsigned char *remapStart;
    DObjSkelMat         *matrices;
    DObjSkelMat         *matrix;
    DObjAnimMat         *evalParts;
    DObjAnimMat         *evalPart;
    int                  word;
    int                  childIndex;
    int                  childCount;
    int                  globalPart;
    unsigned char        allBlocked;
    XModelPartsData     *parts;

    storage     = (XAnimEvalStorage *)dobj->evalStorage;
    storageBits = (unsigned int *)storage->evaluatedPartBits;
    allBlocked  = 1;

    for ( word = 0; word < 4; ++word ) {
        blockedOrNotRequested[word] = storageBits[8 + word] | ~partBits[word];
        if ( ~blockedOrNotRequested[word] ) {
            allBlocked = 0;
        }
    }
    if ( allBlocked ) {
        return;
    }

    if ( !dobj->tracePartRemapHandle ) {
        DObjMeldModel_m( dobj );
    }
    traceRemap = (const unsigned char *)
                     SL_ConvertToString( dobj->tracePartRemapHandle );
    traceBits  = (const unsigned int *)traceRemap;
    remapStart = traceRemap + DOBJ_TRACE_REMAP_PREFIX;

    for ( word = 0; word < 4; ++word ) {
        storageBits[8 + word] |= partBits[word];
        buildBits[word]    = storageBits[4 + word] & ~blockedOrNotRequested[word];
        skipQuatBits[word] = traceBits[word] | blockedOrNotRequested[word] | buildBits[word];
    }

    childCount = dobj->childCount;
    remapPair  = remapStart;
    globalPart = 0;
    evalParts  = (DObjAnimMat *)&storage->basePose[dobj->partCount];

    for ( word = 0; word < 4; ++word ) {
        buildBits[word] |= ~skipQuatBits[word];
    }

    matrices   = storage->basePose;
    evalPart   = evalParts;

    for ( childIndex = 0; childIndex < childCount; ++childIndex ) {
        const unsigned char *parentPartDeltas;
        const DObjAnimMat   *duplicate;
        unsigned char        parentPart;
        int                  remaining;
        int                  byteIndex;
        int                  bit;

        parentPart = dobj->childParentPartIndices[childIndex];
        parts      = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;

        if ( parentPart == DOBJ_CHILD_PARENT_NONE ) {
            for ( remaining = parts->rootPartCount; remaining; --remaining ) {
                byteIndex = globalPart >> 3;
                bit       = 1 << ( globalPart & 7 );
                if ( !( ( (const char *)buildBits )[byteIndex] & bit )
                  && globalPart == remapPair[0] - 1 ) {
                    remapPair += 2;
                    if ( !( ( (const char *)blockedOrNotRequested )[byteIndex] & bit ) ) {
                        duplicate = &evalParts[remapPair[-1] - 1];
                        evalPart->quat[0] = duplicate->quat[0];
                        evalPart->quat[1] = duplicate->quat[1];
                        evalPart->quat[2] = duplicate->quat[2];
                        evalPart->quat[3] = duplicate->quat[3];
                    }
                }
                ++evalPart;
                ++globalPart;
            }
        } else {
            DObjAnimMat *parentEvalPart = &evalParts[parentPart];

            for ( remaining = parts->rootPartCount; remaining; --remaining ) {
                byteIndex = globalPart >> 3;
                bit       = 1 << ( globalPart & 7 );
                if ( !( ( (const char *)skipQuatBits )[byteIndex] & bit ) ) {
                    DObjQuatMultiplyIntoFirst( evalPart->quat, parentEvalPart->quat );
                } else if ( ( (const char *)buildBits )[byteIndex] & bit ) {
                    DObjQuatMultiplyIntoSecond( parentEvalPart->quat, evalPart->quat );
                }
                ++evalPart;
                ++globalPart;
            }
        }

        parentPartDeltas = parts->partNameTableSlot->parentPartDeltas;
        for ( remaining = parts->partNameTableSlot->partNameTable->count - parts->rootPartCount;
              remaining; --remaining ) {
            byteIndex = globalPart >> 3;
            bit       = 1 << ( globalPart & 7 );
            if ( !( ( (const char *)skipQuatBits )[byteIndex] & bit ) ) {
                DObjQuatMultiplyIntoFirst( evalPart->quat, ( evalPart - *parentPartDeltas )->quat );
            } else if ( ( (const char *)buildBits )[byteIndex] & bit ) {
                DObjQuatMultiplyIntoSecond( ( evalPart - *parentPartDeltas )->quat, evalPart->quat );
            } else if ( globalPart == remapPair[0] - 1 ) {
                remapPair += 2;
                if ( !( ( (const char *)blockedOrNotRequested )[byteIndex] & bit ) ) {
                    duplicate = &evalParts[remapPair[-1] - 1];
                    evalPart->quat[0] = duplicate->quat[0];
                    evalPart->quat[1] = duplicate->quat[1];
                    evalPart->quat[2] = duplicate->quat[2];
                    evalPart->quat[3] = duplicate->quat[3];
                }
            }
            ++evalPart;
            ++parentPartDeltas;
            ++globalPart;
        }
    }

    remapPair  = remapStart;
    globalPart = 0;
    evalPart   = evalParts;
    matrix     = matrices;

    for ( childIndex = 0; childIndex < childCount; ++childIndex ) {
        const unsigned char *parentPartDeltas;
        float              (*baseTranslations)[3];
        int                  rootPartCount;
        int                  partCount;
        unsigned char        parentPart;
        int                  remaining;
        int                  byteIndex;
        int                  bit;

        parts      = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
        parentPart = dobj->childParentPartIndices[childIndex];

        if ( parentPart == DOBJ_CHILD_PARENT_NONE ) {
            for ( remaining = parts->rootPartCount; remaining; --remaining ) {
                byteIndex = globalPart >> 3;
                bit       = 1 << ( globalPart & 7 );
                if ( ( (const char *)buildBits )[byteIndex] & bit ) {
                    QuatToMatrix_m( evalPart->quat, (float *)matrix );
                    matrix->origin[0] = evalPart->trans[0];
                    matrix->origin[1] = evalPart->trans[1];
                    matrix->origin[2] = evalPart->trans[2];
                    matrix->pad3C     = 0.0f;
                } else if ( globalPart == remapPair[0] - 1 ) {
                    remapPair += 2;
                    if ( !( ( (const char *)blockedOrNotRequested )[byteIndex] & bit ) ) {
                        int duplicatePart = remapPair[-1] - 1;
                        const DObjAnimMat *duplicate = &evalParts[duplicatePart];
                        const DObjSkelMat *duplicateMatrix = &matrices[duplicatePart];

                        evalPart->trans[0] = duplicate->trans[0];
                        evalPart->trans[1] = duplicate->trans[1];
                        evalPart->trans[2] = duplicate->trans[2];
                        *matrix = *duplicateMatrix;
                    }
                }
                ++evalPart;
                ++matrix;
                ++globalPart;
            }
        } else {
            DObjSkelMat *parentMatrix = &matrices[parentPart];

            for ( remaining = parts->rootPartCount; remaining; --remaining ) {
                byteIndex = globalPart >> 3;
                bit       = 1 << ( globalPart & 7 );
                if ( ( (const char *)buildBits )[byteIndex] & bit ) {
                    QuatToMatrix_m( evalPart->quat, (float *)matrix );
                    DObjMatrixTransformVector43InPlace( evalPart->trans, (float *)parentMatrix );
                    matrix->origin[0] = evalPart->trans[0];
                    matrix->origin[1] = evalPart->trans[1];
                    matrix->origin[2] = evalPart->trans[2];
                    matrix->pad3C     = 0.0f;
                }
                ++evalPart;
                ++matrix;
                ++globalPart;
            }
        }

        rootPartCount    = parts->rootPartCount;
        partCount        = parts->partNameTableSlot->partNameTable->count;
        baseTranslations = parts->baseTranslations;
        parentPartDeltas = parts->partNameTableSlot->parentPartDeltas;
        for ( remaining = partCount - rootPartCount;
              remaining; --remaining ) {
            byteIndex = globalPart >> 3;
            bit       = 1 << ( globalPart & 7 );
            if ( ( (const char *)buildBits )[byteIndex] & bit ) {
                QuatToMatrix_m( evalPart->quat, (float *)matrix );
                evalPart->trans[0] = ( *baseTranslations )[0] + evalPart->trans[0];
                evalPart->trans[1] = ( *baseTranslations )[1] + evalPart->trans[1];
                evalPart->trans[2] = ( *baseTranslations )[2] + evalPart->trans[2];
                {
                    float *vec = evalPart->trans;
                    float *mat = (float *)( matrix - *parentPartDeltas );
                    float  outX;
                    float  outY;
                    float  outZ;

                    outX = mat[8] * vec[2] + mat[4] * vec[1] + vec[0] * mat[0] + mat[12];
                    outY = mat[1] * vec[0] + mat[9] * vec[2] + mat[5] * vec[1] + mat[13];
                    outZ = mat[2] * vec[0] + mat[10] * vec[2] + mat[6] * vec[1] + mat[14];
                    vec[2] = outZ;
                    vec[0] = outX;
                    vec[1] = outY;
                }
                matrix->origin[0] = ( evalPart->trans[0] );
                matrix->origin[1] = evalPart->trans[1];
                matrix->origin[2] = evalPart->trans[2];
                matrix->pad3C     = 0.0f;
            } else if ( globalPart == remapPair[0] - 1 ) {
                remapPair += 2;
                if ( !( ( (const char *)blockedOrNotRequested )[byteIndex] & bit ) ) {
                    int duplicatePart = remapPair[-1] - 1;
                    const DObjAnimMat *duplicate = &evalParts[duplicatePart];
                    const DObjSkelMat *duplicateMatrix = &matrices[duplicatePart];

                    evalPart->trans[0] = duplicate->trans[0];
                    evalPart->trans[1] = duplicate->trans[1];
                    evalPart->trans[2] = duplicate->trans[2];
                    *matrix = *duplicateMatrix;
                }
            }
            ++baseTranslations;
            ++evalPart;
            ++matrix;
            ++parentPartDeltas;
            ++globalPart;
        }
    }
}

DObjSkelMat *__cdecl DObjBasePoseForChild(DObj *dobj, int childIndex)
{
  XAnimEvalStorage *storage = (XAnimEvalStorage *)dobj->evalStorage;

  return &storage->basePose[dobj->childPartBaseIndices[childIndex]];
}

int __cdecl XModelNumBones( const XModel *model );                          /* xmodel.cpp */
int __cdecl XModelGetBoneIndex( const XModel *model, unsigned short name ); /* xmodel.cpp */
void __cdecl XModelGetBounds( const XModel *model, float *mins, float *maxs ); /* xmodel.cpp */

void __cdecl DObjCreate( const DObjModel *models, unsigned short modelCount, XAnimTree *tree,
                          DObj *dobj, unsigned short scrNotifyId )
{
    int modelIndex;
    int numBones;
    const XModel *model;
    int childIndex;
    const DObjModel *dobjModel;
    int total;

    dobj->tree                = tree;
    dobj->evalStorage          = 0;
    dobj->skelCacheKey         = 0;
    dobj->scrNotifyId          = scrNotifyId;
    dobj->tracePartRemapHandle = 0;

    if ( tree ) {
        int            nodeCount = tree->sourceTree->nodeCount;
        unsigned char *generationSlot;
        unsigned char  generation;
        struct {
            int headerSize;
            int remapCount;
        } layout;

        layout.headerSize = 2 * nodeCount + 8;
        {
            int oddCount = 2 * nodeCount + 1;

            layout.remapCount = oddCount + nodeCount;
        }
        dobj->partRemapTable = (unsigned char *)tree + layout.headerSize + layout.remapCount * tree->partRemapTableSelector;
        generationSlot = &dobj->partRemapTable[2 * nodeCount];
        generation = *generationSlot + 1;
        if ( !generation ) {
            generation = 1;
            Com_Memset( generationSlot + 1, 0, nodeCount );
        }
        *generationSlot = generation;
        tree->partRemapTableSelector = 1 - tree->partRemapTableSelector;
    } else {
        dobj->partRemapTable = 0;
    }

    childIndex = 0;
    numBones   = 0;

    dobjModel = models;
    for ( modelIndex = 0; modelIndex < (int)modelCount; ++modelIndex, ++dobjModel ) {
        const char   *tagName;

        model = (const XModel *)dobjModel->model;

        dobj->childRefs[childIndex]              = (unsigned int)model;
        dobj->childParentPartIndices[childIndex] = DOBJ_CHILD_PARENT_NONE;
        dobj->childModelIndices[childIndex]      = dobjModel->negativeModelIndex;
        dobj->childPartBaseIndices[childIndex]   = (unsigned char)numBones;

        if ( modelIndex && ( tagName = dobjModel->tagName ) != 0 && *tagName ) {
            unsigned short tagHandle = SL_FindString( tagName );
            int            j;

            if ( tagHandle ) {
                for ( j = 0; j < childIndex; ++j ) {
                    int boneIndex = XModelGetBoneIndex( DOBJ_CHILD_MODEL( dobj, j ), tagHandle );

                    if ( boneIndex >= 0 ) {
                        dobj->childParentPartIndices[childIndex] =
                            (unsigned char)( boneIndex + dobj->childPartBaseIndices[j] );
                        goto foundParent;
                    }
                }
            }
            Com_Printf( "WARNING: Part '%s' not found in model '%s' or any of "
                        "its descendants\n",
                        tagName, DOBJ_CHILD_MODEL( dobj, 0 )->name );
            continue;
        }
foundParent:
        total = numBones + (*model->info)->data->partNameTableSlot->partNameTable->count;
        if ( total >= 128 ) {
            Com_Error( ERR_DROP, "\025dobj for xmodel '%s' has more than %d bones",
                       DOBJ_CHILD_MODEL( dobj, 0 )->name, 127 );
            break;
        }
        numBones = total;
        ++childIndex;
    }

    dobj->childCount = (unsigned char)childIndex;
    dobj->partCount  = (unsigned char)numBones;
}

void __cdecl DObjFree( DObj *dobj, unsigned int releaseTree )
{
    XAnimTree      *tree;

    tree = dobj->tree;
    if ( tree ) {
        if ( releaseTree ) {
            XAnimClearTree( tree );
        }
        if ( dobj->partRemapTable == (unsigned char *)tree + 8 + 2 * tree->sourceTree->nodeCount ) {
            tree->partRemapTableSelector = 0;
        } else {
            tree->partRemapTableSelector = 1;
        }
        dobj->partRemapTable = 0;
        dobj->tree           = 0;
    }

    if ( dobj->tracePartRemapHandle ) {
        if ( dobj->tracePartRemapHandle
             != (unsigned short)dobj_defaultTracePartRemapHandle ) {
            SL_RemoveRefToStringOfLen(
                dobj->tracePartRemapHandle,
                (unsigned int)strlen( SL_ConvertToString( dobj->tracePartRemapHandle )
                                      + DOBJ_TRACE_REMAP_PREFIX )
                    + DOBJ_TRACE_REMAP_PREFIX + 1 );
        }
        dobj->tracePartRemapHandle = 0;
    }
}

int __cdecl DObjEvalStorageSize(DObj *dobj)
{
  return (int)sizeof(DObjSkelMat) * dobj->partCount
       + (int)sizeof(DObjAnimMat) * dobj->partCount
       + 48;
}

int __cdecl DObjRefreshEvalStorageKey(DObj *dobj, int skelCacheKey)
{
  if ( dobj->skelCacheKey == skelCacheKey )
    return dobj->evalStorage != 0;
  dobj->skelCacheKey    = skelCacheKey;
  dobj->unknownState10  = 0;
  dobj->evalStorage     = 0;
  return 0;
}

int __cdecl DObjEvalStorageIsCurrent(DObj *dobj, int skelCacheKey)
{
  return dobj->skelCacheKey == skelCacheKey && dobj->evalStorage != 0;
}

void __cdecl DObjBindEvalStorage(DObj *dobj, void *storage)
{
  XAnimEvalStorage *s = (XAnimEvalStorage *)storage;
  int i;

  dobj->evalStorage = storage;
  for ( i = 0; i < 4; i++ )
  {
    s->evaluatedPartBits[i] = 0;
    s->controlPartBits[i]   = 0;
    s->blockedPartBits[i]   = 0;
  }
}

int __cdecl DObjGetChildCount(DObj *dobj)
{
  return dobj->childCount;
}

int __cdecl DObjGetChildRef(DObj *dobj, int childIndex)
{
  return (int)dobj->childRefs[childIndex];
}

void __cdecl DObjGetBounds( DObj *dobj, float *mins, float *maxs )
{
    XModelGetBounds( DOBJ_CHILD_MODEL( dobj, 0 ), mins, maxs );
}

DObjAnimMat *__cdecl DObjEvalStorageSeedOutput(DObj *dobj)
{
  XAnimEvalStorage *storage = (XAnimEvalStorage *)dobj->evalStorage;

  return (DObjAnimMat *)&storage->basePose[dobj->partCount];
}

void __cdecl DObjBuildPartCollisionTable( DObj *dobj, XModelPartColl **out )
{
    int childIndex;

    for ( childIndex = 0; childIndex < (int)dobj->childCount; ++childIndex ) {
        XModelPartsData *parts = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
        int               count = parts->partNameTableSlot->partNameTable->count;
        int               localPart;

        for ( localPart = 0; localPart < count; ++localPart, ++out ) {
            *out = &parts->partCollisions[localPart];
        }
    }
}

int __cdecl DObjMarkRotTransIndex(DObj *dobj, const unsigned char *partBits, int boneIndex)
{
  int byteI = boneIndex >> 3;
  int mask  = 1 << (boneIndex & 7);
  XAnimEvalStorage *storage;

  if ( (((const char *)partBits)[byteI] & mask) == 0 )
    return 0;
  storage = (XAnimEvalStorage *)dobj->evalStorage;
  if ( (((char *)storage->blockedPartBits)[byteI] & mask) != 0 )
    return 0;
  ((unsigned char *)storage->evaluatedPartBits)[byteI] |= (unsigned char)mask;
  return 1;
}

int __cdecl DObjMarkControlRotTransIndex(DObj *dobj, const unsigned char *partBits, int boneIndex)
{
  int byteI = boneIndex >> 3;
  int mask  = 1 << (boneIndex & 7);
  XAnimEvalStorage *storage;

  if ( (((const char *)partBits)[byteI] & mask) == 0 )
    return 0;
  storage = (XAnimEvalStorage *)dobj->evalStorage;
  if ( (((char *)storage->blockedPartBits)[byteI] & mask) != 0 )
    return 0;
  ((char *)storage->controlPartBits)[byteI]   |= (char)mask;
  ((unsigned char *)storage->evaluatedPartBits)[byteI] |= (unsigned char)mask;
  return 1;
}

__declspec(noinline) int __cdecl DObjGetNumSurfaces( DObj *dobj, const int *lodIndices )
{
    int childIndex;
    int result = 0;

    for ( childIndex = (int)dobj->childCount - 1; childIndex >= 0; --childIndex ) {
        int lod = lodIndices[childIndex];

        if ( lod >= 0 ) {
            int         surfs = ( (const XModelInfo *)DOBJ_CHILD_MODEL( dobj, childIndex )->info )->lodRecords[lod].surfs;

            if ( surfs ) {
                result += *(short *)( *(int *)( surfs + 4 ) + 4 );
            }
        }
    }
    return result;
}

int __cdecl DObjGetSurface( DObj *dobj, int childIndex, int surfaceIndex, const int *lodIndices )
{
    const char *info     = (const char *)DOBJ_CHILD_MODEL( dobj, childIndex )->info;
    int          lod       = lodIndices[childIndex];
    int          lodRecord = ( (const XModelInfo *)info )->lodRecords[lod].surfs;
    int          surfsHdr  = *(int *)( lodRecord + 4 );
    int         *surfaces  = *(int **)( surfsHdr + 8 );

    return surfaces[surfaceIndex];
}

const char *__cdecl DObjGetBoneName_m( DObj *dobj, int childIndex,
                                       int surfaceIndex, const int *lodIndices )
{
    const char    *info = (const char *)DOBJ_CHILD_MODEL( dobj, childIndex )->info;
    int            lod  = lodIndices[childIndex];
    unsigned short handle;

    handle = ( (const XModelInfo *)info )->lodRecords[lod].surfaceNameTable[surfaceIndex];

    if ( handle ) {
        return SL_ConvertToString( handle );
    }
    return "DEFAULT";
}

typedef struct DObjSurfaceRef_s {
    short childIndex;
    short surfaceIndex;
} DObjSurfaceRef;

typedef struct DObjSurfaceBits_s {
    short        hdr[4];
    unsigned int boneUsage[4];
} DObjSurfaceBits;

void __cdecl DObjGetSurfaces( DObj *dobj, DObjSurfaceRef *out, unsigned int *partBits,
                        const int *lodIndices )
{
    int childCount;
    int i;
    int childIndex;

    Com_Memset( partBits, 0, 16 );

    childCount = dobj->childCount;
    for ( childIndex = 0; childIndex < childCount; ++childIndex ) {
        int           lod;
        const XModel *model;
        int           surfsField;
        int           boneCount;
        int           surfsHdr;
        int           surfaceCount;
        DObjSurfaceBits **surfaces;
        int           childBaseBit;
        int           extraWords;
        int           shift;
        int           carryShift;
        int           destWord;
        int           k;
        int           dest;

        lod = lodIndices[childIndex];
        if ( lod < 0 )
            continue;

        model      = DOBJ_CHILD_MODEL( dobj, childIndex );
        surfsField = ( (const XModelInfo *)model->info )->lodRecords[lod].surfs;
        if ( !surfsField )
            continue;

        boneCount    = (*model->info)->data->partNameTableSlot->partNameTable->count;
        extraWords   = ( boneCount - 1 ) >> 5;
        surfsHdr     = *(int *)( surfsField + 4 );
        surfaceCount = *(short *)( surfsHdr + 4 );
        childBaseBit = dobj->childPartBaseIndices[childIndex];
        surfaces     = *(DObjSurfaceBits ***)( surfsHdr + 8 );
        destWord     = childBaseBit >> 5;
        shift        = childBaseBit & 0x1F;

        if ( shift ) {
            carryShift = 32 - shift;

            for ( i = 0; i < surfaceCount; ++i, ++out, ++surfaces ) {
                out->surfaceIndex = (short)i;
                out->childIndex   = (short)childIndex;

                partBits[destWord] |= (*surfaces)->boneUsage[0] << shift;
                dest = destWord + 1;
                for ( k = 0; k < extraWords; ++k ) {
                    partBits[dest] |= ( (*surfaces)->boneUsage[k] >> carryShift ) | ( (*surfaces)->boneUsage[k + 1] << shift );
                    ++dest;
                }
                partBits[dest] |= (*surfaces)->boneUsage[k] >> carryShift;
            }
        } else {
            for ( i = 0; i < surfaceCount; ++i, ++out, ++surfaces ) {
                out->surfaceIndex = (short)i;
                out->childIndex   = (short)childIndex;
                dest = destWord;
                for ( k = 0; k <= extraWords; ++k ) {
                    partBits[dest] |= (*surfaces)->boneUsage[k];
                    ++dest;
                }
            }
        }
    }
    return;
}

int __cdecl DObjGetBoneIndex( DObj *dobj, const char *tagName )
{
    unsigned short handle = SL_FindLowercaseString( tagName );
    int boneIndex;

    if ( handle )
        boneIndex = DObjFindPartIndex( dobj, handle );
    else
        boneIndex = -1;
    return boneIndex;
}

const char *__cdecl DObjGetBoneName( DObj *dobj, int boneIndex )
{
    XModelPartNameTable *names;
    int                  base;
    int                  childIndex;
    int                  childCount;
    int                  localIndex;
    XModel              *model;

    childCount = dobj->childCount;
    base       = 0;
    for ( childIndex = 0; childIndex < childCount; ++childIndex ) {
        model      = DOBJ_CHILD_MODEL( dobj, childIndex );
        names      = (*model->info)->data->partNameTableSlot->partNameTable;
        localIndex = boneIndex - base;
        if ( localIndex < names->count ) {
            return SL_ConvertToString( names->handles[localIndex] );
        }
        base += (*model->info)->data->partNameTableSlot->partNameTable->count;
    }
    return 0;
}

XAnimTree *__cdecl DObjGetTree(DObj *dobj)
{
  return dobj->tree;
}

extern int __cdecl XModelBad( const XModel *model );

int __cdecl DObjHasDefaultModel( DObj *dobj )
{
    int childIndex;

    for ( childIndex = (int)dobj->childCount - 1; childIndex >= 0; --childIndex ) {
        if ( XModelBad( DOBJ_CHILD_MODEL( dobj, childIndex ) ) )
            return 1;
    }
    return 0;
}

int __cdecl DObjNumBones(DObj *dobj)
{
  return dobj->partCount;
}

static float *__cdecl DObjMatrixTransformVector43( const float *vec, float *mat, float *out )
{
  out[0] = vec[0] * mat[0] + vec[1] * mat[4] + vec[2] * mat[8] + mat[12];
  out[1] = vec[0] * mat[1] + vec[1] * mat[5] + vec[2] * mat[9] + mat[13];
  out[2] = vec[0] * mat[2] + vec[1] * mat[6] + vec[2] * mat[10] + mat[14];
  return mat;
}

static float *__cdecl DObjMatrixInverseTransformVector43( float *mat, float *point, float *out )
{
  float diff[3];

  VectorSubtract( point, mat + 12, diff );
  out[0] = DotProduct( diff, mat );
  out[1] = DotProduct( diff, mat + 4 );
  out[2] = DotProduct( diff, mat + 8 );
  return mat;
}

typedef struct DObjTrace_s {
    float          fraction;
    int            surfaceFlags;
    float          normal[3];
    unsigned short partName;
    unsigned short partGroup;
    unsigned char  startsolid;
    unsigned char  allsolid;
    unsigned char  pad1A[2];
} DObjTrace;

#ifdef COD1_X87_LOCALS
void DObjTraceParts( DObj *dobj, const float *start, const float *end,
                     const unsigned char *partState, DObjTrace *trace )
{
    float                delta[3];
    float                center[3];
    float                startToCenter[3];
    float                endToCenter[3];
    float                offset[3];
    float                localStart[3];
    float                localEnd[3];
    unsigned short       remappedPartStateIndices[128];
    float                invLenSq;
    XModelPartsData     *parts;
    int                  numParts;
    unsigned char        startInside;
    unsigned char        endInside;
    int                  localPart;
    float                hitSign;
    int                  hitAxis;
    int                  globalPart;
    int                  childIndex;
    unsigned int         bestPriority;
    unsigned int         partPriority;
    XModelPartNameTable *names;
    const unsigned char *remapPair;
    DObjSkelMat         *basePose;
    unsigned short       partStateIndex;
    unsigned char        parentIndex;
    XModelPartColl      *part;
    float                projection;
    float                distSq;
    float                radiusDelta;
    float                enter;
    float                exitFrac;
    float                sign;
    const float         *bounds;
    int                  axis;

    VectorSubtract( end, start, delta );
    invLenSq = 1.0f / DotProduct( delta, delta );

    basePose = DObjBasePoseForChild( dobj, 0 );

    trace->surfaceFlags = 0;
    trace->startsolid   = 0;
    trace->allsolid     = 0;
    trace->partName     = 0;
    trace->partGroup    = 0;
    VectorClear( trace->normal );

    bestPriority = 2;
    remapPair = (const unsigned char *)
                    SL_ConvertToString( dobj->tracePartRemapHandle )
              + DOBJ_TRACE_REMAP_PREFIX;
    globalPart = 0;
    hitAxis    = -1;
    hitSign    = 0.0f;

    for ( childIndex = 0; childIndex < (int)dobj->childCount; ++childIndex ) {
        parts    = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
        names    = parts->partNameTableSlot->partNameTable;
        numParts = names->count;

        for ( localPart = 0; localPart < numParts; ++localPart, ++basePose, ++globalPart ) {
            partStateIndex = parts->partStateIndices[localPart];
            partPriority   = partState[partStateIndex];

            if ( globalPart == remapPair[0] - 1 ) {
                remapPair += 2;
                if ( partPriority == 1 ) {
                    partStateIndex = remappedPartStateIndices[remapPair[-1] - 1];
                    partPriority   = partState[partStateIndex];
                }
            } else if ( partPriority == 1 ) {
                if ( localPart < parts->rootPartCount ) {
                    parentIndex = dobj->childParentPartIndices[childIndex];
                    if ( parentIndex != DOBJ_CHILD_PARENT_NONE ) {
                        partStateIndex = remappedPartStateIndices[parentIndex];
                    } else {
                        partStateIndex = 0;
                    }
                } else {
                    partStateIndex = remappedPartStateIndices[
                        globalPart - parts->partNameTableSlot->parentPartDeltas[localPart - parts->rootPartCount]];
                }
                partPriority = partState[partStateIndex];
            }

            remappedPartStateIndices[globalPart] = partStateIndex;

            part = &parts->partCollisions[localPart];
            if ( part->radiusSq == 0.0f ) {
                continue;
            }
            if ( bestPriority > partPriority ) {
                continue;
            }

            DObjMatrixTransformVector43( part->center, (float *)basePose, center );
            VectorSubtract( start, center, startToCenter );
            projection = -DotProduct( startToCenter, delta ) * invLenSq;
            if ( projection < 1.0f ) {
                if ( projection > 0.0f ) {
                    VectorMA( startToCenter, projection, delta, offset );
                    distSq = DotProduct( offset, offset );
                } else {
                    distSq = DotProduct( startToCenter, startToCenter );
                }
            } else {
                VectorSubtract( end, center, endToCenter );
                distSq = DotProduct( endToCenter, endToCenter );
            }

            radiusDelta = part->radiusSq - distSq;
            if ( radiusDelta <= 0.0f ) {
                continue;
            }
            if ( bestPriority == partPriority
              && projection - (float)sqrt( radiusDelta * invLenSq ) >= trace->fraction ) {
                continue;
            }

            DObjMatrixInverseTransformVector43( (float *)basePose, (float *)start, localStart );
            DObjMatrixInverseTransformVector43( (float *)basePose, (float *)end, localEnd );

            enter       = 0.0f;
            exitFrac    = trace->fraction;
            startInside = 1;
            endInside   = 1;
            sign        = -1.0f;
            bounds      = part->mins;

            for ( ;; ) {
                for ( axis = 0; axis < 3; ++axis ) {
                    float startDist = ( localStart[axis] - bounds[axis] ) * sign;
                    float endDist   = ( localEnd[axis] - bounds[axis] ) * sign;
                    float denom;

                    if ( startDist > 0.0f ) {
                        if ( endDist > 0.0f ) {
                            goto nextPart;
                        }
                        startInside = 0;
                        denom = startDist - endDist;
                        if ( enter * denom < startDist ) {
                            enter = startDist / denom;
                            if ( enter >= exitFrac ) {
                                goto nextPart;
                            }
                            hitSign = sign;
                            hitAxis = axis;
                        }
                    } else if ( endDist > 0.0f ) {
                        endInside = 0;
                        denom = startDist - endDist;
                        if ( exitFrac * denom < startDist ) {
                            exitFrac = startDist / denom;
                            if ( enter >= exitFrac ) {
                                goto nextPart;
                            }
                        }
                    }
                }
                if ( sign == 1.0f ) {
                    break;
                }
                sign   = 1.0f;
                bounds += 3;
            }

            if ( startInside ) {
                trace->startsolid = 1;
                if ( endInside ) {
                    trace->allsolid  = 1;
                    trace->fraction  = 0.0f;
                    trace->partName  = names->handles[localPart];
                    trace->partGroup = partStateIndex;
                    VectorClear( trace->normal );
                    return;
                }
                continue;
            }

            if ( bestPriority == partPriority ) {
                if ( enter >= trace->fraction ) {
                    continue;
                }
            } else {
                bestPriority = partPriority;
            }

            trace->fraction  = enter;
            trace->partName  = names->handles[localPart];
            trace->partGroup = partStateIndex;
            VectorScale( basePose->axis[hitAxis], hitSign, trace->normal );
nextPart:
            ;
        }
    }
}
#elif defined( COD1_X87_LOCALS )
void __cdecl DObjTraceParts( DObjTrace *trace, DObj *dobj, const float *start,
                         const float *end, const unsigned char *partState )
{
    unsigned short       remappedPartStateIndices[128];
    float                delta[3];
    float                invLenSq;
    const unsigned char *remapPair;
    DObjSkelMat         *basePose;
    unsigned int         bestPriority;
    int                  globalPart;
    int                  childIndex;
    int                  hitAxis;
    float                hitSign;

    VectorSubtract( end, start, delta );
    invLenSq = 1.0f / DotProduct( delta, delta );

    basePose = DObjBasePoseForChild( dobj, 0 );

    trace->surfaceFlags = 0;
    trace->startsolid   = 0;
    trace->allsolid     = 0;
    trace->partName     = 0;
    trace->partGroup    = 0;
    VectorClear( trace->normal );

    bestPriority = 2;
    remapPair = (const unsigned char *)
                    SL_ConvertToString( dobj->tracePartRemapHandle )
              + DOBJ_TRACE_REMAP_PREFIX;
    globalPart = 0;
    hitAxis    = -1;
    hitSign    = 0.0f;

    for ( childIndex = 0; childIndex < (int)dobj->childCount; ++childIndex ) {
        XModelPartsData     *parts;
        XModelPartNameTable *names;
        int                  numParts;
        int                  localPart;

        parts    = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
        names    = parts->partNameTableSlot->partNameTable;
        numParts = names->count;

        for ( localPart = 0; localPart < numParts; ++localPart, ++basePose, ++globalPart ) {
            unsigned short  partStateIndex;
            unsigned int    partPriority;
            XModelPartColl *part;
            const float    *m;
            const float    *partCenter = 0;
            rfloat          dx;
            rfloat          dy;
            rfloat          dz;
            float           center[3];
            float           startToCenter[3];
            float           offset[3];
            float           projection;
            rfloat          distSq;
            float           radiusDelta;
            float           localStart[3];
            float           localEnd[3];
            float           enter;
            float           exitFrac;
            rfloat          sign;
            const float    *bounds;
            unsigned char   startInside;
            unsigned char   endInside;
            int             axis;

            partStateIndex = parts->partStateIndices[localPart];
            partPriority   = partState[partStateIndex];

            if ( globalPart == remapPair[0] - 1 ) {
                remapPair += 2;
                if ( partPriority == 1 ) {
                    partStateIndex = remappedPartStateIndices[remapPair[-1] - 1];
                    partPriority   = partState[partStateIndex];
                }
            } else if ( partPriority == 1 ) {
                if ( localPart < parts->rootPartCount ) {
                    if ( dobj->childParentPartIndices[childIndex] != DOBJ_CHILD_PARENT_NONE ) {
                        partStateIndex = remappedPartStateIndices[dobj->childParentPartIndices[childIndex]];
                    } else {
                        partStateIndex = 0;
                    }
                } else {
                    partStateIndex = remappedPartStateIndices[
                        globalPart - parts->partNameTableSlot->parentPartDeltas[localPart - parts->rootPartCount]];
                }
                partPriority = partState[partStateIndex];
            }

            remappedPartStateIndices[globalPart] = partStateIndex;

            part = &parts->partCollisions[localPart];
            if ( part->radiusSq == 0.0f ) {
                continue;
            }
            if ( bestPriority > partPriority ) {
                continue;
            }

            m = (const float *)basePose;
            partCenter = part->center;
            DObjMatrixTransformVector43( partCenter, (float *)basePose, center );
            VectorSubtract( start, center, startToCenter );
            projection = -DotProduct( startToCenter, delta ) * invLenSq;
            if ( projection < 1.0f ) {
                if ( projection > 0.0f ) {
                    VectorMA( startToCenter, projection, delta, offset );
                    distSq = DotProduct( offset, offset );
                } else {
                    distSq = DotProduct( startToCenter, startToCenter );
                }
            } else {
                VectorSubtract( end, center, offset );
                distSq = DotProduct( offset, offset );
            }

            radiusDelta = part->radiusSq - distSq;
            if ( radiusDelta <= 0.0f ) {
                continue;
            }
            if ( bestPriority == partPriority
              && projection - (float)sqrt( radiusDelta * invLenSq ) >= trace->fraction ) {
                continue;
            }

            dx = start[0] - m[12];
            dy = start[1] - m[13];
            dz = start[2] - m[14];
            localStart[0] = ( dx * m[0] + dy * m[1] ) + dz * m[2];
            localStart[1] = ( dz * m[6] + dy * m[5] ) + dx * m[4];
            localStart[2] = ( dz * m[10] + dy * m[9] ) + dx * m[8];
            dx = end[0] - m[12];
            dy = end[1] - m[13];
            dz = end[2] - m[14];
            localEnd[0] = ( dx * m[0] + dy * m[1] ) + dz * m[2];
            localEnd[1] = ( dz * m[6] + dy * m[5] ) + dx * m[4];
            localEnd[2] = ( dz * m[10] + dy * m[9] ) + dx * m[8];

            enter       = 0.0f;
            exitFrac    = trace->fraction;
            startInside = 1;
            endInside   = 1;
            sign        = -1.0f;
            bounds      = part->mins;

            for ( ;; ) {
                for ( axis = 0; axis < 3; ++axis ) {
                    float  startDist = ( localStart[axis] - bounds[axis] ) * sign;
                    rfloat endDist   = ( localEnd[axis] - bounds[axis] ) * sign;
                    rfloat denom;

                    if ( startDist > 0.0f ) {
                        if ( endDist > 0.0f ) {
                            goto nextPart;
                        }
                        startInside = 0;
                        denom = startDist - endDist;
                        if ( enter * denom < startDist ) {
                            enter = startDist / denom;
                            if ( enter >= exitFrac ) {
                                goto nextPart;
                            }
                            hitSign = sign;
                            hitAxis = axis;
                        }
                    } else if ( endDist > 0.0f ) {
                        endInside = 0;
                        denom = startDist - endDist;
                        if ( exitFrac * denom < startDist ) {
                            exitFrac = startDist / denom;
                            if ( enter >= exitFrac ) {
                                goto nextPart;
                            }
                        }
                    }
                }
                if ( sign == 1.0f ) {
                    break;
                }
                sign   = 1.0f;
                bounds += 3;
            }

            if ( startInside ) {
                trace->startsolid = 1;
                if ( endInside ) {
                    trace->allsolid  = 1;
                    trace->fraction  = 0.0f;
                    trace->partName  = names->handles[localPart];
                    trace->partGroup = partStateIndex;
                    VectorClear( trace->normal );
                    return;
                }
                continue;
            }

            if ( bestPriority == partPriority ) {
                if ( enter >= trace->fraction ) {
                    continue;
                }
            } else {
                bestPriority = partPriority;
            }

            trace->fraction  = enter;
            trace->partName  = names->handles[localPart];
            trace->partGroup = partStateIndex;
            VectorScale( basePose->axis[hitAxis], hitSign, trace->normal );
nextPart:
            ;
        }
    }
}
#else
void DObjTraceParts( DObj *dobj, const float *start, const float *end,
                     const unsigned char *partState, DObjTrace *trace )
{
    unsigned short       remappedPartStateIndices[128];
    float                delta[3];
    float                invLenSq;
    const unsigned char *remapPair;
    DObjSkelMat         *basePose;
    unsigned int         bestPriority;
    int                  globalPart;
    int                  childIndex;
    int                  hitAxis;
    float                hitSign;

    delta[0] = end[0] - start[0];
    delta[1] = end[1] - start[1];
    {
        double dz = (double)end[2] - start[2];

        delta[2] = (float)dz;
        invLenSq = (float)( 1.0 / ( ( dz * delta[2]
                                    + (double)delta[1] * delta[1] )
                                  + (double)delta[0] * delta[0] ) );
    }

    basePose = DObjBasePoseForChild( dobj, 0 );

    trace->surfaceFlags = 0;
    trace->startsolid   = 0;
    trace->allsolid     = 0;
    trace->partName     = 0;
    trace->partGroup    = 0;
    trace->normal[0]    = 0.0f;
    trace->normal[1]    = 0.0f;
    trace->normal[2]    = 0.0f;

    remapPair = (const unsigned char *)
                    SL_ConvertToString( dobj->tracePartRemapHandle )
              + DOBJ_TRACE_REMAP_PREFIX;

    bestPriority = 2;
    globalPart   = 0;
    hitAxis      = -1;
    hitSign      = 0.0f;

    for ( childIndex = 0; childIndex < (int)dobj->childCount; ++childIndex ) {
        XModelPartsData     *parts;
        XModelPartNameTable *names;
        XModelPartColl      *partColls;
        const unsigned char *partStateIndices;
        const unsigned char *parentPartDeltas;
        int                  rootPartCount;
        int                  localPart;

        parts            = (*DOBJ_CHILD_MODEL( dobj, childIndex )->info)->data;
        names            = parts->partNameTableSlot->partNameTable;
        parentPartDeltas = parts->partNameTableSlot->parentPartDeltas;
        partColls        = parts->partCollisions;
        partStateIndices = parts->partStateIndices;
        rootPartCount    = parts->rootPartCount;

        for ( localPart = 0; localPart < (int)names->count;
              ++localPart, ++globalPart, ++basePose ) {
            unsigned short  partStateIndex;
            unsigned int    partPriority;
            XModelPartColl *part;
            const float    *m;
            const float    *c;
            double          cx;
            float           cy;
            float           cz;
            float           startToCenter[3];
            double          projD;
            float           projection;
            double          distanceSq;
            float           radiusDelta;
            float           localStart[3];
            float           localEnd[3];
            float           enter;
            float           exitFrac;
            float           sign;
            const float    *bounds;
            int             startInside;
            int             endInside;
            int             axis;
            int             missed;

            partStateIndex = partStateIndices[localPart];
            partPriority   = partState[partStateIndex];

            if ( globalPart == (int)remapPair[0] - 1 ) {
                const unsigned char *pair = remapPair;

                remapPair += 2;
                if ( partPriority == 1 ) {
                    partStateIndex = remappedPartStateIndices[pair[1] - 1];
                    partPriority   = partState[partStateIndex];
                }
            } else if ( partPriority == 1 ) {
                if ( localPart >= rootPartCount ) {
                    partStateIndex = remappedPartStateIndices[
                        globalPart
                        - (int)parentPartDeltas[localPart - rootPartCount]];
                } else if ( dobj->childParentPartIndices[childIndex]
                            == DOBJ_CHILD_PARENT_NONE ) {
                    partStateIndex = 0;
                } else {
                    partStateIndex = remappedPartStateIndices[
                        dobj->childParentPartIndices[childIndex]];
                }
                partPriority = partState[partStateIndex];
            }

            remappedPartStateIndices[globalPart] = partStateIndex;

            part = &partColls[localPart];
            if ( part->radiusSq == 0.0f || bestPriority > partPriority ) {
                continue;
            }

            m  = (const float *)basePose;
            c  = part->center;
            cx = ( ( (double)c[0] * m[0] + (double)c[2] * m[8] )
                   + (double)m[4] * c[1] ) + m[12];
            cy = (float)( ( ( (double)c[2] * m[9] + (double)c[1] * m[5] )
                            + (double)c[0] * m[1] ) + m[13] );
            cz = (float)( ( ( (double)c[2] * m[10] + (double)c[1] * m[6] )
                            + (double)c[0] * m[2] ) + m[14] );
            startToCenter[0] = (float)( start[0] - cx );
            startToCenter[1] = (float)( (double)start[1] - cy );
            {
                double s2 = (double)start[2] - cz;

                startToCenter[2] = (float)s2;
                projD = -( ( ( s2 * delta[2]
                             + (double)startToCenter[1] * delta[1] )
                           + (double)startToCenter[0] * delta[0] ) * invLenSq );
            }
            projection = (float)projD;

            if ( projD < 1.0 ) {
                if ( projection > 0.0f ) {
                    double n0 = (double)projection * delta[0] + startToCenter[0];
                    double n1 = (double)projection * delta[1] + startToCenter[1];
                    double n2 = (double)projection * delta[2] + startToCenter[2];

                    distanceSq = ( n2 * n2 + n1 * n1 ) + n0 * n0;
                } else {
                    distanceSq = ( (double)startToCenter[2] * startToCenter[2]
                                 + (double)startToCenter[1] * startToCenter[1] )
                               + (double)startToCenter[0] * startToCenter[0];
                }
            } else {
                double e0 = end[0] - cx;
                double e1 = (double)end[1] - cy;
                double e2 = (double)end[2] - cz;

                distanceSq = ( e2 * e2 + e1 * e1 ) + e0 * e0;
            }

            radiusDelta = (float)( part->radiusSq - distanceSq );
            if ( radiusDelta <= 0.0f ) {
                continue;
            }
            if ( bestPriority == partPriority
              && (double)projection - sqrt( (double)radiusDelta * invLenSq )
                     >= trace->fraction ) {
                continue;
            }

            {
                double dx;
                double dy;
                double dz;

                dx = (double)start[0] - m[12];
                dy = (double)start[1] - m[13];
                dz = (double)start[2] - m[14];
                localStart[0] = (float)( ( dx * m[0] + dy * m[1] ) + dz * m[2] );
                localStart[1] = (float)( ( dz * m[6] + dy * m[5] ) + dx * m[4] );
                localStart[2] = (float)( ( dz * m[10] + dy * m[9] ) + dx * m[8] );

                dx = (double)end[0] - m[12];
                dy = (double)end[1] - m[13];
                dz = (double)end[2] - m[14];
                localEnd[0] = (float)( ( dx * m[0] + dy * m[1] ) + dz * m[2] );
                localEnd[1] = (float)( ( dz * m[6] + dy * m[5] ) + dx * m[4] );
                localEnd[2] = (float)( ( dz * m[10] + dy * m[9] ) + dx * m[8] );
            }

            enter       = 0.0f;
            exitFrac    = trace->fraction;
            startInside = 1;
            endInside   = 1;
            sign        = -1.0f;
            bounds      = part->mins;
            missed      = 0;

            for ( ;; ) {
                for ( axis = 0; axis < 3; ++axis ) {
                    float startDist = ( localStart[axis] - bounds[axis] ) * sign;
                    float endDist   = ( localEnd[axis]   - bounds[axis] ) * sign;
                    float denom;

                    if ( startDist > 0.0f ) {
                        if ( endDist > 0.0f ) {
                            missed = 1;
                            break;
                        }
                        startInside = 0;
                        denom = startDist - endDist;
                        if ( enter * denom < startDist ) {
                            enter = startDist / denom;
                            if ( enter >= exitFrac ) {
                                missed = 1;
                                break;
                            }
                            hitSign = sign;
                            hitAxis = axis;
                        }
                    } else if ( endDist > 0.0f ) {
                        endInside = 0;
                        denom = startDist - endDist;
                        if ( exitFrac * denom < startDist ) {
                            exitFrac = startDist / denom;
                            if ( enter >= exitFrac ) {
                                missed = 1;
                                break;
                            }
                        }
                    }
                }
                if ( missed || sign == 1.0f ) {
                    break;
                }
                sign   = 1.0f;
                bounds = part->maxs;
            }
            if ( missed ) {
                continue;
            }

            if ( startInside ) {
                trace->startsolid = 1;
                if ( endInside ) {
                    trace->allsolid  = 1;
                    trace->fraction  = 0.0f;
                    trace->partName  = names->handles[localPart];
                    trace->partGroup = partStateIndex;
                    trace->normal[0] = 0.0f;
                    trace->normal[1] = 0.0f;
                    trace->normal[2] = 0.0f;
                    return;
                }
                continue;
            }

            if ( bestPriority == partPriority ) {
                if ( enter >= trace->fraction ) {
                    continue;
                }
            } else {
                bestPriority = partPriority;
            }

            trace->fraction  = enter;
            trace->partName  = names->handles[localPart];
            trace->partGroup = partStateIndex;
            trace->normal[0] = hitSign * basePose->axis[hitAxis][0];
            trace->normal[1] = hitSign * basePose->axis[hitAxis][1];
            trace->normal[2] = hitSign * basePose->axis[hitAxis][2];
        }
    }

}

#endif

// DObjTraceModelParts: content-mask trace across every child model, advancing the base pose by XModelNumBones per child; records the hit bone name.  sv_world_mp.c passes contentMask from cmPointTraceWork+0x50.  SERVER PATH.

/* The work record XModelTraceLine fills is a trace_t (q_shared.h). */

void __cdecl DObjTraceModelParts( DObj *dobj, float *a3, float *a4, int a5, DObjTrace *trace )
{
  trace_t        work;
  unsigned char *basePose;
  __int16       *partNames;
  int            i;
  int            hit;
 float initialFraction;

  basePose = (unsigned char *)dobj->evalStorage + 48
             + ( dobj->childPartBaseIndices[0] << 6 );

  trace->partName    = 0;
  trace->partGroup   = 0;
  trace->startsolid  = 0;
  trace->allsolid    = 0;
  work.fraction = trace->fraction;
  work.surfaceFlags = 0;
  VectorClear( work.normal );
  for ( i = 0; i < (int)dobj->childCount; i++ )
  {
    partNames = (__int16 *)(*DOBJ_CHILD_MODEL( dobj, i )->info)->data->partNameTableSlot->partNameTable;
    hit = XModelTraceLine( (int)dobj->childRefs[i], (int)&work,
                      (const float *)basePose, a3, a4, a5 );
    if ( hit >= 0 )
      trace->partName = partNames[hit + 1];
    basePose += partNames[0] << 6;
  }

  trace->fraction     = work.fraction;
  trace->surfaceFlags = work.surfaceFlags;
  trace->normal[0]    = work.normal[0];
  trace->normal[1]    = work.normal[1];
  trace->normal[2]    = work.normal[2];
}

int __cdecl DObjGetLodForDist_m(DObj *dobj, int childIndex, float distance)
{
  return XModelGetLodForDist((const void *)dobj->childRefs[childIndex], distance);
}

int __cdecl DObjHasContents( DObj *dobj, int contentsMask )
{
    int childIndex;

    for ( childIndex = 0; childIndex < (int)dobj->childCount; ++childIndex ) {
        if ( XModelGetContents( DOBJ_CHILD_MODEL( dobj, childIndex ) ) & contentsMask )
            return 1;
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
