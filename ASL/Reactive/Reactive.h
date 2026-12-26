#pragma once

// ============================================================================
//  ASL/Reactive/Reactive.h
//  Reactive 门类汇总头（对应 System.Reactive 的常用子集）
//
//    * Observable.h —— IObservable / IObserver / Subscription /
//                      Subject / BehaviorSubject / AnonymousObservable /
//                      Observable::Create / Subscribe / Select / Where / Take / FromList
//    * Operators.h  —— Skip / Distinct / Scan / Count / First / Last / Buffer /
//                      Merge / Zip / CombineLatest / Concat / Catch / Finally / ToVector
//
//  设计取向
//  --------------------------------------------------------------------------
//  * 只做**同步**流：没有调度器（IScheduler）、没有定时器操作符
//    （Delay / Throttle / Sample）。要定时就用 Threading::Timers 自己驱动；
//  * 终态严格：OnCompleted / OnError 之后不再向下游发任何值；
//  * 取消订阅靠 Subscription 的 RAII，组合子内部用"共享状态 + 多订阅"实现。
//
//  最小例子
//  --------------------------------------------------------------------------
//      Reactive::Subject<Int32> subject;
//      auto positive = Reactive::Observable::Where(subject, [](const Int32& v) { return v > 0; });
//      Reactive::Observable::Subscribe(*positive, [](const Int32& v) { /* ... */ });
//      subject.OnNext(1);
// ============================================================================

#include "Observable.h"
#include "Operators.h"
#include "EventPerfKernels.h"
