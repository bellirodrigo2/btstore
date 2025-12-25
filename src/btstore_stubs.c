/*
** BTSTORE: Stubs para funções SQL não usadas pelo storage engine
**
** Este arquivo contém implementações mínimas/stub de funções que são
** referenciadas pelo código SQLite mas não são usadas pelo storage engine
** puro (btree/pager/wal).
**
** Estas funções existem para permitir a compilação e linkagem. Algumas
** retornam erro se chamadas, outras são no-ops.
**
** IMPORTANTE: Se você precisar de funcionalidade de backup ou outras
** features que dependem destas funções, será necessário implementá-las
** ou copiar os arquivos originais do SQLite.
*/

#include "sqliteInt.h"
#include "btreeInt.h"

/*
** ==========================================================================
** Funções de Inicialização
** ==========================================================================
*/

/*
** sqlite3_initialize() - Inicialização do SQLite
**
** No btstore, a inicialização é simplificada. Esta função configura
** os mutexes e o subsistema de memória.
*/
int sqlite3_initialize(void){
  int rc = SQLITE_OK;

  /* Inicializar mutex subsystem */
  if( sqlite3Config.isInit==0 ){
    sqlite3Config.isInit = 1;

    /* Inicializar mutex */
    if( sqlite3Config.bCoreMutex ){
      rc = sqlite3MutexInit();
      if( rc ) return rc;
    }

    /* Inicializar malloc */
    if( !sqlite3Config.pInitMutex ){
      rc = sqlite3MallocInit();
      if( rc ) return rc;
    }

    /* Inicializar pcache */
    rc = sqlite3PcacheInitialize();
    if( rc ) return rc;

    /* Inicializar os */
    sqlite3OsInit();
  }

  return rc;
}

/*
** sqlite3_shutdown() - Encerrar SQLite
*/
int sqlite3_shutdown(void){
  if( sqlite3Config.isInit ){
    sqlite3Config.isInit = 0;
    sqlite3PcacheShutdown();
    sqlite3MutexEnd();
  }
  return SQLITE_OK;
}

/*
** sqlite3_config() - Configurar SQLite antes de inicializar
** Implementa configs essenciais para o storage engine
*/
#include <stdarg.h>

int sqlite3_config(int op, ...){
  va_list ap;
  int rc = SQLITE_OK;

  va_start(ap, op);

  switch( op ){
    case SQLITE_CONFIG_MALLOC: {
      /* Define métodos de alocação de memória */
      sqlite3_mem_methods *pMethods = va_arg(ap, sqlite3_mem_methods*);
      if( pMethods ){
        sqlite3GlobalConfig.m = *pMethods;
      }
      break;
    }
    case SQLITE_CONFIG_GETMALLOC: {
      /* Retorna métodos de alocação atuais */
      sqlite3_mem_methods *pMethods = va_arg(ap, sqlite3_mem_methods*);
      if( pMethods ){
        *pMethods = sqlite3GlobalConfig.m;
      }
      break;
    }
    case SQLITE_CONFIG_MUTEX: {
      /* Define métodos de mutex */
      sqlite3_mutex_methods *pMethods = va_arg(ap, sqlite3_mutex_methods*);
      if( pMethods ){
        sqlite3GlobalConfig.mutex = *pMethods;
      }
      break;
    }
    case SQLITE_CONFIG_GETMUTEX: {
      /* Retorna métodos de mutex atuais */
      sqlite3_mutex_methods *pMethods = va_arg(ap, sqlite3_mutex_methods*);
      if( pMethods ){
        *pMethods = sqlite3GlobalConfig.mutex;
      }
      break;
    }
    case SQLITE_CONFIG_SINGLETHREAD:
      sqlite3GlobalConfig.bCoreMutex = 0;
      sqlite3GlobalConfig.bFullMutex = 0;
      break;
    case SQLITE_CONFIG_MULTITHREAD:
      sqlite3GlobalConfig.bCoreMutex = 1;
      sqlite3GlobalConfig.bFullMutex = 0;
      break;
    case SQLITE_CONFIG_SERIALIZED:
      sqlite3GlobalConfig.bCoreMutex = 1;
      sqlite3GlobalConfig.bFullMutex = 1;
      break;
    case SQLITE_CONFIG_MEMSTATUS:
      sqlite3GlobalConfig.bMemstat = va_arg(ap, int);
      break;
    case SQLITE_CONFIG_LOOKASIDE: {
      int sz = va_arg(ap, int);
      int cnt = va_arg(ap, int);
      sqlite3GlobalConfig.szLookaside = sz;
      sqlite3GlobalConfig.nLookaside = cnt;
      break;
    }
    case SQLITE_CONFIG_PAGECACHE: {
      sqlite3GlobalConfig.pPage = va_arg(ap, void*);
      sqlite3GlobalConfig.szPage = va_arg(ap, int);
      sqlite3GlobalConfig.nPage = va_arg(ap, int);
      break;
    }
    case SQLITE_CONFIG_PCACHE2: {
      /* Define métodos de page cache v2 */
      sqlite3_pcache_methods2 *pMethods = va_arg(ap, sqlite3_pcache_methods2*);
      if( pMethods ){
        sqlite3GlobalConfig.pcache2 = *pMethods;
      }
      break;
    }
    case SQLITE_CONFIG_GETPCACHE2: {
      /* Retorna métodos de page cache v2 atuais */
      sqlite3_pcache_methods2 *pMethods = va_arg(ap, sqlite3_pcache_methods2*);
      if( pMethods ){
        *pMethods = sqlite3GlobalConfig.pcache2;
      }
      break;
    }
    default:
      /* Aceitar mas ignorar outras configurações */
      break;
  }

  va_end(ap);
  return rc;
}

