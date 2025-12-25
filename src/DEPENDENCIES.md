# Análise de Dependências do BtStore

Este documento lista os símbolos undefined encontrados durante a linkagem e suas resoluções.

## Símbolos Faltantes por Categoria

### 1. Variáveis Globais (precisam de definição)

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3Config` | 57 | global.c | Copiar global.c |
| `sqlite3PendingByte` | 27 | global.c | Copiar global.c |
| `sqlite3CtypeMap` | 12+ | global.c | Copiar global.c |
| `sqlite3UpperToLower` | 5+ | global.c | Copiar global.c |
| `sqlite3_temp_directory` | 1 | global.c | Copiar global.c |
| `sqlite3StdType` | 1 | global.c | Copiar global.c |
| `sqlite3NoopMutex` | 1 | mutex_noop.c | Já copiado |

### 2. Funções de Erro (essenciais)

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3CorruptError` | 58+ | malloc.c ou fault.c | Criar stub |
| `sqlite3CantopenError` | 11+ | malloc.c | Criar stub |

### 3. Funções de BTree Mutex (shared cache)

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3BtreeEnter` | 37 | btmutex.c | Já copiado - compilar |
| `sqlite3BtreeLeave` | 41 | btmutex.c | Já copiado - compilar |

### 4. Funções de Status/Inicialização

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3_initialize` | 13 | main.c | Criar stub mínimo |
| `sqlite3StatusUp` | 5 | status.c | Copiar status.c |
| `sqlite3StatusDown` | 4 | status.c | Copiar status.c |
| `sqlite3StatusValue` | 4 | status.c | Copiar status.c |
| `sqlite3StatusHighwater` | 4 | status.c | Copiar status.c |
| `sqlite3_status64` | 2 | status.c | Copiar status.c |

### 5. Funções de Memória Benigna

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3BeginBenignMalloc` | 10 | fault.c | Copiar fault.c |
| `sqlite3EndBenignMalloc` | 10 | fault.c | Copiar fault.c |

### 6. Funções de URI

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3_uri_boolean` | 4 | main.c | Criar stub |
| `sqlite3_uri_parameter` | 1 | main.c | Criar stub |

### 7. Funções de Journal

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3JournalIsInMemory` | 3 | memjournal.c | Copiar memjournal.c |
| `sqlite3JournalOpen` | 2 | memjournal.c | Copiar memjournal.c |
| `sqlite3JournalSize` | 1 | memjournal.c | Copiar memjournal.c |
| `sqlite3MemJournalOpen` | 1 | memjournal.c | Copiar memjournal.c |

### 8. Funções VDBE (complexas - avaliar necessidade)

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3VdbeAllocUnpackedRecord` | 1 | vdbeaux.c | Stub ou copiar |
| `sqlite3VdbeRecordUnpack` | 1 | vdbemem.c | Stub ou copiar |
| `sqlite3VdbeRecordCompare` | 1 | vdbemem.c | Stub ou copiar |
| `sqlite3VdbeFindCompare` | 1 | vdbemem.c | Stub ou copiar |
| `sqlite3VdbeMemRelease` | 2 | vdbemem.c | Stub |
| `sqlite3VdbeMemMakeWriteable` | 2 | vdbemem.c | Stub |
| `sqlite3VdbeMemSetStr` | 1 | vdbemem.c | Stub |
| `sqlite3VdbeChangeEncoding` | 1 | vdbemem.c | Stub |

### 9. Funções de Value (usadas por backup)

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3ValueNew` | 1 | vdbemem.c | Stub |
| `sqlite3ValueSetNull` | 2 | vdbemem.c | Stub |
| `sqlite3ValueSetStr` | 1 | vdbemem.c | Stub |
| `sqlite3_value_text` | 1 | vdbemem.c | Stub |
| `sqlite3_value_int64` | 1 | vdbemem.c | Stub |
| `sqlite3_value_double` | 1 | vdbemem.c | Stub |

### 10. Funções SQL de Alto Nível (backup.c específicas)

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3FindDbName` | 3 | attach.c | Stub (backup.c) |
| `sqlite3ParseObjectInit` | 1 | prepare.c | Stub |
| `sqlite3ParseObjectReset` | 1 | prepare.c | Stub |
| `sqlite3OpenTempDatabase` | 1 | prepare.c | Stub |
| `sqlite3ResetAllSchemasOfConnection` | 1 | prepare.c | Stub |
| `sqlite3WritableSchema` | 1 | main.c | Stub |
| `sqlite3TempInMemory` | 2 | main.c | Stub |
| `sqlite3InvokeBusyHandler` | 1 | main.c | Stub simples |
| `sqlite3LeaveMutexAndCloseZombie` | 2 | main.c | Stub |

