/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 2

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 2 "yacc_sql.y"


#include "sql/parser/parse_defs.h"
#include "sql/parser/yacc_sql.tab.h"
#include "sql/parser/lex.yy.h"
// #include "common/log/log.h" // 包含C++中的头文件

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<strings.h>

typedef struct ParserContext {
  Query * ssql;
  size_t select_length;
  size_t condition_length;
  size_t from_length;
  size_t value_length;
  Value values[MAX_NUM];
  size_t row_num;
  size_t row_value_num[MAX_NUM];
  size_t row_start;
  int nullable;
  int type_len;
  Condition conditions[MAX_NUM];
  CompOp comp;
	char id[MAX_NUM];
} ParserContext;

//获取子串
char *substr(const char *s,int n1,int n2)/*从s中提取下标为n1~n2的字符组成一个新字符串，然后返回这个新串的首地址*/
{
  char *sp = malloc(sizeof(char) * (n2 - n1 + 2));
  int i, j = 0;
  for (i = n1; i <= n2; i++) {
    sp[j++] = s[i];
  }
  sp[j] = 0;
  return sp;
}

int agg_type_of_name(const char *name)
{
	if (0 == strcasecmp(name, "count")) return AGG_COUNT;
	if (0 == strcasecmp(name, "min")) return AGG_MIN;
	if (0 == strcasecmp(name, "max")) return AGG_MAX;
	if (0 == strcasecmp(name, "sum")) return AGG_SUM;
	if (0 == strcasecmp(name, "avg")) return AGG_AVG;
	return AGG_NONE;
}

// 词法器没有 ORDER/BY 关键字（不能重新生成 lex.yy.c），所以把 "order by"
// 替换成已有的 VALUES token，再由 order_clause 规则识别。
// 另外词法器会把 "-2" 直接吞成一个 NUMBER（[\-]?DIGIT+），使得 col1-2 无法解析成减法，
// 所以在引号外把 '-' 与后续数字之间补一个空格，让 '-' 变成独立的字符 token。
char *rewrite_order_by(const char *s)
{
	char *out = (char *)malloc(strlen(s) * 2 + 2);
	if (out == NULL) {
		return NULL;
	}
	size_t i = 0, j = 0;
	int in_quote = 0;
	while (s[i] != '\0') {
		char c = s[i];
		if (c == '\'') {
			in_quote = !in_quote;
			out[j++] = c;
			i++;
			continue;
		}
		if (!in_quote && c == '-' && s[i + 1] >= '0' && s[i + 1] <= '9') {
			out[j++] = '-';
			out[j++] = ' ';
			i++;
			continue;
		}
		if (!in_quote && (c == 'g' || c == 'G') &&
		    strncasecmp(s + i, "group", 5) == 0 &&
		    (s[i + 5] == ' ' || s[i + 5] == '\t')) {
			size_t k = i + 5;
			while (s[k] == ' ' || s[k] == '\t') {
				k++;
			}
			if ((s[k] == 'b' || s[k] == 'B') && strncasecmp(s + k, "by", 2) == 0 &&
			    (s[k + 2] == ' ' || s[k + 2] == '\t' || s[k + 2] == '\0')) {
				out[j++] = 'd';
				out[j++] = 'a';
				out[j++] = 't';
				out[j++] = 'a';
				i = k + 2;
				continue;
			}
		}
		if (!in_quote && (c == 'o' || c == 'O') &&
		    strncasecmp(s + i, "order", 5) == 0 &&
		    (s[i + 5] == ' ' || s[i + 5] == '\t')) {
			size_t k = i + 5;
			while (s[k] == ' ' || s[k] == '\t') {
				k++;
			}
			if ((s[k] == 'b' || s[k] == 'B') && strncasecmp(s + k, "by", 2) == 0 &&
			    (s[k + 2] == ' ' || s[k + 2] == '\t' || s[k + 2] == '\0')) {
				out[j++] = 'v';
				out[j++] = 'a';
				out[j++] = 'l';
				out[j++] = 'u';
				out[j++] = 'e';
				out[j++] = 's';
				i = k + 2;
				continue;
			}
		}
		out[j++] = c;
		i++;
	}
	out[j] = '\0';
	return out;
}

// ---- 表达式语法树 ----
static ExpressionNode *expr_node_new(ExprNodeType type)
{
	ExpressionNode *node = (ExpressionNode *)calloc(1, sizeof(ExpressionNode));
	if (node != NULL) {
		node->type = type;
	}
	return node;
}

static ExpressionNode *expr_node_from_value(Value *value)
{
	ExpressionNode *node = expr_node_new(EXPR_VALUE_NODE);
	if (node == NULL) {
		return NULL;
	}
	if (value->is_null) {
		node->value.type = UNDEFINED;
		node->value.data = NULL;
		node->value.is_null = 1;
		return node;
	}
	node->value.type = value->type;
	switch (value->type) {
		case INTS: {
			int *p = (int *)malloc(sizeof(int));
			*p = *(int *)value->data;
			node->value.data = p;
		} break;
		case FLOATS: {
			float *p = (float *)malloc(sizeof(float));
			*p = *(float *)value->data;
			node->value.data = p;
		} break;
		default: {
			node->value.data = strdup((const char *)value->data);
		} break;
	}
	return node;
}

static ExpressionNode *expr_node_from_attr(const char *relation_name, const char *attribute_name)
{
	ExpressionNode *node = expr_node_new(EXPR_ATTR_NODE);
	if (node == NULL) {
		return NULL;
	}
	node->relation_name = relation_name == NULL ? NULL : strdup(relation_name);
	node->attribute_name = strdup(attribute_name);
	return node;
}

static ExpressionNode *expr_node_binary(ExprOp op, ExpressionNode *left, ExpressionNode *right)
{
	ExpressionNode *node = expr_node_new(EXPR_BINARY_NODE);
	if (node == NULL) {
		return NULL;
	}
	node->op = op;
	node->left = left;
	node->right = right;
	return node;
}

static ExpressionNode *expr_node_unary(ExprOp op, ExpressionNode *operand)
{
	ExpressionNode *node = expr_node_new(EXPR_UNARY_NODE);
	if (node == NULL) {
		return NULL;
	}
	node->op = op;
	node->left = operand;
	return node;
}

static ExpressionNode *expr_node_paren(ExpressionNode *operand)
{
	ExpressionNode *node = expr_node_new(EXPR_PAREN_NODE);
	if (node == NULL) {
		return NULL;
	}
	node->left = operand;
	return node;
}

// ---- 子查询支持 ----
// 词法器/语法器里没有把 select 当成表达式的能力，所以这里在真正进词法分析之前
// 先把 SQL 文本里的 "(select ...)" 摘出来单独解析，替换成 _sqN_ 这样的占位符，
// 占位符在 expr 规则里会被还原成 EXPR_SUBQUERY_NODE。
extern void scan_string(const char *str, yyscan_t scanner);

#define MAX_SUB_QUERY 20

typedef struct {
	char *text;        // 子查询原文（不含外层括号）
	Selects *selects;  // 解析出来的语法树
} SubQueryEntry;

typedef struct {
	int count;
	int error;
	SubQueryEntry entries[MAX_SUB_QUERY];
} SubQueryPool;

static SubQueryPool *CUR_SUB_POOL = NULL;

static ExpressionNode *expr_node_subquery(void *selects)
{
	ExpressionNode *node = expr_node_new(EXPR_SUBQUERY_NODE);
	if (node == NULL) {
		return NULL;
	}
	node->subquery = selects;
	return node;
}

static int is_keyword_at(const char *s, size_t i, const char *word)
{
	size_t len = strlen(word);
	if (strncasecmp(s + i, word, len) != 0) {
		return 0;
	}
	char c = s[i + len];
	return (c == ' ' || c == '\t' || c == '\n' || c == '\r');
}

static int sub_query_start(const char *s, size_t i)
{
	// s[i] 必须是 '('，其后跳过空白应当是 select
	if (s[i] != '(') {
		return 0;
	}
	size_t k = i + 1;
	while (s[k] == ' ' || s[k] == '\t' || s[k] == '\n' || s[k] == '\r') {
		k++;
	}
	return is_keyword_at(s, k, "select");
}

static int match_paren(const char *s, size_t open, size_t *close)
{
	int depth = 0;
	int in_quote = 0;
	for (size_t i = open; s[i] != '\0'; i++) {
		char c = s[i];
		if (c == '\'') {
			in_quote = !in_quote;
			continue;
		}
		if (in_quote) {
			continue;
		}
		if (c == '(') {
			depth++;
		} else if (c == ')') {
			depth--;
			if (depth == 0) {
				*close = i;
				return 1;
			}
		}
	}
	return 0;
}

