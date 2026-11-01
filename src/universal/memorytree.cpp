#ifdef __cplusplus
extern "C" {
#endif

#include "../qcommon/qcommon.h"
extern const unsigned char _dist_code[512];
extern const unsigned char _length_code[256];
extern int z_errmsg;
extern unsigned char fxMemBlocks[0x200000];   /* EffectsCore/FxMemMgr.cpp, the FX arena */
extern unsigned int theFxScheduler[5409];   /* EffectsCore/fx_rdata.c */
extern unsigned char theFxHelper[132];   /* EffectsCore/fx_rdata.c */

__declspec( dllimport ) int __stdcall MessageBoxA( void *hWnd, const char *text, const char *caption, unsigned type );

extern void MakeNormalVectors( const float *forward, float *right, float *up );
extern int SEH_GetLocalizedString_m( const char *key );
extern int SL_FindLowercaseString( const char *text );
extern void Sys_OutOfMemoryPrep( void );
extern int DObjFindPartIndex( int dobj, unsigned short nameHandle );
struct fxPool_s;
struct fxPoolBlock_s;
struct CFxScheduler { int RegisterEffect( const char *file, bool isPath ); };
extern void __stdcall CFxScheduler__PlayEffect_id_simple_m( void *self, int effectId, float *origin );
extern void __stdcall CFxScheduler__PlayEffect_name_bolt_m( void *self, char *name, float *origin, int *axis, int *bolt );
extern void __stdcall CFxScheduler__PlayEffect_id_axis(void *self, int id, float *origin, void *axis, void *bolt);
extern void __stdcall CFxScheduler__PlayEffect_name_simple_m( void *self, char *name, float *origin );
extern void __stdcall CFxScheduler__PlayEffect_name_m( void *self, char *name, float *origin, int *direction );
extern int CFxScheduler__AddScheduledEffects( void *self );
extern int SFxHelper__AdjustTime( void *self, int realTime );
extern void __stdcall SFxHelper__AdjustCamera( void *self, int view, float zfar );
extern int FX_Free( int freeAll );
extern int FX_Init();
extern int _tr_init( struct internal_state *s );
extern int _tr_stored_block( struct internal_state *s, int eof, char *buf, int stored_len );
extern int _tr_align( struct internal_state *s );
extern void __cdecl _tr_flush_block(struct internal_state *s, char *buf, unsigned int stored_len, int eof);
extern int zcalloc();
extern int zcfree();

/* GenericParser2 classes (defined below as textPool_t, gpObject_t, gpValue_t, gpGroup_t, genericParser2_t) */
struct textPool_s;
struct gpObject_s;
struct gpValue_s;
struct gpGroup_s;
struct genericParser2_s;
char *__cdecl GP2_GetToken( char allowLineBreaks, char readUntilNewline, char **text );
struct textPool_s *__cdecl CTextPool__CTextPool( size_t initSize, struct textPool_s *this_ );
#ifndef __cplusplus
char *__stdcall CTextPool__AllocText( struct textPool_s *this_, const char *text, int addNULL, struct textPool_s **poolPtr );
#endif
void *__cdecl CTextPool__operator_new( size_t size );
struct textPool_s *__cdecl CTextPool__GetNext( struct textPool_s *this_ );
struct textPool_s *__cdecl CTextPool__SetNext( struct textPool_s *this_, struct textPool_s *which );
char __stdcall CGPObject__WriteText( const char *text, struct textPool_s **textPool, struct gpObject_s *this_ );
__declspec(noinline) void __cdecl CGPValue__AddValue( struct textPool_s **textPool, const char *newValue, struct gpValue_s *this_ );
char __stdcall CGPValue__Parse( struct textPool_s **textPool, struct gpValue_s *this_, char **dataPtr );
char __stdcall CGPValue__Write( struct gpValue_s *this_, struct textPool_s **textPool, int depth );
void __fastcall CGPGroup__Clean( struct gpGroup_s *this_ );
typedef struct { void *value; } GpPointerArgument;
struct gpGroup_s *__fastcall CGPGroup__Duplicate(struct gpGroup_s *receiver, GpPointerArgument poolReference, GpPointerArgument parentReference);
struct gpValue_s *__fastcall CGPValue__Duplicate( struct gpValue_s *receiver, GpPointerArgument poolReference );
#ifdef __cplusplus
#define GP_NOTHROW throw()
#else
#define GP_NOTHROW
#endif
void __stdcall CGP_InsertInOrder( struct gpGroup_s *this_, struct gpObject_s *object, struct gpObject_s **unsortedList,
                                  struct gpObject_s **sortedList, struct gpObject_s **lastObject ) GP_NOTHROW;
struct gpValue_s *__stdcall CGPGroup__AddPair( const char *value, struct textPool_s **textPool, struct gpGroup_s *this_, const char *name );
struct gpGroup_s *__stdcall CGPGroup__AddGroup( const char *name, struct textPool_s **textPool, struct gpGroup_s *this_ );
char __fastcall CGPGroup__Parse(struct gpGroup_s *receiver, GpPointerArgument dataReference, GpPointerArgument poolReference);
void __cdecl CGenericParser2__CleanTextPool( struct genericParser2_s *this_ );

int __cdecl adler32( unsigned int adler, unsigned char *buf, unsigned int len );
int __cdecl crc32( int crc, const unsigned char *buf, unsigned int len );
unsigned int __cdecl compress2( int sourceLen, int dest, int destLen, int *source, unsigned int level );
int __cdecl deflateInit2_( struct z_stream_s *strm, int level, int method, int windowBits, int memLevel,
                           int strategy, const char *version, int stream_size );
int __cdecl deflateReset( struct z_stream_s *strm );

typedef unsigned char   Byte;
typedef unsigned int    uInt;
typedef unsigned long   uLong;
typedef unsigned char   uch;
typedef unsigned short  ush;
typedef unsigned long   ulg;
typedef ush             Pos;
typedef unsigned        IPos;

typedef struct z_stream_s {
	Byte   *next_in;
	uInt    avail_in;
	uLong   total_in;
	Byte   *next_out;
	uInt    avail_out;
	uLong   total_out;
	char   *msg;
	struct internal_state *state;
	void *( __cdecl *zalloc )( void *opaque, uInt items, uInt size );
	void  ( __cdecl *zfree )( void *opaque, void *address );
	void   *opaque;
	int     data_type;
	uLong   adler;
	uLong   reserved;
} z_stream;
typedef z_stream *z_streamp;
typedef void *( __cdecl *alloc_func )( void *opaque, uInt items, uInt size );
typedef void  ( __cdecl *free_func )( void *opaque, void *address );

typedef struct ct_data_s {
	union { ush freq; ush code; } fc;
	union { ush dad;  ush len;  } dl;
} ct_data;

typedef struct tree_desc_s {
	ct_data *dyn_tree;
	int      max_code;
	void    *stat_desc;
} tree_desc;

#define Z_PARTIAL_FLUSH 1
#define Z_FULL_FLUSH    3
#define Z_FINISH        4
#define Z_OK            0
#define Z_STREAM_END    1
#define Z_NEED_DICT     2
#define Z_STREAM_ERROR  (-2)
#define Z_DATA_ERROR    (-3)
#define Z_MEM_ERROR     (-4)
#define Z_BUF_ERROR     (-5)
#define Z_FILTERED      1
#define Z_HUFFMAN_ONLY  2
#define Z_DEFLATED      8
#define Z_DEFAULT_COMPRESSION (-1)
#define Z_NO_FLUSH      0

#define LENGTH_CODES 29
#define LITERALS     256
#define L_CODES      ( LITERALS + 1 + LENGTH_CODES )
#define D_CODES      30
#define BL_CODES     19
#define HEAP_SIZE    ( 2 * L_CODES + 1 )
#define MAX_BITS     15
#define INIT_STATE   42
#define BUSY_STATE   113
#define FINISH_STATE 666
#define MIN_MATCH    3
#define MAX_MATCH    258
#define MIN_LOOKAHEAD ( MAX_MATCH + MIN_MATCH + 1 )
#define MAX_DIST( s ) ( ( s )->w_size - MIN_LOOKAHEAD )
#define NIL          0
#define TOO_FAR      4096
#define PRESET_DICT  0x20

typedef struct internal_state {
	z_streamp strm;
	int       status;
	Byte     *pending_buf;
	ulg       pending_buf_size;
	Byte     *pending_out;
	int       pending;
	int       noheader;
	Byte      data_type;
	Byte      method;
	int       last_flush;
	uInt      w_size;
	uInt      w_bits;
	uInt      w_mask;
	Byte     *window;
	ulg       window_size;
	Pos      *prev;
	Pos      *head;
	uInt      ins_h;
	uInt      hash_size;
	uInt      hash_bits;
	uInt      hash_mask;
	uInt      hash_shift;
	long      block_start;
	uInt      match_length;
	IPos      prev_match;
	int       match_available;
	uInt      strstart;
	uInt      match_start;
	uInt      lookahead;
	uInt      prev_length;
	uInt      max_chain_length;
	uInt      max_lazy_match;
	int       level;
	int       strategy;
	uInt      good_match;
	int       nice_match;
	ct_data   dyn_ltree[HEAP_SIZE];
	ct_data   dyn_dtree[2 * D_CODES + 1];
	ct_data   bl_tree[2 * BL_CODES + 1];
	tree_desc l_desc;
	tree_desc d_desc;
	tree_desc bl_desc;
	ush       bl_count[MAX_BITS + 1];
	int       heap[2 * L_CODES + 1];
	int       heap_len;
	int       heap_max;
	uch       depth[2 * L_CODES + 1];
	uch      *l_buf;
	uInt      lit_bufsize;
	uInt      last_lit;
	ush      *d_buf;
	ulg       opt_len;
	ulg       static_len;
	uInt      matches;
	int       last_eob_len;
	ush       bi_buf;
	int       bi_valid;
} deflate_state;
typedef char deflate_state_size_check[ sizeof( deflate_state ) == 5816 ? 1 : -1 ];

typedef enum { need_more, block_done, finish_started, finish_done } block_state;

int __cdecl deflateParams( z_streamp strm, int level, int strategy );
void __cdecl putShortMSB( deflate_state *s, uInt b );
void __cdecl flush_pending( z_streamp strm );
int __cdecl deflate( z_streamp strm, int flush );
int __cdecl deflateEnd( z_streamp strm );
unsigned int __cdecl deflate_read_buf( z_streamp strm, Byte *buf, unsigned int size );
void __cdecl lm_init( deflate_state *s );
uInt __cdecl longest_match( deflate_state *s, IPos cur_match );
void __cdecl deflate_fill_window( deflate_state *s );
int __cdecl deflate_stored( deflate_state *s, int flush );
int __cdecl deflate_fast( deflate_state *s, int flush );
int __cdecl deflate_slow( deflate_state *s, int flush );

typedef struct {
	unsigned short good_length;
	unsigned short max_lazy;
	unsigned short nice_length;
	unsigned short max_chain;
	int ( __cdecl *func )( deflate_state *s, int flush );
} deflate_config_t;

extern const char deflate_copyright[] = " deflate 1.1.4 Copyright 1995-2002 Jean-loup Gailly ";

static const deflate_config_t deflate_configuration_table[10] = {
	{  0,   0,   0,    0, deflate_stored },  /* store only */
	{  4,   4,   8,    4, deflate_fast   },  /* maximum speed, no lazy matches */
	{  4,   5,  16,    8, deflate_fast   },
	{  4,   6,  32,   32, deflate_fast   },
	{  4,   4,  16,   16, deflate_slow   },  /* lazy matches */
	{  8,  16,  32,   32, deflate_slow   },
	{  8,  16, 128,  128, deflate_slow   },
	{  8,  32, 128,  256, deflate_slow   },
	{ 32, 128, 258, 1024, deflate_slow   },
	{ 32, 258, 258, 4096, deflate_slow   }   /* maximum compression */
};

const unsigned long crc_table[256] = {
	0x00000000UL, 0x77073096UL, 0xee0e612cUL, 0x990951baUL,
	0x076dc419UL, 0x706af48fUL, 0xe963a535UL, 0x9e6495a3UL,
	0x0edb8832UL, 0x79dcb8a4UL, 0xe0d5e91eUL, 0x97d2d988UL,
	0x09b64c2bUL, 0x7eb17cbdUL, 0xe7b82d07UL, 0x90bf1d91UL,
	0x1db71064UL, 0x6ab020f2UL, 0xf3b97148UL, 0x84be41deUL,
	0x1adad47dUL, 0x6ddde4ebUL, 0xf4d4b551UL, 0x83d385c7UL,
	0x136c9856UL, 0x646ba8c0UL, 0xfd62f97aUL, 0x8a65c9ecUL,
	0x14015c4fUL, 0x63066cd9UL, 0xfa0f3d63UL, 0x8d080df5UL,
	0x3b6e20c8UL, 0x4c69105eUL, 0xd56041e4UL, 0xa2677172UL,
	0x3c03e4d1UL, 0x4b04d447UL, 0xd20d85fdUL, 0xa50ab56bUL,
	0x35b5a8faUL, 0x42b2986cUL, 0xdbbbc9d6UL, 0xacbcf940UL,
	0x32d86ce3UL, 0x45df5c75UL, 0xdcd60dcfUL, 0xabd13d59UL,
	0x26d930acUL, 0x51de003aUL, 0xc8d75180UL, 0xbfd06116UL,
	0x21b4f4b5UL, 0x56b3c423UL, 0xcfba9599UL, 0xb8bda50fUL,
	0x2802b89eUL, 0x5f058808UL, 0xc60cd9b2UL, 0xb10be924UL,
	0x2f6f7c87UL, 0x58684c11UL, 0xc1611dabUL, 0xb6662d3dUL,
	0x76dc4190UL, 0x01db7106UL, 0x98d220bcUL, 0xefd5102aUL,
	0x71b18589UL, 0x06b6b51fUL, 0x9fbfe4a5UL, 0xe8b8d433UL,
	0x7807c9a2UL, 0x0f00f934UL, 0x9609a88eUL, 0xe10e9818UL,
	0x7f6a0dbbUL, 0x086d3d2dUL, 0x91646c97UL, 0xe6635c01UL,
	0x6b6b51f4UL, 0x1c6c6162UL, 0x856530d8UL, 0xf262004eUL,
	0x6c0695edUL, 0x1b01a57bUL, 0x8208f4c1UL, 0xf50fc457UL,
	0x65b0d9c6UL, 0x12b7e950UL, 0x8bbeb8eaUL, 0xfcb9887cUL,
	0x62dd1ddfUL, 0x15da2d49UL, 0x8cd37cf3UL, 0xfbd44c65UL,
	0x4db26158UL, 0x3ab551ceUL, 0xa3bc0074UL, 0xd4bb30e2UL,
	0x4adfa541UL, 0x3dd895d7UL, 0xa4d1c46dUL, 0xd3d6f4fbUL,
	0x4369e96aUL, 0x346ed9fcUL, 0xad678846UL, 0xda60b8d0UL,
	0x44042d73UL, 0x33031de5UL, 0xaa0a4c5fUL, 0xdd0d7cc9UL,
	0x5005713cUL, 0x270241aaUL, 0xbe0b1010UL, 0xc90c2086UL,
	0x5768b525UL, 0x206f85b3UL, 0xb966d409UL, 0xce61e49fUL,
	0x5edef90eUL, 0x29d9c998UL, 0xb0d09822UL, 0xc7d7a8b4UL,
	0x59b33d17UL, 0x2eb40d81UL, 0xb7bd5c3bUL, 0xc0ba6cadUL,
	0xedb88320UL, 0x9abfb3b6UL, 0x03b6e20cUL, 0x74b1d29aUL,
	0xead54739UL, 0x9dd277afUL, 0x04db2615UL, 0x73dc1683UL,
	0xe3630b12UL, 0x94643b84UL, 0x0d6d6a3eUL, 0x7a6a5aa8UL,
	0xe40ecf0bUL, 0x9309ff9dUL, 0x0a00ae27UL, 0x7d079eb1UL,
	0xf00f9344UL, 0x8708a3d2UL, 0x1e01f268UL, 0x6906c2feUL,
	0xf762575dUL, 0x806567cbUL, 0x196c3671UL, 0x6e6b06e7UL,
	0xfed41b76UL, 0x89d32be0UL, 0x10da7a5aUL, 0x67dd4accUL,
	0xf9b9df6fUL, 0x8ebeeff9UL, 0x17b7be43UL, 0x60b08ed5UL,
	0xd6d6a3e8UL, 0xa1d1937eUL, 0x38d8c2c4UL, 0x4fdff252UL,
	0xd1bb67f1UL, 0xa6bc5767UL, 0x3fb506ddUL, 0x48b2364bUL,
	0xd80d2bdaUL, 0xaf0a1b4cUL, 0x36034af6UL, 0x41047a60UL,
	0xdf60efc3UL, 0xa867df55UL, 0x316e8eefUL, 0x4669be79UL,
	0xcb61b38cUL, 0xbc66831aUL, 0x256fd2a0UL, 0x5268e236UL,
	0xcc0c7795UL, 0xbb0b4703UL, 0x220216b9UL, 0x5505262fUL,
	0xc5ba3bbeUL, 0xb2bd0b28UL, 0x2bb45a92UL, 0x5cb36a04UL,
	0xc2d7ffa7UL, 0xb5d0cf31UL, 0x2cd99e8bUL, 0x5bdeae1dUL,
	0x9b64c2b0UL, 0xec63f226UL, 0x756aa39cUL, 0x026d930aUL,
	0x9c0906a9UL, 0xeb0e363fUL, 0x72076785UL, 0x05005713UL,
	0x95bf4a82UL, 0xe2b87a14UL, 0x7bb12baeUL, 0x0cb61b38UL,
	0x92d28e9bUL, 0xe5d5be0dUL, 0x7cdcefb7UL, 0x0bdbdf21UL,
	0x86d3d2d4UL, 0xf1d4e242UL, 0x68ddb3f8UL, 0x1fda836eUL,
	0x81be16cdUL, 0xf6b9265bUL, 0x6fb077e1UL, 0x18b74777UL,
	0x88085ae6UL, 0xff0f6a70UL, 0x66063bcaUL, 0x11010b5cUL,
	0x8f659effUL, 0xf862ae69UL, 0x616bffd3UL, 0x166ccf45UL,
	0xa00ae278UL, 0xd70dd2eeUL, 0x4e048354UL, 0x3903b3c2UL,
	0xa7672661UL, 0xd06016f7UL, 0x4969474dUL, 0x3e6e77dbUL,
	0xaed16a4aUL, 0xd9d65adcUL, 0x40df0b66UL, 0x37d83bf0UL,
	0xa9bcae53UL, 0xdebb9ec5UL, 0x47b2cf7fUL, 0x30b5ffe9UL,
	0xbdbdf21cUL, 0xcabac28aUL, 0x53b39330UL, 0x24b4a3a6UL,
	0xbad03605UL, 0xcdd70693UL, 0x54de5729UL, 0x23d967bfUL,
	0xb3667a2eUL, 0xc4614ab8UL, 0x5d681b02UL, 0x2a6f2b94UL,
	0xb40bbe37UL, 0xc30c8ea1UL, 0x5a05df1bUL, 0x2d02ef8dUL
};

#define ERR_MSG( err ) ( ( (char **)&z_errmsg )[Z_NEED_DICT - ( err )] )
#define ERR_RETURN( strm, err ) return ( ( strm )->msg = ERR_MSG( err ), ( err ) )
#define ZALLOC( strm, items, size ) ( *( ( strm )->zalloc ) )( ( strm )->opaque, ( items ), ( size ) )
#define ZFREE( strm, addr ) ( *( ( strm )->zfree ) )( ( strm )->opaque, (void *)( addr ) )
#define TRY_FREE( s, p ) { if ( p ) ZFREE( s, p ); }
#define UPDATE_HASH( s, h, c ) ( h = ( ( ( h ) << s->hash_shift ) ^ ( c ) ) & s->hash_mask )
#define INSERT_STRING( s, str, match_head ) \
	( UPDATE_HASH( s, s->ins_h, s->window[( str ) + ( MIN_MATCH - 1 )] ), \
	  s->prev[( str ) & s->w_mask] = match_head = s->head[s->ins_h], \
	  s->head[s->ins_h] = (Pos)( str ) )
#define CLEAR_HASH( s ) \
	s->head[s->hash_size - 1] = NIL; \
	memset( (Byte *)s->head, 0, (unsigned)( s->hash_size - 1 ) * sizeof( *s->head ) );
#define d_code( dist ) \
	( ( dist ) < 256 ? (int)_dist_code[dist] : (int)_dist_code[256 + ( ( dist ) >> 7 )] )
#define _tr_tally_lit( s, c, flush ) \
	{ uch cc = ( c ); \
	  s->d_buf[s->last_lit] = 0; \
	  s->l_buf[s->last_lit++] = cc; \
	  s->dyn_ltree[cc].fc.freq++; \
	  flush = ( s->last_lit == s->lit_bufsize - 1 ); \
	}
#define _tr_tally_dist( s, distance, length, flush ) \
	{ uch len = ( length ); \
	  ush dist = ( distance ); \
	  s->d_buf[s->last_lit] = dist; \
	  s->l_buf[s->last_lit++] = len; \
	  dist--; \
	  s->dyn_ltree[_length_code[len] + LITERALS + 1].fc.freq++; \
	  s->dyn_dtree[d_code( dist )].fc.freq++; \
	  flush = ( s->last_lit == s->lit_bufsize - 1 ); \
	}
#define FLUSH_BLOCK_ONLY( s, eof ) { \
	_tr_flush_block( s, ( s->block_start >= 0L ? \
	                 (char *)&s->window[(unsigned)s->block_start] : \
	                 (char *)NULL ), \
	                 (ulg)( (long)s->strstart - s->block_start ), \
	                 ( eof ) ); \
	s->block_start = s->strstart; \
	flush_pending( s->strm ); \
}
#define FLUSH_BLOCK( s, eof ) { \
	FLUSH_BLOCK_ONLY( s, eof ); \
	if ( s->strm->avail_out == 0 ) return ( eof ) ? finish_started : need_more; \
}

