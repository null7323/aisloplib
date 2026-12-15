// ============================================================================
//  第 303 轮：连通域标记（1 文件 / 2 能力，本体 Numerics）
//  oracle：tools/round303_oracle.py
//  两遍扫描 + 并查集，标签按出现顺序重排。
// ============================================================================
#include "../ASL/Numerics/ConnectedComponents.h"

void TestRound303()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体303 / 标签与分量统计对拍");
    for (const auto& c : Cc303Cases)
    {
        const SizeType width = static_cast<SizeType>(c.width);
        const SizeType height = static_cast<SizeType>(c.height);
        UInt32 labels[36] = {};
        const SizeType components = ConnectedComponents::Label(
            c.mask, width, height, labels, c.eight != 0);
        CHECK(static_cast<int>(components) == c.components);
        for (int i = 0; i < c.width * c.height; ++i)
        {
            CHECK(labels[i] == c.labels[i]);
        }
        ComponentStats stats[6] = {};
        ConnectedComponents::Collect(labels, width, height, stats, 6);
        for (int i = 0; i < c.components; ++i)
        {
            CHECK(stats[i].Area == static_cast<SizeType>(c.areas[i]));
        }
    }

    CHECK_SECTION("本体303 / 4 vs 8 连通、包围盒与空输入");
    {
        // 对角相接的两块：4 连通是两个分量，8 连通是一个
        const UInt8 mask[9] = {1, 0, 0,
                               0, 1, 0,
                               0, 0, 1};
        UInt32 four[9] = {};
        UInt32 eight[9] = {};
        CHECK(ConnectedComponents::Label(mask, 3, 3, four, false) == 3);
        CHECK(ConnectedComponents::Label(mask, 3, 3, eight, true) == 1);

        const UInt8 block[9] = {1, 1, 0,
                                1, 1, 0,
                                0, 0, 1};
        UInt32 labels[9] = {};
        CHECK(ConnectedComponents::Label(block, 3, 3, labels, false) == 2);
        ComponentStats stats[2] = {};
        CHECK(ConnectedComponents::Collect(labels, 3, 3, stats, 2) == 2);
        CHECK(stats[0].Area == 4);
        CHECK(stats[0].MinX == 0 && stats[0].MaxX == 1);
        CHECK(stats[0].MinY == 0 && stats[0].MaxY == 1);
        CHECK(stats[1].Area == 1);
        CHECK(stats[1].MinX == 2 && stats[1].MinY == 2);

        UInt32 untouched[4] = {};
        CHECK(ConnectedComponents::Label(nullptr, 2, 2, untouched, false) == 0);
        CHECK(ConnectedComponents::Label(mask, 0, 3, untouched, false) == 0);
        CHECK(ConnectedComponents::Label(mask, 3, 3, nullptr, false) == 0);
        CHECK(ConnectedComponents::Collect(nullptr, 3, 3, stats, 2) == 0);
    }
}
