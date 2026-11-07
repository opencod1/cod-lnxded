#include "scr_local.h"
#include <malloc.h>

#if __GNUC__ == 2
#define I_tolower( c ) \
	( __extension__ ( { \
		int __res; \
		if ( sizeof( c ) > 1 ) { \
			if ( __builtin_constant_p( c ) ) { \
				int __c = ( c ); \
				__res = __c < -128 || __c > 255 ? __c : __ctype_tolower[__c]; \
			} else { \
				__res = tolower( c ); \
			} \
		} else { \
			__res = __ctype_tolower[(int)( c )]; \
		} \
		__res; } ) )
#else
#define I_tolower( c ) tolower( c )
#endif

scrStringHashSlot_t     scrStringHashSlots[SCR_STRING_HASH_SLOT_COUNT];

scrStringHashSlot_t    *scrString_freedHashSlot;

unsigned short         *scrString_canonicalMap;
unsigned short          scrString_canonicalCount = 0;

scrStringEntry_t *GetRefString( unsigned short handle ) {
	return (scrStringEntry_t *)( (scrMemBlock_t *)GetRefString_var + handle );
}

scrStringEntry_t *GetRefString__FPCc( const char *text ) {
	return (scrStringEntry_t *)( text - SCR_STRING_ENTRY_HEADER_SIZE );
}

const char *SL_ConvertToString( unsigned short handle ) {
	return handle ? GetRefString( handle )->text : NULL;
}

unsigned short SL_ConvertFromString( const char *text ) {
	scrStringEntry_t *entry = GetRefString__FPCc( text );

	return (unsigned short)( ( (const char *)entry - (const char *)GetRefString_var )
							 / SCR_MT_BLOCK_SIZE );
}

static unsigned short GetHashCode( const char *text, unsigned int size ) {
	unsigned int hash;

	if ( size < SCR_STRING_HASH_SHORT_LIMIT ) {
		for ( hash = 0; size; size-- ) {
			hash = hash * SCR_STRING_HASH_MULTIPLIER + (unsigned int)(int)(signed char)*text++;
		}
		return (unsigned short)( hash % SCR_STRING_HASH_LINK_MASK + SCR_STRING_HASH_FIRST_SLOT );
	}

	return (unsigned short)( ( size >> 2 ) % SCR_STRING_HASH_LINK_MASK + SCR_STRING_HASH_FIRST_SLOT );
}

void SL_Init( void ) {
	unsigned short          previous;
	unsigned int            slot;
	scrStringHashSlot_t    *entry;

	MT_Init();

	scrStringHashSlots[0].linkAndFlags = 0;
	previous = 0;
	for ( slot = SCR_STRING_HASH_FIRST_SLOT;
		  slot < SCR_STRING_HASH_SLOT_COUNT;
		  slot++ ) {
		entry = &scrStringHashSlots[slot];
		entry->linkAndFlags = SCR_STRING_HASH_EMPTY;
		scrStringHashSlots[previous].linkAndFlags =
			(unsigned short)( scrStringHashSlots[previous].linkAndFlags | slot );
		entry->stringHandle = previous;
		previous = (unsigned short)slot;
	}
	scrStringHashSlots[0].stringHandle = previous;
}

