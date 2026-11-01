#include "../qcommon/qcommon.h"

#include <time.h>

#define HUNK_LOW_MARK   hunk_low.mark
#define HUNK_LOW_PERM   hunk_low.permanent
#define HUNK_LOW_TEMP   hunk_low.temp
#define HUNK_HIGH_MARK  hunk_high.mark
#define HUNK_HIGH_PERM  hunk_high.permanent
#define HUNK_HIGH_TEMP  hunk_high.temp
#define HUNK_TOTAL      s_hunkTotal
#define ZONE_TOTAL      s_zoneTotal

extern void Com_Meminfo_f( void );
extern void Sys_OutOfMemoryPrep( void );
extern char *SEH_GetLocalizedString_m( const char *key );
__declspec( dllimport ) int __stdcall MessageBoxA( void *h, const char *text, const char *caption, unsigned type );

int s_hunkTotal;
int s_zoneTotal;
hunkUsed_t hunk_high;
hunkUsed_t hunk_low;
void *s_hunkData;

int hunk_totalSize;
signed __int32 hunk_totalZoneSize;
int hunk_highMark;
int hunk_highUsed;
int hunk_highTemp;
int hunk_lowMark;
int hunk_temp_permanent;
int hunkblocks;
int hunk_logfile;

extern void FS_ClearDataForFiles( void *lowEnd, void *highEnd );
extern void XModelClearData( void *high, void *low );
extern void FS_ClearMemory( void );
__declspec( dllimport ) unsigned long __stdcall timeGetTime( void );

extern void *fs_searchpaths;
extern void *Hunk_AllocAlignInternal( int size, int align );
extern void *Hunk_AllocLowAlignInternal( int size, int align );

#define HUNK_HIGH_TEMPMARK  ( hunk_high.tempMark )
#define HUNK_LOW_TEMPMARK   ( hunk_low.tempMark )

extern int com_randSeed_m;

typedef struct hunkblock_s {
	int                 size;
	byte                printed;
	struct hunkblock_s  *next;
	const char          *label;
	const char          *sourceFile;
	int                 sourceLine;
} hunkblock_t;

typedef enum
{
	PRE_READ,                                   // prefetch assuming that buffer is used for reading only
	PRE_WRITE,                                  // prefetch assuming that buffer is used for writing only
	PRE_READ_WRITE                              // prefetch assuming that buffer is used for both reading and writing
} e_prefetch;

void Com_TouchMemoryBlock_m( const void *s, const unsigned int bytes, int type );
void memset32( unsigned int *dest, unsigned int constant, unsigned int count );

#ifndef QTIME_T_DEFINED
#define QTIME_T_DEFINED
typedef struct qtime_s {
	int tm_sec;
	int tm_min;
	int tm_hour;
	int tm_mday;
	int tm_mon;
	int tm_year;
	int tm_wday;
	int tm_yday;
	int tm_isdst;
} qtime_t;
#endif

int __cdecl Com_SRand_m( int seed ) {
	com_randSeed_m = seed;
	return seed;
}

double __cdecl Com_RandFloatRange_m( float lo, float hi ) {
	float r;

	com_randSeed_m = 214013 * com_randSeed_m + 2531011;
	r = (float) ( (unsigned int) com_randSeed_m >> 17 );
	r = ( hi - lo ) * r / 32768.0f + lo;
	return r;
}

int __fastcall Com_RandIntRange_m( int maxValue, int minValue ) {
	com_randSeed_m = 214013 * com_randSeed_m + 2531011;
	return minValue + ( (int) ( ( maxValue - minValue ) * ( (unsigned int) com_randSeed_m >> 17 ) ) >> 15 );
}

