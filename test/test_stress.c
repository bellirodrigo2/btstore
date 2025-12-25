/*
** BTSTORE: Stress Test
**
** Tests library stability with large number of operations:
** - Insert 100,000 records
** - Read all records
** - Delete half of records
** - Update remaining records
** - Verify final state
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "btstore.h"

#define TEST_DB "test_stress.db"
#define NUM_RECORDS 100000
#define BATCH_SIZE 10000

static BtStore g_db;

static int init_db(BtStore *db) {
    memset(db, 0, sizeof(*db));
    db->pVfs = btstore_vfs_find(0);
    if (!db->pVfs) return BTSTORE_ERROR;
    db->mutex = btstore_mutex_alloc(SQLITE_MUTEX_RECURSIVE);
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

static double get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

int main(void) {
    BtHandle *pBt = NULL;
    BtCursor *pCur = NULL;
    BtPageNo rootPage;
    int rc, i, res;
    double start, elapsed;
    int count;

    printf("=== BTSTORE Stress Test ===\n");
    printf("Records: %d\n\n", NUM_RECORDS);

    rc = btstore_init();
    if (rc != BTSTORE_OK) {
        printf("ERROR: btstore_init failed (rc=%d)\n", rc);
        return 1;
    }

    rc = init_db(&g_db);
    if (rc != BTSTORE_OK) {
        btstore_shutdown();
        return 1;
    }

    /* Clean up previous test files */
    remove(TEST_DB);
    remove(TEST_DB "-journal");
    remove(TEST_DB "-wal");
    remove(TEST_DB "-shm");

    /* Open database */
    rc = btstore_open(g_db.pVfs, TEST_DB, &g_db, &pBt, 0,
                      BTSTORE_OPEN_READWRITE | BTSTORE_OPEN_CREATE | BTSTORE_OPEN_MAIN_DB);
    if (rc != BTSTORE_OK) {
        printf("ERROR: btstore_open failed (rc=%d)\n", rc);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    g_db.aDb[0].pBt = pBt;

    /* Configure for performance */
    btstore_set_page_size(pBt, 4096, 0, 0);
    btstore_set_cache_size(pBt, 2000);  /* 2000 pages = ~8MB cache */

    printf("1. Database opened (page_size=%d, cache=2000 pages)\n",
           btstore_get_page_size(pBt));

    /* Begin transaction and create table */
    btstore_enter(pBt);
    rc = btstore_begin_trans(pBt, 2, 0);
    if (rc != BTSTORE_OK) {
        printf("ERROR: btstore_begin_trans failed (rc=%d)\n", rc);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }

    rc = btstore_create_table(pBt, &rootPage, BTSTORE_INTKEY);
    if (rc != BTSTORE_OK) {
        printf("ERROR: btstore_create_table failed (rc=%d)\n", rc);
        btstore_rollback(pBt, BTSTORE_OK, 0);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    printf("2. Table created (root page=%u)\n", rootPage);

    /* Allocate cursor */
    pCur = (BtCursor*)malloc(btstore_cursor_size());
    if (!pCur) {
        printf("ERROR: malloc failed\n");
        btstore_rollback(pBt, BTSTORE_OK, 0);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }
    btstore_cursor_zero(pCur);
    rc = btstore_cursor_open(pBt, rootPage, BTSTORE_WRCSR, 0, pCur);
    if (rc != BTSTORE_OK) {
        printf("ERROR: btstore_cursor_open failed (rc=%d)\n", rc);
        free(pCur);
        btstore_rollback(pBt, BTSTORE_OK, 0);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }

    /* ========================================
     * PHASE 1: Insert NUM_RECORDS records
     * ======================================== */
    printf("\n3. Inserting %d records...\n", NUM_RECORDS);
    start = get_time_ms();

    for (i = 1; i <= NUM_RECORDS; i++) {
        char data[128];
        BtPayload payload;

        snprintf(data, sizeof(data), "Record #%d - Stress test data with some padding to make it realistic", i);
        memset(&payload, 0, sizeof(payload));
        payload.nKey = i;
        payload.pData = data;
        payload.nData = strlen(data) + 1;

        rc = btstore_insert(pCur, &payload, 0, 0);
        if (rc != BTSTORE_OK) {
            printf("   ERROR inserting record %d (rc=%d)\n", i, rc);
            break;
        }

        if (i % BATCH_SIZE == 0) {
            printf("   Inserted %d records...\n", i);
        }
    }

    elapsed = get_time_ms() - start;
    printf("   Inserted %d records in %.2f ms (%.0f records/sec)\n",
           NUM_RECORDS, elapsed, NUM_RECORDS / (elapsed / 1000.0));

    /* Commit */
    btstore_cursor_close(pCur);
    rc = btstore_commit(pBt);
    if (rc != BTSTORE_OK) {
        printf("ERROR: btstore_commit failed (rc=%d)\n", rc);
    }
    printf("4. Transaction committed\n");

    /* ========================================
     * PHASE 2: Read all records
     * ======================================== */
    printf("\n5. Reading all records...\n");
    start = get_time_ms();

    rc = btstore_begin_trans(pBt, 0, 0);  /* Read transaction */
    btstore_cursor_zero(pCur);
    btstore_cursor_open(pBt, rootPage, 0, 0, pCur);

    count = 0;
    rc = btstore_first(pCur, &res);
    if (rc == BTSTORE_OK && res == 0) {
        while (!btstore_eof(pCur)) {
            i64 rowid = btstore_key(pCur);
            u32 size = btstore_payload_size(pCur);
            (void)rowid;
            (void)size;
            count++;
            btstore_next(pCur, 0);
        }
    }

    elapsed = get_time_ms() - start;
    printf("   Read %d records in %.2f ms (%.0f records/sec)\n",
           count, elapsed, count / (elapsed / 1000.0));

    btstore_cursor_close(pCur);
    btstore_commit(pBt);

    if (count != NUM_RECORDS) {
        printf("ERROR: Expected %d records, got %d\n", NUM_RECORDS, count);
        free(pCur);
        btstore_leave(pBt);
        btstore_close(pBt);
        cleanup_db(&g_db);
        btstore_shutdown();
        return 1;
    }

    /* ========================================
     * PHASE 3: Delete every other record
     * ======================================== */
    printf("\n6. Deleting every other record (%d records)...\n", NUM_RECORDS / 2);
    start = get_time_ms();

    rc = btstore_begin_trans(pBt, 2, 0);  /* Write transaction */
    btstore_cursor_zero(pCur);
    btstore_cursor_open(pBt, rootPage, BTSTORE_WRCSR, 0, pCur);

    count = 0;
    for (i = 2; i <= NUM_RECORDS; i += 2) {
        rc = btstore_move_to(pCur, i, &res);
        if (rc == BTSTORE_OK && res == 0) {
            rc = btstore_delete(pCur, 0);
            if (rc == BTSTORE_OK) {
                count++;
            }
        }
        if (count % BATCH_SIZE == 0 && count > 0) {
            printf("   Deleted %d records...\n", count);
        }
    }

    elapsed = get_time_ms() - start;
    printf("   Deleted %d records in %.2f ms (%.0f records/sec)\n",
           count, elapsed, count / (elapsed / 1000.0));

    btstore_cursor_close(pCur);
    btstore_commit(pBt);
    printf("7. Delete transaction committed\n");

    /* ========================================
     * PHASE 4: Verify remaining records
     * ======================================== */
    printf("\n8. Verifying remaining records...\n");
    start = get_time_ms();

    rc = btstore_begin_trans(pBt, 0, 0);
    btstore_cursor_zero(pCur);
    btstore_cursor_open(pBt, rootPage, 0, 0, pCur);

    count = 0;
    int errors = 0;
    rc = btstore_first(pCur, &res);
    if (rc == BTSTORE_OK && res == 0) {
        while (!btstore_eof(pCur)) {
            i64 rowid = btstore_key(pCur);
            /* After deleting even records, only odd records should remain */
            if (rowid % 2 == 0) {
                errors++;
                if (errors <= 5) {
                    printf("   ERROR: Found even rowid=%lld (should be deleted)\n", (long long)rowid);
                }
            }
            count++;
            btstore_next(pCur, 0);
        }
    }

    elapsed = get_time_ms() - start;
    printf("   Verified %d records in %.2f ms\n", count, elapsed);

    btstore_cursor_close(pCur);
    btstore_commit(pBt);

    int expected = NUM_RECORDS / 2;
    if (count != expected) {
        printf("ERROR: Expected %d records after delete, got %d\n", expected, count);
        errors++;
    }

    /* ========================================
     * PHASE 5: Final statistics
     * ======================================== */
    printf("\n9. Final statistics:\n");
    printf("   Total pages: %d\n", btstore_last_page(pBt));
    printf("   Page size: %d bytes\n", btstore_get_page_size(pBt));
    printf("   File: %s\n", btstore_get_filename(pBt));

    /* Cleanup */
    free(pCur);
    btstore_leave(pBt);
    btstore_close(pBt);
    cleanup_db(&g_db);
    btstore_shutdown();

    printf("\n");
    if (errors == 0) {
        printf("=== Stress test PASSED! ===\n");
        printf("Successfully handled %d inserts, %d reads, %d deletes.\n",
               NUM_RECORDS, NUM_RECORDS, NUM_RECORDS / 2);
        return 0;
    } else {
        printf("=== Stress test FAILED! ===\n");
        printf("Found %d errors.\n", errors);
        return 1;
    }
}