unsigned short SL_FindStringOfLen( const char *text, unsigned int size ) {
	unsigned short          hash;
	scrStringHashSlot_t    *head;
	scrStringHashSlot_t    *current;
	scrStringEntry_t       *entry;
	unsigned short          previousSlot;
	unsigned short          currentSlot;
	unsigned short          movedHandle;

	hash = GetHashCode( text, size );
	head = &scrStringHashSlots[hash];

	if ( ( head->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK )
		 == SCR_STRING_HASH_OCCUPIED ) {
		entry = GetRefString( head->stringHandle );
		if ( entry->sizeByte == (unsigned char)size
			 && memcmp( entry->text, text, size ) == 0 ) {
			return head->stringHandle;
		}

		previousSlot = hash;
		currentSlot = (unsigned short)( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
		current = &scrStringHashSlots[currentSlot];
		while ( current != head ) {
			entry = GetRefString( current->stringHandle );
			if ( entry->sizeByte == (unsigned char)size
				 && memcmp( entry->text, text, size ) == 0 ) {
				scrStringHashSlots[previousSlot].linkAndFlags =
					(unsigned short)( ( current->linkAndFlags & SCR_STRING_HASH_LINK_MASK )
									  | ( scrStringHashSlots[previousSlot].linkAndFlags
										  & SCR_STRING_HASH_FLAGS_MASK ) );
				current->linkAndFlags =
					(unsigned short)( ( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK )
									  | ( current->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK ) );
				head->linkAndFlags =
					(unsigned short)( currentSlot
									  | ( head->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK ) );

				movedHandle = current->stringHandle;
				current->stringHandle = head->stringHandle;
				head->stringHandle = movedHandle;
				return movedHandle;
			}
			previousSlot = currentSlot;
			currentSlot = (unsigned short)( current->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
			current = &scrStringHashSlots[currentSlot];
		}
	}

	return 0;
}

unsigned short SL_FindString( const char *text ) {
	return SL_FindStringOfLen( text, (unsigned int)strlen( text ) + 1 );
}

unsigned short SL_FindLowercaseString( const char *text ) {
	unsigned int    size;
	char           *lowercase;
	int             i;

	size = (unsigned int)strlen( text ) + 1;
	lowercase = (char *)_alloca( size );

	for ( i = (int)size - 1; i >= 0; i-- ) {
		lowercase[i] = (char)I_tolower( text[i] );
	}

	return SL_FindStringOfLen( lowercase, size );
}

unsigned short SL_GetStringOfLen( const char *text, unsigned char user,
								  unsigned int size, int type ) {
	unsigned short          hash;
	scrStringHashSlot_t    *head;
	scrStringHashSlot_t    *current;
	scrStringHashSlot_t    *freeEntry;
	scrStringEntry_t       *entry;
	unsigned short          previousSlot;
	unsigned short          currentSlot;
	unsigned short          freeSlot;
	unsigned short          nextFree;
	unsigned short          movedHandle;

	hash = GetHashCode( text, size );
	head = &scrStringHashSlots[hash];

	if ( ( head->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK )
		 == SCR_STRING_HASH_OCCUPIED ) {
		entry = GetRefString( head->stringHandle );
		if ( entry->sizeByte == (unsigned char)size
			 && memcmp( entry->text, text, size ) == 0 ) {
			if ( ( entry->flags & user ) == 0 ) {
				entry->flags = (unsigned char)( entry->flags | user );
				entry->refCount++;
			}
			return head->stringHandle;
		}

		currentSlot = (unsigned short)( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
		current = &scrStringHashSlots[currentSlot];
		previousSlot = hash;
		while ( current != head ) {
			entry = GetRefString( current->stringHandle );
			if ( entry->sizeByte == (unsigned char)size
				 && memcmp( entry->text, text, size ) == 0 ) {
				scrStringHashSlots[previousSlot].linkAndFlags =
					(unsigned short)( ( current->linkAndFlags & SCR_STRING_HASH_LINK_MASK )
									  | ( scrStringHashSlots[previousSlot].linkAndFlags
										  & SCR_STRING_HASH_FLAGS_MASK ) );
				current->linkAndFlags =
					(unsigned short)( ( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK )
									  | ( current->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK ) );
				head->linkAndFlags =
					(unsigned short)( currentSlot
									  | ( head->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK ) );

				movedHandle = current->stringHandle;
				current->stringHandle = head->stringHandle;
				head->stringHandle = movedHandle;

				if ( ( entry->flags & user ) == 0 ) {
					entry->flags = (unsigned char)( entry->flags | user );
					entry->refCount++;
				}
				return head->stringHandle;
			}
			previousSlot = currentSlot;
			currentSlot = (unsigned short)( current->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
			current = &scrStringHashSlots[currentSlot];
		}

		freeSlot = scrStringHashSlots[0].linkAndFlags;
		if ( freeSlot == 0 ) {
			Scr_DumpScriptThreads();
			Com_Error( ERR_DROP, "\x15" "exceeded maximum number of script strings\n" );
		}
		freeEntry = &scrStringHashSlots[freeSlot];
		nextFree = (unsigned short)( freeEntry->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
		scrStringHashSlots[0].linkAndFlags = nextFree;
		scrStringHashSlots[nextFree].stringHandle = 0;

		freeEntry->linkAndFlags =
			(unsigned short)( ( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK )
							  | SCR_STRING_HASH_CHAINED );
		head->linkAndFlags =
			(unsigned short)( ( freeSlot & SCR_STRING_HASH_LINK_MASK )
							  | ( head->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK ) );
		freeEntry->stringHandle = head->stringHandle;
	} else {
		if ( ( head->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK ) == SCR_STRING_HASH_EMPTY ) {
			previousSlot = head->stringHandle;
			currentSlot = (unsigned short)( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
			scrStringHashSlots[previousSlot].linkAndFlags =
				(unsigned short)( currentSlot
								  | ( scrStringHashSlots[previousSlot].linkAndFlags
									  & SCR_STRING_HASH_FLAGS_MASK ) );
			scrStringHashSlots[currentSlot].stringHandle = previousSlot;
		} else {
			currentSlot = (unsigned short)( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
			previousSlot = currentSlot;
			while ( ( scrStringHashSlots[previousSlot].linkAndFlags
					  & SCR_STRING_HASH_LINK_MASK ) != hash ) {
				previousSlot = (unsigned short)( scrStringHashSlots[previousSlot].linkAndFlags
												 & SCR_STRING_HASH_LINK_MASK );
			}

			freeSlot = scrStringHashSlots[0].linkAndFlags;
			if ( freeSlot == 0 ) {
				Scr_DumpScriptThreads();
				Com_Error( ERR_DROP, "\x15" "exceeded maximum number of script strings\n" );
			}
			freeEntry = &scrStringHashSlots[freeSlot];
			nextFree = (unsigned short)( freeEntry->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
			scrStringHashSlots[0].linkAndFlags = nextFree;
			scrStringHashSlots[nextFree].stringHandle = 0;

			scrStringHashSlots[previousSlot].linkAndFlags =
				(unsigned short)( freeSlot
								  | ( scrStringHashSlots[previousSlot].linkAndFlags
									  & SCR_STRING_HASH_FLAGS_MASK ) );
			freeEntry->linkAndFlags = (unsigned short)( currentSlot | SCR_STRING_HASH_CHAINED );
			freeEntry->stringHandle = head->stringHandle;
		}
		head->linkAndFlags = (unsigned short)( hash | SCR_STRING_HASH_OCCUPIED );
	}

	head->stringHandle =
		MT_AllocIndex( (int)( size + SCR_STRING_ENTRY_HEADER_SIZE ), type );
	entry = GetRefString( head->stringHandle );
	Com_Memcpy( entry->text, text, size );
	entry->flags = user;
	entry->refCount = 0;
	entry->sizeByte = (unsigned char)size;

	return head->stringHandle;
}

unsigned short SL_GetString_( const char *text, unsigned char user, int type ) {
	return SL_GetStringOfLen( text, user, (unsigned int)strlen( text ) + 1, type );
}

unsigned short SL_GetString( const char *text, unsigned char user ) {
	return SL_GetString_( text, user, 6 );
}

unsigned short SL_GetLowercaseStringOfLen( const char *text, unsigned char user,
										   unsigned int size, int type ) {
	char   *lowercase;
	int     i;

	lowercase = (char *)_alloca( size );
	for ( i = (int)size - 1; i >= 0; i-- ) {
		lowercase[i] = (char)I_tolower( text[i] );
	}

	return SL_GetStringOfLen( lowercase, user, size, type );
}

unsigned short SL_GetLowercaseString_( const char *text, unsigned char user, int type ) {
	return SL_GetLowercaseStringOfLen( text, user,
									   (unsigned int)strlen( text ) + 1, type );
}

unsigned short SL_GetLowercaseString( const char *text, unsigned char user ) {
	return SL_GetLowercaseString_( text, user, 6 );
}

void SL_TransferRefToString( unsigned short handle, unsigned char usage ) {
	scrStringEntry_t *entry = GetRefString( handle );

	if ( (char)entry->flags & usage ) {
		entry->refCount--;
		return;
	}
	entry->flags |= usage;
}

void SL_AddRefToString( unsigned short handle ) {
	GetRefString( handle )->refCount++;
}

void SL_FreeString( unsigned short handle, const char *text, unsigned int size ) {
	unsigned short          hash;
	scrStringHashSlot_t    *head;
	scrStringHashSlot_t    *replacement;
	unsigned short          replacementSlot;
	unsigned short          previousSlot;
	unsigned short          oldFreeHead;

	hash = GetHashCode( text, size );
	head = &scrStringHashSlots[hash];

	MT_FreeIndex( handle, size + SCR_STRING_ENTRY_HEADER_SIZE );

	replacementSlot = (unsigned short)( head->linkAndFlags & SCR_STRING_HASH_LINK_MASK );
	replacement = &scrStringHashSlots[replacementSlot];

	if ( head->stringHandle == handle ) {
		if ( replacement != head ) {
			head->linkAndFlags =
				(unsigned short)( ( replacement->linkAndFlags
									& SCR_STRING_HASH_LINK_MASK )
								  | SCR_STRING_HASH_OCCUPIED );
			head->stringHandle = replacement->stringHandle;
			scrString_freedHashSlot = head;
		} else {
			replacement = head;
			replacementSlot = hash;
		}
	} else {
		previousSlot = hash;
		while ( replacement->stringHandle != handle ) {
			previousSlot = replacementSlot;
			replacementSlot = (unsigned short)( replacement->linkAndFlags
												& SCR_STRING_HASH_LINK_MASK );
			replacement = &scrStringHashSlots[replacementSlot];
		}
		scrStringHashSlots[previousSlot].linkAndFlags =
			(unsigned short)( ( replacement->linkAndFlags & SCR_STRING_HASH_LINK_MASK )
							  | ( scrStringHashSlots[previousSlot].linkAndFlags
								  & SCR_STRING_HASH_FLAGS_MASK ) );
	}

	oldFreeHead = scrStringHashSlots[0].linkAndFlags;
	replacement->linkAndFlags = scrStringHashSlots[0].linkAndFlags;
	replacement->stringHandle = 0;
	scrStringHashSlots[oldFreeHead].stringHandle = replacementSlot;
	scrStringHashSlots[0].linkAndFlags = replacementSlot;
}

void SL_RemoveRefToString( unsigned short handle ) {
	scrStringEntry_t *entry = GetRefString( handle );

	if ( entry->refCount ) {
		entry->refCount--;
		return;
	}
	SL_FreeString( handle, entry->text, (unsigned int)strlen( entry->text ) + 1 );
}

void SL_RemoveRefToStringOfLen( unsigned short handle, unsigned int size ) {
	scrStringEntry_t *entry = GetRefString( handle );

	if ( entry->refCount ) {
		entry->refCount--;
		return;
	}
	SL_FreeString( handle, entry->text, size );
}

void Scr_SetString( unsigned short *slot, unsigned short value ) {
	if ( *slot ) {
		SL_RemoveRefToString( *slot );
	}
	if ( value ) {
		SL_AddRefToString( value );
	}
	*slot = value;
}

unsigned short Scr_AllocString( const char *text ) {
	return SL_GetString( text, SCR_STRING_USER_SCRIPT );
}

unsigned short SL_GetStringForFloat( float value ) {
	char text[SCR_STRING_FORMAT_BUFFER_SIZE];

	sprintf( text, "%g", (double)value );
	return SL_GetString_( text, 0, 14 );
}

unsigned short SL_GetStringForInt( int value ) {
	char text[SCR_STRING_FORMAT_BUFFER_SIZE];

	sprintf( text, "%i", value );
	return SL_GetString_( text, 0, 14 );
}

unsigned short SL_GetStringForVector( const float *v ) {
	char text[SCR_STRING_FORMAT_BUFFER_SIZE];

	sprintf( text, "(%.2f, %.2f, %.2f)", (double)v[0], (double)v[1], (double)v[2] );
	return SL_GetString_( text, 0, 14 );
}

void SL_ShutdownSystem( unsigned char usage ) {
	unsigned int            slot;
	scrStringHashSlot_t    *hashSlot;
	scrStringEntry_t       *entry;

	for ( slot = SCR_STRING_HASH_FIRST_SLOT;
		  slot < SCR_STRING_HASH_SLOT_COUNT;
		  slot++ ) {
		do {
			hashSlot = &scrStringHashSlots[slot];
			if ( ( hashSlot->linkAndFlags & SCR_STRING_HASH_FLAGS_MASK )
				 == SCR_STRING_HASH_EMPTY ) {
				break;
			}

			entry = GetRefString( hashSlot->stringHandle );
			if ( ( (char)entry->flags & usage ) == 0 ) {
				break;
			}
			entry->flags &= ~usage;

			scrString_freedHashSlot = NULL;
			SL_RemoveRefToString( hashSlot->stringHandle );
		} while ( scrString_freedHashSlot );
	}
}

void CreateCanonicalFilename( char *dest, const char *source, int maxLength ) {
	char ch;

	do {
		do {
			do {
				ch = *source++;
			} while ( ch == '\\' );
		} while ( ch == '/' );

		for ( ;; ) {
			if ( (unsigned char)ch < ' ' ) {
				goto next;
			}
			*dest++ = (char)I_tolower( ch );
			maxLength--;
			if ( maxLength == 0 ) {
				Com_Error( ERR_DROP,
						   "\x15" "Filename '%s' exceeds maximum length of %d",
						   source, maxLength );
			}
			if ( ch == '\\' ) {
				goto next;
			}

			ch = *source++;
			if ( ch == '/' ) {
				ch = '\\';
			}
		}
next:
		;
	} while ( ch );

	*dest = '\0';
}

unsigned short Scr_CreateCanonicalFilename( const char *filename ) {
	char canonical[SCR_STRING_CANONICAL_LIMIT];

	CreateCanonicalFilename( canonical, filename, SCR_STRING_CANONICAL_LIMIT );
	return SL_GetString_( canonical, 0, 7 );
}

#ifndef __cplusplus
scrStringEntry_t *GetRefString__FUs( unsigned short handle ) {
	return GetRefString( handle );
}
#endif

#ifndef __cplusplus
void CreateCanonicalFilename__FPcPCci( char *dest, const char *source, int maxLength ) {
	CreateCanonicalFilename( dest, source, maxLength );
}
#endif
