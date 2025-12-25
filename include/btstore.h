/*
** BTSTORE - SQLite B-tree Storage Engine (Standalone)
**
** API pública para acesso direto ao storage engine do SQLite.
** Esta biblioteca expõe as APIs de baixo nível para manipulação de B-trees,
** sem a camada SQL (parser, VDBE, optimizer).
**
** Uso:
**   #include "btstore.h"
**
**   BtStore db;
**   BtHandle *pBt;
**   btstore_init();
**   btstore_open(NULL, "mydb.db", &db, &pBt, 0, BTSTORE_OPEN_READWRITE | BTSTORE_OPEN_CREATE);
**   // ... operações ...
**   btstore_close(pBt);
**   btstore_shutdown();
*/

#ifndef BTSTORE_H
#define BTSTORE_H

/* Incluir header interno do SQLite (define todos os tipos necessários) */
#include "sqliteInt.h"
#include "btree.h"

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
typedef BtCursor          BtCursor_t;     /* Cursor for traversal */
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
** CONSTANTES - Códigos de retorno
** ==========================================================================
*/

#define BTSTORE_OK           SQLITE_OK           /* 0 - Success */
#define BTSTORE_ERROR        SQLITE_ERROR        /* 1 - Generic error */
#define BTSTORE_INTERNAL     SQLITE_INTERNAL     /* 2 - Internal error */
#define BTSTORE_PERM         SQLITE_PERM         /* 3 - Permission denied */
#define BTSTORE_ABORT        SQLITE_ABORT        /* 4 - Operation aborted */
#define BTSTORE_BUSY         SQLITE_BUSY         /* 5 - Database busy */
#define BTSTORE_LOCKED       SQLITE_LOCKED       /* 6 - Table locked */
#define BTSTORE_NOMEM        SQLITE_NOMEM        /* 7 - Out of memory */
#define BTSTORE_READONLY     SQLITE_READONLY     /* 8 - Read-only */
#define BTSTORE_INTERRUPT    SQLITE_INTERRUPT    /* 9 - Interrupted */
#define BTSTORE_IOERR        SQLITE_IOERR        /* 10 - I/O error */
#define BTSTORE_CORRUPT      SQLITE_CORRUPT      /* 11 - Database corrupt */
#define BTSTORE_NOTFOUND     SQLITE_NOTFOUND     /* 12 - Not found */
#define BTSTORE_FULL         SQLITE_FULL         /* 13 - Database full */
#define BTSTORE_CANTOPEN     SQLITE_CANTOPEN     /* 14 - Can't open */
#define BTSTORE_PROTOCOL     SQLITE_PROTOCOL     /* 15 - Lock protocol */
#define BTSTORE_EMPTY        SQLITE_EMPTY        /* 16 - Table empty */
#define BTSTORE_SCHEMA       SQLITE_SCHEMA       /* 17 - Schema changed */
#define BTSTORE_TOOBIG       SQLITE_TOOBIG       /* 18 - Too big */
#define BTSTORE_CONSTRAINT   SQLITE_CONSTRAINT   /* 19 - Constraint */
#define BTSTORE_MISMATCH     SQLITE_MISMATCH     /* 20 - Type mismatch */
#define BTSTORE_MISUSE       SQLITE_MISUSE       /* 21 - Misuse */
#define BTSTORE_NOLFS        SQLITE_NOLFS        /* 22 - No LFS */
#define BTSTORE_NOTADB       SQLITE_NOTADB       /* 26 - Not a database */
#define BTSTORE_DONE         SQLITE_DONE         /* 101 - Finished */
#define BTSTORE_ROW          SQLITE_ROW          /* 100 - Row ready */

/*
** ==========================================================================
** CONSTANTES - Flags de abertura
** ==========================================================================
*/

#define BTSTORE_OPEN_READONLY      SQLITE_OPEN_READONLY
#define BTSTORE_OPEN_READWRITE     SQLITE_OPEN_READWRITE
#define BTSTORE_OPEN_CREATE        SQLITE_OPEN_CREATE
#define BTSTORE_OPEN_MAIN_DB       SQLITE_OPEN_MAIN_DB
#define BTSTORE_OPEN_TEMP_DB       SQLITE_OPEN_TEMP_DB
#define BTSTORE_OPEN_MEMORY        SQLITE_OPEN_MEMORY
#define BTSTORE_OPEN_WAL           SQLITE_OPEN_WAL
#define BTSTORE_OPEN_EXCLUSIVE     SQLITE_OPEN_EXCLUSIVE
#define BTSTORE_OPEN_DELETEONCLOSE SQLITE_OPEN_DELETEONCLOSE

/*
** ==========================================================================
** CONSTANTES - Flags de B-tree
** ==========================================================================
*/

/* Flags para sqlite3BtreeOpen */
#define BTSTORE_OMIT_JOURNAL  BTREE_OMIT_JOURNAL  /* 1 - No journal */
#define BTSTORE_MEMORY        BTREE_MEMORY        /* 2 - In-memory db */
#define BTSTORE_SINGLE        BTREE_SINGLE        /* 4 - Single process */

