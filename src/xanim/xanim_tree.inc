void __cdecl DObjDisplayAnim(int **treeSlot)
{
  int *tree = *treeSlot;

  if ( !tree )
  {
    Com_Printf("NO TREE\n");
    return;
  }
  XAnimDisplay((XAnimTree *)tree, 0, 0);
  Com_Printf("\n");
}

int __cdecl XAnimGetRelDelta_m( void *tree, int node, float *dirDelta,
                                int *posDelta, int deltaRootNode )
{
  float delta[6];

  xanim_evalPoolWeightSelector = deltaRootNode;
  xanim_evalLeafOutputMode = 0;
  XAnimCalcTreeDelta_m( tree, node, 1.0f, delta, 1, 0 );
  if ( delta[0] == 0.0f
    || delta[1] == 0.0f )
  {
    dirDelta[0] = 0.0f;
    dirDelta[1] = 1.0f;
  }
  else
  {
    dirDelta[0] = delta[0];
    dirDelta[1] = delta[1];
  }
  posDelta[0] = ((int *)delta)[3];
  posDelta[1] = ((int *)delta)[4];
  posDelta[2] = ((int *)delta)[5];
  return ((int *)delta)[3];
}

int __cdecl XAnimGetAbsDelta_m( void *tree, int node, float *dirDelta, int *posDelta )
{
  float delta[6];

  xanim_evalLeafOutputMode = 1;
  xanim_evalPoolWeightSelector = 1;
  XAnimCalcTreeDelta_m( tree, node, 1.0f, delta, 1, 0 );
  if ( delta[0] == 0.0f
    && delta[1] == 0.0f )
  {
    dirDelta[0] = 0.0f;
    dirDelta[1] = 1.0f;
  }
  else
  {
    dirDelta[0] = delta[0];
    dirDelta[1] = delta[1];
  }
  posDelta[0] = ((int *)delta)[3];
  posDelta[1] = ((int *)delta)[4];
  posDelta[2] = ((int *)delta)[5];
  return ((int *)delta)[4];
}

/*
 * The ForTime variants take the *source* tree (XAnim) directly and evaluate one
 * leaf node's delta at explicit sample times.  A non-leaf node, or a leaf whose
 * anim-parts "has delta" flag (parts[+3]) is clear, yields the degenerate delta.
 */

void __cdecl XAnimGetRelDeltaForTime_m( int sourceTree, int node, float *dirDelta,
                                        float *posDelta, float time0, float time1 )
{
  const XAnim *source = (const XAnim *)sourceTree;
  const char  *parts;
  float        delta[6];

  if ( !source->entries[node].childCount )
  {
    parts = ((const char **)source->entries[node].u.leafAsset)[1];
    if ( parts[3] )   /* XAnimParts::hasDeltaMotion */
    {
      delta[0] = 0.0f;
      delta[1] = 0.0f;
      delta[2] = 0.0f;
      delta[3] = 0.0f;
      delta[4] = 0.0f;
      delta[5] = 0.0f;
      XAnimCalcRelDeltaParts( delta, (int)parts, 1.0f, time0, time1 );
      if ( delta[0] == 0.0f && delta[1] == 0.0f )
      {
        dirDelta[0] = 0.0f;
        dirDelta[1] = 1.0f;
      }
      else
      {
        dirDelta[0] = delta[0];
        dirDelta[1] = delta[1];
      }
      posDelta[0] = delta[3];
      posDelta[1] = delta[4];
      posDelta[2] = delta[5];
      return;
    }
  }

  dirDelta[0] = 0.0f;
  dirDelta[1] = 1.0f;
  posDelta[0] = 0.0f;
  posDelta[1] = 0.0f;
  posDelta[2] = 0.0f;
}

void __cdecl XAnimGetAbsDeltaForTime_m( const XAnim *sourceTree, int node, float *dirDelta, float *posDelta, float time )
{
  const char *parts;
  float       delta[6];

  if ( !sourceTree->entries[node].childCount )
  {
    parts = ((const char **)sourceTree->entries[node].u.leafAsset)[1];
    if ( parts[3] )   /* XAnimParts::hasDeltaMotion */
    {
      delta[0] = 0.0f;
      delta[1] = 0.0f;
      delta[2] = 0.0f;
      delta[3] = 0.0f;
      delta[4] = 0.0f;
      delta[5] = 0.0f;
      XAnimCalcAbsDeltaParts( delta, (unsigned short *)parts, 1.0f, time );
      if ( delta[0] == 0.0f && delta[1] == 0.0f )
      {
        dirDelta[0] = 0.0f;
        dirDelta[1] = 1.0f;
      }
      else
      {
        dirDelta[0] = delta[0];
        dirDelta[1] = delta[1];
      }
      posDelta[0] = delta[3];
      posDelta[1] = delta[4];
      posDelta[2] = delta[5];
      return;
    }
  }

  dirDelta[0] = 0.0f;
  dirDelta[1] = 1.0f;
  posDelta[0] = 0.0f;
  posDelta[1] = 0.0f;
  posDelta[2] = 0.0f;
}