#define MT_ASSERT_OFF(type, field, off) \

/* FX primitive pool.  Objects are carved from 32 KiB, 32 KiB-aligned slabs;
 * the per-slab bookkeeping lives in the last 16 bytes of each slab.  A slab's
 * free list is intrusive: each free object's first dword points at the next. */
#define FXPOOL_SLAB_SIZE  0x8000

typedef struct fxPoolBlock_s {
	byte                  storage[FXPOOL_SLAB_SIZE - 16];
	int                   freeCount;
	void                 *freeList;
	struct fxPoolBlock_s *next;
	struct fxPoolBlock_s *prev;
} fxPoolBlock_t;
MT_ASSERT_OFF( fxPoolBlock_t, freeCount, 32752 );
MT_ASSERT_OFF( fxPoolBlock_t, freeList,  32756 );
MT_ASSERT_OFF( fxPoolBlock_t, next,      32760 );
MT_ASSERT_OFF( fxPoolBlock_t, prev,      32764 );

typedef struct fxPool_s {
	int            blockCapacity;
	fxPoolBlock_t *currentBlock;
} fxPool_t;
MT_ASSERT_OFF( fxPool_t, blockCapacity, 0 );
MT_ASSERT_OFF( fxPool_t, currentBlock,  4 );

int __cdecl adler32(unsigned int adler, unsigned char *buf, unsigned int len)
{
 unsigned int s1=adler&0xffffu,s2=adler>>16;int count;if(!buf)return 1;
while(len>0){count=(len<5552u)?(int)len:5552; len-=count; while(count>=16){s1 += buf[0]; s2 += s1;
s1 += buf[1]; s2 += s1;
s1 += buf[2]; s2 += s1;
s1 += buf[3]; s2 += s1;
s1 += buf[4]; s2 += s1;
s1 += buf[5]; s2 += s1;
s1 += buf[6]; s2 += s1;
s1 += buf[7]; s2 += s1;
s1 += buf[8]; s2 += s1;
s1 += buf[9]; s2 += s1;
s1 += buf[10]; s2 += s1;
s1 += buf[11]; s2 += s1;
s1 += buf[12]; s2 += s1;
s1 += buf[13]; s2 += s1;
s1 += buf[14]; s2 += s1;
s1 += buf[15]; s2 += s1;
 buf += 16; count-=16;} if(count!=0)do{s1+=*buf++;s2+=s1;}while(--count);s1%=65521u;s2%=65521u;}
return s1|(s2<<16);
}

