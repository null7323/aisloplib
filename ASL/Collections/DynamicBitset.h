#pragma once

// ============================================================================
//  ASL/Collections/DynamicBitset.h
//  DynamicBitset —— Boost.DynamicBitset 风格的动态位集合门面
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 底层复用 Collections::BitArray（64 位字 + SIMD 友好的批量运算），
//    本文件只补 Boost 习惯的命名与运算符：set/reset/flip/test、find_next、
//    &= |= ^= ~ << >>、is_subset_of、to_ulong、to_string；
//  * 不重复实现存储，避免两套位容器行为漂移；
//  * 位下标 0 恒为最低位，ToString/移位都按这个约定（与 boost 一致）。
// ============================================================================

#include "BitArray.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Span.h"

namespace ASL::Collections
{
    /// <summary>类型 <c>DynamicBitset</c>：职责与用法见下列公开成员。</summary>
    class DynamicBitset
    {
    private:
        /// <summary>保存 <c>bits</c> 的状态；类型与取值范围见声明。</summary>
        BitArray<> bits;

    public:
        /// <summary>可写位代理（对应 boost::dynamic_bitset::reference）。</summary>
        class Reference
        {
        private:
            /// <summary>保存 <c>owner</c> 的状态；类型与取值范围见声明。</summary>
            DynamicBitset* owner;
            /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
            SizeType index;

        public:
            /// <summary>构造位代理。</summary>
            /// <param name="target">所属位集合。</param>
            /// <param name="position">位下标。</param>
            Reference(DynamicBitset& target, SizeType position) noexcept
                : owner(&target)
                , index(position)
            {}

            /// <summary>写入该位。</summary>
            /// <param name="value">新值。</param>
            /// <returns>自身引用。</returns>
            Reference& operator=(bool value) noexcept
            {
                owner->Set(index, value);
                return *this;
            }

            /// <summary>从另一个位代理写入该位。</summary>
            /// <param name="other">源位代理。</param>
            /// <returns>自身引用。</returns>
            Reference& operator=(const Reference& other) noexcept
            {
                owner->Set(index, static_cast<bool>(other));
                return *this;
            }

            /// <summary>读取该位。</summary>
            /// <returns>位值。</returns>
            [[nodiscard]] operator bool() const noexcept
            {
                return owner->Test(index);
            }

            /// <summary>翻转该位。</summary>
            /// <returns>翻转前的值。</returns>
            [[nodiscard]] bool Flip() noexcept
            {
                const bool previous = owner->Test(index);
                owner->Flip(index);
                return previous;
            }
        };

        /// <summary>构造空位集合。</summary>
        DynamicBitset() = default;

        /// <summary>构造指定长度的位集合。</summary>
        /// <param name="count">位数。</param>
        /// <param name="initialValue">所有位的初值。</param>
        explicit DynamicBitset(SizeType count, bool initialValue = false)
            : bits(count, initialValue)
        {}

        /// <summary>位数（与 Count 等价，避免遮蔽 ASL::SizeType 类型名）。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType BitCount() const noexcept
        {
            return bits.Count();
        }

        /// <summary>位数。</summary>
        /// <returns>位数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return bits.Count();
        }