// 找最内层的 "(select ...)"，这样它的原文里不会再有占位符之外的东西
static int find_innermost_sub_query(const char *s, size_t *open, size_t *close)
{
	for (size_t i = 0; s[i] != '\0'; i++) {
		if (s[i] == '\'') {
			i++;
			while (s[i] != '\0' && s[i] != '\'') {
				i++;
			}
			continue;
		}
		if (!sub_query_start(s, i)) {
			continue;
		}
		size_t right = 0;
		if (!match_paren(s, i, &right)) {
			continue;
		}
		size_t nest = 0;
		int has_nest = 0;
		for (size_t k = i + 1; k < right; k++) {
			if (s[k] == '\'') {
				k++;
				while (s[k] != '\0' && s[k] != '\'') {
					k++;
				}
				continue;
			}
			if (sub_query_start(s, k)) {
				nest = k;
				has_nest = 1;
				break;
			}
		}
		if (!has_nest) {
			*open = i;
			*close = right;
			return 1;
		}
		i = nest - 1;
	}
	return 0;
}

static char *replace_sub_query(const char *s, size_t open, size_t close, const char *placeholder)
{
	size_t len = strlen(s);
	size_t rl = strlen(placeholder);
	char *out = (char *)malloc(len - (close - open + 1) + rl + 3);
	if (out == NULL) {
		return NULL;
	}
	size_t j = 0;
	for (size_t i = 0; i < open; i++) {
		out[j++] = s[i];
	}
	out[j++] = '(';
	for (size_t i = 0; i < rl; i++) {
		out[j++] = placeholder[i];
	}
	out[j++] = ')';
	for (size_t i = close + 1; i < len; i++) {
		out[j++] = s[i];
	}
	out[j] = '\0';
	return out;
}

static Selects *sub_query_by_name(const char *name)
{
	if (CUR_SUB_POOL == NULL || name == NULL) {
		return NULL;
	}
	if (strncasecmp(name, "_sq", 3) != 0) {
		return NULL;
	}
	int index = atoi(name + 3);
	if (index < 0 || index >= CUR_SUB_POOL->count) {
		return NULL;
	}
	return CUR_SUB_POOL->entries[index].selects;
}

static int parse_sub_query_text(const char *text, Query *query)
{
	ParserContext context;
	memset(&context, 0, sizeof(context));
	context.ssql = query;

	yyscan_t scanner;
	yylex_init_extra(&context, &scanner);
	if (scanner == NULL) {
		return -1;
	}
	scan_string(text, scanner);
	int result = yyparse(scanner);
	yylex_destroy(scanner);
	return result;
}

static char *extract_sub_queries(const char *sql)
{
	char *work = strdup(sql);
	if (work == NULL) {
		return NULL;
	}

	while (1) {
		size_t open = 0, close = 0;
		if (!find_innermost_sub_query(work, &open, &close)) {
			return work;
		}
		size_t text_len = close - open - 1;
		char *text = (char *)malloc(text_len + 2);
		if (text == NULL) {
			free(work);
			return NULL;
		}
		memcpy(text, work + open + 1, text_len);
		text[text_len] = ';';
		text[text_len + 1] = '\0';

		if (CUR_SUB_POOL->count >= MAX_SUB_QUERY) {
			printf("too many sub queries\n");
			free(text);
			return work;
		}

		int index = CUR_SUB_POOL->count;
		Query *sub_query = (Query *)malloc(sizeof(Query));
		if (sub_query == NULL) {
			free(text);
			return work;
		}
		query_init(sub_query);
		parse_sub_query_text(text, sub_query);
		if (sub_query->flag != SCF_SELECT) {
			CUR_SUB_POOL->error = 1;
			free(text);
			query_destroy(sub_query);
			return work;
		}

		Selects *selects = (Selects *)malloc(sizeof(Selects));
		if (selects == NULL) {
			free(text);
			query_destroy(sub_query);
			return work;
		}
		*selects = sub_query->sstr.selection;
		CUR_SUB_POOL->entries[index].text = text;
		CUR_SUB_POOL->entries[index].selects = selects;
		CUR_SUB_POOL->count = index + 1;

		char placeholder[32];
		snprintf(placeholder, sizeof(placeholder), "_sq%d_", index);
		char *next = replace_sub_query(work, open, close, placeholder);
		free(work);
		if (next == NULL) {
			return NULL;
		}
		work = next;
	}
}

void yyerror(yyscan_t scanner, const char *str)
{
  ParserContext *context = (ParserContext *)(yyget_extra(scanner));
  query_reset(context->ssql);
  context->ssql->flag = SCF_ERROR;
  context->condition_length = 0;
  context->from_length = 0;
  context->select_length = 0;
  context->value_length = 0;
  context->ssql->sstr.insertion.value_num = 0;
  printf("parse sql failed. error=%s", str);
}

ParserContext *get_context(yyscan_t scanner)
{
  return (ParserContext *)yyget_extra(scanner);
}

#define CONTEXT get_context(scanner)


