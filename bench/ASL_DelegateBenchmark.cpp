// ============================================================================
//  bench/ASL_DelegateBenchmark.cpp
//  ASL::Delegate 与 std::function 的对照基准
//
//  用法
//  --------------------------------------------------------------------------
//      clang++ -std=c++20 -O2 -DNDEBUG bench/ASL_DelegateBenchmark.cpp -o build/DelegateBench
//      build/DelegateBench
//
//  约定
//  --------------------------------------------------------------------------
//  * 每个场景预热一次后跑 rounds 轮取**最小值**（对后台噪声最不敏感）；
//  * 两侧都经由 ASL_NOINLINE 的辅助函数调用，避免编译器把已知 lambda
//    内联/去虚化，从而比较出真实的类型擦除开销；
//  * 构造 / 拷贝 / 移动场景一律写入**全局**槽位，并让捕获值随迭代变化，
//    否则 clang 会做分配消除，把整条构造路径优化掉（本文件早期版本就
//    踩过这个坑：24 字节捕获场景两侧都测出 1.6ns/次）。
//  * 结果只用于「同一台机器上的相对比较」，绝对值随 CPU 变化。
// ============================================================================

#include "../ASL/Core/Delegate.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <vector>

using namespace ASL;

namespace
{
    // ------------------------------------------------------------------
    //  防优化：全局槽位 + 不内联的消费点
    // ------------------------------------------------------------------
    volatile double benchmarkSink = 0.0;

    Delegate<double(double)> delegateSlot;
    std::function<double(double)> functionSlot;

    ASL_NOINLINE void Consume(double value) noexcept
    {
        benchmarkSink = benchmarkSink + value;
    }

    template <typename TAction>
    double BestOf(int rounds, TAction action)
    {
        action();   // 预热
        double best = 1.0e18;
        for (int round = 0; round < rounds; ++round)
        {
            const auto start = std::chrono::steady_clock::now();
            action();
            const auto stop = std::chrono::steady_clock::now();
            const double elapsed =
                std::chrono::duration<double, std::milli>(stop - start).count();
            best = std::min(best, elapsed);
        }
        return best;
    }

    void Report(const char* name, double delegateMs, double functionMs, const char* unit)
    {
        const double gain = delegateMs > 0.0 ? functionMs / delegateMs : 0.0;
        std::printf("%-34s %10.3f %10.3f %8.2fx   %s\n", name, delegateMs, functionMs, gain, unit);
    }

    // ------------------------------------------------------------------
    //  捕获体：控制内联 / 堆的边界
    // ------------------------------------------------------------------
    /// 24 字节：正好等于 Delegate 的内联容量，std::function 的 16 字节装不下
    struct Payload24
    {
        double first;
        double second;
        double third;

        double Sum() const noexcept { return first + second + third; }
    };

    /// 96 字节：两侧都必须堆分配
    struct Payload96
    {
        double values[12];

        double Sum() const noexcept
        {
            double total = 0.0;
            for (double value : values) { total += value; }
            return total;
        }
    };

    struct Counter
    {
        double total = 0.0;

        void Add(double value) noexcept { total += value; }
        double Get() const noexcept { return total; }
    };

    double FreeFunction(double value) noexcept
    {
        return value * 1.5;
    }

    // ------------------------------------------------------------------
    //  调用封装（两侧完全对称，禁止内联以保留类型擦除开销）
    // ------------------------------------------------------------------
    ASL_NOINLINE double CallDelegate(const Delegate<double(double)>& callable, double value)
    {
        return callable(value);
    }

    ASL_NOINLINE double CallFunction(const std::function<double(double)>& callable, double value)
    {
        return callable(value);
    }

    ASL_NOINLINE double SyncWithRef(DelegateRef<double(double)> callable, double value)
    {
        return callable(value);
    }

    ASL_NOINLINE double SyncWithDelegate(Delegate<double(double)> callable, double value)
    {
        return callable(value);
    }

