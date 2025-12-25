# Plano de Extração do Storage Engine do SQLite

## Resumo Executivo

Este documento detalha o plano de extração e isolamento da camada de storage do SQLite, criando uma biblioteca standalone chamada **libbtreestore** que exponha diretamente as APIs de baixo nível para manipulação de B-trees.

---

## Filosofia de Implementação

### Princípio Central: ZERO Modificação no Código SQLite

**Abordagem escolhida:**

1. **Código SQLite 100% intacto** - não modificar nenhum arquivo .c ou .h original
2. **Wrapper fino com inline functions** - chamadas diretas às funções SQLite
3. **Typedefs para renomear** - tipos e structs com nomes próprios da biblioteca
4. **Comentários para tracking** - linhas não usadas são comentadas (não deletadas)
5. **Facilidade de atualização** - ao atualizar SQLite, basta re-aplicar comentários

### Benefícios

- **Manutenibilidade**: Atualizações do SQLite são triviais de incorporar
- **Confiabilidade**: Código testado do SQLite permanece intacto
- **Rastreabilidade**: Git mostra exatamente o que foi "desabilitado"
- **Reversibilidade**: Fácil reverter qualquer mudança

### Estratégia de Comentários

```c
// Em sqliteInt.h ou outros headers, comentar campos/funções não usadas:

struct sqlite3 {
  sqlite3_vfs *pVfs;            /* BTSTORE: USADO - OS Interface */
  // struct Vdbe *pVdbe;        /* BTSTORE: NAO_USADO - List of active VMs */
  // CollSeq *pDfltColl;        /* BTSTORE: NAO_USADO - BINARY collseq */
  sqlite3_mutex *mutex;         /* BTSTORE: USADO - Connection mutex */
  Db *aDb;                      /* BTSTORE: USADO - All backends */
  // ... etc
};
```

---

## Fase 1: Análise de Dependências e Mapeamento

### 1.1 Arquivos do SQLite Copiados para src/

| Categoria | Arquivos | Status |
|-----------|----------|--------|
| **B-tree** | `btree.c`, `btree.h`, `btreeInt.h`, `btmutex.c` | ✅ Copiado |
| **Pager** | `pager.c`, `pager.h` | ✅ Copiado |
| **WAL** | `wal.c`, `wal.h` | ✅ Copiado |
| **Page Cache** | `pcache.c`, `pcache1.c`, `pcache.h` | ✅ Copiado |
| **OS Layer** | `os.c`, `os.h`, `os_unix.c`, `os_win.c`, `os_common.h`, `os_setup.h`, `os_kv.c` | ✅ Copiado |
| **Mutex** | `mutex.c`, `mutex.h`, `mutex_unix.c`, `mutex_w32.c`, `mutex_noop.c` | ✅ Copiado |
| **Utilitários** | `bitvec.c`, `hash.c`, `hash.h`, `util.c`, `printf.c`, `utf.c`, `random.c` | ✅ Copiado |
| **Memória** | `malloc.c`, `mem0.c`, `mem1.c`, `mem2.c`, `mem3.c`, `mem5.c`, `memdb.c` | ✅ Copiado |
| **Backup** | `backup.c` | ✅ Copiado |
| **Extras** | `dbpage.c` | ✅ Copiado |

### 1.2 Arquivos Ainda Necessários (copiar do SQLite)

```
sqliteInt.h      - Header principal (será comentado, não modificado)
sqlite3.h        - API pública (tipos, constantes)
sqliteLimit.h    - Limites de configuração
sqlite3ext.h     - API de extensões (pode precisar parcialmente)
vdbeInt.h        - Pode precisar de alguns typedefs
msvc.h           - Compatibilidade MSVC
vxworks.h        - Compatibilidade VxWorks
```

### 1.3 Arquivos SQL que NÃO serão copiados

