#ifdef __cplusplus
extern "C" {
#endif

#include "../qcommon/qcommon.h"

unsigned char MD5_PADDING[64] = { 0x80 };

/*
 * RFC 1321 MD5 core.  F/G/H/I are the four per-round nonlinear mixing
 * functions; FF/GG/HH/II apply one step: a = b + rotl(a + mix + X + T, s).
 * These are #undef'd immediately after MD5Transform.
 */
#define MD5_F(x, y, z) (((x) & (y)) | (~(x) & (z)))
#define MD5_G(x, y, z) (((x) & (z)) | ((y) & ~(z)))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | ~(z)))
#define MD5_ROTL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
#define FF(a, b, c, d, x, s, ac) {(a) += MD5_F ((b), (c), (d)) + (x) + (UINT4)(ac); (a) = MD5_ROTL ((a), (s)); (a) += (b); }
#define GG(a, b, c, d, x, s, ac) {(a) += MD5_G ((b), (c), (d)) + (x) + (UINT4)(ac); (a) = MD5_ROTL ((a), (s)); (a) += (b); }
#define HH(a, b, c, d, x, s, ac) {(a) += MD5_H ((b), (c), (d)) + (x) + (UINT4)(ac); (a) = MD5_ROTL ((a), (s)); (a) += (b); }
#define II(a, b, c, d, x, s, ac) {(a) += MD5_I ((b), (c), (d)) + (x) + (UINT4)(ac); (a) = MD5_ROTL ((a), (s)); (a) += (b); }

typedef unsigned int UINT4;

/* RSA Transform (buf, in): the state words first, then the 16 input words. */
__declspec(noinline) void __cdecl MD5Transform( UINT4 *buf, UINT4 *in )
{
  UINT4 a = buf[0], b = buf[1], c = buf[2], d = buf[3];

  /* Round 1 */
  FF ( a, b, c, d, in[ 0],  7, 0xd76aa478u);
  FF ( d, a, b, c, in[ 1], 12, 0xe8c7b756u);
  FF ( c, d, a, b, in[ 2], 17, 0x242070dbu);
  FF ( b, c, d, a, in[ 3], 22, 0xc1bdceeeu);
  FF ( a, b, c, d, in[ 4],  7, 0xf57c0fafu);
  FF ( d, a, b, c, in[ 5], 12, 0x4787c62au);
  FF ( c, d, a, b, in[ 6], 17, 0xa8304613u);
  FF ( b, c, d, a, in[ 7], 22, 0xfd469501u);
  FF ( a, b, c, d, in[ 8],  7, 0x698098d8u);
  FF ( d, a, b, c, in[ 9], 12, 0x8b44f7afu);
  FF ( c, d, a, b, in[10], 17, 0xffff5bb1u);
  FF ( b, c, d, a, in[11], 22, 0x895cd7beu);
  FF ( a, b, c, d, in[12],  7, 0x6b901122u);
  FF ( d, a, b, c, in[13], 12, 0xfd987193u);
  FF ( c, d, a, b, in[14], 17, 0xa679438eu);
  FF ( b, c, d, a, in[15], 22, 0x49b40821u);

  /* Round 2 */
  GG ( a, b, c, d, in[ 1],  5, 0xf61e2562u);
  GG ( d, a, b, c, in[ 6],  9, 0xc040b340u);
  GG ( c, d, a, b, in[11], 14, 0x265e5a51u);
  GG ( b, c, d, a, in[ 0], 20, 0xe9b6c7aau);
  GG ( a, b, c, d, in[ 5],  5, 0xd62f105du);
  GG ( d, a, b, c, in[10],  9, 0x02441453u);
  GG ( c, d, a, b, in[15], 14, 0xd8a1e681u);
  GG ( b, c, d, a, in[ 4], 20, 0xe7d3fbc8u);
  GG ( a, b, c, d, in[ 9],  5, 0x21e1cde6u);
  GG ( d, a, b, c, in[14],  9, 0xc33707d6u);
  GG ( c, d, a, b, in[ 3], 14, 0xf4d50d87u);
  GG ( b, c, d, a, in[ 8], 20, 0x455a14edu);
  GG ( a, b, c, d, in[13],  5, 0xa9e3e905u);
  GG ( d, a, b, c, in[ 2],  9, 0xfcefa3f8u);
  GG ( c, d, a, b, in[ 7], 14, 0x676f02d9u);
  GG ( b, c, d, a, in[12], 20, 0x8d2a4c8au);

  /* Round 3 */
  HH ( a, b, c, d, in[ 5],  4, 0xfffa3942u);
  HH ( d, a, b, c, in[ 8], 11, 0x8771f681u);
  HH ( c, d, a, b, in[11], 16, 0x6d9d6122u);
  HH ( b, c, d, a, in[14], 23, 0xfde5380cu);
  HH ( a, b, c, d, in[ 1],  4, 0xa4beea44u);
  HH ( d, a, b, c, in[ 4], 11, 0x4bdecfa9u);
  HH ( c, d, a, b, in[ 7], 16, 0xf6bb4b60u);
  HH ( b, c, d, a, in[10], 23, 0xbebfbc70u);
  HH ( a, b, c, d, in[13],  4, 0x289b7ec6u);
  HH ( d, a, b, c, in[ 0], 11, 0xeaa127fau);
  HH ( c, d, a, b, in[ 3], 16, 0xd4ef3085u);
  HH ( b, c, d, a, in[ 6], 23, 0x04881d05u);
  HH ( a, b, c, d, in[ 9],  4, 0xd9d4d039u);
  HH ( d, a, b, c, in[12], 11, 0xe6db99e5u);
  HH ( c, d, a, b, in[15], 16, 0x1fa27cf8u);
  HH ( b, c, d, a, in[ 2], 23, 0xc4ac5665u);

  /* Round 4 */
  II ( a, b, c, d, in[ 0],  6, 0xf4292244u);
  II ( d, a, b, c, in[ 7], 10, 0x432aff97u);
  II ( c, d, a, b, in[14], 15, 0xab9423a7u);
  II ( b, c, d, a, in[ 5], 21, 0xfc93a039u);
  II ( a, b, c, d, in[12],  6, 0x655b59c3u);
  II ( d, a, b, c, in[ 3], 10, 0x8f0ccc92u);
  II ( c, d, a, b, in[10], 15, 0xffeff47du);
  II ( b, c, d, a, in[ 1], 21, 0x85845dd1u);
  II ( a, b, c, d, in[ 8],  6, 0x6fa87e4fu);
  II ( d, a, b, c, in[15], 10, 0xfe2ce6e0u);
  II ( c, d, a, b, in[ 6], 15, 0xa3014314u);
  II ( b, c, d, a, in[13], 21, 0x4e0811a1u);
  II ( a, b, c, d, in[ 4],  6, 0xf7537e82u);
  II ( d, a, b, c, in[11], 10, 0xbd3af235u);
  II ( c, d, a, b, in[ 2], 15, 0x2ad7d2bbu);
  II ( b, c, d, a, in[ 9], 21, 0xeb86d391u);

  buf[0] += a;
  buf[1] += b;
  buf[2] += c;
  buf[3] += d;
}
#undef MD5_F
#undef MD5_G
#undef MD5_H
#undef MD5_I
#undef MD5_ROTL
#undef FF
#undef GG
#undef HH
#undef II

/* RSA Data Security MD5 (1990 md5.c): MD5_CTX and the byte-wise update */
typedef struct {
  UINT4 i[2];                   /* number of _bits_ handled mod 2^64 */
  UINT4 buf[4];                                    /* scratch buffer */
  unsigned char in[64];                              /* input buffer */
  unsigned char digest[16];     /* actual digest after MD5Final call */
} MD5_CTX;

void __cdecl MD5Init( MD5_CTX *mdContext, unsigned long pseudoRandomNumber )
{
  mdContext->i[0] = mdContext->i[1] = (UINT4)0;

  /* Load magic initialization constants. */
  mdContext->buf[0] = (UINT4)0x67452301 + ( pseudoRandomNumber * 11 );
  mdContext->buf[1] = (UINT4)0xefcdab89 + ( pseudoRandomNumber * 71 );
  mdContext->buf[2] = (UINT4)0x98badcfe + ( pseudoRandomNumber * 37 );
  mdContext->buf[3] = (UINT4)0x10325476 + ( pseudoRandomNumber * 97 );
}

void __cdecl MD5Update( unsigned int inLen, MD5_CTX *mdContext, unsigned char *inBuf )
{
  UINT4 in[16];
  int mdi;
  unsigned int i, ii;

  /* compute number of bytes mod 64 */
  mdi = (int)((mdContext->i[0] >> 3) & 0x3F);

  /* update number of bits */
  if ((mdContext->i[0] + ((UINT4)inLen << 3)) < mdContext->i[0])
    mdContext->i[1]++;
  mdContext->i[0] += ((UINT4)inLen << 3);
  mdContext->i[1] += ((UINT4)inLen >> 29);

  while (inLen--) {
    /* add new character to buffer, increment mdi */
    mdContext->in[mdi++] = *inBuf++;

    /* transform if necessary */
    if (mdi == 0x40) {
      for (i = 0, ii = 0; i < 16; i++, ii += 4)
        in[i] = (((UINT4)mdContext->in[ii+3]) << 24) |
                (((UINT4)mdContext->in[ii+2]) << 16) |
                (((UINT4)mdContext->in[ii+1]) << 8) |
                ((UINT4)mdContext->in[ii]);
      MD5Transform (mdContext->buf, in);
      mdi = 0;
    }
  }
}

void __cdecl MD5Final( MD5_CTX *mdContext )
{
  UINT4 in[16];
  int mdi;
  unsigned int i, ii;
  unsigned int padLen;

  /* save number of bits */
  in[14] = mdContext->i[0];
  in[15] = mdContext->i[1];

  /* compute number of bytes mod 64 */
  mdi = (int)((mdContext->i[0] >> 3) & 0x3F);

  padLen = (mdi < 56) ? (56 - mdi) : (120 - mdi);
  MD5Update (padLen, mdContext, MD5_PADDING);

  /* append length in bits and transform */
  for (i = 0, ii = 0; i < 14; i++, ii += 4)
    in[i] = (((UINT4)mdContext->in[ii+3]) << 24) |
            (((UINT4)mdContext->in[ii+2]) << 16) |
            (((UINT4)mdContext->in[ii+1]) << 8) |
            ((UINT4)mdContext->in[ii]);
  MD5Transform (mdContext->buf, in);

  /* store buffer in digest */
  for (i = 0, ii = 0; i < 4; i++, ii += 4) {
    mdContext->digest[ii] = (unsigned char)(mdContext->buf[i] & 0xFF);
    mdContext->digest[ii+1] =
      (unsigned char)((mdContext->buf[i] >> 8) & 0xFF);
    mdContext->digest[ii+2] =
      (unsigned char)((mdContext->buf[i] >> 16) & 0xFF);
    mdContext->digest[ii+3] =
      (unsigned char)((mdContext->buf[i] >> 24) & 0xFF);
  }
}

#ifdef __cplusplus
}
#endif
