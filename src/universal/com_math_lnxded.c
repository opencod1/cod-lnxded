#include "q_shared.h"

#include <math.h>

void MatrixTransformVector( const vec3_t in, float m[9], vec3_t out );
void MatrixTranspose( const float in[9], float out[9] );
void YawVectors( float yaw, vec3_t forward, vec3_t right );
void ProjectPointOnPlane( vec3_t dst, const vec3_t p, const vec3_t normal );
float vectopitch( const vec3_t vec );
LNXDED_GAME_LOCAL void SinCos_double( double radians, double *sinOut, double *cosOut );
void QuatMultiply( const float in1[4], const float in2[4], float out[4] );

void ProjectPointOnPlane( vec3_t dst, const vec3_t p, const vec3_t normal ) {
	float d, inv_denom;
	vec3_t n;

	inv_denom = 1.0f / DotProduct( normal, normal );
	d = DotProduct( normal, p ) * inv_denom;
	n[0] = normal[0] * inv_denom;
	n[1] = normal[1] * inv_denom;
	n[2] = normal[2] * inv_denom;
	dst[0] = p[0] - d * n[0];
	dst[1] = p[1] - d * n[1];
	dst[2] = p[2] - d * n[2];
}

float AngleEigenTrace( float degrees ) {
	double s = sin( degrees * ( M_PI * 2 / 360 ) );

	return (float)( s * s );
}

float AngleNormalize360Accurate( float angle ) {
	if ( angle < 0.0f ) {
		do {
			angle += 360.0f;
		} while ( angle < 0.0f );
	} else {
		while ( angle >= 360.0f ) {
			angle -= 360.0f;
		}
	}
	return angle;
}

float AngleNormalize180Accurate( float angle ) {
	if ( angle <= -180.0f ) {
		do {
			angle += 360.0f;
		} while ( angle <= -180.0f );
		return angle;
	}
	while ( angle > 180.0f ) {
		angle -= 360.0f;
	}
	return angle;
}

float Q_rint( float in ) {
	return floor( in + 0.5f );
}

float ColorNormalize( const vec3_t in, vec3_t out ) {
	float max, inv;

	max = in[0];
	if ( in[1] > max ) {
		max = in[1];
	}
	if ( in[2] > max ) {
		max = in[2];
	}

	if ( max == 0.0f ) {
		out[0] = out[1] = out[2] = 1.0f;
		return 0.0f;
	}

	inv = 1.0f / max;
	out[0] = in[0] * inv;
	out[1] = in[1] * inv;
	out[2] = in[2] * inv;
	return max;
}

void CrossProductUp( const vec3_t in, vec3_t out ) {
	out[0] = in[1];
	out[1] = -in[0];
	out[2] = 0;
}

void DObjSkelMatrixTransformVector43( const vec3_t in, const float m[16], vec3_t out ) {
	out[0] = in[0] * m[0] + in[1] * m[4] + in[2] * m[8] + m[12];
	out[1] = in[0] * m[1] + in[1] * m[5] + in[2] * m[9] + m[13];
	out[2] = in[0] * m[2] + in[1] * m[6] + in[2] * m[10] + m[14];
}

void MatrixInverseOrthogonal43( const float in[12], float out[12] ) {
	vec3_t t;

	MatrixTranspose( in, out );
	VectorSubtract( vec3_origin, in + 9, t );
	MatrixTransformVector( t, out, out + 9 );
}

void MatrixTransformVector( const vec3_t in, float m[9], vec3_t out ) {
	// out = m^T . in, no translation
	out[0] = in[0] * m[0] + in[1] * m[3] + in[2] * m[6];
	out[1] = in[0] * m[1] + in[1] * m[4] + in[2] * m[7];
	out[2] = in[0] * m[2] + in[1] * m[5] + in[2] * m[8];
}

void MatrixTransformVector43Equals( vec3_t v, const float m[12] ) {
	float x, y;

	x    = v[0] * m[0] + v[1] * m[3] + v[2] * m[6] + m[9];
	y    = v[0] * m[1] + v[1] * m[4] + v[2] * m[7] + m[10];
	v[2] = v[0] * m[2] + v[1] * m[5] + v[2] * m[8] + m[11];
	v[0] = x;
	v[1] = y;
}

