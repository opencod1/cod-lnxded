#include "stringed_ingame.h"

extern "C" {
#include "../qcommon/qcommon.h"
extern char **FS_ListFilteredFiles( const char *path, const char *extension, char *filter, int *numfiles );
}

using namespace std;

#define sSE_INGAME_FILE_EXTENSION	".str"

/* filename is local here, eg: "localizedstrings/german/obj.str"; NULL when it cannot be read */
unsigned char *SE_LoadFileData( const char *psFileName, int *piLoadedLength )
{
	int   iLen;
	void *pvLoadedData;
	void *psReturn = 0;

	if ( piLoadedLength )
		*piLoadedLength = 0;

	iLen = FS_ReadFile( psFileName, &pvLoadedData );
	if ( iLen > 0 )
	{
		psReturn = pvLoadedData;
		if ( piLoadedLength )
			*piLoadedLength = iLen;
	}

	return (unsigned char *)psReturn;
}

/* called by StringEd system after it's done with a file... */
void SE_FreeFileDataAfterLoad( unsigned char *psLoadedFile )
{
	if ( psLoadedFile )
		FS_FreeFile( psLoadedFile );
}

extern "C" {
int seStrFileCount;
}

static void SE_EnumerateStrFiles_m( const char *psExtension, const char *psDir, string &strResults )
{
	char  **sysFiles, **dirFiles;
	int     numSysFiles, i, numdirs;
	char    sFilename[64];

	dirFiles = FS_ListFilteredFiles( psDir, "/", 0, &numdirs );
	for ( i = 0; i < numdirs; i++ )
	{
		if ( dirFiles[i][0] && dirFiles[i][0] != '.' )	/* skip blanks, plus ".", ".." etc */
		{
			sprintf( sFilename, "%s/%s", psDir, dirFiles[i] );
			SE_EnumerateStrFiles_m( psExtension, sFilename, strResults );
		}
	}

	sysFiles = FS_ListFilteredFiles( psDir, psExtension, 0, &numSysFiles );
	for ( i = 0; i < numSysFiles; i++ )
	{
		sprintf( sFilename, "%s/%s", psDir, sysFiles[i] );

		strResults += sFilename;
		strResults += ';';
		seStrFileCount++;
	}

	FS_FreeFileList( sysFiles );
	FS_FreeFileList( dirFiles );
}

/* a ';'-delineated string (including the last one) of the .str files under psStartDir; returns their number */
int SE_BuildFileList( const char *psStartDir, string &strResults )
{
	seStrFileCount = 0;
	strResults = "";

	SE_EnumerateStrFiles_m( sSE_INGAME_FILE_EXTENSION, psStartDir, strResults );

	return seStrFileCount;
}