unsigned int __cdecl compress2(int source, int dest, int sourceLen, int *destLen, unsigned int level)
{
  z_stream     stream;
  unsigned int result;
  int          ret;

  stream.next_in   = (Byte *)source;
  stream.avail_in  = (uInt)sourceLen;
  stream.next_out  = (Byte *)dest;
  stream.avail_out = (uInt)*destLen;
  stream.zalloc = NULL; stream.zfree = NULL; stream.opaque = NULL;

  result = deflateInit2_( &stream, level, Z_DEFLATED, 15, 8, 0, "1.1.4", sizeof( z_stream ) );   /* deflateInit(&stream, level) */
  if ( result ) return result;
  ret = deflate( &stream, Z_FINISH );
  if ( ret != Z_STREAM_END ) { deflateEnd( &stream ); return ret == Z_OK ? Z_BUF_ERROR : ret; }
  *destLen = stream.total_out;
  return deflateEnd( &stream );
}

unsigned int __cdecl compress(int *destLen, int dest, int sourceLen, int source)
{
  return compress2(source, dest, sourceLen, destLen, 0xFFFFFFFF);
}

int *get_crc_table()
{
  return (int *)crc_table;
}

#define CRC_DO1(buf) c = crc_table[((int)c ^ (*buf++)) & 0xff] ^ (c >> 8);
#define CRC_DO2(buf) CRC_DO1(buf); CRC_DO1(buf);
#define CRC_DO4(buf) CRC_DO2(buf); CRC_DO2(buf);
#define CRC_DO8(buf) CRC_DO4(buf); CRC_DO4(buf);
int __cdecl crc32(int crc, const unsigned char *buf, unsigned int len)
{
    unsigned int c;

    if (buf == NULL) return 0;
    c = (unsigned int)crc ^ 0xffffffffUL;
    while (len >= 8)
    {
      CRC_DO8(buf);
      len -= 8;
    }
    if (len) do {
      CRC_DO1(buf);
    } while (--len);
    return (int)(c ^ 0xffffffffUL);
}

