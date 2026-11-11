/*
 * Copyright (C) 1990, RSA Data Security, Inc. All rights reserved.
 *
 * License to copy and use this software is granted provided that it is identified as the "RSA Data
 * Security, Inc. MD5 Message-Digest Algorithm" in all material mentioning or referencing this software
 * or this function. RSA Data Security, Inc. makes no representations concerning either the
 * merchantability of this software or the suitability of this software for any particular purpose.
 * It is provided "as is" without express or implied warranty of any kind.
 */

/* typedef a 32 bit type */
typedef unsigned long int UINT4;

/* Data structure for MD5 (Message-Digest) computation */
typedef struct {
	UINT4 i[2];                   /* number of _bits_ handled mod 2^64 */
	UINT4 buf[4];                 /* scratch buffer */
	unsigned char in[64];         /* input buffer */
	unsigned char digest[16];     /* actual digest after MD5Final call */
} MD5_CTX;

void MD5Init( MD5_CTX *mdContext, unsigned long pseudoRandomNumber );
void MD5Update( MD5_CTX *mdContext, unsigned char *inBuf, unsigned int inLen );
void MD5Final( MD5_CTX *mdContext );

static unsigned char PADDING[64] = {
	0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/* F, G, H and I are basic MD5 functions */
#define F( x, y, z ) ( ( ( x ) & ( y ) ) | ( ( ~x ) & ( z ) ) )
#define G( x, y, z ) ( ( ( x ) & ( z ) ) | ( ( y ) & ( ~z ) ) )
#define H( x, y, z ) ( ( x ) ^ ( y ) ^ ( z ) )
#define I( x, y, z ) ( ( y ) ^ ( ( x ) | ( ~z ) ) )

/* ROTATE_LEFT rotates x left n bits */
#define ROTATE_LEFT( x, n ) ( ( ( x ) << ( n ) ) | ( ( x ) >> ( 32 - ( n ) ) ) )

/* FF, GG, HH, and II transformations for rounds 1, 2, 3, and 4 */
/* Rotation is separate from addition to prevent recomputation */
#define FF( a, b, c, d, x, s, ac ) \
	{ ( a ) += F( ( b ), ( c ), ( d ) ) + ( x ) + (UINT4)( ac ); \
	  ( a ) = ROTATE_LEFT( ( a ), ( s ) ); \
	  ( a ) += ( b ); \
	}
#define GG( a, b, c, d, x, s, ac ) \
	{ ( a ) += G( ( b ), ( c ), ( d ) ) + ( x ) + (UINT4)( ac ); \
	  ( a ) = ROTATE_LEFT( ( a ), ( s ) ); \
	  ( a ) += ( b ); \
	}
#define HH( a, b, c, d, x, s, ac ) \
	{ ( a ) += H( ( b ), ( c ), ( d ) ) + ( x ) + (UINT4)( ac ); \
	  ( a ) = ROTATE_LEFT( ( a ), ( s ) ); \
	  ( a ) += ( b ); \
	}
#define II( a, b, c, d, x, s, ac ) \
	{ ( a ) += I( ( b ), ( c ), ( d ) ) + ( x ) + (UINT4)( ac ); \
	  ( a ) = ROTATE_LEFT( ( a ), ( s ) ); \
	  ( a ) += ( b ); \
	}

static void Transform( UINT4 *buf, UINT4 *in ) {
	UINT4 a = buf[0], b = buf[1], c = buf[2], d = buf[3];

	/* Round 1 */
#define S11 7
#define S12 12
#define S13 17
#define S14 22
	FF( a, b, c, d, in[ 0], S11, 3614090360u );
	FF( d, a, b, c, in[ 1], S12, 3905402710u );
	FF( c, d, a, b, in[ 2], S13,  606105819u );
	FF( b, c, d, a, in[ 3], S14, 3250441966u );
	FF( a, b, c, d, in[ 4], S11, 4118548399u );
	FF( d, a, b, c, in[ 5], S12, 1200080426u );
	FF( c, d, a, b, in[ 6], S13, 2821735955u );
	FF( b, c, d, a, in[ 7], S14, 4249261313u );
	FF( a, b, c, d, in[ 8], S11, 1770035416u );
	FF( d, a, b, c, in[ 9], S12, 2336552879u );
	FF( c, d, a, b, in[10], S13, 4294925233u );
	FF( b, c, d, a, in[11], S14, 2304563134u );
	FF( a, b, c, d, in[12], S11, 1804603682u );
	FF( d, a, b, c, in[13], S12, 4254626195u );
	FF( c, d, a, b, in[14], S13, 2792965006u );
	FF( b, c, d, a, in[15], S14, 1236535329u );

	/* Round 2 */
#define S21 5
#define S22 9
#define S23 14
#define S24 20
	GG( a, b, c, d, in[ 1], S21, 4129170786u );
	GG( d, a, b, c, in[ 6], S22, 3225465664u );
	GG( c, d, a, b, in[11], S23,  643717713u );
	GG( b, c, d, a, in[ 0], S24, 3921069994u );
	GG( a, b, c, d, in[ 5], S21, 3593408605u );
	GG( d, a, b, c, in[10], S22,   38016083u );
	GG( c, d, a, b, in[15], S23, 3634488961u );
	GG( b, c, d, a, in[ 4], S24, 3889429448u );
	GG( a, b, c, d, in[ 9], S21,  568446438u );
	GG( d, a, b, c, in[14], S22, 3275163606u );
	GG( c, d, a, b, in[ 3], S23, 4107603335u );
	GG( b, c, d, a, in[ 8], S24, 1163531501u );
	GG( a, b, c, d, in[13], S21, 2850285829u );
	GG( d, a, b, c, in[ 2], S22, 4243563512u );
	GG( c, d, a, b, in[ 7], S23, 1735328473u );
	GG( b, c, d, a, in[12], S24, 2368359562u );

	/* Round 3 */
#define S31 4
#define S32 11
#define S33 16
#define S34 23
	HH( a, b, c, d, in[ 5], S31, 4294588738u );
	HH( d, a, b, c, in[ 8], S32, 2272392833u );
	HH( c, d, a, b, in[11], S33, 1839030562u );
	HH( b, c, d, a, in[14], S34, 4259657740u );
	HH( a, b, c, d, in[ 1], S31, 2763975236u );
	HH( d, a, b, c, in[ 4], S32, 1272893353u );
	HH( c, d, a, b, in[ 7], S33, 4139469664u );
	HH( b, c, d, a, in[10], S34, 3200236656u );
	HH( a, b, c, d, in[13], S31,  681279174u );
	HH( d, a, b, c, in[ 0], S32, 3936430074u );
	HH( c, d, a, b, in[ 3], S33, 3572445317u );
	HH( b, c, d, a, in[ 6], S34,   76029189u );
	HH( a, b, c, d, in[ 9], S31, 3654602809u );
	HH( d, a, b, c, in[12], S32, 3873151461u );
	HH( c, d, a, b, in[15], S33,  530742520u );
	HH( b, c, d, a, in[ 2], S34, 3299628645u );

	/* Round 4 */
#define S41 6
#define S42 10
#define S43 15
#define S44 21
	II( a, b, c, d, in[ 0], S41, 4096336452u );
	II( d, a, b, c, in[ 7], S42, 1126891415u );
	II( c, d, a, b, in[14], S43, 2878612391u );
	II( b, c, d, a, in[ 5], S44, 4237533241u );
	II( a, b, c, d, in[12], S41, 1700485571u );
	II( d, a, b, c, in[ 3], S42, 2399980690u );
	II( c, d, a, b, in[10], S43, 4293915773u );
	II( b, c, d, a, in[ 1], S44, 2240044497u );
	II( a, b, c, d, in[ 8], S41, 1873313359u );
	II( d, a, b, c, in[15], S42, 4264355552u );
	II( c, d, a, b, in[ 6], S43, 2734768916u );
	II( b, c, d, a, in[13], S44, 1309151649u );
	II( a, b, c, d, in[ 4], S41, 4149444226u );
	II( d, a, b, c, in[11], S42, 3174756917u );
	II( c, d, a, b, in[ 2], S43,  718787259u );
	II( b, c, d, a, in[ 9], S44, 3951481745u );

	buf[0] += a;
	buf[1] += b;
	buf[2] += c;
	buf[3] += d;
}

/* The routine MD5Init initializes the message-digest context mdContext. All fields are set to zero.
   CoD's version mixes a seed into the four chaining values. */
void MD5Init( MD5_CTX *mdContext, unsigned long pseudoRandomNumber ) {
	mdContext->i[0] = mdContext->i[1] = (UINT4)0;

	/* Load magic initialization constants. */
	mdContext->buf[0] = (UINT4)0x67452301 + ( pseudoRandomNumber * 11 );
	mdContext->buf[1] = (UINT4)0xefcdab89 + ( pseudoRandomNumber * 71 );
	mdContext->buf[2] = (UINT4)0x98badcfe + ( pseudoRandomNumber * 37 );
	mdContext->buf[3] = (UINT4)0x10325476 + ( pseudoRandomNumber * 97 );
}

/* The routine MD5Update updates the message-digest context to account for the presence of each of the
   characters inBuf[0..inLen-1] in the message whose digest is being computed. */
void MD5Update( MD5_CTX *mdContext, unsigned char *inBuf, unsigned int inLen ) {
	UINT4 in[16];
	int mdi;
	unsigned int i, ii;

	/* compute number of bytes mod 64 */
	mdi = (int)( ( mdContext->i[0] >> 3 ) & 0x3F );

	/* update number of bits */
	if ( ( mdContext->i[0] + ( (UINT4)inLen << 3 ) ) < mdContext->i[0] ) {
		mdContext->i[1]++;
	}
	mdContext->i[0] += ( (UINT4)inLen << 3 );
	mdContext->i[1] += ( (UINT4)inLen >> 29 );

	while ( inLen-- ) {
		/* add new character to buffer, increment mdi */
		mdContext->in[mdi++] = *inBuf++;

		/* transform if necessary */
		if ( mdi == 0x40 ) {
			for ( i = 0, ii = 0; i < 16; i++, ii += 4 ) {
				in[i] = ( ( (UINT4)mdContext->in[ii + 3] ) << 24 ) |
						( ( (UINT4)mdContext->in[ii + 2] ) << 16 ) |
						( ( (UINT4)mdContext->in[ii + 1] ) << 8 ) |
						( (UINT4)mdContext->in[ii] );
			}
			Transform( mdContext->buf, in );
			mdi = 0;
		}
	}
}

/* The routine MD5Final terminates the message-digest computation and ends with the desired message
   digest in mdContext->digest[0...15]. */
void MD5Final( MD5_CTX *mdContext ) {
	UINT4 in[16];
	int mdi;
	unsigned int i, ii;
	unsigned int padLen;

	/* save number of bits */
	in[14] = mdContext->i[0];
	in[15] = mdContext->i[1];

	/* compute number of bytes mod 64 */
	mdi = (int)( ( mdContext->i[0] >> 3 ) & 0x3F );

	padLen = ( mdi < 56 ) ? ( 56 - mdi ) : ( 120 - mdi );
	MD5Update( mdContext, PADDING, padLen );

	/* append length in bits and transform */
	for ( i = 0, ii = 0; i < 14; i++, ii += 4 ) {
		in[i] = ( ( (UINT4)mdContext->in[ii + 3] ) << 24 ) |
				( ( (UINT4)mdContext->in[ii + 2] ) << 16 ) |
				( ( (UINT4)mdContext->in[ii + 1] ) << 8 ) |
				( (UINT4)mdContext->in[ii] );
	}
	Transform( mdContext->buf, in );

	/* store buffer in digest */
	for ( i = 0, ii = 0; i < 4; i++, ii += 4 ) {
		mdContext->digest[ii] = (unsigned char)( mdContext->buf[i] & 0xFF );
		mdContext->digest[ii + 1] = (unsigned char)( ( mdContext->buf[i] >> 8 ) & 0xFF );
		mdContext->digest[ii + 2] = (unsigned char)( ( mdContext->buf[i] >> 16 ) & 0xFF );
		mdContext->digest[ii + 3] = (unsigned char)( ( mdContext->buf[i] >> 24 ) & 0xFF );
	}
}
