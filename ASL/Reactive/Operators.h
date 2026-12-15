#pragma once

// ============================================================================
//  ASL/Reactive/Operators.h
//  响应式操作符（与 Observable.h 的 Subject / Select / Where / Take 配套）
//
//  内容
//  --------------------------------------------------------------------------
//    变换    Scan（累积）、Distinct（去重）、Buffer（按个数打包）
//    筛选    Skip（跳过前 N）、First、Last
//    聚合    Count、ToVector（收集成列表）
//    组合    Merge（并行合并）、Zip（按下标配对）、CombineLatest（最新值组合）、
//            Concat（串行拼接）
//    错误    Catch（错误后切换到备用流）、Finally（终态钩子）
//
//  设计
//  --------------------------------------------------------------------------
//  * 全部是**同步**操作符：不引入线程、不引入定时器，值在 OnNext 调用栈里
//    直接向下游转发。因此本模块可以安全地用在单线程事件循环里；
//  * 与 Observable.h 一致，操作符返回 UniquePointer<IObservable<T>>，
//    取消订阅靠 Subscription 的 RAII，组合子内部用"共享状态 + 两个订阅"实现；
//  * 终态语义严格：OnCompleted / OnError 只会向下游发一次，之后的 OnNext
//    一律丢弃（Reactive Streams 的规则，也是防止下游收到"完成后又有值"）；
//  * Distinct 用线性表保存已出现的值（要求 T 支持 operator==），不做哈希，
//    避免给 T 强加 HashOf 约束；元素量级在数千以内时足够快；
//  * Zip 在任一侧"已完成且队列已空"时就结束，不会无限等待；
//  * Catch 的备用流按需创建，只有真正出错时才订阅。
//
//  用法
//  --------------------------------------------------------------------------
//      Reactive::Subject<Int32> subject;
//      auto stream = Reactive::Operators::Where(subject, [](const Int32& v) { return v > 0; });
//      auto doubled = Reactive::Operators::Scan(*stream, 0, [](Int32 acc, const Int32& v) {
//          return acc + v;
//      });
//      Reactive::Observable::Subscribe(*doubled, [](const Int32& total) { ... });
// ============================================================================

#include "../Core/Delegate.h"
#include "Observable.h"

#include <functional>
#include <utility>

namespace ASL::Reactive
{
    namespace OperatorsDetail
    {
        /// <summary>跳过前若干个值的观察者。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class SkipObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<T>& downstream;
            /// <summary>还需要跳过的个数。</summary>
            SizeType remaining;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="count">跳过的个数。</param>
            SkipObserver(IObserver<T>& target, SizeType count)
                : downstream(target)
                , remaining(count)
            {}

