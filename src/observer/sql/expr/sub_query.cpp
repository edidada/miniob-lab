/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
         http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include <cmath>
#include <cstring>

#include "common/log/log.h"
#include "sql/expr/sub_query.h"
#include "sql/expr/tuple.h"
#include "sql/operator/table_scan_operator.h"
#include "sql/stmt/filter_stmt.h"
#include "sql/stmt/select_stmt.h"
#include "storage/common/db.h"
#include "storage/common/table.h"

// 子查询里的求值错误（比如标量子查询返回多行）不会让外层语句静默过滤掉一行，
// 而是要让整条语句返回 FAILURE，所以用一个线程内的标记位把它带出去。
static thread_local RC g_sub_query_error = RC::SUCCESS;

void sub_query_reset_error()
{
  g_sub_query_error = RC::SUCCESS;
}

void sub_query_set_error(RC rc)
{
  if (rc != RC::SUCCESS) {
    g_sub_query_error = rc;
  }
}

RC sub_query_error()
{
  return g_sub_query_error;
}

void OwnedCell::assign(const TupleCell &src)
{
  cell_.set_type(src.attr_type());
  cell_.set_null(src.is_null());
  cell_.set_len(src.len());
  if (src.data() == nullptr) {
    cell_.set_data(static_cast<char *>(nullptr));
    return;
  }

  switch (src.attr_type()) {
  case INTS:
  case DATES: {
    int_value_ = *reinterpret_cast<const int *>(src.data());
    cell_.set_data(reinterpret_cast<char *>(&int_value_));
  } break;
  case FLOATS: {
    float_value_ = *reinterpret_cast<const float *>(src.data());
    cell_.set_data(reinterpret_cast<char *>(&float_value_));
  } break;
  case CHARS: {
    int len = src.len();
    if (len <= 0) {
      len = static_cast<int>(strlen(src.data()));
    }
    char_value_.assign(src.data(), len);
    cell_.set_data(char_value_.empty() ? const_cast<char *>("") : &char_value_[0]);
    cell_.set_len(static_cast<int>(char_value_.size()));
  } break;
  default: {
    cell_.set_data(const_cast<char *>(src.data()));
  } break;
  }
}

void OwnedCell::refresh()
{
  if (cell_.data() == nullptr) {
    return;
  }
  switch (cell_.attr_type()) {
  case INTS:
  case DATES: {
    cell_.set_data(reinterpret_cast<char *>(&int_value_));
  } break;
  case FLOATS: {
    cell_.set_data(reinterpret_cast<char *>(&float_value_));
  } break;
  case CHARS: {
    cell_.set_data(char_value_.empty() ? const_cast<char *>("") : &char_value_[0]);
  } break;
  default:
    break;
  }
}

static bool compare_cells(const TupleCell &left, const TupleCell &right, CompOp comp)
{
  if (left.is_null() || right.is_null()) {
    return false;
  }
  const int compare = left.compare(right);
  switch (comp) {
  case EQUAL_TO: return compare == 0;
  case LESS_EQUAL: return compare <= 0;
  case NOT_EQUAL: return compare != 0;
  case LESS_THAN: return compare < 0;
  case GREAT_EQUAL: return compare >= 0;
  case GREAT_THAN: return compare > 0;
  default: return false;
  }
}

static RC eval_filter(const Tuple &tuple, FilterStmt *filter_stmt, bool &passed)
{
  passed = true;
  if (filter_stmt == nullptr) {
    return RC::SUCCESS;
  }

  for (const FilterUnit *filter_unit : filter_stmt->filter_units()) {
    Expression *left_expr = filter_unit->left();
    Expression *right_expr = filter_unit->right();
    const CompOp comp = filter_unit->comp();
    TupleCell left_cell;
    TupleCell right_cell;

    if (comp == IS_NULL || comp == IS_NOT_NULL) {
      RC rc = left_expr->get_value(tuple, left_cell);
      if (rc != RC::SUCCESS) {
        return rc;
      }
      if (left_cell.is_null() != (comp == IS_NULL)) {
        passed = false;
        return RC::SUCCESS;
      }
      continue;
    }

    if (comp == IN_OP || comp == NOT_IN_OP) {
      RC rc = left_expr->get_value(tuple, left_cell);
      if (rc != RC::SUCCESS) {
        return rc;
      }
      bool found = false;
      rc = right_expr->contains(tuple, left_cell, found);
      if (rc != RC::SUCCESS) {
        return rc;
      }
      const bool matched = (comp == IN_OP) ? found : !found;
      if (!matched) {
        passed = false;
        return RC::SUCCESS;
      }
      continue;
    }

    RC rc = left_expr->get_value(tuple, left_cell);
    if (rc != RC::SUCCESS) {
      return rc;
    }
    rc = right_expr->get_value(tuple, right_cell);
    if (rc != RC::SUCCESS) {
      return rc;
    }
    if (left_cell.is_null() || right_cell.is_null()) {
      passed = false;
      return RC::SUCCESS;
    }
    if (!compare_cells(left_cell, right_cell, comp)) {
      passed = false;
      return RC::SUCCESS;
    }
  }
  return RC::SUCCESS;
}