int __cdecl deflateInit_(int stream_size, z_streamp strm, unsigned int level, const char *version)
{
  return deflateInit2_(strm, level, Z_DEFLATED, 15, 8, 0, version, stream_size);
}

static const char *my_version = "1.1.4";

int __cdecl deflateInit2_(
        z_streamp strm,
        int level,
        int method,
        int windowBits,
        int memLevel,
        int strategy,
        const char *version,
        int stream_size)
{
  deflate_state *s;
  int            noheader = 0;
  ush           *overlay;

  if ( version == NULL || version[0] != my_version[0] || stream_size != sizeof( z_stream ) )
    return -6;                     /* Z_VERSION_ERROR */
  if ( strm == NULL )
    return Z_STREAM_ERROR;

  strm->msg = NULL;
  if ( !strm->zalloc )
  {
    strm->zalloc = (alloc_func)zcalloc;
    strm->opaque = NULL;
  }
  if ( !strm->zfree )
    strm->zfree = (free_func)zcfree;

  if ( level == Z_DEFAULT_COMPRESSION )
    level = 6;

  if ( windowBits < 0 )            /* undocumented feature: suppress zlib header */
  {
    noheader = 1;
    windowBits = -windowBits;
  }
  if ( memLevel < 1 || memLevel > 9 || method != Z_DEFLATED ||
       windowBits < 9 || windowBits > 15 || level < 0 || level > 9 ||
       strategy < 0 || strategy > Z_HUFFMAN_ONLY )
    return Z_STREAM_ERROR;

  s = (deflate_state *)ZALLOC( strm, 1, sizeof( deflate_state ) );
  if ( s == NULL )
    return Z_MEM_ERROR;
  strm->state = s;
  s->strm = strm;

  s->noheader = noheader;
  s->w_bits = windowBits;
  s->w_size = 1 << s->w_bits;
  s->w_mask = s->w_size - 1;

  s->hash_bits = memLevel + 7;
  s->hash_size = 1 << s->hash_bits;
  s->hash_mask = s->hash_size - 1;
  s->hash_shift = ( s->hash_bits + MIN_MATCH - 1 ) / MIN_MATCH;

  s->window = (Byte *)ZALLOC( strm, s->w_size, 2 * sizeof( Byte ) );
  s->prev   = (Pos *)ZALLOC( strm, s->w_size, sizeof( Pos ) );
  s->head   = (Pos *)ZALLOC( strm, s->hash_size, sizeof( Pos ) );

  s->lit_bufsize = 1 << ( memLevel + 6 );   /* 16K elements by default */

  overlay = (ush *)ZALLOC( strm, s->lit_bufsize, sizeof( ush ) + 2 );
  s->pending_buf = (uch *)overlay;
  s->pending_buf_size = (ulg)s->lit_bufsize * ( sizeof( ush ) + 2L );

  if ( s->window == NULL || s->prev == NULL || s->head == NULL || s->pending_buf == NULL )
  {
    strm->msg = ERR_MSG( Z_MEM_ERROR );
    deflateEnd( strm );
    return Z_MEM_ERROR;
  }
  s->d_buf = overlay + s->lit_bufsize / sizeof( ush );
  s->l_buf = s->pending_buf + ( 1 + sizeof( ush ) ) * s->lit_bufsize;

  s->level = level;
  s->strategy = strategy;
  s->method = (Byte)method;

  return deflateReset( strm );
}