const char *Com_StringContains( const char *str1, const char *str2, int casesensitive ) {
	int len, i, j;

	len = strlen( str1 ) - strlen( str2 );
	for ( i = 0; i <= len; i++, str1++ ) {
		for ( j = 0; str2[j]; j++ ) {
			if ( casesensitive ) {
				if ( str1[j] != str2[j] ) {
					break;
				}
			} else {
				if ( toupper( str1[j] ) != toupper( str2[j] ) ) {
					break;
				}
			}
		}
		if ( !str2[j] ) {
			return str1;
		}
	}
	return NULL;
}

qboolean Com_Filter( const char *filter, const char *name, int casesensitive ) {
	char buf[MAX_TOKEN_CHARS];
	const char  *ptr;
	int i, found;

	while ( *filter ) {
		if ( *filter == '*' ) {
			filter++;
			for ( i = 0; *filter; i++ ) {
				if ( *filter == '*' || *filter == '?' ) {
					break;
				}
				buf[i] = *filter;
				filter++;
			}
			*( buf + i ) = '\0';
			if ( strlen( buf ) ) {
				ptr = Com_StringContains( name, buf, casesensitive );
				if ( !ptr ) {
					return qfalse;
				}
				name = ptr + strlen( buf );
			}
		} else if ( *filter == '?' ) {
			filter++;
			name++;
		} else if ( *filter == '[' && *( filter + 1 ) == '[' ) {
			filter++;
		} else if ( *filter == '[' ) {
			filter++;
			found = qfalse;
			while ( *filter && !found ) {
				if ( *filter == ']' && *( filter + 1 ) != ']' ) {
					break;
				}
				if ( *( filter + 1 ) == '-' && *( filter + 2 )
					 && ( *( filter + 2 ) != ']' || *( filter + 3 ) == ']' ) ) {
					if ( casesensitive ) {
						if ( *name >= *filter && *name <= *( filter + 2 ) ) {
							found = qtrue;
						}
					} else {
						if ( toupper( *name ) >= toupper( *filter )
							 && toupper( *name ) <= toupper( *( filter + 2 ) ) ) {
							found = qtrue;
						}
					}
					filter += 3;
				} else {
					if ( casesensitive ) {
						if ( *filter == *name ) {
							found = qtrue;
						}
					} else {
						if ( toupper( *filter ) == toupper( *name ) ) {
							found = qtrue;
						}
					}
					filter++;
				}
			}
			if ( !found ) {
				return qfalse;
			}
			while ( *filter ) {
				if ( *filter == ']' && *( filter + 1 ) != ']' ) {
					break;
				}
				filter++;
			}
			filter++;
			name++;
		} else {
			if ( casesensitive ) {
				if ( *filter != *name ) {
					return qfalse;
				}
			} else {
				if ( toupper( *filter ) != toupper( *name ) ) {
					return qfalse;
				}
			}
			filter++;
			name++;
		}
	}
	return qtrue;
}

qboolean Com_FilterPath( const char *filter, const char *name, int casesensitive ) {
	int i;
	char new_filter[MAX_QPATH];
	char new_name[MAX_QPATH];

	for ( i = 0; i < MAX_QPATH - 1 && filter[i]; i++ ) {
		if ( filter[i] == '\\' || filter[i] == ':' ) {
			new_filter[i] = '/';
		} else {
			new_filter[i] = filter[i];
		}
	}
	*( new_filter + i ) = '\0';

	for ( i = 0; i < MAX_QPATH - 1 && name[i]; i++ ) {
		if ( name[i] == '\\' || name[i] == ':' ) {
			new_name[i] = '/';
		} else {
			new_name[i] = name[i];
		}
	}
	*( new_name + i ) = '\0';

	return Com_Filter( new_filter, new_name, casesensitive );
}

int Com_HashKey( const char *string, int maxlen ) {
	int hash, i;

	hash = 0;
	for ( i = 0; i < maxlen && string[i] != '\0'; i++ ) {
		hash += (signed char) string[i] * ( 119 + i );
	}
	hash = ( hash ^ ( hash >> 10 ) ^ ( hash >> 20 ) );
	return hash;
}

