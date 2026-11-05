#include "g_local.h"

static scrImports_t scr_imports;
static void ( *scr_gameExports[5] )( void );

int Scr_GetBool( unsigned int num ) {
	return scr_imports.Scr_GetBool( num );
}

int Scr_GetInt( unsigned int num ) {
	return scr_imports.Scr_GetInt( num );
}

scr_anim_t Scr_GetAnim( unsigned int num, void *anims ) {
	return scr_imports.Scr_GetAnim( num, anims );
}

scr_animtree_t Scr_GetAnimTree( unsigned int num ) {
	return scr_imports.Scr_GetAnimTree( num );
}

float Scr_GetFloat( unsigned int num ) {
	return scr_imports.Scr_GetFloat( num );
}

const char  *Scr_GetString( unsigned int num ) {
	return scr_imports.Scr_GetString( num );
}

unsigned short Scr_GetConstString( unsigned int num ) {
	return scr_imports.Scr_GetConstString( num );
}

const char  *Scr_GetDebugString( unsigned int num ) {
	return scr_imports.Scr_GetDebugString( num );
}

const char  *Scr_GetIString( unsigned int num ) {
	return scr_imports.Scr_GetIString( num );
}

unsigned short Scr_GetConstIString( unsigned int num ) {
	return scr_imports.Scr_GetConstIString( num );
}

void Scr_GetVector( unsigned int num, vec3_t out ) {
	scr_imports.Scr_GetVector( num, out );
}

int Scr_GetFunc( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_GetFunc )( a1 );
}

int Scr_GetType( unsigned int num ) {
	return scr_imports.Scr_GetType( num );
}

int Scr_GetPointerType( unsigned int num ) {
	return scr_imports.Scr_GetPointerType( num );
}

unsigned int Scr_GetEntityNum( unsigned int num, int *classnum ) {
	return scr_imports.Scr_GetEntityNum( num, classnum );
}

unsigned int Scr_GetNumParam( void ) {
	return scr_imports.Scr_GetNumParam();
}

void Scr_AddBool( int value ) {
	scr_imports.Scr_AddBool( value );
}

void Scr_AddInt( int value ) {
	scr_imports.Scr_AddInt( value );
}

void Scr_AddFloat( float value ) {
	scr_imports.Scr_AddFloat( value );
}

int Scr_AddAnim( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_AddAnim )( a1 );
}

void Scr_AddUndefined( void ) {
	scr_imports.Scr_AddUndefined();
}

void Scr_AddEntityNum( int entnum, int classnum ) {
	scr_imports.Scr_AddEntityNum( entnum, classnum );
}

void Scr_AddStruct( void ) {
	scr_imports.Scr_AddStruct();
}

void Scr_AddString( const char *string ) {
	scr_imports.Scr_AddString( string );
}

int Scr_AddIString( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_AddIString )( a1 );
}

void Scr_AddConstString( unsigned short id ) {
	scr_imports.Scr_AddConstString( id );
}

void Scr_AddVector( const float *value ) {
	scr_imports.Scr_AddVector( value );
}

void Scr_AddObject( unsigned short id ) {
	scr_imports.Scr_AddObject( id );
}

void Scr_AddArray( void ) {
	scr_imports.Scr_AddArray();
}

void Scr_AddArrayStringIndexed( unsigned short id ) {
	scr_imports.Scr_AddArrayStringIndexed( id );
}

void Scr_MakeArray( void ) {
	scr_imports.Scr_MakeArray();
}

void Scr_BeginLoadScripts( void ) {
	scr_imports.Scr_BeginLoadScripts();
}

int Scr_BeginLoadAnimTrees( void ) {
	return ( ( int ( * )( void ) )scr_imports.Scr_BeginLoadAnimTrees )(  );
}

void Scr_EndLoadScripts( void ) {
	scr_imports.Scr_EndLoadScripts();
}

void Scr_EndLoadAnimTrees( void ) {
	scr_imports.Scr_EndLoadAnimTrees();
}

void Scr_PrecacheAnimTrees( void *( *allocFn )( int size ) ) {
	scr_imports.Scr_PrecacheAnimTrees( allocFn );
}

void Scr_FreeScripts( unsigned char sys ) {
	scr_imports.Scr_FreeScripts( sys );
}

void Scr_FreeGameVariable( int bComplete ) {
	scr_imports.Scr_FreeGameVariable( bComplete );
}