int __cdecl deflateSetDictionary( z_streamp strm, const Byte *dictionary, uInt dictLength )
{
	deflate_state *s;
	uInt length = dictLength;
	uInt n;
	IPos hash_head = 0;

	if ( strm == NULL || strm->state == NULL || dictionary == NULL ||
		 strm->state->status != INIT_STATE ) return Z_STREAM_ERROR;

	s = strm->state;
	strm->adler = adler32( strm->adler, (unsigned char *)dictionary, dictLength );

	if ( length < MIN_MATCH ) return Z_OK;
	if ( length > MAX_DIST( s ) ) {
		length = MAX_DIST( s );
		dictionary += dictLength - length; /* use the tail of the dictionary */
	}
	memcpy( s->window, dictionary, length );
	s->strstart = length;
	s->block_start = (long)length;

	/* Insert all strings in the hash table (except for the last two bytes).
	 * s->lookahead stays null, so s->ins_h will be recomputed at the next
	 * call of fill_window.
	 */
	s->ins_h = s->window[0];
	UPDATE_HASH( s, s->ins_h, s->window[1] );
	for ( n = 0; n <= length - MIN_MATCH; n++ ) {
		INSERT_STRING( s, n, hash_head );
	}
	if ( hash_head ) hash_head = 0;  /* to make compiler happy */
	return Z_OK;
}

int __cdecl deflateReset(z_streamp strm)
{
  deflate_state *s;

  if ( strm == NULL || strm->state == NULL || !strm->zalloc || !strm->zfree )
    return Z_STREAM_ERROR;

  strm->total_in = strm->total_out = 0;
  strm->msg = NULL;
  strm->data_type = 2;             /* Z_UNKNOWN */

  s = strm->state;
  s->pending = 0;
  s->pending_out = s->pending_buf;

  if ( s->noheader < 0 )
    s->noheader = 0;               /* was set to -1 by deflate(..., Z_FINISH) */
  s->status = s->noheader ? BUSY_STATE : INIT_STATE;
  strm->adler = 1;
  s->last_flush = Z_NO_FLUSH;

  _tr_init( s );
  lm_init( s );
  return Z_OK;
}

int __cdecl deflateParams( z_streamp strm, int level, int strategy )
{
	deflate_state *s;
	int ( __cdecl *func )( deflate_state *s, int flush );
	int err = Z_OK;

	if ( strm == NULL || strm->state == NULL ) return Z_STREAM_ERROR;
	s = strm->state;

	if ( level == Z_DEFAULT_COMPRESSION ) {
		level = 6;
	}
	if ( level < 0 || level > 9 || strategy < 0 || strategy > Z_HUFFMAN_ONLY ) {
		return Z_STREAM_ERROR;
	}
	func = deflate_configuration_table[s->level].func;

	if ( func != deflate_configuration_table[level].func && strm->total_in != 0 ) {
		/* Flush the last buffer: */
		err = deflate( strm, Z_PARTIAL_FLUSH );
	}
	if ( s->level != level ) {
		s->level = level;
		s->max_lazy_match   = deflate_configuration_table[level].max_lazy;
		s->good_match       = deflate_configuration_table[level].good_length;
		s->nice_match       = deflate_configuration_table[level].nice_length;
		s->max_chain_length = deflate_configuration_table[level].max_chain;
	}
	s->strategy = strategy;
	return err;
}

/* zlib 1.1.4 deflate.c: put_byte( s, c ) is s->pending_buf[s->pending++] = c */
void __cdecl putShortMSB( deflate_state *s, uInt b )
{
	s->pending_buf[s->pending++] = (Byte)( b >> 8 );
	s->pending_buf[s->pending++] = (Byte)( b & 0xff );
}

/* zlib 1.1.4 deflate.c */
void __cdecl flush_pending( z_streamp strm )
{
	unsigned len = strm->state->pending;

	if ( len > strm->avail_out ) len = strm->avail_out;
	if ( len == 0 ) return;

	memcpy( strm->next_out, strm->state->pending_out, len );
	strm->next_out  += len;
	strm->state->pending_out  += len;
	strm->total_out += len;
	strm->avail_out  -= len;
	strm->state->pending -= len;
	if ( strm->state->pending == 0 ) {
		strm->state->pending_out = strm->state->pending_buf;
	}
}