        /// <summary>是否没有任何位。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return bits.IsEmpty();
        }

        /// <summary>调整位数；新增位按 value 初始化。</summary>
        /// <param name="count">新的位数。</param>
        /// <param name="value">新增位的值。</param>
        void Resize(SizeType count, bool value = false)
        {
            bits.Resize(count, value);
        }

        /// <summary>清空为 0 位。</summary>
        void Clear() noexcept
        {
            bits.Clear();
            bits.Resize(0);
        }

        /// <summary>读取指定位；越界返回 false。</summary>
        /// <param name="index">位下标。</param>
        /// <returns>位值。</returns>
        [[nodiscard]] bool Test(SizeType index) const noexcept
        {
            return index < bits.Count() && bits.Get(index);
        }

        /// <summary>只读位访问。</summary>
        /// <param name="index">位下标。</param>
        /// <returns>位值。</returns>
        [[nodiscard]] bool operator[](SizeType index) const noexcept
        {
            return Test(index);
        }

        /// <summary>可写位访问。</summary>
        /// <param name="index">位下标。</param>
        /// <returns>位代理。</returns>
        [[nodiscard]] Reference operator[](SizeType index) noexcept
        {
            return Reference(*this, index);
        }

        /// <summary>设置某一位（对应 boost::dynamic_bitset::set(pos, value)）。</summary>
        /// <param name="index">位下标。</param>
        /// <param name="value">新值，默认 true。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& Set(SizeType index, bool value = true) noexcept
        {
            if (index < bits.Count())
            {
                bits.Set(index, value);
            }
            return *this;
        }

        /// <summary>把所有位设为 value（对应 set() 无参形式）。</summary>
        /// <param name="value">新值。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& SetAll(bool value = true) noexcept
        {
            bits.SetAll(value);
            return *this;
        }

        /// <summary>把某一位清成 0（对应 reset(pos)）。</summary>
        /// <param name="index">位下标。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& Reset(SizeType index) noexcept
        {
            return Set(index, false);
        }

        /// <summary>把所有位清成 0（对应 reset()）。</summary>
        /// <returns>自身引用。</returns>
        DynamicBitset& Reset() noexcept
        {
            return SetAll(false);
        }

        /// <summary>翻转某一位（对应 flip(pos)）。</summary>
        /// <param name="index">位下标。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& Flip(SizeType index) noexcept
        {
            if (index < bits.Count())
            {
                bits.Toggle(index);
            }
            return *this;
        }

        /// <summary>翻转所有位（对应 flip()）。</summary>
        /// <returns>自身引用。</returns>
        DynamicBitset& Flip() noexcept
        {
            bits.Not();
            return *this;
        }

        /// <summary>置位位数（popcount）。</summary>
        /// <returns>1 的个数。</returns>
        [[nodiscard]] SizeType CountOnes() const noexcept
        {
            return bits.CountSetBits();
        }

        /// <summary>是否至少有一个 1。</summary>
        /// <returns>存在时为 true。</returns>
        [[nodiscard]] bool Any() const noexcept
        {
            return bits.CountSetBits() != 0;
        }

        /// <summary>是否全为 0。</summary>
        /// <returns>全零时为 true。</returns>
        [[nodiscard]] bool None() const noexcept
        {
            return !Any();
        }

        /// <summary>是否所有位都是 1。</summary>
        /// <returns>全一时为 true。</returns>
        [[nodiscard]] bool All() const noexcept
        {
            return bits.FindFirst(false) == InvalidIndex;
        }

        /// <summary>第一个置位下标（对应 find_first）。</summary>
        /// <returns>下标；不存在返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType FindFirst() const noexcept
        {
            return bits.FindFirst(true);
        }

        /// <summary>严格大于 position 的第一个置位下标（对应 find_next）。</summary>
        /// <param name="position">起点下标（不含）。</param>
        /// <returns>下标；不存在返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] SizeType FindNext(SizeType position) const noexcept
        {
            for (SizeType i = position + 1; i < bits.Count(); ++i)
            {
                if (bits.Get(i))
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>按位与赋值。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& operator&=(const DynamicBitset& other) noexcept
        {
            bits.And(other.bits);
            return *this;
        }

        /// <summary>按位或赋值。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& operator|=(const DynamicBitset& other) noexcept
        {
            bits.Or(other.bits);
            return *this;
        }

        /// <summary>按位异或赋值。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& operator^=(const DynamicBitset& other) noexcept
        {
            bits.Xor(other.bits);
            return *this;
        }

        /// <summary>左移赋值：低位补 0，高位溢出丢弃，位数不变。</summary>
        /// <param name="shift">左移位数。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& operator<<=(SizeType shift) noexcept
        {
            const SizeType count = bits.Count();
            if (shift == 0 || shift >= count)
            {
                Reset();
                return *this;
            }
            for (SizeType i = count; i > shift; --i)
            {
                bits.Set(i - 1, bits.Get(i - 1 - shift));
            }
            for (SizeType i = 0; i < shift; ++i)
            {
                bits.Set(i, false);
            }
            return *this;
        }

        /// <summary>右移赋值：高位补 0，低位溢出丢弃，位数不变。</summary>
        /// <param name="shift">右移位数。</param>
        /// <returns>自身引用。</returns>
        DynamicBitset& operator>>=(SizeType shift) noexcept
        {
            const SizeType count = bits.Count();
            if (shift == 0 || shift >= count)
            {
                Reset();
                return *this;
            }
            for (SizeType i = 0; i + shift < count; ++i)
            {
                bits.Set(i, bits.Get(i + shift));
            }
            for (SizeType i = count - shift; i < count; ++i)
            {
                bits.Set(i, false);
            }
            return *this;
        }

        /// <summary>是否为 other 的子集（所有置位都出现在 other 里）。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>是子集时为 true。</returns>
        [[nodiscard]] bool IsSubsetOf(const DynamicBitset& other) const noexcept
        {
            const SizeType count = bits.Count() < other.bits.Count()
                                   ? bits.Count()
                                   : other.bits.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                if (bits.Get(i) && !other.bits.Get(i))
                {
                    return false;
                }
            }
            for (SizeType i = count; i < bits.Count(); ++i)
            {
                if (bits.Get(i))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>是否为 other 的真子集。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>是真子集时为 true。</returns>
        [[nodiscard]] bool IsProperSubsetOf(const DynamicBitset& other) const noexcept
        {
            return IsSubsetOf(other) && *this != other;
        }

        /// <summary>是否与 other 没有公共置位。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>无交集时为 true。</returns>
        [[nodiscard]] bool IsDisjoint(const DynamicBitset& other) const noexcept
        {
            const SizeType count = bits.Count() < other.bits.Count()
                                   ? bits.Count()
                                   : other.bits.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                if (bits.Get(i) && other.bits.Get(i))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>低 64 位打包成整数（对应 to_ulong）。</summary>
        /// <returns>低 64 位组成的无符号整数。</returns>
        [[nodiscard]] UInt64 ToUInt64() const noexcept
        {
            UInt64 result = 0;
            const SizeType count = bits.Count() < 64 ? bits.Count() : 64;
            for (SizeType i = 0; i < count; ++i)
            {
                if (bits.Get(i))
                {
                    result |= (UInt64(1) << i);
                }
            }
            return result;
        }

        /// <summary>输出 0/1 文本，位 0 在最右侧（对应 boost::to_string）。</summary>
        /// <returns>由 '0' / '1' 组成的字符串。</returns>
        [[nodiscard]] String ToString() const
        {
            const SizeType count = bits.Count();
            if (count == 0)
            {
                return String();
            }
            return String::Build(count, [this, count](char* destination)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    destination[i] = bits.Get(count - 1 - i) ? '1' : '0';
                }
            });
        }

        /// <summary>逐位相等比较（长度按较长的补齐 0）。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] bool operator==(const DynamicBitset& other) const noexcept
        {
            const SizeType count = bits.Count() > other.bits.Count()
                                   ? bits.Count()
                                   : other.bits.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                if (Test(i) != other.Test(i))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>逐位不等比较。</summary>
        /// <param name="other">被比较集合。</param>
        /// <returns>不等时为 true。</returns>
        [[nodiscard]] bool operator!=(const DynamicBitset& other) const noexcept
        {
            return !(*this == other);
        }
    };

    /// <summary>按位取反（返回新集合）。</summary>
    /// <param name="value">源集合。</param>
    /// <returns>取反后的集合。</returns>
    [[nodiscard]] inline DynamicBitset operator~(DynamicBitset value) noexcept
    {
        return value.Flip();
    }

    /// <summary>按位与（返回新集合）。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <returns>结果集合。</returns>
    [[nodiscard]] inline DynamicBitset operator&(DynamicBitset left,
                                                 const DynamicBitset& right) noexcept
    {
        left &= right;
        return left;
    }

    /// <summary>按位或（返回新集合）。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <returns>结果集合。</returns>
    [[nodiscard]] inline DynamicBitset operator|(DynamicBitset left,
                                                 const DynamicBitset& right) noexcept
    {
        left |= right;
        return left;
    }

    /// <summary>按位异或（返回新集合）。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <returns>结果集合。</returns>
    [[nodiscard]] inline DynamicBitset operator^(DynamicBitset left,
                                                 const DynamicBitset& right) noexcept
    {
        left ^= right;
        return left;
    }

    /// <summary>左移（返回新集合）。</summary>
    /// <param name="value">源集合。</param>
    /// <param name="shift">左移位数。</param>
    /// <returns>结果集合。</returns>
    [[nodiscard]] inline DynamicBitset operator<<(DynamicBitset value, SizeType shift) noexcept
    {
        value <<= shift;
        return value;
    }

    /// <summary>右移（返回新集合）。</summary>
    /// <param name="value">源集合。</param>
    /// <param name="shift">右移位数。</param>
    /// <returns>结果集合。</returns>
    [[nodiscard]] inline DynamicBitset operator>>(DynamicBitset value, SizeType shift) noexcept
    {
        value >>= shift;
        return value;
    }
}  // namespace ASL::Collections
