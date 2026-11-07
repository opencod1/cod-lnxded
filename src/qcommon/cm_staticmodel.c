#include "cm_local.h"

typedef struct cmStaticModel_t
{
	void                    *model;
	vec3_t origin;
	float inverseAxis[9];
	struct cmStaticModel_t  *next;
	vec3_t linkMins;
	vec3_t linkMaxs;
	qboolean isBig;
} cmStaticModel_t;

void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right,
				   vec3_t up );
void MatrixInverse( const float in[9], float out[9] );
void AnglesToAxis( const vec3_t angles, vec3_t axis[3] );

void CM_LinkStaticModel( void *link );

typedef void *( *XModelAllocFn )( int size );
void *XModelPrecache( const char *name, int loadSurfaces, XModelAllocFn alloc,
					  XModelAllocFn allocMesh );

int XModelGetStaticBounds( void *model, const float *axis, float *mins, float *maxs );

void *CM_Hunk_AllocXModel( int size ) {
	return Hunk_AllocInternal( size );
}

void *CM_Hunk_AllocXModelMesh( int size ) {
	return Hunk_AllocInternal( size );
}

int XModelGetContents( const void *model );

void CM_CreateStaticModel( cmStaticModel_t *sm, const char *name,
						   const vec3_t origin, const vec3_t angles,
						   const vec3_t scale ) {
	vec3_t axis[3];

	if ( !name || !name[0] ) {
		Com_Error( ERR_DROP, "\x15" "Invalid static model name\n" );
	}
	if ( scale[0] == 0.0f ) {
		Com_Error( ERR_DROP, "\x15" "Static model [%s] has x scale of 0.0\n",
				   name );
	}
	if ( scale[1] == 0.0f ) {
		Com_Error( ERR_DROP, "\x15" "Static model [%s] has y scale of 0.0\n",
				   name );
	}
	if ( scale[2] == 0.0f ) {
		Com_Error( ERR_DROP, "\x15" "Static model [%s] has z scale of 0.0\n",
				   name );
	}

	sm->model = XModelPrecache( name, 1, CM_Hunk_AllocXModel,
								CM_Hunk_AllocXModelMesh );

	sm->origin[0] = origin[0];
	sm->origin[1] = origin[1];
	sm->origin[2] = origin[2];

	AnglesToAxis( angles, axis );
	VectorScale( axis[0], scale[0], axis[0] );
	VectorScale( axis[1], scale[1], axis[1] );
	VectorScale( axis[2], scale[2], axis[2] );

	MatrixInverse( axis[0], sm->inverseAxis );

	if ( !XModelGetStaticBounds( sm->model, axis[0], sm->linkMins, sm->linkMaxs ) ) {
		return;
	}

	sm->linkMins[0] += origin[0];
	sm->linkMins[1] += origin[1];
	sm->linkMins[2] += origin[2];
	sm->linkMaxs[0] += origin[0];
	sm->linkMaxs[1] += origin[1];
	sm->linkMaxs[2] += origin[2];

	if ( XModelGetContents( sm->model ) ) {
		CM_LinkStaticModel( sm );
	}
}