```
parse.y, tokenize.c          # Parser SQL
prepare.c, build.c           # SQL Compilation
expr.c, resolve.c            # Expressões SQL
where.c, wherecode.c         # Query Optimizer
select.c, insert.c, delete.c, update.c  # DML
alter.c, trigger.c, pragma.c # DDL
vdbe*.c (10 arquivos)        # Virtual Machine
func.c, date.c, json.c       # Funções SQL
window.c, analyze.c          # Features SQL
fkey.c, vtab.c               # Foreign Keys, Virtual Tables
main.c                       # Inicialização SQL-oriented
```

---

## Fase 2: Arquitetura do Wrapper

### 2.1 Estrutura de Arquivos

```
btstore/
├── include/
│   └── btstore.h            # API pública - typedefs + inline wrappers
├── src/
│   ├── btstore_glue.c       # Código de cola mínimo (se necessário)
│   ├── btstore_config.h     # Configuração de compilação
│   │
│   │── [arquivos SQLite originais - NÃO MODIFICADOS exceto comentários]
│   ├── sqliteInt.h          # Com comentários BTSTORE:NAO_USADO
│   ├── sqlite3.h
│   ├── btree.c
│   ├── btree.h
│   ├── pager.c
│   ├── ... etc
│   │
│   └── sqlite_commented.diff # Diff com todos os comentários aplicados
│
├── test/
├── examples/
├── CMakeLists.txt
├── Makefile
└── plan.md
```

### 2.2 Header Público: btstore.h

