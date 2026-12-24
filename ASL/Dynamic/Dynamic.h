#pragma once

// ============================================================================
//  ASL/Dynamic/Dynamic.h
//  Dynamic 模块汇总头（已合并原 *Fast.h 工具类）
// ============================================================================

// ---- 合并自 Dynamic/DynamicPathFast.h ----
// ============================================================================
//  ASL/Dynamic/DynamicPathFast.h
//  预编译动态值路径：一次解析段序列，多次零字符串分配求值
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板渲染、查询管道与配置热更新会反复按同一路径（如 "user.items[0].name"）
//  访问动态值。每次解析路径都要扫描字符、拆分点号与方括号并构造临时字符串；
//  本文件把路径预编译成段列表（对象键或数组下标），求值时只做指针跳转与
//  已缓存键的比较，失败不修改输出指针，适合循环或高并发读。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "DynamicCoercion.h"

namespace ASL::Dynamic
{
    /// <summary>动态值路径预编译器与求值器。</summary>
    class DynamicPathFast final
    {
    public:
        /// <summary>路径中的单个段：对象键名或数组下标。</summary>
        struct Segment
        {
            /// <summary>对象键名（IsIndex 为 false 时有效）。</summary>
            String Name;
            /// <summary>数组下标（IsIndex 为 true 时有效）。</summary>
            SizeType Index = 0;
            /// <summary>true 表示数组下标段，false 表示对象键段。</summary>
            bool IsIndex = false;
        };

        /// <summary>编译后的路径段序列。</summary>
        struct CompiledPath
        {
            /// <summary>按访问顺序排列的段列表。</summary>
            Collections::List<Segment> Segments;

            /// <summary>是否为空路径（直接代表根值）。</summary>
            /// <returns>无段时返回 true。</returns>
            [[nodiscard]] bool IsEmpty() const noexcept { return Segments.IsEmpty(); }
        };

        /// <summary>静态类，禁止实例化。</summary>
        DynamicPathFast() = delete;

        /// <summary>把路径文本编译为段序列。</summary>
        /// <param name="path">路径文本，支持 "a.b[0].c" 语法；空串表示根值。</param>
        /// <param name="output">成功时写入编译结果；失败保持不变。</param>
        /// <param name="error">可选：失败时写入原因说明。</param>
        /// <returns>路径合法返回 true；空段、非法括号或未闭合括号返回 false。</returns>
        static bool Compile(StringView path, CompiledPath& output,
                             String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            CompiledPath compiled;
            SizeType pos = 0;
            const SizeType pathLength = path.Length();
            while (pos < pathLength)
            {
                if (path[pos] == '.')
                {
                    if (error != nullptr) { *error = String("empty path segment"); }
                    return false;
                }
                if (path[pos] == '[')
                {
                    if (!ParseIndex(path, pos, compiled, error)) { return false; }
                    continue;
                }
                const SizeType start = pos;
                while (pos < path.Length() && path[pos] != '.' && path[pos] != '[' &&
                       path[pos] != ']')
                {
                    ++pos;
                }
                if (pos == start)
                {
                    if (error != nullptr) { *error = String("empty path segment"); }
                    return false;
                }
                Segment segment;
                segment.Name = String(path.SubView(start, pos - start));
                compiled.Segments.PushBack(std::move(segment));
                if (pos < path.Length() && path[pos] == '.')
                {
                    ++pos;
                    if (pos >= path.Length())
                    {
                        if (error != nullptr) { *error = String("trailing dot"); }
                        return false;
                    }
                }
                else if (pos < path.Length() && path[pos] == ']')
                {
                    if (error != nullptr) { *error = String("unexpected ]"); }
                    return false;
                }
            }
            output = std::move(compiled);
            return true;
        }