void Scr_ShutdownSystem( unsigned char sys ) {
	scr_imports.Scr_ShutdownSystem( sys );
}

int Scr_IsSystemActive( unsigned char sys ) {
	return scr_imports.Scr_IsSystemActive( sys );
}

int Scr_AddExecThread( int a1, int a2 ) {
	return ( ( int ( * )( int, int ) )scr_imports.Scr_AddExecThread )( a1, a2 );
}

void Scr_AddExecEntThreadNum( int entnum, int classnum, int handle, unsigned int paramcount ) {
	scr_imports.Scr_AddExecEntThreadNum( entnum, classnum, handle, paramcount );
}

unsigned short Scr_ExecThread( unsigned int handle, unsigned int paramcount ) {
	return scr_imports.Scr_ExecThread( handle, paramcount );
}

unsigned short Scr_ExecEntThreadNum( int entnum, int classnum, int handle, unsigned int paramcount ) {
	return scr_imports.Scr_ExecEntThreadNum( entnum, classnum, handle, paramcount );
}

int Scr_IsThreadAlive( unsigned short thread ) {
	return scr_imports.Scr_IsThreadAlive( thread );
}

void Scr_Error( const char *error ) {
	scr_imports.Scr_Error( error );
}

int Scr_ErrorWithDialogMessage( int a1, int a2 ) {
	return ( ( int ( * )( int, int ) )scr_imports.Scr_ErrorWithDialogMessage )( a1, a2 );
}

void Scr_ParamError( unsigned int num, const char *error ) {
	scr_imports.Scr_ParamError( num, error );
}

void Scr_ObjectError( const char *error ) {
	scr_imports.Scr_ObjectError( error );
}

void Scr_SetDynamicEntityField( int entnum, int classnum, unsigned short fieldnum ) {
	scr_imports.Scr_SetDynamicEntityField( entnum, classnum, fieldnum );
}

void Scr_FreeEntityNum( int entnum, int classnum ) {
	scr_imports.Scr_FreeEntityNum( entnum, classnum );
}

unsigned short Scr_GetEntityId( int entnum, int classnum ) {
	return scr_imports.Scr_GetEntityId( entnum, classnum );
}

void Scr_SetClassMap( scr_classStruct_t *classMap, unsigned int count ) {
	scr_imports.Scr_SetClassMap( classMap, count );
}

void Scr_RemoveClassMap( void ) {
	scr_imports.Scr_RemoveClassMap();
}

void Scr_AddClassField( unsigned short classnum, const char *name, unsigned short fieldnum ) {
	scr_imports.Scr_AddClassField( classnum, name, fieldnum );
}

void Scr_AddFields( const char *path, const char *extension ) {
	scr_imports.Scr_AddFields( path, extension );
}

unsigned short Scr_FindField( const char *name, int *type ) {
	return scr_imports.Scr_FindField( name, type );
}

int Scr_GetOffset( unsigned short classnum, const char *name ) {
	return scr_imports.Scr_GetOffset( classnum, name );
}

void Scr_CopyEntityNum( int sourceEntnum, int destEntnum, int classnum ) {
	scr_imports.Scr_CopyEntityNum( sourceEntnum, destEntnum, classnum );
}

int Scr_Init( int a1, int a2 ) {
	return ( ( int ( * )( int, int ) )scr_imports.Scr_Init )( a1, a2 );
}

int Scr_Shutdown( void ) {
	return ( ( int ( * )( void ) )scr_imports.Scr_Shutdown )(  );
}

int Scr_Abort( void ) {
	return ( ( int ( * )( void ) )scr_imports.Scr_Abort )(  );
}

void Scr_SetLoading( int loading ) {
	scr_imports.Scr_SetLoading( loading );
}

void Scr_InitSystem( int classnum, int time ) {
	scr_imports.Scr_InitSystem( classnum, time );
}

void Scr_AllocGameVariable( void ) {
	scr_imports.Scr_AllocGameVariable();
}

int Scr_GetChecksum( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_GetChecksum )( a1 );
}

int Scr_HasSourceFiles( void ) {
	return ( ( int ( * )( void ) )scr_imports.Scr_HasSourceFiles )(  );
}

int Scr_SaveSource( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_SaveSource )( a1 );
}

int Scr_LoadSource( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_LoadSource )( a1 );
}

int Scr_SkipSource( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_SkipSource )( a1 );
}

int Scr_SavePre( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_SavePre )( a1 );
}

int Scr_SavePost( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_SavePost )( a1 );
}