void PitchToQuaternion( float degrees, float q[4] ) {
	float angle;

	angle = degrees * ( M_PI / 360.0f );
	q[0] = 0;
	q[2] = 0;
	SinCos( angle, &q[1], &q[3] );
}

void YawToQuaternion( float degrees, float q[4] ) {
	float angle;

	angle = degrees * ( M_PI / 360.0f );
	q[0] = 0;
	q[1] = 0;
	SinCos( angle, &q[2], &q[3] );
}

void RollToQuaternion( float degrees, float q[4] ) {
	float angle;

	angle = degrees * ( M_PI / 360.0f );
	q[1] = 0;
	q[2] = 0;
	SinCos( angle, &q[0], &q[3] );
}

float QuatEigenTrace( const float q[4] ) {
	float xx, yy, zz, len2;

	xx = q[0] * q[0];
	yy = q[1] * q[1];
	zz = q[2] * q[2];
	len2 = xx + yy + zz + q[3] * q[3];

	if ( len2 != 0.0f ) {
		len2 = 1.0f / len2;
		xx *= len2;
		yy *= len2;
		zz *= len2;
		return xx + yy + zz;
	}

	return 0.0f;
}

void QuatInverse( const float in[4], float out[4] ) {
	out[0] = -in[0];
	out[1] = -in[1];
	out[2] = -in[2];
	out[3] =  in[3];
}

void Vec10Copy( const float in[10], float out[10] ) {
	out[0] = in[0];
	out[1] = in[1];
	out[2] = in[2];
	out[3] = in[3];
	out[4] = in[4];
	out[5] = in[5];
	out[6] = in[6];
	out[7] = in[7];
	out[8] = in[8];
	out[9] = in[9];
}

void VectorAngleMultiply( vec3_t v, float degrees ) {
	float angle, s, c, x;

	angle = degrees * ( M_PI * 2 / 360 );
	SinCos( angle, &s, &c );

	x = v[0] * c - v[1] * s;
	v[1] = v[1] * c + v[0] * s;
	v[0] = x;
}

int VectorCompareEpsilon( const vec3_t v1, const vec3_t v2 ) {
	int i;

	for ( i = 0 ; i < 3 ; i++ ) {
		if ( (float)( v1[i] - v2[i] ) * (float)( v1[i] - v2[i] ) > 0.0000010000001f ) {
			return 0;
		}
	}
	return 1;
}

vec_t VectorDistance( const vec3_t p1, const vec3_t p2 ) {
	vec3_t v;

	VectorSubtract( p2, p1, v );

	return (vec_t)sqrt( v[0] * v[0] + v[1] * v[1] + v[2] * v[2] );
}

vec_t VectorDistance2D( const vec3_t p1, const vec3_t p2 ) {
	float d[2];

	d[0] = p2[0] - p1[0];
	d[1] = p2[1] - p1[1];

	return (vec_t)sqrt( d[0] * d[0] + d[1] * d[1] );
}

vec_t VectorDistanceSquared( const vec3_t p1, const vec3_t p2 ) {
	vec3_t v;

	VectorSubtract( p2, p1, v );

	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
}

vec_t VectorDistanceSquared2D( const vec3_t p1, const vec3_t p2 ) {
	float d[2];

	d[0] = p2[0] - p1[0];
	d[1] = p2[1] - p1[1];

	return d[0] * d[0] + d[1] * d[1];
}

vec_t VectorNormalize4D( vec4_t v ) {
	float length, ilength;

	length = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
	length = (float)sqrt( length );

	if ( length != 0.0f ) {
		ilength = 1.0f / length;
		v[0] *= ilength;
		v[1] *= ilength;
		v[2] *= ilength;
		v[3] *= ilength;
	}

	return length;
}

void VectorPolar( vec3_t out, float radius, float angle ) {
	float s1, c1, s2, c2;

	SinCos( angle, &s1, &c1 );
	SinCos( angle, &s2, &c2 );

	out[0] = radius * c1 * c2;
	out[1] = radius * s1 * c2;
	out[2] = radius * s2;
}

