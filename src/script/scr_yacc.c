#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include "../qcommon/qcommon.h"
#include "scr_local.h"
/* ---- module-owned globals ---- */
extern FILE *yyout;
static int g_parseTreeRoot;
static int g_sourceCharPos;
static int g_scriptText;
static int g_sourcePos;
static unsigned char yy_hold_char;
static int yy_n_chars;
static int yy_did_buffer_switch_on_eof;
static int yy_last_accepting_state;
static int yy_last_accepting_cpos;
extern int yy_c_buf_p;	/* defined with flex's initialiser after the byacc tables */
extern int yy_current_buffer;
int yychar;
extern int yyin;
#define yytext_ptr yytext
int yytext_ptr;
extern int yy_start;
int yyleng;
int yynerrs;

typedef unsigned int sval_t;

typedef union sval_u {
	int				type;
	sval_t			val;
	unsigned int	sourcePosValue;
	union sval_u	*node;
} sval_u;

typedef struct {
	sval_u			val;
	unsigned int	sourcePos;
} yystype;

typedef struct yy_buffer_state {
	FILE	*yy_input_file;
	char	*yy_ch_buf;
	char	*yy_buf_pos;
	unsigned int	yy_buf_size;	/* yy_size_t: the grow path divides unsigned */
	int		yy_n_chars;
	int		yy_is_our_buffer;
	int		yy_is_interactive;
	int		yy_at_bol;
	int		yy_fill_buffer;
	int		yy_buffer_status;
} *YY_BUFFER_STATE;

extern sval_u node1_( int type );
extern sval_u node_pos( unsigned int sourcePos );
extern sval_u node0( int type );
extern sval_u node1( int type, sval_u a );
extern sval_u node2( int type, sval_u a, sval_u b );
extern sval_u node2_( sval_u a, sval_u b );
extern sval_u node3( int type, sval_u a, sval_u b, sval_u c );
extern sval_u node4( int type, sval_u a, sval_u b, sval_u c, sval_u d );
extern sval_u node5( int type, sval_u a, sval_u b, sval_u c, sval_u d, sval_u e );
extern sval_u node6( int type, sval_u a, sval_u b, sval_u c, sval_u d, sval_u e, sval_u f );
extern sval_u linked_list_end( sval_u a );
extern sval_u prepend_node( sval_u a, sval_u list );
extern sval_u append_node( sval_u list, sval_u a );

void QDECL CompileError( unsigned int sourcePos, const char *format, ... );
unsigned short SL_GetLowercaseStringOfLen( const char *text, unsigned char user,
										   unsigned int size, int type );
unsigned short SL_GetStringOfLen( const char *text, unsigned char user,
								  unsigned int size, int type );

#define yyleng					yyleng
#define yynerrs					yynerrs
#define yy_start				yy_start
#define yyout					yyout
#define yy_init					yy_init
#define yy_last_accepting_cpos	yy_last_accepting_cpos
#define yy_last_accepting_state	yy_last_accepting_state
#define g_parseTreeRoot			g_parseTreeRoot
#define g_sourceCharPos			g_sourceCharPos
#define g_scriptText			g_scriptText
#define g_scrStatementCount		scrCompilePub_scriptCount

#define YY_CURRENT_BUFFER	((YY_BUFFER_STATE)(unsigned int)yy_current_buffer)
#define YY_CBUF_P			((char *)(unsigned int)yy_c_buf_p)
#define YY_TEXT				((char *)(unsigned int)yytext_ptr)

yystype yylval;

#define YY_BUF_SIZE			16384
#define YY_END_OF_BUFFER	94
#define YY_JAM_BASE			395
#define YY_META_THRESHOLD	245
#define YY_JAM_STATE		244

#define EOB_ACT_CONTINUE_SCAN	0
#define EOB_ACT_END_OF_FILE		1
#define EOB_ACT_LAST_MATCH		2

#define YYFLAG			(-32768)
#define YYLAST			1066
#define YYNTBASE		90
#define YYMAXUTOK		343
#define YYUNDEFTOK		115
#define YYTERROR		1
#define YYEMPTY			(-2)
#define YYMAXDEPTH		10000
#define YYERRTOKEN		257

void					ScriptParse( const char *text, int *parseTree );

void					yyrestart( FILE *input_file );
void					yy_switch_to_buffer( YY_BUFFER_STATE new_buffer );
void					yy_load_buffer_state( void );
YY_BUFFER_STATE			yy_create_buffer( FILE *file, int size );
void					yy_delete_buffer( YY_BUFFER_STATE b );
void					yy_init_buffer( YY_BUFFER_STATE b, FILE *file );
void					yy_flush_buffer( YY_BUFFER_STATE b );
YY_BUFFER_STATE			yy_scan_buffer( char *base, unsigned int size );
YY_BUFFER_STATE			yy_scan_string( const char *str );
YY_BUFFER_STATE			yy_scan_bytes( const char *bytes, int len );

static void				*yy_flex_alloc( size_t size );
static void				*yy_flex_realloc( void *ptr, size_t size );
static void				yy_flex_free( void *ptr );

static int				yy_get_previous_state( void );
static int				yy_try_NUL_trans( int yy_current_state );
static int				yy_get_next_buffer( void );
static void				yy_fatal_error( const char *msg );

int						yywrap( void );
int						yylex( void );
int						yyparse( void );

static short			TextValue( int length, const char *text );
void					StringValue( const char *str, int len );
static int				yyerror( const char *msg );

extern int yy_init;

static const short yy_accept[248] = {
	0, 0, 0, 0, 0, 0, 0, 94, 92, 1, 4, 33,
	92, 43, 32, 19, 11, 12, 30, 28, 37, 29, 38, 31,
	35, 40, 42, 22, 41, 23, 39, 90, 13, 14, 18, 90,
	90, 90, 90, 90, 90, 90, 90, 90, 90, 90, 90, 90,
	90, 90, 9, 17, 10, 34, 3, 3, 4, 21, 0, 7,
	0, 89, 0, 0, 67, 0, 16, 60, 0, 0, 0, 0,
	65, 56, 63, 57, 64, 36, 0, 88, 6, 5, 66, 0,
	35, 0, 75, 26, 24, 20, 25, 27, 90, 0, 59, 90,
	90, 90, 90, 90, 84, 90, 90, 90, 90, 90, 52, 90,
	90, 90, 90, 90, 90, 90, 90, 90, 90, 58, 15, 2,
	0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 5, 0,
	36, 61, 62, 91, 90, 90, 90, 90, 90, 90, 90, 90,
	55, 90, 90, 90, 90, 90, 90, 90, 90, 90, 90, 90,
	0, 0, 0, 0, 0, 0, 0, 91, 51, 90, 80, 90,
	90, 53, 90, 90, 50, 90, 90, 90, 48, 90, 90, 87,
	90, 45, 90, 0, 0, 0, 0, 69, 0, 72, 82, 90,
	90, 85, 86, 49, 90, 90, 90, 90, 90, 90, 54, 0,
	0, 68, 0, 0, 90, 90, 78, 44, 79, 46, 90, 90,
	0, 0, 70, 0, 90, 81, 90, 90, 0, 0, 71, 83,
	90, 76, 74, 0, 47, 90, 0, 90, 0, 90, 0, 90,
	0, 77, 0, 73, 0, 0, 0, 0,
};

static const int yy_ec[256] = {
	0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 1,
	1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 2, 4, 5, 6,
	1, 7, 8, 1, 9, 10, 11, 12, 13, 14, 15, 16,
	17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 18, 19,
	20, 21, 22, 23, 1, 24, 24, 24, 24, 25, 24, 24,
	24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24,
	24, 24, 24, 24, 24, 24, 24, 26, 27, 28, 29, 30,
	1, 31, 32, 33, 34, 35, 36, 37, 38, 39, 24, 40,
	41, 42, 43, 44, 24, 24, 45, 46, 47, 48, 49, 50,
	24, 51, 52, 53, 54, 55, 56, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1,
};

static const int yy_meta[58] = {
	0, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 3, 1, 1, 1, 1, 1, 1,
	4, 4, 1, 3, 1, 1, 4, 4, 4, 4, 4, 4,
	4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
	4, 4, 4, 4, 4, 1, 1, 1, 1, 0,
};

static const short yy_base[256] = {
	0, 391, 390, 0, 0, 54, 55, 392, 395, 395, 389, 369,
	54, 44, 368, 56, 37, 395, 367, 50, 395, 49, 50, 68,
	63, 369, 395, 65, 365, 69, 395, 358, 395, 395, 363, 55,
	60, 66, 67, 72, 73, 41, 76, 74, 79, 81, 87, 80,
	92, 93, 395, 74, 395, 395, 395, 367, 380, 395, 116, 395,
	0, 395, 338, 334, 395, 121, 395, 395, 335, 337, 334, 329,
	395, 395, 395, 395, 395, 113, 336, 395, 395, 0, 395, 357,
	117, 127, 395, 352, 395, 395, 395, 351, 344, 0, 395, 106,
	119, 109, 113, 122, 343, 120, 123, 124, 125, 126, 342, 132,
	133, 135, 134, 137, 140, 136, 144, 147, 150, 395, 395, 395,
	329, 328, 164, 395, 0, 322, 321, 317, 318, 310, 0, 344,
	343, 395, 395, 332, 145, 152, 161, 146, 163, 165, 168, 170,
	331, 171, 172, 174, 175, 178, 177, 176, 182, 183, 181, 188,
	315, 313, 314, 323, 343, 313, 316, 323, 322, 192, 321, 194,
	193, 320, 195, 199, 319, 198, 200, 203, 318, 204, 213, 317,
	215, 208, 218, 296, 305, 331, 293, 395, 296, 395, 311, 216,
	219, 310, 309, 308, 220, 222, 223, 229, 225, 227, 307, 288,
	302, 395, 321, 293, 230, 235, 302, 301, 300, 299, 231, 240,
	290, 293, 395, 313, 241, 295, 242, 243, 286, 273, 395, 285,
	245, 246, 395, 267, 267, 256, 251, 248, 245, 253, 246, 258,
	255, 262, 94, 395, 395, 296, 300, 304, 306, 310, 314, 123,
	316, 0, 0, 0,
};