int Com_RealTime( qtime_t *qtime ) {
	time_t t;
	struct tm   *tms;

	t = time( NULL );
	if ( !qtime ) {
		return (int) t;
	}

	tms = localtime( &t );
	if ( tms ) {
		qtime->tm_sec = tms->tm_sec;
		qtime->tm_min = tms->tm_min;
		qtime->tm_hour = tms->tm_hour;
		qtime->tm_mday = tms->tm_mday;
		qtime->tm_mon = tms->tm_mon;
		qtime->tm_year = tms->tm_year;
		qtime->tm_wday = tms->tm_wday;
		qtime->tm_yday = tms->tm_yday;
		qtime->tm_isdst = tms->tm_isdst;
	}
	return (int) t;
}

void __cdecl Z_FreeInternal( void *block ) {
	free( block );
}

void *Z_MallocInternal( int size ) {
	void *p;

	p = malloc( size );
	if ( !p ) {
		Sys_OutOfMemoryError();
	}
	Com_Memset( p, 0, size );
	return p;
}

char *__cdecl CopyStringInternal( const char *in ) {
	char *out;

	out = (char *) Z_MallocInternal( strlen( in ) + 1 );
	strcpy( out, in );
	return out;
}

void Com_Meminfo_f( void ) {
	Com_Printf( "%8i bytes total hunk\n", HUNK_TOTAL );
	Com_Printf( "%8i bytes total zone\n", ZONE_TOTAL );
	Com_Printf( "\n" );

	Com_Printf( "%8i low mark\n", HUNK_LOW_MARK );
	Com_Printf( "%8i low permanent\n", HUNK_LOW_PERM );
	if ( HUNK_LOW_TEMP != HUNK_LOW_PERM ) {
		Com_Printf( "%8i low temp\n", HUNK_LOW_TEMP );
	}
	Com_Printf( "\n" );

	Com_Printf( "%8i high mark\n", HUNK_HIGH_MARK );
	Com_Printf( "%8i high permanent\n", HUNK_HIGH_PERM );
	if ( HUNK_HIGH_TEMP != HUNK_HIGH_PERM ) {
		Com_Printf( "%8i high temp\n", HUNK_HIGH_TEMP );
	}
	Com_Printf( "\n" );

	Com_Printf( "%8i total hunk in use\n", HUNK_LOW_PERM + HUNK_HIGH_PERM );
	Com_Printf( "\n" );
}

void Com_TouchMemory( void ) {
	int         *hunkWords;
	int         sum;
	int         start, stop;
	int         startTime;

	startTime = Sys_Milliseconds();
	sum = 0;
	hunkWords = (int *) s_hunkData;

	stop = HUNK_LOW_PERM >> 2;
	for ( start = 0 ; start < stop ; start += 64 ) {
		sum += hunkWords[start];
	}

	start = ( HUNK_TOTAL - HUNK_HIGH_PERM ) >> 2;
	stop = HUNK_HIGH_PERM >> 2;
	for ( ; start < stop ; start += 64 ) {
		sum += hunkWords[start];
	}

	Com_Printf( "Com_TouchMemory: %i msec. Using sum: %d\n",
				Sys_Milliseconds() - startTime, sum );
}

void Com_InitZoneMemory( void ) {
}

void Hunk_Log( void ) {
	hunkblock_t *block;
	char        buf[4096];
	int         size;
	int         numBlocks;

	if ( !hunk_logfile || !fs_searchpaths ) {
		return;
	}

	size = 0;
	numBlocks = 0;

	Com_sprintf( buf, sizeof( buf ),
				 "\r\n================\r\nHunk log\r\n================\r\n" );
	FS_Write( buf, strlen( buf ), hunk_logfile );

	for ( block = (hunkblock_t *) hunkblocks ; block ; block = block->next ) {
		size += block->size;
		numBlocks++;
	}

	Com_sprintf( buf, sizeof( buf ), "%d Hunk memory\r\n", size );
	FS_Write( buf, strlen( buf ), hunk_logfile );

	Com_sprintf( buf, sizeof( buf ), "%d hunk blocks\r\n", numBlocks );
	FS_Write( buf, strlen( buf ), hunk_logfile );
}

