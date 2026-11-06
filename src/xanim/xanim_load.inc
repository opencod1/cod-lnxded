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

    *(unsigned short *)&xanim_endNotifyStringHandle = SL_GetString_( "end", 0, 3 );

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
  VariableValueInternal *node;

  node = AllocVariable();
  node->status = 111;
  node->u.halfword.lo = 0;
  node->u.halfword.hi = 0;

  *(unsigned short *)&xanim_pendingFilesHandle = (unsigned short)( node - scrVarNodes );
}

void __cdecl XAnimLoadPendingFiles( int (__cdecl *allocFn)(int) )
{
  unsigned short id;

  for ( id = FindNextSibling( (unsigned short)xanim_pendingFilesHandle ); id; id = FindNextSibling( id ) )
  {
    XAnimPrecacheAnimTree_m( SL_ConvertToString( (unsigned short)GetVariableName( id ) ), allocFn );
  }

  RemoveRefToObject( (unsigned short)xanim_pendingFilesHandle );
  *(unsigned short *)&xanim_pendingFilesHandle = 0;
}

typedef struct XAnimFileEntry_s {
    const char *name;
    XAnimParts *parts;
    void      (*freeData)( struct XAnimFileEntry_s * );
} XAnimFileEntry;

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

        nameHandle = SL_GetLowercaseStringOfLen(
                         entry->name, 0,
                         (unsigned int)strlen( entry->name ) + 1,
                         XANIM_FILENAME_STRING_TYPE );
        GetVariableIndexInternal( (unsigned short)xanim_pendingFilesHandle, nameHandle );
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
        while ( notify->name != 0 ) {
            SL_RemoveRefToString( notify->name );
            ++notify;
        }
    }
}