static XAnimInfo *__cdecl XAnimAllocInfo( XAnimTree *tree, int nodeIndex )
{
    unsigned short handle;

    handle = xanim_pool[0].freeNext;
    if ( !xanim_pool[0].freeNext ) {
        Com_Error( ERR_DROP, "\x15" "exceeded maximum number of anim info" );
        return NULL;
    }

    ++xanim_poolUsedCount;
    if ( xanim_poolUsedCount > xanim_poolHighWaterCount ) {
        xanim_poolHighWaterCount = xanim_poolUsedCount;
    }

    xanim_pool[0].freeNext = xanim_pool[xanim_pool[0].freeNext].freeNext;
    xanim_pool[xanim_pool[0].freeNext].freePrev = 0;
    tree->poolNodeHandles[nodeIndex] = handle;
    return &xanim_pool[handle];
}

static char __cdecl XAnimParentChainHasWeight_m( int nodeIndex, XAnimTree *tree )
{
    while ( nodeIndex ) {
        nodeIndex = tree->sourceTree->entries[nodeIndex].parentIndex;

        if ( XANIM_LANE( tree->poolNodeHandles[nodeIndex] ).currentWeight == 0.0f ) {
            return 0;
        }
    }
    return 1;
}

bool __cdecl XAnimSubtreeHasWeight_m( XAnimTree *tree, int nodeIndex )
{
    unsigned short  handle;
    XAnimEntry     *entry;
    int             childCount;
    int             i;

    handle = tree->poolNodeHandles[nodeIndex];
    if ( handle == 0 ) {
        return 0;
    }
    if ( XANIM_LANE( handle ).currentWeight == 0.0f ) {
        return 0;
    }

    entry      = &tree->sourceTree->entries[nodeIndex];
    childCount = entry->childCount;
    if ( childCount == 0 ) {
        return 1;
    }

    for ( i = 0; i < childCount; ++i ) {
        if ( XAnimSubtreeHasWeight_m( tree, entry->u.parent.firstChildIndex + i ) ) {
            return 1;
        }
    }
    return 0;
}

bool __cdecl XAnimNodeIsActive_m( unsigned int *tree, int node )
{
  return XAnimParentChainHasWeight_m( node, (XAnimTree *)tree )
      && XAnimSubtreeHasWeight_m( (XAnimTree *)tree, node );
}

void __cdecl XAnimClearAnimNode_m( unsigned int *treePtr, int node, float blendTime )
{
  XAnimTree     *tree   = (XAnimTree *)treePtr;
  unsigned short handle = tree->poolNodeHandles[node];

  if ( handle )
  {
    XAnimInfo  *info = &xanim_pool[handle];
    XAnimState *lane = &info->states[xanim_activePoolSlot];

    if ( !XAnimNodeIsActive_m( treePtr, node ) )
    {
      lane->currentWeight = 0.0f;
      lane->weightBlendTimeRemaining = 0.0f;
      lane->targetWeight = 0.0f;
    }
    else if ( lane->targetWeight != 0.0f )
    {
      lane->targetWeight = 0.0f;
      lane->weightBlendTimeRemaining = blendTime;
    }
    else if ( lane->weightBlendTimeRemaining > blendTime )
    {
      lane->weightBlendTimeRemaining = blendTime;
    }
    if ( xanim_activePoolSlot )
      XAnimClearServerNotify( info );
  }
}

void __cdecl XAnimClearAnimSubtree_m( unsigned int *treePtr, int node, float blendTime )
{
  XAnimTree *tree = (XAnimTree *)treePtr;

  if ( tree->poolNodeHandles[node] )
  {
    XAnimEntry *entry;
    int         childCount;
    int         i;

    XAnimClearAnimNode_m( treePtr, node, blendTime );

    entry      = &tree->sourceTree->entries[node];
    childCount = entry->childCount;
    for ( i = 0; i < childCount; ++i )
      XAnimClearAnimSubtree_m( treePtr, entry->u.parent.firstChildIndex + i, blendTime );
  }
}

void __cdecl XAnimClearAnim_m( unsigned int *treePtr, int node, float blendTime )
{
  if ( blendTime < 0.001f )
    blendTime = 0.0f;
  XAnimClearAnimSubtree_m( treePtr, node, blendTime );
}

void __cdecl XAnimClearAnimChildSubtrees_m( unsigned int *treePtr, int node, float blendTime )
{
  XAnimTree  *tree = (XAnimTree *)treePtr;
  int         childCount;
  int         i;
  XAnimEntry *entry;

  if ( blendTime < 0.001f )
    blendTime = 0.0f;

  entry      = &tree->sourceTree->entries[node];
  childCount = entry->childCount;
  for ( i = 0; i < childCount; ++i )
    XAnimClearAnimSubtree_m( treePtr, entry->u.parent.firstChildIndex + i, blendTime );
}