static const short yy_def[256] = {
	0, 245, 245, 244, 3, 246, 246, 244, 244, 244, 244, 244,
	247, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 248, 244, 244, 244, 248,
	248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248,
	248, 248, 244, 244, 244, 244, 244, 244, 244, 244, 247, 244,
	247, 244, 244, 244, 244, 249, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 250, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 248, 251, 244, 248,
	248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248,
	248, 248, 248, 248, 248, 248, 248, 248, 248, 244, 244, 244,
	244, 244, 249, 244, 249, 244, 244, 244, 244, 244, 250, 244,
	244, 244, 244, 252, 248, 248, 248, 248, 248, 248, 248, 248,
	248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248,
	244, 244, 244, 244, 244, 244, 244, 252, 248, 248, 248, 248,
	248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248,
	248, 248, 248, 244, 244, 244, 244, 244, 244, 244, 248, 248,
	248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 248, 244,
	244, 244, 244, 244, 248, 248, 248, 248, 248, 248, 248, 248,
	244, 244, 244, 244, 248, 248, 248, 248, 244, 244, 244, 248,
	248, 248, 244, 244, 248, 248, 244, 248, 244, 248, 244, 248,
	244, 248, 244, 244, 0, 244, 244, 244, 244, 244, 244, 244,
	244, 0, 0, 0,
};

static const short yy_nxt[452] = {
	0, 8, 10, 9, 11, 12, 13, 14, 15, 16, 17, 18,
	19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
	31, 31, 32, 8, 33, 34, 31, 35, 36, 37, 38, 39,
	40, 41, 31, 42, 31, 43, 31, 44, 31, 45, 46, 47,
	48, 31, 49, 31, 31, 50, 51, 52, 53, 9, 9, 59,
	61, 65, 73, 75, 66, 55, 55, 77, 93, 68, 76, 74,
	105, 69, 79, 62, 70, 67, 83, 80, 84, 60, 93, 71,
	81, 87, 88, 93, 85, 82, 90, 91, 63, 93, 93, 117,
	78, 97, 95, 93, 93, 93, 99, 93, 103, 96, 93, 93,
	93, 107, 98, 100, 106, 101, 93, 102, 109, 104, 112, 93,
	93, 59, 110, 108, 115, 113, 123, 135, 118, 243, 77, 116,
	83, 93, 84, 114, 93, 111, 85, 131, 93, 131, 85, 60,
	132, 136, 93, 93, 124, 93, 93, 93, 93, 93, 137, 138,
	139, 142, 140, 93, 93, 93, 93, 93, 93, 143, 141, 93,
	145, 123, 144, 93, 93, 93, 93, 149, 150, 93, 153, 93,
	147, 146, 148, 165, 152, 151, 154, 164, 93, 155, 93, 124,
	93, 167, 168, 93, 166, 93, 93, 93, 169, 93, 93, 93,
	93, 93, 172, 173, 93, 93, 93, 178, 170, 174, 176, 93,
	171, 179, 180, 93, 93, 93, 93, 175, 177, 93, 93, 93,
	181, 182, 93, 93, 190, 191, 194, 93, 196, 198, 193, 195,
	93, 192, 93, 93, 199, 93, 93, 93, 197, 93, 93, 200,
	93, 202, 93, 201, 93, 93, 93, 208, 209, 212, 93, 213,
	214, 211, 215, 93, 93, 93, 93, 210, 93, 93, 222, 93,
	227, 228, 220, 232, 93, 223, 221, 93, 229, 93, 239, 235,
	233, 93, 242, 240, 238, 236, 93, 237, 241, 8, 8, 8,
	8, 54, 54, 54, 54, 58, 234, 58, 58, 92, 92, 122,
	93, 122, 122, 130, 231, 130, 130, 163, 163, 230, 93, 226,
	225, 224, 93, 93, 93, 93, 219, 218, 217, 216, 93, 93,
	93, 93, 93, 207, 206, 205, 204, 203, 93, 93, 93, 93,
	93, 93, 93, 189, 188, 187, 186, 185, 184, 183, 93, 93,
	132, 132, 162, 161, 160, 159, 158, 157, 156, 93, 93, 93,
	134, 133, 77, 129, 128, 127, 126, 125, 121, 120, 56, 119,
	94, 93, 89, 86, 72, 64, 57, 56, 244, 9, 9, 7,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244,
};

static const short yy_chk[452] = {
	0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 5, 6, 12,
	13, 15, 19, 21, 15, 5, 6, 22, 41, 16, 21, 19,
	41, 16, 23, 13, 16, 15, 24, 23, 24, 12, 35, 16,
	23, 27, 27, 36, 24, 23, 29, 29, 13, 37, 38, 51,
	22, 37, 35, 39, 40, 43, 38, 42, 40, 36, 44, 47,
	45, 43, 37, 38, 42, 39, 46, 39, 45, 40, 47, 48,
	49, 58, 46, 44, 49, 47, 65, 251, 51, 242, 77, 49,
	84, 95, 84, 48, 97, 46, 77, 85, 98, 85, 84, 58,
	85, 95, 96, 101, 65, 99, 102, 103, 104, 105, 96, 97,
	98, 102, 99, 107, 108, 110, 109, 113, 111, 103, 101, 112,
	105, 122, 104, 114, 136, 139, 115, 110, 111, 116, 114, 137,
	108, 107, 109, 137, 113, 112, 115, 136, 138, 116, 140, 122,
	141, 139, 140, 142, 138, 143, 145, 146, 141, 147, 148, 151,
	150, 149, 145, 146, 154, 152, 153, 151, 142, 147, 149, 155,
	143, 152, 153, 165, 168, 167, 170, 148, 150, 173, 171, 174,
	154, 155, 175, 177, 165, 167, 171, 181, 174, 177, 170, 173,
	178, 168, 180, 191, 178, 182, 192, 196, 175, 197, 198, 180,
	200, 182, 201, 181, 199, 208, 214, 191, 192, 198, 209, 199,
	200, 197, 201, 215, 220, 222, 223, 196, 228, 229, 214, 235,
	220, 222, 208, 228, 237, 215, 209, 233, 223, 239, 237, 233,
	229, 241, 240, 238, 236, 234, 232, 235, 239, 245, 245, 245,
	245, 246, 246, 246, 246, 247, 231, 247, 247, 248, 248, 249,
	227, 249, 249, 250, 225, 250, 250, 252, 252, 224, 221, 219,
	217, 216, 213, 212, 211, 210, 207, 206, 204, 203, 202, 195,
	194, 193, 190, 188, 186, 185, 184, 183, 179, 176, 172, 169,
	166, 164, 163, 162, 161, 160, 159, 158, 157, 156, 144, 135,
	132, 131, 129, 128, 127, 126, 125, 121, 120, 106, 100, 92,
	91, 87, 83, 78, 71, 70, 69, 68, 63, 62, 56, 55,
	34, 31, 28, 25, 18, 14, 11, 10, 7, 2, 1, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244, 244,
	244, 244, 244, 244, 244, 244, 244, 244,
};

#define YY_USER_ACTION \
	yylval.sourcePos = (unsigned int)g_sourceCharPos; \
	g_sourcePos = g_sourceCharPos; \
	g_sourceCharPos += yyleng

static short TextValue( int length, const char *text )
{
	short	id = (short)SL_GetLowercaseStringOfLen( text, 0, length + 1, 13 );

	*(unsigned short *)&yylval.val = (unsigned short)id;
	return id;
}

void StringValue( const char *str, int len )
{
	char	*buf;
	char	*s;

	buf = (char *)_alloca( len + 1 );
	s = buf;
	while ( len ) {
		if ( *str != '\\' ) {
			--len;
			*s = *str;
			++str;
			++s;
			continue;
		}
		--len;
		if ( !len ) {
			break;
		}
		++str;
		switch ( *str ) {
		case 'n':	*s = '\n'; break;
		case 'r':	*s = '\r'; break;
		case 't':	*s = '\t'; break;
		default:	*s = *str; break;
		}
		++s;
		--len;
		++str;
	}
	*s = '\0';

	*(unsigned short *)&yylval.val = SL_GetString_( buf, 0, 13 );
}

static int IntegerValue( const char *text )
{
	return sscanf( text, "%d", &yylval.val );
}

static int FloatValue( const char *text )
{
	return sscanf( text, "%f", &yylval.val );
}

