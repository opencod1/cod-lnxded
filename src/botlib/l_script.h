/*****************************************************************************
 * name:		l_script.h
 *
 * desc:		lexicographical parser
 *
 * Also holds the pre compiler's source_t and the PC_* entry points the
 * engine calls.
 *
 *****************************************************************************/

#ifndef __L_SCRIPT_H__
#define __L_SCRIPT_H__

#define MAX_TOKEN 1024

/* script flags */
#define SCFL_NOERRORS               0x0001
#define SCFL_NOWARNINGS             0x0002
#define SCFL_NOSTRINGWHITESPACES    0x0004
#define SCFL_NOSTRINGESCAPECHARS    0x0008
#define SCFL_PRIMITIVE              0x0010
#define SCFL_NOBINARYNUMBERS        0x0020
#define SCFL_NONUMBERVALUES         0x0040

/* token types */
#define TT_STRING           1
#define TT_LITERAL          2
#define TT_NUMBER           3
#define TT_NAME             4
#define TT_PUNCTUATION      5

/* number sub type */
#define TT_DECIMAL     0x0008
#define TT_HEX         0x0100
#define TT_OCTAL       0x0200
#define TT_BINARY      0x0400
#define TT_FLOAT       0x0800
#define TT_INTEGER     0x1000
#define TT_LONG        0x2000
#define TT_UNSIGNED    0x4000

#define SCRIPT_MAX_PATH 64

typedef struct token_s {
	char string[MAX_TOKEN];         /* available token */
	int type;                       /* last read token type */
	int subtype;                    /* last read token sub type */
	unsigned long intvalue;         /* integer value */
	long double floatvalue;
	char *whitespace_p;             /* start of white space before token */
	char *endwhitespace_p;          /* end of white space before token */
	int line;                       /* line the token was on */
	int linescrossed;               /* lines crossed in white space */
	struct token_s *next;           /* next token in chain */
} token_t;

typedef struct punctuation_s {
	char *p;                        /* punctuation character(s) */
	int n;                          /* punctuation indication */
	struct punctuation_s *next;     /* next punctuation */
} punctuation_t;

/* the default C/C++ punctuation set, defined in l_script_mp.c */
extern struct punctuation_s default_punctuations[];

typedef struct script_s {
	char filename[SCRIPT_MAX_PATH]; /* file name of the script */
	char *buffer;                   /* buffer containing the script */
	char *script_p;                 /* current pointer in the script */
	char *end_p;                    /* pointer to the end of the script */
	char *lastscript_p;             /* script pointer before reading token */
	char *whitespace_p;             /* begin of the white space */
	char *endwhitespace_p;          /* end of the white space */
	int length;                     /* length of the script in bytes */
	int line;                       /* current line in script */
	int lastline;                   /* line before reading token */
	int tokenavailable;             /* set by UnreadLastToken */
	int flags;                      /* several script flags */
	punctuation_t *punctuations;    /* the punctuations used in the script */
	punctuation_t **punctuationtable;
	token_t token;                  /* available token */
	struct script_s *next;          /* next script in a chain */
} script_t;

/* source file */
typedef struct source_s {
	char filename[SCRIPT_MAX_PATH];     /* file name of the script */
	char includepath[SCRIPT_MAX_PATH];  /* path to include files */
	struct punctuation_s *punctuations; /* punctuations to use */
	script_t *scriptstack;          /* stack with scripts of the source */
	token_t *tokens;                /* tokens to read first */
	void *defines;                  /* list with macro definitions */
	void **definehash;              /* hash chain with defines */
	void *indentstack;              /* stack with indents */
	int skip;                       /* > 0 if skipping conditional code */
	token_t token;                  /* last read token */
} source_t;

/* the token handed to the VMs by PC_ReadTokenHandle */
typedef struct pc_token_s {
	int type;
	int subtype;
	int intvalue;
	float floatvalue;
	char string[MAX_TOKEN];
} pc_token_t;

#define MAX_SOURCEFILES 64

/* add a globals define that will be added to all opened sources */
#ifdef DECL_ORDER_L_PRECOMP_MP	/* decl order: l_precomp_mp.c */
struct define_s;
int __attribute__(( cdecl )) PC_Directive_error(source_t *source);
int PC_ExpectAnyToken( source_t *source, token_t *token );
int __attribute__(( cdecl )) PC_CheckTokenType(source_t *source, int type, int subtype, token_t *out_token);
void PC_UnreadLastToken( source_t *source );
void PC_UnreadToken( source_t *source, token_t *token );
int __attribute__(( cdecl )) PC_WhiteSpaceBeforeToken(token_t *token);
int __attribute__(( cdecl )) PC_AddDefineToSourceFromString(source_t *source, const char *string);
int PC_AddGlobalDefine(const char *string);
int __attribute__(( cdecl )) PC_RemoveGlobalDefine(const char *name);
void PC_RemoveAllGlobalDefines();
void __attribute__(( cdecl )) PC_SetIncludePath(source_t *source, const char *path);
void PC_SetPunctuations( source_t *source, punctuation_t *p );
void PC_SetBaseFolder( char *path );
int PC_LoadSourceHandle( const char *filename );
int PC_FreeSourceHandle( int handle );
void PC_CheckOpenSourceHandles( void );
void __attribute__(( cdecl )) PC_PushIndent(source_t *source, int type, int skip);
void __attribute__(( cdecl )) PC_PopIndent(source_t *source, int *type, int *skip);
void __attribute__(( cdecl )) PC_PushScript(source_t *source, script_t *script);
void PC_InitTokenHeap( void );
token_t * __attribute__(( cdecl )) PC_CopyToken(const token_t *token);
void __attribute__(( cdecl )) PC_FreeToken(token_t *token);
int __attribute__(( cdecl )) PC_UnreadSourceToken(source_t *source,const token_t *token);
int __attribute__(( cdecl )) PC_MergeTokens(token_t *t1, token_t *t2);
void __attribute__(( cdecl )) PC_PrintDefineHashTable(struct define_s **definehash);
int __attribute__(( cdecl )) PC_NameHash(char *name);
void __attribute__(( cdecl )) PC_AddDefineToHash(struct define_s *define, struct define_s **definehash);
void __attribute__(( cdecl )) PC_FreeDefine(struct define_s *define);
int PC_ExpandDefineIntoSource( source_t *source, token_t *deftoken, struct define_s *define );
token_t * __attribute__(( cdecl )) PC_ClearTokenWhiteSpace(token_t *token);
void __attribute__(( cdecl )) PC_AddGlobalDefinesToSource(source_t *source);
int __attribute__(( cdecl )) PC_Directive_ifdef(source_t *source);
int __attribute__(( cdecl )) PC_Directive_ifndef(source_t *source);
int __attribute__(( cdecl )) PC_Directive_endif(source_t *source);
int __attribute__(( cdecl )) PC_Directive_if(source_t *source);
int __attribute__(( cdecl )) PC_Directive_line(source_t *source);
int __attribute__(( cdecl )) PC_Directive_pragma(source_t *source);
#endif	/* decl order: l_precomp_mp.c */
int PC_AddGlobalDefine( const char *string );