void __cdecl XAnimSetGoalWeight_m( XAnimTree *tree, int nodeIndex, float goalWeight,
                         float blendFactor )
{
    XAnimEntry *parentEntry;
    int         siblingCount;
    int         i;
    float       maxWeight;
    float       blendTime;
    rfloat      blendProduct;

    if ( nodeIndex == 0 ) {
        return;
    }

    maxWeight=0.0f;
    parentEntry  = &tree->sourceTree->entries[
                       tree->sourceTree->entries[nodeIndex].parentIndex];
    siblingCount = parentEntry->childCount;

    for ( i = 0; i < siblingCount; ++i ) {
        int            sibling = parentEntry->u.parent.firstChildIndex + i;
        unsigned short handle  = tree->poolNodeHandles[parentEntry->u.parent.firstChildIndex + i];
        float          weight  = handle ? XANIM_LANE( handle ).currentWeight
                                        : 0.0f;
        float          candidate;

        if ( sibling == nodeIndex ) {
            union { float f; unsigned int u; } bits;

            bits.f    = goalWeight - weight;
            bits.u   &= 0x7FFFFFFFu;
            candidate = bits.f;
        } else {
            candidate = weight;
        }

        if ( candidate > maxWeight ) {
            maxWeight = candidate;
        }
    }

    blendProduct = (rfloat)maxWeight * blendFactor;
    blendTime    = (float)blendProduct;
    if ( blendProduct < 0.001f ) {
        blendTime = 0.0f;
    }

    for ( i = 0; i < siblingCount; ++i ) {
        if ( parentEntry->u.parent.firstChildIndex + i != nodeIndex ) {
            XAnimClearAnimNode_m( (unsigned int *)tree, parentEntry->u.parent.firstChildIndex + i, blendTime );
        }
    }
}

void __cdecl XAnimSetAnimKnob_m( unsigned int *tree, int node, float weight,
                                    float blendTime, float rate,
                                    unsigned __int16 notifyName, unsigned __int16 notifyType,
                                    int animFlags )
{
  if ( weight < 0.001f )
    weight = 0.0f;
  XAnimSetGoalWeight_m( (XAnimTree *)tree, node, weight, blendTime );
  XAnimSetAnimKnobInternal_m( (XAnimTree *)tree, node, weight, blendTime, rate,
                              notifyName, notifyType, animFlags );
}

int __cdecl XAnimSetAnimKnobAll_m( unsigned int *treePtr, int node, int stopNode,
                                   float weight, float blendTime, float rate,
                                   unsigned __int16 notifyName, unsigned __int16 notifyType,
                                   int animFlags )
{
  XAnimTree *tree = (XAnimTree *)treePtr;
  int        result;
  int        cur;

  xanim_currentTree = (int)treePtr;
  if ( weight < 0.001f )
    weight = 0.0f;

  XAnimSetGoalWeight_m( tree, node, weight, blendTime );
  result = XAnimSetAnimInternal_m( node, weight, blendTime, rate, 0,
                                   notifyName, notifyType );
  cand_XAnimSeedParentChain( node, blendTime );
  XAnimReseedTiming_m( node, animFlags );
  if ( xanim_activePoolSlot )
    XAnimUpdateNotifyIndex_m( node );
  cur = node;
  while ( cur )
  {
    cur = tree->sourceTree->entries[cur].parentIndex;
    if ( cur == stopNode )
      return result;

    XAnimSetGoalWeight_m( tree, cur, 1.0f, blendTime );
    XAnimSetAnimInternal_m( cur, 1.0f, blendTime, 1.0f, 0, 0, 0 );
    XAnimReseedTiming_m( cur, animFlags );
    if ( xanim_activePoolSlot )
      XAnimUpdateNotifyIndex_m( cur );
  }
  return 1;
}

extern int __cdecl XAnimSetAnimInternalLimited_m( int a3, int a4, float a5, float a6, float a7,
                               unsigned __int16 a1, unsigned __int16 a2, int a8 );

int __cdecl XAnimSetAnimLimited_m( unsigned int *tree, int node, float weight,
                                   float blendTime, float rate,
                                   unsigned __int16 notifyName, unsigned __int16 notifyType,
                                   int animFlags )
{
  if ( weight < 0.001f )
    weight = 0.0f;
  XAnimSetGoalWeight_m( (XAnimTree *)tree, node, weight, blendTime );
  return XAnimSetAnimInternalLimited_m( (int)tree, node, weight, blendTime, rate,
                                        notifyName, notifyType, animFlags );
}

void __cdecl XAnimClearAnimChildren_m( unsigned int *treePtr, int node, float blendTime )
{
  XAnimTree  *tree = (XAnimTree *)treePtr;
  XAnimEntry *entry;
  int         childCount;
  int         i;

  if ( blendTime < 0.001f )
    blendTime = 0.0f;

  entry      = &tree->sourceTree->entries[node];
  childCount = entry->childCount;
  for ( i = 0; i < childCount; ++i )
    XAnimClearAnimNode_m( treePtr, entry->u.parent.firstChildIndex + i, blendTime );
}

