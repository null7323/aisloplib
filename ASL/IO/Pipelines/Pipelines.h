#pragma once

// ============================================================================
//  ASL/IO/Pipelines/Pipelines.h
//  管道缓冲子命名空间汇总头
//
//    * Pipe.h —— Pipe / PipeReader / PipeWriter / ReadResult / FlushResult /
//                ReadOnlySequence / SequencePosition / PipeOptions，
//                以及 PipeReadStream / PipeWriteStream 两个 Stream 适配器
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.IO.Pipelines.Pipe           → Pipe
//    System.IO.Pipelines.PipeReader     → PipeReader
//    System.IO.Pipelines.PipeWriter     → PipeWriter
//    System.IO.Pipelines.ReadResult     → ReadResult
//    System.Buffers.ReadOnlySequence<T> → ReadOnlySequence（连续内存简化版）
// ============================================================================

#include "Pipe.h"
