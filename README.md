# mini-aries

A small transactional storage engine in C that recovers from crashes using the ARIES algorithm. It uses only POSIX I/O and has no external dependencies.

> **Status:** in development. This README describes the finished v1.

## What it does

The database is a file of fixed-size pages, each holding one 64-bit integer. Transactions change pages, and every change is written to a log first. After a crash, recovery uses the log to restore every committed change and remove every uncommitted one.

## Build and run

Requires a C11 compiler, GNU Make and a POSIX system.

```sh
make                # build the driver
./build/mini-aries  # run the driver
make test           # build and run all tests
make test_wal       # build and run one test
make lib            # build only the engine
make clean          # remove build output
```

## Architecture

| Module | Responsibility |
| --- | --- |
| `disk` | Reads, writes and syncs pages in `db.data` |
| `wal` | Appends, flushes and reads log records in `db.wal` |
| `buffer_pool` | Caches pages in memory, tracks dirty pages and evicts them |
| `tx` | Begins, writes, commits and aborts transactions |
| `recovery` | Runs Analysis, Redo and Undo after a crash |
| `main` | Runs crash scenarios and prints the log and pages |

### Files on disk

- **`db.data`**: 4096-byte pages. Each has a `page_id`, a `page_lsn` and an `int64_t` value.
- **`db.wal`**: fixed-size log records. Each has `lsn`, `tx_id`, `prev_lsn`, `undo_next_lsn`, `type`, `page_id`, `before_val` and `after_val`.

A log sequence number (LSN) is a record's position in the log, counting from 1. A page's `page_lsn` is the last record applied to it.

| Record | Meaning |
| --- | --- |
| `UPDATE` | A page changed from `before_val` to `after_val` |
| `COMMIT` | The transaction is committed |
| `ABORT` | The transaction is fully rolled back |
| `CLR` | Compensation log record: one `UPDATE` has been undone |

## Guarantees

- **Write-ahead logging:** a dirty page is saved only after the log is flushed up to its `page_lsn`.
- **Steal:** a page with uncommitted changes may be saved to disk.
- **No-force:** commit flushes the log, not the data pages.
- **One writer per page:** a page changed by an unfinished transaction cannot be changed by another.

## Recovery

1. **Analysis** scans the log forward to find unfinished transactions and pages that may be out of date on disk.
2. **Redo** scans forward again and reapplies each `UPDATE` and `CLR` whose LSN is newer than the page's `page_lsn`.
3. **Undo** rolls back unfinished transactions in descending LSN order and logs a `CLR` for each restored value. Existing `CLR`s are never undone, so a crash during recovery is safe.

## Tests

| Test | Covers |
| --- | --- |
| `test_wal` | Log records survive a reopen and stay in LSN order |
| `test_recovery` | Committed but unsaved changes are redone; uncommitted but saved changes are undone |
| `test_double_crash` | Recovery completes after a second crash in the middle of Undo |

Crashes are simulated by a child process that calls `_exit` without cleaning up. The parent then reopens the files and runs recovery.

## Limitations

- Single-threaded, with fixed-capacity tables.
- No SQL, indexes or variable-length data.
- The log is never truncated, and recovery always reads it from the start.
- Half-written log records and pages are not detected.
- Tests simulate a process crash, not a power failure.
