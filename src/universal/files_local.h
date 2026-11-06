/*
 * files_local.h -- filesystem-private types for Call of Duty 1.1.
 *
 * Shared by universal/com_files.c (which owns fs_searchpaths, the fsh[] handle
 * array and the pak loader) and qcommon/files.c (the pure-server and
 * pak-reference side).  Nothing outside those two units should include this.
 */

#ifndef __FILES_LOCAL_H__
#define __FILES_LOCAL_H__

#include "q_shared.h"

#include <stdio.h>

#define MAX_OSPATH          256
#define MAX_ZPATH           256
#define MAX_SEARCH_PATHS    4096
#define MAX_FILEHASH_SIZE   1024
#define MAX_FOUND_FILES     0x1000
#define MAX_FILE_HANDLES    64

/* Two rotating scratch buffers for PakFileLanguage(); the CODUO_ names come
 * from opencoduo. */
#define CODUO_FS_LANGUAGE_NAME_BUFFER_COUNT 2
#define CODUO_FS_LANGUAGE_NAME_BUFFER_SIZE  64

typedef void *unzFile;

/*
 * minizip's unz_file_info, the struct Unz_GetCurrentFileInfo fills.
 */
typedef struct {
	unsigned int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year;
} unz_tm_unz;

typedef struct {
	unsigned int version;
	unsigned int version_needed;
	unsigned int flag;
	unsigned int compression_method;
	unsigned int dosDate;
	unsigned int crc;
	unsigned int compressed_size;
	unsigned int uncompressed_size;
	unsigned int size_filename;
	unsigned int size_file_extra;
	unsigned int size_file_comment;
	unsigned int disk_num_start;
	unsigned int internal_fa;
	unsigned int external_fa;
	unz_tm_unz   tmu_date;
} unz_file_info;

typedef union qfile_gu {
	FILE        *o;
	unzFile z;
} qfile_gut;

typedef struct qfile_us {
	qfile_gut file;
	qboolean unique;
} qfile_ut;

typedef struct {
	qfile_ut handleFiles;
	qboolean handleSync;
	int baseOffset;
	int fileSize;
	int zipFilePos;
	qboolean zipFile;
	qboolean streamed;
	char name[MAX_ZPATH];
} fileHandleData_t;

typedef struct fileInPack_s {
	int zipPosition;
	char                    *basename;
	void                    *payload;
	void ( *clearCallback )( void * );
	char                    *name;
	struct fileInPack_s     *next;
} fileInPack_t;

typedef struct {
	char pakFilename[MAX_OSPATH];
	char pakBasename[MAX_OSPATH];
	char pakGamename[MAX_OSPATH];
	unzFile handle;
	int checksum;
	int pure_checksum;
	int numfiles;
	byte referenced[4];
	int hashSize;
	fileInPack_t            **hashTable;
	fileInPack_t            *buildBuffer;
} pack_t;

typedef struct {
	char path[MAX_OSPATH];
	char gamedir[MAX_OSPATH];           /* baseq3 */
} directory_t;

typedef struct searchpath_s {
	struct searchpath_s *next;
	pack_t              *pack;          /* only one of pack / dir will be non-NULL */
	directory_t         *dir;
	qboolean localized;
	int language;
} searchpath_t;

extern searchpath_t     *fs_searchpaths;
extern fileHandleData_t fsh[MAX_FILE_HANDLES];

/*
 * The cached-asset record FS_GetDataForFile returns.
 */
typedef struct fileData_s {
	char    *name;
	void    *data;
	void  ( *clearCallback )( struct fileData_s * );
} fileData_t;

typedef struct fs_dirFile_s {
	char    *name;
	void    *data;
	void  ( *clearCallback )( struct fileData_s * );
	struct fs_dirFile_s *next;
} fs_dirFile_t;

typedef struct fs_dirFileList_s {
	char    dir[256];
	int     numFiles;
	int     hashSize;
	fs_dirFile_t **hashTable;
	void    *buildBuffer;
	struct fs_dirFileList_s *next;
} fs_dirFileList_t;

fileData_t *FS_GetDataForFile( const char *dir, const char *name, const char *ext );

/*
 * Shared between universal/com_files.c (which defines them) and
 * qcommon/files.c.  fs_numServerPaks and fs_serverPaks are also declared by
 * qcommon.h; the spellings agree.
 */
extern int      fs_checksumFeed;
extern int      fs_fakeChkSum;

extern int      fs_numServerPaks;
extern int      fs_serverPaks[MAX_SEARCH_PATHS];
extern char     *fs_serverPakNames[MAX_SEARCH_PATHS];

extern int      fs_numServerReferencedPaks;
extern int      fs_serverReferencedPaks[MAX_SEARCH_PATHS];
extern char     *fs_serverReferencedPakNames[MAX_SEARCH_PATHS];

void FS_Startup( const char *gameName );

extern cvar_t   *fs_debug;
extern cvar_t   *fs_homepath;
extern cvar_t   *fs_basepath;
extern cvar_t   *fs_basegame;
extern cvar_t   *fs_cdpath;
extern cvar_t   *fs_gamedirvar;
extern cvar_t   *fs_restrict;

long FS_HashFileName( const char *fname, int hashSize );

fileHandle_t FS_HandleForFile( int streamed );

qboolean FS_PakIsPure( pack_t *pack );
qboolean FS_FilenameCompare( const char *s1, const char *s2 );

void FS_BuildOSPath3( const char *base, const char *game, const char *qpath,
					  char *fs_path, int allowOverflow );
void FS_BuildOSPath( const char *base, const char *game, const char *qpath, char *fs_path );
qboolean FS_CreatePath( char *OSPath );
void FS_CopyFile( char *fromOSPath, char *toOSPath );
int FS_filelength( fileHandle_t f );

#endif  /* __FILES_LOCAL_H__ */