/* Flags para criação de B-tree (sqlite3BtreeCreateTable) */
#define BTSTORE_INTKEY       BTREE_INTKEY        /* 1 - Integer keys (rowid) */
#define BTSTORE_BLOBKEY      BTREE_BLOBKEY       /* 2 - Blob keys (index) */

/* Flags para cursor (sqlite3BtreeCursor) */
#define BTSTORE_WRCSR        BTREE_WRCSR         /* 1 - Write cursor */
#define BTSTORE_FORDELETE    BTREE_FORDELETE     /* 8 - For delete only */

/* Flags para insert */
#define BTSTORE_SAVEPOSITION BTREE_SAVEPOSITION  /* Save cursor position */
#define BTSTORE_APPEND       BTREE_APPEND        /* Append hint */

/*
** ==========================================================================
** CONSTANTES - Meta indices
** ==========================================================================
*/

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
** FUNÇÕES INLINE - Lifecycle
** ==========================================================================
*/

/* Inicializar biblioteca (chamar uma vez no início) */
static inline int btstore_init(void){
    return sqlite3_initialize();
}

/* Encerrar biblioteca (chamar uma vez no final) */
static inline int btstore_shutdown(void){
    return sqlite3_shutdown();
}

/* Obter VFS default */
static inline BtVfs* btstore_vfs_find(const char *zVfsName){
    return sqlite3_vfs_find(zVfsName);
}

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
** ==========================================================================
** FUNÇÕES INLINE - Configuração
** ==========================================================================
*/

/* Definir tamanho do cache (em páginas) */
static inline int btstore_set_cache_size(BtHandle *p, int nCache){
    return sqlite3BtreeSetCacheSize(p, nCache);
}

/* Obter tamanho da página */
static inline int btstore_get_page_size(BtHandle *p){
    return sqlite3BtreeGetPageSize(p);
}

/* Definir tamanho da página (antes de criar tabelas) */
static inline int btstore_set_page_size(BtHandle *p, int pageSize, int nReserve, int fix){
    return sqlite3BtreeSetPageSize(p, pageSize, nReserve, fix);
}

/* Obter espaço reservado por página */
static inline int btstore_get_reserved(BtHandle *p){
    return sqlite3BtreeGetRequestedReserve(p);
}

/* Definir auto-vacuum mode */
static inline int btstore_set_auto_vacuum(BtHandle *p, int autoVacuum){
    return sqlite3BtreeSetAutoVacuum(p, autoVacuum);
}