#line 543 "yacc_sql.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "yacc_sql.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_SEMICOLON = 3,                  /* SEMICOLON  */
  YYSYMBOL_CREATE = 4,                     /* CREATE  */
  YYSYMBOL_DROP = 5,                       /* DROP  */
  YYSYMBOL_TABLE = 6,                      /* TABLE  */
  YYSYMBOL_TABLES = 7,                     /* TABLES  */
  YYSYMBOL_INDEX = 8,                      /* INDEX  */
  YYSYMBOL_SELECT = 9,                     /* SELECT  */
  YYSYMBOL_DESC = 10,                      /* DESC  */
  YYSYMBOL_SHOW = 11,                      /* SHOW  */
  YYSYMBOL_SYNC = 12,                      /* SYNC  */
  YYSYMBOL_INSERT = 13,                    /* INSERT  */
  YYSYMBOL_DELETE = 14,                    /* DELETE  */
  YYSYMBOL_UPDATE = 15,                    /* UPDATE  */
  YYSYMBOL_LBRACE = 16,                    /* LBRACE  */
  YYSYMBOL_RBRACE = 17,                    /* RBRACE  */
  YYSYMBOL_COMMA = 18,                     /* COMMA  */
  YYSYMBOL_TRX_BEGIN = 19,                 /* TRX_BEGIN  */
  YYSYMBOL_TRX_COMMIT = 20,                /* TRX_COMMIT  */
  YYSYMBOL_TRX_ROLLBACK = 21,              /* TRX_ROLLBACK  */
  YYSYMBOL_INT_T = 22,                     /* INT_T  */
  YYSYMBOL_STRING_T = 23,                  /* STRING_T  */
  YYSYMBOL_FLOAT_T = 24,                   /* FLOAT_T  */
  YYSYMBOL_HELP = 25,                      /* HELP  */
  YYSYMBOL_EXIT = 26,                      /* EXIT  */
  YYSYMBOL_DOT = 27,                       /* DOT  */
  YYSYMBOL_INTO = 28,                      /* INTO  */
  YYSYMBOL_VALUES = 29,                    /* VALUES  */
  YYSYMBOL_FROM = 30,                      /* FROM  */
  YYSYMBOL_WHERE = 31,                     /* WHERE  */
  YYSYMBOL_AND = 32,                       /* AND  */
  YYSYMBOL_SET = 33,                       /* SET  */
  YYSYMBOL_ON = 34,                        /* ON  */
  YYSYMBOL_LOAD = 35,                      /* LOAD  */
  YYSYMBOL_DATA = 36,                      /* DATA  */
  YYSYMBOL_INFILE = 37,                    /* INFILE  */
  YYSYMBOL_EQ = 38,                        /* EQ  */
  YYSYMBOL_LT = 39,                        /* LT  */
  YYSYMBOL_GT = 40,                        /* GT  */
  YYSYMBOL_LE = 41,                        /* LE  */
  YYSYMBOL_GE = 42,                        /* GE  */
  YYSYMBOL_NE = 43,                        /* NE  */
  YYSYMBOL_NUMBER = 44,                    /* NUMBER  */
  YYSYMBOL_FLOAT = 45,                     /* FLOAT  */
  YYSYMBOL_ID = 46,                        /* ID  */
  YYSYMBOL_PATH = 47,                      /* PATH  */
  YYSYMBOL_SSS = 48,                       /* SSS  */
  YYSYMBOL_STAR = 49,                      /* STAR  */
  YYSYMBOL_STRING_V = 50,                  /* STRING_V  */
  YYSYMBOL_51_ = 51,                       /* '+'  */
  YYSYMBOL_52_ = 52,                       /* '-'  */
  YYSYMBOL_53_ = 53,                       /* '/'  */
  YYSYMBOL_NEG = 54,                       /* NEG  */
  YYSYMBOL_YYACCEPT = 55,                  /* $accept  */
  YYSYMBOL_commands = 56,                  /* commands  */
  YYSYMBOL_command = 57,                   /* command  */
  YYSYMBOL_exit = 58,                      /* exit  */
  YYSYMBOL_help = 59,                      /* help  */
  YYSYMBOL_sync = 60,                      /* sync  */
  YYSYMBOL_begin = 61,                     /* begin  */
  YYSYMBOL_commit = 62,                    /* commit  */
  YYSYMBOL_rollback = 63,                  /* rollback  */
  YYSYMBOL_drop_table = 64,                /* drop_table  */
  YYSYMBOL_show_tables = 65,               /* show_tables  */
  YYSYMBOL_desc_table = 66,                /* desc_table  */
  YYSYMBOL_create_index = 67,              /* create_index  */
  YYSYMBOL_index_attr_list = 68,           /* index_attr_list  */
  YYSYMBOL_drop_index = 69,                /* drop_index  */
  YYSYMBOL_create_table = 70,              /* create_table  */
  YYSYMBOL_attr_def_list = 71,             /* attr_def_list  */
  YYSYMBOL_attr_def = 72,                  /* attr_def  */
  YYSYMBOL_attr_constraint = 73,           /* attr_constraint  */
  YYSYMBOL_number = 74,                    /* number  */
  YYSYMBOL_type = 75,                      /* type  */
  YYSYMBOL_ID_get = 76,                    /* ID_get  */
  YYSYMBOL_insert = 77,                    /* insert  */
  YYSYMBOL_row_list = 78,                  /* row_list  */
  YYSYMBOL_row = 79,                       /* row  */
  YYSYMBOL_80_1 = 80,                      /* $@1  */
  YYSYMBOL_value_list = 81,                /* value_list  */
  YYSYMBOL_value = 82,                     /* value  */
  YYSYMBOL_signed_value = 83,              /* signed_value  */
  YYSYMBOL_expr = 84,                      /* expr  */
  YYSYMBOL_delete = 85,                    /* delete  */
  YYSYMBOL_update = 86,                    /* update  */
  YYSYMBOL_select = 87,                    /* select  */
  YYSYMBOL_group_clause = 88,              /* group_clause  */
  YYSYMBOL_group_list = 89,                /* group_list  */
  YYSYMBOL_group_item = 90,                /* group_item  */
  YYSYMBOL_order_clause = 91,              /* order_clause  */
  YYSYMBOL_order_list = 92,                /* order_list  */
  YYSYMBOL_order_item = 93,                /* order_item  */
  YYSYMBOL_agg_arg_tail = 94,              /* agg_arg_tail  */
  YYSYMBOL_select_attr = 95,               /* select_attr  */
  YYSYMBOL_select_item_list = 96,          /* select_item_list  */
  YYSYMBOL_select_item = 97,               /* select_item  */
  YYSYMBOL_from_list = 98,                 /* from_list  */
  YYSYMBOL_from_item = 99,                 /* from_item  */
  YYSYMBOL_where = 100,                    /* where  */
  YYSYMBOL_condition_list = 101,           /* condition_list  */
  YYSYMBOL_condition = 102,                /* condition  */
  YYSYMBOL_comOp = 103,                    /* comOp  */
  YYSYMBOL_load_data = 104                 /* load_data  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_uint8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  2
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   234

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  55
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  50
/* YYNRULES -- Number of rules.  */
#define YYNRULES  123
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  245

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   306


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    51,     2,    52,     2,    53,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    54
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   555,   555,   557,   561,   562,   563,   564,   565,   566,
     567,   568,   569,   570,   571,   572,   573,   574,   575,   576,
     577,   581,   586,   591,   597,   603,   609,   615,   621,   627,
     634,   646,   665,   669,   681,   688,   697,   699,   703,   715,
     730,   731,   740,   753,   756,   757,   758,   759,   774,   783,
     795,   796,   800,   800,   806,   808,   813,   816,   819,   828,
     829,   841,   855,   860,   873,   878,   881,   884,   887,   890,
     893,   899,   909,   919,   935,   937,   941,   942,   946,   952,
     961,   963,   967,   968,   972,   978,   984,   991,  1005,  1012,
    1030,  1031,  1035,  1038,  1040,  1044,  1049,  1059,  1067,  1075,
    1083,  1091,  1100,  1131,  1132,  1136,  1139,  1142,  1146,  1148,
    1152,  1154,  1159,  1168,  1186,  1202,  1219,  1239,  1240,  1241,
    1242,  1243,  1244,  1248
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "SEMICOLON", "CREATE",
  "DROP", "TABLE", "TABLES", "INDEX", "SELECT", "DESC", "SHOW", "SYNC",
  "INSERT", "DELETE", "UPDATE", "LBRACE", "RBRACE", "COMMA", "TRX_BEGIN",
  "TRX_COMMIT", "TRX_ROLLBACK", "INT_T", "STRING_T", "FLOAT_T", "HELP",
  "EXIT", "DOT", "INTO", "VALUES", "FROM", "WHERE", "AND", "SET", "ON",
  "LOAD", "DATA", "INFILE", "EQ", "LT", "GT", "LE", "GE", "NE", "NUMBER",
  "FLOAT", "ID", "PATH", "SSS", "STAR", "STRING_V", "'+'", "'-'", "'/'",
  "NEG", "$accept", "commands", "command", "exit", "help", "sync", "begin",
  "commit", "rollback", "drop_table", "show_tables", "desc_table",
  "create_index", "index_attr_list", "drop_index", "create_table",
  "attr_def_list", "attr_def", "attr_constraint", "number", "type",
  "ID_get", "insert", "row_list", "row", "$@1", "value_list", "value",
  "signed_value", "expr", "delete", "update", "select", "group_clause",
  "group_list", "group_item", "order_clause", "order_list", "order_item",
  "agg_arg_tail", "select_attr", "select_item_list", "select_item",
  "from_list", "from_item", "where", "condition_list", "condition",
  "comOp", "load_data", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-186)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -186,    91,  -186,    -1,    16,     5,   -27,    25,    30,     7,
       8,    18,    59,    65,    75,    96,   104,    72,  -186,  -186,
    -186,  -186,  -186,  -186,  -186,  -186,  -186,  -186,  -186,  -186,
    -186,  -186,  -186,  -186,  -186,  -186,    79,    85,   110,    89,
     103,    15,  -186,  -186,     0,  -186,  -186,    15,  -186,    90,
     120,   133,   149,   150,  -186,   109,   112,   123,  -186,  -186,
    -186,  -186,  -186,   122,   141,   126,   115,   159,   160,   137,
      24,    -6,   119,  -186,    15,    15,    15,    15,   121,     5,
    -186,  -186,  -186,   139,   135,   124,   125,   129,   131,   138,
    -186,  -186,  -186,  -186,    62,    80,  -186,  -186,    60,    60,
    -186,  -186,    -8,   132,   133,   153,    15,   168,   136,   148,
    -186,   161,    -9,   164,   140,  -186,   142,   143,  -186,   142,
     121,   145,   144,  -186,  -186,   179,   166,    81,   155,  -186,
      92,   185,   129,   175,  -186,  -186,  -186,  -186,    -7,   147,
     169,  -186,    97,   177,   111,   132,   151,   167,   -16,    92,
    -186,   153,  -186,  -186,  -186,  -186,  -186,  -186,     1,    15,
      15,  -186,  -186,    37,  -186,   135,   152,   161,   192,   156,
     157,  -186,  -186,   128,   147,  -186,   158,  -186,  -186,   172,
     183,  -186,   162,   199,    15,   171,   188,  -186,    15,    10,
      90,   155,  -186,   204,   206,  -186,  -186,  -186,   194,  -186,
     209,   170,   130,  -186,   173,   151,     2,   195,  -186,  -186,
     155,    15,    92,   197,    35,    15,  -186,  -186,  -186,  -186,
     174,  -186,  -186,   212,  -186,  -186,  -186,   176,  -186,   162,
    -186,   155,   188,  -186,  -186,    41,  -186,  -186,    -2,  -186,
    -186,  -186,  -186,  -186,  -186
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       2,     0,     1,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     3,    20,
      19,    14,    15,    16,    17,     9,    10,    11,    12,    13,
       8,     5,     7,     6,     4,    18,     0,     0,     0,     0,
       0,     0,    56,    57,    63,    58,    95,     0,    62,    96,
       0,    93,     0,     0,    23,     0,     0,     0,    24,    25,
      26,    22,    21,     0,     0,     0,     0,     0,     0,    63,
       0,     0,     0,    66,     0,     0,     0,     0,     0,     0,
      92,    29,    28,     0,   108,     0,     0,     0,     0,     0,
      27,    34,    65,    98,     0,     0,    64,    69,    67,    68,
      70,   105,   108,   103,    93,     0,     0,     0,     0,     0,
      48,    36,     0,     0,     0,   101,     0,     0,    97,     0,
       0,    74,     0,    94,    52,     0,    50,     0,   110,    71,
       0,     0,     0,     0,    44,    45,    46,    47,    40,     0,
       0,    90,     0,     0,     0,   104,     0,    80,     0,     0,
      49,     0,   117,   118,   119,   120,   121,   122,     0,     0,
       0,   109,    61,     0,    59,   108,     0,    36,     0,     0,
      41,    39,    32,     0,     0,    99,     0,   102,   100,    78,
      75,    76,     0,     0,     0,     0,    54,    51,     0,   113,
     112,   110,    60,     0,     0,    37,    35,    43,     0,    42,
       0,     0,     0,    91,     0,     0,    84,    81,    82,    73,
     110,     0,     0,     0,     0,     0,   116,   111,    72,   123,
      40,    30,    33,     0,    79,    77,    85,     0,    87,     0,
     106,   110,    54,    53,   114,     0,    38,    31,    88,    83,
     107,    55,   115,    86,    89
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -186,  -186,  -186,  -186,  -186,  -186,  -186,  -186,  -186,  -186,
    -186,  -186,  -186,    43,  -186,  -186,    51,    93,     3,  -186,
    -186,  -186,  -186,    70,  -186,  -186,    -4,  -129,  -147,    -5,
    -186,  -186,  -186,  -186,  -186,    19,  -186,  -186,    -3,   108,
    -186,   127,   154,  -186,   114,   -99,  -185,  -156,  -186,  -186
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,     1,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,   173,    29,    30,   133,   111,   171,   198,
     138,   112,    31,   125,   126,   149,   213,    48,   165,   127,
      32,    33,    34,   147,   180,   181,   183,   207,   208,   142,
      50,    80,    51,   102,   103,   107,   161,   128,   159,    35
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_uint8 yytable[] =
{
      49,   164,   186,   121,   191,    36,   217,    37,   243,   169,
     120,    93,   226,   134,   135,   136,    71,   188,   184,    52,
     164,    41,    39,   106,    40,   230,   215,    72,   210,   227,
     185,    41,    53,    54,   192,    55,    70,   137,    56,   170,
      94,    92,    73,    95,   244,    38,   240,   189,   228,    42,
      43,    44,   234,    45,    46,   231,   216,    47,   242,    42,
      43,    69,    58,    45,    57,   232,   193,    47,    59,    97,
      98,    99,   100,    74,    49,    75,    76,    77,    60,   115,
     116,    42,    43,   164,    74,    45,    75,    76,    77,   117,
      74,     2,    75,    76,    77,     3,     4,   118,   119,    61,
       5,     6,     7,     8,     9,    10,    11,    62,    63,    74,
      12,    13,    14,    77,   175,   176,    15,    16,    66,   152,
     153,   154,   155,   156,   157,    64,    17,   158,   178,   176,
      74,    65,    75,    76,    77,    67,    42,    43,   162,    74,
      45,    75,    76,    77,   163,   200,   201,   223,   201,    68,
      78,    79,    81,    82,   190,    83,    85,    87,    84,    86,
      88,    89,    90,    91,    72,    96,   106,   101,   105,   124,
     108,   129,   114,   109,   130,   110,   131,   113,   122,   132,
     139,   146,   150,   214,   151,   174,   140,   160,   141,   143,
     148,   166,   168,   172,   177,   196,   182,   179,   194,   204,
     197,   205,   209,   199,   203,   211,   212,   218,   206,   219,
     235,   220,   221,   229,   233,   237,   222,   202,   195,   224,
     170,   187,   238,   236,   225,   167,   239,   144,   241,     0,
       0,   123,     0,   104,   145
};

