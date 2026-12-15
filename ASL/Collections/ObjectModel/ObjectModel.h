#pragma once

// ============================================================================
//  ASL/Collections/ObjectModel/ObjectModel.h
//  对象模型集合汇总头（对应 System.Collections.ObjectModel）
//
//    * ReadOnlyCollection.h   —— ReadOnlyCollection<T>
//    * ObservableCollection.h —— ObservableCollection<T>（变化通知）
//    * KeyedCollection.h      —— KeyedCollection<TKey,TItem>（顺序 + 键索引）
//
//  说明
//  --------------------------------------------------------------------------
//  与 .NET 的差异都在各自文件头里写明：只读集合是"拷贝而非包装"，
//  可观察集合用 Delegate 订阅而不是 INotifyPropertyChanged。
// ============================================================================

#include "KeyedCollection.h"
#include "ObservableCollection.h"
#include "ReadOnlyCollection.h"