/*
** ==========================================================================
** Funções de URI
** ==========================================================================
*/

int sqlite3_uri_boolean(const char *zFilename, const char *zParam, int bDflt){
  (void)zFilename;
  (void)zParam;
  return bDflt;
}

const char *sqlite3_uri_parameter(const char *zFilename, const char *zParam){
  (void)zFilename;
  (void)zParam;
  return 0;
}

sqlite3_int64 sqlite3_uri_int64(const char *zFilename, const char *zParam, sqlite3_int64 bDflt){
  (void)zFilename;
  (void)zParam;
  return bDflt;
}

/*
** ==========================================================================
** Funções de Erro
** ==========================================================================
*/

int sqlite3CorruptError(int lineno){
  (void)lineno;
  return SQLITE_CORRUPT;
}

int sqlite3CantopenError(int lineno){
  (void)lineno;
  return SQLITE_CANTOPEN;
}

int sqlite3MisuseError(int lineno){
  (void)lineno;
  return SQLITE_MISUSE;
}

int sqlite3NomemError(int lineno){
  (void)lineno;
  return SQLITE_NOMEM;
}

int sqlite3IoerrnomemError(int lineno){
  (void)lineno;
  return SQLITE_IOERR_NOMEM;
}

/*
** ==========================================================================
** Funções de Busy Handler
** ==========================================================================
*/

int sqlite3InvokeBusyHandler(BusyHandler *p){
  if( p==0 || p->xBusyHandler==0 ) return 0;
  return p->xBusyHandler(p->pBusyArg, p->nBusy++);
}

/*
** ==========================================================================
** Funções Auxiliares de Database
** ==========================================================================
*/

int sqlite3TempInMemory(const sqlite3 *db){
  (void)db;
#ifdef SQLITE_TEMP_STORE
  return SQLITE_TEMP_STORE>=2;
#else
  return 0;
#endif
}

int sqlite3WritableSchema(sqlite3 *db){
  (void)db;
  return 0;
}

/*
** ==========================================================================
** Funções de Schema (stubs - não usadas pelo storage engine puro)
** ==========================================================================
*/

void sqlite3ResetAllSchemasOfConnection(sqlite3 *db){
  (void)db;
  /* No-op: schema não é gerenciado pelo storage engine puro */
}

int sqlite3FindDbName(sqlite3 *db, const char *zName){
  (void)db;
  (void)zName;
  /* Retorna 0 para "main" database */
  return 0;
}