/* l_script_mp.c -- the file loader beneath the precompiler. */
script_t *LoadScriptFile( const char *filename );
/* l_precomp_mp.c -- the directive readers and the source handle interface */
int PC_ReadDirective( void *source );
int PC_ReadDollarDirective( void *source );
source_t *LoadSourceFile( const char *filename );
int PC_LoadSourceHandle( const char *filename );
int PC_FreeSourceHandle( int handle );
int PC_ReadTokenHandle( int handle, pc_token_t *pc_token );
int PC_SourceFileAndLine( int handle, char *filename, int *line );
void PC_CheckOpenSourceHandles( void );

/* l_script_mp.c -- the tokenizer */
void    PS_CreatePunctuationTable( script_t *script, punctuation_t *punctuations );
#ifdef DECL_ORDER_L_SCRIPT_MP	/* decl order: l_script_mp.c */
int PS_ExpectAnyToken( script_t *script, token_t *token );
int PS_CheckTokenType( script_t *script, int type, int subtype, token_t *token );
void PS_UnreadLastToken( script_t *script );
void PS_UnreadToken( script_t *script, token_t *token );
char PS_NextWhiteSpaceChar( script_t *script );
void SetScriptPunctuations( script_t *script, punctuation_t *p );
void SetScriptFlags( script_t *script, int flags );
int GetScriptFlags( script_t *script );
void ResetScript( script_t *script );
int EndOfScript( script_t *script );
char *PunctuationFromNum( script_t *script, int num );
void FreeScript( script_t *script );
void PS_SetBaseFolder( char *path );
int PS_ReadName( script_t *script, token_t *token );
int PS_ReadPrimitive( script_t *script, token_t *token );
int NumLinesCrossed( script_t *script );
#endif	/* decl order: l_script_mp.c */
char   *PunctuationFromNum( script_t *script, int num );
void QDECL ScriptError( script_t *script, char *str, ... );
void QDECL ScriptWarning( script_t *script, char *str, ... );
void    SetScriptPunctuations( script_t *script, punctuation_t *p );
int     PS_ReadWhiteSpace( script_t *script );
int     PS_ReadEscapeCharacter( script_t *script, char *ch );
int     PS_ReadString( script_t *script, token_t *token, int quote );
int     PS_ReadName( script_t *script, token_t *token );
void    NumberValue( char *string, int subtype, unsigned long *intvalue, long double *floatvalue );
int     PS_ReadNumber( script_t *script, token_t *token );
int     PS_ReadLiteral( script_t *script, token_t *token );
int     PS_ReadPunctuation( script_t *script, token_t *token );
int     PS_ReadPrimitive( script_t *script, token_t *token );
int     PS_ReadToken( script_t *script, token_t *token );
int     PS_ExpectTokenString( script_t *script, char *string );
int     PS_ExpectTokenType( script_t *script, int type, int subtype, token_t *token );
int     PS_ExpectAnyToken( script_t *script, token_t *token );
int     PS_CheckTokenString( script_t *script, char *string );
int     PS_CheckTokenType( script_t *script, int type, int subtype, token_t *token );
int     PS_SkipUntilString( script_t *script, char *string );
void    PS_UnreadLastToken( script_t *script );
void    PS_UnreadToken( script_t *script, token_t *token );
char    PS_NextWhiteSpaceChar( script_t *script );
long double ReadSignedFloat( script_t *script );
signed long int ReadSignedInt( script_t *script );
void    SetScriptFlags( script_t *script, int flags );
int     GetScriptFlags( script_t *script );
void    ResetScript( script_t *script );
int     EndOfScript( script_t *script );
int     NumLinesCrossed( script_t *script );
int     ScriptSkipTo( script_t *script, char *value );
script_t *LoadScriptMemory( char *ptr, int length, char *name );
void    FreeScript( script_t *script );
void    PS_SetBaseFolder( char *path );

/* remove any leading and trailing double / single quotes from the token */
void    StripDoubleQuotes( char *string );
void    StripSingleQuotes( char *string );

/* the script base folder: set by PC_SetBaseFolder, used by LoadScriptFile */
extern char pc_baseFolder[64];

#endif /* __L_SCRIPT_H__ */