void VectorRotateAnglesAroundPoint( const vec3_t point, const vec3_t angles, const vec3_t pivot, vec3_t out ) {
	vec3_t rel, res;

	VectorSubtract( point, pivot, rel );
	VectorRotateAngles( rel, angles, res );
	VectorAdd( res, pivot, out );
}

void VectorSnap( vec3_t v ) {
	v[0] = floor( v[0] + 0.5f );
	v[1] = floor( v[1] + 0.5f );
	v[2] = floor( v[2] + 0.5f );
}

void vectosignedangles( const vec3_t value1, vec3_t angles ) {
	float forward;
	float yaw, pitch;

	if ( value1[1] == 0.0f && value1[0] == 0.0f ) {
		yaw = 0.0f;
		pitch = ( value1[2] > 0.0f ) ? -90.0f : 90.0f;
	} else {
		yaw = (float)( 180.0 * atan2( value1[1], value1[0] ) / M_PI );

		forward = (float)sqrt( value1[0] * value1[0] + value1[1] * value1[1] );
		pitch = (float)( -180.0 * atan2( value1[2], forward ) / M_PI );
	}

	angles[0] = pitch;
	angles[1] = yaw;
	angles[2] = 0.0f;
}

void _Vector53Copy( const vec3_t in, vec3_t out ) {
	out[0] = in[0];
	out[1] = in[1];
	out[2] = in[2];
}

void _Vector5Scale( const float *in, float scale, float *out ) {
	out[0] = in[0] * scale;
	out[1] = in[1] * scale;
	out[2] = in[2] * scale;
	out[3] = in[3] * scale;
	out[4] = in[4] * scale;
}

void _Vector5Add( const float *a, const float *b, float *out ) {
	out[0] = a[0] + b[0];
	out[1] = a[1] + b[1];
	out[2] = a[2] + b[2];
	out[3] = a[3] + b[3];
	out[4] = a[4] + b[4];
}

void MatrixTransposeTransformVector43( const vec3_t in, const float m[12], vec3_t out ) {
	vec3_t d;

	d[0] = in[0] - m[9];
	d[1] = in[1] - m[10];
	d[2] = in[2] - m[11];
	out[0] = m[0] * d[0] + m[1] * d[1] + m[2] * d[2];
	out[1] = m[3] * d[0] + m[4] * d[1] + m[5] * d[2];
	out[2] = m[6] * d[0] + m[7] * d[1] + m[8] * d[2];
}

float Q_rsqrt( const float number ) {
	long i;
	float x2, y;
	const float threehalfs = 1.5F;

	y = number;
	x2 = y * 0.5F;
	i = *(long *)&y;
	i = 0x5f3759df - ( i >> 1 );
	y = *(float *)&i;
	y = y * ( threehalfs - ( x2 * y * y ) );

	return y;
}

float _VectorLength( const vec3_t v ) {
	return (float)sqrt( v[0] * v[0] + v[1] * v[1] + v[2] * v[2] );
}

void GetPerpendicularViewVector( const vec3_t point, const vec3_t p1, const vec3_t p2, vec3_t up ) {
	vec3_t v1, v2;

	VectorSubtract( point, p1, v1 );
	VectorNormalize( v1 );
	VectorSubtract( point, p2, v2 );
	VectorNormalize( v2 );

	CrossProduct( v1, v2, up );
	VectorNormalize( up );
}

void ProjectPointOntoVector( vec3_t point, vec3_t vStart, vec3_t vEnd, vec3_t vProj ) {
	vec3_t pVec, vec;

	VectorSubtract( point, vStart, pVec );
	VectorSubtract( vEnd, vStart, vec );
	VectorNormalize( vec );
	// project onto the directional vector for this segment
	VectorMA( vStart, DotProduct( pVec, vec ), vec, vProj );
}

void MatrixMultiply( float in1[3][3], float in2[3][3], float out[3][3] ) {
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2];
}

