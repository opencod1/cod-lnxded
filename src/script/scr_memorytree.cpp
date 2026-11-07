#ifdef __cplusplus
extern "C" {
#endif

#include "scr_local.h"

#pragma bss_seg(push, ".bss$mt0")
scrMemBlock_t   scrMemTree_blocks[SCR_MT_BLOCK_COUNT];
#pragma bss_seg(pop)

unsigned short  scrMemTree_freeRoots[SCR_MT_BUCKET_COUNT];

int             scrMemTree_allocBuckets;
int             scrMemTree_allocInstances;

const char     *scrMemTree_constBase;
const char     *scrMemTree_constEnd;
int             scrMemTree_constLen;

int             GetRefString_var;

static unsigned char    mt_popcount[SCR_MT_LOOKUP_COUNT];
static unsigned char    mt_trailingZeroBits[SCR_MT_LOOKUP_COUNT];
#pragma bss_seg(push, ".bss$mt1")
static unsigned char    mt_bitWidth[SCR_MT_LOOKUP_COUNT];
#pragma bss_seg(pop)

static void MT_InitBits( void ) {
	int             value;
	int             bits;
	int             count;

	for ( value = 0; value < SCR_MT_LOOKUP_COUNT; value++ ) {
		count = 0;
		for ( bits = value; bits; bits >>= 1 ) {
			if ( bits & 1 ) {
				count++;
			}
		}
		mt_popcount[value] = count;

		count = 8;
		while ( ( value & ( ( 1 << count ) - 1 ) ) != 0 ) {
			count--;
		}
		mt_trailingZeroBits[value] = count;

		count = 0;
		for ( bits = value; bits; bits >>= 1 ) {
			count++;
		}
		mt_bitWidth[value] = count;
	}
}

static int MT_GetScore( int blockIndex ) {
	int distance;
	unsigned char *bytes;
	int lowByte;
	int highByte;
	int score;
	int trailingZeros;

	distance = SCR_MT_BLOCK_COUNT - blockIndex;
	bytes = (unsigned char *)&distance;
	lowByte = bytes[0];
	highByte = bytes[1];

	score = distance - ( mt_popcount[lowByte] + mt_popcount[highByte] );

	trailingZeros = mt_trailingZeroBits[lowByte];
	if ( !lowByte ) {
		trailingZeros += mt_trailingZeroBits[highByte];
	}

	return score + ( 1 << trailingZeros );
}

static int MT_GetSubTreeSize( int blockIndex ) {
	if ( blockIndex == 0 ) {
		return 0;
	}
	{
		scrMemNode_t *node = &scrMemTree_blocks[blockIndex].node;

		return 1 + MT_GetSubTreeSize( node->left ) + MT_GetSubTreeSize( node->right );
	}
}

void MT_DumpTree( void ) {
	int bucket;
	int nodes;
	int total;

	Com_Printf( "********************************\n" );
	for ( bucket = 0; bucket <= SCR_MT_MAX_BUCKET; bucket++ ) {
		nodes = MT_GetSubTreeSize( scrMemTree_freeRoots[bucket] );
		total = nodes << bucket;
		Com_Printf( "%d subtree has %d * %d = %d free buckets\n",
					bucket, nodes, 1 << bucket, total );
	}
	Com_Printf( "********************************\n" );
	Com_Printf( "********************************\n" );
	Com_Printf( "total memory alloc buckets: %d (%d instances)\n",
				scrMemTree_allocBuckets, scrMemTree_allocInstances );
	Com_Printf( "total memory free buckets: %d\n",
				0xFFFF - scrMemTree_allocBuckets );
	Com_Printf( "********************************\n" );
}

int Scr_GetStringUsage( void ) {
	return scrMemTree_allocBuckets;
}

static void MT_Error( const char *caller, int size ) {
	MT_DumpTree();
	Scr_TerminalError( va( "%s: failed allocation of %d bytes for script usage", caller, size ) );
}

static int MT_GetSize( int size ) {
	int blocks;
	int bucket;

	if ( size < SCR_MT_MAX_ALLOC_SIZE ) {
		blocks = ( size + SCR_MT_BLOCK_SIZE - 1 ) / SCR_MT_BLOCK_SIZE - 1;
		if ( blocks <= 255 ) {
			bucket = mt_bitWidth[blocks];
		} else {
			bucket = mt_bitWidth[blocks >> 8] + 8;
		}
		return bucket;
	}
	MT_Error( "MT_GetSize: max allocation exceeded", size );
	return 0;
}

static void MT_AddMemoryNode( int blockIndex, int bucket ) {
	unsigned short *link;
	int             current;
	int             blockKey;
	int             centre;
	int             span;

	link = &scrMemTree_freeRoots[bucket];
	current = *link;

	if ( current != 0 ) {
		blockKey = MT_GetScore( blockIndex );
		centre = 0;
		span = SCR_MT_BLOCK_COUNT;

		do {
			if ( MT_GetScore( current ) < blockKey ) {
				for ( ;; ) {
					*link = (unsigned short)blockIndex;
					scrMemTree_blocks[blockIndex] = scrMemTree_blocks[current];

					if ( current == 0 ) {
						return;
					}

					span >>= 1;
					if ( current < centre ) {
						link = &scrMemTree_blocks[blockIndex].node.left;
						centre -= span;
					} else {
						link = &scrMemTree_blocks[blockIndex].node.right;
						centre += span;
					}
					blockIndex = current;
					current = *link;
				}
			}

			span >>= 1;
			if ( blockIndex < centre ) {
				link = &scrMemTree_blocks[current].node.left;
				centre -= span;
			} else {
				link = &scrMemTree_blocks[current].node.right;
				centre += span;
			}
			current = *link;
		} while ( current != 0 );
	}

	*link = (unsigned short)blockIndex;
	scrMemTree_blocks[blockIndex].node.left = 0;
	scrMemTree_blocks[blockIndex].node.right = 0;
}

static bool MT_RemoveMemoryNode( int blockIndex, int bucket ) {
	unsigned short *link;
	int             current;
	int             centre;
	int             span;
	int             leftScore;
	int             rightScore;
	scrMemNode_t    replacement;
	scrMemNode_t    moved;

	centre = 0;
	span = SCR_MT_BLOCK_COUNT;
	link = &scrMemTree_freeRoots[bucket];

	current = *link;
	while ( current != 0 ) {
		if ( blockIndex == current ) {
			replacement = scrMemTree_blocks[current].node;
			for ( ;; ) {
				if ( replacement.left == 0 ) {
					blockIndex = replacement.right;
					*link = (unsigned short)blockIndex;
					if ( blockIndex == 0 ) {
						return qtrue;
					}
					link = &scrMemTree_blocks[blockIndex].node.right;
				} else if ( replacement.right == 0 ) {
					blockIndex = replacement.left;
					*link = (unsigned short)blockIndex;
					link = &scrMemTree_blocks[blockIndex].node.left;
				} else {
					leftScore = MT_GetScore( replacement.left );
					rightScore = MT_GetScore( replacement.right );
					if ( leftScore < rightScore ) {
						blockIndex = replacement.right;
						*link = (unsigned short)blockIndex;
						link = &scrMemTree_blocks[blockIndex].node.right;
					} else {
						blockIndex = replacement.left;
						*link = (unsigned short)blockIndex;
						link = &scrMemTree_blocks[blockIndex].node.left;
					}
				}

				moved = replacement;
				replacement = scrMemTree_blocks[blockIndex].node;
				scrMemTree_blocks[blockIndex].node = moved;
			}
		}
		if ( blockIndex == centre ) {
			return qfalse;
		}

		span >>= 1;
		if ( blockIndex < centre ) {
			link = &scrMemTree_blocks[current].node.left;
			centre -= span;
		} else {
			link = &scrMemTree_blocks[current].node.right;
			centre += span;
		}
		current = *link;
	}

	return qfalse;
}

static void MT_RemoveHeadMemoryNode( int bucket ) {
	unsigned short *link;
	int             next;
	int             leftScore;
	int             rightScore;
	scrMemNode_t    replacement;
	scrMemNode_t    moved;

	link = &scrMemTree_freeRoots[bucket];
	next = *link;
	replacement = scrMemTree_blocks[next].node;

	for ( ;; ) {
		if ( replacement.left == 0 ) {
			next = replacement.right;
			*link = (unsigned short)next;
			if ( next == 0 ) {
				return;
			}
			link = &scrMemTree_blocks[next].node.right;
		} else if ( replacement.right == 0 ) {
			next = replacement.left;
			*link = (unsigned short)next;
			link = &scrMemTree_blocks[next].node.left;
		} else {
			leftScore = MT_GetScore( replacement.left );
			rightScore = MT_GetScore( replacement.right );
			if ( leftScore < rightScore ) {
				next = replacement.right;
				*link = (unsigned short)next;
				link = &scrMemTree_blocks[next].node.right;
			} else {
				next = replacement.left;
				*link = (unsigned short)next;
				link = &scrMemTree_blocks[next].node.left;
			}
		}

		moved = replacement;
		replacement = scrMemTree_blocks[next].node;
		scrMemTree_blocks[next].node = moved;
	}
}

void MT_Init( void ) {
	int bucket;

	GetRefString_var = (int)scrMemTree_blocks;

	MT_InitBits();

	for ( bucket = 0; bucket < SCR_MT_BUCKET_COUNT; bucket++ ) {
		scrMemTree_freeRoots[bucket] = 0;
	}

	scrMemTree_blocks[0].node.left = 0;
	scrMemTree_blocks[0].node.right = 0;

	scrMemTree_constBase = (const char *)&scrMemTree_blocks[SCR_MT_BLOCK_COUNT];
	scrMemTree_constEnd = (const char *)&scrMemTree_blocks[SCR_MT_BLOCK_COUNT];
	scrMemTree_constLen = 0;

	for ( bucket = 0; bucket < SCR_MT_MAX_BUCKET; bucket++ ) {
		MT_AddMemoryNode( 1 << bucket, bucket );
	}

	scrMemTree_allocInstances = 0;
	scrMemTree_allocBuckets = 0;
}

unsigned short MT_AllocIndex( int size, int type ) {
	int             wanted;
	int             bucket;
	int             blockIndex;

	(void)type;

	wanted = MT_GetSize( size );

	for ( bucket = wanted; bucket <= SCR_MT_MAX_BUCKET; bucket++ ) {
		blockIndex = scrMemTree_freeRoots[bucket];
		if ( blockIndex ) {
			MT_RemoveHeadMemoryNode( bucket );

			while ( bucket != wanted ) {
				bucket--;
				MT_AddMemoryNode( blockIndex + ( 1 << bucket ), bucket );
			}

			scrMemTree_allocInstances++;
			scrMemTree_allocBuckets += 1 << wanted;

			return (unsigned short)blockIndex;
		}
	}

	MT_Error( "MT_AllocIndex", size );
	return 0;
}

void MT_FreeIndex( unsigned short blockIndex, unsigned int size ) {
	int bucket;
	int bucketSize;

	bucket = MT_GetSize( (int)size );

	scrMemTree_allocInstances--;
	scrMemTree_allocBuckets -= 1 << bucket;

	for ( ;; ) {
		bucketSize = 1 << bucket;
		if ( bucket == SCR_MT_MAX_BUCKET || !MT_RemoveMemoryNode( blockIndex ^ bucketSize, bucket ) ) {
			MT_AddMemoryNode( blockIndex, bucket );
			return;
		}
		blockIndex = (unsigned short)( blockIndex & ~bucketSize );
		bucket++;
	}
}

void *MT_Alloc( int size, int type ) {
	return &scrMemTree_blocks[MT_AllocIndex( size, type )];
}

void MT_Free( void *p, unsigned int size ) {
	MT_FreeIndex( (unsigned short)( (scrMemBlock_t *)p - scrMemTree_blocks ), size );
}

qboolean MT_Realloc( int oldSize, int newSize ) {
	return MT_GetSize( oldSize ) == MT_GetSize( newSize ) ? qtrue : qfalse;
}

#ifdef __cplusplus
}
#endif
