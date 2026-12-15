#pragma once

// ============================================================================
//  ASL/Memory/RawMemory.h
//  裸字节内存操作原语（memcpy / memmove / memcmp / memset 语义封装）
//
//  与同目录 Memory.h 的分工：
//    * MemoryOperations 负责"T 对象"的构造 / 析构 / 赋值（ConstructAt、
//      DestroyRange、CopyAssignRange、ShiftRangeLeft ...），其语义绑定在
//      类型 T 的生命周期上；
//    * RawMemory 则完全不关心类型，只把一段地址当作"无解释的字节序列"处理，
//      提供 C 标准库 <cstring> 那一层语义的统一、安全（含空指针检查）包装。
//      容器在实现字节缓冲区、序列化、哈希、比较等场景时直接使用本类。
//
//  设计约定：
//    * 所有函数 noexcept，任何参数组合都不得抛出异常；
//    * 空指针 + 长度 0 一律视为合法空操作：布尔函数返回 true，Compare 返回
//      0（等价），Find* 返回 NPos（未找到）；
//    * 空指针 + 长度 > 0 视为非法：布尔函数返回 false 且不写入任何字节，
//      Find* 返回 NPos；
//    * 对外暴露类型名 / 函数名 PascalCase，局部变量 camelCase，Allman 大括号。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstring>

namespace ASL::Memory
{
    /// <summary>
    /// 裸字节内存操作集合。无状态、全静态、不可实例化；
    /// 把 &lt;cstring&gt; 的 C 语义包装成带空指针校验且返回值一致的 C++ 接口。
    /// </summary>
    class RawMemory final
    {
    public:

        /// <summary>查找失败 / 无效下标使用的哨兵值（SizeType 最大值）。</summary>
        static constexpr SizeType NPos = static_cast<SizeType>(-1);

        // --------------------------------------------------------------------
        // 传输
        // --------------------------------------------------------------------

        /// <summary>
        /// 非重叠拷贝（memcpy 语义）。
        /// 为什么用 memcpy：源与目标不重叠时 memcpy 无重叠检测开销，编译器可直接
        /// 向量化为 SIMD 批量传输；若区间可能重叠，调用方必须改用 Move。
        /// </summary>
        /// <remarks>
        /// 任一指针为空且 length > 0 时返回 false 且不写一个字节；
        /// length == 0 时空指针亦属合法，直接返回 true。
        /// </remarks>
        /// <param name="destination">目标首字节地址。</param>
        /// <param name="source">源首字节地址。</param>
        /// <param name="length">要拷贝的字节数。</param>
        /// <returns>成功返回 true；参数非法返回 false。</returns>
        [[nodiscard]] static bool Copy(void* destination, const void* source, SizeType length) noexcept
        {
            if (length == 0)
            {
                return true;
            }
            if (destination == nullptr || source == nullptr)
            {
                return false;
            }
            std::memcpy(destination, source, length);
            return true;
        }

        /// <summary>
        /// 允许重叠的搬移（memmove 语义）。
        /// 为什么方向由地址比较自动选择：当目标区间与源区间重叠时，若固定从前往后
        /// 拷贝，目标在高地址侧会先覆盖掉源中尚未读取的字节；反之从后往前又会破坏
        /// 目标在低地址侧的情形。memmove 内部先比较 source 与 destination 的地址：
        /// 目标位于源之前（低地址）时从前往后拷，目标位于源之后（高地址）时从后往前
        /// 拷，从而保证重叠区间也逐字节正确。手写这个判断极易在"部分重叠 + 相等长度"
        /// 的边界出错，因此直接委托标准库，既正确又能享受其向量化实现。
        /// </summary>
        /// <remarks>
        /// 任一指针为空且 length > 0 时返回 false 且不写一个字节；
        /// length == 0 时空指针亦属合法，直接返回 true。
        /// </remarks>
        /// <param name="destination">目标首字节地址。</param>
        /// <param name="source">源首字节地址。</param>
        /// <param name="length">要搬移的字节数。</param>
        /// <returns>成功返回 true；参数非法返回 false。</returns>
        [[nodiscard]] static bool Move(void* destination, const void* source, SizeType length) noexcept
        {
            if (length == 0)
            {
                return true;
            }
            if (destination == nullptr || source == nullptr)
            {
                return false;
            }
            std::memmove(destination, source, length);
            return true;
        }

        // --------------------------------------------------------------------
        // 比较 / 填充
        // --------------------------------------------------------------------

