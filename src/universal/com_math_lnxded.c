#include "q_shared.h"

#include <math.h>

#ifndef DEG2RAD
#define DEG2RAD( a ) ( ( a ) * ( (float)M_PI / 180.0f ) )
#endif

void MatrixTransformVector( const vec3_t in, const float m[9], vec3_t out );

float AngleEigenTrace( float angle ) {
	float s = (float)sin( angle * 0.0174532925199433 );
	return s * s;
}

float AngleNormalize360Accurate( float angle ) {
	while ( angle < 0 ) {
		angle += 360;
	}
	while ( angle > 360 ) {
		angle -= 360;
	}
	return angle;
}

float AngleNormalize180Accurate( float angle ) {
	while ( angle <= -180 ) {
		angle += 360;
	}
	while ( angle > 180 ) {
		angle -= 360;
	}
	return angle;
}

float ColorNormalize( const vec3_t in, vec3_t out ) {
	float max, scale;

	max = in[0];
	if ( in[1] > max ) {
		max = in[1];
	}
	if ( in[2] > max ) {
		max = in[2];
	}

	if ( !max ) {
		out[0] = out[1] = out[2] = 1.0f;
		return 0;
	}

	scale = 1.0f / max;
	out[0] = in[0] * scale;
	out[1] = in[1] * scale;
	out[2] = in[2] * scale;
	return max;
}

void ConvertQuatToMat( float *m ) {
	float xx, yy, zz, ww, s;
	float xs, ys, wxs, wys, wzs, xys, xzs, yzs;
	float x = m[0], y = m[1], z = m[2], w = m[3];

	xx = x * x;
	yy = y * y;
	zz = z * z;
	ww = w * w + xx + yy + zz;
	if ( ww == 0 ) {
		m[0] = 1; m[1] = 0; m[2] = 0;
		m[3] = 0; m[4] = 1; m[5] = 0;
		m[6] = 0; m[7] = 0; m[8] = 1;
		return;
	}

	s = 2.0f / ww;
	xs = x * s;
	ys = y * s;
	xys = xs * y;
	xzs = xs * z;
	yzs = ys * z;
	wxs = xs * w;
	wys = ys * w;
	wzs = s * ( w * z );

	m[0] = 1.0f - ( yy * s + zz * s );
	m[1] = xys + wzs;
	m[3] = xys - wzs;
	m[2] = xzs - wys;
	m[4] = 1.0f - ( zz * s + xx * s );
	m[6] = wys + xzs;
	m[5] = yzs + wxs;
	m[7] = yzs - wxs;
	m[8] = 1.0f - ( xx * s + yy * s );
}

void CrossProductUp( const vec3_t v, vec3_t cross ) {
	cross[0] = v[1];
	cross[1] = -v[0];
	cross[2] = 0;
}

void DObjSkelMatrixTransformVector43( const vec3_t in, const float m[16], vec3_t out ) {
	out[0] = in[0] * m[0] + in[1] * m[4] + in[2] * m[8] + m[12];
	out[1] = in[0] * m[1] + in[1] * m[5] + in[2] * m[9] + m[13];
	out[2] = in[0] * m[2] + in[1] * m[6] + in[2] * m[10] + m[14];
}

void GetPerpendicularViewVector( const vec3_t point, const vec3_t p1, const vec3_t p2, vec3_t up ) {
	vec3_t v1, v2;
	float len;

	VectorSubtract( point, p1, v1 );
	len = (float)sqrt( DotProduct( v1, v1 ) );
	if ( len ) {
		len = 1.0f / len;
		VectorScale( v1, len, v1 );
	}

	VectorSubtract( point, p2, v2 );
	len = (float)sqrt( DotProduct( v2, v2 ) );
	if ( len ) {
		len = 1.0f / len;
		VectorScale( v2, len, v2 );
	}

	CrossProduct( v1, v2, up );
	len = (float)sqrt( DotProduct( up, up ) );
	if ( len ) {
		len = 1.0f / len;
		VectorScale( up, len, up );
	}
}

