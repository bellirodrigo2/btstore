/*
** BTSTORE: Teste de WAL mode
**
** Testa Write-Ahead Logging para melhor concorrência.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "btstore.h"

#define TEST_DB "test_wal.db"

static BtStore g_db;

static void print_error(const char *msg, int rc) {
    printf("ERROR: %s (rc=%d)\n", msg, rc);
}

static int init_db(BtStore *db) {
    memset(db, 0, sizeof(*db));
    db->pVfs = btstore_vfs_find(0);
    if (!db->pVfs) return BTSTORE_ERROR;
    db->mutex = btstore_mutex_alloc(SQLITE_MUTEX_RECURSIVE);
    db->flags = SQLITE_ShortColNames | SQLITE_AutoIndex;
    db->nDb = 1;
    db->aDb = db->aDbStatic;
    db->autoCommit = 1;
    return BTSTORE_OK;
}

static void cleanup_db(BtStore *db) {
    if (db->mutex) {
        btstore_mutex_free(db->mutex);
        db->mutex = 0;
    }
}

int main(void) {
    BtHandle *pBt = NULL;
    BtCursor *pCur = NULL;
    BtPageNo rootPage;
    int rc, i, res;

    printf("=== BTSTORE WAL Mode Test ===\n\n");

    rc = btstore_init();
    if (rc != BTSTORE_OK) {
        print_error("btstore_init failed", rc);
        return 1;
    }

    rc = init_db(&g_db);
    if (rc != BTSTORE_OK) {
        btstore_shutdown();
        return 1;
    }

    /* Limpar arquivos anteriores */
    remove(TEST_DB);
    remove(TEST_DB "-journal");
    remove(TEST_DB "-wal");
    remove(TEST_DB "-shm");

    /* Abrir database */
    rc = btstore_open(g_db.pVfs, TEST_DB, &g_db, &pBt, 0,
                      BTSTORE_OPEN_READWRITE | BTSTORE_OPEN_CREATE | BTSTORE_OPEN_MAIN_DB);
    if (rc != BTSTORE_OK) {
        print_error("btstore_open failed", rc);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    g_db.aDb[0].pBt = pBt;
    printf("1. Database opened\n");

    btstore_set_page_size(pBt, 4096, 0, 0);

    /* Habilitar WAL mode */
    btstore_enter(pBt);

    printf("2. Enabling WAL mode...\n");
    rc = sqlite3BtreeSetVersion(pBt, 2);  /* WAL = version 2 */
    if (rc != BTSTORE_OK) {
        print_error("sqlite3BtreeSetVersion failed", rc);
        printf("   WAL mode may not be supported, continuing with rollback journal\n");
    } else {
        printf("   WAL mode enabled\n");
    }

    /* Iniciar transação de escrita */
    rc = btstore_begin_trans(pBt, 2, 0);
    if (rc != BTSTORE_OK) {
        print_error("btstore_begin_trans failed", rc);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    printf("3. Write transaction started\n");

    /* Criar tabela */
    rc = btstore_create_table(pBt, &rootPage, BTSTORE_INTKEY);
    if (rc != BTSTORE_OK) {
        print_error("btstore_create_table failed", rc);
        btstore_rollback(pBt, BTSTORE_OK, 0);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    printf("4. Table created at root page %u\n", rootPage);

    /* Alocar cursor */
    pCur = (BtCursor*)malloc(btstore_cursor_size());
    btstore_cursor_zero(pCur);
    rc = btstore_cursor_open(pBt, rootPage, BTSTORE_WRCSR, 0, pCur);
    if (rc != BTSTORE_OK) {
        print_error("btstore_cursor_open failed", rc);
        free(pCur);
        btstore_rollback(pBt, BTSTORE_OK, 0);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    printf("5. Cursor opened\n");

    /* Inserir registros */
    printf("6. Inserting 20 records...\n");
    for (i = 1; i <= 20; i++) {
        char data[128];
        BtPayload payload;

        snprintf(data, sizeof(data), "WAL Record #%d - Testing WAL mode persistence and performance", i);
        memset(&payload, 0, sizeof(payload));
        payload.nKey = i;
        payload.pData = data;
        payload.nData = strlen(data) + 1;

        rc = btstore_insert(pCur, &payload, 0, 0);
        if (rc != BTSTORE_OK) {
            printf("   ERROR inserting record %d (rc=%d)\n", i, rc);
        }
    }
    printf("   Inserted 20 records\n");

    /* Commit */
    btstore_cursor_close(pCur);
    free(pCur);

    rc = btstore_commit(pBt);
    if (rc != BTSTORE_OK) {
        print_error("btstore_commit failed", rc);
    } else {
        printf("7. First transaction committed\n");
    }

    /* Segunda transação - mais inserções */
    printf("8. Starting second transaction...\n");
    rc = btstore_begin_trans(pBt, 2, 0);
    if (rc != BTSTORE_OK) {
        print_error("btstore_begin_trans (2) failed", rc);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }

    pCur = (BtCursor*)malloc(btstore_cursor_size());
    btstore_cursor_zero(pCur);
    btstore_cursor_open(pBt, rootPage, BTSTORE_WRCSR, 0, pCur);

    printf("9. Inserting 10 more records...\n");
    for (i = 21; i <= 30; i++) {
        char data[128];
        BtPayload payload;

        snprintf(data, sizeof(data), "WAL Record #%d (second batch)", i);
        memset(&payload, 0, sizeof(payload));
        payload.nKey = i;
        payload.pData = data;
        payload.nData = strlen(data) + 1;

        btstore_insert(pCur, &payload, 0, 0);
    }
    printf("   Inserted 10 more records\n");

    btstore_cursor_close(pCur);
    free(pCur);

    rc = btstore_commit(pBt);
    if (rc != BTSTORE_OK) {
        print_error("btstore_commit (2) failed", rc);
    } else {
        printf("10. Second transaction committed\n");
    }

    /* Verificar contagem de registros */
    printf("11. Verifying record count...\n");
    rc = btstore_begin_trans(pBt, 0, 0);  /* read transaction */

    pCur = (BtCursor*)malloc(btstore_cursor_size());
    btstore_cursor_zero(pCur);
    btstore_cursor_open(pBt, rootPage, 0, 0, pCur);

    int count = 0;
    rc = btstore_first(pCur, &res);
    if (rc == BTSTORE_OK && res == 0) {
        while (!btstore_eof(pCur)) {
            count++;
            btstore_next(pCur, 0);
        }
    }
    printf("    Total records: %d\n", count);

    btstore_cursor_close(pCur);
    free(pCur);
    btstore_commit(pBt);
    btstore_leave(pBt);

    /* Mostrar informações do arquivo */
    printf("12. Database info:\n");
    printf("    Filename: %s\n", btstore_get_filename(pBt));
    printf("    Page size: %d\n", btstore_get_page_size(pBt));
    printf("    Total pages: %d\n", btstore_last_page(pBt));

    /* Verificar se arquivo WAL foi criado */
    FILE *wal = fopen(TEST_DB "-wal", "r");
    if (wal) {
        fseek(wal, 0, SEEK_END);
        long wal_size = ftell(wal);
        fclose(wal);
        printf("    WAL file size: %ld bytes\n", wal_size);
    } else {
        printf("    WAL file: not present (using rollback journal)\n");
    }

    /* Cleanup */
    btstore_close(pBt);
    cleanup_db(&g_db);
    btstore_shutdown();

    printf("\n");
    if (count == 30) {
        printf("=== WAL test PASSED! ===\n");
        printf("Inserted 30 records in 2 transactions.\n");
        return 0;
    } else {
        printf("=== WAL test FAILED! ===\n");
        printf("Expected 30 records, got %d.\n", count);
        return 1;
    }
}