void MatrixMultiplyEquals( const float left[3][3], float inout[3][3] ) {
	float t[2][3];

	t[0][0] = left[0][0] * inout[0][0] + left[0][1] * inout[1][0] + left[0][2] * inout[2][0];
	t[0][1] = left[0][0] * inout[0][1] + left[0][1] * inout[1][1] + left[0][2] * inout[2][1];
	t[0][2] = left[0][0] * inout[0][2] + left[0][1] * inout[1][2] + left[0][2] * inout[2][2];
	t[1][0] = left[1][0] * inout[0][0] + left[1][1] * inout[1][0] + left[1][2] * inout[2][0];
	t[1][1] = left[1][0] * inout[0][1] + left[1][1] * inout[1][1] + left[1][2] * inout[2][1];
	t[1][2] = left[1][0] * inout[0][2] + left[1][1] * inout[1][2] + left[1][2] * inout[2][2];
	inout[2][0] = left[2][0] * inout[0][0] + left[2][1] * inout[1][0] + left[2][2] * inout[2][0];
	inout[2][1] = left[2][0] * inout[0][1] + left[2][1] * inout[1][1] + left[2][2] * inout[2][1];
	inout[2][2] = left[2][0] * inout[0][2] + left[2][1] * inout[1][2] + left[2][2] * inout[2][2];

	inout[0][0] = t[0][0];
	inout[0][1] = t[0][1];
	inout[0][2] = t[0][2];
	inout[1][0] = t[1][0];
	inout[1][1] = t[1][1];
	inout[1][2] = t[1][2];
}

void MatrixMultiply34( const float left[3][4], const float right[3][4], float out[3][4] ) {
	out[0][0] = left[0][0] * right[0][0] + left[0][1] * right[1][0] + left[0][2] * right[2][0];
	out[0][1] = left[0][0] * right[0][1] + left[0][1] * right[1][1] + left[0][2] * right[2][1];
	out[0][2] = left[0][0] * right[0][2] + left[0][1] * right[1][2] + left[0][2] * right[2][2];
	out[0][3] = left[0][0] * right[0][3] + left[0][1] * right[1][3] + left[0][2] * right[2][3] + left[0][3];
	out[1][0] = left[1][0] * right[0][0] + left[1][1] * right[1][0] + left[1][2] * right[2][0];
	out[1][1] = left[1][0] * right[0][1] + left[1][1] * right[1][1] + left[1][2] * right[2][1];
	out[1][2] = left[1][0] * right[0][2] + left[1][1] * right[1][2] + left[1][2] * right[2][2];
	out[1][3] = left[1][0] * right[0][3] + left[1][1] * right[1][3] + left[1][2] * right[2][3] + left[1][3];
	out[2][0] = left[2][0] * right[0][0] + left[2][1] * right[1][0] + left[2][2] * right[2][0];
	out[2][1] = left[2][0] * right[0][1] + left[2][1] * right[1][1] + left[2][2] * right[2][1];
	out[2][2] = left[2][0] * right[0][2] + left[2][1] * right[1][2] + left[2][2] * right[2][2];
	out[2][3] = left[2][0] * right[0][3] + left[2][1] * right[1][3] + left[2][2] * right[2][3] + left[2][3];
}

void MatrixMultiply43( const float in1[4][3], const float in2[4][3], float out[4][3] ) {
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2];
	out[3][0] = in1[3][0] * in2[0][0] + in1[3][1] * in2[1][0] + in1[3][2] * in2[2][0] + in2[3][0];
	out[3][1] = in1[3][0] * in2[0][1] + in1[3][1] * in2[1][1] + in1[3][2] * in2[2][1] + in2[3][1];
	out[3][2] = in1[3][0] * in2[0][2] + in1[3][1] * in2[1][2] + in1[3][2] * in2[2][2] + in2[3][2];
}