        /// <summary>按预编译路径在动态值中查找子值。</summary>
        /// <param name="root">根动态值。</param>
        /// <param name="path">已编译路径。</param>
        /// <param name="output">命中时写入值指针；未命中保持不变。</param>
        /// <returns>路径存在返回 true。</returns>
        [[nodiscard]] static bool TryGet(const DynamicValue& root,
                                          const CompiledPath& path,
                                          const DynamicValue*& output) noexcept
        {
            const DynamicValue* current = &root;
            for (SizeType i = 0; i < path.Segments.Count(); ++i)
            {
                const Segment& segment = path.Segments[i];
                if (segment.IsIndex)
                {
                    if (!current->IsArray() || segment.Index >= current->Count())
                    {
                        return false;
                    }
                    current = &(*current)[segment.Index];
                }
                else
                {
                    if (!current->IsObject()) { return false; }
                    const DynamicValue* next = current->Find(segment.Name.Data());
                    if (next == nullptr) { return false; }
                    current = next;
                }
            }
            output = current;
            return true;
        }

    private:
        static bool ParseIndex(StringView path, SizeType& pos, CompiledPath& compiled,
                                String* error)
        {
            ++pos;   // 跳过 '['
            const SizeType digitsStart = pos;
            SizeType index = 0;
            while (pos < path.Length() && path[pos] >= '0' && path[pos] <= '9')
            {
                index = index * 10 + static_cast<SizeType>(path[pos] - '0');
                ++pos;
            }
            if (pos == digitsStart || pos >= path.Length() || path[pos] != ']')
            {
                if (error != nullptr) { *error = String("invalid index segment"); }
                return false;
            }
            ++pos;   // 跳过 ']'
            Segment segment;
            segment.IsIndex = true;
            segment.Index = index;
            compiled.Segments.PushBack(std::move(segment));
            if (pos < path.Length() && path[pos] == '.')
            {
                ++pos;
                if (pos >= path.Length())
                {
                    if (error != nullptr) { *error = String("trailing dot"); }
                    return false;
                }
            }
            else if (pos < path.Length() && path[pos] == '[')
            {
                // 连续下标（如 a[0][1]）允许，下一轮循环继续解析
            }
            else if (pos < path.Length() && path[pos] != ']')
            {
                // 下标后直接跟键名不合法，要求点号或另一个下标
                if (error != nullptr) { *error = String("missing dot after index"); }
                return false;
            }
            return true;
        }
    };
}  // namespace ASL::Dynamic

// ---- 合并自 Dynamic/NumericCoerceFast.h ----
// ============================================================================
//  ASL/Dynamic/NumericCoerceFast.h
//  动态数值强制转换：饱和截断、区间钳制与浮点转整数溢出检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Variant 数值互转若直接 static_cast，会出现有符号/无符号越界环绕与
//  浮点到整数未定义行为。本文件把常见转换规则集中为纯算术函数：
//  UInt64→Int64 与 Int64→UInt64 饱和、Int64 加法溢出检测、Double→Int64
//  排除 NaN/Inf 与越界，保证动态类型强制转换路径可在无异常模式下安全使用。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Dynamic
{
    /// <summary>动态数值饱和转换与溢出检测工具。</summary>
    class NumericCoerceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NumericCoerceFast() = delete;

        /// <summary>把无符号 64 位值饱和转换为有符号 64 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不超过 Int64 最大值时保持原值，否则返回 Int64 最大值。</returns>
        [[nodiscard]] static Int64 ToInt64Saturated(UInt64 value) noexcept
        {
            const UInt64 limit = 9223372036854775807ull;
            return value > limit ? static_cast<Int64>(limit)
                                 : static_cast<Int64>(value);
        }

        /// <summary>把有符号 64 位值饱和转换为无符号 64 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>负数返回 0，其余保持原值。</returns>
        [[nodiscard]] static UInt64 ToUInt64Saturated(Int64 value) noexcept
        {
            return value < 0 ? 0ull : static_cast<UInt64>(value);
        }

        /// <summary>把整数钳制到闭区间 [low, high]（上下界颠倒时先交换）。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>钳制后的值。</returns>
        [[nodiscard]] static Int64 ClampInt64(Int64 value, Int64 low,
                                                Int64 high) noexcept
        {
            if (high < low)
            {
                const Int64 temp = low;
                low = high;
                high = temp;
            }
            if (value < low) { return low; }
            if (value > high) { return high; }
            return value;
        }

        /// <summary>把 double 安全转换为 Int64（向零截断）。</summary>
        /// <param name="value">输入浮点数。</param>
        /// <param name="output">成功时写入整数结果。</param>
        /// <returns>NaN、无穷或超出 Int64 范围返回 false，输出不变。</returns>
        [[nodiscard]] static bool DoubleToInt64(double value,
                                                  Int64& output) noexcept
        {
            const double upper = 9223372036854775808.0;
            const double lower = -9223372036854775808.0;
            if (!(value >= lower && value < upper)) { return false; }
            output = static_cast<Int64>(value);
            return true;
        }

        /// <summary>检测两个 Int64 相加是否溢出。</summary>
        /// <param name="left">第一个加数。</param>
        /// <param name="right">第二个加数。</param>
        /// <param name="output">成功时写入和。</param>
        /// <returns>不溢出返回 true；溢出返回 false 且输出不变。</returns>
        [[nodiscard]] static bool TryAddInt64(Int64 left, Int64 right,
                                                Int64& output) noexcept
        {
            if (right > 0 && left > 9223372036854775807ll - right) { return false; }
            if (right < 0 && left < static_cast<Int64>(0x8000000000000000ull) - right)
            {
                return false;
            }
            output = left + right;
            return true;
        }
    };
}  // namespace ASL::Dynamic