/* zlib 1.1.4 deflate.c */
int __cdecl deflate( z_streamp strm, int flush )
{
	int old_flush; /* value of flush param for previous deflate call */
	deflate_state *s;

	if ( strm == NULL || strm->state == NULL ||
		flush > Z_FINISH || flush < 0 ) {
		return Z_STREAM_ERROR;
	}
	s = strm->state;

	if ( strm->next_out == NULL ||
		( strm->next_in == NULL && strm->avail_in != 0 ) ||
		( s->status == FINISH_STATE && flush != Z_FINISH ) ) {
		ERR_RETURN( strm, Z_STREAM_ERROR );
	}
	if ( strm->avail_out == 0 ) ERR_RETURN( strm, Z_BUF_ERROR );

	s->strm = strm; /* just in case */
	old_flush = s->last_flush;
	s->last_flush = flush;

	/* Write the zlib header */
	if ( s->status == INIT_STATE ) {

		uInt header = ( Z_DEFLATED + ( ( s->w_bits - 8 ) << 4 ) ) << 8;
		uInt level_flags = ( s->level - 1 ) >> 1;

		if ( level_flags > 3 ) level_flags = 3;
		header |= ( level_flags << 6 );
		if ( s->strstart != 0 ) header |= PRESET_DICT;
		header += 31 - ( header % 31 );

		s->status = BUSY_STATE;
		putShortMSB( s, header );

		/* Save the adler32 of the preset dictionary: */
		if ( s->strstart != 0 ) {
			putShortMSB( s, (uInt)( strm->adler >> 16 ) );
			putShortMSB( s, (uInt)( strm->adler & 0xffff ) );
		}
		strm->adler = 1L;
	}

	/* Flush as much pending output as possible */
	if ( s->pending != 0 ) {
		flush_pending( strm );
		if ( strm->avail_out == 0 ) {
			/* Since avail_out is 0, deflate will be called again with
			 * more output space, but possibly with both pending and
			 * avail_in equal to zero. There won't be anything to do,
			 * but this is not an error situation so make sure we
			 * return OK instead of BUF_ERROR at next call of deflate: */
			s->last_flush = -1;
			return Z_OK;
		}

	/* Make sure there is something to do and avoid duplicate consecutive
	 * flushes. For repeated and useless calls with Z_FINISH, we keep
	 * returning Z_STREAM_END instead of Z_BUFF_ERROR. */
	} else if ( strm->avail_in == 0 && flush <= old_flush &&
		flush != Z_FINISH ) {
		ERR_RETURN( strm, Z_BUF_ERROR );
	}

	/* User must not provide more input after the first FINISH: */
	if ( s->status == FINISH_STATE && strm->avail_in != 0 ) {
		ERR_RETURN( strm, Z_BUF_ERROR );
	}

	/* Start a new block or continue the current one. */
	if ( strm->avail_in != 0 || s->lookahead != 0 ||
		( flush != Z_NO_FLUSH && s->status != FINISH_STATE ) ) {
		int bstate;

		bstate = ( *( deflate_configuration_table[s->level].func ) )( s, flush );

		if ( bstate == finish_started || bstate == finish_done ) {
			s->status = FINISH_STATE;
		}
		if ( bstate == need_more || bstate == finish_started ) {
			if ( strm->avail_out == 0 ) {
				s->last_flush = -1; /* avoid BUF_ERROR next call, see above */
			}
			return Z_OK;
		}
		if ( bstate == block_done ) {
			if ( flush == Z_PARTIAL_FLUSH ) {
				_tr_align( s );
			} else { /* FULL_FLUSH or SYNC_FLUSH */
				_tr_stored_block( s, 0, (char *)0, 0 );
				/* For a full flush, this empty block will be recognized
				 * as a special marker by inflate_sync(). */
				if ( flush == Z_FULL_FLUSH ) {
					CLEAR_HASH( s );             /* forget history */
				}
			}
			flush_pending( strm );
			if ( strm->avail_out == 0 ) {
				s->last_flush = -1; /* avoid BUF_ERROR at next call, see above */
				return Z_OK;
			}
		}
	}

	if ( flush != Z_FINISH ) return Z_OK;
	if ( s->noheader ) return Z_STREAM_END;

	/* Write the zlib trailer (adler32) */
	putShortMSB( s, (uInt)( strm->adler >> 16 ) );
	putShortMSB( s, (uInt)( strm->adler & 0xffff ) );
	flush_pending( strm );
	/* If avail_out is zero, the application will call deflate again
	 * to flush the rest. */
	s->noheader = -1; /* write the trailer only once! */
	return s->pending != 0 ? Z_OK : Z_STREAM_END;
}

/* zlib 1.1.4 deflate.c */
int __cdecl deflateEnd( z_streamp strm )
{
	int status;

	if ( strm == NULL || strm->state == NULL ) return Z_STREAM_ERROR;

	status = strm->state->status;
	if ( status != INIT_STATE && status != BUSY_STATE &&
		status != FINISH_STATE ) {
		return Z_STREAM_ERROR;
	}

	/* Deallocate in reverse order of allocations: */
	TRY_FREE( strm, strm->state->pending_buf );
	TRY_FREE( strm, strm->state->head );
	TRY_FREE( strm, strm->state->prev );
	TRY_FREE( strm, strm->state->window );

	ZFREE( strm, strm->state );
	strm->state = NULL;

	return status == BUSY_STATE ? Z_DATA_ERROR : Z_OK;
}

/* zlib 1.1.4 deflate.c */
int __cdecl deflateCopy( z_streamp dest, z_streamp source )
{
	deflate_state *ds;
	deflate_state *ss;
	ush *overlay;

	if ( source == NULL || dest == NULL || source->state == NULL ) {
		return Z_STREAM_ERROR;
	}

	ss = source->state;

	*dest = *source;

	ds = (deflate_state *)ZALLOC( dest, 1, sizeof( deflate_state ) );
	if ( ds == NULL ) return Z_MEM_ERROR;
	dest->state = (struct internal_state *)ds;
	*ds = *ss;
	ds->strm = dest;

	ds->window = (Byte *)ZALLOC( dest, ds->w_size, 2 * sizeof( Byte ) );
	ds->prev   = (Pos *)ZALLOC( dest, ds->w_size, sizeof( Pos ) );
	ds->head   = (Pos *)ZALLOC( dest, ds->hash_size, sizeof( Pos ) );
	overlay = (ush *)ZALLOC( dest, ds->lit_bufsize, sizeof( ush ) + 2 );
	ds->pending_buf = (uch *)overlay;

	if ( ds->window == NULL || ds->prev == NULL || ds->head == NULL ||
		ds->pending_buf == NULL ) {
		deflateEnd( dest );
		return Z_MEM_ERROR;
	}
	/* following zmemcpy do not work for 16-bit MSDOS */
	memcpy( ds->window, ss->window, ds->w_size * 2 * sizeof( Byte ) );
	memcpy( ds->prev, ss->prev, ds->w_size * sizeof( Pos ) );
	memcpy( ds->head, ss->head, ds->hash_size * sizeof( Pos ) );
	memcpy( ds->pending_buf, ss->pending_buf, (uInt)ds->pending_buf_size );

	ds->pending_out = ds->pending_buf + ( ss->pending_out - ss->pending_buf );
	ds->d_buf = overlay + ds->lit_bufsize / sizeof( ush );
	ds->l_buf = ds->pending_buf + ( 1 + sizeof( ush ) ) * ds->lit_bufsize;

	ds->l_desc.dyn_tree = ds->dyn_ltree;
	ds->d_desc.dyn_tree = ds->dyn_dtree;
	ds->bl_desc.dyn_tree = ds->bl_tree;

	return Z_OK;
}

/* zlib 1.1.4 deflate.c read_buf */
unsigned int __cdecl deflate_read_buf( z_streamp strm, Byte *buf, unsigned int size )
{
  unsigned int len = strm->avail_in;

  if ( len > size )
    len = size;
  if ( !len )
    return 0;
  strm->avail_in -= len;
  if ( !strm->state->noheader )   /* only checksum when writing a header */
    strm->adler = adler32( strm->adler, strm->next_in, len );
  memcpy( buf, strm->next_in, len );
  strm->next_in  += len;
  strm->total_in += len;
  return len;
}

