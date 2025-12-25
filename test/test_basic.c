/*
** BTSTORE: Teste básico de funcionalidade
**
** Este programa testa as operações básicas do storage engine:
** 1. Abrir/criar database
** 2. Iniciar transação
** 3. Criar uma B-tree (table)
** 4. Inserir registros
** 5. Ler registros com cursor
** 6. Commit
** 7. Fechar
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sqliteInt.h"
#include "btree.h"

/* Estrutura simplificada de database para teste */
static sqlite3 g_db;

/* Mensagem de erro */
static void print_error(const char *msg, int rc) {
    printf("ERROR: %s (rc=%d)\n", msg, rc);
}

/* Inicializar estrutura sqlite3 mínima */
static int init_db(sqlite3 *db) {
    memset(db, 0, sizeof(*db));

    /* Obter VFS default */
    db->pVfs = sqlite3_vfs_find(0);
    if (!db->pVfs) {
        print_error("VFS not found", SQLITE_ERROR);
        return SQLITE_ERROR;
    }

    /* Criar mutex */
    db->mutex = sqlite3_mutex_alloc(SQLITE_MUTEX_RECURSIVE);

    /* Configurar flags básicas */
    db->flags = SQLITE_ShortColNames | SQLITE_AutoIndex;
    db->nDb = 1;
    db->aDb = db->aDbStatic;
    db->autoCommit = 1;
    db->errCode = SQLITE_OK;

    return SQLITE_OK;
}

/* Cleanup da estrutura sqlite3 */
static void cleanup_db(sqlite3 *db) {
    if (db->mutex) {
        sqlite3_mutex_free(db->mutex);
        db->mutex = 0;
    }
}