int __cdecl XAnimClearTree_r( unsigned int *treePtr, int node )
{
  XAnimTree     *tree   = (XAnimTree *)treePtr;
  unsigned short handle = tree->poolNodeHandles[node];
  int            result = node;

  if ( handle )
  {
    XAnimEntry *entry      = &tree->sourceTree->entries[node];
    int         childCount = entry->childCount;
    int         i;

    for ( i = 0; i < childCount; ++i )
      XAnimClearTree_r( treePtr, entry->u.parent.firstChildIndex + i );

    result = XAnimFreeInfo( handle );
    tree->poolNodeHandles[node] = 0;
  }
  return result;
}

void __cdecl XAnimClearTree( XAnimTree *tree )
{
    unsigned short *table;
    int             nodeCount;
    int             tableIndex;
    int             size;
    int             i;

    XAnimClearTree_r( (unsigned int *)tree, 0 );

    nodeCount = tree->sourceTree->nodeCount;
    table     = (unsigned short *)( (char *)tree + 8 + 2 * nodeCount );
    size      = 3 * nodeCount + 1;

    for ( tableIndex = 0; tableIndex < 2; ++tableIndex ) {
        for ( i = tree->sourceTree->nodeCount - 1; i >= 0; --i ) {
            unsigned short handle = table[i];

            if ( handle ) {
                XAnimParts_min *parts =
                    (XAnimParts_min *)
                        ( (void **)tree->sourceTree->entries[i].u.leafAsset )[1];

                SL_RemoveRefToStringOfLen(
                    handle,
                    (unsigned int)( (int)*(const short *)parts->partNameHandles
                                    + 16 ) );
                table[i] = 0;
            }
        }
        table = (unsigned short *)( (char *)&tree->poolNodeHandles[nodeCount] + size );
    }
}

static int __cdecl cand_XAnimClearSecondaryTiming( int info )
{
  XAnimState *state = &( (XAnimInfo *)info )->states[1];

  state->time          = 0.0f;
  state->cycleCount    = 0;
  state->oldTime       = 0.0f;
  state->oldCycleCount = 0;
  return info;
}

static int __cdecl cand_XAnimClearPrimaryTiming( int info )
{
  XAnimState *state = &( (XAnimInfo *)info )->states[0];

  state->time          = 0.0f;
  state->cycleCount    = 0;
  state->oldTime       = 0.0f;
  state->oldCycleCount = 0;
  return info;
}

int __cdecl cand_XAnimFindHeaviestLeaf( int node )
{
  XAnimEntry *entry;
  int         childCount;
  int         best;
  int         leaf;
  int         i;
  float       bestWeight;
  float       weight;

  entry      = &((XAnimTree *)xanim_currentTree)->sourceTree->entries[node];
  if ( !entry->childCount )
    return node;

  bestWeight = 0.0f;
  best       = 0;
  childCount = entry->childCount;
  for ( i = 0; i < childCount; ++i )
  {
    weight = XANIM_LANE( ((XAnimTree *)xanim_currentTree)->poolNodeHandles[entry->u.parent.firstChildIndex + i] ).targetWeight;
    if ( !( weight <= bestWeight ) )
    {
      leaf = cand_XAnimFindHeaviestLeaf( entry->u.parent.firstChildIndex + i );
      if ( leaf )
      {
        bestWeight = weight;
        best       = leaf;
      }
    }
  }
  return best;
}

float CM_Q_fabs( float v );

int __cdecl XAnimSetAnimInternal_m( int nodeIndex, float weight, float blendTime,
                        float rate, char force, unsigned __int16 notifyName,
                        __int16 notifyType )
{
    XAnimInfo      *node;
    unsigned short  handle;
    float           weightDelta;
    rfloat          blendRemaining;
    int             slot;

    handle = ((XAnimTree *)xanim_currentTree)->poolNodeHandles[nodeIndex];
    if ( !handle ) {
        if ( weight == 0.0f && !force ) {
            return 0;
        }
        node = XAnimAllocInfo( (XAnimTree *)xanim_currentTree, nodeIndex );
        Com_Memset( node->states, 0, 2 * sizeof( XAnimState ) );
        node->notifyName       = 0;
        node->notifyIndex      = -1;
        node->notifyChildIndex = 0;
        node->notifyType       = 0;
    } else {
        node = &xanim_pool[handle];
        if ( xanim_activePoolSlot && node->notifyName ) {
            SL_RemoveRefToString( node->notifyName );
        }
    }

    if ( nodeIndex == 0 ) {
        weight    = 1.0f;
        blendTime = 0.0f;
        rate      = 1.0f;
    }

    slot = xanim_activePoolSlot;

    node->states[slot].targetWeight             = weight;
    weightDelta = weight - node->states[slot].currentWeight;
    weightDelta = CM_Q_fabs( weightDelta );

    blendRemaining                              = (rfloat)weightDelta * blendTime;
    node->states[slot].weightBlendTimeRemaining = (float)blendRemaining;

    if ( blendRemaining < 0.001f ) {
        node->states[slot].weightBlendTimeRemaining = 0.0f;
        node->states[slot].currentWeight            = weight;
    } else if ( node->states[slot].currentWeight == 0.0f ) {
        node->states[slot].currentWeight = weight * 0.001f;
    }
    node->states[slot].rateScale = rate;

    if ( slot ) {
        XAnimEntry *entry;

        node->notifyName = notifyName;
        if ( notifyName ) {
            SL_AddRefToString( notifyName );
        }
        node->notifyIndex = -1;
        entry = &((XAnimTree *)xanim_currentTree)->sourceTree->entries[nodeIndex];

        if ( !notifyName || entry->childCount == 0
          || ( entry->u.parent.flags & 3 ) == 0 ) {
            node->notifyChildIndex = 0;
            return 0;
        }

        node->notifyChildIndex = (unsigned short)cand_XAnimFindHeaviestLeaf( nodeIndex );
        if ( !node->notifyChildIndex ) {
            return 2;
        }
    } else {
        node->notifyType = notifyType;
    }
    return 0;
}