/* zlib 1.1.4 deflate.c */
void __cdecl lm_init( deflate_state *s )
{
  int level;

  s->window_size = (ulg)2L * s->w_size;

  CLEAR_HASH( s );

  level = s->level;
  s->max_lazy_match   = deflate_configuration_table[level].max_lazy;
  s->good_match       = deflate_configuration_table[level].good_length;
  s->nice_match       = deflate_configuration_table[level].nice_length;
  s->max_chain_length = deflate_configuration_table[level].max_chain;

  s->strstart = 0;
  s->block_start = 0L;
  s->lookahead = 0;
  s->match_length = s->prev_length = MIN_MATCH - 1;
  s->match_available = 0;
  s->ins_h = 0;
}

/* zlib 1.1.4 deflate.c (no ASM_OBJ, no UNALIGNED_OK) */
uInt __cdecl longest_match( deflate_state *s, IPos cur_match )
{
	unsigned chain_length = s->max_chain_length;/* max hash chain length */
	register Byte *scan = s->window + s->strstart; /* current string */
	register Byte *match;                       /* matched string */
	register int len;                           /* length of current match */
	int best_len = s->prev_length;              /* best match length so far */
	int nice_match = s->nice_match;             /* stop if match long enough */
	IPos limit = s->strstart > (IPos)MAX_DIST( s ) ?
		s->strstart - (IPos)MAX_DIST( s ) : NIL;
	/* Stop when cur_match becomes <= limit. To simplify the code,
	 * we prevent matches with the string of window index 0. */
	Pos *prev = s->prev;
	uInt wmask = s->w_mask;

	register Byte *strend = s->window + s->strstart + MAX_MATCH;
	register Byte scan_end1  = scan[best_len - 1];
	register Byte scan_end   = scan[best_len];

	/* Do not waste too much time if we already have a good match: */
	if ( s->prev_length >= s->good_match ) {
		chain_length >>= 2;
	}
	/* Do not look for matches beyond the end of the input. This is necessary
	 * to make deflate deterministic. */
	if ( (uInt)nice_match > s->lookahead ) nice_match = s->lookahead;

	do {
		match = s->window + cur_match;

		/* Skip to next match if the match length cannot increase
		 * or if the match length is less than 2: */
		if ( match[best_len]   != scan_end  ||
			match[best_len - 1] != scan_end1 ||
			*match            != *scan     ||
			*++match          != scan[1] )      continue;

		/* It is not necessary to compare scan[2] and match[2] since they
		 * are always equal when the other bytes match, given that
		 * the hash keys are equal and that HASH_BITS >= 8. */
		scan += 2, match++;

		/* We check for insufficient lookahead only every 8th comparison;
		 * the 256th check will be made at strstart+258. */
		do {
		} while ( *++scan == *++match && *++scan == *++match &&
			*++scan == *++match && *++scan == *++match &&
			*++scan == *++match && *++scan == *++match &&
			*++scan == *++match && *++scan == *++match &&
			scan < strend );

		len = MAX_MATCH - (int)( strend - scan );
		scan = strend - MAX_MATCH;

		if ( len > best_len ) {
			s->match_start = cur_match;
			best_len = len;
			if ( len >= nice_match ) break;
			scan_end1  = scan[best_len - 1];
			scan_end   = scan[best_len];
		}
	} while ( ( cur_match = prev[cur_match & wmask] ) > limit
		&& --chain_length != 0 );

	if ( (uInt)best_len <= s->lookahead ) return (uInt)best_len;
	return s->lookahead;
}

/* zlib 1.1.4 deflate.c fill_window */
void __cdecl deflate_fill_window( deflate_state *s )
{
	register unsigned n, m;
	register Pos *p;
	unsigned more;    /* Amount of free space at the end of the window. */
	uInt wsize = s->w_size;

	do {
		more = (unsigned)( s->window_size - (ulg)s->lookahead - (ulg)s->strstart );

		/* Deal with !@#$% 64K limit: */
		if ( more == 0 && s->strstart == 0 && s->lookahead == 0 ) {
			more = wsize;

		} else if ( more == (unsigned)( -1 ) ) {
			/* Very unlikely, but possible on 16 bit machine if strstart == 0
			 * and lookahead == 1 (input done one byte at time) */
			more--;

		/* If the window is almost full and there is insufficient lookahead,
		 * move the upper half to the lower one to make room in the upper half. */
		} else if ( s->strstart >= wsize + MAX_DIST( s ) ) {

			memcpy( s->window, s->window + wsize, (unsigned)wsize );
			s->match_start -= wsize;
			s->strstart    -= wsize; /* we now have strstart >= MAX_DIST */
			s->block_start -= (long)wsize;

			/* Slide the hash table (could be avoided with 32 bit values
			 * at the expense of memory usage). */
			n = s->hash_size;
			p = &s->head[n];
			do {
				m = *--p;
				*p = (Pos)( m >= wsize ? m - wsize : NIL );
			} while ( --n );

			n = wsize;
			p = &s->prev[n];
			do {
				m = *--p;
				*p = (Pos)( m >= wsize ? m - wsize : NIL );
				/* If n is not on any hash chain, prev[n] is garbage but
				 * its value will never be used. */
			} while ( --n );
			more += wsize;
		}
		if ( s->strm->avail_in == 0 ) return;

		n = deflate_read_buf( s->strm, s->window + s->strstart + s->lookahead, more );
		s->lookahead += n;

		/* Initialize the hash value now that we have some input: */
		if ( s->lookahead >= MIN_MATCH ) {
			s->ins_h = s->window[s->strstart];
			UPDATE_HASH( s, s->ins_h, s->window[s->strstart + 1] );
		}
		/* If the whole input has less than MIN_MATCH bytes, ins_h is garbage,
		 * but this is not important since only literal bytes will be emitted. */

	} while ( s->lookahead < MIN_LOOKAHEAD && s->strm->avail_in != 0 );
}

/* zlib 1.1.4 deflate.c */
int __cdecl deflate_stored( deflate_state *s, int flush )
{
	/* Stored blocks are limited to 0xffff bytes, pending_buf is limited
	 * to pending_buf_size, and each stored block has a 5 byte header: */
	ulg max_block_size = 0xffff;
	ulg max_start;

	if ( max_block_size > s->pending_buf_size - 5 ) {
		max_block_size = s->pending_buf_size - 5;
	}

	/* Copy as much as possible from input to output: */
	for ( ;; ) {
		/* Fill the window as much as possible: */
		if ( s->lookahead <= 1 ) {

			deflate_fill_window( s );
			if ( s->lookahead == 0 && flush == Z_NO_FLUSH ) return need_more;

			if ( s->lookahead == 0 ) break; /* flush the current block */
		}

		s->strstart += s->lookahead;
		s->lookahead = 0;

		/* Emit a stored block if pending_buf will be full: */
		max_start = s->block_start + max_block_size;
		if ( s->strstart == 0 || (ulg)s->strstart >= max_start ) {
			/* strstart == 0 is possible when wraparound on 16-bit machine */
			s->lookahead = (uInt)( s->strstart - max_start );
			s->strstart = (uInt)max_start;
			FLUSH_BLOCK( s, 0 );
		}
		/* Flush if we may have to slide, otherwise block_start may become
		 * negative and the data will be gone: */
		if ( s->strstart - (uInt)s->block_start >= MAX_DIST( s ) ) {
			FLUSH_BLOCK( s, 0 );
		}
	}
	FLUSH_BLOCK( s, flush == Z_FINISH );
	return flush == Z_FINISH ? finish_done : block_done;
}

