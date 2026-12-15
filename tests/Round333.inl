// ============================================================================
//  第 333 批：寄存器分配 / 伙伴分配器 / 六边形网格（3 文件 / 12 能力）
//  oracle：区间图溢出数用穷举最小化；伙伴分配器用存活区间不重叠 +
//  字节守恒 + 合并序列验证；六边形用解析距离/像素往返/环与范围计数对拍。
// ============================================================================
#include "../ASL/Scripting/RegisterAllocator.h"
#include "../ASL/Memory/BuddyAllocator.h"
#include "../ASL/Geometry/HexGrid.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace
{
    /// <summary>确定性线性同余生成器（测试不依赖平台随机实现）。</summary>
    struct Lcg333 final
    {
        UInt32 State = 0x5EED1234u;

        UInt32 Next() noexcept
        {
            State = State * 1664525u + 1013904223u;
            return State;
        }

        int NextInt(int limit) noexcept
        {
            return static_cast<int>(Next() % static_cast<UInt32>(limit));
        }
    };

    /// <summary>
    /// 穷举最少溢出数：每个区间分到 0..R-1 或溢出，校验重叠约束，
    /// 用当前最优剪枝。n 很小（≤ 8），仅供对拍。
    /// </summary>
    int OptimalSpillCount333(
        const std::vector<ASL::Scripting::LiveInterval>& intervals,
        int registerCount)
    {
        const int count = static_cast<int>(intervals.size());
        std::vector<std::vector<UInt8>> conflict(
            static_cast<SizeType>(count), std::vector<UInt8>(
                static_cast<SizeType>(count), 0));
        for (int left = 0; left < count; ++left)
        {
            for (int right = left + 1; right < count; ++right)
            {
                const auto& a = intervals[static_cast<SizeType>(left)];
                const auto& b = intervals[static_cast<SizeType>(right)];
                if (a.Start <= b.End && b.Start <= a.End)
                {
                    conflict[static_cast<SizeType>(left)]
                            [static_cast<SizeType>(right)] = 1;
                    conflict[static_cast<SizeType>(right)]
                            [static_cast<SizeType>(left)] = 1;
                }
            }
        }

        int best = count;
        std::vector<int> assignment(static_cast<SizeType>(count), -2);
        std::function<void(int, int)> search = [&](int index, int spills)
        {
            if (spills >= best)
            {
                return;
            }
            if (index == count)
            {
                best = spills;
                return;
            }
            for (int candidate = 0; candidate < registerCount; ++candidate)
            {
                bool valid = true;
                for (int previous = 0; previous < index; ++previous)
                {
                    if (assignment[static_cast<SizeType>(previous)] == candidate
                        && conflict[static_cast<SizeType>(index)]
                                   [static_cast<SizeType>(previous)] != 0)
                    {
                        valid = false;
                        break;
                    }
                }
                if (valid)
                {
                    assignment[static_cast<SizeType>(index)] = candidate;
                    search(index + 1, spills);
                    assignment[static_cast<SizeType>(index)] = -2;
                }
            }
            assignment[static_cast<SizeType>(index)] = -1;
            search(index + 1, spills + 1);
            assignment[static_cast<SizeType>(index)] = -2;
        };
        search(0, 0);
        return best;
    }

    /// <summary>构造一个随机区间用例。</summary>
    std::vector<ASL::Scripting::LiveInterval> MakeIntervals333(Lcg333& random,
                                                               int& registerCount)
    {
        const int count = 2 + random.NextInt(7);
        registerCount = 1 + random.NextInt(3);
        std::vector<ASL::Scripting::LiveInterval> intervals;
        intervals.reserve(static_cast<SizeType>(count));
        for (int index = 0; index < count; ++index)
        {
            const SizeType start = static_cast<SizeType>(random.NextInt(20));
            const SizeType length = static_cast<SizeType>(random.NextInt(8));
            intervals.push_back(ASL::Scripting::LiveInterval{
                static_cast<SizeType>(index), start, start + length});
        }
        return intervals;
    }

    /// <summary>六边形坐标排序（先 Q 后 R），用于集合比较。</summary>
    void SortHexes333(std::vector<ASL::Geometry::HexCoord>& hexes)
    {
        std::sort(hexes.begin(), hexes.end(),
                  [](const ASL::Geometry::HexCoord& left,
                     const ASL::Geometry::HexCoord& right)
                  {
                      if (left.Q != right.Q) { return left.Q < right.Q; }
                      return left.R < right.R;
                  });
    }

    /// <summary>存活分配记录（伙伴分配器压力测试）。</summary>
    struct Allocation333 final
    {
        void* Pointer = nullptr;
        SizeType Bytes = 0;
        UInt8 Pattern = 0;
    };
}  // namespace