static void __cdecl XAnimSetRate_m(int nodeIndex, float rate)
{
    XAnimTree     *tree = (XAnimTree *)xanim_currentTree;
    unsigned short handle = tree->poolNodeHandles[nodeIndex];

    XANIM_LANE( handle ).rateScale = rate;
}

void __cdecl XAnimSetupSyncNodes_r( unsigned int *treePtr, int node, unsigned char isFirst )
{
  XAnim *source=(XAnim *)treePtr;
  XAnimEntry *entry=&source->entries[node];
  int childCount=entry->childCount;
  int syncFlag;
  int i;
  char result;
  if ( !childCount ) {
    const int *leafAsset=(const int *)entry->u.leafAsset;
    if ( *(const unsigned char *)(leafAsset[1]+2) != (unsigned char)isFirst ) {
      if ( (unsigned char)isFirst ) {
        Com_Error(ERR_DROP,"\x15" "animation '%s' in '%s' cannot be sync looping and nonlooping",leafAsset[0],source->name);
        return;
      }
      Com_Error(ERR_DROP,"\x15" "animation '%s' in '%s' cannot be sync nonlooping and looping",leafAsset[0],source->name);
    }
    return;
  }
  if ( entry->u.parent.flags & 3 ) {

    int depth=0;
    do {
      entry=&source->entries[entry->u.parent.firstChildIndex];
      ++depth;
    } while ( entry->childCount );
    Com_Error(ERR_DROP,"\x15" "duplicate specification of animation sync in '%s', %d nodes above '%s'",source->name,depth,*(const int *)entry->u.leafAsset);
  }
  syncFlag=((unsigned char)isFirst == 0)+1;
  entry->u.parent.flags |= (unsigned short)syncFlag;
  for(i=0;i<childCount;++i)
    XAnimSetupSyncNodes_r(treePtr,entry->u.parent.firstChildIndex+i,isFirst);
  return;
}

void __cdecl XAnimCheckSyncNodes_r( unsigned int *treePtr, int node )
{
  XAnim        *source = (XAnim *)treePtr;
  int           childCount;
  int           syncFlags;
  unsigned char isLooping;
  int           i;

  childCount = source->entries[node].childCount;
  if ( !childCount )
    return;

  syncFlags = source->entries[node].u.parent.flags & 3;
  if ( syncFlags )
  {
    if ( syncFlags == 3 )
      Com_Error( ERR_DROP, "\x15" "animation cannot be sync looping and sync nonlooping" );
    source->entries[node].u.parent.flags |= 4;
    isLooping = syncFlags == 1;
    for ( i = 0; i < childCount; ++i )
      XAnimSetupSyncNodes_r( treePtr, source->entries[node].u.parent.firstChildIndex + i, isLooping );
  }
  else
  {
    for ( i = 0; i < childCount; ++i )
      XAnimCheckSyncNodes_r( treePtr, source->entries[node].u.parent.firstChildIndex + i );
  }
}

void __cdecl XAnimSetupSyncNodes(unsigned int *a1)
{
  XAnimCheckSyncNodes_r(a1, 0);
}

int XAnimIsLeafNode_m(const XAnim *tree,unsigned int index) {
 const XAnimEntry *entry=&tree->entries[index];
 return entry->childCount==0 || (entry->u.parent.flags&3)!=0;
}

int __cdecl XAnimIsPrimitive( XAnim *anims, int animIndex )
{
  return anims->entries[animIndex].childCount == 0;
}

void __cdecl XAnimSetTime_m( XAnimTree *tree, int node, float time )
{
    unsigned short handle = tree->poolNodeHandles[node];

    if ( handle ) {
        XAnimInfo  *info = &xanim_pool[handle];
        XAnimState *lane = &info->states[xanim_activePoolSlot];

        lane->time          = time;
        lane->cycleCount    = 0;
        lane->oldTime       = time;
        lane->oldCycleCount = 0;
    }
}

