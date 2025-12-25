/*
** BTSTORE: Teste de persistência
**
** Verifica se os dados persistem após fechar e reabrir o database.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "btstore.h"

#define TEST_DB "test_persist.db"
#define ROOT_PAGE 2  /* Página raiz criada no primeiro teste */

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

/* Fase 1: Criar database e inserir dados */
static int phase1_create(void) {
    BtHandle *pBt = NULL;
    BtCursor *pCur = NULL;
    BtPageNo rootPage;
    int rc, i;

    printf("=== PHASE 1: Creating database and inserting data ===\n\n");

    rc = init_db(&g_db);
    if (rc != BTSTORE_OK) return 1;

    /* Remover arquivo anterior */
    remove(TEST_DB);
    remove(TEST_DB "-journal");
    remove(TEST_DB "-wal");

    /* Abrir database */
    rc = btstore_open(g_db.pVfs, TEST_DB, &g_db, &pBt, 0,
                      BTSTORE_OPEN_READWRITE | BTSTORE_OPEN_CREATE | BTSTORE_OPEN_MAIN_DB);
    if (rc != BTSTORE_OK) {
        print_error("btstore_open failed", rc);
        cleanup_db(&g_db);
        return 1;
    }
    g_db.aDb[0].pBt = pBt;
    printf("1. Database opened\n");

    /* Configurar page size */
    btstore_set_page_size(pBt, 4096, 0, 0);

    /* Iniciar transação */
    btstore_enter(pBt);
    rc = btstore_begin_trans(pBt, 2, 0);
    if (rc != BTSTORE_OK) {
        print_error("btstore_begin_trans failed", rc);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        return 1;
    }
    printf("2. Transaction started\n");

    /* Criar tabela */
    rc = btstore_create_table(pBt, &rootPage, BTSTORE_INTKEY);
    if (rc != BTSTORE_OK) {
        print_error("btstore_create_table failed", rc);
        btstore_rollback(pBt, BTSTORE_OK, 0);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        return 1;
    }
    printf("3. Table created at root page %u\n", rootPage);

    /* Alocar e abrir cursor */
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
        return 1;
    }
    printf("4. Cursor opened\n");

    /* Inserir 10 registros */
    printf("5. Inserting 10 records...\n");
    for (i = 1; i <= 10; i++) {
        char data[128];
        BtPayload payload;

        snprintf(data, sizeof(data), "Persistent record #%d - Test data for persistence check", i);

        memset(&payload, 0, sizeof(payload));
        payload.nKey = i * 100;  /* rowid: 100, 200, 300, ... */
        payload.pData = data;
        payload.nData = strlen(data) + 1;

        rc = btstore_insert(pCur, &payload, 0, 0);
        if (rc != BTSTORE_OK) {
            printf("   ERROR inserting record %d (rc=%d)\n", i, rc);
        } else {
            printf("   Inserted rowid=%lld\n", (long long)payload.nKey);
        }
    }

    /* Fechar cursor e commit */
    btstore_cursor_close(pCur);
    free(pCur);

    rc = btstore_commit(pBt);
    btstore_leave(pBt);
    if (rc != BTSTORE_OK) {
        print_error("btstore_commit failed", rc);
        btstore_close(pBt);
        cleanup_db(&g_db);
        return 1;
    }
    printf("6. Transaction committed\n");

    /* Fechar database */
    btstore_close(pBt);
    cleanup_db(&g_db);
    printf("7. Database closed\n\n");

    return 0;
}

/* Fase 2: Reabrir database e verificar dados */
static int phase2_verify(void) {
    BtHandle *pBt = NULL;
    BtCursor *pCur = NULL;
    int rc, count = 0, res;

    printf("=== PHASE 2: Reopening database and verifying data ===\n\n");

    rc = init_db(&g_db);
    if (rc != BTSTORE_OK) return 1;

    /* Reabrir database (sem CREATE) */
    rc = btstore_open(g_db.pVfs, TEST_DB, &g_db, &pBt, 0,
                      BTSTORE_OPEN_READWRITE | BTSTORE_OPEN_MAIN_DB);
    if (rc != BTSTORE_OK) {
        print_error("btstore_open (reopen) failed", rc);
        cleanup_db(&g_db);
        return 1;
    }
    g_db.aDb[0].pBt = pBt;
    printf("1. Database reopened\n");
    printf("   Page size: %d\n", btstore_get_page_size(pBt));

    /* Iniciar transação de leitura */
    btstore_enter(pBt);
    rc = btstore_begin_trans(pBt, 0, 0);  /* 0 = read transaction */
    if (rc != BTSTORE_OK) {
        print_error("btstore_begin_trans failed", rc);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        return 1;
    }
    printf("2. Read transaction started\n");

    /* Abrir cursor */
    pCur = (BtCursor*)malloc(btstore_cursor_size());
    btstore_cursor_zero(pCur);
    rc = btstore_cursor_open(pBt, ROOT_PAGE, 0, 0, pCur);  /* 0 = read cursor */
    if (rc != BTSTORE_OK) {
        print_error("btstore_cursor_open failed", rc);
        free(pCur);
        btstore_commit(pBt);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        return 1;
    }
    printf("3. Cursor opened\n");

    /* Ler todos os registros */
    printf("4. Reading all records...\n");
    rc = btstore_first(pCur, &res);
    if (rc != BTSTORE_OK) {
        print_error("btstore_first failed", rc);
    } else if (res) {
        printf("   B-tree is empty!\n");
    } else {
        while (!btstore_eof(pCur)) {
            i64 rowid = btstore_key(pCur);
            u32 dataSize = btstore_payload_size(pCur);
            char *data = (char*)malloc(dataSize + 1);

            if (data) {
                rc = btstore_payload(pCur, 0, dataSize, data);
                data[dataSize] = '\0';
                if (rc == BTSTORE_OK) {
                    printf("   [%d] rowid=%lld, size=%u, data='%.50s...'\n",
                           ++count, (long long)rowid, dataSize, data);
                }
                free(data);
            }

            rc = btstore_next(pCur, 0);
            if (rc != BTSTORE_OK) break;
        }
        printf("   Total records found: %d\n", count);
    }

    /* Cleanup */
    btstore_cursor_close(pCur);
    free(pCur);
    btstore_commit(pBt);
    btstore_leave(pBt);
    btstore_close(pBt);
    cleanup_db(&g_db);
    printf("5. Database closed\n\n");

    return (count == 10) ? 0 : 1;
}

int main(void) {
    int rc;

    printf("=== BTSTORE Persistence Test ===\n\n");

    rc = btstore_init();
    if (rc != BTSTORE_OK) {
        print_error("btstore_init failed", rc);
        return 1;
    }

    /* Fase 1: Criar e inserir */
    rc = phase1_create();
    if (rc != 0) {
        printf("PHASE 1 FAILED!\n");
        btstore_shutdown();
        return 1;
    }

    /* Fase 2: Reabrir e verificar */
    rc = phase2_verify();
    if (rc != 0) {
        printf("PHASE 2 FAILED!\n");
        btstore_shutdown();
        return 1;
    }

    btstore_shutdown();

    printf("=== Persistence test PASSED! ===\n");
    printf("Data persisted correctly across database close/reopen.\n");
    return 0;
}