static const yytype_int16 yycheck[] =
{
       5,   130,   149,   102,   160,     6,   191,     8,    10,    16,
      18,    17,    10,    22,    23,    24,    16,    16,    34,    46,
     149,    16,     6,    31,     8,   210,    16,    27,   184,    27,
      46,    16,     7,     3,   163,    28,    41,    46,    30,    46,
      46,    17,    47,    49,    46,    46,   231,    46,    46,    44,
      45,    46,    17,    48,    49,   211,    46,    52,    17,    44,
      45,    46,     3,    48,    46,   212,   165,    52,     3,    74,
      75,    76,    77,    49,    79,    51,    52,    53,     3,    17,
      18,    44,    45,   212,    49,    48,    51,    52,    53,    27,
      49,     0,    51,    52,    53,     4,     5,    17,    18,     3,
       9,    10,    11,    12,    13,    14,    15,     3,    36,    49,
      19,    20,    21,    53,    17,    18,    25,    26,     8,    38,
      39,    40,    41,    42,    43,    46,    35,    46,    17,    18,
      49,    46,    51,    52,    53,    46,    44,    45,    46,    49,
      48,    51,    52,    53,    52,    17,    18,    17,    18,    46,
      30,    18,     3,     3,   159,    46,    33,    16,    46,    37,
      34,    46,     3,     3,    27,    46,    31,    46,    29,    16,
      46,     3,    34,    48,    38,    46,    28,    46,    46,    18,
      16,    36,     3,   188,    18,    16,    46,    32,    46,    46,
      46,     6,    17,    46,    17,     3,    29,    46,    46,    27,
      44,    18,     3,    46,    46,    34,    18,     3,    46,     3,
     215,    17,     3,    18,    17,     3,    46,   174,   167,    46,
      46,   151,    46,   220,   205,   132,   229,   119,   232,    -1,
      -1,   104,    -1,    79,   120
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    56,     0,     4,     5,     9,    10,    11,    12,    13,
      14,    15,    19,    20,    21,    25,    26,    35,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    69,
      70,    77,    85,    86,    87,   104,     6,     8,    46,     6,
       8,    16,    44,    45,    46,    48,    49,    52,    82,    84,
      95,    97,    46,     7,     3,    28,    30,    46,     3,     3,
       3,     3,     3,    36,    46,    46,     8,    46,    46,    46,
      84,    16,    27,    84,    49,    51,    52,    53,    30,    18,
      96,     3,     3,    46,    46,    33,    37,    16,    34,    46,
       3,     3,    17,    17,    46,    49,    46,    84,    84,    84,
      84,    46,    98,    99,    97,    29,    31,   100,    46,    48,
      46,    72,    76,    46,    34,    17,    18,    27,    17,    18,
      18,   100,    46,    96,    16,    78,    79,    84,   102,     3,
      38,    28,    18,    71,    22,    23,    24,    46,    75,    16,
      46,    46,    94,    46,    94,    99,    36,    88,    46,    80,
       3,    18,    38,    39,    40,    41,    42,    43,    46,   103,
      32,   101,    46,    52,    82,    83,     6,    72,    17,    16,
      46,    73,    46,    68,    16,    17,    18,    17,    17,    46,
      89,    90,    29,    91,    34,    46,    83,    78,    16,    46,
      84,   102,    82,   100,    46,    71,     3,    44,    74,    46,
      17,    18,    68,    46,    27,    18,    46,    92,    93,     3,
     102,    34,    18,    81,    84,    16,    46,   101,     3,     3,
      17,     3,    46,    17,    46,    90,    10,    27,    46,    18,
     101,   102,    83,    17,    17,    84,    73,     3,    46,    93,
     101,    81,    17,    10,    46
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    55,    56,    56,    57,    57,    57,    57,    57,    57,
      57,    57,    57,    57,    57,    57,    57,    57,    57,    57,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    67,    68,    68,    69,    70,    71,    71,    72,    72,
      73,    73,    73,    74,    75,    75,    75,    75,    76,    77,
      78,    78,    80,    79,    81,    81,    82,    82,    82,    83,
      83,    83,    84,    84,    84,    84,    84,    84,    84,    84,
      84,    85,    86,    87,    88,    88,    89,    89,    90,    90,
      91,    91,    92,    92,    93,    93,    93,    93,    93,    93,
      94,    94,    95,    96,    96,    97,    97,    97,    97,    97,
      97,    97,    97,    98,    98,    99,    99,    99,   100,   100,
     101,   101,   102,   102,   102,   102,   102,   103,   103,   103,
     103,   103,   103,   104
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     2,     2,     2,     2,     2,     2,     4,     3,     3,
       9,    10,     1,     3,     4,     8,     0,     3,     6,     3,
       0,     1,     2,     1,     1,     1,     1,     1,     1,     6,
       1,     3,     0,     5,     0,     3,     1,     1,     1,     1,
       2,     1,     1,     1,     3,     3,     2,     3,     3,     3,
       3,     5,     8,     8,     0,     2,     1,     3,     1,     3,
       0,     2,     1,     3,     1,     2,     4,     2,     3,     4,
       1,     3,     2,     0,     3,     1,     1,     4,     3,     6,
       6,     4,     6,     1,     3,     1,     6,     7,     0,     3,
       0,     3,     3,     3,     5,     6,     4,     1,     1,     1,
       1,     1,     1,     8
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (scanner, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, scanner); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void *scanner)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (scanner);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void *scanner)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep, scanner);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule, void *scanner)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)], scanner);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule, scanner); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, void *scanner)
{
  YY_USE (yyvaluep);
  YY_USE (scanner);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}






/*----------.
| yyparse.  |
`----------*/

