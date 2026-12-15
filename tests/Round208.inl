// ============================================================================
//  第 208 轮：通用结构（Trie / 时间戳 KV / 随机集合 / 有序集合，放本体）
//  oracle：tools/round208_oracle.py
//  编写期抓出 bug：Trie 重复插入同一单词时 PrefixCount 虚高 → 幂等跳过。
// ============================================================================
#include "../ASL/Algorithms/TrieAndKeyValue.h"
#include "../ASL/Algorithms/UnionFind.h"

void TestRound208()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("本体208 / Trie");
    for (const auto& c : TrieVCases)
    {
        Algorithms::TrieLite trie;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { trie.Insert(StringView(op.key)); }
            else if (op.kind == 1) { got = trie.Contains(StringView(op.key)) ? 1 : 0; }
            else { got = static_cast<Int32>(trie.CountWithPrefix(StringView(op.key))); }
            CHECK(got == op.expected);
        }
    }

    // 并查集改用核心 UnionFind（本文件不再重复实现）
    CHECK_SECTION("本体208 / 并查集（UnionFind）");
    for (const auto& c : DsuVCases)
    {
        Algorithms::UnionFind dsu(static_cast<SizeType>(c.count));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { (void)dsu.Union(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b)); }
            else if (op.kind == 1) { got = dsu.Connected(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b)) ? 1 : 0; }
            else { got = static_cast<Int32>(dsu.ComponentCount()); }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体208 / 时间戳 KV");
    for (const auto& c : TkVCases)
    {
        Algorithms::TimestampedKeyValue store;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { store.Put(op.key, op.value, op.time); }
            else { got = store.Get(op.key, op.time); }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体208 / 随机集合");
    for (const auto& c : RandSetVCases)
    {
        Algorithms::RandomizedSetLite set(static_cast<UInt64>(c.seed));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { set.Insert(op.value); }
            else if (op.kind == 1) { set.Remove(op.value); }
            else { got = set.GetRandom(); }
            CHECK(got == op.expected);
        }
    }
    CHECK(Algorithms::RandomizedSetLite(1).GetRandom() == -1);

    CHECK_SECTION("本体208 / 有序集合");
    for (const auto& c : SortedVCases)
    {
        Algorithms::SortedSetLite set;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            if (op.kind == 0) { set.Add(op.value); }
            else if (op.kind == 1) { got = set.Contains(op.value) ? 1 : 0; }
            else { got = set.LowerBound(op.value); }
            CHECK(got == op.expected);
        }
    }
}