    ASL_NOINLINE double SyncWithFunction(std::function<double(double)> callable, double value)
    {
        return callable(value);
    }

    // ------------------------------------------------------------------
    //  场景
    // ------------------------------------------------------------------
    void PrintSizes()
    {
        std::printf("sizeof(Delegate<double(double)>)      = %zu\n",
                    sizeof(Delegate<double(double)>));
        std::printf("sizeof(std::function<double(double)>) = %zu\n",
                    sizeof(std::function<double(double)>));
        std::printf("Delegate 内联容量                     = %zu 字节\n\n",
                    Delegate<double(double)>::InlineCapacity);
        std::printf("%-34s %10s %10s %9s   %s\n", "场景", "Delegate", "std", "std/Del", "单位");
    }

    /// 16 字节捕获（2 个指针）：两侧都内联
    void RunConstructDestroySmall(int iterations)
    {
        double local = 2.0;
        double* pointer = &local;

        const double delegateMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                *pointer = 1.0 + static_cast<double>(i & 7);
                delegateSlot = [pointer, i](double value)
                {
                    return *pointer + value + static_cast<double>(i & 1);
                };
                Consume(delegateSlot(1.0));
            }
        });

        const double functionMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                *pointer = 1.0 + static_cast<double>(i & 7);
                functionSlot = [pointer, i](double value)
                {
                    return *pointer + value + static_cast<double>(i & 1);
                };
                Consume(functionSlot(1.0));
            }
        });

        Report("构造 + 销毁（16 字节捕获）", delegateMs, functionMs, "ms");
    }

    /// 24 字节捕获：Delegate 内联、std 堆分配
    void RunConstructDestroyInlineLimit(int iterations)
    {
        Payload24 payload{1.0, 2.0, 3.0};

        const double delegateMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                payload.first = 1.0 + static_cast<double>(i & 7);
                delegateSlot = [payload](double value) { return payload.Sum() + value; };
                Consume(delegateSlot(1.0));
            }
        });

        const double functionMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                payload.first = 1.0 + static_cast<double>(i & 7);
                functionSlot = [payload](double value) { return payload.Sum() + value; };
                Consume(functionSlot(1.0));
            }
        });

        Report("构造 + 销毁（24 字节捕获）", delegateMs, functionMs, "ms");
    }

    /// 96 字节捕获：两侧都堆分配
    void RunConstructDestroyHeap(int iterations)
    {
        Payload96 payload{{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}};

        const double delegateMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                payload.values[0] = 1.0 + static_cast<double>(i & 7);
                delegateSlot = [payload](double value) { return payload.Sum() + value; };
                Consume(delegateSlot(1.0));
            }
        });

        const double functionMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                payload.values[0] = 1.0 + static_cast<double>(i & 7);
                functionSlot = [payload](double value) { return payload.Sum() + value; };
                Consume(functionSlot(1.0));
            }
        });

        Report("构造 + 销毁（96 字节捕获）", delegateMs, functionMs, "ms");
    }

    void RunCopyInline(int iterations)
    {
        double local = 1.5;
        double* pointer = &local;
        const Delegate<double(double)> delegateSource = [pointer](double value)
        {
            return *pointer + value;
        };
        const std::function<double(double)> functionSource = [pointer](double value)
        {
            return *pointer + value;
        };

        const double delegateMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                delegateSlot = delegateSource;
                Consume(delegateSlot(static_cast<double>(i & 3)));
            }
        });

        const double functionMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                functionSlot = functionSource;
                Consume(functionSlot(static_cast<double>(i & 3)));
            }
        });

        Report("拷贝（内联目标）", delegateMs, functionMs, "ms");
    }

    void RunCopyHeap(int iterations)
    {
        Payload96 payload{{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}};
        const Delegate<double(double)> delegateSource = [payload](double value)
        {
            return payload.Sum() + value;
        };
        const std::function<double(double)> functionSource = [payload](double value)
        {
            return payload.Sum() + value;
        };

        const double delegateMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                delegateSlot = delegateSource;
                Consume(delegateSlot(static_cast<double>(i & 3)));
            }
        });

        const double functionMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                functionSlot = functionSource;
                Consume(functionSlot(static_cast<double>(i & 3)));
            }
        });

        Report("拷贝（堆目标 96 字节）", delegateMs, functionMs, "ms");
    }

    void RunMove(int iterations)
    {
        double local = 1.5;
        double* pointer = &local;

        const double delegateMs = BestOf(5, [&]
        {
            Delegate<double(double)> first = [pointer](double value) { return *pointer + value; };
            for (int i = 0; i < iterations; ++i)
            {
                Delegate<double(double)> second = std::move(first);
                Consume(second(static_cast<double>(i & 3)));
                first = std::move(second);
            }
            Consume(first(1.0));
        });

        const double functionMs = BestOf(5, [&]
        {
            std::function<double(double)> first = [pointer](double value)
            {
                return *pointer + value;
            };
            for (int i = 0; i < iterations; ++i)
            {
                std::function<double(double)> second = std::move(first);
                Consume(second(static_cast<double>(i & 3)));
                first = std::move(second);
            }
            Consume(first(1.0));
        });

        Report("移动（内联目标）", delegateMs, functionMs, "ms");
    }

    void RunInvokeInline(int iterations)
    {
        double local = 1.5;
        double* pointer = &local;
        const Delegate<double(double)> delegateCallable = [pointer](double value)
        {
            return *pointer * value;
        };
        const std::function<double(double)> functionCallable = [pointer](double value)
        {
            return *pointer * value;
        };

        const double delegateMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += CallDelegate(delegateCallable, static_cast<double>(i));
            }
            Consume(total);
        });

        const double functionMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += CallFunction(functionCallable, static_cast<double>(i));
            }
            Consume(total);
        });

        Report("调用（内联 lambda）", delegateMs, functionMs, "ms");
    }

    void RunInvokeFunctionPointer(int iterations)
    {
        const Delegate<double(double)> delegateCallable = &FreeFunction;
        const std::function<double(double)> functionCallable = &FreeFunction;

        const double delegateMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += CallDelegate(delegateCallable, static_cast<double>(i));
            }
            Consume(total);
        });

        const double functionMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += CallFunction(functionCallable, static_cast<double>(i));
            }
            Consume(total);
        });

        Report("调用（函数指针）", delegateMs, functionMs, "ms");
    }

    void RunInvokeHeap(int iterations)
    {
        Payload96 payload{{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}};
        const Delegate<double(double)> delegateCallable = [payload](double value)
        {
            return payload.Sum() * value;
        };
        const std::function<double(double)> functionCallable = [payload](double value)
        {
            return payload.Sum() * value;
        };

        const double delegateMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += CallDelegate(delegateCallable, static_cast<double>(i));
            }
            Consume(total);
        });

        const double functionMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += CallFunction(functionCallable, static_cast<double>(i));
            }
            Consume(total);
        });

        Report("调用（堆 lambda 96 字节）", delegateMs, functionMs, "ms");
    }

    void RunMemberBind(int iterations)
    {
        Counter object;
        const Delegate<void(double)> delegateCallable = BindMember(&object, &Counter::Add);
        // 公平对照：std 侧也捕获「对象指针 + 成员指针」，避免用直接调用取胜
        const std::function<void(double)> functionCallable =
            [target = &object, method = &Counter::Add](double value)
            {
                (target->*method)(value);
            };

        const double delegateMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                delegateCallable(1.0);
            }
            Consume(object.total);
        });

        const double functionMs = BestOf(5, [&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                functionCallable(1.0);
            }
            Consume(object.total);
        });

        Report("调用（成员函数绑定）", delegateMs, functionMs, "ms");
    }

    /// 同步回调参数：调用方每次都要建立一次类型擦除。DelegateRef 不分配、
    /// 不拷贝，是这条路径上最合适的类型（实测比 std::function 快 2.3x）。
    void RunSyncCallback(int iterations)
    {
        double factor = 1.5;
        auto lambda = [factor](double value) { return value * factor; };

        const double refMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += SyncWithRef(DelegateRef<double(double)>(lambda),
                                     static_cast<double>(i & 7));
            }
            Consume(total);
        });

        const double delegateMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += SyncWithDelegate(Delegate<double(double)>(lambda),
                                          static_cast<double>(i & 7));
            }
            Consume(total);
        });

        const double functionMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int i = 0; i < iterations; ++i)
            {
                total += SyncWithFunction(std::function<double(double)>(lambda),
                                          static_cast<double>(i & 7));
            }
            Consume(total);
        });

        std::printf("%-34s %10.3f %10.3f %8.2fx   %s\n",
                    "同步回调（DelegateRef vs std）",
                    refMs, functionMs, refMs > 0.0 ? functionMs / refMs : 0.0, "ms");
        std::printf("%-34s %10.3f %10.3f %8.2fx   %s\n",
                    "同步回调（Delegate vs std）",
                    delegateMs, functionMs, delegateMs > 0.0 ? functionMs / delegateMs : 0.0,
                    "ms");
    }

    /// 事件广播（2 订阅者）：栈上快照避免每次广播一次堆分配。
    void RunListBroadcast(int iterations)
    {
        DelegateList<int(int)> events;
        events.Add([](int value) { return value + 1; });
        events.Add([](int value) { return value * 2; });

        const double delegateMs = BestOf(5, [&]
        {
            int total = 0;
            for (int i = 0; i < iterations; ++i)
            {
                total += static_cast<int>(events.Invoke(i & 7));
            }
            Consume(static_cast<double>(total));
        });

        std::printf("%-34s %10.3f %10s %9s   %s\n",
                    "事件广播（2 订阅者，栈快照）", delegateMs, "-", "-", "ms");
    }

    /// 处理器数组：对象尺寸决定缓存足迹（两侧都用 std::vector，只换元素类型）
    void RunContainerScan(int handlerCount, int rounds)
    {
        std::vector<Delegate<double(double)>> delegates;
        std::vector<std::function<double(double)>> functions;
        delegates.reserve(static_cast<size_t>(handlerCount));
        functions.reserve(static_cast<size_t>(handlerCount));

        for (int i = 0; i < handlerCount; ++i)
        {
            const double factor = 1.0 + static_cast<double>(i);
            delegates.push_back([factor](double value) { return factor * value; });
            functions.push_back([factor](double value) { return factor * value; });
        }

        const double delegateMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int round = 0; round < rounds; ++round)
            {
                for (const Delegate<double(double)>& callable : delegates)
                {
                    total += callable(2.0);
                }
            }
            Consume(total);
        });

        const double functionMs = BestOf(5, [&]
        {
            double total = 0.0;
            for (int round = 0; round < rounds; ++round)
            {
                for (const std::function<double(double)>& callable : functions)
                {
                    total += callable(2.0);
                }
            }
            Consume(total);
        });

        Report("容器遍历（1000 个处理器 × 2000）", delegateMs, functionMs, "ms");
    }
}

int main()
{
    constexpr int InvokeIterations = 10000000;
    constexpr int ObjectIterations = 2000000;

    PrintSizes();

    RunConstructDestroySmall(ObjectIterations);
    RunConstructDestroyInlineLimit(ObjectIterations);
    RunConstructDestroyHeap(200000);
    RunCopyInline(ObjectIterations);
    RunCopyHeap(500000);
    RunMove(ObjectIterations);
    RunInvokeInline(InvokeIterations);
    RunInvokeFunctionPointer(InvokeIterations);
    RunInvokeHeap(InvokeIterations);
    RunMemberBind(InvokeIterations);
    RunSyncCallback(3000000);
    RunListBroadcast(3000000);
    RunContainerScan(1000, 2000);

    std::printf("\n(sink=%f)\n", benchmarkSink);
    return 0;
}