int yylex( void )
{
	register int	yy_current_state;
	register char	*yy_cp;
	register char	*yy_bp;
	register int	yy_act;

	if ( yy_init ) {
		yy_init = 0;

		if ( !yy_start ) {
			yy_start = 1;
		}
		if ( !yyin ) {
			yyin = (int)stdin;
		}
		if ( !yyout ) {
			yyout = stdout;
		}
		if ( !yy_current_buffer ) {
			yy_current_buffer = (int)yy_create_buffer( (FILE *)(unsigned int)yyin, YY_BUF_SIZE );
		}
		yy_load_buffer_state();
	}

	for ( ;; ) {
		yy_cp = YY_CBUF_P;

		*yy_cp = (char)yy_hold_char;

		yy_bp = yy_cp;
		yy_current_state = yy_start;

yy_match:
		do {
			unsigned char	yy_c = (unsigned char)yy_ec[(unsigned char)*yy_cp];

			if ( yy_accept[yy_current_state] ) {
				yy_last_accepting_state = yy_current_state;
				yy_last_accepting_cpos = (int)yy_cp;
			}
			while ( yy_chk[yy_base[yy_current_state] + yy_c] != yy_current_state ) {
				yy_current_state = yy_def[yy_current_state];
				if ( yy_current_state >= YY_META_THRESHOLD ) {
					yy_c = (unsigned char)yy_meta[yy_c];
				}
			}
			yy_current_state = yy_nxt[yy_base[yy_current_state] + yy_c];
			++yy_cp;
		} while ( yy_base[yy_current_state] != YY_JAM_BASE );

yy_find_action:
		yy_act = yy_accept[yy_current_state];
		if ( yy_act == 0 ) {
			yy_cp = (char *)(unsigned int)yy_last_accepting_cpos;
			yy_current_state = yy_last_accepting_state;
			yy_act = yy_accept[yy_current_state];
		}

		yytext_ptr = (int)yy_bp;
		yyleng = (int)( yy_cp - yy_bp );
		yy_hold_char = (unsigned char)*yy_cp;
		*yy_cp = '\0';
		yy_c_buf_p = (int)yy_cp;

do_action:
		switch ( yy_act ) {

		case 0:
			*yy_cp = (char)yy_hold_char;
			yy_cp = (char *)(unsigned int)yy_last_accepting_cpos;
			yy_current_state = yy_last_accepting_state;
			goto yy_find_action;

		case 1:  YY_USER_ACTION; break;
		case 2:  YY_USER_ACTION; yy_start = 3; break;
		case 3:  YY_USER_ACTION; break;
		case 4:  YY_USER_ACTION; break;
		case 5:  YY_USER_ACTION; break;
		case 6:  YY_USER_ACTION; yy_start = 5; break;

		case 7:  YY_USER_ACTION; StringValue( YY_TEXT + 1, yyleng - 2 ); return 259;
		case 8:  YY_USER_ACTION; StringValue( YY_TEXT + 2, yyleng - 3 ); return 260;

		case 9:  YY_USER_ACTION; return 261;
		case 10: YY_USER_ACTION; return 262;
		case 11: YY_USER_ACTION; return 263;
		case 12: YY_USER_ACTION; return 264;
		case 13: YY_USER_ACTION; return 265;
		case 14: YY_USER_ACTION; return 266;
		case 15: YY_USER_ACTION; return 267;
		case 16: YY_USER_ACTION; return 268;
		case 17: YY_USER_ACTION; return 269;
		case 18: YY_USER_ACTION; return 270;
		case 19: YY_USER_ACTION; return 271;
		case 20: YY_USER_ACTION; return 272;
		case 21: YY_USER_ACTION; return 273;
		case 22: YY_USER_ACTION; return 274;
		case 23: YY_USER_ACTION; return 275;
		case 24: YY_USER_ACTION; return 276;
		case 25: YY_USER_ACTION; return 277;
		case 26: YY_USER_ACTION; return 278;
		case 27: YY_USER_ACTION; return 279;
		case 28: YY_USER_ACTION; return 280;
		case 29: YY_USER_ACTION; return 281;
		case 30: YY_USER_ACTION; return 282;
		case 31: YY_USER_ACTION; return 283;
		case 32: YY_USER_ACTION; return 284;
		case 33: YY_USER_ACTION; return 285;
		case 34: YY_USER_ACTION; return 286;

		case 35: YY_USER_ACTION; IntegerValue( YY_TEXT ); return 287;
		case 36: YY_USER_ACTION; FloatValue( YY_TEXT ); return 288;

		case 37: YY_USER_ACTION; return 290;
		case 38: YY_USER_ACTION; return 289;
		case 39: YY_USER_ACTION; return 295;
		case 40: YY_USER_ACTION; return 291;
		case 41: YY_USER_ACTION; return 294;
		case 42: YY_USER_ACTION; return 292;
		case 43: YY_USER_ACTION; return 293;
		case 44: YY_USER_ACTION; return 296;
		case 45: YY_USER_ACTION; return 297;
		case 46: YY_USER_ACTION; return 298;
		case 47: YY_USER_ACTION; return 299;
		case 48: YY_USER_ACTION; return 300;
		case 49: YY_USER_ACTION; return 301;
		case 50: YY_USER_ACTION; return 302;
		case 51: YY_USER_ACTION; return 303;
		case 52: YY_USER_ACTION; return 304;
		case 53: YY_USER_ACTION; return 305;
		case 54: YY_USER_ACTION; return 306;
		case 55: YY_USER_ACTION; return 307;
		case 56: YY_USER_ACTION; return 308;
		case 57: YY_USER_ACTION; return 309;
		case 58: YY_USER_ACTION; return 310;
		case 59: YY_USER_ACTION; return 311;
		case 60: YY_USER_ACTION; return 312;
		case 61: YY_USER_ACTION; return 313;
		case 62: YY_USER_ACTION; return 314;
		case 63: YY_USER_ACTION; return 315;
		case 64: YY_USER_ACTION; return 316;
		case 65: YY_USER_ACTION; return 317;
		case 66: YY_USER_ACTION; return 318;
		case 67: YY_USER_ACTION; return 319;
		case 68: YY_USER_ACTION; return 320;
		case 69: YY_USER_ACTION; return 321;
		case 70: YY_USER_ACTION; return 322;
		case 71: YY_USER_ACTION; return 323;
		case 72: YY_USER_ACTION; return 324;
		case 73: YY_USER_ACTION; return 325;
		case 74: YY_USER_ACTION; return 326;
		case 75: YY_USER_ACTION; return 327;
		case 76: YY_USER_ACTION; return 329;
		case 77: YY_USER_ACTION; return 330;
		case 78: YY_USER_ACTION; return 331;
		case 79: YY_USER_ACTION; return 332;
		case 80: YY_USER_ACTION; return 333;
		case 81: YY_USER_ACTION; return 334;
		case 82: YY_USER_ACTION; return 335;
		case 83: YY_USER_ACTION; return 336;
		case 84: YY_USER_ACTION; return 337;
		case 85: YY_USER_ACTION; return 338;
		case 86: YY_USER_ACTION; return 339;
		case 87: YY_USER_ACTION; return 340;
		case 88: YY_USER_ACTION; return 341;
		case 89: YY_USER_ACTION; return 342;

		case 90: YY_USER_ACTION; TextValue( yyleng, YY_TEXT ); return 258;
		case 91: YY_USER_ACTION; TextValue( yyleng, YY_TEXT ); return 328;

		case 92:
			YY_USER_ACTION;
			CompileError( g_sourcePos, "bad token '%s'", YY_TEXT );
			return 257;

		case 93:
			YY_USER_ACTION;
			fwrite( YY_TEXT, yyleng, 1, (FILE *)(unsigned int)yyout );
			break;

		case 95:
		case 96:
		case 97:
			return 0;

		case YY_END_OF_BUFFER:
		{
			int	yy_amount_of_matched_text = (int)( yy_cp - YY_TEXT ) - 1;

			*yy_cp = (char)yy_hold_char;

			if ( YY_CURRENT_BUFFER->yy_buffer_status == 0  ) {
				yy_n_chars = YY_CURRENT_BUFFER->yy_n_chars;
				YY_CURRENT_BUFFER->yy_input_file = (FILE *)(unsigned int)yyin;
				YY_CURRENT_BUFFER->yy_buffer_status = 1 ;
			}

			if ( YY_CBUF_P <= &YY_CURRENT_BUFFER->yy_ch_buf[yy_n_chars] ) {
				int	yy_next_state;

				yy_c_buf_p = (int)( YY_TEXT + yy_amount_of_matched_text );
				yy_current_state = yy_get_previous_state();
				yy_next_state = yy_try_NUL_trans( yy_current_state );
				yy_bp = YY_TEXT;

				if ( yy_next_state ) {
					yy_cp = (char *)(unsigned int)++yy_c_buf_p;
					yy_current_state = yy_next_state;
					goto yy_match;
				} else {
					yy_cp = YY_CBUF_P;
					goto yy_find_action;
				}
			} else switch ( yy_get_next_buffer() ) {
			case EOB_ACT_END_OF_FILE:
				yy_did_buffer_switch_on_eof = 0;
				if ( yywrap() ) {
					yy_c_buf_p = yytext_ptr;
					yy_act = YY_END_OF_BUFFER + ( yy_start - 1 ) / 2 + 1;
					goto do_action;
				} else {
					if ( !yy_did_buffer_switch_on_eof ) {
						yyrestart( (FILE *)(unsigned int)yyin );
					}
				}
				break;

			case EOB_ACT_CONTINUE_SCAN:
				yy_c_buf_p = (int)( YY_TEXT + yy_amount_of_matched_text );
				yy_current_state = yy_get_previous_state();
				yy_cp = YY_CBUF_P;
				yy_bp = YY_TEXT;
				goto yy_match;

			case EOB_ACT_LAST_MATCH:
				yy_c_buf_p = (int)( &YY_CURRENT_BUFFER->yy_ch_buf[yy_n_chars] );
				yy_current_state = yy_get_previous_state();
				yy_cp = YY_CBUF_P;
				yy_bp = YY_TEXT;
				goto yy_find_action;
			}
			break;
		}

		default:
			yy_fatal_error( "fatal flex scanner internal error--no action found" );
		}
	}
}

static int yy_get_previous_state( void )
{
	int				yy_current_state;
	unsigned char	yy_c;
	char			*yy_cp;

	yy_current_state = yy_start;

	for ( yy_cp = YY_TEXT; yy_cp < YY_CBUF_P; ++yy_cp ) {
		yy_c = (unsigned char)( *yy_cp ? yy_ec[(unsigned char)*yy_cp] : 1 );

		if ( yy_accept[yy_current_state] ) {
			yy_last_accepting_state = yy_current_state;
			yy_last_accepting_cpos = (int)yy_cp;
		}
		while ( yy_chk[yy_base[yy_current_state] + yy_c] != yy_current_state ) {
			yy_current_state = yy_def[yy_current_state];
			if ( yy_current_state >= YY_META_THRESHOLD ) {
				yy_c = (unsigned char)yy_meta[yy_c];
			}
		}
		yy_current_state = yy_nxt[yy_base[yy_current_state] + yy_c];
	}

	return yy_current_state;
}

static int yy_try_NUL_trans( int yy_current_state )
{
	int				yy_is_jam;
	int				yy_cp = yy_c_buf_p;
	unsigned char	yy_c = 1;

	if ( yy_accept[yy_current_state] ) {
		yy_last_accepting_state = yy_current_state;
		yy_last_accepting_cpos = yy_cp;
	}
	while ( yy_chk[yy_base[yy_current_state] + yy_c] != yy_current_state ) {
		yy_current_state = yy_def[yy_current_state];
		if ( yy_current_state >= YY_META_THRESHOLD ) {
			yy_c = (unsigned char)yy_meta[yy_c];
		}
	}
	yy_current_state = yy_nxt[yy_base[yy_current_state] + yy_c];
	yy_is_jam = ( yy_current_state == YY_JAM_STATE );

	return yy_is_jam ? 0 : yy_current_state;
}