void Hunk_SmallLog( void ) {
	hunkblock_t *block;
	hunkblock_t *other;
	char        buf[4096];
	int         size;
	int         numBlocks;

	if ( !hunk_logfile || !fs_searchpaths ) {
		return;
	}

	for ( block = (hunkblock_t *) hunkblocks ; block ; block = block->next ) {
		block->printed = 0;
	}

	size = 0;
	numBlocks = 0;

	Com_sprintf( buf, sizeof( buf ),
				 "\r\n================\r\nHunk Small log\r\n================\r\n" );
	FS_Write( buf, strlen( buf ), hunk_logfile );

	for ( block = (hunkblock_t *) hunkblocks ; block ; block = block->next ) {
		if ( block->printed ) {
			continue;
		}
		for ( other = block->next ; other ; other = other->next ) {
			if ( block->sourceLine != other->sourceLine ) {
				continue;
			}
			if ( Q_stricmp( block->sourceFile, other->sourceFile ) ) {
				continue;
			}
			size += other->size;
			other->printed = qtrue;
		}
		size += block->size;
		numBlocks++;
	}

	Com_sprintf( buf, sizeof( buf ), "%d Hunk memory\r\n", size );
	FS_Write( buf, strlen( buf ), hunk_logfile );

	Com_sprintf( buf, sizeof( buf ), "%d hunk blocks\r\n", numBlocks );
	FS_Write( buf, strlen( buf ), hunk_logfile );
}

void Com_InitHunkMemory( void ) {
	cvar_t      *cv;
	int minMegs;
	const char  *fmt;

	if ( FS_LoadStack() ) {
		Com_Error( ERR_FATAL,
				   "\x15Hunk initialization failed. File system load stack not zero" );
	}

	cv = Cvar_Get( "com_hunkMegs", "128", CVAR_ARCHIVE | CVAR_LATCH );

	if ( com_dedicated && com_dedicated->integer ) {
		minMegs = 1;
		fmt = "Minimum com_hunkMegs for a dedicated server is %i, allocating %i megs.\n";
	} else {
		minMegs = 80;
		fmt = "Minimum com_hunkMegs is %i, allocating %i megs.\n";
	}

	if ( cv->integer < minMegs ) {
		HUNK_TOTAL = minMegs << 20;
		Com_Printf( fmt, minMegs, HUNK_TOTAL / ( 1024 * 1024 ) );
	} else {
		HUNK_TOTAL = cv->integer << 20;
	}

	s_hunkData = malloc( HUNK_TOTAL + 31 );
	if ( !s_hunkData ) {
		Sys_OutOfMemoryError();
	}
	s_hunkData = (void *) ( ( (unsigned int) s_hunkData + 31 ) & 0xFFFFFFE0 );

	CL_ShutdownCGame();
	CL_ShutdownUI();
	SV_ShutdownGameProgs();
	CIN_CloseAllVideos();
	Hunk_ClearToStart();
	VM_Clear();

	Cmd_AddCommand( "meminfo", Com_Meminfo_f );
}

int Hunk_MemoryRemaining( void ) {
	return HUNK_TOTAL - HUNK_LOW_TEMP - HUNK_HIGH_TEMP;
}