```c
#ifndef BTSTORE_H
#define BTSTORE_H

#include "sqlite3.h"
#include "btree.h"
#include "pager.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
** ==========================================================================
** TYPEDEFS - Renomear tipos SQLite para namespace btstore
** ==========================================================================
*/

/* Tipos principais */
typedef sqlite3           BtStore;        /* Database connection */
typedef Btree             BtHandle;       /* B-tree handle */
typedef BtCursor          BtStoreCursor;  /* Cursor for traversal */
typedef Pager             BtPager;        /* Page manager */
typedef DbPage            BtPage;         /* Page handle */
typedef Pgno              BtPageNo;       /* Page number type */

/* Tipos de configuração */
typedef sqlite3_vfs       BtVfs;          /* Virtual file system */
typedef sqlite3_file      BtFile;         /* File handle */
typedef sqlite3_mutex     BtMutex;        /* Mutex handle */

/* Payload para insert */
typedef BtreePayload      BtPayload;      /* Insert payload */

/*
** ==========================================================================
** CONSTANTES
** ==========================================================================
*/

/* Códigos de retorno - mesmo valores do SQLite */
#define BTSTORE_OK           SQLITE_OK           /* 0 - Success */
#define BTSTORE_ERROR        SQLITE_ERROR        /* 1 - Generic error */
#define BTSTORE_BUSY         SQLITE_BUSY         /* 5 - Database busy */
#define BTSTORE_LOCKED       SQLITE_LOCKED       /* 6 - Table locked */
#define BTSTORE_NOMEM        SQLITE_NOMEM        /* 7 - Out of memory */
#define BTSTORE_READONLY     SQLITE_READONLY     /* 8 - Read-only */
#define BTSTORE_IOERR        SQLITE_IOERR        /* 10 - I/O error */
#define BTSTORE_CORRUPT      SQLITE_CORRUPT      /* 11 - Database corrupt */
#define BTSTORE_NOTFOUND     SQLITE_NOTFOUND     /* 12 - Not found */
#define BTSTORE_FULL         SQLITE_FULL         /* 13 - Database full */
#define BTSTORE_CANTOPEN     SQLITE_CANTOPEN     /* 14 - Can't open */
#define BTSTORE_PROTOCOL     SQLITE_PROTOCOL     /* 15 - Lock protocol */
#define BTSTORE_DONE         SQLITE_DONE         /* 101 - Finished */
#define BTSTORE_ROW          SQLITE_ROW          /* 100 - Row ready */

/* Flags para btstore_open / sqlite3BtreeOpen */
#define BTSTORE_OMIT_JOURNAL  BTREE_OMIT_JOURNAL  /* 1 */
#define BTSTORE_MEMORY        BTREE_MEMORY        /* 2 */
#define BTSTORE_SINGLE        BTREE_SINGLE        /* 4 */

/* Flags para criação de B-tree */
#define BTSTORE_INTKEY       BTREE_INTKEY        /* 1 - Integer keys (rowid) */
#define BTSTORE_BLOBKEY      BTREE_BLOBKEY       /* 2 - Blob keys (index) */

/* Flags para cursor */
#define BTSTORE_WRCSR        BTREE_WRCSR         /* Write cursor */
#define BTSTORE_FORDELETE    BTREE_FORDELETE     /* For delete only */

/* Flags para insert/delete */
#define BTSTORE_SAVEPOSITION BTREE_SAVEPOSITION  /* Keep cursor position */
#define BTSTORE_APPEND       BTREE_APPEND        /* Append hint */

/* Transaction states */
#define BTSTORE_TXN_NONE     SQLITE_TXN_NONE     /* 0 */
#define BTSTORE_TXN_READ     SQLITE_TXN_READ     /* 1 */
#define BTSTORE_TXN_WRITE    SQLITE_TXN_WRITE    /* 2 */

/* Meta indices */
#define BTSTORE_META_FREE_PAGE_COUNT   BTREE_FREE_PAGE_COUNT   /* 0 */
#define BTSTORE_META_SCHEMA_VERSION    BTREE_SCHEMA_VERSION    /* 1 */
#define BTSTORE_META_FILE_FORMAT       BTREE_FILE_FORMAT       /* 2 */
#define BTSTORE_META_CACHE_SIZE        BTREE_DEFAULT_CACHE_SIZE /* 3 */
#define BTSTORE_META_LARGEST_ROOT      BTREE_LARGEST_ROOT_PAGE /* 4 */
#define BTSTORE_META_TEXT_ENCODING     BTREE_TEXT_ENCODING     /* 5 */
#define BTSTORE_META_USER_VERSION      BTREE_USER_VERSION      /* 6 */
#define BTSTORE_META_INCR_VACUUM       BTREE_INCR_VACUUM       /* 7 */
#define BTSTORE_META_APPLICATION_ID    BTREE_APPLICATION_ID    /* 8 */

/*
** ==========================================================================
** INLINE WRAPPERS - Chamadas diretas às funções SQLite
** ==========================================================================
*/

/*
** --------------------------------------------------------------------------
** Lifecycle
** --------------------------------------------------------------------------
*/

/* Abrir B-tree (arquivo de database) */
static inline int btstore_open(
    BtVfs *pVfs,
    const char *zFilename,
    BtStore *db,
    BtHandle **ppBtree,
    int flags,
    int vfsFlags
){
    return sqlite3BtreeOpen(pVfs, zFilename, db, ppBtree, flags, vfsFlags);
}

/* Fechar B-tree */
static inline int btstore_close(BtHandle *p){
    return sqlite3BtreeClose(p);
}

/*
** --------------------------------------------------------------------------
** Configuração
** --------------------------------------------------------------------------
*/

static inline int btstore_set_cache_size(BtHandle *p, int nCache){
    return sqlite3BtreeSetCacheSize(p, nCache);
}

static inline int btstore_set_page_size(BtHandle *p, int nPagesize, int nReserve, int eFix){
    return sqlite3BtreeSetPageSize(p, nPagesize, nReserve, eFix);
}

static inline int btstore_get_page_size(BtHandle *p){
    return sqlite3BtreeGetPageSize(p);
}

static inline int btstore_set_auto_vacuum(BtHandle *p, int mode){
    return sqlite3BtreeSetAutoVacuum(p, mode);
}

static inline int btstore_get_auto_vacuum(BtHandle *p){
    return sqlite3BtreeGetAutoVacuum(p);
}

static inline BtPageNo btstore_last_page(BtHandle *p){
    return sqlite3BtreeLastPage(p);
}

static inline int btstore_set_pager_flags(BtHandle *p, unsigned flags){
    return sqlite3BtreeSetPagerFlags(p, flags);
}

/*
** --------------------------------------------------------------------------
** Transações
** --------------------------------------------------------------------------
*/

static inline int btstore_begin(BtHandle *p, int wrFlag, int *pSchemaVersion){
    return sqlite3BtreeBeginTrans(p, wrFlag, pSchemaVersion);
}

static inline int btstore_commit(BtHandle *p){
    return sqlite3BtreeCommit(p);
}

static inline int btstore_rollback(BtHandle *p, int tripCode, int writeOnly){
    return sqlite3BtreeRollback(p, tripCode, writeOnly);
}

static inline int btstore_txn_state(BtHandle *p){
    return sqlite3BtreeTxnState(p);
}

/* Savepoints */
static inline int btstore_savepoint(BtHandle *p, int op, int iSavepoint){
    return sqlite3BtreeSavepoint(p, op, iSavepoint);
}

/*
** --------------------------------------------------------------------------
** Gerenciamento de B-trees (tables)
** --------------------------------------------------------------------------
*/

/* Criar nova B-tree, retorna root page em *pPgnoRoot */
static inline int btstore_create_table(BtHandle *p, BtPageNo *pPgnoRoot, int flags){
    return sqlite3BtreeCreateTable(p, pPgnoRoot, flags);
}

/* Deletar B-tree */
static inline int btstore_drop_table(BtHandle *p, int iTable, int *pnChange){
    return sqlite3BtreeDropTable(p, iTable, pnChange);
}

/* Limpar todos registros de uma B-tree */
static inline int btstore_clear_table(BtHandle *p, int iTable, i64 *pnChange){
    return sqlite3BtreeClearTable(p, iTable, pnChange);
}

/*
** --------------------------------------------------------------------------
** Metadata
** --------------------------------------------------------------------------
*/

static inline void btstore_get_meta(BtHandle *p, int idx, u32 *pValue){
    sqlite3BtreeGetMeta(p, idx, pValue);
}

static inline int btstore_update_meta(BtHandle *p, int idx, u32 value){
    return sqlite3BtreeUpdateMeta(p, idx, value);
}

/*
** --------------------------------------------------------------------------
** Cursores
** --------------------------------------------------------------------------
*/

static inline int btstore_cursor_size(void){
    return sqlite3BtreeCursorSize();
}

static inline int btstore_cursor_open(
    BtHandle *p,
    BtPageNo iTable,
    int wrFlag,
    struct KeyInfo *pKeyInfo,    /* NULL para INTKEY tables */
    BtStoreCursor *pCursor
){
    return sqlite3BtreeCursor(p, iTable, wrFlag, pKeyInfo, pCursor);
}

static inline int btstore_cursor_close(BtStoreCursor *pCursor){
    return sqlite3BtreeCloseCursor(pCursor);
}

static inline void btstore_cursor_zero(BtStoreCursor *pCursor){
    sqlite3BtreeCursorZero(pCursor);
}

/*
** --------------------------------------------------------------------------
** Navegação do Cursor
** --------------------------------------------------------------------------
*/

static inline int btstore_first(BtStoreCursor *pCursor, int *pRes){
    return sqlite3BtreeFirst(pCursor, pRes);
}

static inline int btstore_last(BtStoreCursor *pCursor, int *pRes){
    return sqlite3BtreeLast(pCursor, pRes);
}

static inline int btstore_next(BtStoreCursor *pCursor, int flags){
    return sqlite3BtreeNext(pCursor, flags);
}

static inline int btstore_prev(BtStoreCursor *pCursor, int flags){
    return sqlite3BtreePrevious(pCursor, flags);
}

static inline int btstore_eof(BtStoreCursor *pCursor){
    return sqlite3BtreeEof(pCursor);
}

/*
** --------------------------------------------------------------------------
** Seek (Busca)
** --------------------------------------------------------------------------
*/

/* Seek para INTKEY tables (rowid) */
static inline int btstore_seek_rowid(
    BtStoreCursor *pCursor,
    i64 intKey,
    int bias,
    int *pRes
){
    return sqlite3BtreeTableMoveto(pCursor, intKey, bias, pRes);
}

/* Seek para INDEX tables (blob key) - requer UnpackedRecord */
static inline int btstore_seek_key(
    BtStoreCursor *pCursor,
    UnpackedRecord *pUnKey,
    int *pRes
){
    return sqlite3BtreeIndexMoveto(pCursor, pUnKey, pRes);
}

/*
** --------------------------------------------------------------------------
** CRUD Operations
** --------------------------------------------------------------------------
*/

/* INSERT */
static inline int btstore_insert(
    BtStoreCursor *pCursor,
    const BtPayload *pPayload,
    int flags,
    int seekResult
){
    return sqlite3BtreeInsert(pCursor, pPayload, flags, seekResult);
}

/* DELETE */
static inline int btstore_delete(BtStoreCursor *pCursor, u8 flags){
    return sqlite3BtreeDelete(pCursor, flags);
}

/* READ - obter chave inteira (para INTKEY tables) */
static inline i64 btstore_rowid(BtStoreCursor *pCursor){
    return sqlite3BtreeIntegerKey(pCursor);
}

/* READ - tamanho do payload */
static inline u32 btstore_payload_size(BtStoreCursor *pCursor){
    return sqlite3BtreePayloadSize(pCursor);
}

/* READ - obter payload */
static inline int btstore_payload(
    BtStoreCursor *pCursor,
    u32 offset,
    u32 amt,
    void *pBuf
){
    return sqlite3BtreePayload(pCursor, offset, amt, pBuf);
}

/* READ - obter ponteiro direto para payload (zero-copy quando possível) */
static inline const void *btstore_payload_fetch(
    BtStoreCursor *pCursor,
    u32 *pAmt
){
    return sqlite3BtreePayloadFetch(pCursor, pAmt);
}

/*
** --------------------------------------------------------------------------
** Status e Debug
** --------------------------------------------------------------------------
*/

static inline int btstore_cursor_valid(BtStoreCursor *pCursor){
    return sqlite3BtreeCursorIsValidNN(pCursor);
}

static inline int btstore_cursor_has_moved(BtStoreCursor *pCursor){
    return sqlite3BtreeCursorHasMoved(pCursor);
}

static inline int btstore_is_readonly(BtHandle *p){
    return sqlite3BtreeIsReadonly(p);
}

/*
** --------------------------------------------------------------------------
** Pager Access
** --------------------------------------------------------------------------
*/

static inline BtPager *btstore_pager(BtHandle *p){
    return sqlite3BtreePager(p);
}

static inline const char *btstore_filename(BtHandle *p){
    return sqlite3BtreeGetFilename(p);
}

static inline const char *btstore_journal_name(BtHandle *p){
    return sqlite3BtreeGetJournalname(p);
}

/*
** --------------------------------------------------------------------------
** WAL (Write-Ahead Log)
** --------------------------------------------------------------------------
*/

#ifndef SQLITE_OMIT_WAL
static inline int btstore_checkpoint(BtHandle *p, int mode, int *pnLog, int *pnCkpt){
    return sqlite3BtreeCheckpoint(p, mode, pnLog, pnCkpt);
}
#endif

/*
** --------------------------------------------------------------------------
** Vacuum e Manutenção
** --------------------------------------------------------------------------
*/

static inline int btstore_incr_vacuum(BtHandle *p){
    return sqlite3BtreeIncrVacuum(p);
}

/*
** --------------------------------------------------------------------------
** Locking (Shared Cache)
** --------------------------------------------------------------------------
*/

#ifndef SQLITE_OMIT_SHARED_CACHE
static inline void btstore_enter(BtHandle *p){
    sqlite3BtreeEnter(p);
}

static inline void btstore_leave(BtHandle *p){
    sqlite3BtreeLeave(p);
}
#else
#define btstore_enter(p)
#define btstore_leave(p)
#endif

#ifdef __cplusplus
}
#endif

#endif /* BTSTORE_H */
```