/* zlib 1.1.4 deflate.c */
int __cdecl deflate_fast( deflate_state *s, int flush )
{
	IPos hash_head = NIL; /* head of the hash chain */
	int bflush;           /* set if current block must be flushed */

	for ( ;; ) {
		/* Make sure that we always have enough lookahead, except
		 * at the end of the input file. We need MAX_MATCH bytes
		 * for the next match, plus MIN_MATCH bytes to insert the
		 * string following the next match. */
		if ( s->lookahead < MIN_LOOKAHEAD ) {
			deflate_fill_window( s );
			if ( s->lookahead < MIN_LOOKAHEAD && flush == Z_NO_FLUSH ) {
				return need_more;
			}
			if ( s->lookahead == 0 ) break; /* flush the current block */
		}

		/* Insert the string window[strstart .. strstart+2] in the
		 * dictionary, and set hash_head to the head of the hash chain: */
		if ( s->lookahead >= MIN_MATCH ) {
			INSERT_STRING( s, s->strstart, hash_head );
		}

		/* Find the longest match, discarding those <= prev_length.
		 * At this point we have always match_length < MIN_MATCH */
		if ( hash_head != NIL && s->strstart - hash_head <= MAX_DIST( s ) ) {
			/* To simplify the code, we prevent matches with the string
			 * of window index 0 (in particular we have to avoid a match
			 * of the string with itself at the start of the input file). */
			if ( s->strategy != Z_HUFFMAN_ONLY ) {
				s->match_length = longest_match( s, hash_head );
			}
			/* longest_match() sets match_start */
		}
		if ( s->match_length >= MIN_MATCH ) {
			_tr_tally_dist( s, s->strstart - s->match_start,
				s->match_length - MIN_MATCH, bflush );

			s->lookahead -= s->match_length;

			/* Insert new strings in the hash table only if the match length
			 * is not too large. This saves time but degrades compression. */
			if ( s->match_length <= s->max_lazy_match &&
				s->lookahead >= MIN_MATCH ) {
				s->match_length--; /* string at strstart already in hash table */
				do {
					s->strstart++;
					INSERT_STRING( s, s->strstart, hash_head );
					/* strstart never exceeds WSIZE-MAX_MATCH, so there are
					 * always MIN_MATCH bytes ahead. */
				} while ( --s->match_length != 0 );
				s->strstart++;
			} else {
				s->strstart += s->match_length;
				s->match_length = 0;
				s->ins_h = s->window[s->strstart];
				UPDATE_HASH( s, s->ins_h, s->window[s->strstart + 1] );
				/* If lookahead < MIN_MATCH, ins_h is garbage, but it does not
				 * matter since it will be recomputed at next deflate call. */
			}
		} else {
			/* No match, output a literal byte */
			_tr_tally_lit( s, s->window[s->strstart], bflush );
			s->lookahead--;
			s->strstart++;
		}
		if ( bflush ) FLUSH_BLOCK( s, 0 );
	}
	FLUSH_BLOCK( s, flush == Z_FINISH );
	return flush == Z_FINISH ? finish_done : block_done;
}

/* zlib 1.1.4 deflate.c */
int __cdecl deflate_slow( deflate_state *s, int flush )
{
	IPos hash_head = NIL;    /* head of hash chain */
	int bflush;              /* set if current block must be flushed */

	/* Process the input block. */
	for ( ;; ) {
		/* Make sure that we always have enough lookahead, except
		 * at the end of the input file. We need MAX_MATCH bytes
		 * for the next match, plus MIN_MATCH bytes to insert the
		 * string following the next match. */
		if ( s->lookahead < MIN_LOOKAHEAD ) {
			deflate_fill_window( s );
			if ( s->lookahead < MIN_LOOKAHEAD && flush == Z_NO_FLUSH ) {
				return need_more;
			}
			if ( s->lookahead == 0 ) break; /* flush the current block */
		}

		/* Insert the string window[strstart .. strstart+2] in the
		 * dictionary, and set hash_head to the head of the hash chain: */
		if ( s->lookahead >= MIN_MATCH ) {
			INSERT_STRING( s, s->strstart, hash_head );
		}

		/* Find the longest match, discarding those <= prev_length. */
		s->prev_length = s->match_length, s->prev_match = s->match_start;
		s->match_length = MIN_MATCH - 1;

		if ( hash_head != NIL && s->prev_length < s->max_lazy_match &&
			s->strstart - hash_head <= MAX_DIST( s ) ) {
			/* To simplify the code, we prevent matches with the string
			 * of window index 0 (in particular we have to avoid a match
			 * of the string with itself at the start of the input file). */
			if ( s->strategy != Z_HUFFMAN_ONLY ) {
				s->match_length = longest_match( s, hash_head );
			}
			/* longest_match() sets match_start */

			if ( s->match_length <= 5 && ( s->strategy == Z_FILTERED ||
				( s->match_length == MIN_MATCH &&
				  s->strstart - s->match_start > TOO_FAR ) ) ) {

				/* If prev_match is also MIN_MATCH, match_start is garbage
				 * but we will ignore the current match anyway. */
				s->match_length = MIN_MATCH - 1;
			}
		}
		/* If there was a match at the previous step and the current
		 * match is not better, output the previous match: */
		if ( s->prev_length >= MIN_MATCH && s->match_length <= s->prev_length ) {
			uInt max_insert = s->strstart + s->lookahead - MIN_MATCH;
			/* Do not insert strings in hash table beyond this. */

			_tr_tally_dist( s, s->strstart - 1 - s->prev_match,
				s->prev_length - MIN_MATCH, bflush );

			/* Insert in hash table all strings up to the end of the match.
			 * strstart-1 and strstart are already inserted. If there is not
			 * enough lookahead, the last two strings are not inserted in
			 * the hash table. */
			s->lookahead -= s->prev_length - 1;
			s->prev_length -= 2;
			do {
				if ( ++s->strstart <= max_insert ) {
					INSERT_STRING( s, s->strstart, hash_head );
				}
			} while ( --s->prev_length != 0 );
			s->match_available = 0;
			s->match_length = MIN_MATCH - 1;
			s->strstart++;

			if ( bflush ) FLUSH_BLOCK( s, 0 );

		} else if ( s->match_available ) {
			/* If there was no match at the previous position, output a
			 * single literal. If there was a match but the current match
			 * is longer, truncate the previous match to a single literal. */
			_tr_tally_lit( s, s->window[s->strstart - 1], bflush );
			if ( bflush ) {
				FLUSH_BLOCK_ONLY( s, 0 );
			}
			s->strstart++;
			s->lookahead--;
			if ( s->strm->avail_out == 0 ) return need_more;
		} else {
			/* There is no previous match to compare with, wait for
			 * the next step to decide. */
			s->match_available = 1;
			s->strstart++;
			s->lookahead--;
		}
	}
	if ( s->match_available ) {
		_tr_tally_lit( s, s->window[s->strstart - 1], bflush );
		s->match_available = 0;
	}
	FLUSH_BLOCK( s, flush == Z_FINISH );
	return flush == Z_FINISH ? finish_done : block_done;
}

#ifdef __cplusplus
}
#endif
