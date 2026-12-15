// ============================================================================
//  第 551 批：打包位集的统计与查找
//  oracle：Any/None 短路、FindFirstSet/FindNextSet 的跨字与起点、尾部无效位、
//  IsSubsetOf 的尺寸与包含关系、Resize 缩小后旧位消失。
// ============================================================================
#include "../ASL/Collections/PackedBitset.h"

static void TestRound551()
{
    using namespace ASL;
    using namespace ASL::Collections;

    CHECK_SECTION("本体551 / 空位集");
    {
        PackedBitset bits(130);
        CHECK(bits.Count() == 0);
        CHECK(bits.None());
        CHECK(!bits.Any());
        CHECK(bits.FindFirstSet() == InvalidIndex);
        CHECK(bits.FindNextSet(0) == InvalidIndex);
        CHECK(bits.FindNextSet(129) == InvalidIndex);
        CHECK(bits.FindNextSet(130) == InvalidIndex);

        PackedBitset zero(0);
        CHECK(zero.BitCount() == 0);
        CHECK(zero.None());
        CHECK(zero.FindFirstSet() == InvalidIndex);
    }

    CHECK_SECTION("本体551 / 跨字查找");
    {
        PackedBitset bits(130);
        bits.Set(0);
        bits.Set(64);
        bits.Set(129);
        CHECK(bits.Any());
        CHECK(!bits.None());
        CHECK(bits.Count() == 3);
        CHECK(bits.FindFirstSet() == 0);
        CHECK(bits.FindNextSet(0) == 0);
        CHECK(bits.FindNextSet(1) == 64);
        CHECK(bits.FindNextSet(64) == 64);
        CHECK(bits.FindNextSet(65) == 129);
        CHECK(bits.FindNextSet(129) == 129);
        CHECK(bits.FindNextSet(130) == InvalidIndex);
        CHECK(bits.FindNextSet(1000) == InvalidIndex);

        bits.Clear(0);
        CHECK(bits.FindFirstSet() == 64);
        bits.Flip(129);
        CHECK(bits.Count() == 1);
        CHECK(bits.FindFirstSet() == 64);
        CHECK(!bits[129]);

        // 字边界两侧
        PackedBitset edge(70);
        edge.Set(63);
        edge.Set(64);
        edge.Set(69);
        CHECK(edge.FindFirstSet() == 63);
        CHECK(edge.FindNextSet(63) == 63);
        CHECK(edge.FindNextSet(64) == 64);
        CHECK(edge.FindNextSet(65) == 69);
    }

    CHECK_SECTION("本体551 / SetAll 与尾部");
    {
        PackedBitset bits(70);
        bits.SetAll();
        // 尾位被掩掉，Count 不会多算
        CHECK(bits.Count() == 70);
        CHECK(bits.FindFirstSet() == 0);
        CHECK(bits.FindNextSet(69) == 69);
        CHECK(bits.FindNextSet(70) == InvalidIndex);

        bits.ClearAll();
        CHECK(bits.None());
        CHECK(bits.FindFirstSet() == InvalidIndex);
    }

    CHECK_SECTION("本体551 / 子集关系");
    {
        PackedBitset small(100);
        small.Set(0);
        small.Set(5);
        PackedBitset large(100);
        large.Set(0);
        large.Set(5);
        large.Set(99);

        CHECK(small.IsSubsetOf(large));
        CHECK(!large.IsSubsetOf(small));
        CHECK(small.IsSubsetOf(small));
        small.Set(99);
        CHECK(small.IsSubsetOf(large));
        small.Set(98);
        CHECK(!small.IsSubsetOf(large));

        PackedBitset differentSize(101);
        CHECK(!small.IsSubsetOf(differentSize));
        CHECK(!differentSize.IsSubsetOf(small));

        PackedBitset empty(100);
        CHECK(empty.IsSubsetOf(small));
        CHECK(small.IsSubsetOf(empty) == false);
    }

    CHECK_SECTION("本体551 / Resize");
    {
        PackedBitset bits(130);
        bits.Set(64);
        bits.Set(129);
        bits.Resize(128);
        CHECK(bits.BitCount() == 128);
        // 129 已被裁掉，64 保留
        CHECK(bits.Count() == 1);
        CHECK(bits.FindFirstSet() == 64);
        CHECK(bits.FindNextSet(65) == InvalidIndex);

        bits.Resize(200);
        CHECK(bits.BitCount() == 200);
        CHECK(bits.Count() == 1);
        CHECK(bits.FindNextSet(128) == InvalidIndex);
        bits.Set(199);
        CHECK(bits.FindNextSet(128) == 199);
    }
}
