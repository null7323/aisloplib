#pragma once

// ============================================================================
//  ASL/Collections/Concurrent/Concurrent.h
//  并发集合子命名空间汇总头（对应 System.Collections.Concurrent）
//
//    * ConcurrentDictionary.h —— 分段锁并发字典
//    * ConcurrentStack.h      —— 并发栈（LIFO）
//    * ConcurrentBag.h        —— 无序并发袋
//    * BlockingCollection.h   —— 阻塞式生产者/消费者集合
//    * SpscRingBuffer.h       —— 无锁 SPSC 环形缓冲（缓存行对齐，第 139 轮）
//    * ConcurrentQueue        —— 别名，指向 Threading::ConcurrentQueue
//                                （阻塞式 FIFO，多生产者多消费者）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    ConcurrentDictionary<TKey,TValue> → ConcurrentDictionary
//    ConcurrentStack<T>                → ConcurrentStack
//    ConcurrentBag<T>                  → ConcurrentBag
//    BlockingCollection<T>             → BlockingCollection
//    ConcurrentQueue<T>                → ConcurrentQueue（别名）
//    SpscRingBuffer<T>                 → 无直接对应（Channel 的无分配快路径近似）
// ============================================================================

#include "../../Threading/ConcurrentQueue.h"
#include "BlockingCollection.h"
#include "ConcurrentBag.h"
#include "ConcurrentDictionary.h"
#include "ConcurrentStack.h"
#include "SpscRingBuffer.h"

namespace ASL::Collections::Concurrent
{
    /// <summary>System.Collections.Concurrent.ConcurrentQueue 的等价物</summary>
    template <typename T>
    using ConcurrentQueue = Threading::ConcurrentQueue<T>;
}  // namespace ASL::Collections::Concurrent