---

## Fase 3: Arquivos de Suporte Necessários

### 3.1 Copiar do SQLite (Fase 1 - AÇÃO IMEDIATA)

```bash
# Executar na raiz do repositório SQLite
cd /home/user/sqlite/src

# Headers principais
cp sqliteInt.h /home/user/btstore/src/
cp sqlite3.h /home/user/btstore/src/
cp sqliteLimit.h /home/user/btstore/src/

# Headers de compatibilidade
cp msvc.h /home/user/btstore/src/
cp vxworks.h /home/user/btstore/src/

# Se necessário para tipos
cp vdbeInt.h /home/user/btstore/src/
```

### 3.2 Criar btstore_config.h

```c
#ifndef BTSTORE_CONFIG_H
#define BTSTORE_CONFIG_H

/*
** Configurações de compilação para btstore
** Define SQLITE_OMIT_* para remover features não usadas
*/

/* ========== FEATURES REMOVIDAS (SQL) ========== */
#define SQLITE_OMIT_ALTERTABLE
#define SQLITE_OMIT_ANALYZE
#define SQLITE_OMIT_ATTACH
#define SQLITE_OMIT_AUTHORIZATION
#define SQLITE_OMIT_AUTOINCREMENT
#define SQLITE_OMIT_AUTOMATIC_INDEX
#define SQLITE_OMIT_BLOB_LITERAL
#define SQLITE_OMIT_CAST
#define SQLITE_OMIT_CHECK
#define SQLITE_OMIT_COMPLETE
#define SQLITE_OMIT_COMPOUND_SELECT
#define SQLITE_OMIT_CTE
#define SQLITE_OMIT_DATETIME_FUNCS
#define SQLITE_OMIT_DECLTYPE
#define SQLITE_OMIT_DEPRECATED
#define SQLITE_OMIT_EXPLAIN
#define SQLITE_OMIT_FLAG_PRAGMAS
#define SQLITE_OMIT_FLOATING_POINT
#define SQLITE_OMIT_FOREIGN_KEY
#define SQLITE_OMIT_GENERATED_COLUMNS
#define SQLITE_OMIT_GET_TABLE
#define SQLITE_OMIT_HEX_INTEGER
// #define SQLITE_OMIT_INCRBLOB       /* Manter - útil para BLOBs grandes */
// #define SQLITE_OMIT_INTEGRITY_CHECK /* Manter - útil para diagnóstico */
#define SQLITE_OMIT_JSON
#define SQLITE_OMIT_LIKE_OPTIMIZATION
#define SQLITE_OMIT_LOAD_EXTENSION
#define SQLITE_OMIT_LOCALTIME
// #define SQLITE_OMIT_LOOKASIDE      /* Manter - otimização de memória */
#define SQLITE_OMIT_OR_OPTIMIZATION
#define SQLITE_OMIT_PAGER_PRAGMAS
#define SQLITE_OMIT_PRAGMA
#define SQLITE_OMIT_PROGRESS_CALLBACK
#define SQLITE_OMIT_REINDEX
#define SQLITE_OMIT_SCHEMA_PRAGMAS
#define SQLITE_OMIT_SCHEMA_VERSION_PRAGMAS
// #define SQLITE_OMIT_SHARED_CACHE   /* Decidir: manter ou remover? */
#define SQLITE_OMIT_SUBQUERY
#define SQLITE_OMIT_TCL_VARIABLE
#define SQLITE_OMIT_TEMPDB
#define SQLITE_OMIT_TRACE
#define SQLITE_OMIT_TRIGGER
#define SQLITE_OMIT_TRUNCATE_OPTIMIZATION
#define SQLITE_OMIT_UTF16
// #define SQLITE_OMIT_VACUUM         /* Manter - útil para compactação */
#define SQLITE_OMIT_VIEW
#define SQLITE_OMIT_VIRTUALTABLE
// #define SQLITE_OMIT_WAL            /* Manter - importante para performance */
#define SQLITE_OMIT_XFER_OPT

/* ========== FEATURES MANTIDAS ========== */
/* NÃO definir estes: */
// SQLITE_OMIT_AUTOVACUUM      - Manter
// SQLITE_OMIT_BTREECOUNT      - Manter
// SQLITE_OMIT_MEMORYDB        - Manter
// SQLITE_OMIT_WAL             - Manter

/* ========== CONFIGURAÇÕES ========== */
#ifndef SQLITE_DEFAULT_PAGE_SIZE
#define SQLITE_DEFAULT_PAGE_SIZE 4096
#endif

#ifndef SQLITE_DEFAULT_CACHE_SIZE
#define SQLITE_DEFAULT_CACHE_SIZE -2000  /* 2MB */
#endif

/* Thread safety: 0=off, 1=serialized, 2=multi-thread */
#ifndef SQLITE_THREADSAFE
#define SQLITE_THREADSAFE 1
#endif

#endif /* BTSTORE_CONFIG_H */
```