void DObjSkelMatrixMultiply43( const float in2[16], float in1[12], float out[12] ) {
	// concatenates in1 (compact 3x4) with in2 (padded 4x4) into the compact 3x4 out
	out[0] = in2[0] * in1[0] + in2[1] * in1[3] + in2[2] * in1[6];
	out[3] = in2[4] * in1[0] + in2[5] * in1[3] + in2[6] * in1[6];
	out[6] = in2[8] * in1[0] + in2[9] * in1[3] + in2[10] * in1[6];
	out[1] = in2[0] * in1[1] + in2[1] * in1[4] + in2[2] * in1[7];
	out[4] = in2[4] * in1[1] + in2[5] * in1[4] + in2[6] * in1[7];
	out[7] = in2[8] * in1[1] + in2[9] * in1[4] + in2[10] * in1[7];
	out[2] = in2[0] * in1[2] + in2[1] * in1[5] + in2[2] * in1[8];
	out[5] = in2[4] * in1[2] + in2[5] * in1[5] + in2[6] * in1[8];
	out[8] = in2[8] * in1[2] + in2[9] * in1[5] + in2[10] * in1[8];
	out[9] = in2[12] * in1[0] + in2[13] * in1[3] + in2[14] * in1[6] + in1[9];
	out[10] = in2[12] * in1[1] + in2[13] * in1[4] + in2[14] * in1[7] + in1[10];
	out[11] = in2[12] * in1[2] + in2[13] * in1[5] + in2[14] * in1[8] + in1[11];
}

void DObjSkel2MatrixMultiply43( const float in2[16], float in1[12], float out[16] ) {
	// same as DObjSkelMatrixMultiply43, but out is a padded 4x4
	out[0] = in2[0] * in1[0] + in2[1] * in1[3] + in2[2] * in1[6];
	out[4] = in2[4] * in1[0] + in2[5] * in1[3] + in2[6] * in1[6];
	out[8] = in2[8] * in1[0] + in2[9] * in1[3] + in2[10] * in1[6];
	out[1] = in2[0] * in1[1] + in2[1] * in1[4] + in2[2] * in1[7];
	out[5] = in2[4] * in1[1] + in2[5] * in1[4] + in2[6] * in1[7];
	out[9] = in2[8] * in1[1] + in2[9] * in1[4] + in2[10] * in1[7];
	out[2] = in2[0] * in1[2] + in2[1] * in1[5] + in2[2] * in1[8];
	out[6] = in2[4] * in1[2] + in2[5] * in1[5] + in2[6] * in1[8];
	out[10] = in2[8] * in1[2] + in2[9] * in1[5] + in2[10] * in1[8];
	out[3] = 0.0f;
	out[7] = 0.0f;
	out[11] = 0.0f;
	out[12] = in2[12] * in1[0] + in2[13] * in1[3] + in2[14] * in1[6] + in1[9];
	out[13] = in2[12] * in1[1] + in2[13] * in1[4] + in2[14] * in1[7] + in1[10];
	out[14] = in2[12] * in1[2] + in2[13] * in1[5] + in2[14] * in1[8] + in1[11];
	out[15] = 1.0f;
}

void MatrixInverse( const float in[9], float out[9] ) {
	float inv;

	inv = ( in[0] * ( in[8] * in[4] - in[7] * in[5] ) - ( in[8] * in[1] - in[7] * in[2] ) * in[3] + ( in[5] * in[1] - in[2] * in[4] ) * in[6] );
	inv = 1.0f / inv;

	out[0] = ( in[8] * in[4] - in[7] * in[5] ) * inv;
	out[1] = -( in[8] * in[1] - in[7] * in[2] ) * inv;
	out[2] = ( in[5] * in[1] - in[4] * in[2] ) * inv;
	out[3] = -( in[8] * in[3] - in[6] * in[5] ) * inv;
	out[4] = ( in[8] * in[0] - in[6] * in[2] ) * inv;
	out[5] = -( in[5] * in[0] - in[3] * in[2] ) * inv;
	out[6] = ( in[7] * in[3] - in[6] * in[4] ) * inv;
	out[7] = -( in[7] * in[0] - in[6] * in[1] ) * inv;
	out[8] = ( in[4] * in[0] - in[3] * in[1] ) * inv;
}

