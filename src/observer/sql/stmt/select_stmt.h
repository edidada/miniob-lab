/* Copyright (c) 2021 Xie Meiyi(xiemeiyi@hust.edu.cn) and OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
         http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

//
// Created by Wangyunlai on 2022/6/5.
//

#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "rc.h"
#include "sql/stmt/stmt.h"
#include "storage/common/field.h"

class FieldMeta;
class Expression;
class FilterStmt;
class Db;
class Table;

class SelectStmt : public Stmt
{
public:

  SelectStmt() = default;
  ~SelectStmt() override;

  StmtType type() const override { return StmtType::SELECT; }
public:
  // outer_tables 非空时，子查询里可以引用外层查询的字段（相关子查询）
  static RC create(Db *db, const Selects &select_sql, Stmt *&stmt,
      const std::unordered_map<std::string, Table *> *outer_tables = nullptr);

public:
  struct OrderByField
  {
    const Table *table = nullptr;
    const FieldMeta *field = nullptr;
    bool asc = true;
  };

  struct SelectItem
  {
    int agg = 0;                   // AggType, 0 for a plain field
    const Table *table = nullptr;  // null for count(*)
    const FieldMeta *field = nullptr;
    Expression *expr = nullptr;    // 非空时该列是表达式（由 ProjectOperator 接管所有权）
    std::string alias;
  };

  const std::vector<Table *> &tables() const { return tables_; }
  const std::vector<Field> &query_fields() const { return query_fields_; }
  const std::vector<OrderByField> &order_by_fields() const { return order_by_fields_; }
  const std::vector<SelectItem> &select_items() const { return select_items_; }
  const std::vector<Field> &group_by_fields() const { return group_by_fields_; }
  bool has_aggregate() const { return has_aggregate_; }
  FilterStmt *filter_stmt() const { return filter_stmt_; }

private:
  std::vector<Field> query_fields_;
  std::vector<Table *> tables_;
  std::vector<OrderByField> order_by_fields_;
  std::vector<SelectItem> select_items_;
  std::vector<Field> group_by_fields_;
  bool has_aggregate_ = false;
  FilterStmt *filter_stmt_ = nullptr;
};