void MatrixInverseOrthogonal43( const float in[12], float out[12] ) {
	vec3_t origin;

	out[0] = in[0];
	out[1] = in[3];
	out[2] = in[6];
	out[3] = in[1];
	out[4] = in[4];
	out[5] = in[7];
	out[6] = in[2];
	out[7] = in[5];
	out[8] = in[8];
	VectorSubtract( vec3_origin, in + 9, origin );
	MatrixTransformVector( origin, out, out + 9 );
}

void MatrixMultiply34( const float in1[12], const float in2[12], float out[12] ) {
	out[0] = in1[0] * in2[0] + in1[1] * in2[4] + in1[2] * in2[8];
	out[1] = in1[0] * in2[1] + in1[1] * in2[5] + in1[2] * in2[9];
	out[2] = in1[0] * in2[2] + in1[1] * in2[6] + in1[2] * in2[10];
	out[3] = in1[0] * in2[3] + in1[1] * in2[7] + in1[2] * in2[11] + in1[3];
	out[4] = in1[4] * in2[0] + in1[5] * in2[4] + in1[6] * in2[8];
	out[5] = in1[4] * in2[1] + in1[5] * in2[5] + in1[6] * in2[9];
	out[6] = in1[4] * in2[2] + in1[5] * in2[6] + in1[6] * in2[10];
	out[7] = in1[4] * in2[3] + in1[5] * in2[7] + in1[6] * in2[11] + in1[7];
	out[8] = in1[8] * in2[0] + in1[9] * in2[4] + in1[10] * in2[8];
	out[9] = in1[8] * in2[1] + in1[9] * in2[5] + in1[10] * in2[9];
	out[10] = in1[8] * in2[2] + in1[9] * in2[6] + in1[10] * in2[10];
	out[11] = in1[8] * in2[3] + in1[9] * in2[7] + in1[10] * in2[11] + in1[11];
}

void MatrixMultiplyEquals( const float in[9], float inout[9] ) {
	float t[9];

	t[0] = in[0] * inout[0] + in[1] * inout[3] + in[2] * inout[6];
	t[1] = in[0] * inout[1] + in[1] * inout[4] + in[2] * inout[7];
	t[2] = in[0] * inout[2] + in[1] * inout[5] + in[2] * inout[8];
	t[3] = in[3] * inout[0] + in[4] * inout[3] + in[5] * inout[6];
	t[4] = in[3] * inout[1] + in[4] * inout[4] + in[5] * inout[7];
	t[5] = in[3] * inout[2] + in[4] * inout[5] + in[5] * inout[8];
	t[6] = in[6] * inout[0] + in[7] * inout[3] + in[8] * inout[6];
	t[7] = in[6] * inout[1] + in[7] * inout[4] + in[8] * inout[7];
	t[8] = in[6] * inout[2] + in[7] * inout[5] + in[8] * inout[8];

	inout[0] = t[0]; inout[1] = t[1]; inout[2] = t[2];
	inout[3] = t[3]; inout[4] = t[4]; inout[5] = t[5];
	inout[6] = t[6]; inout[7] = t[7]; inout[8] = t[8];
}

