#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Runtime/Random.h
//  伪随机数生成器（对应 System.Random）
//
//  与 Cryptography::Random 的分工：
//    * Cryptography::Random 是对抗性场景用的（密钥、盐、nonce），
//      底层还混入了系统熵源，速度较慢；
//    * 这里的 Random 服务于模拟、抽奖、测试数据、游戏逻辑等非安全场景，
//      底层是 xoshiro256**，单次调用几个时钟周期。
//
//  显式说明：不要用它生成密钥或一次性口令——可预测序列一旦被观察，
//  后续输出就全部可推算。
// ============================================================================

#include "../Core/Types.h"
#include "../Cryptography/Random.h"
#include "../Collections/List.h"
#include "../Collections/Span.h"

#include "Exceptions.h"

#include <chrono>
#include <cmath>
#include <utility>

namespace ASL::Runtime
{
    /// <summary>类型 <c>Random</c>：职责与用法见下列公开成员。</summary>
    class Random
    {
    private:
        /// <summary>保存 <c>generator</c> 的状态；类型与取值范围见声明。</summary>
        Cryptography::Xoshiro256StarStar generator;

    public:
        /// <summary>用时间与栈地址混合出种子：不同线程/进程不会拿到同一序列</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Random() noexcept
            : generator(MixSeed())
        {}

        /// <summary>提供 <c>Random</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Random(Int64 seed) noexcept
            : generator(static_cast<UInt64>(seed))
        {}

        /// <summary>构造 <c>Random</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Random&amp;</c>。</param>
        Random(const Random&) = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Random& operator=(const Random&) = default;

        /// <summary>对应 Random.Shared（.NET 6+）：线程局部的共享实例</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Random& Shared() noexcept
        {
            static thread_local Random instance(MixSeed());
            return instance;
        }

        template <typename T>
        /// <summary>对应 Random.GetItems：有放回地均匀抽取 count 项（.NET 口径）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<T> GetItems(const Collections::List<T>& source, SizeType count)
        {
            return GetItems(Collections::Span<const T>(source.Data(), source.Count()), count);
        }

        template <typename T>
        /// <summary>对应 Random.GetItems(ReadOnlySpan&lt;T&gt;, int)：有放回抽样。</summary>
        /// <param name="choices">候选集合视图。</param>
        /// <param name="count">抽取次数。</param>
        /// <returns>抽样结果。</returns>
        [[nodiscard]] Collections::List<T> GetItems(Collections::Span<const T> choices, SizeType count)
        {
            Collections::List<T> result;
            if (choices.IsEmpty() || count == 0)
            {
                return result;
            }
            result.Reserve(count);
            const Int32 choicesCount = static_cast<Int32>(choices.Count());
            for (SizeType i = 0; i < count; ++i)
            {
                result.PushBack(choices[static_cast<SizeType>(Next(choicesCount))]);
            }
            return result;
        }

        template <typename T>
        /// <summary>对应 Random.GetItems(ReadOnlySpan&lt;T&gt;, Span&lt;T&gt;)：写入调用方缓冲区。</summary>
        /// <param name="choices">候选集合视图。</param>
        /// <param name="destination">目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void GetItems(Collections::Span<const T> choices, Collections::Span<T> destination)
        {
            if (choices.IsEmpty() || destination.IsEmpty())
            {
                return;
            }
            const Int32 choicesCount = static_cast<Int32>(choices.Count());
            for (SizeType i = 0; i < destination.Count(); ++i)
            {
                destination[i] = choices[static_cast<SizeType>(Next(choicesCount))];
            }
        }

        template <typename T>
        /// <summary>对应 Random.Shuffle：原地洗牌</summary>
        /// <param name="items">元素序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Shuffle(Collections::List<T>& items)
        {
            Shuffle(Collections::Span<T>(items.Data(), items.Count()));
        }

        template <typename T>
        /// <summary>对应 Random.Shuffle(Span&lt;T&gt;)：原地洗牌，零分配。</summary>
        /// <param name="items">待洗牌的视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Shuffle(Collections::Span<T> items)
        {
            for (SizeType i = items.Count(); i > 1; --i)
            {
                const SizeType pick = static_cast<SizeType>(Next(static_cast<Int32>(i)));
                const T temporary = std::move(items[i - 1]);
                items[i - 1] = std::move(items[pick]);
                items[pick] = std::move(temporary);
            }
        }