static int yy_get_next_buffer( void )
{
	char	*dest = YY_CURRENT_BUFFER->yy_ch_buf;
	char	*source = YY_TEXT;
	int		number_to_move, i;
	int		ret_val;

	if ( YY_CBUF_P > &YY_CURRENT_BUFFER->yy_ch_buf[yy_n_chars + 1] ) {
		yy_fatal_error( "fatal flex scanner internal error--end of buffer missed" );
	}

	if ( YY_CURRENT_BUFFER->yy_fill_buffer == 0 ) {
		if ( YY_CBUF_P - YY_TEXT == 1 ) {
			return EOB_ACT_END_OF_FILE;
		} else {
			return EOB_ACT_LAST_MATCH;
		}
	}

	number_to_move = (int)( YY_CBUF_P - YY_TEXT ) - 1;

	for ( i = 0; i < number_to_move; ++i ) {
		*( dest++ ) = *( source++ );
	}

	if ( YY_CURRENT_BUFFER->yy_buffer_status == 2 ) {
		YY_CURRENT_BUFFER->yy_n_chars = yy_n_chars = 0;
	} else {
		int	num_to_read = YY_CURRENT_BUFFER->yy_buf_size - number_to_move - 1;

		while ( num_to_read <= 0 ) {
			YY_BUFFER_STATE	b = YY_CURRENT_BUFFER;
			int				yy_c_buf_p_offset = (int)( YY_CBUF_P - b->yy_ch_buf );

			if ( b->yy_is_our_buffer ) {
				int	new_size = b->yy_buf_size * 2;

				if ( new_size <= 0 ) {
					b->yy_buf_size += b->yy_buf_size / 8;
				} else {
					b->yy_buf_size *= 2;
				}
				b->yy_ch_buf = (char *)yy_flex_realloc( (void *)b->yy_ch_buf, b->yy_buf_size + 2 );
			} else {
				b->yy_ch_buf = NULL;
			}

			if ( !b->yy_ch_buf ) {
				yy_fatal_error( "fatal error - scanner input buffer overflow" );
			}

			yy_c_buf_p = (int)&b->yy_ch_buf[yy_c_buf_p_offset];

			num_to_read = YY_CURRENT_BUFFER->yy_buf_size - number_to_move - 1;
		}

		if ( num_to_read > 8192 ) {
			num_to_read = 8192;
		}

		/* YY_INPUT: read one line from the script text */
		{
			char	c = '*';
			int		n;

			for ( n = 0; n < num_to_read && ( c = *(char *)(unsigned int)( g_scriptText++ ) ) && c != '\n'; ++n ) {
				( &YY_CURRENT_BUFFER->yy_ch_buf[number_to_move] )[n] = c;
			}
			if ( c == '\n' ) {
				( &YY_CURRENT_BUFFER->yy_ch_buf[number_to_move] )[n++] = c;
			} else if ( !c ) {
				--g_scriptText;
			}
			yy_n_chars = n;
		}

		YY_CURRENT_BUFFER->yy_n_chars = yy_n_chars;
	}

	if ( yy_n_chars == 0 ) {
		if ( number_to_move == 0 ) {
			ret_val = EOB_ACT_END_OF_FILE;
			yyrestart( (FILE *)(unsigned int)yyin );
		} else {
			ret_val = EOB_ACT_LAST_MATCH;
			YY_CURRENT_BUFFER->yy_buffer_status = 2;
		}
	} else {
		ret_val = EOB_ACT_CONTINUE_SCAN;
	}

	yy_n_chars += number_to_move;
	YY_CURRENT_BUFFER->yy_ch_buf[yy_n_chars] = 0;
	YY_CURRENT_BUFFER->yy_ch_buf[yy_n_chars + 1] = 0;

	yytext_ptr = (int)&YY_CURRENT_BUFFER->yy_ch_buf[0];

	return ret_val;
}

static int input( void )
{
	int		c;

	*YY_CBUF_P = (char)yy_hold_char;

	if ( *YY_CBUF_P == 0 ) {
		if ( YY_CBUF_P < &YY_CURRENT_BUFFER->yy_ch_buf[yy_n_chars] ) {
			*YY_CBUF_P = '\0';
		} else {
			int offset = YY_CBUF_P - YY_TEXT;
			++yy_c_buf_p;

			switch ( yy_get_next_buffer() ) {
			case EOB_ACT_LAST_MATCH:
				yyrestart( (FILE *)(unsigned int)yyin );
			case EOB_ACT_END_OF_FILE:
				if ( yywrap() ) {
					return EOF;
				}
				if ( !yy_did_buffer_switch_on_eof ) {
					yyrestart( (FILE *)(unsigned int)yyin );
				}
				return input();
			case EOB_ACT_CONTINUE_SCAN:
				yy_c_buf_p = (int)( YY_TEXT + offset );
				break;
			}
		}
	}

	c = *(unsigned char *)YY_CBUF_P;
	*YY_CBUF_P = '\0';
	++yy_c_buf_p;
	yy_hold_char = (unsigned char)*YY_CBUF_P;

	return c;
}

void yyrestart( FILE *input_file )
{
	if ( !yy_current_buffer ) {
		yy_current_buffer = (int)yy_create_buffer( (FILE *)(unsigned int)yyin, YY_BUF_SIZE );
	}
	yy_init_buffer( YY_CURRENT_BUFFER, input_file );
	yy_load_buffer_state();
}

void yy_switch_to_buffer( YY_BUFFER_STATE new_buffer )
{
	if ( YY_CURRENT_BUFFER == new_buffer ) {
		return;
	}

	if ( yy_current_buffer ) {
		*YY_CBUF_P = (char)yy_hold_char;
		YY_CURRENT_BUFFER->yy_buf_pos = YY_CBUF_P;
		YY_CURRENT_BUFFER->yy_n_chars = yy_n_chars;
	}

	yy_current_buffer = (int)new_buffer;
	yy_load_buffer_state();

	yy_did_buffer_switch_on_eof = 1;
}

void yy_load_buffer_state( void )
{
	yy_n_chars = YY_CURRENT_BUFFER->yy_n_chars;
	yytext_ptr = yy_c_buf_p = (int)YY_CURRENT_BUFFER->yy_buf_pos;
	yyin = (int)YY_CURRENT_BUFFER->yy_input_file;
	yy_hold_char = (unsigned char)*YY_CBUF_P;
}

YY_BUFFER_STATE yy_create_buffer( FILE *file, int size )
{
	YY_BUFFER_STATE	b;

	b = (YY_BUFFER_STATE)yy_flex_alloc( sizeof( struct yy_buffer_state ) );
	if ( !b ) {
		yy_fatal_error( "out of dynamic memory in yy_create_buffer()" );
	}

	b->yy_buf_size = size;

	b->yy_ch_buf = (char *)yy_flex_alloc( b->yy_buf_size + 2 );
	if ( !b->yy_ch_buf ) {
		yy_fatal_error( "out of dynamic memory in yy_create_buffer()" );
	}

	b->yy_is_our_buffer = 1;

	yy_init_buffer( b, file );

	return b;
}

void yy_delete_buffer( YY_BUFFER_STATE b )
{
	if ( !b ) {
		return;
	}

	if ( b == YY_CURRENT_BUFFER ) {
		yy_current_buffer = 0;
	}
	if ( b->yy_is_our_buffer ) {
		yy_flex_free( b->yy_ch_buf );
	}
	yy_flex_free( b );
}

void yy_init_buffer( YY_BUFFER_STATE b, FILE *file )
{
	yy_flush_buffer( b );

	b->yy_input_file = file;
	b->yy_fill_buffer = 1;
	b->yy_is_interactive = file ? ( _isatty( fileno( file ) ) > 0 ) : 0;
}

void yy_flush_buffer( YY_BUFFER_STATE b )
{
	if ( !b ) {
		return;
	}

	b->yy_n_chars = 0;

	b->yy_ch_buf[0] = 0;
	b->yy_ch_buf[1] = 0;

	b->yy_buf_pos = b->yy_ch_buf;
	b->yy_at_bol = 1;
	b->yy_buffer_status = 0 ;

	if ( b == YY_CURRENT_BUFFER ) {
		yy_load_buffer_state();
	}
}

YY_BUFFER_STATE yy_scan_buffer( char *base, unsigned int size )
{
	YY_BUFFER_STATE	b;

	if ( size < 2 || base[size - 2] != 0 || base[size - 1] != 0 ) {
		return NULL;
	}

	b = (YY_BUFFER_STATE)yy_flex_alloc( sizeof( struct yy_buffer_state ) );
	if ( !b ) {
		yy_fatal_error( "out of dynamic memory in yy_scan_buffer()" );
	}

	b->yy_buf_size = size - 2;
	b->yy_n_chars = b->yy_buf_size;
	b->yy_ch_buf = base;
	b->yy_buf_pos = base;
	b->yy_is_our_buffer = 0;
	b->yy_input_file = NULL;
	b->yy_is_interactive = 0;
	b->yy_at_bol = 1;
	b->yy_fill_buffer = 0;
	b->yy_buffer_status = 0 ;

	yy_switch_to_buffer( b );

	return b;
}

YY_BUFFER_STATE yy_scan_string( const char *str )
{
	int	len;

	for ( len = 0; str[len]; ++len ) {
		;
	}
	return yy_scan_bytes( str, len );
}

YY_BUFFER_STATE yy_scan_bytes( const char *bytes, int len )
{
	YY_BUFFER_STATE	b;
	char			*buf;
	unsigned int	n;
	int				i;

	n = len + 2;
	buf = (char *)yy_flex_alloc( n );
	if ( !buf ) {
		yy_fatal_error( "out of dynamic memory in yy_scan_bytes()" );
	}

	for ( i = 0; i < len; ++i ) {
		buf[i] = bytes[i];
	}
	buf[len] = buf[len + 1] = 0;

	b = yy_scan_buffer( buf, n );
	if ( !b ) {
		yy_fatal_error( "bad buffer in yy_scan_bytes()" );
	}

	b->yy_is_our_buffer = 1;

	return b;
}

static void yy_fatal_error( const char *msg )
{
	fprintf( stderr, "%s\n", msg );
	exit( 2 );
}

void *yy_flex_alloc( size_t size )
{
	return malloc( size );
}

void *yy_flex_realloc( void *ptr, size_t size )
{
	return realloc( ptr, size );
}

void yy_flex_free( void *ptr )
{
	free( ptr );
}

static int yyerror( const char *msg )
{
	if ( !yychar ) {
		CompileError( g_sourcePos, "unexpected end of file found" );
	} else if ( yychar != YYERRTOKEN ) {
		CompileError( g_sourcePos, "bad syntax" );
	}
	return 0;
}

#define YYINITDEPTH		200

#define V( k )	( yyvsp[( k )].val )
#define P( k )	( yyvsp[( k )].sourcePos )

#ifndef lint
static char yysccsid[] = "@(#)yaccpar\t1.9 (Berkeley) 02/21/93";
#endif
short yylhs[] = {
	-1, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 5, 5, 6, 6, 7, 7, 8, 8, 9,
	9, 10, 10, 11, 11, 4, 4, 4, 4, 4, 4, 4,
	4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
	4, 4, 13, 13, 13, 14, 14, 14, 14, 14, 14, 14,
	14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14,
	14, 14, 14, 14, 14, 19, 19, 18, 18, 18, 18, 18,
	18, 18, 18, 21, 21, 21, 21, 20, 20, 12, 12, 12,
	22, 22, 22, 15, 15, 16, 16, 17, 17, 23, 23, 23,
	2, 2, 24, 1, 1,
};