        /// <summary>
        /// 字典序三路比较：负 / 0 / 正。
        /// 为什么必须归一化：C 标准只保证 memcmp 返回值的"符号"，并不保证其绝对值
        /// 是 1（不同 CRT / 不同优化路径可能返回 -2、0x80000000 等）。直接向外暴露
        /// 会让依赖 -1/0/1 的调用方（如三路比较器、排序回调）行为不定，因此用
        /// (result &gt; 0) - (result &lt; 0) 折叠成严格的 -1 / 0 / 1。
        /// </summary>
        /// <remarks>
        /// length == 0 时无论指针是否为空都返回 0（等价）；
        /// length &gt; 0 且任一指针为空时无标准语义，出于 no-crash 考虑返回 0。
        /// </remarks>
        /// <param name="left">左侧字节序列首地址。</param>
        /// <param name="right">右侧字节序列首地址。</param>
        /// <param name="length">要比较的字节数。</param>
        /// <returns>left &lt; right 返回 -1，相等返回 0，left &gt; right 返回 1。</returns>
        [[nodiscard]] static Int32 Compare(const void* left, const void* right, SizeType length) noexcept
        {
            if (length == 0)
            {
                return 0;
            }
            if (left == nullptr || right == nullptr)
            {
                // Compare 没有"错误哨兵"可返回；空指针 + 非空长度属调用方违约，
                // 这里选择不崩溃的确定性返回值 0，而不是让 memcmp 触发 UB。
                return 0;
            }
            const int result = std::memcmp(left, right, length);
            return static_cast<Int32>((result > 0) - (result < 0));
        }

        /// <summary>
        /// 按字节填充（memset 语义）。
        /// 为什么用 memset：单字节重复写入是编译器高度优化的模式，会被展开为
        /// 存储指令序列 / SIMD，远快于逐字节赋值循环。value 为 Byte，转成 int
        /// 符合 memset 的形参约定。
        /// </summary>
        /// <remarks>
        /// 任一指针为空且 length > 0 时返回 false 且不写一个字节；
        /// length == 0 时空指针亦属合法，直接返回 true。
        /// </remarks>
        /// <param name="destination">目标首字节地址。</param>
        /// <param name="value">要写入的字节值。</param>
        /// <param name="length">要填充的字节数。</param>
        /// <returns>成功返回 true；参数非法返回 false。</returns>
        [[nodiscard]] static bool Fill(void* destination, Byte value, SizeType length) noexcept
        {
            if (length == 0)
            {
                return true;
            }
            if (destination == nullptr)
            {
                return false;
            }
            std::memset(destination, static_cast<int>(value), length);
            return true;
        }

        // --------------------------------------------------------------------
        // 复杂字节操作
        // --------------------------------------------------------------------

        /// <summary>
        /// 等长交换两段字节序列，支持 left == right（同一块内存，视为无操作）。
        /// 为什么使用栈上间接缓冲而不是直接三异或：异或交换要求两段完全不重叠，
        /// 且对同一地址会清零；固定 4096 字节的栈缓冲分块搬运则：
        ///   1) 不堆分配、不抛异常，满足 noexcept 与 header-only；
        ///   2) 分块循环使任意长度都不随数据规模增长栈占用；
        ///   3) left == right 提前返回，天然支持"交换同一块内存"。
        /// 这里不引入 std::vector 兜底，避免任何动态分配失败路径。
        /// </summary>
        /// <remarks>
        /// 任一指针为空且 length > 0 时返回 false 且不写一个字节；
        /// length == 0 时空指针亦属合法，直接返回 true。
        /// </remarks>
        /// <param name="left">左侧字节序列首地址。</param>
        /// <param name="right">右侧字节序列首地址。</param>
        /// <param name="length">要交换的字节数。</param>
        /// <returns>成功返回 true；参数非法返回 false。</returns>
        [[nodiscard]] static bool Swap(void* left, void* right, SizeType length) noexcept
        {
            if (length == 0)
            {
                return true;
            }
            if (left == nullptr || right == nullptr)
            {
                return false;
            }
            if (left == right)
            {
                // 同一块内存：交换是恒等操作，提前返回避免自我覆盖。
                return true;
            }

            constexpr SizeType ChunkCapacity = 4096;
            Byte scratch[ChunkCapacity];
            auto* leftBytes = static_cast<Byte*>(left);
            auto* rightBytes = static_cast<Byte*>(right);

            SizeType offset = 0;
            while (offset < length)
            {
                const SizeType remaining = length - offset;
                const SizeType chunk = remaining < ChunkCapacity ? remaining : ChunkCapacity;
                std::memcpy(scratch, leftBytes + offset, chunk);
                std::memcpy(leftBytes + offset, rightBytes + offset, chunk);
                std::memcpy(rightBytes + offset, scratch, chunk);
                offset += chunk;
            }
            return true;
        }