---

## Fase 4: Análise de Dependências - O Que Comentar

### 4.1 Em sqliteInt.h - Campos NÃO usados pelo storage engine

```c
// Na struct sqlite3, estes campos serão comentados:

struct sqlite3 {
  sqlite3_vfs *pVfs;              /* BTSTORE:USADO */
  // struct Vdbe *pVdbe;          /* BTSTORE:NAO_USADO - VM list */
  // CollSeq *pDfltColl;          /* BTSTORE:NAO_USADO - Collation */
  sqlite3_mutex *mutex;           /* BTSTORE:USADO */
  Db *aDb;                        /* BTSTORE:USADO */
  int nDb;                        /* BTSTORE:USADO */
  u32 mDbFlags;                   /* BTSTORE:USADO */
  u64 flags;                      /* BTSTORE:USADO (parcial) */
  // i64 lastRowid;               /* BTSTORE:NAO_USADO - SQL feature */
  // ... continua ...
};
```

### 4.2 Identificação de Dependências (a fazer na Fase 1)

Criar arquivo `src/DEPENDENCIES.md` documentando:

1. **Funções chamadas** por cada arquivo .c
2. **Structs usadas** por cada arquivo .c
3. **Campos acessados** de cada struct
4. **Macros necessárias**

---

## Fase 5: Plano de Execução

