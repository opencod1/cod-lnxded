#ifndef STRINGED_INGAME_H
#define STRINGED_INGAME_H

#include <map>
#include <set>
#include <vector>
#include <string>

/* One localized string: the text, its "[reference]" debug copy and the FLAGS word. */
typedef struct SE_Entry_s
{
	std::string	m_strString;
	std::string	m_strDebug;
	int			m_iFlags;

	SE_Entry_s()
	{
		m_iFlags = 0;
	}
} SE_Entry_t;

typedef std::map<std::string, SE_Entry_t>	mapStringEntries_t;
typedef std::map<std::string, int>		mapFlagMasks_t;

class CStringEdPackage
{
private:
	int				m_bEndMarkerFound_ParseOnly;
	std::string		m_strCurrentEntryRef_ParseOnly;
	std::string		m_strCurrentEntryEnglish_ParseOnly;
	std::string		m_strCurrentFileRef_ParseOnly;
	std::string		m_strLoadingLanguage_ParseOnly;
	int				m_bLoadingEnglish_ParseOnly;

public:
	CStringEdPackage()
	{
		Clear( 0 );
	}

	~CStringEdPackage()
	{
		Clear( 0 );
	}

	mapStringEntries_t			m_StringEntries;
	int							m_bLoadDebug;
	/* flag stuff... */
	std::vector<std::string>	m_vstrFlagNames;
	mapFlagMasks_t				m_mapFlagMasks;

	void		Clear( int bChangingLanguages );
	void		SetupNewFileParse( const char *psFileName, int bLoadDebug );
	int			ReadLine( const char *&psParsePos, char *psDest );
	const char	*ParseLine( const char *psLine );
	int			GetFlagMask( const char *psFlagName );
	char		*ExtractLanguageFromPath( const char *psFileName );
	int			EndMarkerFoundDuringParse( void )
	{
		return m_bEndMarkerFound_ParseOnly;
	}

private:
	void		AddEntry( const char *psLocalReference );
	void		SetString( const char *psLocalReference, const char *psNewString, int bEnglishDebug );
	void		AddFlagReference( const char *psLocalReference, const char *psFlagName );
	const char	*GetCurrentReference_ParseOnly( void );
	int			CheckLineForKeyword( const char *psKeyword, const char *&psLine );
	const char	*InsideQuotes( const char *psLine ) throw();
	const char	*ConvertCRLiterals_Read( const char *psString ) throw();
	void		REMKill( char *psBuffer );
	char		*Filename_PathOnly( const char *psFilename );
	char		*Filename_WithoutPath( const char *psFilename );
	char		*Filename_WithoutExt( const char *psFilename );
};

extern "C" CStringEdPackage TheStringPackage;

/* stringed_interface.cpp */
unsigned char *SE_LoadFileData( const char *psFileName, int *piLoadedLength = 0 );
void		SE_FreeFileDataAfterLoad( unsigned char *psLoadedFile );
int			SE_BuildFileList( const char *psStartDir, std::string &strResults );

extern "C" {
/* stringed_ingame.cpp: the entry points the hooks and the client call */
char		*SE_GetString( const char *key, int wantReference );
int			SE_GetNumLanguages__Fv( void );
char		*SE_LoadAllLanguageFiles_m( const char *languageName, int force );
}

#endif	/* STRINGED_INGAME_H */
