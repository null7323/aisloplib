// ============================================================================
//  第 178 批：树与索引（6 模块）
//  oracle：tools/round178_oracle.py
// ============================================================================
#include "../ASL/Algorithms/AvlTreeOrderedSet.h"
#include "../ASL/Algorithms/BTreeMap.h"
#include "../ASL/Text/RopeText.h"
#include "../ASL/Text/PieceTable.h"
#include "../ASL/Collections/LsmMemTable.h"
#include "../ASL/Algorithms/FractalTreeIndex.h"

void TestRound178()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    {
        CHECK_SECTION("算法178 / AVL 有序集合");
        for (const auto& c : AvlNCases)
        {
            Algorithms::AvlTreeOrderedSet tree;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { tree.Insert(op.key); }
                else if (op.kind == 1) { got = tree.Contains(op.key) ? 1 : 0; }
                else if (op.kind == 2) { got = tree.Remove(op.key) ? 1 : 0; }
                else { got = static_cast<Int32>(tree.Count()); }
                CHECK(got == op.expected);
            }
        }
        Algorithms::AvlTreeOrderedSet tree;
        for (int i = 1; i <= 100; ++i) { tree.Insert(i); }
        CHECK(tree.Count() == 100);
        CHECK(tree.Height() <= 8);   // AVL 高度上界约 1.44*log2(n)
    }
    {
        CHECK_SECTION("算法178 / B 树");
        for (const auto& c : BtNCases)
        {
            Algorithms::BTreeMap tree(static_cast<SizeType>(c.order));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { tree.Insert(op.key); }
                else if (op.kind == 1) { got = tree.Contains(op.key) ? 1 : 0; }
                else { got = static_cast<Int32>(tree.Count()); }
                CHECK(got == op.expected);
            }
        }
    }
    {
        CHECK_SECTION("文本178 / Rope 文本");
        for (const auto& c : RopeNCases)
        {
            Text::RopeText rope;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { rope.Append(StringView(op.text)); }
                else if (op.kind == 1) { got = rope.At(static_cast<SizeType>(op.index)); }
                else { got = static_cast<Int32>(rope.Length()); }
                CHECK(got == op.expected);
            }
        }
        Text::RopeText rope;
        rope.Append(StringView("abc"));
        rope.Append(StringView("de"));
        CHECK(rope.ToString() == StringView("abcde"));
        CHECK(rope.ChunkCount() == 2);
    }
    {
        CHECK_SECTION("文本178 / Piece Table");
        for (const auto& c : PtNCases)
        {
            Text::PieceTable table(StringView(c.original));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { table.Insert(static_cast<SizeType>(op.pos), StringView(op.text)); }
                else if (op.kind == 1) { table.Erase(static_cast<SizeType>(op.pos)); }
                else
                {
                    const String text = table.ToString();
                    Int32 sum = 0;
                    for (SizeType k = 0; k < text.Length(); ++k)
                    {
                        sum += static_cast<unsigned char>(text[k]);
                    }
                    got = sum;
                }
                CHECK(got == op.expected);
            }
        }
        Text::PieceTable table(StringView("hello"));
        table.Insert(5, StringView(" world"));
        CHECK(table.ToString() == StringView("hello world"));
        CHECK(table.Length() == 11);
        table.Erase(5);
        CHECK(table.ToString() == StringView("helloworld"));
    }
    {
        CHECK_SECTION("集合178 / LSM 内存表");
        for (const auto& c : MtNCases)
        {
            Collections::LsmMemTable memTable;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { memTable.Put(op.key); }
                else if (op.kind == 1) { got = memTable.Contains(op.key) ? 1 : 0; }
                else { got = static_cast<Int32>(memTable.RangeCount(op.key)); }
                CHECK(got == op.expected);
            }
        }
        Collections::LsmMemTable memTable;
        for (const Int64 v : {5, 3, 9, 1}) { memTable.Put(v); }
        CHECK(memTable.RangeCount(5) == 3);   // 1,3,5
        CHECK(memTable.RangeCount(0) == 0);
    }
    {
        CHECK_SECTION("算法178 / 分形树索引");
        for (const auto& c : FtNCases)
        {
            Algorithms::FractalTreeIndex index(static_cast<SizeType>(c.fanout));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { index.Insert(op.key); }
                else if (op.kind == 1) { got = index.Contains(op.key) ? 1 : 0; }
                else { got = static_cast<Int32>(index.Count()); }
                CHECK(got == op.expected);
            }
        }
    }
}
