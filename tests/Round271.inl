// ============================================================================
//  第 271 轮：代码格式化 / 卷积内核 / BVH 射线包 / 区间扫描经典题
//  oracle：tools/round271_oracle.py（区间扫描 + 卷积 + 盒式模糊）。
//  格式化器与 BVH 包遍历使用手写期望与逐通道对照（真值在测试内独立计算）。
// ============================================================================
#include "../ASL/CodeDom/CodeFormatter.h"
#include "../ASL/Numerics/Convolution.h"
#include "../ASL/Graphics/Bvh.h"
#include "../Extension/Algorithms/IntervalSweepClassics.h"

#include <cmath>

namespace
{
    /// <summary>浮点近似比较（相对 + 绝对）。</summary>
    bool NearlyEqual271(::ASL::Float32 actual, ::ASL::Float32 expected,
                        ::ASL::Float32 tolerance = 1.0e-4f)
    {
        const ::ASL::Float32 difference = std::fabs(actual - expected);
        const ::ASL::Float32 scale = 1.0f + std::fabs(expected);
        return difference <= tolerance * scale;
    }

    /// <summary>调用格式化器的便捷包装。</summary>
    ::ASL::String Format271(const char* source,
                            const ::ASL::CodeDom::CodeFormatterOptions& options =
                                ::ASL::CodeDom::CodeFormatterOptions{})
    {
        return ::ASL::CodeDom::CodeFormatter::Format(::ASL::StringView(source), options);
    }

    /// <summary>逐字符比较格式化结果并报告差异位置。</summary>
    void CheckFormat271(const ::ASL::String& actual, const char* expected, int line)
    {
        const ::ASL::StringView actualView(actual);
        const ::ASL::StringView expectedView(expected);
        bool equal = actualView.Length() == expectedView.Length();
        ::ASL::SizeType mismatch = 0;
        if (equal)
        {
            for (::ASL::SizeType i = 0; i < actualView.Length(); ++i)
            {
                if (actualView[i] != expectedView[i])
                {
                    equal = false;
                    mismatch = i;
                    break;
                }
            }
        }
        (void)mismatch;
        ::RecordCheck(equal, "Round271 格式化文本一致", __FILE__, line);
    }
}  // namespace