void MatrixTransformVector43Equals( vec3_t v, const float m[12] ) {
	float x, y;

	x = v[0] * m[0] + v[1] * m[3] + v[2] * m[6] + m[9];
	y = v[0] * m[1] + v[1] * m[4] + v[2] * m[7] + m[10];
	v[2] = v[0] * m[2] + v[1] * m[5] + v[2] * m[8] + m[11];
	v[0] = x;
	v[1] = y;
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

float PitchForYawOnNormal( const float fYaw, const vec3_t normal ) {
	vec3_t forward, tempNormal, proj;
	float yaw, inv, d, len, pitch;

	yaw = DEG2RAD( fYaw );
	forward[0] = (float)cos( yaw );
	forward[1] = (float)sin( yaw );
	forward[2] = 0;

	inv = 1.0f / DotProduct( normal, normal );
	VectorScale( normal, inv, tempNormal );
	d = DotProduct( normal, forward ) * inv;
	proj[0] = forward[0] - d * tempNormal[0];
	proj[1] = forward[1] - d * tempNormal[1];
	proj[2] = forward[2] - d * tempNormal[2];

	if ( proj[1] == 0 && proj[0] == 0 ) {
		if ( proj[2] > 0 ) {
			return 270;
		}
		return 90;
	}

	len = (float)sqrt( proj[0] * proj[0] + proj[1] * proj[1] );
	pitch = (float)( atan2( proj[2], len ) * -180 / M_PI );
	if ( pitch < 0 ) {
		pitch += 360;
	}
	return pitch;
}

void PitchToQuaternion( float pitch, float quat[4] ) {
	float a = pitch * 0.008726646259971648f;

	quat[0] = 0;
	quat[2] = 0;
	quat[3] = (float)cos( a );
	quat[1] = (float)sin( a );
}

void YawToQuaternion( float yaw, float quat[4] ) {
	float a = yaw * 0.008726646259971648f;

	quat[0] = 0;
	quat[1] = 0;
	quat[3] = (float)cos( a );
	quat[2] = (float)sin( a );
}

void RollToQuaternion( float roll, float quat[4] ) {
	float a = roll * 0.008726646259971648f;

	quat[1] = 0;
	quat[2] = 0;
	quat[3] = (float)cos( a );
	quat[0] = (float)sin( a );
}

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

float Q_rsqrt( float number ) {
	long i;
	float x2, y;
	const float threehalfs = 1.5F;

	x2 = number * 0.5F;
	y = number;
	i = *(long *)&y;
	i = 0x5f3759df - ( i >> 1 );
	y = *(float *)&i;
	y = y * ( threehalfs - ( x2 * y * y ) );

	return y;
}

float QuatEigenTrace( const float quat[4] ) {
	float xx = quat[0] * quat[0], yy = quat[1] * quat[1], zz = quat[2] * quat[2];
	float len = quat[3] * quat[3] + xx + yy + zz;

	if ( len == 0 ) {
		return 0;
	}
	return yy * ( 1.0f / len ) + xx * ( 1.0f / len ) + zz * ( 1.0f / len );
}

void QuatInverse( const float in[4], float out[4] ) {
	out[0] = -in[0];
	out[1] = -in[1];
	out[2] = -in[2];
	out[3] = in[3];
}

float QuatRatioEigenTrace( const float q1[4], const float q2[4] ) {
	float ix = -q2[0], iy = -q2[1], iz = -q2[2], iw = q2[3];
	float x, y, z, w, len;

	x = q1[0] * iw + q1[3] * ix + q1[1] * iz - q1[2] * iy;
	y = q1[1] * iw + q1[3] * iy + q1[2] * ix - q1[0] * iz;
	z = q1[2] * iw + q1[3] * iz + q1[0] * iy - q1[1] * ix;
	w = q1[3] * iw - q1[0] * ix - q1[1] * iy - q1[2] * iz;
	x *= x;
	y *= y;
	z *= z;
	len = w * w + y + x + z;
	if ( len == 0 ) {
		return 0;
	}
	return x * ( 1.0f / len ) + y * ( 1.0f / len ) + ( 1.0f / len ) * z;
}

float RoundFloat( float f, int digits ) {
	double ipart, frac;

	frac = modf( f * pow( 10.0, digits ), &ipart );
	if ( frac >= 0.5 ) {
		ipart += 1.0;
	} else if ( frac <= -0.5 ) {
		ipart -= 1.0;
	}
	return (float)( ipart * pow( 0.1, digits ) );
}

void Vec10Copy( const float *in, float *out ) {
	int i;

	for ( i = 0 ; i < 10 ; i++ ) {
		out[i] = in[i];
	}
}

void VectorAngleMultiply( float *v, float angle ) {
	float a = angle * 0.0174532925199433f;
	float c = (float)cos( a ), s = (float)sin( a );
	float x = c * v[0] - v[1] * s;

	v[1] = v[0] * s + v[1] * c;
	v[0] = x;
}

int VectorCompareEpsilon( const vec3_t v1, const vec3_t v2 ) {
	int i;

	for ( i = 0 ; i < 3 ; i++ ) {
		float d = v1[i] - v2[i];
		if ( d * d > 0.0000010000001 ) {
			return 0;
		}
	}
	return 1;
}

float VectorDistance( const vec3_t v1, const vec3_t v2 ) {
	vec3_t d;

	VectorSubtract( v2, v1, d );
	return (float)sqrt( DotProduct( d, d ) );
}

float VectorDistance2D( const vec3_t v1, const vec3_t v2 ) {
	float x = v2[0] - v1[0], y = v2[1] - v1[1];
	return (float)sqrt( x * x + y * y );
}

float VectorDistanceSquared( const vec3_t v1, const vec3_t v2 ) {
	vec3_t d;

	VectorSubtract( v2, v1, d );
	return DotProduct( d, d );
}

float VectorDistanceSquared2D( const vec3_t v1, const vec3_t v2 ) {
	float x = v2[0] - v1[0], y = v2[1] - v1[1];
	return x * x + y * y;
}

float VectorNormalize4D( vec4_t v ) {
	float length, ilength;

	length = (float)sqrt( v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3] );
	if ( length ) {
		ilength = 1.0f / length;
		v[0] *= ilength;
		v[1] *= ilength;
		v[2] *= ilength;
		v[3] *= ilength;
	}
	return length;
}