// ---- 合并自 Dynamic/VariantCompareFast.h ----
// ============================================================================
//  ASL/Dynamic/VariantCompareFast.h
//  动态标量三路比较：整型跨符号安全比较、浮点与字节串字典序
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Variant 排序与等值判定需要处理有符号/无符号混合比较：直接把 Int64
//  与 UInt64 转成同一宽度会让负数变成巨大正数。本文件对混合整型先判
//  符号，对浮点按有序比较（NaN 视为相等以适配哈希键排序），对字符串
//  按无符号字节字典序，统一返回 -1/0/1 供条件分支直接消费。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Dynamic
{
    /// <summary>动态标量三路比较工具。</summary>
    class VariantCompareFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantCompareFast() = delete;

        /// <summary>比较两个有符号 64 位整数。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareInt64(Int64 left,
                                                  Int64 right) noexcept
        {
            return left < right ? -1 : (left > right ? 1 : 0);
        }

        /// <summary>比较两个无符号 64 位整数。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareUInt64(UInt64 left,
                                                   UInt64 right) noexcept
        {
            return left < right ? -1 : (left > right ? 1 : 0);
        }

        /// <summary>安全比较有符号与无符号 64 位整数（负数恒小于非负数）。</summary>
        /// <param name="left">有符号左值。</param>
        /// <param name="right">无符号右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareInt64UInt64(Int64 left,
                                                        UInt64 right) noexcept
        {
            if (left < 0) { return -1; }
            return CompareUInt64(static_cast<UInt64>(left), right);
        }

        /// <summary>比较两个 double（NaN 与任何数视为相等）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareDouble(double left,
                                                   double right) noexcept
        {
            return left < right ? -1 : (right < left ? 1 : 0);
        }

        /// <summary>按无符号字节字典序比较两个视图。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareString(StringView left,
                                                   StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }

        /// <summary>比较两个布尔值（false 小于 true）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareBool(bool left,
                                                 bool right) noexcept
        {
            if (left == right) { return 0; }
            return left ? 1 : -1;
        }
    };
}  // namespace ASL::Dynamic