### Etapa 1: Completar Cópia de Arquivos

```bash
# Headers faltantes
cp /home/user/sqlite/src/sqliteInt.h /home/user/btstore/src/
cp /home/user/sqlite/src/sqlite3.h /home/user/btstore/src/
cp /home/user/sqlite/src/sqliteLimit.h /home/user/btstore/src/
cp /home/user/sqlite/src/msvc.h /home/user/btstore/src/
cp /home/user/sqlite/src/vxworks.h /home/user/btstore/src/
cp /home/user/sqlite/src/vdbeInt.h /home/user/btstore/src/
```

### Etapa 2: Tentar Primeira Compilação

```bash
cd /home/user/btstore
gcc -c src/btree.c -I src/ -DSQLITE_OMIT_VIRTUALTABLE -DSQLITE_OMIT_TRIGGER ...
```

Capturar erros - eles mostrarão exatamente o que está faltando.

### Etapa 3: Criar Stubs Mínimos

Para cada função/símbolo faltante, decidir:
- É necessário? → Adicionar arquivo fonte
- Não é necessário? → Criar stub vazio ou comentar chamada

### Etapa 4: Iteração até Compilar

Repetir etapas 2-3 até compilar com sucesso.

### Etapa 5: Teste Básico

Criar programa mínimo que:
1. Abre um arquivo de database
2. Cria uma B-tree
3. Insere um registro
4. Lê o registro
5. Fecha o database