### 11. Funções de Result/Exec (dbpage.c/backup.c)

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3_exec` | 2 | legacy.c | Stub |
| `sqlite3_prepare_v2` | 2 | prepare.c | Stub |
| `sqlite3_step` | 3 | vdbeapi.c | Stub |
| `sqlite3_finalize` | 2 | vdbeapi.c | Stub |
| `sqlite3_reset` | 1 | vdbeapi.c | Stub |
| `sqlite3_result_text` | 2 | vdbeapi.c | Stub |
| `sqlite3_result_error_code` | 1 | vdbeapi.c | Stub |
| `sqlite3_column_int` | 1 | vdbeapi.c | Stub |
| `sqlite3_column_int64` | 2 | vdbeapi.c | Stub |
| `sqlite3_file_control` | 1 | main.c | Stub |
| `sqlite3_config` | 2 | main.c | Stub |

### 12. Misc

| Símbolo | Contagem | Arquivo Origem | Ação |
|---------|----------|----------------|------|
| `sqlite3RowSetClear` | 2 | rowset.c | Copiar rowset.c |
| `sqlite3MemSetArrayInt64` | 1 | vdbemem.c | Stub |

---

## Plano de Ação

### Arquivos a Copiar do SQLite

```bash
cp /home/user/sqlite/src/global.c /home/user/btstore/src/
cp /home/user/sqlite/src/status.c /home/user/btstore/src/
cp /home/user/sqlite/src/fault.c /home/user/btstore/src/
cp /home/user/sqlite/src/memjournal.c /home/user/btstore/src/
cp /home/user/sqlite/src/rowset.c /home/user/btstore/src/
```

### Stubs a Criar

Criar arquivo `btstore_stubs.c` com implementações mínimas/vazias para funções SQL que não são usadas diretamente pelo storage engine mas são referenciadas por código legado.

---

## Decisões de Design

### Sobre backup.c

O `backup.c` tem muitas dependências SQL porque o backup API do SQLite (`sqlite3_backup_*`) opera no nível de database connection, não de btree puro.

**Opções:**
1. Remover backup.c e perder funcionalidade de backup
2. Criar stubs para as dependências SQL
3. Manter backup.c e implementar stubs mínimos

**Decisão:** Manter backup.c com stubs - a funcionalidade de backup é útil.

### Sobre Funções VDBE

As funções `sqlite3Vdbe*` relacionadas a UnpackedRecord são usadas para comparação de chaves em index b-trees.

**Para INTKEY tables:** Não são necessárias (chave é i64)
**Para BLOBKEY tables:** Podem ser necessárias para seek por chave

**Decisão:** Criar stubs que retornam erro para uso inicial com INTKEY tables. Implementar depois se BLOBKEY for necessário.

---

## Resolução Final

### Status: ✅ RESOLVIDO

**Data:** 2025-12-25

Todos os símbolos faltantes foram resolvidos através de:

1. **Cópia de arquivos adicionais do SQLite:**
   - global.c - variáveis globais (sqlite3Config, etc)
   - status.c - funções de status
   - fault.c - funções de malloc benigno
   - memjournal.c - journal em memória
   - rowset.c - conjunto de rowids
   - vdbe.h, vdbeInt.h - headers para tipos VDBE

2. **Criação de stubs em btstore_stubs.c:**
   - sqlite3_initialize() / sqlite3_shutdown()
   - sqlite3_config() - implementado SQLITE_CONFIG_MALLOC, SQLITE_CONFIG_PCACHE2, etc
   - Funções de URI (sqlite3_uri_boolean, sqlite3_uri_parameter)
   - Funções de erro (sqlite3CorruptError, sqlite3CantopenError, etc)
   - Funções VDBE stub (sqlite3VdbeRecordUnpack, etc)
   - Funções SQL stub (sqlite3_exec, sqlite3_prepare_v2, etc)

3. **Comentários no código:**
   - global.c: sqlite3aLTb, sqlite3aEQb, sqlite3aGTb, sqlite3OpcodeProperty

4. **Headers stub criados:**
   - parse.h - tokens TK_*
   - opcodes.h - opcodes OP_*

### Biblioteca Final

```
libbtstore.a: 472KB
Objetos: 26 arquivos .o
Teste: Funcionando (inserção e leitura de registros)
