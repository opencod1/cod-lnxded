int XAnimGetPoolHighWaterBytes()
{
  return 68 * xanim_poolHighWaterCount;
}

int XAnimGetPoolUsedBytes()
{
  return 68 * xanim_poolUsedCount;
}

void XAnimInit()
{
    int     node;

    for ( node = 0; node < 2048; ++node ) {
        xanim_pool[node].freePrev = (unsigned short)( ( node + 2047 ) % 2048 );
        xanim_pool[node].freeNext = (unsigned short)( ( node + 1 ) % 2048 );
    }

    xanim_pool[0].states[0].time = 0.0f;
    xanim_pool[0].states[0].oldTime = 0.0f;
    xanim_pool[0].states[1].time = 0.0f;
    xanim_pool[0].states[1].oldTime = 0.0f;
    xanim_pool[0].states[0].cycleCount = 0;
    xanim_pool[0].states[0].oldCycleCount = 0;
    xanim_pool[0].states[1].cycleCount = 0;
    xanim_pool[0].states[1].oldCycleCount = 0;

    xanim_endNotifyStringHandle = SL_GetString_( "end", 0, 3 );

    xanim_poolUsedCount = 1;
    xanim_poolHighWaterCount = 1;
}

void XAnimShutdown( void )
{
    if ( *(unsigned short *)&xanim_endNotifyStringHandle ) {
        SL_RemoveRefToString( *(unsigned short *)&xanim_endNotifyStringHandle );
        *(unsigned short *)&xanim_endNotifyStringHandle = 0;
    }
}

void __cdecl XAnimPrecacheAnimTree_m( const char *animName, int (__cdecl *alloc)(int) );

void XAnimBeginLoadFiles( void )
{
  *(unsigned short *)&xanim_pendingFilesHandle = Scr_AllocArray();
}

void __cdecl XAnimLoadPendingFiles( int (__cdecl *allocFn)(int) )
{
  unsigned short id;
  unsigned int name;

  for ( id = FindNextSibling( (unsigned short)xanim_pendingFilesHandle ); id; id = FindNextSibling( id ) )
  {
    name = GetVariableName( id );
    XAnimPrecacheAnimTree_m( SL_ConvertToString( (unsigned short)name ), allocFn );
  }

  RemoveRefToObject( (unsigned short)xanim_pendingFilesHandle );
  *(unsigned short *)&xanim_pendingFilesHandle = 0;
}

typedef struct XAnimFileEntry_s {
    const char *name;
    XAnimParts *parts;
    void      (*freeData)( struct XAnimFileEntry_s * );
} XAnimFileEntry;

extern unsigned short SL_GetLowercaseString_( const char *text, unsigned char user, int type );
extern unsigned short GetVariable( unsigned short parentId, unsigned int name );

void __cdecl XAnimFreeMemory( XAnimFileEntry *entry )
{
    XAnimParts      *parts = entry->parts;
    unsigned short  *partNameHandles;
    unsigned short  *names;
    XAnimNotifyInfo *notify;
    int              partNameCount;
    int              i;

    if ( (unsigned short)xanim_pendingFilesHandle ) {
        unsigned short nameHandle;

        nameHandle = SL_GetLowercaseString_( entry->name, 0, XANIM_FILENAME_STRING_TYPE );
        GetVariable( (unsigned short)xanim_pendingFilesHandle, nameHandle );
        SL_RemoveRefToString( nameHandle );
    }

    partNameHandles = parts->partNameHandles;
    partNameCount   = (short)partNameHandles[0];
    names           = partNameHandles + 1;

    for ( i = 0; i < partNameCount; ++i ) {
        SL_RemoveRefToString( names[i] );
    }

    notify = parts->notify;
    if ( notify != 0 ) {
        for ( ; notify->name != 0 ; ++notify ) {
            SL_RemoveRefToString( notify->name );
        }
    }
}