int main(int argc, char **argv) {
    const char *filename = "test.db";
    Btree *pBtree = NULL;
    BtCursor *pCursor = NULL;
    int rc;
    Pgno rootPage;
    int cursorSize;
    int res;
    int i;

    printf("=== BTSTORE Basic Test ===\n\n");

    /* Inicializar SQLite subsystems */
    printf("1. Initializing...\n");
    rc = sqlite3_initialize();
    if (rc != SQLITE_OK) {
        print_error("sqlite3_initialize failed", rc);
        return 1;
    }

    /* Inicializar estrutura de database */
    printf("2. Setting up database structure...\n");
    rc = init_db(&g_db);
    if (rc != SQLITE_OK) {
        return 1;
    }

    /* Remover arquivo de teste anterior */
    remove(filename);
    remove("test.db-journal");
    remove("test.db-wal");

    /* Abrir/criar B-tree (database file) */
    printf("3. Opening database file: %s\n", filename);
    rc = sqlite3BtreeOpen(
        g_db.pVfs,
        filename,
        &g_db,
        &pBtree,
        0,  /* flags */
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_MAIN_DB
    );
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeOpen failed", rc);
        cleanup_db(&g_db);
        return 1;
    }
    printf("   SUCCESS: Database opened\n");

    /* Associar btree com database */
    g_db.aDb[0].pBt = pBtree;
    g_db.aDb[0].zDbSName = "main";

    /* Configurar page size */
    printf("4. Configuring page size...\n");
    rc = sqlite3BtreeSetPageSize(pBtree, 4096, 0, 0);
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeSetPageSize failed", rc);
    }
    printf("   Page size: %d\n", sqlite3BtreeGetPageSize(pBtree));

    /* Iniciar transação de escrita */
    printf("5. Beginning write transaction...\n");
    sqlite3BtreeEnter(pBtree);
    rc = sqlite3BtreeBeginTrans(pBtree, 2, 0);  /* 2 = write transaction */
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeBeginTrans failed", rc);
        sqlite3BtreeLeave(pBtree);
        sqlite3BtreeClose(pBtree);
        cleanup_db(&g_db);
        return 1;
    }
    printf("   SUCCESS: Transaction started\n");

    /* Criar uma table B-tree (INTKEY) */
    printf("6. Creating B-tree table...\n");
    /* BTREE_INTKEY = table with integer keys (rowid) */
    rc = sqlite3BtreeCreateTable(pBtree, &rootPage, BTREE_INTKEY);
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeCreateTable failed", rc);
        sqlite3BtreeRollback(pBtree, SQLITE_OK, 0);
        sqlite3BtreeLeave(pBtree);
        sqlite3BtreeClose(pBtree);
        cleanup_db(&g_db);
        return 1;
    }
    printf("   SUCCESS: B-tree created with root page %u\n", rootPage);

    /* Alocar cursor */
    printf("7. Creating cursor...\n");
    cursorSize = sqlite3BtreeCursorSize();
    pCursor = (BtCursor*)malloc(cursorSize);
    if (!pCursor) {
        print_error("malloc failed for cursor", SQLITE_NOMEM);
        sqlite3BtreeRollback(pBtree, SQLITE_OK, 0);
        sqlite3BtreeLeave(pBtree);
        sqlite3BtreeClose(pBtree);
        cleanup_db(&g_db);
        return 1;
    }
    sqlite3BtreeCursorZero(pCursor);

    /* Abrir cursor para escrita */
    rc = sqlite3BtreeCursor(pBtree, rootPage, BTREE_WRCSR, 0, pCursor);
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeCursor failed", rc);
        free(pCursor);
        sqlite3BtreeRollback(pBtree, SQLITE_OK, 0);
        sqlite3BtreeLeave(pBtree);
        sqlite3BtreeClose(pBtree);
        cleanup_db(&g_db);
        return 1;
    }
    printf("   SUCCESS: Cursor created\n");

    /* Inserir alguns registros */
    printf("8. Inserting records...\n");
    for (i = 1; i <= 5; i++) {
        char data[64];
        BtreePayload payload;

        sprintf(data, "Record #%d - Hello World!", i);

        memset(&payload, 0, sizeof(payload));
        payload.nKey = i * 10;  /* rowid */
        payload.pData = data;
        payload.nData = strlen(data) + 1;

        rc = sqlite3BtreeInsert(pCursor, &payload, 0, 0);
        if (rc != SQLITE_OK) {
            printf("   ERROR inserting record %d (rc=%d)\n", i, rc);
        } else {
            printf("   Inserted rowid=%lld, data='%s'\n", (long long)payload.nKey, data);
        }
    }

    /* Fechar cursor de escrita */
    sqlite3BtreeCloseCursor(pCursor);

    /* Commit da transação */
    printf("9. Committing transaction...\n");
    rc = sqlite3BtreeCommit(pBtree);
    sqlite3BtreeLeave(pBtree);
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeCommit failed", rc);
        free(pCursor);
        sqlite3BtreeClose(pBtree);
        cleanup_db(&g_db);
        return 1;
    }
    printf("   SUCCESS: Transaction committed\n");

    /* Abrir nova transação para leitura */
    printf("10. Beginning read transaction...\n");
    sqlite3BtreeEnter(pBtree);
    rc = sqlite3BtreeBeginTrans(pBtree, 0, 0);  /* 0 = read transaction */
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeBeginTrans (read) failed", rc);
        sqlite3BtreeLeave(pBtree);
        free(pCursor);
        sqlite3BtreeClose(pBtree);
        cleanup_db(&g_db);
        return 1;
    }

    /* Abrir cursor para leitura */
    sqlite3BtreeCursorZero(pCursor);
    rc = sqlite3BtreeCursor(pBtree, rootPage, 0, 0, pCursor);
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeCursor (read) failed", rc);
        sqlite3BtreeRollback(pBtree, SQLITE_OK, 0);
        sqlite3BtreeLeave(pBtree);
        free(pCursor);
        sqlite3BtreeClose(pBtree);
        cleanup_db(&g_db);
        return 1;
    }

    /* Ler todos os registros */
    printf("11. Reading all records...\n");
    rc = sqlite3BtreeFirst(pCursor, &res);
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeFirst failed", rc);
    } else if (res) {
        printf("   B-tree is empty\n");
    } else {
        int count = 0;
        while (res == 0) {
            i64 rowid = sqlite3BtreeIntegerKey(pCursor);
            u32 dataSize = sqlite3BtreePayloadSize(pCursor);
            char *data = (char*)malloc(dataSize + 1);

            if (data) {
                rc = sqlite3BtreePayload(pCursor, 0, dataSize, data);
                data[dataSize] = '\0';
                if (rc == SQLITE_OK) {
                    printf("   [%d] rowid=%lld, size=%u, data='%s'\n",
                           ++count, (long long)rowid, dataSize, data);
                }
                free(data);
            }

            rc = sqlite3BtreeNext(pCursor, 0);
            if (rc != SQLITE_OK) break;
            res = sqlite3BtreeEof(pCursor);
        }
        printf("   Total records: %d\n", count);
    }

    /* Cleanup */
    printf("12. Cleaning up...\n");
    sqlite3BtreeCloseCursor(pCursor);
    free(pCursor);
    sqlite3BtreeCommit(pBtree);
    sqlite3BtreeLeave(pBtree);

    printf("13. Closing database...\n");
    rc = sqlite3BtreeClose(pBtree);
    if (rc != SQLITE_OK) {
        print_error("sqlite3BtreeClose failed", rc);
    }

    cleanup_db(&g_db);
    sqlite3_shutdown();

    printf("\n=== Test completed successfully! ===\n");
    return 0;
}