short yylen[] = {
	2, 2, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2,
	2, 2, 2, 1, 0, 1, 1, 3, 1, 3, 2, 1,
	5, 1, 2, 4, 5, 3, 1, 1, 2, 2, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 2, 1, 2, 2, 1,
	1, 1, 3, 4, 1, 1, 3, 2, 1, 2, 2, 2,
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 5, 5,
	5, 5, 1, 1, 6, 0, 1, 2, 3, 5, 7, 5,
	8, 5, 3, 1, 3, 2, 1, 2, 0, 3, 1, 0,
	3, 1, 0, 3, 1, 3, 1, 3, 1, 7, 9, 5,
	2, 0, 0, 3, 0,
};

short yydefred[] = {
	124, 0, 0, 0, 0, 0, 0, 0, 120, 123, 0, 0,
	0, 109, 0, 0, 0, 0, 0, 0, 0, 104, 108, 119,
	0, 0, 104, 0, 46, 47, 104, 117, 0, 0, 0, 0,
	42, 43, 99, 0, 0, 0, 50, 51, 52, 53, 54, 0,
	0, 0, 61, 0, 30, 0, 0, 0, 86, 87, 0, 59,
	60, 104, 0, 0, 35, 56, 37, 0, 0, 0, 0, 102,
	103, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 48,
	0, 49, 0, 57, 44, 45, 58, 0, 0, 0, 0, 0,
	38, 0, 0, 0, 34, 0, 0, 101, 0, 0, 0, 0,
	55, 0, 0, 0, 0, 0, 0, 0, 0, 70, 71, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 91, 0, 92,
	25, 26, 21, 22, 23, 24, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	41, 0, 0, 0, 0, 0, 0, 0, 100, 0, 98, 0,
	0, 62, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 118, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	18, 19, 20, 0, 0, 31, 0, 0, 0, 0, 0, 0,
	63, 0, 0, 0, 0, 0, 0, 0, 0, 39, 36, 0,
	95, 0, 97, 0, 82, 0, 83, 0, 84, 0, 85, 40,
	0, 90, 0, 88, 111, 0, 0, 94, 0, 96,
};

short yydgoto[] = {
	1, 2, 3, 81, 82, 213, 63, 64, 65, 66, 67, 83,
	84, 85, 70, 218, 220, 222, 71, 242, 25, 72, 14, 8,
	4,
};

short yysindex[] = {
	0, 0, 0, -250, -283, -244, -233, -222, 0, 0, -221, -218,
	-204, 0, -247, -172, -221, -219, -162, -198, -169, 0, 0, 0,
	-152, 147, 0, 0, 0, 0, 0, 0, 576, -260, -265, -159,
	0, 0, 0, 576, 576, -255, 0, 0, 0, 0, 0, -153,
	-112, -111, 0, -105, 0, -106, 745, -133, 0, 0, 483, 0,
	0, 0, 171, -167, 0, 0, 0, -102, 0, 316, -122, 0,
	0, 231, 315, 576, 576, 576, 576, 576, 576, 1151, -201, 0,
	-95, 0, 576, 0, 0, 0, 0, 1151, 1151, 0, -66, -119,
	0, 576, 576, 399, 0, 576, -245, 0, -93, 62, 654, -49,
	0, -47, -44, -42, -39, -31, -38, 576, 576, 0, 0, 576,
	576, 576, 576, 576, 576, 576, 576, 576, 576, 0, -116, 0,
	0, 0, 0, 0, 0, 0, 576, 576, 576, 576, 576, 576,
	576, 576, 576, 576, 576, 576, 576, 576, 576, 576, 576, 576,
	0, 576, 1114, 7, 440, 524, 576, 1053, 0, -30, 0, 567,
	1133, 0, 576, 576, 576, 576, 576, 0, -62, 1151, 1151, 1151,
	1151, 1151, 1151, 1151, 1151, 1151, 1151, 1151, 0, 1168, 1184, 1199,
	1213, 1226, 1237, 1237, 267, 267, 267, 267, 100, 100, -256, -256,
	0, 0, 0, 1151, 18, 0, 483, 483, 1151, -7, 483, 576,
	0, 1151, -20, 1151, 2, 1151, 17, 1074, 24, 0, 0, -16,
	0, 662, 0, 1095, 0, 9, 0, 576, 0, 576, 0, 0,
	483, 0, 23, 0, 0, 1151, 1151, 0, 483, 0,
};

short yyrindex[] = {
	0, 0, 1, 290, 0, 0, 0, 0, 0, 0, 66, 0,
	0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 823, 0, 0, 0, 0, 77, 0, 0, 0,
	0, 0, 0, -253, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 87, 255, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 785, 0,
	0, 0, 0, 0, 0, 0, 0, -240, -226, -242, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 77, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 77, 899, 0, -163, -109, -108,
	-98, -91, -82, -74, -61, -52, -50, -6, 0, -142, 174, -206,
	856, -164, -92, 65, -21, 402, 485, 747, 999, 1026, 932, 972,
	0, 0, 0, 83, 0, 0, 0, 0, 3, 0, 0, 0,
	0, 84, 0, 123, 0, 129, 0, 0, 0, 0, 0, -24,
	0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 136, 166, 0, 0, 0,
};

short yygindex[] = {
	0, 0, 0, -8, -25, 0, -37, 0, 0, 259, -48, -23,
	-97, -18, 72, 0, 0, 0, -43, 0, -14, 206, 303, 0,
	0,
};

short yytable[] = {
	62, 121, 68, 93, 95, 86, 87, 69, 5, 9, 94, 68,
	73, 93, 113, 104, 74, 17, 176, 10, 106, 32, 88, 89,
	67, 95, 153, 154, 155, 102, 11, 91, 92, 62, 113, 68,
	12, 13, 69, 68, 69, 15, 21, 18, 107, 95, 164, 105,
	62, 62, 68, 68, 67, 41, 113, 69, 69, 93, 5, 16,
	5, 5, 5, 5, 106, 95, 69, 132, 133, 134, 135, 136,
	137, 52, 62, 6, 68, 224, 158, 108, 62, 69, 68, 52,
	5, 29, 5, 69, 107, 160, 161, 7, 19, 163, 23, 24,
	22, 41, 168, 90, 7, 66, 7, 7, 7, 7, 7, 7,
	177, 26, 97, 178, 179, 180, 181, 182, 183, 184, 185, 186,
	187, 18, 3, 108, 3, 3, 7, 52, 7, 66, 189, 190,
	191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202,
	203, 204, 205, 206, 3, 207, 3, 98, 99, 100, 212, 72,
	73, 101, 103, 158, 114, 115, 217, 219, 221, 223, 74, 227,
	228, 156, 129, 230, 8, 75, 8, 8, 8, 8, 8, 8,
	8, 8, 76, 72, 73, 62, 62, 68, 68, 62, 77, 68,
	69, 69, 74, 157, 69, 247, 8, 86, 8, 75, 225, 78,
	62, 249, 68, 231, 159, 169, 76, 69, 79, 165, 80, 62,
	170, 68, 77, 171, 175, 172, 69, 62, 173, 68, 188, 245,
	157, 246, 69, 78, 174, 215, 93, 93, 93, 93, 93, 93,
	79, 93, 80, 10, 232, 10, 10, 10, 10, 10, 10, 10,
	10, 10, 10, 10, 10, 93, 81, 121, 93, 93, 93, 93,
	93, 209, 234, 244, 93, 10, 233, 10, 93, 93, 93, 93,
	93, 93, 93, 93, 93, 236, 93, 93, 226, 229, 81, 248,
	239, 240, 1, 28, 235, 122, 89, 27, 93, 93, 93, 93,
	96, 241, 93, 93, 93, 162, 0, 237, 93, 93, 93, 93,
	93, 93, 157, 93, 93, 93, 93, 20, 27, 28, 29, 30,
	0, 32, 121, 33, 0, 9, 110, 9, 9, 9, 9, 9,
	9, 9, 9, 0, 0, 107, 121, 34, 106, 48, 35, 105,
	112, 36, 37, 65, 48, 0, 38, 9, 110, 9, 39, 40,
	41, 42, 43, 44, 45, 46, 47, 107, 48, 49, 106, 0,
	0, 105, 112, 0, 48, 0, 0, 65, 151, 152, 153, 154,
	155, 48, 0, 114, 50, 51, 52, 0, 0, 116, 53, 54,
	55, 56, 57, 58, 113, 59, 60, 61, 166, 27, 28, 29,
	30, 31, 32, 48, 33, 114, 0, 48, 48, 48, 48, 116,
	0, 0, 0, 0, 0, 48, 113, 0, 34, 93, 115, 35,
	0, 0, 36, 37, 106, 0, 4, 38, 4, 4, 4, 39,
	40, 41, 42, 43, 44, 45, 46, 47, 0, 48, 49, 0,
	115, 0, 0, 0, 107, 0, 0, 0, 4, 0, 4, 0,
	0, 41, 0, 0, 0, 50, 51, 52, 0, 0, 0, 53,
	54, 55, 56, 57, 58, 0, 59, 60, 61, 27, 28, 29,
	30, 130, 32, 108, 33, 0, 0, 52, 109, 110, 111, 0,
	0, 0, 0, 0, 0, 112, 0, 0, 34, 49, 0, 35,
	0, 0, 36, 37, 49, 0, 0, 38, 0, 0, 0, 39,
	40, 41, 42, 43, 44, 45, 46, 47, 0, 48, 49, 0,
	0, 0, 0, 0, 49, 149, 150, 151, 152, 153, 154, 155,
	0, 49, 0, 0, 0, 50, 51, 52, 0, 0, 0, 53,
	54, 55, 56, 57, 58, 0, 59, 60, 61, 27, 28, 29,
	30, 131, 32, 49, 33, 0, 0, 49, 49, 49, 49, 0,
	0, 0, 0, 0, 0, 49, 0, 0, 34, 0, 0, 35,
	0, 0, 36, 37, 0, 0, 0, 38, 0, 0, 116, 39,
	40, 41, 42, 43, 44, 45, 46, 47, 0, 48, 49, 0,
	117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
	0, 0, 0, 0, 0, 50, 51, 52, 0, 0, 0, 53,
	54, 55, 56, 57, 58, 0, 59, 60, 61, 27, 28, 29,
	30, 0, 32, 0, 33, 0, 11, 0, 11, 11, 11, 11,
	11, 11, 11, 11, 11, 11, 11, 11, 34, 0, 0, 35,
	0, 0, 36, 37, 0, 0, 0, 38, 11, 0, 11, 39,
	40, 41, 42, 43, 44, 45, 46, 47, 210, 48, 49, 138,
	139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
	151, 152, 153, 154, 155, 50, 51, 52, 0, 0, 0, 53,
	54, 55, 56, 57, 58, 0, 59, 60, 61, 27, 28, 29,
	30, 0, 32, 0, 33, 12, 0, 12, 12, 12, 12, 12,
	12, 12, 12, 12, 12, 12, 12, 0, 34, 0, 0, 35,
	0, 0, 36, 37, 0, 0, 0, 12, 0, 12, 0, 39,
	40, 41, 42, 43, 44, 45, 46, 47, 211, 48, 49, 138,
	139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
	151, 152, 153, 154, 155, 50, 51, 52, 0, 0, 0, 53,
	0, 0, 56, 57, 58, 0, 59, 60, 61, 27, 28, 29,
	0, 0, 32, 0, 167, 87, 27, 28, 29, 0, 0, 32,
	0, 33, 0, 0, 0, 0, 0, 0, 34, 0, 0, 35,
	75, 76, 36, 37, 0, 34, 0, 0, 35, 75, 76, 36,
	37, 41, 42, 43, 44, 45, 46, 0, 0, 0, 41, 42,
	43, 44, 45, 46, 0, 0, 0, 0, 0, 0, 0, 77,
	78, 79, 80, 0, 0, 50, 51, 52, 77, 78, 79, 80,
	0, 0, 50, 51, 52, 0, 59, 60, 0, 0, 0, 0,
	27, 28, 29, 59, 60, 32, 0, 167, 27, 28, 29, 0,
	0, 32, 0, 33, 0, 0, 0, 0, 0, 0, 0, 34,
	0, 0, 35, 75, 76, 36, 37, 34, 0, 0, 35, 0,
	0, 36, 37, 0, 41, 42, 43, 44, 45, 46, 39, 40,
	41, 42, 43, 44, 45, 46, 0, 0, 0, 0, 0, 0,
	0, 0, 77, 78, 79, 80, 0, 0, 50, 51, 52, 0,
	0, 0, 0, 0, 50, 51, 52, 0, 0, 59, 60, 0,
	0, 56, 57, 58, 0, 59, 60, 27, 28, 29, 0, 0,
	32, 0, 33, 13, 0, 13, 13, 13, 13, 13, 13, 13,
	13, 13, 13, 13, 13, 0, 34, 0, 0, 35, 0, 0,
	36, 37, 0, 0, 0, 13, 0, 13, 0, 0, 0, 41,
	42, 43, 44, 45, 46, 2, 0, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 0, 50, 51, 52, 0, 2, 0, 2, 0, 0,
	0, 64, 0, 0, 59, 60, 32, 64, 64, 64, 64, 64,
	64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64, 64,
	64, 64, 64, 64, 0, 0, 0, 0, 64, 64, 64, 64,
	0, 64, 0, 0, 6, 64, 6, 6, 6, 6, 6, 0,
	0, 0, 0, 64, 64, 64, 64, 64, 64, 64, 64, 64,
	64, 64, 64, 0, 0, 0, 6, 64, 6, 0, 29, 64,
	64, 64, 64, 0, 0, 33, 0, 0, 0, 64, 31, 33,
	33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33,
	33, 33, 33, 33, 33, 33, 33, 33, 0, 0, 0, 0,
	33, 33, 33, 33, 0, 0, 0, 0, 16, 33, 16, 16,
	16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
	16, 16, 0, 0, 0, 0, 0, 0, 0, 0, 16, 33,
	16, 0, 0, 33, 33, 33, 33, 0, 0, 0, 0, 0,
	17, 33, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
	17, 17, 17, 17, 17, 17, 0, 0, 0, 0, 0, 0,
	0, 0, 17, 14, 17, 14, 14, 14, 14, 14, 14, 14,
	14, 14, 14, 14, 14, 14, 14, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 14, 15, 14, 15, 15, 15, 15,
	15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 15, 214, 15, 0,
	138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149,
	150, 151, 152, 153, 154, 155, 238, 0, 0, 138, 139, 140,
	141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152,
	153, 154, 155, 243, 0, 0, 138, 139, 140, 141, 142, 143,
	144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155,
	208, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148,
	149, 150, 151, 152, 153, 154, 155, 216, 138, 139, 140, 141,
	142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153,
	154, 155, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147,
	148, 149, 150, 151, 152, 153, 154, 155, 139, 140, 141, 142,
	143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154,
	155, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
	151, 152, 153, 154, 155, 141, 142, 143, 144, 145, 146, 147,
	148, 149, 150, 151, 152, 153, 154, 155, 142, 143, 144, 145,
	146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 143, 144,
	145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 145,
	146, 147, 148, 149, 150, 151, 152, 153, 154, 155,
};