static char *__cdecl ReadNoteTracks( unsigned char *cursor, int unused, XAnimParts *parts,
                          int (__cdecl *alloc)(int) )
{
    int              count;
    int              i;
    char            *namePtr;
    XAnimNotifyInfo *notify;
    int              frame;

    count   = *cursor;
    namePtr = (char *)( cursor + 1 );
    notify  = (XAnimNotifyInfo *)alloc( 8 * count + 10 );

    parts->notify = notify;

    for ( i = 0; i < count; ++i ) {
        notify->name = SL_GetString_( namePtr, 0, 3 );
        namePtr += strlen( namePtr ) + 1;
        frame = *(unsigned short *)namePtr;
        namePtr += 2;

        notify->frameFrac = parts->frameCountMinusOne
                           ? (rfloat)frame / parts->frameCountMinusOne
                           : 0.0f;
        ++notify;
    }

    notify->name      = SL_GetString_( "end", 0, 3 );
    notify->frameFrac = 1.0f;
    ( notify + 1 )->name = 0;

    return namePtr;
}

typedef struct XAnimTrackHeader_s {
    void           *data;
    unsigned short  keyCountMinusOne;
    unsigned char   frameIndex[1];
} XAnimTrackHeader;

typedef struct XAnimPartStreamPair_s {
    void *trans;
    void *rot;
} XAnimPartStreamPair;