/*
** ==========================================================================
** Funções de Parse (stubs - não usadas)
** ==========================================================================
*/

void sqlite3ParseObjectInit(Parse *p, sqlite3 *db){
  (void)p;
  (void)db;
}

void sqlite3ParseObjectReset(Parse *p){
  (void)p;
}

/*
** ==========================================================================
** Funções de Temp Database (stubs)
** ==========================================================================
*/

int sqlite3OpenTempDatabase(Parse *pParse){
  (void)pParse;
  return SQLITE_OK;
}

/*
** ==========================================================================
** Funções de Mutex/Zombie
** ==========================================================================
*/

void sqlite3LeaveMutexAndCloseZombie(sqlite3 *db){
  if( db ){
    sqlite3_mutex_leave(db->mutex);
    /* Não fechar realmente - apenas liberar mutex */
  }
}

/*
** ==========================================================================
** Funções VDBE - Stubs mínimos para compilação
**
** BLOBKEY não é suportado. Use INTKEY para todas as tabelas.
** Estas funções existem apenas para permitir linkagem.
** ==========================================================================
*/

UnpackedRecord *sqlite3VdbeAllocUnpackedRecord(
  KeyInfo *pKeyInfo
){
  (void)pKeyInfo;
  return 0;  /* BLOBKEY não suportado */
}

void sqlite3VdbeRecordUnpack(
  int nKey,
  const void *pKey,
  UnpackedRecord *p
){
  (void)nKey;
  (void)pKey;
  (void)p;
  /* BLOBKEY não suportado */
}

int sqlite3VdbeRecordCompare(
  int nKey1, const void *pKey1,
  UnpackedRecord *pPKey2
){
  (void)nKey1;
  (void)pKey1;
  (void)pPKey2;
  return 0;  /* BLOBKEY não suportado */
}

RecordCompare sqlite3VdbeFindCompare(UnpackedRecord *p){
  (void)p;
  return 0;  /* BLOBKEY não suportado */
}

/*
** sqlite3KeyInfoUnref - Stub para KeyInfo
*/
void sqlite3KeyInfoUnref(KeyInfo *pKeyInfo){
  (void)pKeyInfo;
  /* No-op */
}

/*
** sqlite3KeyInfoRef - Stub para KeyInfo
*/
KeyInfo *sqlite3KeyInfoRef(KeyInfo *pKeyInfo){
  return pKeyInfo;
}

void sqlite3VdbeMemRelease(Mem *p){
  (void)p;
}

int sqlite3VdbeMemMakeWriteable(Mem *p){
  (void)p;
  return SQLITE_OK;
}

int sqlite3VdbeMemSetStr(
  Mem *pMem,
  const char *z,
  i64 n,
  u8 enc,
  void (*xDel)(void*)
){
  (void)pMem;
  (void)z;
  (void)n;
  (void)enc;
  (void)xDel;
  return SQLITE_OK;
}

int sqlite3VdbeChangeEncoding(Mem *pMem, int desiredEnc){
  (void)pMem;
  (void)desiredEnc;
  return SQLITE_OK;
}

/*
** ==========================================================================
** Funções de Value (usadas por backup.c principalmente)
** ==========================================================================
*/

sqlite3_value *sqlite3ValueNew(sqlite3 *db){
  (void)db;
  return 0;  /* Falha na alocação */
}

void sqlite3ValueSetNull(sqlite3_value *p){
  (void)p;
}

void sqlite3ValueSetStr(
  sqlite3_value *v,
  int n,
  const void *z,
  u8 enc,
  void (*xDel)(void*)
){
  (void)v;
  (void)n;
  (void)z;
  (void)enc;
  (void)xDel;
}

const unsigned char *sqlite3_value_text(sqlite3_value *pVal){
  (void)pVal;
  return 0;
}

sqlite3_int64 sqlite3_value_int64(sqlite3_value *pVal){
  (void)pVal;
  return 0;
}

double sqlite3_value_double(sqlite3_value *pVal){
  (void)pVal;
  return 0.0;
}