        /// <summary>提供 <c>MixSeed</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 MixSeed() noexcept
        {
            UInt64 clock = static_cast<UInt64>(
                std::chrono::high_resolution_clock::now().time_since_epoch().count());
            UInt64 local = reinterpret_cast<UInt64>(&clock);
            UInt64 mixed = clock ^ (local * 0x9E3779B97F4A7C15ull);
            mixed ^= mixed >> 33;
            mixed *= 0xFF51AFD7ED558CCDull;
            mixed ^= mixed >> 29;
            return mixed;
        }

        // --------------------------------------------------------------------
        //  整数
        // --------------------------------------------------------------------
        /// <summary>[0, Int32.MaxValue)</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Next()
        {
            return static_cast<Int32>(generator.NextBelow(static_cast<UInt64>(NumericLimits::MaxValue<Int32>())));
        }

        /// <summary>[0, maxValue)；maxValue &lt;= 0 抛 ArgumentOutOfRangeException</summary>
        /// <param name="maxValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Next(Int32 maxValue)
        {
            if (maxValue < 0)
            {
                Runtime::ThrowHelper::Throw<ArgumentOutOfRangeException>(String("maxValue"));
            }
            if (maxValue <= 1)
            {
                return 0;
            }
            return static_cast<Int32>(generator.NextBelow(static_cast<UInt64>(maxValue)));
        }

        /// <summary>[minValue, maxValue)；区间非法抛 ArgumentOutOfRangeException</summary>
        /// <param name="minValue">其类型与用途由方法签名决定。</param>
        /// <param name="maxValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Next(Int32 minValue, Int32 maxValue)
        {
            if (minValue > maxValue)
            {
                Runtime::ThrowHelper::Throw<ArgumentOutOfRangeException>(String("minValue"));
            }
            UInt64 span = static_cast<UInt64>(static_cast<Int64>(maxValue) - minValue);
            if (span == 0)
            {
                return minValue;
            }
            return static_cast<Int32>(minValue + static_cast<Int64>(generator.NextBelow(span)));
        }

        /// <summary>提供 <c>NextInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 NextInt64()
        {
            return static_cast<Int64>(generator.Next() & 0x7FFFFFFFFFFFFFFFull);
        }

        /// <summary>提供 <c>NextInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="maxValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 NextInt64(Int64 maxValue)
        {
            if (maxValue < 0)
            {
                Runtime::ThrowHelper::Throw<ArgumentOutOfRangeException>(String("maxValue"));
            }
            return maxValue <= 1 ? 0 : generator.NextInt64(0, maxValue);
        }

        /// <summary>提供 <c>NextInt64</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="minValue">其类型与用途由方法签名决定。</param>
        /// <param name="maxValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 NextInt64(Int64 minValue, Int64 maxValue)
        {
            if (minValue > maxValue)
            {
                Runtime::ThrowHelper::Throw<ArgumentOutOfRangeException>(String("minValue"));
            }
            return generator.NextInt64(minValue, maxValue);
        }

        // --------------------------------------------------------------------
        //  浮点
        // --------------------------------------------------------------------
        /// <summary>[0.0, 1.0)</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double NextDouble()
        {
            return generator.NextDouble();
        }

        /// <summary>[0.0, 1.0)</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] float NextSingle()
        {
            return static_cast<float>(generator.NextDouble());
        }

        /// <summary>[0.0, 1.0)</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double Sample() noexcept
        {
            return generator.NextDouble();
        }

        /// <summary>正态分布（Box–Muller），常用来造测试数据</summary>
        /// <param name="mean">其类型与用途由方法签名决定。</param>
        /// <param name="standardDeviation">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double NextGaussian(double mean = 0.0, double standardDeviation = 1.0)
        {
            double u1 = 1.0 - generator.NextDouble();   // 避免 log(0)
            double u2 = generator.NextDouble();
            double standard = std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * 3.14159265358979323846 * u2);
            return mean + standardDeviation * standard;
        }

        // --------------------------------------------------------------------
        //  字节
        // --------------------------------------------------------------------
        /// <summary>提供 <c>NextBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void NextBytes(void* destination, SizeType length) noexcept
        {
            generator.FillBytes(destination, length);
        }

        /// <summary>对应 Random.NextBytes(Span&lt;byte&gt;)：零分配填充字节视图。</summary>
        /// <param name="destination">目标字节视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void NextBytes(Collections::Span<Byte> destination) noexcept
        {
            if (!destination.IsEmpty())
            {
                generator.FillBytes(destination.Data(), destination.Count());
            }
        }

        /// <summary>提供 <c>NextBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void NextBytes(Collections::List<Byte>& buffer)
        {
            if (buffer.Count() != 0)
            {
                generator.FillBytes(buffer.Data(), buffer.Count());
            }
        }
    };
}  // namespace ASL::Runtime
