#include "../qcommon/qcommon.h"

#include <stdlib.h>

#define NOISE_TABLE_SIZE    256
#define NOISE_SEED          1001

#define NOISE_FLOOR( v, i ) { double bias = 0.4999999990686774; __asm fld v __asm fsub bias __asm fistp i }

static float noiseTable[NOISE_TABLE_SIZE];
static int noisePermute[NOISE_TABLE_SIZE];

#define VAL( a )                ( noisePermute[ ( a ) & ( NOISE_TABLE_SIZE - 1 ) ] )
#define INDEX( x, y, z, t )     VAL( x + VAL( y + VAL( z + VAL( t ) ) ) )
#define LERP( a, b, w )         ( ( a ) * ( 1.0f - ( rfloat )( w ) ) + ( b ) * ( rfloat )( w ) )

void Com_NoiseInit( void ) {
	int i;
	int r;

	srand( NOISE_SEED );

	for ( i = 0 ; i < NOISE_TABLE_SIZE ; i++ ) {
		r = rand();
		noiseTable[i] = ( ( rfloat )r * ( 1.0f / 32767.0f ) ) + ( ( rfloat )r * ( 1.0f / 32767.0f ) ) - 1.0;
		noisePermute[i] = ( byte )( ( rand() << 8 ) / 0x8000 );
	}
}

float GetNoiseValue( int x, int y, int z, int t ) {
	int index = INDEX( x, y, z, t );

	return noiseTable[index];
}

double Com_NoiseGet4f( float x, float y, float z, float t ) {
	int i;
	int ix, iy, iz, it;
	float fx, fy, fz;
	rfloat ft;
	float front[4];
	float back[4];
	rfloat fvalue, bvalue;
	float value[2];
	rfloat finalvalue;

	NOISE_FLOOR( x, ix );
	fx = x - ( rfloat )ix;
	NOISE_FLOOR( y, iy );
	fy = y - ( rfloat )iy;
	NOISE_FLOOR( z, iz );
	fz = z - ( rfloat )iz;
	NOISE_FLOOR( t, it );
	ft = t - ( rfloat )it;

	for ( i = 0; i < 2; i++ ) {
		front[0] = GetNoiseValue( ix,     iy,     iz,     it + i );
		front[1] = GetNoiseValue( ix + 1, iy,     iz,     it + i );
		front[2] = GetNoiseValue( ix,     iy + 1, iz,     it + i );
		front[3] = GetNoiseValue( ix + 1, iy + 1, iz,     it + i );

		back[0]  = GetNoiseValue( ix,     iy,     iz + 1, it + i );
		back[1]  = GetNoiseValue( ix + 1, iy,     iz + 1, it + i );
		back[2]  = GetNoiseValue( ix,     iy + 1, iz + 1, it + i );
		back[3]  = GetNoiseValue( ix + 1, iy + 1, iz + 1, it + i );

		fvalue = LERP( LERP( front[0], front[1], fx ), LERP( front[2], front[3], fx ), fy );
		bvalue = LERP( LERP( back[0], back[1], fx ), LERP( back[2], back[3], fx ), fy );

		value[i] = LERP( fvalue, bvalue, fz );
	}

	finalvalue = LERP( value[0], value[1], ft );

	return finalvalue;
}