static int __cdecl cand_XAnimCopyTiming( int srcInfo, int dstInfo )
{
  int        slot = xanim_activePoolSlot;
  XAnimInfo *dst  = (XAnimInfo *)dstInfo;
  XAnimInfo *src  = (XAnimInfo *)srcInfo;

  dst->states[slot].time          = src->states[slot].time;
  dst->states[slot].cycleCount    = src->states[slot].cycleCount;
  dst->states[slot].oldTime       = src->states[slot].oldTime;
  dst->states[slot].oldCycleCount = src->states[slot].oldCycleCount;
  return 28 * slot;
}

int __cdecl XAnimSetUser(int slot)
{
  xanim_activePoolSlot = slot;
  return slot;
}

void __cdecl XAnimUpdateNotifyIndex_m( int node )
{
    XAnimInfo  *info = &xanim_pool[((XAnimTree *)xanim_currentTree)->poolNodeHandles[node]];
    XAnimEntry *entry;

    if ( !info->notifyName ) {
        return;
    }

    if ( *(const int *)&info->states[1].time == 1065353216 ) {
        info->notifyIndex = -1;
        return;
    }

    entry = &((XAnimTree *)xanim_currentTree)->sourceTree->entries[node];
    if ( entry->childCount != 0 ) {
        if ( !info->notifyChildIndex ) {
            return;
        }
        entry = &((XAnimTree *)xanim_currentTree)->sourceTree->entries[info->notifyChildIndex];
    }

    info->notifyIndex = (short)XAnimGetNextNotifyTime( XANIM_NOTIFY_ARG( entry ), (int)info,
                                           info->states[1].time );
}

void __cdecl XAnimPushTimingToSubtree_m( int node, int srcInfo )
{
  XAnimTree  *tree       = (XAnimTree *)xanim_currentTree;
  XAnimEntry *entry      = &tree->sourceTree->entries[node];
  int         childCount = entry->childCount;
  int         i;

  for ( i = 0; i < entry->childCount; ++i )
  {
    int            child  = entry->u.parent.firstChildIndex + i;
    unsigned short handle = ((XAnimTree *)xanim_currentTree)->poolNodeHandles[child];

    if ( handle )
    {
      int         slot = xanim_activePoolSlot;
      XAnimInfo *dst=&xanim_pool[handle];
      XAnimInfo *src=(XAnimInfo *)srcInfo;

      dst->states[slot].time          = src->states[slot].time;
      dst->states[slot].cycleCount    = src->states[slot].cycleCount;
      dst->states[slot].oldTime       = src->states[slot].oldTime;
      dst->states[slot].oldCycleCount = src->states[slot].oldCycleCount;

      if ( slot )
        XAnimUpdateNotifyIndex_m( child );
      XAnimPushTimingToSubtree_m( child, srcInfo );
    }
  }

}

void __cdecl XAnimReseedTiming_m( int nodeIndex, int forceClear )
{
    XAnimTree  *tree = (XAnimTree *)xanim_currentTree;
    int         walk = nodeIndex;
    XAnimInfo  *info;
    XAnimEntry *entry;

    while ( walk ) {
        entry = &tree->sourceTree->entries[walk];
        info  = &xanim_pool[tree->poolNodeHandles[walk]];
        if ( entry->childCount && ( entry->u.parent.flags & 4 ) ) {
            goto found;
        }
        walk = entry->parentIndex;
    }

    if ( !tree->sourceTree->entries[nodeIndex].childCount ) {
        if ( forceClear
          || !XAnimParentChainHasWeight_m( nodeIndex, tree )
          || !XAnimSubtreeHasWeight_m( tree, nodeIndex ) ) {
            if ( !xanim_activePoolSlot ) {
                cand_XAnimClearPrimaryTiming( (int)&xanim_pool[tree->poolNodeHandles[nodeIndex]] );
            } else {
                cand_XAnimClearSecondaryTiming( (int)&xanim_pool[tree->poolNodeHandles[nodeIndex]] );
            }
        }
    }
    return;

found:
    if ( forceClear
      || !XAnimParentChainHasWeight_m( walk, tree )
      || !XAnimSubtreeHasWeight_m( tree, walk ) ) {
        if ( !xanim_activePoolSlot ) {
            cand_XAnimClearPrimaryTiming( (int)info );
        } else {
            cand_XAnimClearSecondaryTiming( (int)info );
        }
    }

    XAnimPushTimingToSubtree_m( nodeIndex, (int)info );

    if ( nodeIndex == walk ) {
        return;
    }
    do {
        XAnimInfo *dst;

        cand_XAnimCopyTiming( (int)info, (int)&xanim_pool[tree->poolNodeHandles[nodeIndex]] );
        if ( xanim_activePoolSlot ) {
            dst = &xanim_pool[tree->poolNodeHandles[nodeIndex]];
            if ( dst->notifyName ) {
                if ( *(const int *)&dst->states[1].time == 1065353216 ) {
                    dst->notifyIndex = -1;
                } else {
                    entry = &tree->sourceTree->entries[nodeIndex];
                    if ( entry->childCount == 0 || dst->notifyChildIndex ) {
                        if ( entry->childCount != 0 ) {
                            entry = &tree->sourceTree->entries[dst->notifyChildIndex];
                        }
                        dst->notifyIndex = (short)XAnimGetNextNotifyTime(
                            XANIM_NOTIFY_ARG( entry ), (int)dst, dst->states[1].time );
                    }
                }
            }
        }
        nodeIndex = tree->sourceTree->entries[nodeIndex].parentIndex;
    } while ( nodeIndex != walk );
}

