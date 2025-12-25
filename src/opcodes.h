/*
** BTSTORE: Stub opcodes.h
**
** Este arquivo é um stub mínimo. O opcodes.h original é gerado durante
** o build do SQLite e contém definições de opcodes da VDBE (Virtual
** Database Engine) que não são usados pelo storage engine puro.
*/

#ifndef OPCODES_H
#define OPCODES_H

/* Stub - VDBE opcodes não são usados pelo btree storage engine */

#define OP_Noop           0
#define OP_Goto           1
#define OP_Halt           2
#define OP_Integer        3
#define OP_String         4
#define OP_Null           5
#define OP_Blob           6
#define OP_Variable       7
#define OP_Move           8
#define OP_Copy           9
#define OP_SCopy         10
#define OP_ResultRow     11
#define OP_Concat        12
#define OP_Function      13
#define OP_Not           14
#define OP_AddImm        15
#define OP_MustBeInt     16
#define OP_RealAffinity  17
#define OP_Permutation   18
#define OP_Compare       19
#define OP_IsTrue        20
#define OP_Offset        21
#define OP_Column        22
#define OP_TypeCheck     23
#define OP_Affinity      24
#define OP_MakeRecord    25
#define OP_Count         26
#define OP_Savepoint     27
#define OP_AutoCommit    28
#define OP_Transaction   29
#define OP_ReadCookie    30
#define OP_SetCookie     31
#define OP_OpenRead      32
#define OP_OpenWrite     33
#define OP_ReopenIdx     34
#define OP_BitAnd        35
#define OP_BitOr         36
#define OP_ShiftLeft     37
#define OP_ShiftRight    38
#define OP_Add           39
#define OP_Subtract      40
#define OP_Multiply      41
#define OP_Divide        42
#define OP_Remainder     43
#define OP_OpenDup       44
#define OP_Close         45
#define OP_SeekLT        46
#define OP_SeekLE        47
#define OP_SeekGE        48
#define OP_SeekGT        49
#define OP_NoConflict    50
#define OP_NotFound      51
#define OP_Found         52
#define OP_SeekRowid     53
#define OP_NotExists     54
#define OP_Sequence      55
#define OP_NewRowid      56
#define OP_Insert        57
#define OP_Delete        58
#define OP_ResetCount    59
#define OP_SorterCompare 60
#define OP_SorterData    61
#define OP_RowData       62
#define OP_Rowid         63
#define OP_NullRow       64
#define OP_SeekEnd       65
#define OP_SorterInsert  66
#define OP_IdxInsert     67
#define OP_IdxDelete     68
#define OP_DeferredSeek  69
#define OP_IdxRowid      70
#define OP_Real          71
#define OP_Destroy       72
#define OP_Clear         73
#define OP_ResetSorter   74
#define OP_CreateBtree   75
#define OP_SqlExec       76
#define OP_ParseSchema   77
#define OP_LoadAnalysis  78
#define OP_DropTable     79
#define OP_DropIndex     80
#define OP_DropTrigger   81
#define OP_IntegrityCk   82
#define OP_RowSetAdd     83
#define OP_Param         84
#define OP_FkCounter     85
#define OP_MemMax        86
#define OP_OffsetLimit   87
#define OP_AggInverse    88
#define OP_AggStep       89
#define OP_AggStep1      90
#define OP_AggValue      91
#define OP_AggFinal      92
#define OP_Expire        93
#define OP_CursorLock    94
#define OP_CursorUnlock  95
#define OP_TableLock     96
#define OP_VBegin        97
#define OP_VCreate       98
#define OP_VDestroy      99
#define OP_VOpen        100
#define OP_VCheck       101
#define OP_VColumn      102
#define OP_VRename      103
#define OP_Pagecount    104
#define OP_MaxPgcnt     105
#define OP_Trace        106
#define OP_CursorHint   107
#define OP_Noop2        108
#define OP_ReleaseReg   109
#define OP_Explain      110

/* Properties - stub */
#define OPFLG_JUMP      0x01
#define OPFLG_IN1       0x02
#define OPFLG_IN2       0x04
#define OPFLG_IN3       0x08
#define OPFLG_OUT2      0x10
#define OPFLG_OUT3      0x20

#endif /* OPCODES_H */
