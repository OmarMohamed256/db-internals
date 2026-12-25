# Root Makefile for AetherDB / DBMS Internals Engine
# Builds and tests each module. server/ is unfinished and not part of test-all.

.PHONY: all test test-all test-storage test-btree test-exec test-opt test-concurrency test-recovery clean help

# Default target: run the full test suite
all: test-all

test: test-all

test-storage:
	$(MAKE) -C storage test

test-btree:
	$(MAKE) -C btree test

test-exec:
	$(MAKE) -C execution test

test-opt:
	$(MAKE) -C optimizer test

test-concurrency:
	$(MAKE) -C concurrency test

test-recovery:
	$(MAKE) -C recovery test

test-server:
	$(MAKE) -C server test

cli:
	$(MAKE) -C server cli

server:
	$(MAKE) -C server server

test-all: test-storage test-btree test-exec test-opt test-concurrency test-recovery

clean:
	$(MAKE) -C storage clean
	$(MAKE) -C btree clean
	$(MAKE) -C execution clean
	$(MAKE) -C optimizer clean
	$(MAKE) -C concurrency clean
	$(MAKE) -C recovery clean
	$(MAKE) -C server clean
	rm -f *.db *.wal *.meta *.log

help:
	@echo "================================================================="
	@echo "AetherDB: a personal database learning project (C++17)"
	@echo "================================================================="
	@echo "Available targets:"
	@echo "  make test-all         - Run the six test suites below with AddressSanitizer"
	@echo "  make test-storage     - Table heap, slotted pages and page guards"
	@echo "  make test-btree       - B+ tree, plus in-memory prototypes"
	@echo "  make test-exec        - Scans, filter, limit and joins"
	@echo "  make test-opt         - Cost model, filter pushdown and join ordering"
	@echo "  make test-concurrency - MVCC snapshot visibility and write conflicts"
	@echo "  make test-recovery    - Write-ahead log and ARIES-style recovery"
	@echo "  make test-server      - Unfinished SQL server; currently fails, not in test-all"
	@echo "  make clean            - Remove all compiled binaries and test database files"
	@echo "================================================================="