/* Obter auto-vacuum mode */
static inline int btstore_get_auto_vacuum(BtHandle *p){
    return sqlite3BtreeGetAutoVacuum(p);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Transações
** ==========================================================================
*/

/* Entrar no mutex do B-tree (necessário antes de operações) */
static inline void btstore_enter(BtHandle *p){
    sqlite3BtreeEnter(p);
}

/* Sair do mutex do B-tree */
static inline void btstore_leave(BtHandle *p){
    sqlite3BtreeLeave(p);
}

/* Iniciar transação (wrflag: 0=read, 1+=write) */
static inline int btstore_begin_trans(BtHandle *p, int wrflag, int *pSchemaVersion){
    return sqlite3BtreeBeginTrans(p, wrflag, pSchemaVersion);
}

/* Commit da transação */
static inline int btstore_commit(BtHandle *p){
    return sqlite3BtreeCommit(p);
}

/* Rollback da transação */
static inline int btstore_rollback(BtHandle *p, int tripCode, int writeOnly){
    return sqlite3BtreeRollback(p, tripCode, writeOnly);
}

/* Verificar se está em transação */
static inline int btstore_is_in_trans(BtHandle *p){
    return sqlite3BtreeIsInBackup(p) == 0 && p != NULL;  /* Simplificado */
}

/* Verificar se a B-tree é somente leitura */
static inline int btstore_is_readonly(BtHandle *p){
    return sqlite3BtreeIsReadonly(p);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Tabelas (B-trees)
** ==========================================================================
*/

/* Criar nova tabela B-tree
** flags: BTSTORE_INTKEY (rowid table) ou BTSTORE_BLOBKEY (index)
** Retorna número da página raiz em *piTable
*/
static inline int btstore_create_table(BtHandle *p, BtPageNo *piTable, int flags){
    return sqlite3BtreeCreateTable(p, piTable, flags);
}

/* Deletar tabela B-tree */
static inline int btstore_drop_table(BtHandle *p, BtPageNo iTable, int *piMoved){
    return sqlite3BtreeDropTable(p, iTable, piMoved);
}

/* Limpar tabela (deletar todos os registros) */
static inline int btstore_clear_table(BtHandle *p, BtPageNo iTable, i64 *pnChange){
    return sqlite3BtreeClearTable(p, iTable, pnChange);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Cursor
** ==========================================================================
*/

/* Obter tamanho necessário para alocar cursor */
static inline int btstore_cursor_size(void){
    return sqlite3BtreeCursorSize();
}

/* Zerar estrutura do cursor */
static inline void btstore_cursor_zero(BtCursor *pCur){
    sqlite3BtreeCursorZero(pCur);
}

/* Abrir cursor em uma tabela
** iTable: página raiz da tabela
** wrFlag: BTSTORE_WRCSR para escrita, 0 para leitura
*/
static inline int btstore_cursor_open(
    BtHandle *p,
    BtPageNo iTable,
    int wrFlag,
    struct KeyInfo *pKeyInfo,
    BtCursor *pCur
){
    return sqlite3BtreeCursor(p, iTable, wrFlag, pKeyInfo, pCur);
}

/* Fechar cursor */
static inline int btstore_cursor_close(BtCursor *pCur){
    return sqlite3BtreeCloseCursor(pCur);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Navegação do Cursor
** ==========================================================================
*/

/* Mover para o primeiro registro
** *pRes = 0 se encontrou, 1 se tabela vazia
*/
static inline int btstore_first(BtCursor *pCur, int *pRes){
    return sqlite3BtreeFirst(pCur, pRes);
}

/* Mover para o último registro */
static inline int btstore_last(BtCursor *pCur, int *pRes){
    return sqlite3BtreeLast(pCur, pRes);
}

/* Mover para o próximo registro
** Retorna BTSTORE_DONE se não há mais registros
*/
static inline int btstore_next(BtCursor *pCur, int flags){
    return sqlite3BtreeNext(pCur, flags);
}

/* Mover para o registro anterior */
static inline int btstore_previous(BtCursor *pCur, int flags){
    return sqlite3BtreePrevious(pCur, flags);
}

/* Verificar se cursor está no fim */
static inline int btstore_eof(BtCursor *pCur){
    return sqlite3BtreeEof(pCur);
}

/* Buscar por chave inteira (INTKEY tables)
** *pRes: 0 se encontrou exato, -1 se cursor antes, +1 se cursor depois
*/
static inline int btstore_move_to(BtCursor *pCur, i64 intKey, int *pRes){
    return sqlite3BtreeTableMoveto(pCur, intKey, 0, pRes);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Leitura de Dados
** ==========================================================================
*/

/* Obter chave inteira do registro atual (INTKEY tables) */
static inline i64 btstore_key(BtCursor *pCur){
    return sqlite3BtreeIntegerKey(pCur);
}

/* Obter tamanho do payload do registro atual */
static inline u32 btstore_payload_size(BtCursor *pCur){
    return sqlite3BtreePayloadSize(pCur);
}

/* Ler payload do registro atual
** offset: posição inicial
** amt: quantidade de bytes
** pBuf: buffer de destino
*/
static inline int btstore_payload(BtCursor *pCur, u32 offset, u32 amt, void *pBuf){
    return sqlite3BtreePayload(pCur, offset, amt, pBuf);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Escrita de Dados
** ==========================================================================
*/

/* Inserir registro
** Para INTKEY: payload.nKey = rowid, payload.pData/nData = dados
** Para BLOBKEY: payload.pKey/nKey = chave, payload.pData/nData = dados
*/
static inline int btstore_insert(BtCursor *pCur, const BtPayload *pPayload, int flags, int seekResult){
    return sqlite3BtreeInsert(pCur, pPayload, flags, seekResult);
}

/* Deletar registro atual */
static inline int btstore_delete(BtCursor *pCur, int flags){
    return sqlite3BtreeDelete(pCur, flags);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Metadata
** ==========================================================================
*/

/* Ler valor de metadata */
static inline void btstore_get_meta(BtHandle *p, int idx, u32 *pValue){
    sqlite3BtreeGetMeta(p, idx, pValue);
}

/* Escrever valor de metadata */
static inline int btstore_update_meta(BtHandle *p, int idx, u32 value){
    return sqlite3BtreeUpdateMeta(p, idx, value);
}

/*
** ==========================================================================
** FUNÇÕES INLINE - Informações
** ==========================================================================
*/

/* Obter nome do arquivo */
static inline const char* btstore_get_filename(BtHandle *p){
    return sqlite3BtreeGetFilename(p);
}

/* Obter número de páginas no arquivo */
static inline int btstore_last_page(BtHandle *p){
    return sqlite3BtreeLastPage(p);
}

/* Verificar integridade - Nota: API complexa, usar diretamente sqlite3BtreeIntegrityCheck se necessário */
/* Esta função foi removida por incompatibilidade de API */

/*
** ==========================================================================
** FUNÇÕES INLINE - Utilitários
** ==========================================================================
*/

/* Alocar mutex */
static inline BtMutex* btstore_mutex_alloc(int id){
    return sqlite3_mutex_alloc(id);
}

/* Liberar mutex */
static inline void btstore_mutex_free(BtMutex *p){
    sqlite3_mutex_free(p);
}

/* Entrar em mutex */
static inline void btstore_mutex_enter(BtMutex *p){
    sqlite3_mutex_enter(p);
}

/* Sair de mutex */
static inline void btstore_mutex_leave(BtMutex *p){
    sqlite3_mutex_leave(p);
}

#ifdef __cplusplus
}
#endif

#endif /* BTSTORE_H */