char *__cdecl ReadNoteTracks( unsigned char *cursor, int unused, XAnimParts *parts,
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

void __cdecl XAnimPrecacheAnimTree_m( const char *animName, int (__cdecl *alloc)(int) )
{
    XAnimFileEntry *fileData = (XAnimFileEntry *)FS_GetDataForFile( "xanim", animName, "" );

    if ( !fileData ) {
        Com_Error( ERR_DROP, "\025Cannot precache 'xanim/%s'.", animName );
        return;
    }

    if ( !fileData->parts ) {
        char                 Buffer[1024];
        void                *Block;
        unsigned char       *pos;
        int                  version;
        unsigned short       numFrames;
        unsigned short       fileFrames;
        short                partCount;
        unsigned short      *partNameHandles;
        unsigned short      *partNames;
        unsigned char        flags;
        short                frameRate;
        unsigned char        looped;
        unsigned char        hasDeltaMotion;
        unsigned char        smallIndices;
        XAnimParts          *parts;
        XAnimPartStreamPair *stream;
        int                  bitsetBytes;
        const char          *negateBits;
        char                *isSmallBits;
        unsigned short       rotCount;
        unsigned short       transCount;
        int                  partIndex;
        int                  i;
        int                  w;
        short                quat[4];
        float                trans[3];

        sprintf( Buffer, "xanim/%s", animName );
        if ( FS_ReadFile( Buffer, &Block ) < 0 ) {
            Com_Error( ERR_DROP, "\025Cannot find 'xanim/%s'.", animName );
            return;
        }

        pos     = (unsigned char *)Block;
        version = *(short *)pos;
        pos    += 2;
        if ( version != 14 ) {
            FS_FreeFile( Block );
            Com_Error( ERR_DROP, "\025xanim '%s' out of date (version %d, expecting %d)",
                       animName, version, 14 );
            return;
        }

        fileFrames = *(unsigned short *)pos;
        pos      += 2;
        partCount = *(short *)pos;
        pos      += 2;

        partNameHandles    = (unsigned short *)alloc( 2 * partCount + 2 );
        partNames          = partNameHandles + 1;
        partNameHandles[0] = (unsigned short)partCount;

        flags          = *pos;
        pos           += 1;
        looped         = flags & 1;
        hasDeltaMotion = ( flags >> 1 ) & 1;
        frameRate      = *(short *)pos;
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
        smallIndices              = numFrames <= 0x100;
        parts->frameCountMinusOne = (unsigned short)( numFrames - 1 );
        parts->frequency = parts->frameCountMinusOne ? parts->frameRate / parts->frameCountMinusOne : 0.0f;

        if ( hasDeltaMotion ) {
            XAnimPartStreamPair *dm = (XAnimPartStreamPair *)alloc( 8 );

            parts->deltaMotion = dm;

            rotCount = *(unsigned short *)pos;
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
                        dm->rot = (void *)alloc( rotCount + 7 );
                        memcpy( ( (XAnimTrackHeader *)dm->rot )->frameIndex, pos, rotCount );
                        pos += rotCount;
                    } else {
                        dm->rot = (void *)alloc( 2 * rotCount + 6 );
                        memcpy( ( (XAnimTrackHeader *)dm->rot )->frameIndex, pos, 2 * rotCount );
                        pos += 2 * rotCount;
                    }
                } else {
                    dm->rot = (void *)alloc( 8 );
                }
                ( (XAnimTrackHeader *)dm->rot )->data = (void *)alloc( 4 * rotCount );
                ReadQuat2( (const short *)pos, quat );
                ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[0][0] = quat[0];
                pos += 2;
                ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[0][1] = quat[1];
                for ( i = 1; i < rotCount; ++i ) {
                    ReadQuat2( (const short *)pos, quat );
                    ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[i][0] = quat[0];
                    ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[i][1] = quat[1];
                    pos += 2;
                }
                for ( i = 1; i < rotCount; ++i ) {
                    short *prev = ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[i - 1];
                    short *cur  = ( (short (*)[2])( (XAnimTrackHeader *)dm->rot )->data )[i];

                    if ( cur[0] * prev[0] + cur[1] * prev[1] < 0 ) {
                        cur[0] = -cur[0];
                        cur[1] = -cur[1];
                    }
                }
                ( (XAnimTrackHeader *)dm->rot )->keyCountMinusOne = rotCount - 1;
            }

            transCount = *(unsigned short *)pos;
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
                        dm->trans = (void *)alloc( transCount + 7 );
                        memcpy( ( (XAnimTrackHeader *)dm->trans )->frameIndex, pos, transCount );
                        pos += transCount;
                    } else {
                        dm->trans = (void *)alloc( 2 * transCount + 6 );
                        memcpy( ( (XAnimTrackHeader *)dm->trans )->frameIndex, pos, 2 * transCount );
                        pos += 2 * transCount;
                    }
                } else {
                    dm->trans = (void *)alloc( 8 );
                }
                ( (XAnimTrackHeader *)dm->trans )->data = (void *)alloc( 12 * transCount );
                for ( i = 0; i < transCount; ++i ) {
                    ( (int (*)[3])( (XAnimTrackHeader *)dm->trans )->data )[i][0] = ( (int *)pos )[0];
                    ( (int (*)[3])( (XAnimTrackHeader *)dm->trans )->data )[i][1] = ( (int *)pos )[1];
                    ( (int (*)[3])( (XAnimTrackHeader *)dm->trans )->data )[i][2] = ( (int *)pos )[2];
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
            unsigned int len = (unsigned int)strlen( (const char *)pos ) + 1;

            partNames[i] = SL_GetStringOfLen( (const char *)pos, 0, len, 9 );
            pos += len;
        }

        _alloca( 8 * partCount );
        _alloca( 12 * partCount );
        parts->partStreams = (void *)alloc( 8 * partCount );

        for ( partIndex = 0; partIndex < partCount; ++partIndex ) {
            unsigned char negateFirst;
            unsigned char smallRotation;

            negateFirst   = ( negateBits[partIndex >> 3] & ( 1 << ( partIndex & 7 ) ) ) != 0;
            smallRotation = ( isSmallBits[partIndex >> 3] & ( 1 << ( partIndex & 7 ) ) ) != 0;
            stream        = &( (XAnimPartStreamPair *)parts->partStreams )[partIndex];
            rotCount = *(unsigned short *)pos;
            pos     += 2;
            if ( !rotCount ) {
                stream->rot = 0;
            } else if ( rotCount == 1 ) {
                if ( smallRotation ) {
                    quat[0] = *(short *)pos;
                    {
                        int dist = 1073676289 - quat[0] * quat[0];
                        if ( dist > 0 )
                            w = (int)(unsigned int)floor( sqrt( (double)dist ) + 0.5 );
                        else
                            w = 0;
                    }
                    quat[1] = (short)w;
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
                        stream->rot = (void *)alloc( rotCount + 7 );
                        memcpy( ( (XAnimTrackHeader *)stream->rot )->frameIndex, pos, rotCount );
                        pos += rotCount;
                    } else {
                        stream->rot = (void *)alloc( 2 * rotCount + 6 );
                        memcpy( ( (XAnimTrackHeader *)stream->rot )->frameIndex, pos, 2 * rotCount );
                        pos += 2 * rotCount;
                    }
                } else {
                    stream->rot = (void *)alloc( 8 );
                }
                if ( smallRotation ) {
                    ( (XAnimTrackHeader *)stream->rot )->data = (void *)alloc( 4 * rotCount );
                    quat[0] = *(short *)pos;
                    {
                        int dist = 1073676289 - quat[0] * quat[0];
                        if ( dist > 0 )
                            w = (int)(unsigned int)floor( sqrt( (double)dist ) + 0.5 );
                        else
                            w = 0;
                    }
                    quat[1] = (short)w;
                    pos    += 2;
                    if ( negateFirst ) {
                        quat[0] = -quat[0];
                        quat[1] = -quat[1];
                    }
                    ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[0][0] = quat[0];
                    ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[0][1] = quat[1];
                    for ( i = 1; i < rotCount; ++i ) {
                        quat[0] = *(short *)pos;
                        {
                            int dist = 1073676289 - quat[0] * quat[0];
                            if ( dist > 0 )
                                w = (int)(unsigned int)floor( sqrt( (double)dist ) + 0.5 );
                            else
                                w = 0;
                        }
                        quat[1] = (short)w;
                        ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[i][0] = quat[0];
                        pos += 2;
                        ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[i][1] = quat[1];
                    }
                    for ( i = 1; i < rotCount; ++i ) {
                        short *prev = ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[i - 1];
                        short *cur  = ( (short (*)[2])( (XAnimTrackHeader *)stream->rot )->data )[i];

                        if ( cur[0] * prev[0] + cur[1] * prev[1] < 0 ) {
                            cur[0] = -cur[0];
                            cur[1] = -cur[1];
                        }
                    }
                } else {
                    ( (XAnimTrackHeader *)stream->rot )->data = (void *)alloc( 8 * rotCount );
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
                    for ( i = 1; i < rotCount; ++i ) {
                        ReadQuat( (const short *)pos, quat );
                        ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[i][0] = quat[0];
                        ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[i][1] = quat[1];
                        ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[i][2] = quat[2];
                        ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[i][3] = quat[3];
                        pos += 6;
                    }
                    for ( i = 1; i < rotCount; ++i ) {
                        short *prev = ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[i - 1];
                        short *cur  = ( (short (*)[4])( (XAnimTrackHeader *)stream->rot )->data )[i];

                        if ( cur[0] * prev[0] + cur[1] * prev[1] + cur[2] * prev[2] + cur[3] * prev[3] < 0 ) {
                            cur[0] = -cur[0];
                            cur[1] = -cur[1];
                            cur[2] = -cur[2];
                            cur[3] = -cur[3];
                        }
                    }
                }
                ( (XAnimTrackHeader *)stream->rot )->keyCountMinusOne = rotCount - 1;
            }

            transCount = *(unsigned short *)pos;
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
                        stream->trans = (void *)alloc( transCount + 7 );
                        memcpy( ( (XAnimTrackHeader *)stream->trans )->frameIndex, pos, transCount );
                        pos += transCount;
                    } else {
                        stream->trans = (void *)alloc( 2 * transCount + 6 );
                        memcpy( ( (XAnimTrackHeader *)stream->trans )->frameIndex, pos, 2 * transCount );
                        pos += 2 * transCount;
                    }
                } else {
                    stream->trans = (void *)alloc( 8 );
                }
                ( (XAnimTrackHeader *)stream->trans )->data = (void *)alloc( 12 * transCount );
                for ( i = 0; i < transCount; ++i ) {
                    ( (int (*)[3])( (XAnimTrackHeader *)stream->trans )->data )[i][0] = ( (int *)pos )[0];
                    ( (int (*)[3])( (XAnimTrackHeader *)stream->trans )->data )[i][1] = ( (int *)pos )[1];
                    ( (int (*)[3])( (XAnimTrackHeader *)stream->trans )->data )[i][2] = ( (int *)pos )[2];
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
}

void __cdecl XAnimSetLeafNode(const char *animName, XAnim *tree, unsigned __int16 index)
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

unsigned __int16 *__cdecl XAnimSetParentNode(
        XAnim *tree,
        unsigned short index,
        int unused,
        unsigned short firstChildIndex,
        unsigned short childCount,
        unsigned short flags )
{
    XAnimEntry     *entry  = &tree->entries[index];
    unsigned short *result = (unsigned short *)entry;
    int             i;

    entry->childCount               = childCount;
    entry->u.parent.flags           = flags;
    entry->u.parent.firstChildIndex = firstChildIndex;

    for ( i = 0; i < (int)childCount; ++i ) {
        int childSlot = i + entry->u.parent.firstChildIndex;

        tree->entries[childSlot].parentIndex = index;
    }
    return result;
}
