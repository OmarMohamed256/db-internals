# AetherDB

A personal learning project: the main parts of a disk-based relational database,
written from scratch in C++17. It is based on CMU 15-445 and the ARIES and System R
papers. Each module works and is tested mostly on its own. They are not joined into
a complete database, and this is not meant for real data.

## What works

Each item is covered by a test in `make test-all` unless noted.

- **Buffer pool** (`buffer_pool/`): page cache with pin counts and LRU-K style
  eviction (K fixed at 2). Reads and writes use `io_uring` with `O_DIRECT`. Its own
  tests are in `main.cpp` and are run separately (see below).
- **Storage** (`storage/`): 4 KB slotted pages, a table heap of linked pages,
  tombstones with slot reuse, and RAII page guards that unlatch and unpin.
- **B+ tree** (`btree/`): insert, lookup, delete, splits, merges, borrowing from
  siblings, and forward range scans. Writers first try latching only the leaf, then
  retry with write latches from the root if the leaf may split or underflow.
  Tested with 8 concurrent readers.
- **Execution** (`execution/`): pull-based (Volcano) sequential scan, index scan,
  filter, limit, nested loop join and in-memory hash join.
- **Optimizer** (`optimizer/`): cost-based choice between sequential and index scan,
  filter pushdown below a join, and left-deep join ordering by dynamic programming.
- **MVCC** (`concurrency/`): `xmin`/`xmax` row versions, snapshot visibility rules,
  and rejection of a second update to a row that another transaction changed.
- **Recovery** (`recovery/`): binary write-ahead log, group commit, checkpoint
  records, and ARIES-style analysis, redo and undo. Tests drop all in-memory state
  without flushing pages, then recover from the log.

## Known limitations

**Not connected**
- The table heap, B+ tree and MVCC code never write to the log. The recovery tests
  write log records by hand and pass in the checkpoint's transaction and page tables.
- The buffer pool does not check the log before evicting a dirty page. The
  write-ahead rule is only shown as an LSN comparison in a test.
- The optimizer produces plan trees that the execution engine cannot run.
- `server/` is **unfinished**. The SQL parser recognizes no commands, and session
  commands, including `COMMIT`, are stubs that never call the log manager. The TCP
  server does not accept connections. `make test-server` fails, so it is not part of
  `make test-all`.

**Concurrency**
- There is no lock manager, two-phase locking or deadlock detection.
- Concurrent B+ tree writes are not safe. Concurrent deletes crash, because merges
  and borrowing change sibling pages without latching them. The reader/writer test
  avoids this by putting one lock around the whole tree.
- MVCC tests are single-threaded. The update conflict check and the write are
  separate steps, so two threads updating the same row can both succeed.
- The `io_uring` ring has no lock, so concurrent cache misses are not safe.

**Recovery**
- Recovering twice can bring back a rolled-back insert: LSNs restart at 1 when the
  log is reopened, and undoing an insert logs an empty row image.
- Data page writes are not followed by `fsync`.
- No test kills a real process. Crashes are simulated inside the test program.

**Missing or simplified**
- Rows have fixed C++ types (`UserRow`, `OrderRow`). There is no catalog.
- There are no aggregation, sort or update operators.
- Join ordering only considers hash joins.
- Old MVCC row versions are never cleaned up.
- The B+ tree root page id is not saved, so an index cannot be reopened.
- B+ tree tests 9 to 12 (B-link splits, ghost records, leaf logging, split repair)
  are prototypes. They test structs defined in the test file, not the B+ tree.

## Group commit measurement

`cd recovery && make test2` runs 16 threads that each append and flush 500 commit
records, with no table writes. Seven runs gave 9,900 to 13,500 commits per second
and about 8 commits per `fdatasync`. This was an AddressSanitizer build on an Intel
i7-14700HX with a WD Blue SN5000 NVMe SSD, btrfs, Linux 7.2.

## Layout

```text
buffer_pool/   page cache, LRU-K replacer, io_uring disk I/O
storage/       slotted pages, table heap, page guards
btree/         B+ tree index
execution/     scan, filter, limit and join operators
optimizer/     statistics, cost model, join ordering
concurrency/   transactions, snapshots, MVCC table heap
recovery/      write-ahead log and recovery
server/        SQL server and CLI (unfinished)
```

## Build and test

Needs Linux with `io_uring`, a C++17 compiler, make and liburing
(`liburing-dev` on Debian/Ubuntu, `liburing-devel` on Fedora).

```bash
make test-all    # six suites, built with AddressSanitizer
make test-btree  # one suite; see `make help` for the rest
make clean
```

Buffer pool tests:

```bash
cd buffer_pool
g++ -std=c++17 -g -fsanitize=address main.cpp async_disk_manager.cpp \
    buffer_pool_manager.cpp io_uring_manager.cpp lru_k_replacer.cpp \
    -o buffer_pool_test -luring -pthread && ./buffer_pool_test
```