short yycheck[] = {
	25, 0, 25, 258, 41, 265, 266, 25, 258, 292, 265, 264,
	26, 258, 62, 58, 30, 264, 115, 263, 265, 263, 287, 288,
	264, 62, 282, 283, 284, 54, 263, 39, 40, 58, 82, 58,
	258, 258, 264, 292, 58, 259, 261, 290, 289, 82, 291, 61,
	73, 74, 73, 74, 292, 298, 102, 73, 74, 258, 264, 263,
	266, 267, 268, 269, 265, 102, 292, 75, 76, 77, 78, 79,
	80, 328, 99, 325, 99, 174, 86, 324, 105, 99, 105, 328,
	290, 327, 292, 105, 289, 97, 98, 341, 264, 101, 292, 264,
	258, 298, 106, 258, 264, 264, 266, 267, 268, 269, 270, 271,
	116, 261, 263, 119, 120, 121, 122, 123, 124, 125, 126, 127,
	128, 290, 264, 324, 266, 267, 290, 328, 292, 292, 138, 139,
	140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151,
	152, 153, 154, 155, 290, 157, 292, 263, 263, 258, 162, 264,
	264, 263, 291, 167, 327, 263, 170, 171, 172, 173, 264, 210,
	211, 264, 292, 214, 264, 264, 266, 267, 268, 269, 270, 271,
	272, 273, 264, 292, 292, 210, 211, 210, 211, 214, 264, 214,
	210, 211, 292, 290, 214, 240, 290, 265, 292, 292, 264, 264,
	229, 248, 229, 215, 327, 258, 292, 229, 264, 306, 264, 240,
	263, 240, 292, 263, 258, 263, 240, 248, 263, 248, 342, 235,
	290, 237, 248, 292, 263, 263, 258, 259, 260, 261, 262, 263,
	292, 265, 292, 264, 264, 266, 267, 268, 269, 270, 271, 272,
	273, 274, 275, 276, 277, 281, 264, 258, 284, 285, 286, 287,
	288, 258, 264, 258, 292, 290, 290, 292, 296, 297, 298, 299,
	300, 301, 302, 303, 304, 264, 306, 307, 266, 292, 292, 264,
	264, 305, 0, 292, 290, 292, 264, 292, 320, 321, 322, 323,
	41, 229, 326, 327, 328, 99, -1, 290, 332, 333, 334, 335,
	336, 337, 290, 339, 340, 341, 342, 16, 258, 259, 260, 261,
	-1, 263, 325, 265, -1, 264, 264, 266, 267, 268, 269, 270,
	271, 272, 273, -1, -1, 264, 341, 281, 264, 258, 284, 264,
	264, 287, 288, 264, 265, -1, 292, 290, 290, 292, 296, 297,
	298, 299, 300, 301, 302, 303, 304, 290, 306, 307, 290, -1,
	-1, 290, 290, -1, 289, -1, -1, 292, 280, 281, 282, 283,
	284, 298, -1, 264, 326, 327, 328, -1, -1, 264, 332, 333,
	334, 335, 336, 337, 264, 339, 340, 341, 342, 258, 259, 260,
	261, 262, 263, 324, 265, 290, -1, 328, 329, 330, 331, 290,
	-1, -1, -1, -1, -1, 338, 290, -1, 281, 258, 264, 284,
	-1, -1, 287, 288, 265, -1, 264, 292, 266, 267, 268, 296,
	297, 298, 299, 300, 301, 302, 303, 304, -1, 306, 307, -1,
	290, -1, -1, -1, 289, -1, -1, -1, 290, -1, 292, -1,
	-1, 298, -1, -1, -1, 326, 327, 328, -1, -1, -1, 332,
	333, 334, 335, 336, 337, -1, 339, 340, 341, 258, 259, 260,
	261, 262, 263, 324, 265, -1, -1, 328, 329, 330, 331, -1,
	-1, -1, -1, -1, -1, 338, -1, -1, 281, 258, -1, 284,
	-1, -1, 287, 288, 265, -1, -1, 292, -1, -1, -1, 296,
	297, 298, 299, 300, 301, 302, 303, 304, -1, 306, 307, -1,
	-1, -1, -1, -1, 289, 278, 279, 280, 281, 282, 283, 284,
	-1, 298, -1, -1, -1, 326, 327, 328, -1, -1, -1, 332,
	333, 334, 335, 336, 337, -1, 339, 340, 341, 258, 259, 260,
	261, 262, 263, 324, 265, -1, -1, 328, 329, 330, 331, -1,
	-1, -1, -1, -1, -1, 338, -1, -1, 281, -1, -1, 284,
	-1, -1, 287, 288, -1, -1, -1, 292, -1, -1, 294, 296,
	297, 298, 299, 300, 301, 302, 303, 304, -1, 306, 307, -1,
	308, 309, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319,
	-1, -1, -1, -1, -1, 326, 327, 328, -1, -1, -1, 332,
	333, 334, 335, 336, 337, -1, 339, 340, 341, 258, 259, 260,
	261, -1, 263, -1, 265, -1, 264, -1, 266, 267, 268, 269,
	270, 271, 272, 273, 274, 275, 276, 277, 281, -1, -1, 284,
	-1, -1, 287, 288, -1, -1, -1, 292, 290, -1, 292, 296,
	297, 298, 299, 300, 301, 302, 303, 304, 264, 306, 307, 267,
	268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279,
	280, 281, 282, 283, 284, 326, 327, 328, -1, -1, -1, 332,
	333, 334, 335, 336, 337, -1, 339, 340, 341, 258, 259, 260,
	261, -1, 263, -1, 265, 264, -1, 266, 267, 268, 269, 270,
	271, 272, 273, 274, 275, 276, 277, -1, 281, -1, -1, 284,
	-1, -1, 287, 288, -1, -1, -1, 290, -1, 292, -1, 296,
	297, 298, 299, 300, 301, 302, 303, 304, 264, 306, 307, 267,
	268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279,
	280, 281, 282, 283, 284, 326, 327, 328, -1, -1, -1, 332,
	-1, -1, 335, 336, 337, -1, 339, 340, 341, 258, 259, 260,
	-1, -1, 263, -1, 265, 266, 258, 259, 260, -1, -1, 263,
	-1, 265, -1, -1, -1, -1, -1, -1, 281, -1, -1, 284,
	285, 286, 287, 288, -1, 281, -1, -1, 284, 285, 286, 287,
	288, 298, 299, 300, 301, 302, 303, -1, -1, -1, 298, 299,
	300, 301, 302, 303, -1, -1, -1, -1, -1, -1, -1, 320,
	321, 322, 323, -1, -1, 326, 327, 328, 320, 321, 322, 323,
	-1, -1, 326, 327, 328, -1, 339, 340, -1, -1, -1, -1,
	258, 259, 260, 339, 340, 263, -1, 265, 258, 259, 260, -1,
	-1, 263, -1, 265, -1, -1, -1, -1, -1, -1, -1, 281,
	-1, -1, 284, 285, 286, 287, 288, 281, -1, -1, 284, -1,
	-1, 287, 288, -1, 298, 299, 300, 301, 302, 303, 296, 297,
	298, 299, 300, 301, 302, 303, -1, -1, -1, -1, -1, -1,
	-1, -1, 320, 321, 322, 323, -1, -1, 326, 327, 328, -1,
	-1, -1, -1, -1, 326, 327, 328, -1, -1, 339, 340, -1,
	-1, 335, 336, 337, -1, 339, 340, 258, 259, 260, -1, -1,
	263, -1, 265, 264, -1, 266, 267, 268, 269, 270, 271, 272,
	273, 274, 275, 276, 277, -1, 281, -1, -1, 284, -1, -1,
	287, 288, -1, -1, -1, 290, -1, 292, -1, -1, -1, 298,
	299, 300, 301, 302, 303, 264, -1, 266, 267, 268, 269, 270,
	271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282,
	283, 284, -1, 326, 327, 328, -1, 290, -1, 292, -1, -1,
	-1, 258, -1, -1, 339, 340, 263, 264, 265, 266, 267, 268,
	269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280,
	281, 282, 283, 284, -1, -1, -1, -1, 289, 290, 291, 292,
	-1, 294, -1, -1, 264, 298, 266, 267, 268, 269, 270, -1,
	-1, -1, -1, 308, 309, 310, 311, 312, 313, 314, 315, 316,
	317, 318, 319, -1, -1, -1, 290, 324, 292, -1, 327, 328,
	329, 330, 331, -1, -1, 258, -1, -1, -1, 338, 263, 264,
	265, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276,
	277, 278, 279, 280, 281, 282, 283, 284, -1, -1, -1, -1,
	289, 290, 291, 292, -1, -1, -1, -1, 264, 298, 266, 267,
	268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279,
	280, 281, -1, -1, -1, -1, -1, -1, -1, -1, 290, 324,
	292, -1, -1, 328, 329, 330, 331, -1, -1, -1, -1, -1,
	264, 338, 266, 267, 268, 269, 270, 271, 272, 273, 274, 275,
	276, 277, 278, 279, 280, 281, -1, -1, -1, -1, -1, -1,
	-1, -1, 290, 264, 292, 266, 267, 268, 269, 270, 271, 272,
	273, 274, 275, 276, 277, 278, 279, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, 290, 264, 292, 266, 267, 268, 269,
	270, 271, 272, 273, 274, 275, 276, 277, 278, 279, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, 290, 264, 292, -1,
	267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278,
	279, 280, 281, 282, 283, 284, 264, -1, -1, 267, 268, 269,
	270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281,
	282, 283, 284, 264, -1, -1, 267, 268, 269, 270, 271, 272,
	273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284,
	266, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277,
	278, 279, 280, 281, 282, 283, 284, 266, 267, 268, 269, 270,
	271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282,
	283, 284, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276,
	277, 278, 279, 280, 281, 282, 283, 284, 268, 269, 270, 271,
	272, 273, 274, 275, 276, 277, 278, 279, 280, 281, 282, 283,
	284, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279,
	280, 281, 282, 283, 284, 270, 271, 272, 273, 274, 275, 276,
	277, 278, 279, 280, 281, 282, 283, 284, 271, 272, 273, 274,
	275, 276, 277, 278, 279, 280, 281, 282, 283, 284, 272, 273,
	274, 275, 276, 277, 278, 279, 280, 281, 282, 283, 284, 274,
	275, 276, 277, 278, 279, 280, 281, 282, 283, 284,
};

