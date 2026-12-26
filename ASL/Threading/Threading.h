#pragma once

// ============================================================================
//  ASL/Threading/Threading.h
//  并发模块汇总头
//
//    * Thread.h            —— 线程封装（Start / Join(超时) / IsAlive）
//    * Synchronization.h   —— Mutex / RecursiveMutex / SpinLock / LockGuard /
//                             ConditionVariable / Semaphore / 事件 / ReadWriteLock
//    * Task.h              —— 异步结果句柄 Task<T>
//    * ConcurrentQueue.h   —— 多生产者多消费者阻塞队列
//    * ThreadPool.h        —— 固定线程数任务池 + ParallelFor
//    * Parallel.h          —— 数据并行 For / ForEach / Invoke（支持 Break/Stop/取消）
//    * Interlocked.h       —— 原子操作（atomic_ref 适配）
//    * SpinLock.h          —— SpinWait 分级退避 + SpinLock（持有者跟踪、
//                             LockRecursionException / 超时 TryEnter）
//    * Slim.h              —— WaitHandle / EventWaitHandle / ManualResetEventSlim /
//                             SemaphoreSlim / Monitor / ReaderWriterLockSlim
//    * Context.h           —— ThreadLocal<T> / AsyncLocal<T> / SynchronizationContext
//    * Lock.h              —— 可重入作用域锁（对应 .NET 9 的 System.Threading.Lock）
//    * CountdownEvent.h    —— 倒计数事件
//    * Barrier.h           —— 多阶段同步屏障
//    * TaskExtensions.h    —— TaskCompletionSource / ValueTask / Run / Delay /
//                             WhenAll / WhenAny / WhenEach
//    * RateLimiting.h      —— ConcurrencyLimiter / TokenBucket / FixedWindow /
//                             SlidingWindow（含排队与取消）
//    * CancellationToken.h —— 协作式取消（CancellationToken / Source）
//    * AsyncEnumerable.h    —— 协程异步（co_await Task / AsyncTask / AsyncEnumerable /
//                             AsyncDisposable），对应 IAsyncEnumerable
// ============================================================================

#include "Thread.h"
#include "Synchronization.h"
#include "SpinLock.h"
#include "Slim.h"
#include "Context.h"
#include "Task.h"
#include "ConcurrentQueue.h"
#include "ThreadPool.h"
#include "Parallel.h"
#include "Interlocked.h"
#include "Lock.h"
#include "CountdownEvent.h"
#include "Barrier.h"
#include "TaskExtensions.h"
#include "Tasks/Dataflow/Dataflow.h"
#include "RateLimiting.h"
#include "CancellationToken.h"
#include "AsyncEnumerable.h"
#include "TokenBucketLimiter.h"
#include "CountingSemaphore.h"
#include "RateLimitedQueue.h"
#include "SyncBitsPerfKernels.h"