int Scr_SaveShutdown( void ) {
	return ( ( int ( * )( void ) )scr_imports.Scr_SaveShutdown )(  );
}

int Scr_LoadPre( int a1, int a2 ) {
	return ( ( int ( * )( int, int ) )scr_imports.Scr_LoadPre )( a1, a2 );
}

int Scr_LoadShutdown( void ) {
	return ( ( int ( * )( void ) )scr_imports.Scr_LoadShutdown )(  );
}

int Scr_LoadScript( const char *scriptName ) {
	return scr_imports.Scr_LoadScript( scriptName );
}

scr_animtree_t Scr_FindAnimTree( const char *treeName ) {
	return scr_imports.Scr_FindAnimTree( treeName );
}

void Scr_FindAnim( const char *treeName, const char *animName, scr_anim_t *anim ) {
	scr_imports.Scr_FindAnim( treeName, animName, anim );
}

int Scr_GetFunctionHandle( const char *scriptName, const char *label ) {
	return scr_imports.Scr_GetFunctionHandle( scriptName, label );
}

void Scr_FreeThread( unsigned short thread ) {
	scr_imports.Scr_FreeThread( thread );
}

unsigned short Scr_ConvertThreadToSave( unsigned short thread ) {
	return scr_imports.Scr_ConvertThreadToSave( thread );
}

unsigned short Scr_ConvertThreadFromLoad( unsigned short handle ) {
	return scr_imports.Scr_ConvertThreadFromLoad( handle );
}

void Scr_SetString( unsigned short *dest, unsigned short id ) {
	scr_imports.Scr_SetString( dest, id );
}

unsigned short Scr_AllocString( const char *string, unsigned int user ) {
	return scr_imports.Scr_AllocString( string, user );
}

void Scr_NotifyNum( int entnum, int classnum, unsigned short event, unsigned int paramcount ) {
	scr_imports.Scr_NotifyNum( entnum, classnum, event, paramcount );
}

void Scr_NotifyId( unsigned short id, unsigned short event, unsigned int paramcount ) {
	scr_imports.Scr_NotifyId( id, event, paramcount );
}

const char  *SL_ConvertToString( unsigned short id ) {
	return scr_imports.SL_ConvertToStringImport( id );
}

unsigned short SL_GetString( const char *string, unsigned char user ) {
	return scr_imports.SL_GetString( string, user );
}

unsigned short SL_GetLowercaseString( const char *string, unsigned char user ) {
	return scr_imports.SL_GetLowercaseString( string, user );
}

unsigned short SL_FindLowercaseString( const char *string ) {
	return scr_imports.SL_FindLowercaseString( string );
}

unsigned short Scr_CreateCanonicalFilename( const char *filename ) {
	return scr_imports.Scr_CreateCanonicalFilename( filename );
}

void Scr_SetTime( int time ) {
	scr_imports.Scr_SetTime( time );
}

void Scr_RunCurrentThreads( void ) {
	scr_imports.Scr_RunCurrentThreads();
}

void Scr_ResetTimeout( void ) {
	scr_imports.Scr_ResetTimeout();
}

int Scr_GetAnimsIndex( int anims ) {
	return scr_imports.Scr_GetAnimsIndex( anims );
}

int Scr_GetAnims( int a1 ) {
	return ( ( int ( * )( int ) )scr_imports.Scr_GetAnims )( a1 );
}

void        *MT_Alloc( int size, int type ) {
	return scr_imports.MT_Alloc( size, type );
}

void MT_Free( void *p, int size ) {
	scr_imports.MT_Free( p, size );
}

typedef void ( *xfunction_t )( void );
typedef void ( *xmethod_t )( unsigned int entnum );
xfunction_t Scr_GetFunction( const char **pName, int *pDeveloper );
xmethod_t   Scr_GetMethod( const char **pName, int *pDeveloper );

void *Scr_FarHook( void *scrImports ) {
	if ( scrImports ) {
		memcpy( &scr_imports, scrImports, sizeof( scr_imports ) );
	}

	scr_gameExports[0] = (void ( * )( void ))Scr_GetFunction;
	scr_gameExports[1] = (void ( * )( void ))Scr_GetMethod;
	scr_gameExports[2] = (void ( * )( void ))Scr_SetObjectField;
	scr_gameExports[3] = (void ( * )( void ))Scr_GetObjectField;
	scr_gameExports[4] = (void ( * )( void ))Scr_LoadRead;

	return scr_gameExports;
}