---

## Fase 6: Tracking de Mudanças

### 6.1 Formato de Comentário Padrão

```c
// BTSTORE:NAO_USADO - [razão breve]
// BTSTORE:USADO - [por qual módulo]
// BTSTORE:STUB - [função vazia]
// BTSTORE:MODIFICADO - [descrição da mudança]
```

### 6.2 Manter Diff Atualizado

```bash
# Após cada sessão de trabalho, gerar diff
cd /home/user/btstore/src
diff -u /home/user/sqlite/src/sqliteInt.h sqliteInt.h > ../diffs/sqliteInt.h.diff
```

---

## Fase 7: Estrutura Final Esperada

```
btstore/
├── include/
│   └── btstore.h               # API pública (typedefs + inline wrappers)
├── src/
│   ├── btstore_config.h        # SQLITE_OMIT_* defines
│   ├── btstore_glue.c          # Código cola mínimo (se necessário)
│   │
│   │── [Arquivos SQLite - apenas comentados]
│   ├── sqliteInt.h             # Comentários BTSTORE:NAO_USADO
│   ├── sqlite3.h
│   ├── sqliteLimit.h
│   ├── btree.c
│   ├── btree.h
│   ├── btreeInt.h
│   ├── pager.c
│   ├── pager.h
│   ├── wal.c
│   ├── wal.h
│   ├── pcache.c
│   ├── pcache1.c
│   ├── pcache.h
│   ├── os.c
│   ├── os.h
│   ├── os_unix.c
│   ├── mutex.c
│   ├── mutex.h
│   ├── ... etc
│   │
├── diffs/
│   ├── sqliteInt.h.diff        # Mudanças aplicadas
│   └── CHANGELOG.md            # Log de mudanças
├── test/
├── examples/
├── CMakeLists.txt
├── Makefile
└── plan.md
```