        /// <summary>
        /// 原地反转字节序列。
        /// 为什么用双指针相向交换：只需 O(1) 额外空间（一个临时字节），且循环次数为
        /// length/2，偶数与奇数长度都正确（中间元素在奇数长度时无需移动）。
        /// </summary>
        /// <remarks>
        /// data 为空且 length > 0 时返回 false 且不写一个字节；
        /// length == 0 时空指针亦属合法，直接返回 true。
        /// </remarks>
        /// <param name="data">字节序列首地址。</param>
        /// <param name="length">要反转的字节数。</param>
        /// <returns>成功返回 true；参数非法返回 false。</returns>
        [[nodiscard]] static bool Reverse(void* data, SizeType length) noexcept
        {
            if (length == 0)
            {
                return true;
            }
            if (data == nullptr)
            {
                return false;
            }

            auto* bytes = static_cast<Byte*>(data);
            SizeType front = 0;
            SizeType back = length - 1;
            while (front < back)
            {
                const Byte temporary = bytes[front];
                bytes[front] = bytes[back];
                bytes[back] = temporary;
                ++front;
                --back;
            }
            return true;
        }

        // --------------------------------------------------------------------
        // 查找
        // --------------------------------------------------------------------

        /// <summary>
        /// 在字节序列中查找单字节，返回首次出现的下标；未找到返回 NPos。
        /// 为什么用 memchr：它是 C 标准库针对单字节扫描优化的实现（通常向量化），
        /// 比手写循环快；返回指针再相减得到下标，避免自己管理循环变量。
        /// </summary>
        /// <remarks>
        /// length == 0 或 data 为空时返回 NPos；找不到亦返回 NPos。
        /// </remarks>
        /// <param name="data">字节序列首地址。</param>
        /// <param name="length">要扫描的字节数。</param>
        /// <param name="value">要查找的字节值。</param>
        /// <returns>首次出现的下标；未找到返回 NPos。</returns>
        [[nodiscard]] static SizeType FindByte(const void* data, SizeType length, Byte value) noexcept
        {
            if (length == 0 || data == nullptr)
            {
                return NPos;
            }
            const void* found = std::memchr(data, static_cast<int>(value), length);
            if (found == nullptr)
            {
                return NPos;
            }
            return static_cast<SizeType>(
                static_cast<const Byte*>(found) - static_cast<const Byte*>(data));
        }

        /// <summary>
        /// 在字节序列中查找子序列（朴素实现），返回首次匹配起点下标；未找到返回 NPos。
        /// 为什么空 pattern 返回 0：与 std::search 的语义一致——空模式在任何序列的
        /// 起点处"匹配成功"，故返回 0（即使 data 为空或为空指针也不崩溃）。
        /// 为什么先做长度剪枝：patternLength &gt; length 时不可能匹配，直接返回 NPos，
        /// 省去整轮扫描，也避免 length - patternLength 下溢。
        /// </summary>
        /// <remarks>
        /// pattern 为空且 patternLength &gt; 0 属非法，返回 NPos；
        /// data 为空且 length &gt; 0 亦返回 NPos；未找到一律返回 NPos。
        /// </remarks>
        /// <param name="data">被搜索的字节序列首地址。</param>
        /// <param name="length">被搜索的字节数。</param>
        /// <param name="pattern">要查找的子序列首地址。</param>
        /// <param name="patternLength">子序列的字节数。</param>
        /// <returns>首次匹配起点下标；未找到返回 NPos。</returns>
        [[nodiscard]] static SizeType FindSequence(const void* data, SizeType length,
                                                   const void* pattern, SizeType patternLength) noexcept
        {
            if (patternLength == 0)
            {
                // 空模式：与 std::search 对齐，匹配位置为起点。
                return 0;
            }
            if (length == 0 || data == nullptr || pattern == nullptr || patternLength > length)
            {
                return NPos;
            }

            const auto* haystack = static_cast<const Byte*>(data);
            const auto* needle = static_cast<const Byte*>(pattern);
            const SizeType lastStart = length - patternLength;
            for (SizeType start = 0; start <= lastStart; ++start)
            {
                if (std::memcmp(haystack + start, needle, patternLength) == 0)
                {
                    return start;
                }
            }
            return NPos;
        }
    };

}  // namespace ASL::Memory