int yy_current_buffer = 0;
int yy_c_buf_p = 0;
int yy_init = 1;
int yy_start = 0;
int yyin = 0;
FILE *yyout = NULL;

#define YYFINAL			1
#define YYTABLESIZE		1521
#define YYERRCODE		256
#define YYSTACKSIZE		500

int				yydebug;
int				yyerrflag;
short			*yyssp;
yystype			*yyvsp;
yystype			yyval;
short			yyss[YYSTACKSIZE];
yystype			yyvs[YYSTACKSIZE];

/* ---- yyparse ---- byacc 1.9's skeleton on Linux: static stacks, no growth */
int yyparse( void )
{
	register int	yym, yyn, yystate;

	yynerrs = 0;
	yyerrflag = 0;
	yychar = -1;

	yyssp = yyss;
	yyvsp = yyvs;
	*yyssp = yystate = 0;

yyloop:
	if ( ( yyn = yydefred[yystate] ) != 0 ) {
		goto yyreduce;
	}
	if ( yychar < 0 ) {
		if ( ( yychar = yylex() ) < 0 ) {
			yychar = 0;
		}
	}
	if ( ( yyn = yysindex[yystate] ) && ( yyn += yychar ) >= 0 &&
		 yyn <= YYTABLESIZE && yycheck[yyn] == yychar ) {
		if ( yyssp >= yyss + YYSTACKSIZE - 1 ) {
			goto yyoverflow;
		}
		*++yyssp = yystate = yytable[yyn];
		*++yyvsp = yylval;
		yychar = -1;
		if ( yyerrflag > 0 ) {
			--yyerrflag;
		}
		goto yyloop;
	}
	if ( ( yyn = yyrindex[yystate] ) && ( yyn += yychar ) >= 0 &&
		 yyn <= YYTABLESIZE && yycheck[yyn] == yychar ) {
		yyn = yytable[yyn];
		goto yyreduce;
	}
	if ( yyerrflag ) {
		goto yyinrecovery;
	}
	yyerror( "syntax error" );
	goto yyerrlab;
yyerrlab:
	++yynerrs;
yyinrecovery:
	if ( yyerrflag < 3 ) {
		yyerrflag = 3;
		for ( ;; ) {
			if ( ( yyn = yysindex[*yyssp] ) && ( yyn += YYERRCODE ) >= 0 &&
				 yyn <= YYTABLESIZE && yycheck[yyn] == YYERRCODE ) {
				if ( yyssp >= yyss + YYSTACKSIZE - 1 ) {
					goto yyoverflow;
				}
				*++yyssp = yystate = yytable[yyn];
				*++yyvsp = yylval;
				goto yyloop;
			} else {
				if ( yyssp <= yyss ) {
					goto yyabort;
				}
				--yyssp;
				--yyvsp;
			}
		}
	} else {
		if ( yychar == 0 ) {
			goto yyabort;
		}
		yychar = -1;
		goto yyloop;
	}
yyreduce:
	yym = yylen[yyn];
	yyval = yyvsp[1 - yym];

	switch ( yyn ) {

	case 1:
		g_parseTreeRoot = (int)node2_( yyval.val, V( 0 ) ).node;
		break;

	case 2:
		yyval.val = node2( 4, yyval.val, node_pos( yyval.sourcePos ) );
		break;

	case 3:
		yyval.val = node5( 43, yyval.val, node_pos( yyval.sourcePos ), V( 0 ), node_pos( P( 0 ) ), node_pos( P( -1 ) ) );
		yyval.sourcePos = P( -1 );
		break;

	case 4:
		yyval.val = node5( 44, yyval.val, node_pos( yyval.sourcePos ), V( 0 ), node_pos( P( 0 ) ), node_pos( P( -1 ) ) );
		yyval.sourcePos = P( -1 );
		break;
	case 5:		yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 62 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 6:		yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 63 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 7:		yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 64 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 8:		yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 65 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 9:		yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 66 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 10:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 67 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 11:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 68 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 12:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 69 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 13:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 70 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 14:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 71 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 15:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 72 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 16:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 73 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 17:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 74 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 18:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 75 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 19:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 76 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 20:	yyval.val = node4( 45, yyval.val, V( 0 ), node1_( 77 ), node_pos( P( -1 ) ) ); yyval.sourcePos = P( -1 ); break;
	case 21:	yyval.val = node2( 46, V( 0 ), node_pos( P( 0 ) ) ); break;
	case 22:	yyval.val = node2( 47, V( 0 ), node_pos( P( 0 ) ) ); break;
	case 23:	yyval.val = node2( 48, V( 0 ), node_pos( P( 0 ) ) ); break;
	case 24:	yyval.val = node2( 49, V( 0 ), node_pos( P( 0 ) ) ); break;
	case 25:	yyval.val = node2( 50, V( 0 ), node_pos( P( 0 ) ) ); break;
	case 26:	yyval.val = node2( 51, V( 0 ), node_pos( P( 0 ) ) ); break;
	case 27:
		yyval.val = node1( 63, yyval.val );
		break;

	case 28:
		yyval.val = node0( 0 );
		break;

	case 31:
		yyval.val = node3( 17, yyval.val, V( 0 ), node_pos( yyval.sourcePos ) );
		++g_scrStatementCount;
		break;

	case 32:
		yyval.val = node2( 16, yyval.val, node_pos( yyval.sourcePos ) );
		break;

	case 33:
		yyval.val = node3( 17, yyval.val, V( 0 ), node_pos( yyval.sourcePos ) );
		yyval.sourcePos = P( -1 );
		++g_scrStatementCount;
		break;

	case 34:
		yyval.val = node2( 16, V( 0 ), node_pos( yyval.sourcePos ) );
		break;

	case 35:
		yyval.val = node2( 14, yyval.val, node_pos( yyval.sourcePos ) );
		break;

	case 36:
		yyval.val = node2( 18, V( -2 ), node_pos( P( -2 ) ) );
		break;

	case 37:
		yyval.val = node2( 22, yyval.val, node_pos( yyval.sourcePos ) );
		break;

	case 38:
		yyval.val = node3( 26, V( 0 ), node_pos( yyval.sourcePos ), node_pos( P( 0 ) ) );
		yyval.sourcePos = P( 0 );
		break;

	case 39:
		yyval.val = node3( 19, yyval.val, V( -1 ), node_pos( P( -2 ) ) );
		yyval.sourcePos = P( -2 );
		break;

	case 40:
		yyval.val = node5( 20, yyval.val, V( -3 ), V( -1 ), node_pos( yyval.sourcePos ), node_pos( P( -2 ) ) );
		yyval.sourcePos = P( -2 );
		break;
	case 41:	yyval.val = node2( 42, V( -1 ), node_pos( yyval.sourcePos ) ); break;
	case 42:	yyval.val = node2( 5, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 43:	yyval.val = node2( 6, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 44:	yyval.val = node2( 7, V( 0 ), node_pos( yyval.sourcePos ) ); break;
	case 45:	yyval.val = node2( 8, V( 0 ), node_pos( yyval.sourcePos ) ); break;
	case 46:	yyval.val = node2( 9, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 47:	yyval.val = node2( 10, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 48:	yyval.val = node1( 15, yyval.val ); break;
	case 49:	yyval.val = node2( 13, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 50:	yyval.val = node1( 27, node_pos( yyval.sourcePos ) ); break;
	case 51:	yyval.val = node1( 28, node_pos( yyval.sourcePos ) ); break;
	case 52:	yyval.val = node1( 29, node_pos( yyval.sourcePos ) ); break;
	case 53:	yyval.val = node1( 30, node_pos( yyval.sourcePos ) ); break;
	case 54:	yyval.val = node1( 31, node_pos( yyval.sourcePos ) ); break;
	case 55:
		yyval.val = node2( 52, yyval.val, node_pos( yyval.sourcePos ) );
		yyval.sourcePos = P( 0 );
		break;
	case 56:
		yyval.val = node2( 14, yyval.val, node_pos( yyval.sourcePos ) );
		break;

	case 57:	yyval.val = node0( 64 ); break;
	case 58:	yyval.val = node2( 65, V( 0 ), node_pos( P( 0 ) ) ); break;
	case 59:	yyval.val = node2( 69, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 60:	yyval.val = node2( 70, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 61:	yyval.val = node1( 71, node_pos( yyval.sourcePos ) ); break;
	case 62:
		yyval.val = node4( 12, yyval.val, V( 0 ), node_pos( yyval.sourcePos ), node_pos( P( 0 ) ) );
		yyval.sourcePos = P( 0 );
		break;

	case 63:
		yyval.val = node4( 11, yyval.val, V( -1 ), node_pos( yyval.sourcePos ), node_pos( P( -1 ) ) );
		yyval.sourcePos = P( -2 );
		break;
	case 64:	yyval.val = node2( 3, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 65:	yyval.val = node1( 21, yyval.val ); break;
	case 66:	yyval.val = node3( 2, yyval.val, V( 0 ), node_pos( P( -1 ) ) ); break;
	case 67:	yyval.val = node2( 23, V( 0 ), node_pos( yyval.sourcePos ) ); break;
	case 68:	yyval.val = node1( 24, node_pos( yyval.sourcePos ) ); break;
	case 69:	yyval.val = node3( 25, V( 0 ), node_pos( P( 0 ) ), node_pos( yyval.sourcePos ) ); break;
	case 70:	yyval.val = node2( 37, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 71:	yyval.val = node2( 38, yyval.val, node_pos( yyval.sourcePos ) ); break;
	case 72:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 62 ), node_pos( P( -1 ) ) ); break;
	case 73:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 63 ), node_pos( P( -1 ) ) ); break;
	case 74:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 64 ), node_pos( P( -1 ) ) ); break;
	case 75:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 71 ), node_pos( P( -1 ) ) ); break;
	case 76:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 72 ), node_pos( P( -1 ) ) ); break;
	case 77:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 73 ), node_pos( P( -1 ) ) ); break;
	case 78:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 74 ), node_pos( P( -1 ) ) ); break;
	case 79:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 75 ), node_pos( P( -1 ) ) ); break;
	case 80:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 76 ), node_pos( P( -1 ) ) ); break;
	case 81:	yyval.val = node4( 39, yyval.val, V( 0 ), node1_( 77 ), node_pos( P( -1 ) ) ); break;
	case 82:	yyval.val = node4( 54, yyval.val, V( -1 ), node_pos( yyval.sourcePos ), node_pos( P( -3 ) ) ); break;
	case 83:	yyval.val = node4( 55, yyval.val, V( -1 ), node_pos( yyval.sourcePos ), node_pos( P( -3 ) ) ); break;
	case 84:	yyval.val = node4( 56, yyval.val, V( -1 ), node_pos( yyval.sourcePos ), node_pos( P( -3 ) ) ); break;
	case 85:	yyval.val = node4( 57, yyval.val, V( -1 ), node_pos( yyval.sourcePos ), node_pos( P( -1 ) ) ); break;
	case 86:	yyval.val = node1( 61, node_pos( yyval.sourcePos ) ); break;
	case 87:	yyval.val = node1( 62, node_pos( yyval.sourcePos ) ); break;
	case 88:	yyval.val = node4( 35, V( -4 ), V( -1 ), node_pos( P( -1 ) ), node_pos( P( -3 ) ) ); break;
	case 89:
		yyval.val = node0( 0 );
		break;
	case 92:	yyval.val = node2( 40, V( -1 ), node_pos( yyval.sourcePos ) ); break;
	case 93:	yyval.val = node3( 32, V( -2 ), V( 0 ), node_pos( P( -2 ) ) ); break;
	case 94:	yyval.val = node4( 33, V( -4 ), V( -2 ), V( 0 ), node_pos( P( -4 ) ) ); break;
	case 95:	yyval.val = node4( 34, V( -2 ), V( 0 ), node_pos( P( -2 ) ), node_pos( yyval.sourcePos ) ); break;
	case 96:	yyval.val = node6( 36, V( -5 ), V( -4 ), V( -2 ), V( 0 ), node_pos( P( -4 ) ), node_pos( yyval.sourcePos ) ); break;
	case 97:	yyval.val = node3( 58, V( -2 ), V( 0 ), node_pos( P( -2 ) ) ); break;
	case 98:	yyval.val = node2( 41, V( -1 ), node_pos( yyval.sourcePos ) ); break;
	case 99:
		yyval.val = node0( 0 );
		break;
	case 100:	yyval.val = node2( 59, V( -1 ), node_pos( yyval.sourcePos ) ); break;
	case 101:	yyval.val = node1( 60, node_pos( yyval.sourcePos ) ); break;
	case 103:
		yyval.val = append_node( yyval.val, V( 0 ) );
		break;

	case 104:
		yyval.val = linked_list_end( node0( 0 ) );
		break;

	case 105:
		yyval.val = prepend_node( node2_( V( 0 ), node_pos( P( 0 ) ) ), yyval.val );
		break;

	case 106:
		yyval.val = prepend_node( node2_( yyval.val, node_pos( yyval.sourcePos ) ), node0( 0 ) );
		break;

	case 107:
		yyval.val = node0( 0 );
		break;

	case 108:
		yyval.val = append_node( yyval.val, node2_( V( 0 ), node_pos( P( 0 ) ) ) );
		break;

	case 109:
		yyval.val = append_node( linked_list_end( node0( 0 ) ), node2_( yyval.val, node_pos( yyval.sourcePos ) ) );
		break;

	case 110:
		yyval.val = linked_list_end( node0( 0 ) );
		break;

	case 111:
		yyval.val = append_node( yyval.val, node2_( V( 0 ), node_pos( P( 0 ) ) ) );
		break;

	case 112:
		yyval.val = append_node( linked_list_end( node0( 0 ) ), node2_( yyval.val, node_pos( yyval.sourcePos ) ) );
		break;

	case 113:
		yyval.val = append_node( yyval.val, node2_( V( 0 ), node_pos( P( 0 ) ) ) );
		break;

	case 114:
		yyval.val = append_node( linked_list_end( node0( 0 ) ), node2_( yyval.val, node_pos( yyval.sourcePos ) ) );
		break;

	case 115:
		yyval.val = prepend_node( node2_( V( 0 ), node_pos( P( 0 ) ) ), yyval.val );
		break;

	case 116:
		yyval.val = prepend_node( node2_( yyval.val, node_pos( yyval.sourcePos ) ), node0( 0 ) );
		break;

	case 117:	yyval.val = node4( 66, yyval.val, V( -4 ), V( -1 ), node_pos( yyval.sourcePos ) ); break;
	case 118:	yyval.val = node4( 67, V( -7 ), V( -5 ), V( -2 ), node_pos( P( -7 ) ) ); break;
	case 119:	yyval.val = node2( 68, V( -2 ), node_pos( P( -2 ) ) ); break;
	case 120:
		yyval.val = append_node( yyval.val, node2_( V( 0 ), node_pos( P( 0 ) ) ) );
		break;

	case 121:
		yyval.val = linked_list_end( node0( 0 ) );
		break;

	case 122:
		yyval.val = node0( 0 );
		break;

	case 123:
		yyval.val = append_node( yyval.val, V( -1 ) );
		break;

	case 124:
		yyval.val = linked_list_end( node0( 0 ) );
		break;

	default:
		break;
	}

	yyssp -= yym;
	yystate = *yyssp;
	yyvsp -= yym;
	yym = yylhs[yyn];
	if ( yystate == 0 && yym == 0 ) {
		yystate = YYFINAL;
		*++yyssp = YYFINAL;
		*++yyvsp = yyval;
		if ( yychar < 0 ) {
			if ( ( yychar = yylex() ) < 0 ) {
				yychar = 0;
			}
		}
		if ( yychar == 0 ) {
			goto yyaccept;
		}
		goto yyloop;
	}
	if ( ( yyn = yygindex[yym] ) && ( yyn += yystate ) >= 0 &&
		 yyn <= YYTABLESIZE && yycheck[yyn] == yystate ) {
		yystate = yytable[yyn];
	} else {
		yystate = yydgoto[yym];
	}
	if ( yyssp >= yyss + YYSTACKSIZE - 1 ) {
		goto yyoverflow;
	}
	*++yyssp = yystate;
	*++yyvsp = yyval;
	goto yyloop;
yyoverflow:
	yyerror( "yacc stack overflow" );
yyabort:
	return 1;
yyaccept:
	return 0;
}

void ScriptParse( const char *text, int *parseTree )
{
	struct yy_buffer_state	buffer;
	char					buf[YY_BUF_SIZE + 4];

	g_scriptText = (int)text;
	g_sourceCharPos = 0;
	g_sourcePos = 0;
	yy_init = 1;

	buffer.yy_buf_size = YY_BUF_SIZE;
	buffer.yy_ch_buf = buf;
	buffer.yy_is_our_buffer = 0;

	yy_init_buffer( &buffer, NULL );

	yy_current_buffer = (int)&buffer;

	yy_start = 3;

	yyparse();

	*parseTree = g_parseTreeRoot;
}

int yywrap( void )
{
	return 1;
}
