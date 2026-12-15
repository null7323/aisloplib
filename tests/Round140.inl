// ============================================================================
//  第 140 轮：跳表有序游标（Cursor + ForEachFrom）
//  定位走跳表层级、推进沿底层链表。正确性基准 = std::sort 过的对照数组；
//  活视图语义用"游标中途插入后续键"的正例锁定。
// ============================================================================
#include "../ASL/Collections/SkipList.h"

namespace Round140Detail
{
    using UInt64List = Collections::List<UInt64>;
    using CursorList = SkipList<UInt64>;

    /// <summary>把游标从当前位置读到末尾的所有键收集出来。</summary>
    inline Collections::List<UInt64> DrainCursor(CursorList::Cursor cursor)
    {
        Collections::List<UInt64> keys;
        while (cursor.IsValid())
        {
            keys.PushBack(static_cast<UInt64>(cursor.Current()));
            cursor.Advance();
        }
        return keys;
    }

    /// <summary>构造 [0, bound) 的升序对照。</summary>
    inline std::vector<UInt64> AscendingReference(UInt64 bound)
    {
        std::vector<UInt64> keys;
        for (UInt64 key = 0; key < bound; ++key)
        {
            keys.push_back(key);
        }
        return keys;
    }

    // ------------------------------------------------------------------
    //  基本定位/推进/末尾语义
    // ------------------------------------------------------------------

    inline void TestCursorBasics()
    {
        CursorList list;
        // 空表：两种构造都立即无效
        CHECK(!CursorList::Cursor(list).IsValid());
        CHECK(!CursorList::Cursor(list, 1).IsValid());

        for (UInt64 key : {10ull, 20ull, 30ull, 40ull})
        {
            CHECK(list.Insert(key));
        }

        // 从最小键开始 = 全量升序
        const Collections::List<UInt64> all = DrainCursor(CursorList::Cursor(list));
        CHECK(all.Count() == 4);
        CHECK(all[0] == 10u && all[1] == 20u && all[2] == 30u && all[3] == 40u);

        // 精确命中：定位到该键
        CursorList::Cursor at30(list, 30);
        CHECK(at30.IsValid());
        CHECK(at30.Current() == 30u);
        at30.Advance();
        CHECK(at30.IsValid() && at30.Current() == 40u);
        at30.Advance();
        CHECK(!at30.IsValid());
        at30.Advance();   // 越过末尾后可重复调用（幂等）
        CHECK(!at30.IsValid());

        // 位置夹在中间：定位到首个 ≥ start 的键
        const Collections::List<UInt64> from25 = DrainCursor(CursorList::Cursor(list, 25));
        CHECK(from25.Count() == 2);
        CHECK(from25[0] == 30u && from25[1] == 40u);

        // start 大于全部键 → 无效；start 小于全部键 → 从最小开始
        CHECK(!CursorList::Cursor(list, 41).IsValid());
        const Collections::List<UInt64> from0 = DrainCursor(CursorList::Cursor(list, 0));
        CHECK(from0.Count() == 4);

        // ForEachFrom 与 ForEach 全量一致（起点取最小键）
        std::vector<UInt64> forEachKeys;
        list.ForEach([&forEachKeys](const UInt64& key) { forEachKeys.push_back(key); });
        std::vector<UInt64> forEachFromKeys;
        list.ForEachFrom(0ull, [&forEachFromKeys](const UInt64& key) {
            forEachFromKeys.push_back(key);
        });
        CHECK(forEachKeys == forEachFromKeys);
        // ForEachFrom 的范围过滤
        std::vector<UInt64> rangedKeys;
        list.ForEachFrom(25ull, [&rangedKeys](const UInt64& key) {
            rangedKeys.push_back(key);
        });
        CHECK(rangedKeys.size() == 2 && rangedKeys[0] == 30u);
    }

    // ------------------------------------------------------------------
    //  活视图：游标中途插入"当前位置之后"的键会出现在后续 Advance 里
    // ------------------------------------------------------------------

    inline void TestCursorLiveView()
    {
        CursorList list;
        list.Insert(10);
        list.Insert(30);

        CursorList::Cursor cursor(list, 10);
        CHECK(cursor.Current() == 10u);
        cursor.Advance();
        CHECK(cursor.Current() == 30u);
        cursor.Advance();
        CHECK(!cursor.IsValid());   // 走到末尾

        // 重来一遍：在 10 与 30 之间插入 20 → 推进时应遇到 20
        CursorList::Cursor live(list, 10);
        CHECK(live.Current() == 10u);
        CHECK(list.Insert(20));
        live.Advance();
        CHECK(live.IsValid() && live.Current() == 20u);
        live.Advance();
        CHECK(live.IsValid() && live.Current() == 30u);
        live.Advance();
        CHECK(!live.IsValid());
    }

    // ------------------------------------------------------------------
    //  随机对拍：游标序列 == std::sort 过的对照（多个起点）
    // ------------------------------------------------------------------

    inline void TestCursorRandomized()
    {
        constexpr SizeType keyCount = 2000;
        constexpr UInt64 bound = 1000;

        CursorList list;
        std::vector<UInt64> reference;
        std::mt19937 generator(20261129);
        for (SizeType i = 0; i < keyCount; ++i)
        {
            const UInt64 key = generator() % bound;
            if (list.Insert(key))
            {
                reference.push_back(key);
            }
        }
        std::sort(reference.begin(), reference.end());
        CHECK(reference.size() == list.Count());

        // 全量游标 == 排序对照
        const Collections::List<UInt64> all = DrainCursor(CursorList::Cursor(list));
        CHECK(all.Count() == reference.size());
        bool allMatch = true;
        for (SizeType i = 0; i < reference.size(); ++i)
        {
            allMatch = allMatch && static_cast<UInt64>(all[i]) == reference[i];
        }
        CHECK(allMatch);

        // 多个随机起点：游标序列 == 排序对照的 ≥ start 子序列
        for (int trial = 0; trial < 50; ++trial)
        {
            const UInt64 start = generator() % (bound + 100u);
            const Collections::List<UInt64> drained =
                DrainCursor(CursorList::Cursor(list, start));
            std::vector<UInt64> expected;
            for (UInt64 key : reference)
            {
                if (key >= start)
                {
                    expected.push_back(key);
                }
            }
            bool match = drained.Count() == expected.size();
            for (SizeType i = 0; match && i < expected.size(); ++i)
            {
                match = static_cast<UInt64>(drained[i]) == expected[i];
            }
            CHECK(match);
        }
    }
}

/// <summary>
/// 第 140 轮测试入口：跳表有序游标（定位/推进/活视图/随机对拍）。
/// </summary>
inline void TestRound140()
{
    Round140Detail::TestCursorBasics();
    Round140Detail::TestCursorLiveView();
    Round140Detail::TestCursorRandomized();
}