// ---- 合并自 Dynamic/VariantHashFast.h ----
// ============================================================================
//  ASL/Dynamic/VariantHashFast.h
//  动态标量哈希混合：按类型标签与位模式稳定混洗，无分配
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Variant 字典与去重缓存需要为不同标量类型生成稳定且低碰撞的 32 位
//  哈希；if constexpr 类型分发与浮点位模式转换若散落各处容易不一致。
//  本文件提供 Bool/Int64/UInt64/Double/StringView 的固定哈希与带标签
//  混合入口，Double 按 IEEE 位模式读取，跨平台同表示下结果确定。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Dynamic
{
    /// <summary>动态标量值的稳定哈希计算与混合工具。</summary>
    class VariantHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantHashFast() = delete;

        /// <summary>混合两段 32 位值（32 位 finalizer 风格）。</summary>
        /// <param name="seed">累积种子。</param>
        /// <param name="part">新加入的 32 位片段。</param>
        /// <returns>混合后的种子。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 seed, UInt32 part) noexcept
        {
            UInt32 value = seed ^ (part + 0x9E3779B9u + (seed << 6) + (seed >> 2));
            value ^= value >> 16;
            value *= 0x85EBCA6Bu;
            value ^= value >> 13;
            value *= 0xC2B2AE35u;
            value ^= value >> 16;
            return value;
        }

        /// <summary>计算布尔值哈希。</summary>
        /// <param name="value">布尔值。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashBool(bool value) noexcept
        {
            return value ? 0x9E3779B9u : 0x85EBCA6Bu;
        }

        /// <summary>计算有符号 64 位整数哈希。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashInt64(Int64 value) noexcept
        {
            UInt64 bits = static_cast<UInt64>(value);
            if (value < 0) { bits ^= 0x9E3779B97F4A7C15ull; }
            return HashUInt64(bits);
        }

        /// <summary>计算无符号 64 位整数哈希。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashUInt64(UInt64 value) noexcept
        {
            return Combine(Combine(0u, static_cast<UInt32>(value)),
                           static_cast<UInt32>(value >> 32));
        }

        /// <summary>按 IEEE 754 位模式计算 double 哈希。</summary>
        /// <param name="value">输入浮点数。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashDouble(double value) noexcept
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            return HashUInt64(bits);
        }

        /// <summary>按字节计算字符串视图哈希。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashString(StringView text) noexcept
        {
            UInt32 seed = 2166136261u;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                seed ^= static_cast<UInt32>(static_cast<unsigned char>(text[i]));
                seed *= 16777619u;
            }
            return seed;
        }

        /// <summary>把类型标签与 64 位有效负载混合为带类型哈希。</summary>
        /// <param name="tag">类型标签。</param>
        /// <param name="bits">类型位模式或负载。</param>
        /// <returns>32 位哈希。</returns>
        [[nodiscard]] static UInt32 HashTagged(UInt8 tag, UInt64 bits) noexcept
        {
            return Combine(Combine(0u, static_cast<UInt32>(tag)),
                           HashUInt64(bits));
        }
    };
}  // namespace ASL::Dynamic