            /// <summary>转发（跳过期内的值丢弃）。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                if (remaining > 0)
                {
                    --remaining;
                    return;
                }
                downstream.OnNext(value);
            }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                downstream.OnError(error);
            }

            /// <summary>转发完成。</summary>
            void OnCompleted() override { downstream.OnCompleted(); }
        };

        /// <summary>去重观察者（线性表保存已见值）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class DistinctObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<T>& downstream;
            /// <summary>已发出的值。</summary>
            Collections::List<T> seen;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            explicit DistinctObserver(IObserver<T>& target)
                : downstream(target)
            {}

            /// <summary>只转发第一次出现的值。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                for (SizeType index = 0; index < seen.Count(); ++index)
                {
                    if (seen[index] == value)
                    {
                        return;
                    }
                }
                seen.PushBack(value);
                downstream.OnNext(value);
            }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                downstream.OnError(error);
            }

            /// <summary>转发完成。</summary>
            void OnCompleted() override { downstream.OnCompleted(); }
        };

        /// <summary>累积观察者。</summary>
        /// <typeparam name="T">输入元素类型。</typeparam>
        /// <typeparam name="TResult">累积值类型。</typeparam>
        template <typename T, typename TResult>
        class ScanObserver final : public IObserver<T>
        {
        public:
            /// <summary>累积函数类型。</summary>
            using Accumulator = Delegate<TResult(TResult, const T&)>;

        private:
            /// <summary>下游观察者。</summary>
            IObserver<TResult>& downstream;
            /// <summary>当前累积值。</summary>
            TResult accumulated;
            /// <summary>累积函数。</summary>
            Accumulator accumulator;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="seed">初始值。</param>
            /// <param name="function">累积函数。</param>
            ScanObserver(IObserver<TResult>& target, TResult seed, Accumulator function)
                : downstream(target)
                , accumulated(std::move(seed))
                , accumulator(std::move(function))
            {}

            /// <summary>累积并转发。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                accumulated = accumulator(accumulated, value);
                const TResult snapshot = accumulated;
                downstream.OnNext(snapshot);
            }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                downstream.OnError(error);
            }

            /// <summary>转发完成。</summary>
            void OnCompleted() override { downstream.OnCompleted(); }
        };

        /// <summary>计数观察者。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class CountObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<SizeType>& downstream;
            /// <summary>已收到的个数。</summary>
            SizeType count = 0;
            /// <summary>是否已经发出结果。</summary>
            bool emitted = false;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            explicit CountObserver(IObserver<SizeType>& target)
                : downstream(target)
            {}

            /// <summary>只计数。</summary>
            /// <param name="value">元素（未使用）。</param>
            void OnNext(const T& value) override
            {
                (void)value;
                ++count;
            }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                emitted = true;
                downstream.OnError(error);
            }

            /// <summary>发出总数并完成。</summary>
            void OnCompleted() override
            {
                if (emitted)
                {
                    return;
                }
                emitted = true;
                downstream.OnNext(count);
                downstream.OnCompleted();
            }
        };

        /// <summary>取第一个值后忽略其余。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class FirstObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<T>& downstream;
            /// <summary>是否已经取到值。</summary>
            bool taken = false;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            explicit FirstObserver(IObserver<T>& target)
                : downstream(target)
            {}

            /// <summary>取第一个值并立刻完成。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                if (taken)
                {
                    return;
                }
                taken = true;
                downstream.OnNext(value);
                downstream.OnCompleted();
            }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                taken = true;
                downstream.OnError(error);
            }

            /// <summary>没有元素就完成时不发值。</summary>
            void OnCompleted() override
            {
                if (!taken)
                {
                    downstream.OnCompleted();
                }
            }
        };

        /// <summary>取最后一个值，完成时发出。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class LastObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<T>& downstream;
            /// <summary>最后一个值。</summary>
            T last{};
            /// <summary>是否收到过值。</summary>
            bool hasValue = false;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            explicit LastObserver(IObserver<T>& target)
                : downstream(target)
            {}

            /// <summary>记录最新值。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                last = value;
                hasValue = true;
            }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                downstream.OnError(error);
            }

            /// <summary>发出最后一个值并完成。</summary>
            void OnCompleted() override
            {
                if (hasValue)
                {
                    downstream.OnNext(last);
                }
                downstream.OnCompleted();
            }
        };

        /// <summary>把元素按个数打包成列表。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class BufferObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<Collections::List<T>>& downstream;
            /// <summary>每包元素个数。</summary>
            SizeType size;
            /// <summary>当前包。</summary>
            Collections::List<T> pending;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="count">每包元素个数，0 按 1 处理。</param>
            BufferObserver(IObserver<Collections::List<T>>& target, SizeType count)
                : downstream(target)
                , size(count == 0 ? 1 : count)
            {}

            /// <summary>攒够一包就发出。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                pending.PushBack(value);
                if (pending.Count() >= size)
                {
                    Collections::List<T> batch = std::move(pending);
                    pending = Collections::List<T>();
                    downstream.OnNext(batch);
                }
            }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                downstream.OnError(error);
            }

            /// <summary>把不满一包的部分发出，然后完成。</summary>
            void OnCompleted() override
            {
                if (!pending.IsEmpty())
                {
                    Collections::List<T> batch = std::move(pending);
                    pending = Collections::List<T>();
                    downstream.OnNext(batch);
                }
                downstream.OnCompleted();
            }
        };

        /// <summary>多个流共用的合并状态。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        struct MergeState
        {
            /// <summary>下游观察者。</summary>
            IObserver<T>& downstream;
            /// <summary>已完成的源个数。</summary>
            SizeType completed = 0;
            /// <summary>源总数。</summary>
            SizeType total = 0;
            /// <summary>是否已经终止。</summary>
            bool terminated = false;

            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="count">源总数。</param>
            MergeState(IObserver<T>& target, SizeType count)
                : downstream(target)
                , total(count)
            {}
        };

        /// <summary>合并观察者（多个实例共享同一状态）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class MergeObserver final : public IObserver<T>
        {
        private:
            /// <summary>共享状态。</summary>
            Memory::SharedPointer<MergeState<T>> state;

        public:
            /// <summary>构造。</summary>
            /// <param name="shared">共享状态。</param>
            explicit MergeObserver(Memory::SharedPointer<MergeState<T>> shared)
                : state(std::move(shared))
            {}

            /// <summary>转发值。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                if (!state->terminated)
                {
                    state->downstream.OnNext(value);
                }
            }

            /// <summary>任意源出错都立即终止。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                if (state->terminated)
                {
                    return;
                }
                state->terminated = true;
                state->downstream.OnError(error);
            }

            /// <summary>全部源完成后才完成。</summary>
            void OnCompleted() override
            {
                if (state->terminated)
                {
                    return;
                }
                ++state->completed;
                if (state->completed >= state->total)
                {
                    state->terminated = true;
                    state->downstream.OnCompleted();
                }
            }
        };

        /// <summary>Zip 的共享状态：两边的待配对队列。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="TResult">结果类型。</typeparam>
        template <typename T1, typename T2, typename TResult>
        struct ZipState
        {
            /// <summary>下游观察者。</summary>
            IObserver<TResult>& downstream;
            /// <summary>左侧待配对值。</summary>
            Collections::List<T1> left;
            /// <summary>右侧待配对值。</summary>
            Collections::List<T2> right;
            /// <summary>左侧是否完成。</summary>
            bool leftDone = false;
            /// <summary>右侧是否完成。</summary>
            bool rightDone = false;
            /// <summary>是否已终止。</summary>
            bool terminated = false;
            /// <summary>配对函数。</summary>
            Delegate<TResult(const T1&, const T2&)> selector;

            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="function">配对函数。</param>
            ZipState(IObserver<TResult>& target, Delegate<TResult(const T1&, const T2&)> function)
                : downstream(target)
                , selector(std::move(function))
            {}
        };

        /// <summary>Zip 左侧观察者。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="TResult">结果类型。</typeparam>
        template <typename T1, typename T2, typename TResult>
        class ZipLeftObserver final : public IObserver<T1>
        {
        private:
            /// <summary>共享状态。</summary>
            Memory::SharedPointer<ZipState<T1, T2, TResult>> state;

        public:
            /// <summary>构造。</summary>
            /// <param name="shared">共享状态。</param>
            explicit ZipLeftObserver(Memory::SharedPointer<ZipState<T1, T2, TResult>> shared)
                : state(std::move(shared))
            {}

            /// <summary>入队并尝试配对。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T1& value) override
            {
                if (state->terminated)
                {
                    return;
                }
                state->left.PushBack(value);
                while (!state->left.IsEmpty() && !state->right.IsEmpty())
                {
                    const T1 first = state->left[0];
                    const T2 second = state->right[0];
                    state->left.RemoveAt(0);
                    state->right.RemoveAt(0);
                    const TResult result = state->selector(first, second);
                    state->downstream.OnNext(result);
                }
                // 配对之后要复核终态：若某一侧已完成且队列已空，就再也不可能配对，
                // 此时必须补发 OnCompleted，否则下游会一直等下去
                if (!state->terminated &&
                    ((state->leftDone && state->left.IsEmpty()) ||
                     (state->rightDone && state->right.IsEmpty())))
                {
                    state->terminated = true;
                    state->downstream.OnCompleted();
                }
            }

            /// <summary>出错即终止。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                if (state->terminated)
                {
                    return;
                }
                state->terminated = true;
                state->downstream.OnError(error);
            }

            /// <summary>左侧完成后，若无待配对值就结束。</summary>
            void OnCompleted() override
            {
                if (state->terminated)
                {
                    return;
                }
                state->leftDone = true;
                if (state->left.IsEmpty() || state->rightDone)
                {
                    state->terminated = true;
                    state->downstream.OnCompleted();
                }
            }
        };

        /// <summary>Zip 右侧观察者。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="TResult">结果类型。</typeparam>
        template <typename T1, typename T2, typename TResult>
        class ZipRightObserver final : public IObserver<T2>
        {
        private:
            /// <summary>共享状态。</summary>
            Memory::SharedPointer<ZipState<T1, T2, TResult>> state;

        public:
            /// <summary>构造。</summary>
            /// <param name="shared">共享状态。</param>
            explicit ZipRightObserver(Memory::SharedPointer<ZipState<T1, T2, TResult>> shared)
                : state(std::move(shared))
            {}

            /// <summary>入队并尝试配对。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T2& value) override
            {
                if (state->terminated)
                {
                    return;
                }
                state->right.PushBack(value);
                while (!state->left.IsEmpty() && !state->right.IsEmpty())
                {
                    const T1 first = state->left[0];
                    const T2 second = state->right[0];
                    state->left.RemoveAt(0);
                    state->right.RemoveAt(0);
                    const TResult result = state->selector(first, second);
                    state->downstream.OnNext(result);
                }
                // 与左侧同理：配对完必须复核终态，避免完成信号被吞掉
                if (!state->terminated &&
                    ((state->leftDone && state->left.IsEmpty()) ||
                     (state->rightDone && state->right.IsEmpty())))
                {
                    state->terminated = true;
                    state->downstream.OnCompleted();
                }
            }

            /// <summary>出错即终止。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                if (state->terminated)
                {
                    return;
                }
                state->terminated = true;
                state->downstream.OnError(error);
            }

            /// <summary>右侧完成后，若无待配对值就结束。</summary>
            void OnCompleted() override
            {
                if (state->terminated)
                {
                    return;
                }
                state->rightDone = true;
                if (state->right.IsEmpty() || state->leftDone)
                {
                    state->terminated = true;
                    state->downstream.OnCompleted();
                }
            }
        };

        /// <summary>CombineLatest 的共享状态。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="TResult">结果类型。</typeparam>
        template <typename T1, typename T2, typename TResult>
        struct CombineState
        {
            /// <summary>下游观察者。</summary>
            IObserver<TResult>& downstream;
            /// <summary>左侧最新值。</summary>
            T1 latestLeft{};
            /// <summary>右侧最新值。</summary>
            T2 latestRight{};
            /// <summary>左侧是否已有值。</summary>
            bool hasLeft = false;
            /// <summary>右侧是否已有值。</summary>
            bool hasRight = false;
            /// <summary>左侧是否完成。</summary>
            bool leftDone = false;
            /// <summary>右侧是否完成。</summary>
            bool rightDone = false;
            /// <summary>是否已终止。</summary>
            bool terminated = false;
            /// <summary>组合函数。</summary>
            Delegate<TResult(const T1&, const T2&)> selector;

            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="function">组合函数。</param>
            CombineState(IObserver<TResult>& target,
                         Delegate<TResult(const T1&, const T2&)> function)
                : downstream(target)
                , selector(std::move(function))
            {}
        };

        /// <summary>CombineLatest 左侧观察者。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="TResult">结果类型。</typeparam>
        template <typename T1, typename T2, typename TResult>
        class CombineLeftObserver final : public IObserver<T1>
        {
        private:
            /// <summary>共享状态。</summary>
            Memory::SharedPointer<CombineState<T1, T2, TResult>> state;

        public:
            /// <summary>构造。</summary>
            /// <param name="shared">共享状态。</param>
            explicit CombineLeftObserver(Memory::SharedPointer<CombineState<T1, T2, TResult>> shared)
                : state(std::move(shared))
            {}

            /// <summary>更新左侧最新值，两侧都有值时发出组合结果。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T1& value) override
            {
                if (state->terminated)
                {
                    return;
                }
                state->latestLeft = value;
                state->hasLeft = true;
                if (state->hasRight)
                {
                    const TResult result = state->selector(state->latestLeft, state->latestRight);
                    state->downstream.OnNext(result);
                }
            }

            /// <summary>出错即终止。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                if (state->terminated) { return; }
                state->terminated = true;
                state->downstream.OnError(error);
            }

            /// <summary>两侧都完成后结束。</summary>
            void OnCompleted() override
            {
                if (state->terminated) { return; }
                state->leftDone = true;
                if (state->rightDone)
                {
                    state->terminated = true;
                    state->downstream.OnCompleted();
                }
            }
        };

        /// <summary>CombineLatest 右侧观察者。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="TResult">结果类型。</typeparam>
        template <typename T1, typename T2, typename TResult>
        class CombineRightObserver final : public IObserver<T2>
        {
        private:
            /// <summary>共享状态。</summary>
            Memory::SharedPointer<CombineState<T1, T2, TResult>> state;

        public:
            /// <summary>构造。</summary>
            /// <param name="shared">共享状态。</param>
            explicit CombineRightObserver(Memory::SharedPointer<CombineState<T1, T2, TResult>> shared)
                : state(std::move(shared))
            {}

            /// <summary>更新右侧最新值，两侧都有值时发出组合结果。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T2& value) override
            {
                if (state->terminated)
                {
                    return;
                }
                state->latestRight = value;
                state->hasRight = true;
                if (state->hasLeft)
                {
                    const TResult result = state->selector(state->latestLeft, state->latestRight);
                    state->downstream.OnNext(result);
                }
            }

            /// <summary>出错即终止。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                if (state->terminated) { return; }
                state->terminated = true;
                state->downstream.OnError(error);
            }

            /// <summary>两侧都完成后结束。</summary>
            void OnCompleted() override
            {
                if (state->terminated) { return; }
                state->rightDone = true;
                if (state->leftDone)
                {
                    state->terminated = true;
                    state->downstream.OnCompleted();
                }
            }
        };

        /// <summary>Catch 观察者：出错时切换到备用流。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class CatchObserver final : public IObserver<T>
        {
        public:
            /// <summary>备用流工厂。</summary>
            using FallbackFactory =
                Delegate<Memory::UniquePointer<IObservable<T>>(const Runtime::Exception&)>;

        private:
            /// <summary>下游观察者。</summary>
            IObserver<T>& downstream;
            /// <summary>备用流工厂。</summary>
            FallbackFactory factory;
            /// <summary>备用流的订阅句柄。</summary>
            Memory::SharedPointer<Subscription> fallbackLink;
            /// <summary>备用流本体，必须比它的订阅活得久。</summary>
            Memory::SharedPointer<Memory::UniquePointer<IObservable<T>>> fallbackHolder;
            /// <summary>是否已经切换过。</summary>
            bool switched = false;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="handler">备用流工厂。</param>
            CatchObserver(IObserver<T>& target, FallbackFactory handler)
                : downstream(target)
                , factory(std::move(handler))
            {}

            /// <summary>转发值。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override
            {
                downstream.OnNext(value);
            }

            /// <summary>出错时订阅备用流，把错误吞掉。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                if (switched)
                {
                    downstream.OnError(error);
                    return;
                }
                switched = true;
                auto created = factory(error);
                if (!created)
                {
                    downstream.OnError(error);
                    return;
                }
                // 流对象本身也要留住：它的 lambda 可能捕获了状态，订阅期间仍需存活
                fallbackHolder = Memory::MakeShared<Memory::UniquePointer<IObservable<T>>>(
                    std::move(created));
                fallbackLink = Memory::MakeShared<Subscription>(
                    (*fallbackHolder)->Subscribe(downstream));
            }

            /// <summary>转发完成。</summary>
            void OnCompleted() override { downstream.OnCompleted(); }
        };

        /// <summary>Finally 观察者：终态时执行一次动作。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class FinallyObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<T>& downstream;
            /// <summary>终态动作。</summary>
            Delegate<void()> action;
            /// <summary>是否已经执行过。</summary>
            bool invoked = false;

            /// <summary>执行一次终态动作。</summary>
            void InvokeOnce()
            {
                if (invoked) { return; }
                invoked = true;
                if (action) { action(); }
            }

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            /// <param name="hook">终态动作。</param>
            FinallyObserver(IObserver<T>& target, Delegate<void()> hook)
                : downstream(target)
                , action(std::move(hook))
            {}

            /// <summary>转发值。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override { downstream.OnNext(value); }

            /// <summary>先执行动作再转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                InvokeOnce();
                downstream.OnError(error);
            }

            /// <summary>先执行动作再转发完成。</summary>
            void OnCompleted() override
            {
                InvokeOnce();
                downstream.OnCompleted();
            }
        };

        /// <summary>收集所有元素，完成时发出一个列表。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        template <typename T>
        class ToVectorObserver final : public IObserver<T>
        {
        private:
            /// <summary>下游观察者。</summary>
            IObserver<Collections::List<T>>& downstream;
            /// <summary>已收集的元素。</summary>
            Collections::List<T> collected;
            /// <summary>是否已经发出。</summary>
            bool emitted = false;

        public:
            /// <summary>构造。</summary>
            /// <param name="target">下游。</param>
            explicit ToVectorObserver(IObserver<Collections::List<T>>& target)
                : downstream(target)
            {}

            /// <summary>收集。</summary>
            /// <param name="value">元素。</param>
            void OnNext(const T& value) override { collected.PushBack(value); }

            /// <summary>转发错误。</summary>
            /// <param name="error">异常。</param>
            void OnError(const Runtime::Exception& error) override
            {
                emitted = true;
                downstream.OnError(error);
            }

            /// <summary>发出收集结果并完成。</summary>
            void OnCompleted() override
            {
                if (emitted) { return; }
                emitted = true;
                Collections::List<T> result = std::move(collected);
                collected = Collections::List<T>();
                downstream.OnNext(result);
                downstream.OnCompleted();
            }
        };
    }  // namespace OperatorsDetail

    // ========================================================================
    //  Operators —— 静态操作符集合
    // ========================================================================
    /// <summary>响应式操作符集合（全部同步执行）。</summary>
    struct Operators
    {
        /// <summary>用一个订阅函数包装成可观察对象。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="function">订阅函数。</param>
        /// <returns>新的可观察对象。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Make(
            Delegate<Subscription(IObserver<T>&)> function)
        {
            return Memory::MakeUnique<AnonymousObservable<T>>(std::move(function));
        }

        /// <summary>跳过前 <paramref name="count"/> 个元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <param name="count">跳过的个数。</param>
        /// <returns>新的可观察对象。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Skip(IObservable<T>& source,
                                                                       SizeType count)
        {
            return Make<T>([&source, count](IObserver<T>& observer) -> Subscription {
                auto inner = Memory::MakeShared<OperatorsDetail::SkipObserver<T>>(observer, count);
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        template <typename T>
        /// <summary>按相等去重（保留首次出现的顺序）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <returns>新的可观察对象。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Distinct(IObservable<T>& source)
        {
            return Make<T>([&source](IObserver<T>& observer) -> Subscription {
                auto inner = Memory::MakeShared<OperatorsDetail::DistinctObserver<T>>(observer);
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        /// <summary>累积（每次累积都发一个值）。</summary>
        /// <typeparam name="T">输入元素类型。</typeparam>
        /// <typeparam name="TResult">累积值类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <param name="seed">初始值。</param>
        /// <param name="accumulator">累积函数。</param>
        /// <returns>新的可观察对象。</returns>
        template <typename T, typename TResult, typename Accumulator>
        [[nodiscard]] static Memory::UniquePointer<IObservable<TResult>> Scan(
            IObservable<T>& source, TResult seed, Accumulator accumulator)
        {
            return Make<TResult>([&source, seed, accumulator](IObserver<TResult>& observer) -> Subscription {
                using ObserverType = OperatorsDetail::ScanObserver<T, TResult>;
                auto inner = Memory::MakeShared<ObserverType>(
                    observer, seed, typename ObserverType::Accumulator(accumulator));
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        template <typename T>
        /// <summary>统计元素个数，完成时发出总数。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <returns>只含一个 SizeType 的流。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<SizeType>> Count(IObservable<T>& source)
        {
            return Make<SizeType>([&source](IObserver<SizeType>& observer) -> Subscription {
                auto inner = Memory::MakeShared<OperatorsDetail::CountObserver<T>>(observer);
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        template <typename T>
        /// <summary>只取第一个元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <returns>最多一个元素的流。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> First(IObservable<T>& source)
        {
            return Make<T>([&source](IObserver<T>& observer) -> Subscription {
                auto inner = Memory::MakeShared<OperatorsDetail::FirstObserver<T>>(observer);
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        template <typename T>
        /// <summary>只取最后一个元素。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <returns>最多一个元素的流。</returns>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Last(IObservable<T>& source)
        {
            return Make<T>([&source](IObserver<T>& observer) -> Subscription {
                auto inner = Memory::MakeShared<OperatorsDetail::LastObserver<T>>(observer);
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        /// <summary>每 <paramref name="size"/> 个元素打成一包。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <param name="size">每包元素个数。</param>
        /// <returns>元素为列表的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<Collections::List<T>>> Buffer(
            IObservable<T>& source, SizeType size)
        {
            return Make<Collections::List<T>>(
                [&source, size](IObserver<Collections::List<T>>& observer) -> Subscription {
                    auto inner = Memory::MakeShared<OperatorsDetail::BufferObserver<T>>(observer, size);
                    auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                    return Subscription([link, inner]() { link->Unsubscribe(); });
                });
        }

        /// <summary>并行合并两个同类型流，全部完成后才完成。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="left">第一个源。</param>
        /// <param name="right">第二个源。</param>
        /// <returns>合并后的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Merge(IObservable<T>& left,
                                                                        IObservable<T>& right)
        {
            return Make<T>([&left, &right](IObserver<T>& observer) -> Subscription {
                auto state = Memory::MakeShared<OperatorsDetail::MergeState<T>>(observer, 2);
                auto leftObserver = Memory::MakeShared<OperatorsDetail::MergeObserver<T>>(state);
                auto rightObserver = Memory::MakeShared<OperatorsDetail::MergeObserver<T>>(state);
                auto leftLink = Memory::MakeShared<Subscription>(left.Subscribe(*leftObserver));
                auto rightLink = Memory::MakeShared<Subscription>(right.Subscribe(*rightObserver));
                return Subscription([leftLink, rightLink, leftObserver, rightObserver, state]() {
                    // observers 与 state 只为延长生命周期而捕获：订阅存续期间回调
                    // 必须能安全落地，退订后才随 lambda 一起释放
                    (void)leftObserver;
                    (void)rightObserver;
                    (void)state;
                    leftLink->Unsubscribe();
                    rightLink->Unsubscribe();
                });
            });
        }

        template <typename T1, typename T2, typename Selector>
        /// <summary>按下标配对两个流，任一侧不足时结束。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="Selector">配对函数类型。</typeparam>
        /// <param name="left">第一个源。</param>
        /// <param name="right">第二个源。</param>
        /// <param name="selector">配对函数。</param>
        /// <returns>配对结果的流。</returns>
        [[nodiscard]] static auto Zip(IObservable<T1>& left, IObservable<T2>& right, Selector selector)
            -> Memory::UniquePointer<IObservable<std::invoke_result_t<Selector, const T1&, const T2&>>>
        {
            using TResult = std::invoke_result_t<Selector, const T1&, const T2&>;
            return Make<TResult>(
                [&left, &right, selector](IObserver<TResult>& observer) -> Subscription {
                    using StateType = OperatorsDetail::ZipState<T1, T2, TResult>;
                    auto state = Memory::MakeShared<StateType>(
                        observer, Delegate<TResult(const T1&, const T2&)>(selector));
                    auto leftObserver = Memory::MakeShared<OperatorsDetail::ZipLeftObserver<T1, T2, TResult>>(state);
                    auto rightObserver = Memory::MakeShared<OperatorsDetail::ZipRightObserver<T1, T2, TResult>>(state);
                    auto leftLink = Memory::MakeShared<Subscription>(left.Subscribe(*leftObserver));
                    auto rightLink = Memory::MakeShared<Subscription>(right.Subscribe(*rightObserver));
                    return Subscription([leftLink, rightLink, leftObserver, rightObserver, state]() {
                        (void)leftObserver;
                        (void)rightObserver;
                        (void)state;
                        leftLink->Unsubscribe();
                        rightLink->Unsubscribe();
                    });
                });
        }

        /// <summary>两侧都有值之后，每次任一变化都发出组合结果。</summary>
        /// <typeparam name="T1">左侧元素类型。</typeparam>
        /// <typeparam name="T2">右侧元素类型。</typeparam>
        /// <typeparam name="Selector">组合函数类型。</typeparam>
        /// <param name="left">第一个源。</param>
        /// <param name="right">第二个源。</param>
        /// <param name="selector">组合函数。</param>
        /// <returns>组合结果的流。</returns>
        template <typename T1, typename T2, typename Selector>
        [[nodiscard]] static auto CombineLatest(IObservable<T1>& left, IObservable<T2>& right,
                                                Selector selector)
            -> Memory::UniquePointer<IObservable<std::invoke_result_t<Selector, const T1&, const T2&>>>
        {
            using TResult = std::invoke_result_t<Selector, const T1&, const T2&>;
            return Make<TResult>(
                [&left, &right, selector](IObserver<TResult>& observer) -> Subscription {
                    using StateType = OperatorsDetail::CombineState<T1, T2, TResult>;
                    auto state = Memory::MakeShared<StateType>(
                        observer, Delegate<TResult(const T1&, const T2&)>(selector));
                    auto leftObserver =
                        Memory::MakeShared<OperatorsDetail::CombineLeftObserver<T1, T2, TResult>>(state);
                    auto rightObserver =
                        Memory::MakeShared<OperatorsDetail::CombineRightObserver<T1, T2, TResult>>(state);
                    auto leftLink = Memory::MakeShared<Subscription>(left.Subscribe(*leftObserver));
                    auto rightLink = Memory::MakeShared<Subscription>(right.Subscribe(*rightObserver));
                    return Subscription([leftLink, rightLink, leftObserver, rightObserver, state]() {
                        (void)leftObserver;
                        (void)rightObserver;
                        (void)state;
                        leftLink->Unsubscribe();
                        rightLink->Unsubscribe();
                    });
                });
        }

        /// <summary>先跑完第一个流，再订阅第二个流。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="left">第一个源。</param>
        /// <param name="right">第二个源。</param>
        /// <returns>串行拼接的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Concat(IObservable<T>& left,
                                                                         IObservable<T>& right)
        {
            return Make<T>([&left, &right](IObserver<T>& observer) -> Subscription {
                struct Chain final : public IObserver<T>
                {
                    /// <summary>下游观察者。</summary>
                    IObserver<T>& downstream;
                    /// <summary>第二个源（第一个完成后订阅）。</summary>
                    IObservable<T>& second;
                    /// <summary>第二个源的订阅句柄（持有到本对象销毁）。</summary>
                    Memory::SharedPointer<Subscription> secondLink;
                    /// <summary>是否已经进入终态。</summary>
                    bool completed = false;

                    /// <summary>构造。</summary>
                    /// <param name="target">下游。</param>
                    /// <param name="next">第二个源。</param>
                    Chain(IObserver<T>& target, IObservable<T>& next)
                        : downstream(target)
                        , second(next)
                    {}

                    /// <summary>转发值。</summary>
                    /// <param name="value">元素。</param>
                    void OnNext(const T& value) override { downstream.OnNext(value); }

                    /// <summary>转发错误并终止。</summary>
                    /// <param name="error">异常。</param>
                    void OnError(const Runtime::Exception& error) override
                    {
                        completed = true;
                        downstream.OnError(error);
                    }

                    /// <summary>第一个源完成后订阅第二个源。</summary>
                    void OnCompleted() override
                    {
                        if (completed) { return; }
                        completed = true;
                        secondLink = Memory::MakeShared<Subscription>(second.Subscribe(downstream));
                    }
                };
                auto chain = Memory::MakeShared<Chain>(observer, right);
                auto firstLink = Memory::MakeShared<Subscription>(left.Subscribe(*chain));
                return Subscription([firstLink, chain]() { firstLink->Unsubscribe(); });
            });
        }

        /// <summary>出错时切换到备用流。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <param name="handler">由异常生成备用流的函数。</param>
        /// <returns>容错后的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Catch(
            IObservable<T>& source,
            Delegate<Memory::UniquePointer<IObservable<T>>(const Runtime::Exception&)> handler)
        {
            return Make<T>([&source, handler](IObserver<T>& observer) -> Subscription {
                auto inner = Memory::MakeShared<OperatorsDetail::CatchObserver<T>>(observer, handler);
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        /// <summary>在完成或出错时执行一次动作。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <param name="action">终态动作。</param>
        /// <returns>带终态钩子的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<T>> Finally(IObservable<T>& source,
                                                                          Delegate<void()> action)
        {
            return Make<T>([&source, action](IObserver<T>& observer) -> Subscription {
                auto inner = Memory::MakeShared<OperatorsDetail::FinallyObserver<T>>(observer, action);
                auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                return Subscription([link, inner]() { link->Unsubscribe(); });
            });
        }

        /// <summary>收集所有元素，完成时发出一个列表。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="source">源流。</param>
        /// <returns>只含一个列表的流。</returns>
        template <typename T>
        [[nodiscard]] static Memory::UniquePointer<IObservable<Collections::List<T>>> ToVector(
            IObservable<T>& source)
        {
            return Make<Collections::List<T>>(
                [&source](IObserver<Collections::List<T>>& observer) -> Subscription {
                    auto inner = Memory::MakeShared<OperatorsDetail::ToVectorObserver<T>>(observer);
                    auto link = Memory::MakeShared<Subscription>(source.Subscribe(*inner));
                    return Subscription([link, inner]() { link->Unsubscribe(); });
                });
        }
    };
}  // namespace ASL::Reactive
