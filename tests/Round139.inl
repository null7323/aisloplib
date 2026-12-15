// ============================================================================
//  第 139 轮：SPSC 无锁环形缓冲（缓存行对齐 + 单调游标）
//  单线程语义精确断言（FIFO/满/空/回绕/计数值），双线程压力测试验证
//  无丢失、无重复、无乱序（确定性结果：序列号严格递增且总和匹配）。
// ============================================================================
#include "../ASL/Collections/Concurrent/SpscRingBuffer.h"
#include "../ASL/String.h"

namespace Round139Detail
{
    namespace CC = Collections::Concurrent;

    // ------------------------------------------------------------------
    //  单线程语义：FIFO / 满 / 空 / 回绕
    // ------------------------------------------------------------------

    inline void TestSpscSemantics()
    {
        CC::SpscRingBuffer<int> buffer(4);
        CHECK(buffer.Capacity() == 4);
        CHECK(buffer.IsEmpty());
        CHECK(buffer.Count() == 0);

        // 空缓冲：TryPop 立即失败
        int value = 0;
        CHECK(!buffer.TryPop(value));

        // 填满：Count 逐个增长，满了 TryPush 立即失败（不覆盖）
        for (int i = 0; i < 4; ++i)
        {
            CHECK(buffer.TryPush(i + 1));
            CHECK(buffer.Count() == static_cast<SizeType>(i + 1));
        }
        CHECK(!buffer.TryPush(99));
        CHECK(buffer.Count() == 4);
        CHECK(!buffer.IsEmpty());

        // FIFO：取出顺序与压入一致
        for (int i = 0; i < 4; ++i)
        {
            CHECK(buffer.TryPop(value));
            CHECK(value == i + 1);
        }
        CHECK(buffer.IsEmpty());
        CHECK(buffer.Count() == 0);

        // 回绕：游标越过容量后仍严格 FIFO
        for (int round = 0; round < 5; ++round)
        {
            for (int i = 0; i < 4; ++i)
            {
                CHECK(buffer.TryPush(round * 4 + i));
            }
            for (int i = 0; i < 4; ++i)
            {
                CHECK(buffer.TryPop(value));
                CHECK(value == round * 4 + i);
            }
        }
        CHECK(buffer.IsEmpty());
    }

    // ------------------------------------------------------------------
    //  值语义：非平凡类型（String）拷贝完整性
    // ------------------------------------------------------------------

    inline void TestSpscValueSemantics()
    {
        CC::SpscRingBuffer<String> buffer(3);
        CHECK(buffer.TryPush(String("alpha")));
        CHECK(buffer.TryPush(String("beta-gamma-delta")));
        String out;
        CHECK(buffer.TryPop(out));
        CHECK(out == String("alpha"));
        CHECK(buffer.TryPop(out));
        CHECK(out == String("beta-gamma-delta"));
        CHECK(buffer.IsEmpty());
    }

    // ------------------------------------------------------------------
    //  双线程压力：10 万条序列号，无丢失 / 无重复 / 无乱序
    // ------------------------------------------------------------------

    inline void TestSpscTwoThreadStress()
    {
        constexpr UInt64 total = 100000u;
        CC::SpscRingBuffer<UInt64> buffer(7);   // 小容量强制大量回绕

        UInt64 produced = 0;
        UInt64 consumed = 0;
        bool producerFailed = false;
        bool consumerFailed = false;
        bool orderBroken = false;
        UInt64 expected = 1;
        const UInt64 totalUint = total;

        std::thread producer([&]() {
            while (produced < totalUint)
            {
                if (buffer.TryPush(produced + 1))
                {
                    ++produced;
                }
                else
                {
                    std::this_thread::yield();
                }
            }
        });
        std::thread consumer([&]() {
            UInt64 value = 0;
            while (consumed < totalUint)
            {
                if (buffer.TryPop(value))
                {
                    if (value != expected)
                    {
                        orderBroken = true;
                        break;
                    }
                    ++expected;
                    ++consumed;
                }
                else
                {
                    std::this_thread::yield();
                }
            }
        });
        producer.join();
        consumer.join();

        CHECK(!producerFailed);
        CHECK(!consumerFailed);
        CHECK(!orderBroken);
        CHECK(produced == total);
        CHECK(consumed == total);
        CHECK(expected == total + 1);
        CHECK(buffer.IsEmpty());
        CHECK(buffer.Count() == 0);
        // 收尾后仍可用：压满 → 取空
        for (UInt64 i = 0; i < 7; ++i)
        {
            CHECK(buffer.TryPush(i));
        }
        CHECK(!buffer.TryPush(99));
        UInt64 last = 0;
        for (UInt64 i = 0; i < 7; ++i)
        {
            CHECK(buffer.TryPop(last));
            CHECK(last == i);
        }
    }

    // ------------------------------------------------------------------
    //  分块生产/消费节奏（生产快于消费、消费快于生产两阶段交替）
    // ------------------------------------------------------------------

    inline void TestSpscBurstPattern()
    {
        CC::SpscRingBuffer<String> buffer(8);
        // 生产 5 个（未满）→ 消费 2 个（剩 3）→ 再生产 5 个补满（另 3 个被拒）
        for (int i = 0; i < 5; ++i)
        {
            CHECK(buffer.TryPush(String("p") + String(std::to_string(i).c_str())));
        }
        CHECK(buffer.Count() == 5);
        String out;
        CHECK(buffer.TryPop(out) && out == String("p0"));
        CHECK(buffer.TryPop(out) && out == String("p1"));
        CHECK(buffer.Count() == 3);
        for (int i = 5; i < 10; ++i)
        {
            CHECK(buffer.TryPush(String("p") + String(std::to_string(i).c_str())));
        }
        for (int i = 10; i < 13; ++i)
        {
            CHECK(!buffer.TryPush(String("p") + String(std::to_string(i).c_str())));
        }
        CHECK(buffer.Count() == 8);
        CHECK(!buffer.TryPush(String("overflow")));
        // 顺序核对：p2..p9（FIFO 在回绕下不变）
        static const char* const expected[8] = {"p2", "p3", "p4", "p5",
                                                "p6", "p7", "p8", "p9"};
        for (int i = 0; i < 8; ++i)
        {
            CHECK(buffer.TryPop(out));
            CHECK(out == String(expected[i]));
        }
        CHECK(buffer.IsEmpty());
    }
}

/// <summary>
/// 第 139 轮测试入口：SPSC 无锁环形缓冲（语义/值类型/双线程压力/节奏交替）。
/// </summary>
inline void TestRound139()
{
    Round139Detail::TestSpscSemantics();
    Round139Detail::TestSpscValueSemantics();
    Round139Detail::TestSpscTwoThreadStress();
    Round139Detail::TestSpscBurstPattern();
}