void TestRound271()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::CodeBraceStyle;
    using CodeDom::CodeFormatter;
    using CodeDom::CodeFormatterOptions;
    using Numerics::Convolution;
    using Graphics::Bvh;
    using Graphics::BvhAabb;
    using Graphics::BvhHit;
    using Graphics::BvhRayPacket;
    using Algorithms::IntervalSweepClassics;

    CHECK_SECTION("CodeDom271 / 格式化：Allman 与紧凑输入");
    {
        CodeFormatterOptions options;
        options.BraceStyle = CodeBraceStyle::Allman;
        options.IndentWidth = 4;
        CHECK(Format271("", options).Length() == 0);
        CHECK(Format271("   \n\t\n", options).Length() == 0);
        const String formatted = Format271(
            "int main(){int x=1;if(x>0){x++;}return x;}", options);
        CheckFormat271(formatted,
            "int main()\n"
            "{\n"
            "    int x=1;\n"
            "    if(x>0)\n"
            "    {\n"
            "        x++;\n"
            "    }\n"
            "    return x;\n"
            "}\n", __LINE__);

        // 已规范化的代码应保持不变（幂等）。
        const String again = CodeFormatter::Format(StringView(formatted), options);
        CHECK(StringView(again) == StringView(formatted));

        // 嵌套结构体与空块。
        const String nested = Format271("struct S{int x;struct T{int y;};};", options);
        CheckFormat271(nested,
            "struct S\n"
            "{\n"
            "    int x;\n"
            "    struct T\n"
            "    {\n"
            "        int y;\n"
            "    };\n"
            "};\n", __LINE__);
    }

    CHECK_SECTION("CodeDom271 / 格式化：K&R 与 else 衔接");
    {
        CodeFormatterOptions options;
        options.BraceStyle = CodeBraceStyle::Knr;
        options.IndentWidth = 2;
        const String formatted = Format271(
            "int f(){if(a){g();}else{h();}while(a){a--;}return 0;}", options);
        CheckFormat271(formatted,
            "int f() {\n"
            "  if(a) {\n"
            "    g();\n"
            "  } else {\n"
            "    h();\n"
            "  }\n"
            "  while(a) {\n"
            "    a--;\n"
            "  }\n"
            "  return 0;\n"
            "}\n", __LINE__);

        // 初始化列表保持内联，逗号后补空格。
        const String init = Format271("int a[]={1,2,3};", options);
        CheckFormat271(init, "int a[]={1, 2, 3};\n", __LINE__);
    }

    CHECK_SECTION("CodeDom271 / 格式化：注释 / 空行 / 预处理");
    {
        CodeFormatterOptions options;
        options.BraceStyle = CodeBraceStyle::Allman;
        options.MaxBlankLines = 1;
        const String text = Format271(
            "// head\n"
            "int x; // tail\n"
            "/* block */\n"
            "\n"
            "\n"
            "int y;\n", options);
        CheckFormat271(text,
            "// head\n"
            "int x; // tail\n"
            "/* block */\n"
            "\n"
            "int y;\n", __LINE__);

        const String preprocessor = Format271(
            "#include <vector>\n"
            "\n"
            "\n"
            "#define  LIMIT  10\n"
            "int a ;\n", options);
        CheckFormat271(preprocessor,
            "#include <vector>\n"
            "\n"
            "#define  LIMIT  10\n"
            "int a;\n", __LINE__);

        CodeFormatterOptions noBlank;
        noBlank.MaxBlankLines = 0;
        const String compact = Format271("int a;\n\n\nint b;\n", noBlank);
        CheckFormat271(compact, "int a;\nint b;\n", __LINE__);

        // 字符串与字符字面量里的花括号、分号、注释符不得被当作语法。
        const String literal = Format271(
            "const char* s=\"{ ; } // not comment\";int c=0;", options);
        CheckFormat271(literal,
            "const char* s=\"{ ; } // not comment\";\n"
            "int c=0;\n", __LINE__);

        // 相邻运算符保持相邻（`++`、`->`、`::` 不被空格拆开）。
        const String operators = Format271("int z=a+++b;m->n=ns::v;", options);
        CheckFormat271(operators,
            "int z=a+++b;\n"
            "m->n=ns::v;\n", __LINE__);

        // for 头内的分号不换行。
        const String loop = Format271("for(int i=0;i<3;i++){f(i);}", options);
        CheckFormat271(loop,
            "for(int i=0; i<3; i++)\n"
            "{\n"
            "    f(i);\n"
            "}\n", __LINE__);
    }

    CHECK_SECTION("Numerics271 / 一维卷积（标量 vs 向量 vs oracle）");
    for (const auto& c : Round271Conv1DCases)
    {
        Float32 input[16] = {};
        Float32 kernel[8] = {};
        Float32 output[16] = {};
        Float32 simd[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i) { input[i] = c.Input[i]; }
        for (UInt32 i = 0; i < c.KernelSize && i < 8; ++i) { kernel[i] = c.Kernel[i]; }
        for (UInt32 i = 0; i < 16; ++i) { output[i] = 7.0f; simd[i] = 7.0f; }
        Convolution::Convolve1D(input, c.Count, kernel, c.KernelSize, output);
        Convolution::Convolve1DSimd(input, c.Count, kernel, c.KernelSize, simd);
        if (c.Count == 0)
        {
            CHECK(output[0] == 7.0f);
            CHECK(simd[0] == 7.0f);
            continue;
        }
        for (UInt32 i = 0; i < c.Count; ++i)
        {
            CHECK(NearlyEqual271(output[i], c.Expected[i]));
            CHECK(NearlyEqual271(simd[i], c.Expected[i]));
            CHECK(NearlyEqual271(simd[i], output[i], 1.0e-5f));
        }
    }

    CHECK_SECTION("Numerics271 / 二维直接卷积");
    for (const auto& c : Round271Conv2DCases)
    {
        Float32 input[32] = {};
        Float32 kernel[16] = {};
        Float32 output[32] = {};
        for (UInt32 i = 0; i < c.Width * c.Height && i < 32; ++i) { input[i] = c.Input[i]; }
        for (UInt32 i = 0; i < c.KernelWidth * c.KernelHeight && i < 16; ++i)
        {
            kernel[i] = c.Kernel[i];
        }
        Convolution::Convolve2D(input, c.Width, c.Height, kernel,
                                c.KernelWidth, c.KernelHeight, output);
        for (UInt32 i = 0; i < c.Width * c.Height; ++i)
        {
            CHECK(NearlyEqual271(output[i], c.Expected[i]));
        }
    }

    CHECK_SECTION("Numerics271 / 可分离卷积");
    for (const auto& c : Round271SeparableCases)
    {
        Float32 input[32] = {};
        Float32 rowKernel[8] = {};
        Float32 columnKernel[8] = {};
        Float32 output[32] = {};
        for (UInt32 i = 0; i < c.Width * c.Height && i < 32; ++i) { input[i] = c.Input[i]; }
        for (UInt32 i = 0; i < c.RowSize && i < 8; ++i) { rowKernel[i] = c.RowKernel[i]; }
        for (UInt32 i = 0; i < c.ColumnSize && i < 8; ++i)
        {
            columnKernel[i] = c.ColumnKernel[i];
        }
        Convolution::Convolve2DSeparable(input, c.Width, c.Height, rowKernel, c.RowSize,
                                         columnKernel, c.ColumnSize, output);
        for (UInt32 i = 0; i < c.Width * c.Height; ++i)
        {
            CHECK(NearlyEqual271(output[i], c.Expected[i]));
        }
    }

    CHECK_SECTION("Numerics271 / 可分离 == 外积二维直接");
    {
        Float32 input[24] = {
            1, -2, 3, 0.5f, 4, -5,
            6, 7, -8, 9, 0.25f, -1,
            2, 3, 4, -5, 6, 7,
            -8, 9, 10, 11, -12, 13};
        const Float32 rowKernel[3] = {1.0f, 2.0f, 1.0f};
        const Float32 columnKernel[3] = {0.5f, 0.0f, -0.5f};
        Float32 outer[9] = {};
        for (UInt32 ky = 0; ky < 3; ++ky)
        {
            for (UInt32 kx = 0; kx < 3; ++kx)
            {
                outer[ky * 3 + kx] = columnKernel[ky] * rowKernel[kx];
            }
        }
        Float32 direct[24] = {};
        Float32 separable[24] = {};
        Convolution::Convolve2D(input, 4, 6, outer, 3, 3, direct);
        Convolution::Convolve2DSeparable(input, 4, 6, rowKernel, 3, columnKernel, 3, separable);
        for (UInt32 i = 0; i < 24; ++i)
        {
            CHECK(NearlyEqual271(direct[i], separable[i], 1.0e-5f));
        }
    }

    CHECK_SECTION("Numerics271 / 盒式模糊");
    for (const auto& c : Round271BoxCases)
    {
        Float32 input[32] = {};
        Float32 output[32] = {};
        for (UInt32 i = 0; i < c.Width * c.Height && i < 32; ++i) { input[i] = c.Input[i]; }
        Convolution::BoxBlur2D(input, c.Width, c.Height, c.Radius, output);
        for (UInt32 i = 0; i < c.Width * c.Height; ++i)
        {
            CHECK(NearlyEqual271(output[i], c.Expected[i]));
        }
        // 独立暴力窗口重算（逐像素裁边平均）。
        for (UInt32 y = 0; y < c.Height; ++y)
        {
            for (UInt32 x = 0; x < c.Width; ++x)
            {
                const UInt32 top = (y > c.Radius) ? y - c.Radius : 0;
                const UInt32 bottom = (y + c.Radius < c.Height) ? y + c.Radius : c.Height - 1;
                const UInt32 left = (x > c.Radius) ? x - c.Radius : 0;
                const UInt32 right = (x + c.Radius < c.Width) ? x + c.Radius : c.Width - 1;
                Float32 sum = 0.0f;
                UInt32 samples = 0;
                for (UInt32 sy = top; sy <= bottom; ++sy)
                {
                    for (UInt32 sx = left; sx <= right; ++sx)
                    {
                        sum += c.Input[sy * c.Width + sx];
                        ++samples;
                    }
                }
                CHECK(NearlyEqual271(output[y * c.Width + x],
                                     sum / static_cast<Float32>(samples)));
            }
        }
    }

    CHECK_SECTION("Numerics271 / 非法参数");
    {
        Float32 sample[4] = {1, 2, 3, 4};
        Float32 kernel[2] = {1, 1};
        Float32 output[4] = {9, 9, 9, 9};
        Convolution::Convolve1D(nullptr, 4, kernel, 2, output);
        Convolution::Convolve1DSimd(sample, 4, nullptr, 2, output);
        Convolution::Convolve1D(sample, 0, kernel, 2, output);
        Convolution::Convolve2D(sample, 2, 2, kernel, 0, 0, output);
        Convolution::BoxBlur2D(nullptr, 2, 2, 1, output);
        CHECK(output[0] == 9.0f);
        CHECK(output[3] == 9.0f);
        CHECK(Convolution::SimdAvailable());
    }

    CHECK_SECTION("扩展271 / 会议室");
    for (const auto& c : Round271MeetingCases)
    {
        Int32 intervals[32] = {};
        for (UInt32 i = 0; i < c.Count * 2 && i < 32; ++i) { intervals[i] = c.Intervals[i]; }
        CHECK(static_cast<long long>(IntervalSweepClassics::MinMeetingRooms(
                  c.Count == 0 ? nullptr : intervals, c.Count)) == c.Expected);
    }

    CHECK_SECTION("扩展271 / 被覆盖区间");
    for (const auto& c : Round271CoveredCases)
    {
        Int32 intervals[32] = {};
        for (UInt32 i = 0; i < c.Count * 2 && i < 32; ++i) { intervals[i] = c.Intervals[i]; }
        CHECK(static_cast<long long>(IntervalSweepClassics::RemoveCoveredIntervals(
                  c.Count == 0 ? nullptr : intervals, c.Count)) == c.Expected);
    }

    CHECK_SECTION("扩展271 / 区间交集");
    for (const auto& c : Round271IntersectionCases)
    {
        Int32 first[32] = {};
        Int32 second[32] = {};
        Int32 output[32] = {};
        for (UInt32 i = 0; i < c.FirstCount * 2 && i < 32; ++i) { first[i] = c.First[i]; }
        for (UInt32 i = 0; i < c.SecondCount * 2 && i < 32; ++i) { second[i] = c.Second[i]; }
        const SizeType written = IntervalSweepClassics::IntervalIntersections(
            c.FirstCount == 0 ? nullptr : first, c.FirstCount,
            c.SecondCount == 0 ? nullptr : second, c.SecondCount, output, 32);
        CHECK(static_cast<long long>(written) == static_cast<long long>(c.ExpectedCount));
        for (UInt32 i = 0; i < c.ExpectedCount * 2 && i < 32; ++i)
        {
            CHECK(output[i] == c.Expected[i]);
        }
        // 容量不足时截断而不是越界写。
        Int32 small[2] = {123, 456};
        const SizeType truncated = IntervalSweepClassics::IntervalIntersections(
            first, c.FirstCount, second, c.SecondCount, small, 2);
        CHECK(truncated <= 1);
        if (truncated == 1)
        {
            CHECK(small[0] == c.Expected[0]);
            CHECK(small[1] == c.Expected[1]);
        }
        else
        {
            CHECK(small[0] == 123);
            CHECK(small[1] == 456);
        }
    }

    CHECK_SECTION("扩展271 / 视频拼接");
    for (const auto& c : Round271VideoCases)
    {
        Int32 clips[32] = {};
        for (UInt32 i = 0; i < c.Count * 2 && i < 32; ++i) { clips[i] = c.Clips[i]; }
        CHECK(IntervalSweepClassics::VideoStitching(
                  c.Count == 0 ? nullptr : clips, c.Count, c.Time) == c.Expected);
    }

    CHECK_SECTION("Graphics271 / BVH 射线包与逐条求交一致");
    {
        BvhAabb boxes[24] = {};
        UInt32 boxCount = 0;
        for (int z = 0; z < 2; ++z)
        {
            for (int y = 0; y < 3; ++y)
            {
                for (int x = 0; x < 4; ++x)
                {
                    BvhAabb& box = boxes[boxCount++];
                    const Float32 cx = static_cast<Float32>(x) * 3.0f - 4.5f;
                    const Float32 cy = static_cast<Float32>(y) * 3.0f - 3.0f;
                    const Float32 cz = static_cast<Float32>(z) * 3.0f + 5.0f;
                    box.Min[0] = cx - 1.0f;
                    box.Min[1] = cy - 1.0f;
                    box.Min[2] = cz - 1.0f;
                    box.Max[0] = cx + 1.0f;
                    box.Max[1] = cy + 1.0f;
                    box.Max[2] = cz + 1.0f;
                }
            }
        }
        Bvh bvh;
        CHECK(bvh.Build(boxes, boxCount));

        // 四组包：正视、斜视、随机（固定 LCG）、含退化通道。
        BvhRayPacket packets[4];
        for (UInt32 lane = 0; lane < 4; ++lane)
        {
            packets[0].Origin[0][lane] = -4.0f + static_cast<Float32>(lane) * 0.5f;
            packets[0].Origin[1][lane] = -2.0f;
            packets[0].Origin[2][lane] = -10.0f;
            packets[0].Direction[2][lane] = 1.0f;
            packets[0].MaxDistance[lane] = 100.0f;

            packets[1].Origin[0][lane] = -6.0f + static_cast<Float32>(lane) * 1.3f;
            packets[1].Origin[1][lane] = -8.0f;
            packets[1].Origin[2][lane] = -8.0f;
            packets[1].Direction[0][lane] = 0.15f;
            packets[1].Direction[1][lane] = 0.4f;
            packets[1].Direction[2][lane] = 1.0f;
            packets[1].MaxDistance[lane] = 60.0f;

            packets[2].Origin[0][lane] = static_cast<Float32>(lane) * 2.0f - 3.0f;
            packets[2].Origin[1][lane] = static_cast<Float32>(lane) - 1.5f;
            packets[2].Origin[2][lane] = -12.0f;
            packets[2].Direction[0][lane] = 0.05f * static_cast<Float32>(lane);
            packets[2].Direction[1][lane] = -0.03f;
            packets[2].Direction[2][lane] = 1.0f;
            packets[2].MaxDistance[lane] = 40.0f;

            packets[3].Origin[0][lane] = 0.5f;
            packets[3].Origin[1][lane] = 0.25f;
            packets[3].Origin[2][lane] = -5.0f;
            packets[3].Direction[2][lane] = 1.0f;
            packets[3].MaxDistance[lane] = 30.0f;
        }
        packets[0].Count = 4;
        packets[1].Count = 4;
        packets[2].Count = 4;
        packets[3].Count = 4;
        // 退化通道：方向全零 / 距离为负；其他通道仍应正常命中。
        for (int axis = 0; axis < 3; ++axis) { packets[3].Direction[axis][0] = 0.0f; }
        packets[3].MaxDistance[1] = -1.0f;

        for (const BvhRayPacket& packet : packets)
        {
            BvhHit hits[4];
            const UInt8 mask = bvh.IntersectPacket(packet, hits);
            for (UInt32 lane = 0; lane < 4; ++lane)
            {
                Float32 origin[3] = {};
                Float32 direction[3] = {};
                for (int axis = 0; axis < 3; ++axis)
                {
                    origin[axis] = packet.Origin[axis][lane];
                    direction[axis] = packet.Direction[axis][lane];
                }
                UInt32 primitive = Bvh::InvalidPrimitive;
                Float32 distance = 0.0f;
                const bool expected = bvh.Intersect(origin, direction,
                                                    packet.MaxDistance[lane],
                                                    primitive, distance);
                const bool actual = (mask & (1u << lane)) != 0;
                CHECK(actual == expected);
                if (expected)
                {
                    CHECK(hits[lane].Primitive == primitive);
                    CHECK(std::fabs(hits[lane].Distance - distance) <= 1.0e-6f);
                }
                else
                {
                    CHECK(hits[lane].Primitive == Bvh::InvalidPrimitive);
                }
            }
        }

        // Count 截断到 4、Count=0、空树、空输出。
        BvhRayPacket many = packets[0];
        many.Count = 9;
        BvhHit hits[4];
        CHECK(bvh.IntersectPacket(many, hits) == bvh.IntersectPacket(packets[0], hits));
        BvhRayPacket none = packets[0];
        none.Count = 0;
        CHECK(bvh.IntersectPacket(none, hits) == 0);
        CHECK(bvh.IntersectPacket(packets[0], nullptr) == 0);
        Bvh empty;
        CHECK(empty.IntersectPacket(packets[0], hits) == 0);

        // 并列距离：取较小下标。
        BvhAabb twins[2];
        twins[0].Min[0] = -1.0f; twins[0].Min[1] = -1.0f; twins[0].Min[2] = 1.0f;
        twins[0].Max[0] = 1.0f; twins[0].Max[1] = 1.0f; twins[0].Max[2] = 3.0f;
        twins[1] = twins[0];
        Bvh tie;
        CHECK(tie.Build(twins, 2));
        BvhRayPacket tiePacket;
        tiePacket.Origin[2][0] = 0.0f;
        tiePacket.Direction[2][0] = 1.0f;
        tiePacket.MaxDistance[0] = 10.0f;
        tiePacket.Count = 1;
        BvhHit tieHit[4];
        CHECK(tie.IntersectPacket(tiePacket, tieHit) == 1);
        CHECK(tieHit[0].Primitive == 0);
    }
}
