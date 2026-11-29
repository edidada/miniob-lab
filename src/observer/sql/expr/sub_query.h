/* Copyright (c) 2021 OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
         http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "rc.h"
#include "sql/expr/expression.h"
#include "sql/expr/tuple_cell.h"

class Db;
class Table;
class Tuple;
class SelectStmt;
struct _Condition;
typedef struct _Condition Condition;

// 子查询的求值结果。TupleCell 里的数据指针不能指向扫描出来的记录（记录会被覆盖），
// 所以这里自己持有整型/浮点/字符串的存储。
class OwnedCell
{
public:
  void assign(const TupleCell &src);

  // OwnedCell 被拷贝/移动后（比如 push_back 进 vector），cell 里的指针还指向原来的对象，
  // 这里把指针重新指回自己的存储
  void refresh();

  TupleCell &cell()
  {
    return cell_;
  }
  const TupleCell &cell() const
  {
    return cell_;
  }

private:
  TupleCell cell_;
  int int_value_ = 0;
  float float_value_ = 0;
  std::string char_value_;
};

class SubQueryExpr : public Expression
{
public:
  SubQueryExpr(Db *db, const Selects *selects, const std::unordered_map<std::string, Table *> *outer_tables);
  ~SubQueryExpr() override;

  ExprType type() const override
  {
    return ExprType::SUBQUERY;
  }

  RC get_value(const Tuple &tuple, TupleCell &cell) const override;
  RC contains(const Tuple &tuple, const TupleCell &probe, bool &found) const override;

private:
  RC ensure_statement() const;

  // 以 outer 作为外层元组执行一次子查询，把结果值全部物化到 out
  RC eval_values(const Tuple &outer, std::vector<OwnedCell> &out) const;

  Db *db_ = nullptr;
  const Selects *selects_ = nullptr;
  std::unordered_map<std::string, Table *> outer_tables_;

  mutable SelectStmt *stmt_ = nullptr;
  // get_value 返回的 cell 需要在函数返回后仍然有效
  mutable std::vector<OwnedCell> scalar_storage_;
};

void sub_query_reset_error();
void sub_query_set_error(RC rc);
RC sub_query_error();