void VectorPolar( vec3_t v, float r, float phi ) {
	float c = (float)cos( phi ), s = (float)sin( phi );

	v[0] = r * c * c;
	v[1] = c * ( r * s );
	v[2] = r * s;
}

void VectorRotateAngles( const vec3_t in, const vec3_t angles, vec3_t out ) {
	static const int axisPairs[3][2] = { { 1, 2 }, { 2, 0 }, { 0, 1 } };
	vec3_t src, dst;
	int i;

	VectorCopy( in, src );
	VectorCopy( in, dst );
	for ( i = 0 ; i < 3 ; i++ ) {
		if ( angles[i] ) {
			int a = axisPairs[i][0], b = axisPairs[i][1];
			double rad = angles[i] * M_PI / 180.0;
			float s = (float)sin( rad ), c = (float)cos( rad );

			dst[a] = c * src[a] - s * src[b];
			dst[b] = s * src[a] + c * src[b];
		}
		VectorCopy( dst, src );
	}
	VectorCopy( dst, out );
}

void VectorRotateAnglesAroundPoint( const vec3_t in, const vec3_t angles, const vec3_t point, vec3_t out ) {
	vec3_t local, rotated;

	VectorSubtract( in, point, local );
	VectorRotateAngles( local, angles, rotated );
	VectorAdd( rotated, point, out );
}

void VectorSnap( vec3_t v ) {
	v[0] = (float)floor( v[0] + 0.5 );
	v[1] = (float)floor( v[1] + 0.5 );
	v[2] = (float)floor( v[2] + 0.5 );
}

void vectosignedangles( const vec3_t value1, vec3_t angles ) {
	float forward, yaw, pitch;

	if ( value1[1] == 0 && value1[0] == 0 ) {
		yaw = 0;
		if ( value1[2] > 0 ) {
			pitch = 90;
		} else {
			pitch = -90;
		}
	} else {
		yaw = (float)( atan2( value1[1], value1[0] ) * 180 / M_PI );
		forward = (float)sqrt( value1[0] * value1[0] + value1[1] * value1[1] );
		pitch = (float)( atan2( value1[2], forward ) * -180 / M_PI );
	}

	angles[0] = pitch;
	angles[1] = yaw;
	angles[2] = 0;
}

void _Vector53Copy( const float *in, float *out ) {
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

float _VectorLength( const vec3_t v ) {
	return (float)sqrt( v[0] * v[0] + v[1] * v[1] + v[2] * v[2] );
}

int Q_isforfilename( int c ) {
	return ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' )
	         || c == '_' || c == '-' ) && c != ' ';
}
