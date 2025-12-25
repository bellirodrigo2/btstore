/*
** BTSTORE: Stub parse.h
**
** Este arquivo é um stub mínimo para satisfazer as dependências de compilação.
** O parse.h original é gerado pelo lemon parser a partir de parse.y e contém
** definições de tokens SQL (TK_*) que não são usados pelo storage engine.
**
** Se erros de compilação ocorrerem referenciando TK_*, adicionar as definições
** necessárias aqui.
*/

#ifndef PARSE_H
#define PARSE_H

/* Token definitions - stub values */
/* Estes são usados pelo SQL parser que não incluímos */

#define TK_SEMI            1
#define TK_EXPLAIN         2
#define TK_QUERY           3
#define TK_PLAN            4
#define TK_BEGIN           5
#define TK_TRANSACTION     6
#define TK_DEFERRED        7
#define TK_IMMEDIATE       8
#define TK_EXCLUSIVE       9
#define TK_COMMIT         10
#define TK_END            11
#define TK_ROLLBACK       12
#define TK_SAVEPOINT      13
#define TK_RELEASE        14
#define TK_TO             15
#define TK_TABLE          16
#define TK_CREATE         17
#define TK_IF             18
#define TK_NOT            19
#define TK_EXISTS         20
#define TK_TEMP           21
#define TK_LP             22
#define TK_RP             23
#define TK_AS             24
#define TK_COMMA          25
#define TK_ID             26
#define TK_INDEXED        27
#define TK_ABORT          28
#define TK_ACTION         29
#define TK_AFTER          30
#define TK_ANALYZE        31
#define TK_ASC            32
#define TK_ATTACH         33
#define TK_BEFORE         34
#define TK_BY             35
#define TK_CASCADE        36
#define TK_CAST           37
#define TK_CONFLICT       38
#define TK_DATABASE       39
#define TK_DESC           40
#define TK_DETACH         41
#define TK_EACH           42
#define TK_FAIL           43
#define TK_FOR            44
#define TK_IGNORE         45
#define TK_INITIALLY      46
#define TK_INSTEAD        47
#define TK_LIKE_KW        48
#define TK_MATCH          49
#define TK_NO             50
#define TK_KEY            51
#define TK_OF             52
#define TK_OFFSET         53
#define TK_PRAGMA         54
#define TK_RAISE          55
#define TK_RECURSIVE      56
#define TK_REPLACE        57
#define TK_RESTRICT       58
#define TK_ROW            59
#define TK_TRIGGER        60
#define TK_VACUUM         61
#define TK_VIEW           62
#define TK_VIRTUAL        63
#define TK_WITH           64
#define TK_REINDEX        65
#define TK_RENAME         66
#define TK_CTIME_KW       67
#define TK_ANY            68
#define TK_OR             69
#define TK_AND            70
#define TK_IS             71
#define TK_BETWEEN        72
#define TK_IN             73
#define TK_ISNULL         74
#define TK_NOTNULL        75
#define TK_NE             76
#define TK_EQ             77
#define TK_GT             78
#define TK_LE             79
#define TK_LT             80
#define TK_GE             81
#define TK_ESCAPE         82
#define TK_BITAND         83
#define TK_BITOR          84
#define TK_LSHIFT         85
#define TK_RSHIFT         86
#define TK_PLUS           87
#define TK_MINUS          88
#define TK_STAR           89
#define TK_SLASH          90
#define TK_REM            91
#define TK_CONCAT         92
#define TK_COLLATE        93
#define TK_BITNOT         94
#define TK_STRING         95
#define TK_JOIN_KW        96
#define TK_CONSTRAINT     97
#define TK_DEFAULT        98
#define TK_NULL           99
#define TK_PRIMARY       100
#define TK_UNIQUE        101
#define TK_CHECK         102
#define TK_REFERENCES    103
#define TK_AUTOINCR      104
#define TK_ON            105
#define TK_INSERT        106
#define TK_DELETE        107
#define TK_UPDATE        108
#define TK_SET           109
#define TK_DEFERRABLE    110
#define TK_FOREIGN       111
#define TK_DROP          112
#define TK_UNION         113
#define TK_ALL           114
#define TK_EXCEPT        115
#define TK_INTERSECT     116
#define TK_SELECT        117
#define TK_VALUES        118
#define TK_DISTINCT      119
#define TK_DOT           120
#define TK_FROM          121
#define TK_JOIN          122
#define TK_USING         123
#define TK_ORDER         124
#define TK_GROUP         125
#define TK_HAVING        126
#define TK_LIMIT         127
#define TK_WHERE         128
#define TK_INTO          129
#define TK_FLOAT         130
#define TK_BLOB          131
#define TK_INTEGER       132
#define TK_VARIABLE      133
#define TK_CASE          134
#define TK_WHEN          135
#define TK_THEN          136
#define TK_ELSE          137
#define TK_INDEX         138
#define TK_ALTER         139
#define TK_ADD           140
#define TK_COLUMNKW      141
#define TK_REGISTER      150

/* Pseudo-tokens */
#define TK_SPACE         200
#define TK_ILLEGAL       201
#define TK_COMMENT       202

#endif /* PARSE_H */