void MatrixInverse44( const float in[16], float out[16] ) {
	float tmp[12];   /* pairs */
	float src[16];   /* transposed source */
	float det;
	int i;

	for ( i = 0; i < 4; i++ ) {
		src[i]      = in[i * 4];
		src[i + 4]  = in[i * 4 + 1];
		src[i + 8]  = in[i * 4 + 2];
		src[i + 12] = in[i * 4 + 3];
	}

	tmp[0] = src[10] * src[15];
	tmp[1] = src[11] * src[14];
	tmp[2] = src[9] * src[15];
	tmp[3] = src[11] * src[13];
	tmp[4] = src[9] * src[14];
	tmp[5] = src[10] * src[13];
	tmp[6] = src[8] * src[15];
	tmp[7] = src[11] * src[12];
	tmp[8] = src[8] * src[14];
	tmp[9] = src[10] * src[12];
	tmp[10] = src[8] * src[13];
	tmp[11] = src[9] * src[12];
	out[0]  = tmp[0] * src[5] + tmp[3] * src[6] + tmp[4] * src[7];
	out[0] -= tmp[1] * src[5] + tmp[2] * src[6] + tmp[5] * src[7];
	out[1]  = tmp[1] * src[4] + tmp[6] * src[6] + tmp[9] * src[7];
	out[1] -= tmp[0] * src[4] + tmp[7] * src[6] + tmp[8] * src[7];
	out[2]  = tmp[2] * src[4] + tmp[7] * src[5] + tmp[10] * src[7];
	out[2] -= tmp[3] * src[4] + tmp[6] * src[5] + tmp[11] * src[7];
	out[3]  = tmp[5] * src[4] + tmp[8] * src[5] + tmp[11] * src[6];
	out[3] -= tmp[4] * src[4] + tmp[9] * src[5] + tmp[10] * src[6];
	out[4]  = tmp[1] * src[1] + tmp[2] * src[2] + tmp[5] * src[3];
	out[4] -= tmp[0] * src[1] + tmp[3] * src[2] + tmp[4] * src[3];
	out[5]  = tmp[0] * src[0] + tmp[7] * src[2] + tmp[8] * src[3];
	out[5] -= tmp[1] * src[0] + tmp[6] * src[2] + tmp[9] * src[3];
	out[6]  = tmp[3] * src[0] + tmp[6] * src[1] + tmp[11] * src[3];
	out[6] -= tmp[2] * src[0] + tmp[7] * src[1] + tmp[10] * src[3];
	out[7]  = tmp[4] * src[0] + tmp[9] * src[1] + tmp[10] * src[2];
	out[7] -= tmp[5] * src[0] + tmp[8] * src[1] + tmp[11] * src[2];

	tmp[0] = src[2] * src[7];
	tmp[1] = src[3] * src[6];
	tmp[2] = src[1] * src[7];
	tmp[3] = src[3] * src[5];
	tmp[4] = src[1] * src[6];
	tmp[5] = src[2] * src[5];
	tmp[6] = src[0] * src[7];
	tmp[7] = src[3] * src[4];
	tmp[8] = src[0] * src[6];
	tmp[9] = src[2] * src[4];
	tmp[10] = src[0] * src[5];
	tmp[11] = src[1] * src[4];
	out[8]  = tmp[0] * src[13] + tmp[3] * src[14] + tmp[4] * src[15];
	out[8] -= tmp[1] * src[13] + tmp[2] * src[14] + tmp[5] * src[15];
	out[9]  = tmp[1] * src[12] + tmp[6] * src[14] + tmp[9] * src[15];
	out[9] -= tmp[0] * src[12] + tmp[7] * src[14] + tmp[8] * src[15];
	out[10] = tmp[2] * src[12] + tmp[7] * src[13] + tmp[10] * src[15];
	out[10]-= tmp[3] * src[12] + tmp[6] * src[13] + tmp[11] * src[15];
	out[11] = tmp[5] * src[12] + tmp[8] * src[13] + tmp[11] * src[14];
	out[11]-= tmp[4] * src[12] + tmp[9] * src[13] + tmp[10] * src[14];
	out[12] = tmp[2] * src[10] + tmp[5] * src[11] + tmp[1] * src[9];
	out[12]-= tmp[4] * src[11] + tmp[0] * src[9] + tmp[3] * src[10];
	out[13] = tmp[8] * src[11] + tmp[0] * src[8] + tmp[7] * src[10];
	out[13]-= tmp[6] * src[10] + tmp[9] * src[11] + tmp[1] * src[8];
	out[14] = tmp[6] * src[9] + tmp[11] * src[11] + tmp[3] * src[8];
	out[14]-= tmp[10] * src[11] + tmp[2] * src[8] + tmp[7] * src[9];
	out[15] = tmp[10] * src[10] + tmp[4] * src[8] + tmp[9] * src[9];
	out[15]-= tmp[8] * src[9] + tmp[11] * src[10] + tmp[5] * src[8];

	det = src[0] * out[0] + src[1] * out[1] + src[2] * out[2] + src[3] * out[3];
	goto inverseReciprocal;
inverseReciprocal:
	det = 1 / det;
	for ( i = 0; i < 16; i++ ) {
		out[i] *= det;
	}
}

