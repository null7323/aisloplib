#pragma once

//   MemoryExtensions —— Span 上的查找 / 比较 / 折叠（对应 System.MemoryExtensions）
// ============================================================================
//  ASL/Buffers/Buffers.h
//  Buffers 门类汇总头（对应 System.Buffers）
//
//    * ArrayPool.h             —— ArrayPool<T, Allocator>（2 的幂分桶共享池）
//    * MemoryPool.h            —— IMemoryOwner<T> / MemoryPool<T, Allocator>
//    * ArrayPoolBufferWriter.h —— 基于池的可增长写入缓冲（透传 Allocator）
//    * OperationStatus.h       —— Done / DestinationTooSmall / NeedMoreData / InvalidData
//    * Sequence.h              —— ReadOnlySequence<T> / SequenceReader<T>（多段只读序列）
//    * ArrayBufferWriter.h     —— 自持数组的可增长写入缓冲（Clear 后复用容量）
//    * SearchValues.h          —— 预计算的多值查找表（256 位位图，与候选数无关）
//    * Binary/                 —— BinaryPrimitives（字节序读写）
//    * Text/                   —— Base64 / Utf8Formatter / Utf8Parser
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Buffers.ArrayPool<T>       → Buffers::ArrayPool<T, Allocator = DefaultAllocator<T>>
//    System.Buffers.MemoryPool<T>      → Buffers::MemoryPool<T, Allocator = DefaultAllocator<T>>
//    System.Buffers.IMemoryOwner<T>    → Buffers::IMemoryOwner<T>
//    System.Buffers.IBufferWriter<T>   → Buffers::ArrayPoolBufferWriter<T, Allocator = DefaultAllocator<T>>
//
//  比 .NET 多出来的那个模板参数是分配器：.NET 的池只能从 GC 堆拿内存，
//  这里可以换成 Memory::PoolAllocator / ArenaAllocator / 自己的分配器，
//  写法与容器完全一致（只写类型，不传对象）。
// ============================================================================

#include "ArrayPool.h"
#include "MemoryExtensions.h"
#include "OperationStatus.h"
#include "Sequence.h"
#include "ArrayBufferWriter.h"
#include "SearchValues.h"
#include "Binary/Binary.h"
#include "Text/Text.h"
#include "ArrayPoolBufferWriter.h"
#include "MemoryPool.h"
#include "VariableLength.h"
#include "ScopedBuffer.h"
