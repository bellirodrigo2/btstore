/*
** BTSTORE: Teste de delete
**
** Testa inserção, busca por chave, e deleção de registros.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "btstore.h"

#define TEST_DB "test_delete.db"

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

static int count_records(BtCursor *pCur) {
    int count = 0, res;
    int rc = btstore_first(pCur, &res);
    if (rc != BTSTORE_OK || res) return 0;

    while (!btstore_eof(pCur)) {
        count++;
        rc = btstore_next(pCur, 0);
        if (rc != BTSTORE_OK) break;
    }
    return count;
}

int main(void) {
    BtHandle *pBt = NULL;
    BtCursor *pCur = NULL;
    BtPageNo rootPage;
    int rc, i, res;

    printf("=== BTSTORE Delete Test ===\n\n");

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

    /* Iniciar transação de escrita */
    btstore_enter(pBt);
    rc = btstore_begin_trans(pBt, 2, 0);
    if (rc != BTSTORE_OK) {
        print_error("btstore_begin_trans failed", rc);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    printf("2. Write transaction started\n");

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
    printf("3. Table created at root page %u\n", rootPage);

    /* Alocar cursor de escrita */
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
    printf("4. Write cursor opened\n");

    /* Inserir 5 registros com rowids 100, 200, 300, 400, 500 */
    printf("5. Inserting 5 records...\n");
    for (i = 1; i <= 5; i++) {
        char data[64];
        BtPayload payload;

        snprintf(data, sizeof(data), "Record %d", i);
        memset(&payload, 0, sizeof(payload));
        payload.nKey = i * 100;
        payload.pData = data;
        payload.nData = strlen(data) + 1;

        rc = btstore_insert(pCur, &payload, 0, 0);
        if (rc == BTSTORE_OK) {
            printf("   Inserted rowid=%lld, data='%s'\n", (long long)payload.nKey, data);
        }
    }

    /* Contar registros */
    printf("6. Counting records: %d\n", count_records(pCur));

    /* Buscar e deletar rowid 300 */
    printf("7. Searching for rowid=300...\n");
    rc = btstore_move_to(pCur, 300, &res);
    if (rc != BTSTORE_OK) {
        print_error("btstore_move_to failed", rc);
    } else if (res != 0) {
        printf("   rowid=300 not found (res=%d)\n", res);
    } else {
        printf("   Found rowid=%lld\n", (long long)btstore_key(pCur));

        printf("8. Deleting rowid=300...\n");
        rc = btstore_delete(pCur, 0);
        if (rc != BTSTORE_OK) {
            print_error("btstore_delete failed", rc);
        } else {
            printf("   Deleted successfully\n");
        }
    }

    /* Contar registros após delete */
    printf("9. Counting records after delete: %d\n", count_records(pCur));

    /* Deletar primeiro registro (100) */
    printf("10. Deleting first record (rowid=100)...\n");
    rc = btstore_first(pCur, &res);
    if (rc == BTSTORE_OK && res == 0) {
        printf("    First record rowid=%lld\n", (long long)btstore_key(pCur));
        rc = btstore_delete(pCur, 0);
        if (rc == BTSTORE_OK) {
            printf("    Deleted successfully\n");
        }
    }

    /* Deletar último registro (500) */
    printf("11. Deleting last record (rowid=500)...\n");
    rc = btstore_last(pCur, &res);
    if (rc == BTSTORE_OK && res == 0) {
        printf("    Last record rowid=%lld\n", (long long)btstore_key(pCur));
        rc = btstore_delete(pCur, 0);
        if (rc == BTSTORE_OK) {
            printf("    Deleted successfully\n");
        }
    }

    /* Listar registros restantes */
    printf("12. Remaining records:\n");
    rc = btstore_first(pCur, &res);
    if (rc == BTSTORE_OK && res == 0) {
        while (!btstore_eof(pCur)) {
            i64 rowid = btstore_key(pCur);
            u32 size = btstore_payload_size(pCur);
            char data[64];
            btstore_payload(pCur, 0, size < 63 ? size : 63, data);
            data[size < 63 ? size : 63] = '\0';
            printf("    rowid=%lld, data='%s'\n", (long long)rowid, data);
            btstore_next(pCur, 0);
        }
    }
    int final_count = count_records(pCur);
    printf("13. Final record count: %d\n", final_count);

    /* Cleanup */
    btstore_cursor_close(pCur);
    free(pCur);
    btstore_commit(pBt);
    btstore_leave(pBt);
    btstore_close(pBt);
    cleanup_db(&g_db);
    btstore_shutdown();

    printf("\n");
    if (final_count == 2) {
        printf("=== Delete test PASSED! ===\n");
        printf("Started with 5 records, deleted 3, ended with 2.\n");
        return 0;
    } else {
        printf("=== Delete test FAILED! ===\n");
        printf("Expected 2 records, got %d.\n", final_count);
        return 1;
    }
}