void ConvertQuatToMat( float quatAndMatrix[9] ) {
	float s, xs, ys;
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;

	xx = quatAndMatrix[0] * quatAndMatrix[0];
	yy = quatAndMatrix[1] * quatAndMatrix[1];
	zz = quatAndMatrix[2] * quatAndMatrix[2];
	s = xx + yy + zz + quatAndMatrix[3] * quatAndMatrix[3];

	if ( s != 0.0f ) {
		s = 2.0f / s;

		xx *= s;
		yy *= s;
		zz *= s;

		xs = quatAndMatrix[0] * s;
		xy = xs * quatAndMatrix[1];
		xz = xs * quatAndMatrix[2];
		xw = xs * quatAndMatrix[3];

		ys = quatAndMatrix[1] * s;
		yz = ys * quatAndMatrix[2];
		yw = ys * quatAndMatrix[3];

		zw = quatAndMatrix[3] * quatAndMatrix[2] * s;

		quatAndMatrix[0] = 1.0f - ( yy + zz );
		quatAndMatrix[1] = xy + zw;
		quatAndMatrix[2] = xz - yw;
		quatAndMatrix[3] = xy - zw;
		quatAndMatrix[4] = 1.0f - ( xx + zz );
		quatAndMatrix[5] = yz + xw;
		quatAndMatrix[6] = xz + yw;
		quatAndMatrix[7] = yz - xw;
		quatAndMatrix[8] = 1.0f - ( xx + yy );
	} else {
		quatAndMatrix[0] = 1.0f;
		quatAndMatrix[1] = 0.0f;
		quatAndMatrix[2] = 0.0f;
		quatAndMatrix[3] = 0.0f;
		quatAndMatrix[4] = 1.0f;
		quatAndMatrix[5] = 0.0f;
		quatAndMatrix[6] = 0.0f;
		quatAndMatrix[7] = 0.0f;
		quatAndMatrix[8] = 1.0f;
	}
}

float QuatRatioEigenTrace( const float a[4], const float b[4] ) {
	float conj[4], delta[4];

	QuatInverse( b, conj );
	QuatMultiply( a, conj, delta );

	return QuatEigenTrace( delta );
}

void AxisToAngles( const vec3_t axis[3], vec3_t angles ) {
	vec3_t right;
	float s, c, t, roll, angle;

	// first get the pitch and yaw from the forward vector
	vectoangles( axis[0], angles );

	// now get the roll from the right vector, reverse-rotated by yaw then pitch
	VectorCopy( axis[1], right );

	angle = -angles[1] * M_PI / 180.0;
	SinCos( angle, &s, &c );
	t        = c * right[0] - s * right[1];
	right[1] = s * right[0] + c * right[1];

	angle = -angles[0] * M_PI / 180.0;
	SinCos( angle, &s, &c );
	right[0] = s * right[2] + c * t;
	right[2] = c * right[2] - s * t;

	roll = vectosignedpitch( right );
	if ( right[1] < 0.0f ) {
		angles[2] = ( roll < 0.0f ? 180.0f : -180.0f ) + roll;
	} else {
		angles[2] = -roll;
	}
}