void CM_LoadStaticModels( void ) {
	char *data_p;
	const char *token;
	char modelName[64];
	char key[64];
	char value[64];
	vec3_t origin, angles, scale;
	qboolean isStaticModel;
	int modelIndex;

	data_p = cm_entityString;
	cm_numStaticModels = 0;
	cm_staticModels = NULL;

	for ( ;; ) {
		token = Com_Parse( &data_p );
		if ( token[0] != '{' ) {
			break;
		}
		isStaticModel = qfalse;

		for ( ;; ) {
			token = Com_Parse( &data_p );
			if ( !token[0] || token[0] == '}' ) {
				break;
			}
			strcpy( key, token );

			token = Com_Parse( &data_p );
			if ( !token[0] ) {
				break;
			}
			strcpy( value, token );

			if ( !_stricmp( key, "classname" ) &&
				 !_stricmp( value, "misc_model" ) ) {
				isStaticModel = qtrue;
			}
		}

		if ( isStaticModel ) {
			cm_numStaticModels++;
		}
	}

	if ( !cm_numStaticModels ) {
		return;
	}

	cm_staticModels = ( cmStaticModel_t * )
		Hunk_AllocInternal( 84 * cm_numStaticModels );

	data_p = cm_entityString;
	modelIndex = 0;

	for ( ;; ) {
		token = Com_Parse( &data_p );
		if ( token[0] != '{' ) {
			break;
		}
		modelName[0] = 0;
		VectorClear( origin );
		VectorClear( angles );
		scale[0] = scale[1] = scale[2] = 1.0f;
		isStaticModel = qfalse;

		for ( ;; ) {
			token = Com_Parse( &data_p );
			if ( !token[0] || token[0] == '}' ) {
				break;
			}
			strcpy( key, token );

			token = Com_Parse( &data_p );
			if ( !token[0] ) {
				break;
			}
			strcpy( value, token );

			if ( !_stricmp( key, "classname" ) ) {
				if ( !_stricmp( value, "misc_model" ) ) {
					isStaticModel = qtrue;
				}
			} else if ( !_stricmp( key, "model" ) ) {
				strcpy( modelName, value );
			} else if ( !_stricmp( key, "origin" ) ) {
				sscanf( value, "%f %f %f",
						&origin[0], &origin[1], &origin[2] );
			} else if ( !_stricmp( key, "angles" ) ) {
				sscanf( value, "%f %f %f",
						&angles[0], &angles[1], &angles[2] );
			} else if ( !_stricmp( key, "modelscale_vec" ) ) {
				sscanf( value, "%f %f %f",
						&scale[0], &scale[1], &scale[2] );
			} else if ( !_stricmp( key, "modelscale" ) ) {
				scale[2] = ( float ) atof( value );
				scale[1] = scale[2];
				scale[0] = scale[2];
			}
		}

		if ( isStaticModel ) {
			CM_CreateStaticModel( &cm_staticModels[modelIndex], modelName + 7,
								  origin, angles, scale );
			modelIndex++;
		}
	}
}

#include <malloc.h>

int XModelNumBones( const void *model );
void XModelGetBasePose( void *model, void *basePose );

int XModelTraceLine( void *model, trace_t *work, const float *basePose,
				const vec3_t localStart, const vec3_t localEnd,
				int contentmask );

vec_t VectorNormalize( vec3_t v );
void _VectorSubtract( const vec3_t veca, const vec3_t vecb, vec3_t out );
void MatrixTransformVector33_m( const vec3_t in, const float m[9], vec3_t out );

void MatrixTransformVector( const vec3_t in, float m[9], vec3_t out );
void MatrixTransposeTransformVector( const vec3_t in, const float m[9], vec3_t out );

void CM_TraceStaticModel( cmStaticModel_t *sm, trace_t *results,
						  const vec3_t start, const vec3_t end,
						  int contentmask ) {
	trace_t work;
	vec3_t localEnd;
	vec3_t localStart;
	vec3_t d;
	vec3_t delta;
	vec3_t normal;
	void *basePose;

	work.fraction = results->fraction;

	basePose = alloca( XModelNumBones( sm->model ) << 6 );
	XModelGetBasePose( sm->model, basePose );

	VectorSubtract( start, sm->origin, d );
	MatrixTransformVector( d, sm->inverseAxis, localStart );
	VectorSubtract( end, sm->origin, d );
	MatrixTransformVector( d, sm->inverseAxis, localEnd );

	if ( XModelTraceLine( sm->model, &work, (const float *)basePose,
						  localStart, localEnd, contentmask ) < 0 ) {
		return;
	}

	work.entityNum = ENTITYNUM_WORLD;
	VectorSubtract( end, start, delta );
	VectorMA( start, work.fraction, delta, work.endpos );

	MatrixTransposeTransformVector( work.normal, sm->inverseAxis, normal );
	VectorNormalize( normal );
	VectorCopy( normal, work.normal );

	*results = work;
}