void __cdecl cand_XAnimSeedParentChain( int node, float blendTime )
{
  XAnimTree *tree;

  while ( node )
  {
    tree = (XAnimTree *)xanim_currentTree;
    node = tree->sourceTree->entries[node].parentIndex;
    if ( tree->poolNodeHandles[node] )   /* already seeded -- stop climbing */
      break;
    XAnimSetAnimInternal_m( node, 0.0f, blendTime, 1.0f, 1, 0, 0 );
  }
}

int __cdecl XAnimSetAnimInternalLimited_m( int tree, int node, float weight,
                                           float blendTime, float rate,
                                           unsigned __int16 notifyName, unsigned __int16 notifyType,
                                           int animFlags )
{
  int result;

  xanim_currentTree = tree;
  if ( weight < 0.001f )
    weight = 0.0f;
  result = XAnimSetAnimInternal_m( node, weight, blendTime, rate, 0,
                                   notifyName, notifyType );
  cand_XAnimSeedParentChain( node, blendTime );
  XAnimReseedTiming_m( node, animFlags );
  if ( xanim_activePoolSlot )
    XAnimUpdateNotifyIndex_m( node );
  return result;
}

void __cdecl XAnimSetAnimRate_m( XAnimTree *tree, int node, float rate )
{
    unsigned short handle;

    xanim_currentTree = (int)tree;
    handle = tree->poolNodeHandles[node];
    XANIM_LANE( handle ).rateScale = rate;
}

int __cdecl XAnimIsLooped_m( const XAnim *sourceTree, int node )
{
  const XAnimEntry *entry = &sourceTree->entries[node];

  if ( entry->childCount )
    return (unsigned char)( entry->u.parent.flags & 1 );
  return *(const unsigned char *)( ((const int *)entry->u.leafAsset)[1] + 2 );
}

int XAnimNotetrackExists_m(const XAnim *tree,unsigned int index,unsigned short name) {
 const XAnimEntry *entry=&tree->entries[index];
 XAnimParts *parts=*(XAnimParts **)((char*)entry->u.leafAsset+4);
 XAnimNotifyInfo *note=parts->notify;
 if(!note)return 0;
 while(note->name) { if(note->name==name)return 1; ++note; }
 return 0;
}

void __cdecl XAnimSetAnimKnobInternal_m( XAnimTree *tree, int node, float weight,
                            float blendTime, float rate, unsigned __int16 notifyName,
                            unsigned __int16 notifyType, int animFlags )
{
    int ancestor;

    xanim_currentTree = (int)tree;
    if ( weight < 0.001f ) {
        weight = 0.0f;
    }

    XAnimSetAnimInternal_m( node, weight, blendTime, rate, 0,
                notifyName, notifyType );

    ancestor = node;
    while ( ancestor ) {
        unsigned short handle;

        ancestor = tree->sourceTree->entries[ancestor].parentIndex;
        handle   = tree->poolNodeHandles[ancestor];
        if ( !handle || XANIM_LANE( handle ).targetWeight == 0.0f ) {
            XAnimSetAnimInternal_m( ancestor, 1.0f, blendTime, 1.0f, 0, 0, 0 );
        }
    }

    XAnimReseedTiming_m( node, animFlags );
    if ( xanim_activePoolSlot ) {
        XAnimUpdateNotifyIndex_m( node );
    }
}

/*
 * A saved XAnimState is serialized (and restored) as a fixed 28-byte record in
 * this field order, which differs from the in-memory struct order:
 *   [+0]time [+4]oldTime [+8]cycleCount [+10]oldCycleCount
 *   [+12]targetWeight [+16]rateScale [+20]weightBlendTimeRemaining [+24]currentWeight
 */

static float *__cdecl cand_XAnimReadTransform( float *dstState )
{
  extern float ReadFloat(void);
  extern __int16 ReadShort(void);
  XAnimState *state=(XAnimState *)dstState;
  state->time=ReadFloat();
  state->oldTime=ReadFloat();
  state->cycleCount=ReadShort();
  state->oldCycleCount=ReadShort();
  state->targetWeight=ReadFloat();
  state->rateScale=ReadFloat();
  state->weightBlendTimeRemaining=ReadFloat();
  state->currentWeight=ReadFloat();
  return (float *)scrSave_readPos;
}

static void __cdecl cand_XAnimWriteState( const XAnimState *state )
{
  extern void WriteShort(unsigned short value);
  extern void WriteFloat(float value);

  WriteFloat( state->time );
  WriteFloat( state->oldTime );
  WriteShort( state->cycleCount );
  WriteShort( state->oldCycleCount );
  WriteFloat( state->targetWeight );
  WriteFloat( state->rateScale );
  WriteFloat( state->weightBlendTimeRemaining );
  WriteFloat( state->currentWeight );
}

