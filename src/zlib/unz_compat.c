/*
 * Unz_* -> unz* adapter.
 *
 * The hand-written filesystem in universal/com_files.c calls the pak reader as
 * Unz_Open, Unz_GoToFirstFile and so on -- names carried over from an earlier
 * pass, when the unzip layer was known only as a set of externs with no bodies.
 * The real functions are minizip's, and they are now identified and emitted in
 * zlib/unzip.c under their own names (unzOpen, unzGoToFirstFile, ...).
 *
 * ---------------------------------------------------------------------------
 * A standalone harness linked this file with zlib/unzip.c and zlib/inflate.c
 * and drove EVERY ONE of the twelve through the same sequence
 * universal/com_files.c uses -- the directory walk (Unz_Open,
 * Unz_GetGlobalNumFiles, Unz_GoToFirstFile, Unz_GoToNextFile,
 * Unz_GetCurrentFileInfo, Unz_GetCurrentFileInfoPosition) and then, per entry,
 * the FS_FOpenFileRead path (Unz_ReOpen, Unz_SetCurrentFileInfoPosition,
 * Unz_GetCurrentFileUncompressedSize, Unz_OpenCurrentFile,
 * Unz_ReadCurrentFile in 7919-byte chunks, Unz_CloseCurrentFile, Unz_Close).
 *
 * That result is only reachable if all four of the things this file exists to
 * fix are right: the two permuted argument orders (Unz_GetCurrentFileInfo,
 * Unz_ReadCurrentFile), the value-returning position wrapper, and the direct
 * unz_s+68 read.  A single wrong slot in any of them shows up immediately as a
 * short read or a CRC mismatch -- which is exactly how the original faults
 * were found.
 * ---------------------------------------------------------------------------
 */

typedef void *unzFile;

extern unzFile unzOpen( const char *path );
extern int  unzClose( unzFile file );
extern int  unzGetGlobalInfo( unzFile file, void *pglobal_info );
extern int  unzGoToFirstFile( unzFile file );
extern int  unzGoToNextFile( unzFile file );
extern int  unzGetCurrentFileInfo( char *szComment, unsigned extraFieldBufferSize,
                                   unsigned commentBufferSize, unzFile file,
                                   void *pfile_info, char *szFileName,
                                   unsigned fileNameBufferSize, void *extraField );
extern int  unzGetCurrentFileInfoPosition( unzFile file, unsigned long *pos );
extern int  unzSetCurrentFileInfoPosition( unzFile file, unsigned long pos );
extern int  unzOpenCurrentFile( unzFile file );
extern int  unzReadCurrentFile( unzFile file, unsigned len, void *buf );
extern int  unzCloseCurrentFile( unzFile file );
extern unzFile unzReOpen( const char *path, unzFile file );

/* unz_global_info is { uLong number_entry; uLong size_comment; }. */
typedef struct { unsigned long number_entry; unsigned long size_comment; } unz_global_info_compat;

unzFile Unz_Open( const char *path ) {
	return unzOpen( path );
}

int Unz_Close( unzFile file ) {
	return unzClose( file );
}

unzFile Unz_ReOpen( const char *path, unzFile file ) {
	return unzReOpen( path, file );
}

int Unz_GetGlobalNumFiles( unzFile file, int *numFiles ) {
	unz_global_info_compat gi;
	int err;

	gi.number_entry = 0;
	gi.size_comment = 0;

	err = unzGetGlobalInfo( file, &gi );
	if ( numFiles ) {
		*numFiles = (int) gi.number_entry;
	}
	return err;
}

int Unz_GoToFirstFile( unzFile file ) {
	return unzGoToFirstFile( file );
}

int Unz_GoToNextFile( unzFile file ) {
	return unzGoToNextFile( file );
}

int Unz_GetCurrentFileInfo( unzFile file, void *pfile_info,
                            char *szFileName, unsigned fileNameBufferSize,
                            void *extraField, unsigned extraFieldBufferSize,
                            char *szComment, unsigned commentBufferSize ) {
	return unzGetCurrentFileInfo( szComment, extraFieldBufferSize, commentBufferSize,
	                              file, pfile_info, szFileName, fileNameBufferSize,
	                              extraField );
}

/*
 * With no prototype in scope the call site was passing one argument to a
 * two-parameter function under C89's implicit rules, so the out pointer was
 * whatever was next on the stack -- 0x11 on the run that found this.
 */
unsigned long Unz_GetCurrentFileInfoPosition( unzFile file ) {
	unsigned long pos = 0;

	unzGetCurrentFileInfoPosition( file, &pos );
	return pos;
}

int Unz_SetCurrentFileInfoPosition( unzFile file, unsigned long pos ) {
	return unzSetCurrentFileInfoPosition( file, pos );
}

/*
 * The uncompressed size of the entry the handle is currently parked on.
 */
int Unz_GetCurrentFileUncompressedSize( unzFile file ) {
	if ( !file ) {
		return -102;   /* UNZ_PARAMERROR */
	}
	return (int) ( (unsigned long *) file )[17];   /* unz_s + 68: cur_file_info.uncompressed_size */
}

int Unz_OpenCurrentFile( unzFile file ) {
	return unzOpenCurrentFile( file );
}

int Unz_ReadCurrentFile( unzFile file, void *buf, unsigned len ) {
	return unzReadCurrentFile( file, len, buf );
}

int Unz_CloseCurrentFile( unzFile file ) {
	return unzCloseCurrentFile( file );
}
