# BTStore - SQLite B-tree Storage Engine (Standalone)

A standalone C library that exposes SQLite's low-level B-tree storage engine APIs directly, without the SQL frontend (parser, VDBE, optimizer).

## Overview

BTStore extracts and isolates the core storage layer from SQLite, providing direct access to:

- **B-tree operations** - Create, read, update, delete records
- **Pager** - Page-level disk I/O management
- **WAL** - Write-Ahead Logging for better concurrency
- **Page Cache** - In-memory page caching
- **OS Layer** - Cross-platform file and mutex abstraction

This is useful for applications that need a robust, battle-tested key-value storage engine without the overhead of SQL parsing and query planning.

## Features

- Pure C, no external dependencies beyond libc
- INTKEY tables (integer primary keys / rowid)
- ACID transactions with rollback journal or WAL mode
- Thread-safe with configurable mutex options
- Compatible with SQLite database file format
- ~424KB static library

## Building

```bash
# Build the library
make

# Run all tests
make test-all

# Build with debug symbols
make DEBUG=1

# Clean build artifacts
make clean
```

## Quick Start

```c
#include "btstore.h"

int main(void) {
    BtStore db;
    BtHandle *pBt = NULL;
    BtCursor *pCur = NULL;
    BtPageNo rootPage;
    int rc;

    // Initialize
    btstore_init();

    // Setup minimal db structure
    memset(&db, 0, sizeof(db));
    db.pVfs = btstore_vfs_find(0);
    db.mutex = btstore_mutex_alloc(SQLITE_MUTEX_RECURSIVE);
    db.nDb = 1;
    db.aDb = db.aDbStatic;

    // Open database
    rc = btstore_open(db.pVfs, "mydb.db", &db, &pBt, 0,
                      BTSTORE_OPEN_READWRITE | BTSTORE_OPEN_CREATE | BTSTORE_OPEN_MAIN_DB);
    db.aDb[0].pBt = pBt;

    // Begin write transaction
    btstore_enter(pBt);
    btstore_begin_trans(pBt, 2, 0);  // 2 = write transaction

    // Create a table (returns root page number)
    btstore_create_table(pBt, &rootPage, BTSTORE_INTKEY);

    // Open cursor for writing
    pCur = malloc(btstore_cursor_size());
    btstore_cursor_zero(pCur);
    btstore_cursor_open(pBt, rootPage, BTSTORE_WRCSR, 0, pCur);

    // Insert a record
    BtPayload payload = {0};
    payload.nKey = 1;                    // rowid
    payload.pData = "Hello, BTStore!";
    payload.nData = 16;
    btstore_insert(pCur, &payload, 0, 0);

    // Commit and cleanup
    btstore_cursor_close(pCur);
    free(pCur);
    btstore_commit(pBt);
    btstore_leave(pBt);
    btstore_close(pBt);
    btstore_shutdown();

    return 0;
}
```

## API Reference

### Lifecycle

| Function | Description |
|----------|-------------|
| `btstore_init()` | Initialize the library (call once at startup) |
| `btstore_shutdown()` | Shutdown the library (call once at exit) |
| `btstore_open()` | Open or create a database file |
| `btstore_close()` | Close a database |

### Transactions

| Function | Description |
|----------|-------------|
| `btstore_enter()` | Acquire B-tree mutex (required before operations) |
| `btstore_leave()` | Release B-tree mutex |
| `btstore_begin_trans()` | Start a transaction (0=read, 2=write) |
| `btstore_commit()` | Commit the current transaction |
| `btstore_rollback()` | Rollback the current transaction |

### Tables

| Function | Description |
|----------|-------------|
| `btstore_create_table()` | Create a new B-tree (returns root page) |
| `btstore_drop_table()` | Delete a B-tree |
| `btstore_clear_table()` | Delete all records from a table |

### Cursor Operations

| Function | Description |
|----------|-------------|
| `btstore_cursor_size()` | Get size needed to allocate a cursor |
| `btstore_cursor_zero()` | Initialize cursor memory |
| `btstore_cursor_open()` | Open cursor on a table |
| `btstore_cursor_close()` | Close cursor |

### Navigation

| Function | Description |
|----------|-------------|
| `btstore_first()` | Move to first record |
| `btstore_last()` | Move to last record |
| `btstore_next()` | Move to next record |
| `btstore_previous()` | Move to previous record |
| `btstore_move_to()` | Seek to a specific key |
| `btstore_eof()` | Check if cursor is at end |

### Data Access

| Function | Description |
|----------|-------------|
| `btstore_key()` | Get integer key of current record |
| `btstore_payload_size()` | Get size of current record's data |
| `btstore_payload()` | Read data from current record |
| `btstore_insert()` | Insert a new record |
| `btstore_delete()` | Delete current record |

### Configuration

| Function | Description |
|----------|-------------|
| `btstore_set_page_size()` | Set page size (before creating tables) |
| `btstore_get_page_size()` | Get current page size |
| `btstore_set_cache_size()` | Set number of cached pages |
| `btstore_set_auto_vacuum()` | Configure auto-vacuum mode |

## Tests

The test suite validates core functionality:

```bash
make test          # Basic insert/read operations
make test-persist  # Data persistence across close/reopen
make test-delete   # Record deletion and key lookup
make test-wal      # WAL mode transactions
make test-all      # Run all tests
```

## Project Structure

```
btstore/
├── include/
│   └── btstore.h        # Public API header
├── src/
│   ├── btree.c          # B-tree implementation
│   ├── pager.c          # Page management
│   ├── wal.c            # Write-ahead logging
│   ├── pcache.c         # Page cache
│   ├── os_unix.c        # Unix VFS
│   ├── mutex_unix.c     # Unix mutex
│   ├── btstore_stubs.c  # Stubs for unused SQL functions
│   └── ...              # Other SQLite source files
├── test/
│   ├── test_basic.c
│   ├── test_persistence.c
│   ├── test_delete.c
│   └── test_wal.c
├── Makefile
└── README.md
```

## Design Philosophy

BTStore uses 100% unmodified SQLite source code where possible. The approach:

1. **No code modification** - SQLite files are used as-is
2. **Stub functions** - SQL-related functions are stubbed in `btstore_stubs.c`
3. **Inline wrappers** - `btstore.h` provides a clean API via inline functions
4. **Easy updates** - Updating to new SQLite versions requires minimal changes

## Limitations

- Only INTKEY tables (integer keys) are fully supported
- BLOBKEY tables (arbitrary key comparison) require additional implementation
- SQL features (queries, indexes, triggers) are not available
- The `sqlite3_backup` API is stubbed but not fully functional

## License

SQLite is in the public domain. This extraction inherits that license.

## Based On

- SQLite version 3.47.0
- https://sqlite.org/

## See Also

- [SQLite B-tree Documentation](https://sqlite.org/btreemodule.html)
- [SQLite File Format](https://sqlite.org/fileformat.html)