---

## Apêndice: Comandos Úteis

```bash
# Contar símbolos undefined após compilação
nm -u btree.o | sort | uniq

# Encontrar onde um símbolo é definido no SQLite
grep -r "sqlite3VdbeExec" /home/user/sqlite/src/*.c

# Listar todas funções exportadas de btree.c
grep "^[a-zA-Z].*sqlite3Btree" /home/user/sqlite/src/btree.c

# Gerar arquivo de dependências
gcc -MM src/btree.c -I src/ > deps.mk
```

---

## Status da Implementação (Atualizado)

### ✅ Fase 1: Extração - CONCLUÍDA

**Data:** 2025-12-25

**Resultados:**

| Item | Status | Notas |
|------|--------|-------|
| Cópia de arquivos do SQLite | ✅ | 26 arquivos .c copiados |
| Headers necessários | ✅ | sqliteInt.h, sqlite3.h, btree.h, etc |
| Stubs criados | ✅ | btstore_stubs.c com funções SQL não usadas |
| Compilação | ✅ | Sem erros |
| Linkagem | ✅ | libbtstore.a (472KB) |
| Teste básico | ✅ | Inserção e leitura funcionando |

**Arquivos compilados com sucesso:**

```
btree.c, btmutex.c, pager.c, wal.c, pcache.c, pcache1.c,
os.c, os_unix.c, mutex.c, mutex_unix.c, bitvec.c, hash.c,
util.c, printf.c, utf.c, random.c, malloc.c, mem1.c, memdb.c,
memjournal.c, fault.c, global.c, rowset.c, status.c, backup.c,
btstore_stubs.c
```

**Teste executado com sucesso:**

```
=== BTSTORE Basic Test ===

1. Initializing...
2. Setting up database structure...
3. Opening database file: test.db
   SUCCESS: Database opened
4. Configuring page size...
   Page size: 4096
5. Beginning write transaction...
   SUCCESS: Transaction started
6. Creating B-tree table...
   SUCCESS: B-tree created with root page 2
7. Creating cursor...
   SUCCESS: Cursor created
8. Inserting records...
   Inserted rowid=10, data='Record #1 - Hello World!'
   Inserted rowid=20, data='Record #2 - Hello World!'
   ...
9. Committing transaction...
   SUCCESS: Transaction committed
10. Beginning read transaction...
11. Reading all records...
   [1] rowid=10, size=25, data='Record #1 - Hello World!'
   ...
   Total records: 5
12. Cleaning up...
13. Closing database...

=== Test completed successfully! ===
```

### Próximos Passos (Fase 2)

- [ ] Criar header público btstore.h com typedefs e inline wrappers
- [ ] Criar Makefile/CMakeLists.txt para build automatizado
- [ ] Adicionar mais testes (BLOBKEY, delete, update, etc)
- [ ] Documentar API pública
- [ ] Testar WAL mode
- [ ] Testar backup

---

*Versão: 2.1 - Implementação inicial funcionando*