// ---- 合并自 Dynamic/VariantKeyFast.h ----
// ============================================================================
//  ASL/Dynamic/VariantKeyFast.h
//  动态对象键表快速路径：哈希+键比较的去重查找、更新与删除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  ExpandoObject 与动态属性包常以字符串键映射到 UInt64 值槽。逐项
//  重新哈希与线性比较在频繁读写时开销明显；本文件在调用方提供的键、
//  哈希、值三数组上缓存 32 位 FNV 哈希，Upsert 先查再追加，容量耗尽
//  或空指针时返回哨兵且不修改表。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Dynamic
{
    /// <summary>字符串键到 UInt64 值槽的查找与更新工具。</summary>
    class VariantKeyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantKeyFast() = delete;

        /// <summary>计算属性键的 32 位 FNV-1a 哈希。</summary>
        /// <param name="key">属性键。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt32 Hash(StringView key) noexcept
        {
            UInt32 state = 2166136261u;
            const SizeType keyLength = key.Length();
            for (SizeType i = 0; i < keyLength; ++i)
            {
                state ^= static_cast<UInt32>(static_cast<unsigned char>(key[i]));
                state *= 16777619u;
            }
            return state;
        }

        /// <summary>按键查找值槽下标。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="count">表项数。</param>
        /// <param name="key">目标键。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType Find(const StringView* keys,
                                             const UInt32* hashes,
                                             SizeType count,
                                             StringView key) noexcept
        {
            if (keys == nullptr || hashes == nullptr) { return count; }
            const UInt32 target = Hash(key);
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == target && keys[i] == key) { return i; }
            }
            return count;
        }

        /// <summary>按键读取值。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">表项数。</param>
        /// <param name="key">目标键。</param>
        /// <param name="value">成功时写入值。</param>
        /// <returns>找到返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool TryGet(const StringView* keys,
                                           const UInt32* hashes,
                                           const UInt64* values,
                                           SizeType count, StringView key,
                                           UInt64& value) noexcept
        {
            if (values == nullptr) { return false; }
            const SizeType index = Find(keys, hashes, count, key);
            if (index >= count) { return false; }
            value = values[index];
            return true;
        }

        /// <summary>设置键对应的值；键不存在时尝试追加新项。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，追加成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="key">属性键。</param>
        /// <param name="value">待写入值。</param>
        /// <returns>写入下标；表满或参数非法时返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Upsert(StringView* keys, UInt32* hashes,
                                               UInt64* values, SizeType& count,
                                               SizeType capacity, StringView key,
                                               UInt64 value)
        {
            if (keys == nullptr || hashes == nullptr || values == nullptr ||
                count >= capacity)
            {
                return count;
            }
            const UInt32 hash = Hash(key);
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == hash && keys[i] == key)
                {
                    values[i] = value;
                    return i;
                }
            }
            keys[count] = key;
            hashes[count] = hash;
            values[count] = value;
            const SizeType id = count;
            ++count;
            return id;
        }

        /// <summary>按下标删除键并前移后续元素。</summary>
        /// <param name="keys">键数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">当前项数，成功时减 1。</param>
        /// <param name="index">待删除下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool RemoveAt(StringView* keys, UInt32* hashes,
                                             UInt64* values, SizeType& count,
                                             SizeType index) noexcept
        {
            if (keys == nullptr || hashes == nullptr || values == nullptr ||
                index >= count)
            {
                return false;
            }
            for (SizeType i = index; i + 1 < count; ++i)
            {
                keys[i] = keys[i + 1];
                hashes[i] = hashes[i + 1];
                values[i] = values[i + 1];
            }
            --count;
            return true;
        }
    };
}  // namespace ASL::Dynamic