static __inline short XAnimLittleShort( short l ) {
    return l;
}
void __cdecl XAnimPrecacheAnimTree_m( const char *animName, int (__cdecl *alloc)(int) )
{
    char                 Buffer[1024];
    float                trans[3];
    void                *Block;
    short                quat[4];
    unsigned short      *partNames;
    XAnimParts          *parts;
    short                partCount;
    unsigned short       numFrames;
    XAnimPartStreamPair *stream;
    XAnimPartStreamPair *dm;
    unsigned char       *pos;
    const char          *negateBits;
    int                  i;
    XAnimFileEntry      *fileData;
    int                  size;
    unsigned char        looped;
    unsigned char        hasDeltaMotion;
    unsigned short       rotCount;
    unsigned char        smallIndices;
    char                *isSmallBits;
    unsigned char        negateFirst;
    unsigned char        smallRotation;
    int                  version;
    unsigned short       fileFrames;
    unsigned short      *partNameHandles;
    unsigned char        flags;
    short                frameRate;
    unsigned short       transCount;
    int                  bitsetBytes;
    int                  j;
    XAnimTrackHeader    *header;
    short               *cur;
    short               *prev;
    int                  dot;

    fileData = (XAnimFileEntry *)FS_GetDataForFile( "xanim", animName, "" );
    if ( !fileData ) {
        Com_Error( ERR_DROP, "\025Cannot precache 'xanim/%s'.", animName );
        return;
    }

    if ( fileData->parts )
        return;

    sprintf( Buffer, "xanim/%s", animName );
    if ( FS_ReadFile( Buffer, &Block ) < 0 ) {
        Com_Error( ERR_DROP, "\025Cannot find 'xanim/%s'.", animName );
        return;
    }

    pos     = (unsigned char *)Block;
    version = XAnimLittleShort( *(short *)pos );
    pos    += 2;
    if ( version != 14 ) {
        FS_FreeFile( Block );
        Com_Error( ERR_DROP, "\025xanim '%s' out of date (version %d, expecting %d)",
                   animName, version, 14 );
        return;
    }

    fileFrames = XAnimLittleShort( *(short *)pos );
    pos      += 2;
    partCount = XAnimLittleShort( *(short *)pos );
    pos      += 2;

    partNameHandles    = (unsigned short *)alloc( 2 * partCount + 2 );
    partNames          = partNameHandles + 1;
    partNameHandles[0] = (unsigned short)partCount;

    flags          = *pos;
    pos           += 1;
    looped         = flags & 1;
    hasDeltaMotion = ( flags >> 1 ) & 1;
    frameRate      = XAnimLittleShort( *(short *)pos );
    pos           += 2;

    parts                  = (XAnimParts *)alloc( 32 );
    parts->partNameHandles = partNameHandles;
    parts->frameRate       = (float)frameRate;
    parts->looped          = looped;
    parts->hasDeltaMotion  = hasDeltaMotion;

    if ( looped )
        numFrames = fileFrames + 1;
    else
        numFrames = fileFrames;
    numFrames += looped >> 1;
    smallIndices              = numFrames <= 0x100;
    parts->frameCountMinusOne = (unsigned short)( numFrames - 1 );
    parts->frequency = parts->frameCountMinusOne ? parts->frameRate / parts->frameCountMinusOne : 0.0f;

    if ( hasDeltaMotion ) {
        dm = (XAnimPartStreamPair *)alloc( 8 );
        parts->deltaMotion = dm;

        rotCount = XAnimLittleShort( *(short *)pos );
        pos     += 2;
        if ( !rotCount ) {
            dm->rot = 0;
        } else if ( rotCount == 1 ) {
            ReadQuat2( (const short *)pos, quat );
            pos += 2;
            dm->rot = (void *)alloc( 8 );
            ( (short *)dm->rot )[0] = quat[0];
            ( (short *)dm->rot )[1] = quat[1];
            ( (XAnimTrackHeader *)dm->rot )->keyCountMinusOne = 0;
        } else {
            if ( rotCount < numFrames ) {
                if ( smallIndices ) {
                    size   = sizeof( XAnimTrackHeader ) + ( rotCount - 1 ) * sizeof( unsigned char );
                    header = (XAnimTrackHeader *)alloc( size );
                    dm->rot = header;
                    size   = rotCount * sizeof( unsigned char );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                } else {
                    size   = sizeof( XAnimTrackHeader ) + ( rotCount - 1 ) * sizeof( unsigned short );
                    header = (XAnimTrackHeader *)alloc( size );
                    dm->rot = header;
                    size   = rotCount * sizeof( unsigned short );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                }
            } else {
                dm->rot = (void *)alloc( 8 );
            }
            size = 4 * rotCount;
            ( (XAnimTrackHeader *)dm->rot )->data = (void *)alloc( size );
            ReadQuat2( (const short *)pos, quat );
            pos += 2;
            ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[0][0] = quat[0];
            ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[0][1] = quat[1];
            for ( j = 1; j < rotCount; ++j ) {
                ReadQuat2( (const short *)pos, quat );
                pos += 2;
                ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[j][0] = quat[0];
                ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[j][1] = quat[1];
            }
            for ( j = 1; j < rotCount; ++j ) {
                cur = ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[j];
                prev = ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[j - 1];

                dot = cur[0] * prev[0] + cur[1] * prev[1];
                if ( dot < 0 ) {
                    cur[0] = -cur[0];
                    cur[1] = -cur[1];
                }
            }
            ( (XAnimTrackHeader *)dm->rot )->keyCountMinusOne = rotCount - 1;
        }

        transCount = XAnimLittleShort( *(short *)pos );
        pos     += 2;
        if ( !transCount ) {
            dm->trans = 0;
        } else if ( transCount == 1 ) {
            VectorCopy( (float *)pos, trans );
            pos += 12;
            dm->trans = (void *)alloc( 16 );
            ( (float *)dm->trans )[0] = trans[0];
            ( (float *)dm->trans )[2] = trans[1];
            ( (float *)dm->trans )[3] = trans[2];
            ( (XAnimTrackHeader *)dm->trans )->keyCountMinusOne = 0;
        } else {
            if ( transCount < numFrames ) {
                if ( smallIndices ) {
                    size   = sizeof( XAnimTrackHeader ) + ( transCount - 1 ) * sizeof( unsigned char );
                    header = (XAnimTrackHeader *)alloc( size );
                    dm->trans = header;
                    size   = transCount * sizeof( unsigned char );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                } else {
                    size   = sizeof( XAnimTrackHeader ) + ( transCount - 1 ) * sizeof( unsigned short );
                    header = (XAnimTrackHeader *)alloc( size );
                    dm->trans = header;
                    size   = transCount * sizeof( unsigned short );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                }
            } else {
                dm->trans = (void *)alloc( 8 );
            }
            size = 12 * transCount;
            ( (XAnimTrackHeader *)dm->trans )->data = (void *)alloc( size );
            for ( j = 0; j < transCount; ++j ) {
                ( (float (*)[3])( (XAnimTrackHeader *)dm->trans )->data )[j][0] = ( (float *)pos )[0];
                ( (float (*)[3])( (XAnimTrackHeader *)dm->trans )->data )[j][1] = ( (float *)pos )[1];
                ( (float (*)[3])( (XAnimTrackHeader *)dm->trans )->data )[j][2] = ( (float *)pos )[2];
                pos += 12;
            }
            ( (XAnimTrackHeader *)dm->trans )->keyCountMinusOne = transCount - 1;
        }
    }

    bitsetBytes = ( ( partCount - 1 ) >> 3 ) + 1;
    negateBits  = (const char *)pos;
    pos        += bitsetBytes;
    isSmallBits = (char *)alloc( bitsetBytes );
    memcpy( isSmallBits, pos, bitsetBytes );
    pos += bitsetBytes;
    parts->compressedRotationBits = (unsigned char *)isSmallBits;

    for ( i = 0; i < partCount; ++i ) {
        bitsetBytes  = strlen( (const char *)pos ) + 1;
        partNames[i] = SL_GetStringOfLen( (const char *)pos, 0, bitsetBytes, 9 );
        pos         += bitsetBytes;
    }

    _alloca( 8 * partCount );
    _alloca( 12 * partCount );
    parts->partStreams = (void *)alloc( 8 * partCount );

    for ( i = 0; i < partCount; ++i ) {
        negateFirst   = ( negateBits[i >> 3] >> ( i & 7 ) ) & 1;
        smallRotation = ( isSmallBits[i >> 3] >> ( i & 7 ) ) & 1;
        stream        = &( (XAnimPartStreamPair *)parts->partStreams )[i];
        rotCount = XAnimLittleShort( *(short *)pos );
        pos     += 2;
        if ( !rotCount ) {
            stream->rot = 0;
        } else if ( rotCount == 1 ) {
            if ( smallRotation ) {
                ReadQuat2( (const short *)pos, quat );
                pos    += 2;
                if ( negateFirst ) {
                    quat[0] = -quat[0];
                    quat[1] = -quat[1];
                }
                stream->rot = (void *)alloc( 8 );
                ( (short *)stream->rot )[0] = quat[0];
                ( (short *)stream->rot )[1] = quat[1];
            } else {
                ReadQuat( (const short *)pos, quat );
                pos += 6;
                if ( negateFirst ) {
                    quat[0] = -quat[0];
                    quat[1] = -quat[1];
                    quat[2] = -quat[2];
                    quat[3] = -quat[3];
                }
                stream->rot = (void *)alloc( 10 );
                ( (short *)stream->rot )[0] = quat[0];
                ( (short *)stream->rot )[1] = quat[1];
                ( (short *)stream->rot )[3] = quat[2];
                ( (short *)stream->rot )[4] = quat[3];
            }
            ( (XAnimTrackHeader *)stream->rot )->keyCountMinusOne = 0;
        } else {
            if ( rotCount < numFrames ) {
                if ( smallIndices ) {
                    size   = sizeof( XAnimTrackHeader ) + ( rotCount - 1 ) * sizeof( unsigned char );
                    header = (XAnimTrackHeader *)alloc( size );
                    stream->rot = header;
                    size   = rotCount * sizeof( unsigned char );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                } else {
                    size   = sizeof( XAnimTrackHeader ) + ( rotCount - 1 ) * sizeof( unsigned short );
                    header = (XAnimTrackHeader *)alloc( size );
                    stream->rot = header;
                    size   = rotCount * sizeof( unsigned short );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                }
            } else {
                stream->rot = (void *)alloc( 8 );
            }
            if ( smallRotation ) {
                size = 4 * rotCount;
                ( (XAnimTrackHeader *)stream->rot )->data = (void *)alloc( size );
                ReadQuat2( (const short *)pos, quat );
                pos    += 2;
                if ( negateFirst ) {
                    quat[0] = -quat[0];
                    quat[1] = -quat[1];
                }
                ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[0][0] = quat[0];
                ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[0][1] = quat[1];
                for ( j = 1; j < rotCount; ++j ) {
                    ReadQuat2( (const short *)pos, quat );
                    pos += 2;
                    ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[j][0] = quat[0];
                    ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[j][1] = quat[1];
                }
                for ( j = 1; j < rotCount; ++j ) {
                    cur = ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[j];
                    prev = ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[j - 1];

                    dot = cur[0] * prev[0] + cur[1] * prev[1];
                    if ( dot < 0 ) {
                        cur[0] = -cur[0];
                        cur[1] = -cur[1];
                    }
                }
            } else {
                size = 8 * rotCount;
                ( (XAnimTrackHeader *)stream->rot )->data = (void *)alloc( size );
                ReadQuat( (const short *)pos, quat );
                pos += 6;
                if ( negateFirst ) {
                    quat[0] = -quat[0];
                    quat[1] = -quat[1];
                    quat[2] = -quat[2];
                    quat[3] = -quat[3];
                }
                ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[0][0] = quat[0];
                ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[0][1] = quat[1];
                ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[0][2] = quat[2];
                ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[0][3] = quat[3];
                for ( j = 1; j < rotCount; ++j ) {
                    ReadQuat( (const short *)pos, quat );
                    pos += 6;
                    ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[j][0] = quat[0];
                    ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[j][1] = quat[1];
                    ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[j][2] = quat[2];
                    ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[j][3] = quat[3];
                }
                for ( j = 1; j < rotCount; ++j ) {
                    cur = ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[j];
                    prev = ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[j - 1];

                    dot = cur[0] * prev[0] + cur[1] * prev[1] + cur[2] * prev[2] + cur[3] * prev[3];
                    if ( dot < 0 ) {
                        cur[0] = -cur[0];
                        cur[1] = -cur[1];
                        cur[2] = -cur[2];
                        cur[3] = -cur[3];
                    }
                }
            }
            ( (XAnimTrackHeader *)stream->rot )->keyCountMinusOne = rotCount - 1;
        }

        transCount = XAnimLittleShort( *(short *)pos );
        pos     += 2;
        if ( !transCount ) {
            stream->trans = 0;
        } else if ( transCount == 1 ) {
            VectorCopy( (float *)pos, trans );
            pos += 12;
            stream->trans = (void *)alloc( 16 );
            ( (float *)stream->trans )[0] = trans[0];
            ( (float *)stream->trans )[2] = trans[1];
            ( (float *)stream->trans )[3] = trans[2];
            ( (XAnimTrackHeader *)stream->trans )->keyCountMinusOne = 0;
        } else {
            if ( transCount < numFrames ) {
                if ( smallIndices ) {
                    size   = sizeof( XAnimTrackHeader ) + ( transCount - 1 ) * sizeof( unsigned char );
                    header = (XAnimTrackHeader *)alloc( size );
                    stream->trans = header;
                    size   = transCount * sizeof( unsigned char );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                } else {
                    size   = sizeof( XAnimTrackHeader ) + ( transCount - 1 ) * sizeof( unsigned short );
                    header = (XAnimTrackHeader *)alloc( size );
                    stream->trans = header;
                    size   = transCount * sizeof( unsigned short );
                    memcpy( header->frameIndex, pos, size );
                    pos += size;
                }
            } else {
                stream->trans = (void *)alloc( 8 );
            }
            size = 12 * transCount;
            ( (XAnimTrackHeader *)stream->trans )->data = (void *)alloc( size );
            for ( j = 0; j < transCount; ++j ) {
                ( (float (*)[3])( (XAnimTrackHeader *)stream->trans )->data )[j][0] = ( (float *)pos )[0];
                ( (float (*)[3])( (XAnimTrackHeader *)stream->trans )->data )[j][1] = ( (float *)pos )[1];
                ( (float (*)[3])( (XAnimTrackHeader *)stream->trans )->data )[j][2] = ( (float *)pos )[2];
                pos += 12;
            }
            ( (XAnimTrackHeader *)stream->trans )->keyCountMinusOne = transCount - 1;
        }
    }

    ReadNoteTracks( pos, (int)animName, parts, alloc );

    FS_FreeFile( Block );

    fileData->parts    = parts;
    fileData->freeData = XAnimFreeMemory;
}

void __cdecl XAnimSetLeafNode(XAnim *tree, unsigned __int16 index, const char *animName)
{
  void *result;
  XAnimEntry *entry;

  result = (void *)FS_GetDataForFile("xanim", animName, "");
  if ( !result ) {
    Com_Error(ERR_DROP, "\025Cannot find 'xanim/%s'", animName);
    return;
  }
  entry = &tree->entries[index];
  entry->childCount = 0;
  entry->u.leafAsset = result;
}

void __cdecl XAnimSetParentNode(
        XAnim *tree,
        unsigned short index,
        const char *name,
        unsigned short firstChildIndex,
        unsigned short childCount,
        unsigned short flags )
{
    XAnimEntry     *entry  = &tree->entries[index];
    int             i;

    entry->childCount               = childCount;
    entry->u.parent.flags           = flags;
    entry->u.parent.firstChildIndex = firstChildIndex;

    for ( i = 0; i < (int)childCount; ++i ) {
        int childSlot = i + entry->u.parent.firstChildIndex;

        tree->entries[childSlot].parentIndex = index;
    }
}