void Axis4ToAngles( const float matrix[3][4], vec3_t angles ) {
	vec3_t right;
	float s, c, t, roll, angle;

	// first get the pitch and yaw from the forward vector
	vectoangles( matrix[0], angles );

	// now get the roll from the right vector, reverse-rotated by yaw then pitch
	VectorCopy( matrix[1], right );

	angle = -angles[1] * M_PI / 180.0;
	SinCos( angle, &s, &c );
	t        = c * right[0] - s * right[1];
	right[1] = s * right[0] + c * right[1];

	angle = -angles[0] * M_PI / 180.0;
	SinCos( angle, &s, &c );
	right[0] = s * right[2] + c * t;
	right[2] = c * right[2] - s * t;

	roll = vectosignedpitch( right );
	if ( right[1] < 0.0f ) {
		angles[2] = ( roll < 0.0f ? 180.0f : -180.0f ) + roll;
	} else {
		angles[2] = -roll;
	}
}

void AxisToSignedAngles( const vec3_t axis[3], vec3_t angles ) {
	vec3_t right;
	float s, c, t, roll, angle;

	// first get the pitch and yaw from the forward vector
	vectoanglessigned( axis[0], angles );

	// now get the roll from the right vector, reverse-rotated by yaw then pitch
	VectorCopy( axis[1], right );

	angle = -angles[1] * M_PI / 180.0;
	SinCos( angle, &s, &c );
	t        = c * right[0] - s * right[1];
	right[1] = s * right[0] + c * right[1];

	angle = -angles[0] * M_PI / 180.0;
	SinCos( angle, &s, &c );
	right[0] = s * right[2] + c * t;
	right[2] = c * right[2] - s * t;

	roll = vectosignedpitch( right );
	if ( right[1] < 0.0f ) {
		angles[2] = ( roll < 0.0f ? 180.0f : -180.0f ) + roll;
	} else {
		angles[2] = -roll;
	}
}

qboolean PlaneFromPoints( vec4_t plane, const vec3_t a, const vec3_t b, const vec3_t c ) {
	vec3_t d1, d2;

	VectorSubtract( b, a, d1 );
	VectorSubtract( c, a, d2 );
	CrossProduct( d2, d1, plane );

	if ( VectorNormalize( plane ) == 0 ) {
		return qfalse;
	}

	plane[3] = DotProduct( a, plane );
	return qtrue;
}

void VectorRotateAngles( const vec3_t in, const vec3_t angles, vec3_t out ) {
	vec3_t r, v;
	int pair[3][2];
	double rad, s, c;
	int i;

	VectorCopy( in, v );
	VectorCopy( v, r );

	pair[0][0] = 1;
	pair[0][1] = 2;
	pair[1][0] = 2;
	pair[1][1] = 0;
	pair[2][0] = 0;
	pair[2][1] = 1;

	for ( i = 0 ; i < 3 ; i++ ) {
		if ( angles[i] != 0.0f ) {
			rad = angles[i] * M_PI / 180.0;
			s = sin( rad );
			c = cos( rad );
			r[pair[i][0]] = v[pair[i][0]] * c - v[pair[i][1]] * s;
			r[pair[i][1]] = v[pair[i][0]] * s + v[pair[i][1]] * c;
		}
		VectorCopy( r, v );
	}

	VectorCopy( r, out );
}

float RoundFloat( float value, int places ) {
	double integral, frac;

	integral = pow( 10.0, (double)places ) * value;
	frac = modf( integral, &integral );

	if ( frac >= 0.5 ) {
		integral += 1.0;
	} else if ( frac <= -0.5 ) {
		integral += -1.0;
	}

	return (float)( pow( 0.1, (double)places ) * integral );
}

float PitchForYawOnNormal( float yawDegrees, const vec3_t vec ) {
	vec3_t flatForward, projected;

	YawVectors( yawDegrees, flatForward, NULL );

	ProjectPointOnPlane( projected, flatForward, vec );

	return vectopitch( projected );
}