SubQueryExpr::SubQueryExpr(
    Db *db, const Selects *selects, const std::unordered_map<std::string, Table *> *outer_tables)
    : db_(db), selects_(selects)
{
  if (outer_tables != nullptr) {
    outer_tables_ = *outer_tables;
  }
}

SubQueryExpr::~SubQueryExpr()
{
  // selects_ 和 stmt_ 都由解析/执行阶段的生命周期管理，这里不释放
}

RC SubQueryExpr::ensure_statement() const
{
  if (stmt_ != nullptr) {
    return RC::SUCCESS;
  }
  if (selects_ == nullptr || db_ == nullptr) {
    LOG_WARN("invalid sub query");
    return RC::INVALID_ARGUMENT;
  }
  Stmt *stmt = nullptr;
  RC rc = SelectStmt::create(db_, *selects_, stmt, &outer_tables_);
  if (rc != RC::SUCCESS) {
    LOG_WARN("failed to create select stmt for sub query");
    return rc;
  }
  stmt_ = static_cast<SelectStmt *>(stmt);
  return RC::SUCCESS;
}

RC SubQueryExpr::eval_values(const Tuple &outer, std::vector<OwnedCell> &out) const
{
  out.clear();

  RC rc = ensure_statement();
  if (rc != RC::SUCCESS) {
    return rc;
  }

  const std::vector<Table *> &tables = stmt_->tables();
  if (tables.size() != 1) {
    LOG_WARN("sub query supports only one table now. table num=%d", static_cast<int>(tables.size()));
    return RC::INVALID_ARGUMENT;
  }
  if (stmt_->select_items().empty()) {
    LOG_WARN("sub query without select items");
    return RC::INVALID_ARGUMENT;
  }
  if (!stmt_->group_by_fields().empty() || !stmt_->order_by_fields().empty()) {
    LOG_WARN("sub query does not support group by / order by");
    return RC::INVALID_ARGUMENT;
  }

  const SelectStmt::SelectItem &item = stmt_->select_items()[0];
  const bool has_aggregate = stmt_->has_aggregate();
  FilterStmt *filter_stmt = stmt_->filter_stmt();

  TableScanOperator scan(tables[0]);
  rc = scan.open();
  if (rc != RC::SUCCESS) {
    LOG_WARN("failed to open table scan for sub query");
    return rc;
  }

  long count = 0;
  long agg_rows = 0;
  double numeric_sum = 0;
  bool all_int = true;
  bool agg_inited = false;
  OwnedCell agg_value;
  RC error_rc = RC::SUCCESS;

  while ((rc = scan.next()) == RC::SUCCESS) {
    RowTuple *row = static_cast<RowTuple *>(scan.current_tuple());
    std::vector<const Tuple *> children;
    children.push_back(&outer);
    children.push_back(row);
    JoinedTuple joined;
    joined.set_tuples(children);

    bool passed = false;
    rc = eval_filter(joined, filter_stmt, passed);
    if (rc != RC::SUCCESS) {
      error_rc = rc;
      break;
    }
    if (!passed) {
      continue;
    }


    if (!has_aggregate) {
      TupleCell cell;
      if (item.expr != nullptr) {
        rc = item.expr->get_value(joined, cell);
      } else if (item.field != nullptr) {
        FieldExpr field_expr(item.table, item.field);
        rc = field_expr.get_value(joined, cell);
      } else {
        rc = RC::INVALID_ARGUMENT;
      }
      if (rc != RC::SUCCESS) {
        error_rc = rc;
        break;
      }
      out.push_back(OwnedCell());
      out.back().assign(cell);
      continue;
    }

    // 聚合函数
    TupleCell cell;
    bool cell_null = false;
    if (item.agg == AGG_COUNT) {
      if (item.field == nullptr) {
        count++;
      } else {
        FieldExpr field_expr(item.table, item.field);
        rc = field_expr.get_value(joined, cell);
        if (rc != RC::SUCCESS) {
          error_rc = rc;
          break;
        }
        if (!cell.is_null()) {
          count++;
        }
      }
      continue;
    }

    if (item.field == nullptr) {
      error_rc = RC::INVALID_ARGUMENT;
      break;
    }
    FieldExpr field_expr(item.table, item.field);
    rc = field_expr.get_value(joined, cell);
    if (rc != RC::SUCCESS) {
      error_rc = rc;
      break;
    }
    cell_null = cell.is_null();
    if (cell_null) {
      continue;
    }

    switch (item.agg) {
    case AGG_MIN:
    case AGG_MAX: {
      if (!agg_inited) {
        agg_value.assign(cell);
        agg_inited = true;
      } else {
        const int compare = agg_value.cell().compare(cell);
        if ((item.agg == AGG_MIN && compare > 0) || (item.agg == AGG_MAX && compare < 0)) {
          agg_value.assign(cell);
        }
      }
    } break;
    case AGG_SUM:
    case AGG_AVG: {
      double value = 0;
      if (cell.attr_type() == INTS) {
        value = *reinterpret_cast<const int *>(cell.data());
      } else if (cell.attr_type() == FLOATS) {
        value = *reinterpret_cast<const float *>(cell.data());
        all_int = false;
      } else {
        error_rc = RC::INVALID_ARGUMENT;
      }
      numeric_sum += value;
      agg_rows++;
      agg_inited = true;
    } break;
    default: {
      error_rc = RC::INVALID_ARGUMENT;
    } break;
    }
    if (error_rc != RC::SUCCESS) {
      break;
    }
  }

  scan.close();

  if (error_rc != RC::SUCCESS) {
    return error_rc;
  }
  if (rc != RC::RECORD_EOF) {
    LOG_WARN("failed to scan records for sub query. rc=%s", strrc(rc));
    return rc;
  }

  for (OwnedCell &owned : out) {
    owned.refresh();
  }

  if (!has_aggregate) {
    return RC::SUCCESS;
  }

  OwnedCell result;
  TupleCell result_cell;
  switch (item.agg) {
  case AGG_COUNT: {
    TupleCell count_cell;
    OwnedCell count_owned;
    int value = static_cast<int>(count);
    count_owned.assign(TupleCell(INTS, reinterpret_cast<char *>(&value)));
    result_cell = count_owned.cell();
    result.assign(result_cell);
  } break;
  case AGG_MIN:
  case AGG_MAX: {
    if (!agg_inited) {
      TupleCell null_cell;
      null_cell.set_null(true);
      result.assign(null_cell);
    } else {
      result = agg_value;
    }
  } break;
  case AGG_SUM: {
    if (!agg_inited) {
      result.assign(TupleCell(INTS, nullptr));
      result.cell().set_null(true);
    } else if (all_int) {
      int value = static_cast<int>(numeric_sum);
      result.assign(TupleCell(INTS, reinterpret_cast<char *>(&value)));
    } else {
      float value = static_cast<float>(numeric_sum);
      result.assign(TupleCell(FLOATS, reinterpret_cast<char *>(&value)));
    }
  } break;
  case AGG_AVG: {
    if (!agg_inited) {
      result.assign(TupleCell(FLOATS, nullptr));
      result.cell().set_null(true);
    } else {
      const double avg = numeric_sum / static_cast<double>(agg_rows);
      const long long scaled = static_cast<long long>(avg * 100 + (avg >= 0 ? 0.5 : -0.5));
      float value = static_cast<float>(scaled / 100.0);
      result.assign(TupleCell(FLOATS, reinterpret_cast<char *>(&value)));
    }
  } break;
  default: {
    return RC::INVALID_ARGUMENT;
  }
  }

  out.push_back(result);
  for (OwnedCell &owned : out) {
    owned.refresh();
  }
  return RC::SUCCESS;
}

