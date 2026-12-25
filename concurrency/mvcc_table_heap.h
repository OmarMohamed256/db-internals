#pragma once

#include "../storage/page_guard.h"
#include "../storage/rid.h"
#include "../storage/table_heap.h"
#include "../storage/table_page.h"
#include "../storage/user_row.h"
#include "snapshot.h"
#include "transaction.h"
#include "transaction_manager.h"
#include "../storage/page_guard.h"
#include "../storage/table_page.h"

/**
 * MVCCTableHeap coordinates multi-version reads, inserts, updates, and deletes
 * on top of a physical TableHeap under Snapshot Isolation.
 */
class MVCCTableHeap {
public:
  MVCCTableHeap(TableHeap *table_heap, TransactionManager *txn_mgr)
      : table_heap_(table_heap), txn_mgr_(txn_mgr) {}

  /**
   * Inserts a new tuple version under the given transaction.
   * Sets version.xmin = txn->GetTxnId(), version.xmax = 0.
   */
  bool Insert(Transaction *txn, const UserRow &row, RID *out_rid) {
    if (txn == nullptr || txn->GetState() != TxnState::IN_PROGRESS) {
      return false;
    }
    UserRow version = row;
    version.xmin = txn->GetTxnId();
    version.xmax = 0;
    version.is_deleted = false;
    return table_heap_->InsertTuple(version, out_rid);
  }

  /**
   * Reads a tuple by RID, returning true only if visible under txn's snapshot.
   */
  bool GetTuple(Transaction *txn, const RID &rid, UserRow *out_row) {
    if (table_heap_->GetTuple(rid, out_row)) {
      bool visible = txn->GetSnapshot().IsVisible(
          *out_row, txn->GetTxnId(),
          [this](txn_id_t id) { return txn_mgr_->GetTxnState(id); });
      return visible;
    }
    return false;
  }

  /**
   * Updates a tuple by claiming the old version (setting its xmax) and
   * inserting a new version with xmin = txn->GetTxnId().
   * Returns false on a write-write conflict. If the insert fails after the
   * claim, it also returns false; the caller must abort txn, which releases
   * the claim.
   */
  bool Update(Transaction *txn, const RID &old_rid, const UserRow &new_row,
              RID *out_new_rid) {
    if (!ClaimVersion(txn, old_rid)) {
      return false;
    }
    // The page latch is released by now. InsertTuple takes the heap lock and
    // then a page latch, so holding one here could deadlock.
    UserRow new_version = new_row;
    new_version.xmin = txn->GetTxnId();
    new_version.xmax = 0;
    new_version.is_deleted = false;
    return table_heap_->InsertTuple(new_version, out_new_rid);
  }

  /**
   * Logically deletes a tuple version by setting its xmax.
   * Returns false on a write-write conflict.
   */
  bool Delete(Transaction *txn, const RID &rid) {
    return ClaimVersion(txn, rid);
  }

  inline TableHeap *GetTableHeap() { return table_heap_; }
  inline TransactionManager *GetTransactionManager() { return txn_mgr_; }

private:
  /**
   * Sets xmax on a version if no other live transaction has claimed it.
   * The check and the write happen under one page write latch, so only one of
   * several competing transactions can succeed. A version already claimed by
   * txn itself is rejected too: it has been replaced or deleted.
   */
  bool ClaimVersion(Transaction *txn, const RID &rid) {
    if (txn == nullptr || txn->GetState() != TxnState::IN_PROGRESS) {
      return false;
    }
    WritePageGuard guard = FetchPageWrite(table_heap_->GetBPM(), rid.page_id);
    if (!guard.IsValid()) {
      return false;
    }
    auto *page = guard.AsMut<TablePage>();
    UserRow row;
    if (!page->GetTuple(rid.slot_num, &row)) {
      return false;
    }
    if (row.xmax != 0 &&
        txn_mgr_->GetTxnState(row.xmax) != TxnState::ABORTED) {
      return false;
    }
    row.xmax = txn->GetTxnId();
    return page->UpdateTuple(rid.slot_num, row);
  }

  TableHeap *table_heap_{nullptr};
  TransactionManager *txn_mgr_{nullptr};
};
