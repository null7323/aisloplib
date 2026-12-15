#pragma once

// ============================================================================
//  ASL/Data/Data.h
//  Data 门类汇总头（对应 System.Data）
//
//    * DataValue.h          —— DataValue / DataType / DataRowState / 数据异常
//    * DataTable.h          —— DataTable / DataColumn / DataRow / DataView /
//                              DataSet / DataRelation / DataTableReader
//    * SqlTypes.h           —— SqlInt32 / SqlString / SqlBoolean …（三值逻辑、默认 NULL）
//    * Common/DbCommon.h    —— DbConnection / DbCommand / DbDataReader /
//                              DbParameter / DbTransaction / DbProviderFactory
//
//  说明
//  --------------------------------------------------------------------------
//  这里实现的是"内存关系数据"这一层：schema、行状态、约束、表达式筛选、
//  以及提供程序契约。真正的数据库驱动（SQLite / Postgres / MySQL）只需继承
//  Common 里的抽象基类，不必修改本模块。
// ============================================================================

#include "DataValue.h"
#include "Common/DbCommon.h"
#include "DataTable.h"
#include "SqlTypes.h"
#include "PropertyGraph.h"
#include "ContentDefinedChunking.h"