int
yyparse (void *scanner)
{
/* Lookahead token kind.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

    /* Number of syntax errors so far.  */
    int yynerrs = 0;

    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex (&yylval, scanner);
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 21: /* exit: EXIT SEMICOLON  */
#line 581 "yacc_sql.y"
                   {
        CONTEXT->ssql->flag=SCF_EXIT;//"exit";
    }
#line 1812 "yacc_sql.tab.c"
    break;

  case 22: /* help: HELP SEMICOLON  */
#line 586 "yacc_sql.y"
                   {
        CONTEXT->ssql->flag=SCF_HELP;//"help";
    }
#line 1820 "yacc_sql.tab.c"
    break;

  case 23: /* sync: SYNC SEMICOLON  */
#line 591 "yacc_sql.y"
                   {
      CONTEXT->ssql->flag = SCF_SYNC;
    }
#line 1828 "yacc_sql.tab.c"
    break;

  case 24: /* begin: TRX_BEGIN SEMICOLON  */
#line 597 "yacc_sql.y"
                        {
      CONTEXT->ssql->flag = SCF_BEGIN;
    }
#line 1836 "yacc_sql.tab.c"
    break;

  case 25: /* commit: TRX_COMMIT SEMICOLON  */
#line 603 "yacc_sql.y"
                         {
      CONTEXT->ssql->flag = SCF_COMMIT;
    }
#line 1844 "yacc_sql.tab.c"
    break;

  case 26: /* rollback: TRX_ROLLBACK SEMICOLON  */
#line 609 "yacc_sql.y"
                           {
      CONTEXT->ssql->flag = SCF_ROLLBACK;
    }
#line 1852 "yacc_sql.tab.c"
    break;

  case 27: /* drop_table: DROP TABLE ID SEMICOLON  */
#line 615 "yacc_sql.y"
                            {
        CONTEXT->ssql->flag = SCF_DROP_TABLE;//"drop_table";
        drop_table_init(&CONTEXT->ssql->sstr.drop_table, (yyvsp[-1].string));
    }
#line 1861 "yacc_sql.tab.c"
    break;

  case 28: /* show_tables: SHOW TABLES SEMICOLON  */
#line 621 "yacc_sql.y"
                          {
      CONTEXT->ssql->flag = SCF_SHOW_TABLES;
    }
#line 1869 "yacc_sql.tab.c"
    break;

  case 29: /* desc_table: DESC ID SEMICOLON  */
#line 627 "yacc_sql.y"
                      {
      CONTEXT->ssql->flag = SCF_DESC_TABLE;
      desc_table_init(&CONTEXT->ssql->sstr.desc_table, (yyvsp[-1].string));
    }
#line 1878 "yacc_sql.tab.c"
    break;

  case 30: /* create_index: CREATE INDEX ID ON ID LBRACE index_attr_list RBRACE SEMICOLON  */
#line 635 "yacc_sql.y"
                {
			CONTEXT->ssql->flag = SCF_CREATE_INDEX;//"create_index";
			CreateIndex *ci = &CONTEXT->ssql->sstr.create_index;
			ci->index_name = strdup((yyvsp[-6].string));
			ci->relation_name = strdup((yyvsp[-4].string));
			ci->unique = 0;
			ci->attribute_name = ci->attribute_num > 0 ? strdup(ci->attributes[0]) : NULL;
			free((yyvsp[-6].string));
			free((yyvsp[-4].string));
		}
#line 1893 "yacc_sql.tab.c"
    break;

  case 31: /* create_index: CREATE ID INDEX ID ON ID LBRACE index_attr_list RBRACE SEMICOLON  */
#line 647 "yacc_sql.y"
                {
			if (0 != strcasecmp((yyvsp[-8].string), "unique")) {
				CONTEXT->ssql->flag = SCF_ERROR;
				yyerror(scanner, "expect unique");
			}
			CONTEXT->ssql->flag = SCF_CREATE_INDEX;
			CreateIndex *ci = &CONTEXT->ssql->sstr.create_index;
			ci->index_name = strdup((yyvsp[-6].string));
			ci->relation_name = strdup((yyvsp[-4].string));
			ci->unique = 1;
			ci->attribute_name = ci->attribute_num > 0 ? strdup(ci->attributes[0]) : NULL;
			free((yyvsp[-8].string));
			free((yyvsp[-6].string));
			free((yyvsp[-4].string));
		}
#line 1913 "yacc_sql.tab.c"
    break;

  case 32: /* index_attr_list: ID  */
#line 665 "yacc_sql.y"
       {
        CONTEXT->ssql->sstr.create_index.attributes[0] = (yyvsp[0].string);
        CONTEXT->ssql->sstr.create_index.attribute_num = 1;
      }
#line 1922 "yacc_sql.tab.c"
    break;

  case 33: /* index_attr_list: index_attr_list COMMA ID  */
#line 669 "yacc_sql.y"
                               {
        size_t n = CONTEXT->ssql->sstr.create_index.attribute_num;
        if (n < MAX_NUM) {
          CONTEXT->ssql->sstr.create_index.attributes[n] = (yyvsp[0].string);
          CONTEXT->ssql->sstr.create_index.attribute_num = n + 1;
        } else {
          free((yyvsp[0].string));
        }
      }
#line 1936 "yacc_sql.tab.c"
    break;

  case 34: /* drop_index: DROP INDEX ID SEMICOLON  */
#line 682 "yacc_sql.y"
                {
			CONTEXT->ssql->flag=SCF_DROP_INDEX;//"drop_index";
			drop_index_init(&CONTEXT->ssql->sstr.drop_index, (yyvsp[-1].string));
		}
#line 1945 "yacc_sql.tab.c"
    break;

  case 35: /* create_table: CREATE TABLE ID LBRACE attr_def attr_def_list RBRACE SEMICOLON  */
#line 689 "yacc_sql.y"
                {
			CONTEXT->ssql->flag=SCF_CREATE_TABLE;//"create_table";
			// CONTEXT->ssql->sstr.create_table.attribute_count = CONTEXT->value_length;
			create_table_init_name(&CONTEXT->ssql->sstr.create_table, (yyvsp[-5].string));
			//临时变量清零	
			CONTEXT->value_length = 0;
		}
#line 1957 "yacc_sql.tab.c"
    break;

  case 37: /* attr_def_list: COMMA attr_def attr_def_list  */
#line 699 "yacc_sql.y"
                                   {    }
#line 1963 "yacc_sql.tab.c"
    break;

  case 38: /* attr_def: ID_get type LBRACE number RBRACE attr_constraint  */
#line 704 "yacc_sql.y"
                {
			AttrInfo attribute;
			CONTEXT->type_len = 0;
			attr_info_init(&attribute, CONTEXT->id, (yyvsp[-4].number), (yyvsp[-2].number), CONTEXT->nullable);
			create_table_append_attribute(&CONTEXT->ssql->sstr.create_table, &attribute);
			// CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].name =(char*)malloc(sizeof(char));
			// strcpy(CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].name, CONTEXT->id); 
			// CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].type = $2;  
			// CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].length = $4;
			CONTEXT->value_length++;
		}
#line 1979 "yacc_sql.tab.c"
    break;

  case 39: /* attr_def: ID_get type attr_constraint  */
#line 716 "yacc_sql.y"
                {
			AttrInfo attribute;
			attr_info_init(&attribute, CONTEXT->id, (yyvsp[-1].number), CONTEXT->type_len > 0 ? CONTEXT->type_len : 4, CONTEXT->nullable);
			CONTEXT->type_len = 0;
			create_table_append_attribute(&CONTEXT->ssql->sstr.create_table, &attribute);
			// CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].name=(char*)malloc(sizeof(char));
			// strcpy(CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].name, CONTEXT->id); 
			// CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].type=$2;  
			// CONTEXT->ssql->sstr.create_table.attributes[CONTEXT->value_length].length=4; // default attribute length
			CONTEXT->value_length++;
		}
#line 1995 "yacc_sql.tab.c"
    break;

  case 40: /* attr_constraint: %empty  */
#line 730 "yacc_sql.y"
                { CONTEXT->nullable = 0; }
#line 2001 "yacc_sql.tab.c"
    break;

  case 41: /* attr_constraint: ID  */
#line 731 "yacc_sql.y"
         {
        if (0 == strcasecmp((yyvsp[0].string), "nullable")) {
          CONTEXT->nullable = 1;
        } else {
          CONTEXT->ssql->flag = SCF_ERROR;
          yyerror(scanner, "expect nullable or not null");
        }
        free((yyvsp[0].string));
      }
#line 2015 "yacc_sql.tab.c"
    break;

  case 42: /* attr_constraint: ID ID  */
#line 740 "yacc_sql.y"
            {
        if (0 == strcasecmp((yyvsp[-1].string), "not") && 0 == strcasecmp((yyvsp[0].string), "null")) {
          CONTEXT->nullable = 0;
        } else {
          CONTEXT->ssql->flag = SCF_ERROR;
          yyerror(scanner, "expect nullable or not null");
        }
        free((yyvsp[-1].string));
        free((yyvsp[0].string));
      }
#line 2030 "yacc_sql.tab.c"
    break;

  case 43: /* number: NUMBER  */
#line 753 "yacc_sql.y"
                       {(yyval.number) = (yyvsp[0].number);}
#line 2036 "yacc_sql.tab.c"
    break;

  case 44: /* type: INT_T  */
#line 756 "yacc_sql.y"
              { (yyval.number)=INTS; }
#line 2042 "yacc_sql.tab.c"
    break;

  case 45: /* type: STRING_T  */
#line 757 "yacc_sql.y"
                  { (yyval.number)=CHARS; }
#line 2048 "yacc_sql.tab.c"
    break;

  case 46: /* type: FLOAT_T  */
#line 758 "yacc_sql.y"
                 { (yyval.number)=FLOATS; }
#line 2054 "yacc_sql.tab.c"
    break;

  case 47: /* type: ID  */
#line 759 "yacc_sql.y"
            {
		CONTEXT->type_len = 0;
		if (0 == strcasecmp((yyvsp[0].string), "date")) {
			(yyval.number) = DATES;
		} else if (0 == strcasecmp((yyvsp[0].string), "text")) {
			// text 是不限长的字符串，按测试要求一个字段最大 4096 字节
			(yyval.number) = CHARS;
			CONTEXT->type_len = 4096;
		} else {
			(yyval.number) = UNDEFINED;
		}
		free((yyvsp[0].string));
       }
#line 2072 "yacc_sql.tab.c"
    break;

  case 48: /* ID_get: ID  */
#line 775 "yacc_sql.y"
        {
		char *temp=(yyvsp[0].string); 
		snprintf(CONTEXT->id, sizeof(CONTEXT->id), "%s", temp);
	}
#line 2081 "yacc_sql.tab.c"
    break;

  case 49: /* insert: INSERT INTO ID VALUES row_list SEMICOLON  */
#line 784 "yacc_sql.y"
                {
			CONTEXT->ssql->flag=SCF_INSERT;//"insert";
			inserts_init(&CONTEXT->ssql->sstr.insertion, (yyvsp[-3].string), CONTEXT->values, CONTEXT->value_length,
          CONTEXT->row_num, CONTEXT->row_value_num);

      //临时变量清零
      CONTEXT->value_length=0;
      CONTEXT->row_num=0;
    }
#line 2095 "yacc_sql.tab.c"
    break;

  case 52: /* $@1: %empty  */
#line 800 "yacc_sql.y"
           { CONTEXT->row_start = CONTEXT->value_length; }
#line 2101 "yacc_sql.tab.c"
    break;

  case 53: /* row: LBRACE $@1 signed_value value_list RBRACE  */
#line 801 "yacc_sql.y"
    {
      CONTEXT->row_value_num[CONTEXT->row_num++] = CONTEXT->value_length - CONTEXT->row_start;
    }
#line 2109 "yacc_sql.tab.c"
    break;

  case 55: /* value_list: COMMA signed_value value_list  */
#line 808 "yacc_sql.y"
                                     { 
  		// CONTEXT->values[CONTEXT->value_length++] = *$2;
	  }
#line 2117 "yacc_sql.tab.c"
    break;

  case 56: /* value: NUMBER  */
#line 813 "yacc_sql.y"
          {	
  		value_init_integer(&CONTEXT->values[CONTEXT->value_length++], (yyvsp[0].number));
		}
#line 2125 "yacc_sql.tab.c"
    break;

  case 57: /* value: FLOAT  */
#line 816 "yacc_sql.y"
          {
  		value_init_float(&CONTEXT->values[CONTEXT->value_length++], (yyvsp[0].floats));
		}
#line 2133 "yacc_sql.tab.c"
    break;

  case 58: /* value: SSS  */
#line 819 "yacc_sql.y"
         {
			(yyvsp[0].string) = substr((yyvsp[0].string),1,strlen((yyvsp[0].string))-2);
  		value_init_string(&CONTEXT->values[CONTEXT->value_length++], (yyvsp[0].string));
		}
#line 2142 "yacc_sql.tab.c"
    break;

  case 59: /* signed_value: value  */
#line 828 "yacc_sql.y"
          { (yyval.value1) = &CONTEXT->values[CONTEXT->value_length - 1]; }
#line 2148 "yacc_sql.tab.c"
    break;

  case 60: /* signed_value: '-' value  */
#line 829 "yacc_sql.y"
                {
        Value *v = &CONTEXT->values[CONTEXT->value_length - 1];
        if (v->type == INTS) {
          *(int *)v->data = -*(int *)v->data;
        } else if (v->type == FLOATS) {
          *(float *)v->data = -*(float *)v->data;
        } else {
          CONTEXT->ssql->flag = SCF_ERROR;
          yyerror(scanner, "minus only applies to number");
        }
        (yyval.value1) = v;
      }
#line 2165 "yacc_sql.tab.c"
    break;

  case 61: /* signed_value: ID  */
#line 841 "yacc_sql.y"
         {
        if (0 != strcasecmp((yyvsp[0].string), "null")) {
          CONTEXT->ssql->flag = SCF_ERROR;
          yyerror(scanner, "expect null");
        }
        free((yyvsp[0].string));
        Value *v = &CONTEXT->values[CONTEXT->value_length++];
        value_init_null(v);
        (yyval.value1) = v;
      }
#line 2180 "yacc_sql.tab.c"
    break;

  case 62: /* expr: value  */
#line 855 "yacc_sql.y"
          {
        Value *v = &CONTEXT->values[CONTEXT->value_length - 1];
        (yyval.expr) = expr_node_from_value(v);
        if ((yyval.expr) == NULL) { CONTEXT->ssql->flag = SCF_ERROR; }
      }
#line 2190 "yacc_sql.tab.c"
    break;

  case 63: /* expr: ID  */
#line 860 "yacc_sql.y"
         {
        Selects *sub_selects = sub_query_by_name((yyvsp[0].string));
        if (sub_selects != NULL) {
          (yyval.expr) = expr_node_subquery(sub_selects);
        } else if (0 == strcasecmp((yyvsp[0].string), "null")) {
          Value null_value;
          value_init_null(&null_value);
          (yyval.expr) = expr_node_from_value(&null_value);
        } else {
          (yyval.expr) = expr_node_from_attr(NULL, (yyvsp[0].string));
        }
        free((yyvsp[0].string));
      }
#line 2208 "yacc_sql.tab.c"
    break;

  case 64: /* expr: ID DOT ID  */
#line 873 "yacc_sql.y"
                {
        (yyval.expr) = expr_node_from_attr((yyvsp[-2].string), (yyvsp[0].string));
        free((yyvsp[-2].string));
        free((yyvsp[0].string));
      }
#line 2218 "yacc_sql.tab.c"
    break;

  case 65: /* expr: LBRACE expr RBRACE  */
#line 878 "yacc_sql.y"
                         {
        (yyval.expr) = expr_node_paren((yyvsp[-1].expr));
      }
#line 2226 "yacc_sql.tab.c"
    break;

  case 66: /* expr: '-' expr  */
#line 881 "yacc_sql.y"
                         {
        (yyval.expr) = expr_node_unary(EXPR_OP_SUB, (yyvsp[0].expr));
      }
#line 2234 "yacc_sql.tab.c"
    break;

  case 67: /* expr: expr '+' expr  */
#line 884 "yacc_sql.y"
                    {
        (yyval.expr) = expr_node_binary(EXPR_OP_ADD, (yyvsp[-2].expr), (yyvsp[0].expr));
      }
#line 2242 "yacc_sql.tab.c"
    break;

  case 68: /* expr: expr '-' expr  */
#line 887 "yacc_sql.y"
                    {
        (yyval.expr) = expr_node_binary(EXPR_OP_SUB, (yyvsp[-2].expr), (yyvsp[0].expr));
      }
#line 2250 "yacc_sql.tab.c"
    break;

  case 69: /* expr: expr STAR expr  */
#line 890 "yacc_sql.y"
                     {
        (yyval.expr) = expr_node_binary(EXPR_OP_MUL, (yyvsp[-2].expr), (yyvsp[0].expr));
      }
#line 2258 "yacc_sql.tab.c"
    break;

  case 70: /* expr: expr '/' expr  */
#line 893 "yacc_sql.y"
                    {
        (yyval.expr) = expr_node_binary(EXPR_OP_DIV, (yyvsp[-2].expr), (yyvsp[0].expr));
      }
#line 2266 "yacc_sql.tab.c"
    break;

  case 71: /* delete: DELETE FROM ID where SEMICOLON  */
#line 900 "yacc_sql.y"
                {
			CONTEXT->ssql->flag = SCF_DELETE;//"delete";
			deletes_init_relation(&CONTEXT->ssql->sstr.deletion, (yyvsp[-2].string));
			deletes_set_conditions(&CONTEXT->ssql->sstr.deletion, 
					CONTEXT->conditions, CONTEXT->condition_length);
			CONTEXT->condition_length = 0;	
    }
#line 2278 "yacc_sql.tab.c"
    break;

  case 72: /* update: UPDATE ID SET ID EQ signed_value where SEMICOLON  */
#line 910 "yacc_sql.y"
                {
			CONTEXT->ssql->flag = SCF_UPDATE;//"update";
			Value *value = &CONTEXT->values[0];
			updates_init(&CONTEXT->ssql->sstr.update, (yyvsp[-6].string), (yyvsp[-4].string), value, 
					CONTEXT->conditions, CONTEXT->condition_length);
			CONTEXT->condition_length = 0;
		}
#line 2290 "yacc_sql.tab.c"
    break;

  case 73: /* select: SELECT select_attr FROM from_list where group_clause order_clause SEMICOLON  */
#line 920 "yacc_sql.y"
                {

			selects_append_conditions(&CONTEXT->ssql->sstr.selection, CONTEXT->conditions, CONTEXT->condition_length);

			CONTEXT->ssql->flag=SCF_SELECT;//"select";
			// CONTEXT->ssql->sstr.selection.attr_num = CONTEXT->select_length;

			//临时变量清零
			CONTEXT->condition_length=0;
			CONTEXT->from_length=0;
			CONTEXT->select_length=0;
			CONTEXT->value_length = 0;
	}
#line 2308 "yacc_sql.tab.c"
    break;

  case 78: /* group_item: ID  */
#line 946 "yacc_sql.y"
       {
		RelAttr attr;
		relation_attr_init(&attr, NULL, (yyvsp[0].string));
		selects_append_group_by(&CONTEXT->ssql->sstr.selection, &attr);
		free((yyvsp[0].string));
	}
#line 2319 "yacc_sql.tab.c"
    break;

  case 79: /* group_item: ID DOT ID  */
#line 952 "yacc_sql.y"
                {
		RelAttr attr;
		relation_attr_init(&attr, (yyvsp[-2].string), (yyvsp[0].string));
		selects_append_group_by(&CONTEXT->ssql->sstr.selection, &attr);
		free((yyvsp[-2].string));
		free((yyvsp[0].string));
	}
#line 2331 "yacc_sql.tab.c"
    break;

  case 84: /* order_item: ID  */
#line 972 "yacc_sql.y"
       {
		RelAttr attr;
		relation_attr_init(&attr, NULL, (yyvsp[0].string));
		selects_append_order_by(&CONTEXT->ssql->sstr.selection, &attr, 1);
		free((yyvsp[0].string));
	}
#line 2342 "yacc_sql.tab.c"
    break;

  case 85: /* order_item: ID DESC  */
#line 978 "yacc_sql.y"
              {
		RelAttr attr;
		relation_attr_init(&attr, NULL, (yyvsp[-1].string));
		selects_append_order_by(&CONTEXT->ssql->sstr.selection, &attr, 0);
		free((yyvsp[-1].string));
	}
#line 2353 "yacc_sql.tab.c"
    break;

  case 86: /* order_item: ID DOT ID DESC  */
#line 984 "yacc_sql.y"
                     {
		RelAttr attr;
		relation_attr_init(&attr, (yyvsp[-3].string), (yyvsp[-1].string));
		selects_append_order_by(&CONTEXT->ssql->sstr.selection, &attr, 0);
		free((yyvsp[-3].string));
		free((yyvsp[-1].string));
	}
#line 2365 "yacc_sql.tab.c"
    break;

  case 87: /* order_item: ID ID  */
#line 991 "yacc_sql.y"
            {
		int asc = 1;
		if (0 == strcasecmp((yyvsp[0].string), "desc")) {
			asc = 0;
		} else if (0 != strcasecmp((yyvsp[0].string), "asc")) {
			CONTEXT->ssql->flag = SCF_ERROR;
			yyerror(scanner, "expect ASC or DESC");
		}
		RelAttr attr;
		relation_attr_init(&attr, NULL, (yyvsp[-1].string));
		selects_append_order_by(&CONTEXT->ssql->sstr.selection, &attr, asc);
		free((yyvsp[-1].string));
		free((yyvsp[0].string));
	}
#line 2384 "yacc_sql.tab.c"
    break;

  case 88: /* order_item: ID DOT ID  */
#line 1005 "yacc_sql.y"
                {
		RelAttr attr;
		relation_attr_init(&attr, (yyvsp[-2].string), (yyvsp[0].string));
		selects_append_order_by(&CONTEXT->ssql->sstr.selection, &attr, 1);
		free((yyvsp[-2].string));
		free((yyvsp[0].string));
	}
#line 2396 "yacc_sql.tab.c"
    break;

  case 89: /* order_item: ID DOT ID ID  */
#line 1012 "yacc_sql.y"
                   {
		int asc = 1;
		if (0 == strcasecmp((yyvsp[0].string), "desc")) {
			asc = 0;
		} else if (0 != strcasecmp((yyvsp[0].string), "asc")) {
			CONTEXT->ssql->flag = SCF_ERROR;
			yyerror(scanner, "expect ASC or DESC");
		}
		RelAttr attr;
		relation_attr_init(&attr, (yyvsp[-3].string), (yyvsp[-1].string));
		selects_append_order_by(&CONTEXT->ssql->sstr.selection, &attr, asc);
		free((yyvsp[-3].string));
		free((yyvsp[-1].string));
		free((yyvsp[0].string));
	}
#line 2416 "yacc_sql.tab.c"
    break;

  case 90: /* agg_arg_tail: ID  */
#line 1030 "yacc_sql.y"
       { free((yyvsp[0].string)); }
#line 2422 "yacc_sql.tab.c"
    break;

  case 91: /* agg_arg_tail: agg_arg_tail COMMA ID  */
#line 1031 "yacc_sql.y"
                            { free((yyvsp[0].string)); }
#line 2428 "yacc_sql.tab.c"
    break;

  case 95: /* select_item: STAR  */
#line 1044 "yacc_sql.y"
         {
			RelAttr attr;
			relation_attr_init(&attr, NULL, "*");
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
		}
#line 2438 "yacc_sql.tab.c"
    break;

  case 96: /* select_item: expr  */
#line 1049 "yacc_sql.y"
           {
			RelAttr attr;
			if ((yyvsp[0].expr) != NULL && (yyvsp[0].expr)->type == EXPR_ATTR_NODE) {
				relation_attr_init(&attr, (yyvsp[0].expr)->relation_name, (yyvsp[0].expr)->attribute_name);
			} else {
				relation_attr_init(&attr, NULL, "");
				attr.expr = (yyvsp[0].expr);
			}
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
		}
#line 2453 "yacc_sql.tab.c"
    break;

  case 97: /* select_item: ID LBRACE STAR RBRACE  */
#line 1059 "yacc_sql.y"
                                {
			int agg = agg_type_of_name((yyvsp[-3].string));
			free((yyvsp[-3].string));
			RelAttr attr;
			relation_attr_init(&attr, NULL, "*");
			attr.agg_type = agg;
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
		}
#line 2466 "yacc_sql.tab.c"
    break;

  case 98: /* select_item: ID LBRACE RBRACE  */
#line 1067 "yacc_sql.y"
                           {
			int agg = agg_type_of_name((yyvsp[-2].string));
			free((yyvsp[-2].string));
			RelAttr attr;
			relation_attr_init(&attr, NULL, "");
			attr.agg_type = agg;
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
		}
#line 2479 "yacc_sql.tab.c"
    break;

  case 99: /* select_item: ID LBRACE ID COMMA agg_arg_tail RBRACE  */
#line 1075 "yacc_sql.y"
                                                 {
			int agg = agg_type_of_name((yyvsp[-5].string));
			free((yyvsp[-5].string));
			RelAttr attr;
			relation_attr_init(&attr, NULL, "");
			attr.agg_type = agg == AGG_NONE ? AGG_COUNT : agg;
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
		}
#line 2492 "yacc_sql.tab.c"
    break;

  case 100: /* select_item: ID LBRACE STAR COMMA agg_arg_tail RBRACE  */
#line 1083 "yacc_sql.y"
                                                   {
			int agg = agg_type_of_name((yyvsp[-5].string));
			free((yyvsp[-5].string));
			RelAttr attr;
			relation_attr_init(&attr, NULL, "");
			attr.agg_type = agg == AGG_NONE ? AGG_COUNT : agg;
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
		}
#line 2505 "yacc_sql.tab.c"
    break;

  case 101: /* select_item: ID LBRACE ID RBRACE  */
#line 1091 "yacc_sql.y"
                              {
			int agg = agg_type_of_name((yyvsp[-3].string));
			free((yyvsp[-3].string));
			RelAttr attr;
			relation_attr_init(&attr, NULL, (yyvsp[-1].string));
			attr.agg_type = agg;
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
			free((yyvsp[-1].string));
		}
#line 2519 "yacc_sql.tab.c"
    break;

  case 102: /* select_item: ID LBRACE ID DOT ID RBRACE  */
#line 1100 "yacc_sql.y"
                                     {
			int agg = agg_type_of_name((yyvsp[-5].string));
			free((yyvsp[-5].string));
			RelAttr attr;
			relation_attr_init(&attr, (yyvsp[-3].string), (yyvsp[-1].string));
			attr.agg_type = agg;
			selects_append_attribute(&CONTEXT->ssql->sstr.selection, &attr);
			free((yyvsp[-3].string));
			free((yyvsp[-1].string));
		}
#line 2534 "yacc_sql.tab.c"
    break;

  case 105: /* from_item: ID  */
#line 1136 "yacc_sql.y"
       {
        selects_append_relation(&CONTEXT->ssql->sstr.selection, (yyvsp[0].string));
      }
#line 2542 "yacc_sql.tab.c"
    break;

  case 106: /* from_item: from_item ID ID ON condition condition_list  */
#line 1139 "yacc_sql.y"
                                                  {  /* inner join t on ... */
        selects_append_relation(&CONTEXT->ssql->sstr.selection, (yyvsp[-2].string));
      }
#line 2550 "yacc_sql.tab.c"
    break;

  case 107: /* from_item: from_item ID ID ID ON condition condition_list  */
#line 1142 "yacc_sql.y"
                                                     {  /* inner/left/right join t on ... */
        selects_append_relation(&CONTEXT->ssql->sstr.selection, (yyvsp[-2].string));
      }
#line 2558 "yacc_sql.tab.c"
    break;

  case 109: /* where: WHERE condition condition_list  */
#line 1148 "yacc_sql.y"
                                     {	
				// CONTEXT->conditions[CONTEXT->condition_length++]=*$2;
			}
#line 2566 "yacc_sql.tab.c"
    break;

  case 111: /* condition_list: AND condition condition_list  */
#line 1154 "yacc_sql.y"
                                   {
				// CONTEXT->conditions[CONTEXT->condition_length++]=*$2;
			}
#line 2574 "yacc_sql.tab.c"
    break;

  case 112: /* condition: expr comOp expr  */
#line 1160 "yacc_sql.y"
                {
			Condition condition;
			memset(&condition, 0, sizeof(condition));
			condition.comp = CONTEXT->comp;
			condition.left_expr = (yyvsp[-2].expr);
			condition.right_expr = (yyvsp[0].expr);
			CONTEXT->conditions[CONTEXT->condition_length++] = condition;
		}
#line 2587 "yacc_sql.tab.c"
    break;

  case 113: /* condition: expr ID ID  */
#line 1169 "yacc_sql.y"
                {
			Condition condition;
			memset(&condition, 0, sizeof(condition));
			if (0 == strcasecmp((yyvsp[-1].string), "is") && 0 == strcasecmp((yyvsp[0].string), "null")) {
				condition.comp = IS_NULL;
			} else if (0 == strcasecmp((yyvsp[-1].string), "not") && 0 == strcasecmp((yyvsp[0].string), "null")) {
				condition.comp = IS_NOT_NULL;
			} else {
				CONTEXT->ssql->flag = SCF_ERROR;
				yyerror(scanner, "expect is null or is not null");
			}
			condition.left_expr = (yyvsp[-2].expr);
			condition.right_expr = NULL;
			CONTEXT->conditions[CONTEXT->condition_length++] = condition;
			free((yyvsp[-1].string));
			free((yyvsp[0].string));
		}
#line 2609 "yacc_sql.tab.c"
    break;

  case 114: /* condition: expr ID LBRACE expr RBRACE  */
#line 1187 "yacc_sql.y"
                {
			/* in (子查询) */
			Condition condition;
			memset(&condition, 0, sizeof(condition));
			if (0 == strcasecmp((yyvsp[-3].string), "in")) {
				condition.comp = IN_OP;
			} else {
				CONTEXT->ssql->flag = SCF_ERROR;
				yyerror(scanner, "expect in");
			}
			condition.left_expr = (yyvsp[-4].expr);
			condition.right_expr = (yyvsp[-1].expr);
			CONTEXT->conditions[CONTEXT->condition_length++] = condition;
			free((yyvsp[-3].string));
		}
#line 2629 "yacc_sql.tab.c"
    break;

  case 115: /* condition: expr ID ID LBRACE expr RBRACE  */
#line 1203 "yacc_sql.y"
                {
			/* not in (子查询) */
			Condition condition;
			memset(&condition, 0, sizeof(condition));
			if (0 == strcasecmp((yyvsp[-4].string), "not") && 0 == strcasecmp((yyvsp[-3].string), "in")) {
				condition.comp = NOT_IN_OP;
			} else {
				CONTEXT->ssql->flag = SCF_ERROR;
				yyerror(scanner, "expect not in");
			}
			condition.left_expr = (yyvsp[-5].expr);
			condition.right_expr = (yyvsp[-1].expr);
			CONTEXT->conditions[CONTEXT->condition_length++] = condition;
			free((yyvsp[-4].string));
			free((yyvsp[-3].string));
		}
#line 2650 "yacc_sql.tab.c"
    break;

  case 116: /* condition: expr ID ID ID  */
#line 1220 "yacc_sql.y"
                {
			Condition condition;
			memset(&condition, 0, sizeof(condition));
			if (0 == strcasecmp((yyvsp[-2].string), "is") && 0 == strcasecmp((yyvsp[-1].string), "not") && 0 == strcasecmp((yyvsp[0].string), "null")) {
				condition.comp = IS_NOT_NULL;
			} else {
				CONTEXT->ssql->flag = SCF_ERROR;
				yyerror(scanner, "expect is not null");
			}
			condition.left_expr = (yyvsp[-3].expr);
			condition.right_expr = NULL;
			CONTEXT->conditions[CONTEXT->condition_length++] = condition;
			free((yyvsp[-2].string));
			free((yyvsp[-1].string));
			free((yyvsp[0].string));
		}
#line 2671 "yacc_sql.tab.c"
    break;

  case 117: /* comOp: EQ  */
#line 1239 "yacc_sql.y"
             { CONTEXT->comp = EQUAL_TO; }
#line 2677 "yacc_sql.tab.c"
    break;

  case 118: /* comOp: LT  */
#line 1240 "yacc_sql.y"
         { CONTEXT->comp = LESS_THAN; }
#line 2683 "yacc_sql.tab.c"
    break;

  case 119: /* comOp: GT  */
#line 1241 "yacc_sql.y"
         { CONTEXT->comp = GREAT_THAN; }
#line 2689 "yacc_sql.tab.c"
    break;

  case 120: /* comOp: LE  */
#line 1242 "yacc_sql.y"
         { CONTEXT->comp = LESS_EQUAL; }
#line 2695 "yacc_sql.tab.c"
    break;

  case 121: /* comOp: GE  */
#line 1243 "yacc_sql.y"
         { CONTEXT->comp = GREAT_EQUAL; }
#line 2701 "yacc_sql.tab.c"
    break;

  case 122: /* comOp: NE  */
#line 1244 "yacc_sql.y"
         { CONTEXT->comp = NOT_EQUAL; }
#line 2707 "yacc_sql.tab.c"
    break;

  case 123: /* load_data: LOAD DATA INFILE SSS INTO TABLE ID SEMICOLON  */
#line 1249 "yacc_sql.y"
                {
		  CONTEXT->ssql->flag = SCF_LOAD_DATA;
			load_data_init(&CONTEXT->ssql->sstr.load_data, (yyvsp[-1].string), (yyvsp[-4].string));
		}
#line 2716 "yacc_sql.tab.c"
    break;


#line 2720 "yacc_sql.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (scanner, YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, scanner);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, scanner);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (scanner, YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, scanner);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, scanner);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 1254 "yacc_sql.y"

//_____________________________________________________________________
extern void scan_string(const char *str, yyscan_t scanner);

int sql_parse(const char *s, Query *sqls){
	ParserContext context;
	memset(&context, 0, sizeof(context));

	char *rewritten = rewrite_order_by(s);

	// 先把子查询摘出来单独解析，替换成 _sqN_ 占位符
	SubQueryPool pool;
	memset(&pool, 0, sizeof(pool));
	CUR_SUB_POOL = &pool;
	char *expanded = rewritten == NULL ? NULL : extract_sub_queries(rewritten);

	yyscan_t scanner;
	yylex_init_extra(&context, &scanner);
	context.ssql = sqls;
	const char *final_sql = expanded != NULL ? expanded : (rewritten != NULL ? rewritten : s);
	scan_string(final_sql, scanner);
	int result = yyparse(scanner);
	yylex_destroy(scanner);

	if (pool.error) {
		sqls->flag = SCF_ERROR;
		result = 1;
		// 出错的子查询也可能已经把 flag 改掉了，这里统一置错
	}
	free(expanded);
	free(rewritten);
	CUR_SUB_POOL = NULL;
	return result;
}