static void __cdecl cand_XAnimReadString( int infoPtr )
{
  extern __int16 ReadShort(void);
  extern __int16 SafeReadString(void);
  extern char ReadByte(void);
  extern __int16 ReadString(void);
  XAnimInfo *info=(XAnimInfo *)infoPtr;
  info->notifyIndex=ReadShort();
  info->notifyChildIndex=ReadShort();
  info->notifyType=ReadShort();
  info->notifyName=ReadByte()?ReadString():(__int16)0;
  cand_XAnimReadTransform((float *)&info->states[0]);
  cand_XAnimReadTransform((float *)&info->states[1]);
}

void __cdecl cand_XAnimWriteInfo( int *infoPtr )
{
  extern void *TempMalloc(int size);
  extern void WriteShort(unsigned short value);
  extern void WriteByte(unsigned char value);
  extern void SafeWriteString(unsigned short value);
  XAnimInfo *info=(XAnimInfo *)infoPtr;
  WriteShort(info->notifyIndex);
  WriteShort(info->notifyChildIndex);
  WriteShort(info->notifyType);
  if(info->notifyName){WriteByte(1);WriteString(info->notifyName);}else WriteByte(0);
  cand_XAnimWriteState(&info->states[0]);
  cand_XAnimWriteState(&info->states[1]);
}

void __cdecl cand_XAnimReadInfo( XAnimInfo *dst, const void *src )
{
  memcpy( dst, src, 0x44u );

  if ( dst->notifyName )
    ++*(unsigned short *)SL_REFSTRING( dst->notifyName );
}

unsigned int __cdecl cand_XAnimRestoreTree( int treePtr )
{
  XAnimTree     *tree = (XAnimTree *)treePtr;
  unsigned int   bitmapBytes;
  char          *bitmap;
  int            savedReadPos;
  unsigned int   nodeCount;
  int            i;

  bitmapBytes  = ( ( (unsigned int)tree->sourceTree->nodeCount - 1 ) >> 3 ) + 1;
  bitmap       = (char *)alloca( bitmapBytes );
  savedReadPos = (int)scrSave_readPos;
  Com_Memcpy( bitmap, (const void *)scrSave_readPos, bitmapBytes );
  nodeCount    = tree->sourceTree->nodeCount;
  scrSave_readPos = (char *)( savedReadPos + bitmapBytes );

  for ( i = 0; i < nodeCount; ++i )
  {
    if ( ( bitmap[i >> 3] & (1 << (i & 7)) ) != 0 )
    {
      XAnimInfo *info = XAnimAllocInfo( tree, i );
      cand_XAnimReadString( (int)info );
    }
    nodeCount = tree->sourceTree->nodeCount;
  }
  return nodeCount;
}

void __cdecl cand_XAnimSaveTree( XAnimTree *tree )
{
  unsigned int   bitmapBytes;
  unsigned char *bitmap;
  int            i;
  int            newPos;
  char          *dst;

  bitmapBytes = ( ( (unsigned int)tree->sourceTree->nodeCount - 1 ) >> 3 ) + 1;
  bitmap = (unsigned char *)alloca( bitmapBytes );
  Com_Memset( bitmap, 0, bitmapBytes );

  for ( i = 0; i < (unsigned int)tree->sourceTree->nodeCount; i++ )
    if ( tree->poolNodeHandles[i] )
      bitmap[i >> 3] |= 1 << ( i & 7 );

  newPos = currentPos + bitmapBytes;
  dst    = (char *)Hunk_ReallocateTempMemory( newPos ) + currentPos;
  currentPos = newPos;
  Com_Memcpy( dst, bitmap, bitmapBytes );

  for ( i = 0; i < (unsigned int)tree->sourceTree->nodeCount; i++ )
    if ( tree->poolNodeHandles[i] )
      cand_XAnimWriteInfo( (int *)&xanim_pool[ tree->poolNodeHandles[i] ] );
}

void __cdecl XAnimCopyTree( const XAnimTree *from, XAnimTree *to )
{
    int            nodeCount;
    int            i;
    unsigned short srcHandle;
    XAnimInfo     *dst;

    nodeCount = from->sourceTree->nodeCount;

    for ( i = 0 ; i < nodeCount ; i++ ) {
        srcHandle = from->poolNodeHandles[i];

        if ( !srcHandle ) {
            if ( to->poolNodeHandles[i] ) {
                XAnimFreeInfo( to->poolNodeHandles[i] );
                to->poolNodeHandles[i] = 0;
            }
            continue;
        }

        if ( !to->poolNodeHandles[i] ) {
            dst = XAnimAllocInfo( to, i );
        } else {
            dst = &xanim_pool[ to->poolNodeHandles[i] ];
            if ( dst->notifyName ) {
                SL_RemoveRefToString( dst->notifyName );
            }
        }

        memcpy( dst, &xanim_pool[srcHandle], sizeof( XAnimInfo ) );

        if ( dst->notifyName ) {
            SL_AddRefToString( dst->notifyName );
        }
    }
}