void Hunk_RetouchMemory( void ) {
	char *low, *high;

	low  = (char *) s_hunkData + HUNK_LOW_PERM;
	high = (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_PERM;
	XModelClearData( high, low );
	FS_ClearDataForFiles( low, high );
}

int Hunk_SetHighMark( void ) {
	HUNK_HIGH_MARK = HUNK_HIGH_PERM;
	return HUNK_HIGH_PERM;
}

int Hunk_SetHighTempMark( void ) {
	HUNK_HIGH_TEMPMARK = HUNK_HIGH_PERM;
	return HUNK_HIGH_PERM;
}

qboolean __cdecl Hunk_CheckHighMark( const void *ptr ) {
	return (qboolean) ( (const char *) ptr
						>= (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_MARK );
}

void Hunk_ClearToHighMark( void ) {
	char *low, *high;

	HUNK_HIGH_TEMP = HUNK_HIGH_MARK;
	HUNK_HIGH_PERM = HUNK_HIGH_MARK;
	low  = (char *) s_hunkData + HUNK_LOW_PERM;
	high = (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_PERM;
	XModelClearData( high, low );
	FS_ClearDataForFiles( low, high );
}

void Hunk_ClearToHighTempMark( void ) {
	char *low, *high;

	HUNK_HIGH_TEMP = HUNK_HIGH_TEMPMARK;
	HUNK_HIGH_PERM = HUNK_HIGH_TEMPMARK;
	low  = (char *) s_hunkData + HUNK_LOW_PERM;
	high = (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_PERM;
	XModelClearData( high, low );
	FS_ClearDataForFiles( low, high );
}

qboolean Hunk_HighMarkIsSet( void ) {
	return (qboolean) ( HUNK_HIGH_MARK != 0 );
}

int Hunk_SetLowMark( void ) {
	HUNK_LOW_MARK = HUNK_LOW_PERM;
	return HUNK_LOW_PERM;
}

void Hunk_ClearToLowMark( void ) {
	char *low, *high;

	HUNK_LOW_TEMP = HUNK_LOW_MARK;
	HUNK_LOW_PERM = HUNK_LOW_MARK;
	low  = (char *) s_hunkData + HUNK_LOW_PERM;
	high = (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_PERM;
	XModelClearData( high, low );
	FS_ClearDataForFiles( low, high );
}

void Hunk_ClearToStart( void ) {
	extern void XModelClearData( void *high, void *low );
	extern void FS_ClearDataForFiles( void *lowEnd, void *highEnd );
	extern void FS_ClearMemory( void );
	char *high;
	char *low;

	HUNK_LOW_MARK = 0;
	HUNK_LOW_TEMPMARK = 0;
	HUNK_LOW_PERM = 0;
	HUNK_LOW_TEMP = 0;
	HUNK_HIGH_MARK = 0;
	HUNK_HIGH_TEMPMARK = 0;
	HUNK_HIGH_PERM = 0;
	HUNK_HIGH_TEMP = 0;
	com_hunkMeminfoRunningTotal = 0;

	Com_Printf( "Hunk_Clear: reset the hunk ok\n" );

	low = (char *) s_hunkData + HUNK_LOW_PERM;
	high = (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_PERM;
	XModelClearData( high, low );
	FS_ClearDataForFiles( low, high );

	FS_ClearMemory();
}

void Hunk_Clear( void ) {
	CL_ShutdownCGame();
	CL_ShutdownUI();
	SV_ShutdownGameProgs();
	CIN_CloseAllVideos();
	Hunk_ClearToStart();
	VM_Clear();
}

void *__cdecl Hunk_AllocInternal( int size ) {
	return Hunk_AllocAlignInternal( size, 32 );
}

void *Hunk_AllocAlignInternal( int size, int align ) {
	void *block;

	align--;
	if ( !s_hunkData ) {
		Com_Error( ERR_FATAL, "\x15" "Hunk_AllocAlign: Hunk memory system not initialized" );
	}

	HUNK_HIGH_PERM = ( HUNK_HIGH_PERM + size + align ) & ~align;
	block = (void *) ( (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_PERM );
	HUNK_HIGH_TEMP = HUNK_HIGH_PERM;

	if ( HUNK_LOW_TEMP + HUNK_HIGH_TEMP > HUNK_TOTAL ) {
		Com_Meminfo_f();
		Com_Error( ERR_DROP, "\x15" "Hunk_AllocAlign failed on %i", size );
	}

	com_hunkMeminfoRunningTotal = HUNK_LOW_PERM + HUNK_HIGH_PERM;

	memset( block, 0, size );
	return block;
}

void *Hunk_AllocateTempMemoryHighInternal( int size ) {
	HUNK_HIGH_TEMP = ( HUNK_HIGH_TEMP + size + 15 ) & ~15;

	if ( HUNK_HIGH_TEMP + HUNK_LOW_TEMP > HUNK_TOTAL ) {
		Com_Meminfo_f();
		Com_Error( ERR_DROP, "\x15" "Hunk_AllocateTempMemoryHigh: failed on %i", size );
	}

	return (void *) ( (char *) s_hunkData + HUNK_TOTAL - HUNK_HIGH_TEMP );
}

int Hunk_ClearTempMemoryHigh( void ) {
	HUNK_HIGH_TEMP = HUNK_HIGH_PERM;
	return HUNK_HIGH_PERM;
}

void *__cdecl Hunk_AllocLowInternal( int size ) {
	return Hunk_AllocLowAlignInternal( size, 32 );
}

void *Hunk_AllocLowAlignInternal( int size, int align ) {
	void *block;

	align--;
	HUNK_LOW_PERM = ( HUNK_LOW_PERM + align ) & ~align;
	block = (void *) ( (char *) s_hunkData + HUNK_LOW_PERM );
	HUNK_LOW_PERM += size;
	HUNK_LOW_TEMP = HUNK_LOW_PERM;

	if ( HUNK_LOW_TEMP + HUNK_HIGH_TEMP > HUNK_TOTAL ) {
		Com_Meminfo_f();
		Com_Error( ERR_DROP, "\x15" "Hunk_AllocLowAlign failed on %i", size );
	}

	com_hunkMeminfoRunningTotal = HUNK_LOW_PERM + HUNK_HIGH_PERM;

	memset( block, 0, size );
	return block;
}

int Hunk_CommitTempMemory( void ) {
	HUNK_LOW_PERM = HUNK_LOW_TEMP;
	return HUNK_LOW_TEMP;
}

void *Hunk_AllocateTempMemoryInternal( int size ) {
	int *header;
	int previousLowTemp;

	if ( !s_hunkData ) {
		return Z_MallocInternal( size );
	}

	size += 16;

	previousLowTemp = HUNK_LOW_TEMP;
	HUNK_LOW_TEMP = ( HUNK_LOW_TEMP + 15 ) & ~15;
	header = (int *) ( (char *) s_hunkData + HUNK_LOW_TEMP );
	HUNK_LOW_TEMP += size;

	if ( HUNK_HIGH_TEMP + HUNK_LOW_TEMP > HUNK_TOTAL ) {
		Com_Meminfo_f();
		Com_Error( ERR_DROP, "\x15" "Hunk_AllocateTempMemory: failed on %i, needs %i",
				   size, HUNK_HIGH_TEMP + HUNK_LOW_TEMP - HUNK_TOTAL );
	}

	header[0] = 0x89537892;
	header[1] = HUNK_LOW_TEMP - previousLowTemp;

	return (char *) header + 16;
}

void *Hunk_ReallocateTempMemory( int size ) {
	HUNK_LOW_TEMP = HUNK_LOW_PERM + size;

	if ( HUNK_LOW_TEMP + HUNK_HIGH_TEMP > HUNK_TOTAL ) {
		Com_Meminfo_f();
		Com_Error( ERR_DROP, "\x15Hunk_ReallocateTempMemory: failed on %i", size );
	}

	return (void *) ( (char *) s_hunkData + HUNK_LOW_PERM );
}

int Hunk_ClearToLowTempMark( void ) {
	HUNK_LOW_TEMP = HUNK_LOW_TEMPMARK;
	return HUNK_LOW_TEMPMARK;
}

int Hunk_SetLowTempMark( void ) {
	HUNK_LOW_TEMPMARK = HUNK_LOW_TEMP;
	return HUNK_LOW_TEMP;
}

void Hunk_FreeTempMemory( void *buf ) {
	int *hdr;

	if ( !s_hunkData ) {
		free( buf );
		return;
	}

	hdr = (int *) buf - 4;
	if ( hdr[0] != (int) 0x89537892 ) {
		Com_Error( ERR_FATAL, "\x15Hunk_FreeTempMemory: bad magic" );
	}
	hdr[0] = (int) 0x89537893;
	HUNK_LOW_TEMP -= hdr[1];
}

void Hunk_ClearTempMemory( void ) {
	if ( s_hunkData ) {
		HUNK_LOW_TEMP = HUNK_LOW_PERM;
	}
}

int Hunk_ConvertTempToPermLowInternal( void ) {
	int old;

	old = HUNK_LOW_PERM;
	HUNK_LOW_PERM = HUNK_LOW_TEMP;
	return old;
}

int __cdecl Hunk_SetLowUsedInternal( int lowUsed ) {
	HUNK_LOW_PERM = lowUsed;
	return lowUsed;
}

void Hunk_Trash( void ) {
}

void memset32( unsigned int *dest, unsigned int constant, unsigned int count ) {
	unsigned int i;

	for ( i = 0 ; i < count ; i++ ) {
		dest[i] = constant;
	}
}

// optimized memory copy routine that handles all alignment
// cases and block sizes efficiently
void Com_Memcpy( void* dest, const void* src, size_t count ) {
	Com_TouchMemoryBlock_m( src, count, PRE_READ );
	__asm
	{
		push edi
		push esi
		mov ecx,count
		cmp ecx,0                           // count = 0 check (just to be on the safe side)
		je outta
		mov edx,dest
		mov ebx,src
		cmp ecx,32
		jl padding

		mov edi,ecx
		and     edi,~31
		sub edi,32

		align 16
loopMisAligned:
		mov eax,[ebx + edi + 0 + 0 * 8]
		mov esi,[ebx + edi + 4 + 0 * 8]
		mov     [edx + edi + 0 + 0 * 8],eax
		mov     [edx + edi + 4 + 0 * 8],esi
		mov eax,[ebx + edi + 0 + 1 * 8]
		mov esi,[ebx + edi + 4 + 1 * 8]
		mov     [edx + edi + 0 + 1 * 8],eax
		mov     [edx + edi + 4 + 1 * 8],esi
		mov eax,[ebx + edi + 0 + 2 * 8]
		mov esi,[ebx + edi + 4 + 2 * 8]
		mov     [edx + edi + 0 + 2 * 8],eax
		mov     [edx + edi + 4 + 2 * 8],esi
		mov eax,[ebx + edi + 0 + 3 * 8]
		mov esi,[ebx + edi + 4 + 3 * 8]
		mov     [edx + edi + 0 + 3 * 8],eax
		mov     [edx + edi + 4 + 3 * 8],esi
		sub edi,32
		jge loopMisAligned

		mov edi,ecx
		and     edi,~31
		add ebx,edi                     // increase src pointer
		add edx,edi                     // increase dst pointer
		and     ecx,31                  // new count
		jz outta                        // if count = 0, get outta here

padding:
		cmp ecx,16
		jl skip16
		mov eax,dword ptr [ebx]
		mov dword ptr [edx],eax
		mov eax,dword ptr [ebx + 4]
		mov dword ptr [edx + 4],eax
		mov eax,dword ptr [ebx + 8]
		mov dword ptr [edx + 8],eax
		mov eax,dword ptr [ebx + 12]
		mov dword ptr [edx + 12],eax
		sub ecx,16
		add ebx,16
		add edx,16
skip16:
		cmp ecx,8
		jl skip8
		mov eax,dword ptr [ebx]
		mov dword ptr [edx],eax
		mov eax,dword ptr [ebx + 4]
		sub ecx,8
		mov dword ptr [edx + 4],eax
		add ebx,8
		add edx,8
skip8:
		cmp ecx,4
		jl skip4
		mov eax,dword ptr [ebx]     // here 4-7 bytes
		add ebx,4
		sub ecx,4
		mov dword ptr [edx],eax
		add edx,4
skip4:                          // 0-3 remaining bytes
		cmp ecx,2
		jl skip2
		mov ax,word ptr [ebx]       // two bytes
		cmp ecx,3                   // less than 3?
		mov word ptr [edx],ax
		jl outta
		mov al,byte ptr [ebx + 2]   // last byte
		mov byte ptr [edx + 2],al
		jmp outta
skip2:
		cmp ecx,1
		jl outta
		mov al,byte ptr [ebx]
		mov byte ptr [edx],al
outta:
		pop esi
		pop edi
	}
}

void Com_Memset( void* dest, int val, size_t count ) {
	unsigned int fillval;

	if ( count < 8 ) {
		__asm
		{
			mov edx,dest
			mov eax, val
			mov ah,al
			mov ebx,eax
			and     ebx, 0xffff
			shl eax,16
			add eax,ebx
			mov ecx,count
			cmp ecx,4
			jl skip4
			mov     [edx],eax           // copy first dword
			add edx,4
			sub ecx,4
skip4:  cmp ecx,2
			jl skip2
			mov word ptr [edx],ax       // copy 2 bytes
			add edx,2
			sub ecx,2
skip2:  cmp ecx,0
			je skip1
			mov byte ptr [edx],al       // copy single byte
skip1:
		}
		return;
	}

	fillval = val;

	fillval = fillval | ( fillval << 8 );
	fillval = fillval | ( fillval << 16 );        // fill dword with 8-bit pattern

	memset32( (unsigned int*)( dest ),fillval, count / 4 );

	__asm
	{
		mov ecx,count
		mov eax,ecx
		and     ecx,3
		jz skipA
		and     eax,~3
		mov ebx,dest
		add ebx,eax
		mov eax,fillval
		cmp ecx,2
		jl skipB
		mov word ptr [ebx],ax
		cmp ecx,2
		je skipA
		mov byte ptr [ebx + 2],al
		jmp skipA
skipB:
		cmp ecx,0
		je skipA
		mov byte ptr [ebx],al
skipA:
	}
}

int __cdecl Com_Memcmp_m( const void *src0, const void *src1, const unsigned int count ) {
	unsigned int i;

	if ( count >= 16 ) {
		unsigned int *dw = (unsigned int *) src0;
		unsigned int *sw = (unsigned int *) src1;

		unsigned int nm2 = count / 16;
		for ( i = 0 ; i < nm2 ; i += 4 ) {
			unsigned int tmp = ( dw[i + 0] - sw[i + 0] ) | ( dw[i + 1] - sw[i + 1] ) |
							   ( dw[i + 2] - sw[i + 2] ) | ( dw[i + 3] - sw[i + 3] );
			if ( tmp ) {
				return qfalse;
			}
		}
	}
	if ( count & 15 ) {
		byte *d = (byte *) src0;
		byte *s = (byte *) src1;
		for ( i = count & 0xfffffff0 ; i < count ; i++ ) {	/* tail starts at count&~15 */
			if ( d[i] != s[i] ) {
				return qfalse;
			}
		}
	}

	return qtrue;
}

void Com_TouchMemoryBlock_m( const void *s, const unsigned int bytes, int type ) {
	switch ( type )
	{
	case 1: break;
	case 0:
	case 2:

		__asm
		{
			mov ebx,s
			mov ecx,bytes
			cmp ecx,4096                    // clamp to 4kB
			jle skipClamp
			mov ecx,4096
skipClamp:
			add ecx,0x1f
			shr ecx,5                       // number of cache lines
			jz skip
			jmp loopie

			align 16
loopie: test byte ptr [ebx],al
			add ebx,32
			dec ecx
			jnz loopie
skip:
		}

		break;
	}
}