void TestRound333()
{
    using namespace ::ASL;
    using namespace ::ASL::Scripting;
    using namespace ::ASL::Memory;
    using namespace ::ASL::Geometry;

    CHECK_SECTION("本体333 / 活跃区间与最小寄存器数");
    {
        const std::vector<LiveInterval> intervals = {
            {0, 0, 4}, {1, 2, 6}, {2, 5, 9}, {3, 10, 12}};
        CHECK(RegisterAllocator::MinimumRegisters(intervals) == 2);
        const std::vector<LiveInterval> clique = {
            {0, 0, 9}, {1, 1, 8}, {2, 2, 7}, {3, 3, 6}, {4, 4, 5}};
        CHECK(RegisterAllocator::MinimumRegisters(clique) == 5);
        const std::vector<LiveInterval> disjoint = {
            {0, 0, 0}, {1, 1, 1}, {2, 2, 2}, {3, 3, 3}};
        CHECK(RegisterAllocator::MinimumRegisters(disjoint) == 1);
        const std::vector<LiveInterval> touching = {
            {0, 0, 5}, {1, 5, 5}};
        CHECK(RegisterAllocator::MinimumRegisters(touching) == 2);
        CHECK(RegisterAllocator::MinimumRegisters({}) == 0);
    }

    CHECK_SECTION("本体333 / 冲突图构造");
    {
        const std::vector<LiveInterval> intervals = {
            {0, 0, 5}, {1, 3, 8}, {2, 7, 9}, {3, 20, 21}};
        const InterferenceGraph graph = RegisterAllocator::BuildInterference(intervals);
        CHECK(graph.NodeCount == 4);
        CHECK(graph.Adjacent(0, 1) && graph.Adjacent(1, 0));
        CHECK(graph.Adjacent(1, 2) && graph.Adjacent(2, 1));
        CHECK(!graph.Adjacent(0, 2));
        CHECK(!graph.Adjacent(0, 3));
        CHECK(graph.Degree(0) == 1);
        CHECK(graph.Degree(1) == 2);
        CHECK(graph.Degree(3) == 0);
        CHECK(graph.EdgeCount == 2);
    }

    CHECK_SECTION("本体333 / 线性扫描与穷举最优对拍");
    {
        Lcg333 random;
        for (int round = 0; round < 60; ++round)
        {
            int registerCount = 0;
            const auto intervals = MakeIntervals333(random, registerCount);
            const int optimal = OptimalSpillCount333(intervals, registerCount);
            RegisterAllocation linear;
            CHECK(RegisterAllocator::LinearScan(intervals, registerCount, linear));
            CHECK(RegisterAllocator::Validate(intervals, linear));
            CHECK(static_cast<int>(linear.Spilled.size()) == optimal);
            CHECK(linear.RegisterCount <= static_cast<SizeType>(registerCount));

            RegisterAllocation colored;
            CHECK(RegisterAllocator::GraphColoring(intervals, registerCount, colored));
            CHECK(RegisterAllocator::Validate(intervals, colored));
            const SizeType minimum = RegisterAllocator::MinimumRegisters(intervals);
            if (registerCount >= static_cast<int>(minimum))
            {
                CHECK(colored.Spilled.empty());
                CHECK(linear.Spilled.empty());
            }
            else
            {
                CHECK(colored.Spilled.size() >= minimum
                      - static_cast<SizeType>(registerCount));
                CHECK(colored.Spilled.size() >= linear.Spilled.size());
            }
            CHECK(colored.RegisterCount <= static_cast<SizeType>(registerCount));
        }
    }

    CHECK_SECTION("本体333 / 团、零寄存器与非法输入");
    {
        const std::vector<LiveInterval> clique = {
            {0, 0, 9}, {1, 1, 8}, {2, 2, 7}, {3, 3, 6}, {4, 4, 5}};
        RegisterAllocation linear;
        CHECK(RegisterAllocator::LinearScan(clique, 2, linear));
        CHECK(linear.Spilled.size() == 3);
        CHECK(RegisterAllocator::Validate(clique, linear));
        RegisterAllocation colored;
        CHECK(RegisterAllocator::GraphColoring(clique, 2, colored));
        CHECK(colored.Spilled.size() == 3);
        CHECK(RegisterAllocator::Validate(clique, colored));

        RegisterAllocation none;
        CHECK(RegisterAllocator::LinearScan(clique, 0, none));
        CHECK(RegisterAllocator::Validate(clique, none));
        CHECK(none.Spilled.size() == 5);
        CHECK(none.RegisterCount == 0);

        const std::vector<LiveInterval> duplicate = {
            {7, 0, 1}, {7, 3, 4}};
        CHECK(!RegisterAllocator::LinearScan(duplicate, 2, none));
        CHECK(!RegisterAllocator::GraphColoring(duplicate, 2, none));

        RegisterAllocation empty;
        CHECK(RegisterAllocator::LinearScan({}, 4, empty));
        CHECK(RegisterAllocator::GraphColoring({}, 4, empty));
        CHECK(RegisterAllocator::Validate({}, empty));

        const std::vector<LiveInterval> sparse = {{9, 0, 2}};
        CHECK(RegisterAllocator::LinearScan(sparse, 1, empty));
        CHECK(empty.Registers.size() == 10);
        CHECK(empty.RegisterOf(9) == 0);
        CHECK(empty.RegisterOf(0) == -1);
        CHECK(!empty.IsSpilled(9));
    }

    CHECK_SECTION("本体333 / 伙伴分配器初始化与统计");
    {
        BuddyAllocator invalid(0, 64);
        CHECK(!invalid.IsValid());
        CHECK(invalid.Allocate(16) == nullptr);
        CHECK(!invalid.Validate());

        BuddyAllocator badBlock(1024, 48);
        CHECK(!badBlock.IsValid());

        BuddyAllocator tinyBlock(1024, 16);
        CHECK(!tinyBlock.IsValid());

        BuddyAllocator pool(1000, 64);
        CHECK(pool.IsValid());
        CHECK(pool.Capacity() == 1024);
        CHECK(pool.MinimumBlock() == 64);
        CHECK(pool.MaxOrder() == 4);
        CHECK(pool.FreeBytes() == 1024);
        CHECK(pool.LargestFreeBlock() == 1024);
        CHECK(pool.AllocationCount() == 0);
        CHECK(pool.Validate());

        CHECK(pool.Allocate(0) == nullptr);
        CHECK(pool.Allocate(2000) == nullptr);

        void* first = pool.Allocate(40);
        CHECK(first != nullptr);
        CHECK(pool.Owns(first));
        CHECK(reinterpret_cast<SizeType>(first) % 16 == 0);
        CHECK(pool.RequestedBytes() == 40);
        CHECK(pool.AllocatedBytes() == 64);
        CHECK(pool.AllocationCount() == 1);
        CHECK(pool.FreeBytes() == 960);
        auto* bytes = static_cast<UInt8*>(first);
        for (SizeType index = 0; index < 40; ++index)
        {
            bytes[index] = static_cast<UInt8>(index + 1);
        }

        void* second = pool.Allocate(100);
        CHECK(second != nullptr);
        CHECK(second != first);
        CHECK(pool.AllocatedBytes() == 64 + 128);
        CHECK(pool.RequestedBytes() == 140);
        for (SizeType index = 0; index < 40; ++index)
        {
            CHECK(bytes[index] == static_cast<UInt8>(index + 1));
        }

        CHECK(pool.Deallocate(second));
        CHECK(pool.Deallocate(first));
        CHECK(pool.FreeBytes() == 1024);
        CHECK(pool.AllocationCount() == 0);
        CHECK(pool.LargestFreeBlock() == 1024);
        CHECK(pool.Validate());
        CHECK(!pool.Deallocate(first));
        int foreign = 0;
        CHECK(!pool.Deallocate(&foreign));
    }

    CHECK_SECTION("本体333 / 伙伴合并序列与容量耗尽");
    {
        BuddyAllocator pool(1024, 64);
        std::vector<void*> blocks;
        for (int index = 0; index < 16; ++index)
        {
            void* block = pool.Allocate(40);
            CHECK(block != nullptr);
            blocks.push_back(block);
        }
        CHECK(pool.FreeBytes() == 0);
        CHECK(pool.AllocationCount() == 16);
        CHECK(pool.Allocate(1) == nullptr);

        // 释放偶数块：伙伴仍在用，无法合并。
        for (int index = 0; index < 16; index += 2)
        {
            CHECK(pool.Deallocate(blocks[static_cast<SizeType>(index)]));
        }
        CHECK(pool.LargestFreeBlock() == 64);
        CHECK(pool.Deallocate(blocks[1]));
        CHECK(pool.LargestFreeBlock() == 128);
        CHECK(pool.Deallocate(blocks[3]));
        CHECK(pool.LargestFreeBlock() == 256);
        CHECK(pool.Validate());

        // 逐个归还其余块；每次归还后一致性检查都应通过，最终整池合并。
        for (int index = 5; index < 16; index += 2)
        {
            CHECK(pool.Deallocate(blocks[static_cast<SizeType>(index)]));
            CHECK(pool.Validate());
        }
        CHECK(pool.FreeBytes() == 1024);
        CHECK(pool.LargestFreeBlock() == 1024);
        CHECK(pool.Validate());

        // Reset 使旧指针失效。
        void* stale = pool.Allocate(10);
        CHECK(stale != nullptr);
        pool.Reset();
        CHECK(pool.AllocationCount() == 0);
        CHECK(pool.FreeBytes() == 1024);
        CHECK(!pool.Deallocate(stale));
        void* fresh = pool.Allocate(10);
        CHECK(fresh != nullptr);
        CHECK(pool.Deallocate(fresh));
        CHECK(pool.Validate());
    }

    CHECK_SECTION("本体333 / 伙伴分配器随机压力（不重叠 + 内容保持）");
    {
        BuddyAllocator pool(4096, 64);
        Lcg333 random;
        std::vector<Allocation333> alive;
        for (int operation = 0; operation < 1500; ++operation)
        {
            const bool doAllocate = alive.empty() || (random.Next() % 2) == 0;
            if (doAllocate)
            {
                const SizeType bytes = 1 + static_cast<SizeType>(random.NextInt(500));
                void* pointer = pool.Allocate(bytes);
                if (pointer == nullptr)
                {
                    continue;
                }
                CHECK(reinterpret_cast<SizeType>(pointer) % 16 == 0);
                CHECK(pool.Owns(pointer));
                const auto address = reinterpret_cast<SizeType>(pointer);
                bool disjoint = true;
                for (const Allocation333& record : alive)
                {
                    const auto other = reinterpret_cast<SizeType>(record.Pointer);
                    if (!(address + bytes <= other || other + record.Bytes <= address))
                    {
                        disjoint = false;
                    }
                }
                CHECK(disjoint);
                const UInt8 pattern = static_cast<UInt8>(random.Next());
                auto* data = static_cast<UInt8*>(pointer);
                for (SizeType index = 0; index < bytes; ++index)
                {
                    data[index] = pattern;
                }
                alive.push_back(Allocation333{pointer, bytes, pattern});
            }
            else
            {
                const SizeType index = static_cast<SizeType>(
                    random.NextInt(static_cast<int>(alive.size())));
                const Allocation333 record = alive[index];
                auto* data = static_cast<UInt8*>(record.Pointer);
                bool intact = true;
                for (SizeType offset = 0; offset < record.Bytes; ++offset)
                {
                    if (data[offset] != record.Pattern)
                    {
                        intact = false;
                    }
                }
                CHECK(intact);
                CHECK(pool.Deallocate(record.Pointer));
                alive.erase(alive.begin() + static_cast<std::ptrdiff_t>(index));
            }
            if (operation % 100 == 0)
            {
                CHECK(pool.Validate());
            }
        }
        for (const Allocation333& record : alive)
        {
            CHECK(pool.Deallocate(record.Pointer));
        }
        CHECK(pool.AllocationCount() == 0);
        CHECK(pool.RequestedBytes() == 0);
        CHECK(pool.AllocatedBytes() == 0);
        CHECK(pool.FreeBytes() == pool.Capacity());
        CHECK(pool.LargestFreeBlock() == pool.Capacity());
        CHECK(pool.Validate());
    }

    CHECK_SECTION("本体333 / 六边形坐标、距离与邻居");
    {
        const HexCube cube = HexGrid::ToCube(HexCoord{3, -2});
        CHECK(cube.X == 3 && cube.Y == -1 && cube.Z == -2);
        CHECK(HexGrid::IsValid(cube));
        CHECK(!HexGrid::IsValid(HexCube{1, 1, 1}));
        const HexCoord back = HexGrid::FromCube(cube);
        CHECK((back == HexCoord{3, -2}));

        CHECK(HexGrid::Distance(HexCoord{0, 0}, HexCoord{1, 0}) == 1);
        CHECK(HexGrid::Distance(HexCoord{0, 0}, HexCoord{2, -1}) == 2);
        CHECK(HexGrid::Distance(HexCoord{1, 2}, HexCoord{-3, 4}) == 4);
        CHECK(HexGrid::Distance(HexCoord{-2, 5}, HexCoord{-2, 5}) == 0);

        const HexCoord origin{4, -3};
        std::vector<HexCoord> neighbors;
        for (SizeType direction = 0; direction < HexGrid::DirectionCount; ++direction)
        {
            const HexCoord neighbor = HexGrid::Neighbor(origin, direction);
            CHECK(HexGrid::Distance(origin, neighbor) == 1);
            for (const HexCoord& seen : neighbors)
            {
                CHECK(seen != neighbor);
            }
            neighbors.push_back(neighbor);
        }
        CHECK(HexGrid::Neighbor(origin, 6) == HexGrid::Neighbor(origin, 0));
        CHECK((HexGrid::Add(HexCoord{2, 3}, HexCoord{-1, 2}) == HexCoord{1, 5}));
        CHECK((HexGrid::Scale(HexCoord{2, -1}, 3) == HexCoord{6, -3}));
    }

    CHECK_SECTION("本体333 / 环、螺旋、范围与连线");
    {
        CHECK(HexGrid::Ring(HexCoord{2, -1}, -1).empty());
        const auto ring0 = HexGrid::Ring(HexCoord{2, -1}, 0);
        CHECK((ring0.size() == 1 && ring0[0] == HexCoord{2, -1}));
        const auto ring1 = HexGrid::Ring(HexCoord{0, 0}, 1);
        CHECK(ring1.size() == 6);
        const auto ring3 = HexGrid::Ring(HexCoord{-2, 3}, 3);
        CHECK(ring3.size() == 18);
        for (SizeType left = 0; left < ring3.size(); ++left)
        {
            CHECK(HexGrid::Distance(HexCoord{-2, 3}, ring3[left]) == 3);
            for (SizeType right = left + 1; right < ring3.size(); ++right)
            {
                CHECK(ring3[left] != ring3[right]);
            }
        }

        for (Int32 radius = 0; radius <= 4; ++radius)
        {
            const auto spiral = HexGrid::Spiral(HexCoord{1, 1}, radius);
            CHECK(spiral.size() == static_cast<SizeType>(1 + 3 * radius * (radius + 1)));
            CHECK(HexGrid::Range(HexCoord{1, 1}, radius).size() == spiral.size());
            for (const HexCoord& cell : spiral)
            {
                CHECK(HexGrid::Distance(HexCoord{1, 1}, cell) <= radius);
            }
            std::vector<HexCoord> range = HexGrid::Range(HexCoord{1, 1}, radius);
            std::vector<HexCoord> sortedSpiral = spiral;
            SortHexes333(range);
            SortHexes333(sortedSpiral);
            CHECK(range == sortedSpiral);
        }

        const auto line = HexGrid::Line(HexCoord{0, 0}, HexCoord{3, -2});
        CHECK(line.size() == 4);
        CHECK((line.front() == HexCoord{0, 0}));
        CHECK((line.back() == HexCoord{3, -2}));
        for (SizeType index = 1; index < line.size(); ++index)
        {
            CHECK(HexGrid::Distance(line[index - 1], line[index]) == 1);
        }
        CHECK(HexGrid::Line(HexCoord{2, 2}, HexCoord{2, 2}).size() == 1);
    }

    CHECK_SECTION("本体333 / 像素互转与几何量");
    {
        Float64 x = 0.0;
        Float64 y = 0.0;
        HexGrid::ToPixel(HexCoord{1, 0}, 10.0, x, y);
        CHECK(std::fabs(x - 10.0 * std::sqrt(3.0)) < 1e-9);
        CHECK(std::fabs(y) < 1e-9);
        HexGrid::ToPixel(HexCoord{0, 1}, 10.0, x, y);
        CHECK(std::fabs(x - 5.0 * std::sqrt(3.0)) < 1e-9);
        CHECK(std::fabs(y - 15.0) < 1e-9);

        const Float64 sizes[] = {1.0, 8.0, 32.5, 100.0};
        for (const Float64 size : sizes)
        {
            for (Int32 q = -5; q <= 5; ++q)
            {
                for (Int32 r = -5; r <= 5; ++r)
                {
                    Float64 px = 0.0;
                    Float64 py = 0.0;
                    HexGrid::ToPixel(HexCoord{q, r}, size, px, py);
                    const HexCoord recovered = HexGrid::FromPixel(px, py, size);
                    CHECK((recovered == HexCoord{q, r}));
                }
            }
        }
        CHECK((HexGrid::FromPixel(10.0, 10.0, 0.0) == HexCoord{0, 0}));

        CHECK((HexGrid::Round(0.6, 0.1) == HexCoord{1, 0}));
        CHECK((HexGrid::Round(-0.4, 0.2) == HexCoord{0, 0}));
        CHECK(std::fabs(HexGrid::Area(2.0) - 6.0 * std::sqrt(3.0)) < 1e-9);
        CHECK(std::fabs(HexGrid::Perimeter(2.0) - 12.0) < 1e-12);
        CHECK(HexGrid::Area(0.0) == 0.0);
        CHECK(HexGrid::Perimeter(-1.0) == 0.0);
    }
}