/*
** ==========================================================================
** Funções SQL de Alto Nível (stubs - backup.c e dbpage.c)
** ==========================================================================
*/

int sqlite3_exec(
  sqlite3 *db,
  const char *zSql,
  int (*xCallback)(void*,int,char**,char**),
  void *pArg,
  char **pzErrMsg
){
  (void)db;
  (void)zSql;
  (void)xCallback;
  (void)pArg;
  if( pzErrMsg ) *pzErrMsg = 0;
  return SQLITE_ERROR;  /* SQL não suportado */
}

int sqlite3_prepare_v2(
  sqlite3 *db,
  const char *zSql,
  int nByte,
  sqlite3_stmt **ppStmt,
  const char **pzTail
){
  (void)db;
  (void)zSql;
  (void)nByte;
  if( ppStmt ) *ppStmt = 0;
  if( pzTail ) *pzTail = 0;
  return SQLITE_ERROR;  /* SQL não suportado */
}

int sqlite3_step(sqlite3_stmt *pStmt){
  (void)pStmt;
  return SQLITE_DONE;
}

int sqlite3_finalize(sqlite3_stmt *pStmt){
  (void)pStmt;
  return SQLITE_OK;
}

int sqlite3_reset(sqlite3_stmt *pStmt){
  (void)pStmt;
  return SQLITE_OK;
}

void sqlite3_result_text(
  sqlite3_context *pCtx,
  const char *z,
  int n,
  void (*xDel)(void *)
){
  (void)pCtx;
  (void)z;
  (void)n;
  if( xDel && xDel!=SQLITE_STATIC && xDel!=SQLITE_TRANSIENT ){
    xDel((void*)z);
  }
}

void sqlite3_result_error_code(sqlite3_context *pCtx, int errCode){
  (void)pCtx;
  (void)errCode;
}

int sqlite3_column_int(sqlite3_stmt *pStmt, int iCol){
  (void)pStmt;
  (void)iCol;
  return 0;
}

sqlite3_int64 sqlite3_column_int64(sqlite3_stmt *pStmt, int iCol){
  (void)pStmt;
  (void)iCol;
  return 0;
}

int sqlite3_file_control(sqlite3 *db, const char *zDbName, int op, void *pArg){
  (void)db;
  (void)zDbName;
  (void)op;
  (void)pArg;
  return SQLITE_NOTFOUND;
}

/*
** ==========================================================================
** Funções de Mem Array (stubs)
** ==========================================================================
*/

void sqlite3MemSetArrayInt64(sqlite3_value *aMem, int iIdx, i64 val){
  (void)aMem;
  (void)iIdx;
  (void)val;
}

/*
** ==========================================================================
** Stub para btmutex (se SQLITE_OMIT_SHARED_CACHE não estiver definido)
** ==========================================================================
*/

#ifndef SQLITE_OMIT_SHARED_CACHE
/* Estes devem estar em btmutex.c que já foi copiado */
#endif

/*
** ==========================================================================
** Callbacks de VFS
** ==========================================================================
*/

/*
** Stubs para funcionalidades que podemos precisar habilitar depois
*/

/*
** ==========================================================================
** Stubs adicionais identificados durante linkagem
** ==========================================================================
*/

/* Diretório temporário - variável global */
char *sqlite3_temp_directory = 0;

/* Mutex noop - usado quando SQLITE_MUTEX_OMIT não está definido mas queremos noop */
sqlite3_mutex_methods const *sqlite3NoopMutex(void){
  static const sqlite3_mutex_methods sMutex = {
    0, 0, 0, 0, 0, 0, 0, 0, 0
  };
  return &sMutex;
}

/* Delete VDBE - não usado pelo storage engine puro */
void sqlite3VdbeDelete(Vdbe *p){
  (void)p;
  /* No-op - VDBE não é usado */
}

/* Delete Table - usado por backup.c em alguns casos */
void sqlite3DeleteTable(sqlite3 *db, Table *pTable){
  (void)db;
  (void)pTable;
  /* No-op - schema tables não são usados pelo storage engine puro */
}

/* End of btstore_stubs.c */