RC SubQueryExpr::get_value(const Tuple &tuple, TupleCell &cell) const
{
  scalar_storage_.clear();

  RC rc = eval_values(tuple, scalar_storage_);
  if (rc != RC::SUCCESS) {
    sub_query_set_error(rc);
    return rc;
  }

  if (scalar_storage_.empty()) {
    TupleCell null_cell;
    null_cell.set_null(true);
    cell = null_cell;
    return RC::SUCCESS;
  }
  if (scalar_storage_.size() > 1) {
    LOG_WARN("scalar sub query returns more than one row. num=%d", static_cast<int>(scalar_storage_.size()));
    sub_query_set_error(RC::INVALID_ARGUMENT);
    return RC::INVALID_ARGUMENT;
  }

  cell = scalar_storage_[0].cell();
  return RC::SUCCESS;
}

RC SubQueryExpr::contains(const Tuple &tuple, const TupleCell &probe, bool &found) const
{
  found = false;
  std::vector<OwnedCell> values;
  RC rc = eval_values(tuple, values);
  if (rc != RC::SUCCESS) {
    sub_query_set_error(rc);
    return rc;
  }
  for (const OwnedCell &value : values) {
    if (value.cell().is_null()) {
      continue;
    }
    if (probe.compare(value.cell()) == 0) {
      found = true;
      break;
    }
  }
  return RC::SUCCESS;
}