// ---- 合并自 Dynamic/VariantMergeFast.h ----
// ============================================================================
//  ASL/Dynamic/VariantMergeFast.h
//  有序键值表集合运算：交集/并集/差集单次归并写出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  动态对象差异比较与补丁合并需要按字符串键对两张有序表求交、并、差。
//  用小表逐项在大表中二分仍为 O(n log m)；两表已按升序排列时，双指针
//  归并只需 O(n + m)。本文件直接输出键与两侧值槽，容量不足时安全截断，
//  全部零分配。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Dynamic
{
    /// <summary>两张升序键值表的交、并、差归并工具。</summary>
    class VariantMergeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantMergeFast() = delete;

        /// <summary>比较两个键的字典序。</summary>
        /// <param name="left">左键。</param>
        /// <param name="right">右键。</param>
        /// <returns>left 小于 right 返回 -1，大于返回 1，相等返回 0。</returns>
        [[nodiscard]] static Int32 CompareKeys(StringView left,
                                                 StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }

        /// <summary>求两张升序表键的交集并输出两侧对应值。</summary>
        /// <param name="keysA">左键数组。</param>
        /// <param name="valuesA">左值数组。</param>
        /// <param name="countA">左表长度。</param>
        /// <param name="keysB">右键数组。</param>
        /// <param name="valuesB">右值数组。</param>
        /// <param name="countB">右表长度。</param>
        /// <param name="outKeys">输出键数组。</param>
        /// <param name="outA">输出左值数组。</param>
        /// <param name="outB">输出右值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出的公共项数。</returns>
        [[nodiscard]] static SizeType Intersect(
            const StringView* keysA, const UInt64* valuesA, SizeType countA,
            const StringView* keysB, const UInt64* valuesB, SizeType countB,
            StringView* outKeys, UInt64* outA, UInt64* outB,
            SizeType capacity) noexcept
        {
            if (keysA == nullptr || valuesA == nullptr ||
                keysB == nullptr || valuesB == nullptr ||
                outKeys == nullptr || outA == nullptr || outB == nullptr)
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while (i < countA && j < countB && written < capacity)
            {
                const Int32 cmp = CompareKeys(keysA[i], keysB[j]);
                if (cmp < 0) { ++i; }
                else if (cmp > 0) { ++j; }
                else
                {
                    outKeys[written] = keysA[i];
                    outA[written] = valuesA[i];
                    outB[written] = valuesB[j];
                    ++written;
                    ++i;
                    ++j;
                }
            }
            return written;
        }

        /// <summary>求两张升序表键的并集（同键取左值）。</summary>
        /// <param name="keysA">左键数组。</param>
        /// <param name="valuesA">左值数组。</param>
        /// <param name="countA">左表长度。</param>
        /// <param name="keysB">右键数组。</param>
        /// <param name="valuesB">右值数组。</param>
        /// <param name="countB">右表长度。</param>
        /// <param name="outKeys">输出键数组。</param>
        /// <param name="outValues">输出值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出的项数。</returns>
        [[nodiscard]] static SizeType Union(
            const StringView* keysA, const UInt64* valuesA, SizeType countA,
            const StringView* keysB, const UInt64* valuesB, SizeType countB,
            StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
        {
            if (keysA == nullptr || valuesA == nullptr ||
                keysB == nullptr || valuesB == nullptr ||
                outKeys == nullptr || outValues == nullptr)
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while ((i < countA || j < countB) && written < capacity)
            {
                Int32 cmp = 1;
                if (i < countA && j < countB)
                {
                    cmp = CompareKeys(keysA[i], keysB[j]);
                }
                else if (i >= countA)
                {
                    cmp = 1;
                }
                else
                {
                    cmp = -1;
                }
                if (cmp < 0)
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++i;
                }
                else if (cmp > 0)
                {
                    outKeys[written] = keysB[j];
                    outValues[written] = valuesB[j];
                    ++j;
                }
                else
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++i;
                    ++j;
                }
                ++written;
            }
            return written;
        }

        /// <summary>求左表相对于右表的差集（仅保留左表独有键）。</summary>
        /// <param name="keysA">左键数组。</param>
        /// <param name="valuesA">左值数组。</param>
        /// <param name="countA">左表长度。</param>
        /// <param name="keysB">右键数组。</param>
        /// <param name="countB">右表长度。</param>
        /// <param name="outKeys">输出键数组。</param>
        /// <param name="outValues">输出左值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出的项数。</returns>
        [[nodiscard]] static SizeType Difference(
            const StringView* keysA, const UInt64* valuesA, SizeType countA,
            const StringView* keysB, SizeType countB,
            StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
        {
            if (keysA == nullptr || valuesA == nullptr ||
                keysB == nullptr || outKeys == nullptr || outValues == nullptr)
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while (i < countA && written < capacity)
            {
                if (j >= countB)
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++written;
                    ++i;
                    continue;
                }
                const Int32 cmp = CompareKeys(keysA[i], keysB[j]);
                if (cmp < 0)
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++written;
                    ++i;
                }
                else if (cmp > 0)
                {
                    ++j;
                }
                else
                {
                    ++i;
                    ++j;
                }
            }
            return written;
        }
    };
}  // namespace ASL::Dynamic
