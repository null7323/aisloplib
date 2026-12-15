#pragma once

// ============================================================================
//  ASL/Collections/BitArray.h
//  BitArray —— 动态位数组（每个位 1 bit，按 64 位字存储）
//
//  何时使用：
//    * 布尔标记集合（visited 表、脏位图、权限位）
//    * 需要整体做按位运算（与 / 或 / 异或 / 取反）的场合
//    * 素数筛、位图索引等对内存敏感的场景
//
//  实现要点：
//    * 内部按 UInt64 字存储，Get / Set 只是一次掩码运算；
//    * 尾部多余的位始终为 0，因此 Count 与按位运算都无需特判；
//    * PopCount / FindFirstSet 直接使用 CPU 指令（popcnt / bsf）。
// ============================================================================

#include "../Core/Math.h"
#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"

#include <cstring>

namespace ASL::Collections
{
    template <typename Allocator = ASL::Memory::DefaultAllocator<UInt64>>
    /// <summary>类型 <c>BitArray</c>：职责与用法见下列公开成员。</summary>
    class BitArray
    {
    private:
        /// <summary>别名 <c>AllocTraits</c>：等价于声明中的目标类型。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;

        /// <summary>保存 <c>BitsPerWord</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType BitsPerWord = 64;

        /// <summary>保存 <c>words</c> 的状态；类型与取值范围见声明。</summary>
        UInt64* words;
        /// <summary>保存 <c>bitCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType bitCount;
        /// <summary>保存 <c>wordCapacity</c> 的状态；类型与取值范围见声明。</summary>
        SizeType wordCapacity;

        /// <summary>提供 <c>WordsFor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType WordsFor(SizeType bits) noexcept
        {
            return (bits + BitsPerWord - 1) / BitsPerWord;
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept
        {
            if (words == nullptr)
            {
                return;
            }
            AllocTraits::Deallocate(words, wordCapacity);
            words = nullptr;
            bitCount = 0;
            wordCapacity = 0;
        }

        /// <summary>保证容量足够；新增的字清零</summary>
        /// <param name="requiredWords">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnsureWords(SizeType requiredWords)
        {
            if (requiredWords <= wordCapacity)
            {
                return;
            }

            SizeType newCapacity = (wordCapacity == 0) ? 4 : wordCapacity;
            while (newCapacity < requiredWords)
            {
                newCapacity *= 2;
            }

            UInt64* newWords = AllocTraits::Allocate(newCapacity);
            if (newWords == nullptr)
            {
                return;
            }
            std::memset(static_cast<void*>(newWords), 0, newCapacity * sizeof(UInt64));
            if (words != nullptr && wordCapacity != 0)
            {
                std::memcpy(static_cast<void*>(newWords), static_cast<const void*>(words),
                            wordCapacity * sizeof(UInt64));
                AllocTraits::Deallocate(words, wordCapacity);
            }
            words = newWords;
            wordCapacity = newCapacity;
        }

        /// <summary>把 [bitCount, wordCapacity*64) 的尾部位清零，维持不变式</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ClearTailBits() noexcept
        {
            if (words == nullptr || bitCount == 0)
            {
                return;
            }
            SizeType usedWords = WordsFor(bitCount);
            SizeType remainder = bitCount % BitsPerWord;
            if (remainder != 0)
            {
                UInt64 mask = (remainder == 0) ? ~0ull : ((1ull << remainder) - 1ull);
                words[usedWords - 1] &= mask;
            }
        }

    public:
        // --------------------------------------------------------------------
        // 构造与析构
        // --------------------------------------------------------------------
        /// <summary>提供 <c>BitArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitArray() noexcept
            : words(nullptr)
            , bitCount(0)
            , wordCapacity(0)
        {}

        /// <summary>提供 <c>BitArray</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="initialValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BitArray(SizeType count, bool initialValue = false)
            : BitArray()
        {
            Resize(count, initialValue);
        }

        /// <summary>提供 <c>BitArray</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitArray(const BitArray& other)
            : BitArray()
        {
            Resize(other.bitCount, false);
            if (words != nullptr && other.words != nullptr)
            {
                std::memcpy(static_cast<void*>(words), static_cast<const void*>(other.words),
                            WordsFor(other.bitCount) * sizeof(UInt64));
            }
        }

        /// <summary>提供 <c>BitArray</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitArray(BitArray&& other) noexcept
            : words(other.words)
            , bitCount(other.bitCount)
            , wordCapacity(other.wordCapacity)
        {
            other.words = nullptr;
            other.bitCount = 0;
            other.wordCapacity = 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BitArray& operator=(const BitArray& other)
        {
            if (this != &other)
            {
                BitArray temporary(other);
                Swap(temporary);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        BitArray& operator=(BitArray&& other) noexcept
        {
            if (this != &other)
            {
                Dispose();
                words = other.words;
                bitCount = other.bitCount;
                wordCapacity = other.wordCapacity;
                other.words = nullptr;
                other.bitCount = 0;
                other.wordCapacity = 0;
            }
            return *this;
        }

        /// <summary>提供 <c>~BitArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~BitArray()
        {
            Dispose();
        }

        // --------------------------------------------------------------------
        // 基本信息
        // --------------------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return bitCount;
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return bitCount == 0;
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return wordCapacity * BitsPerWord;
        }

        // --------------------------------------------------------------------
        // 单个位
        // --------------------------------------------------------------------
        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] bool Get(SizeType index) const noexcept
        {
            if (index >= bitCount || words == nullptr)
            {
                return false;
            }
            return ((words[index / BitsPerWord] >> (index % BitsPerWord)) & 1ull) != 0;
        }

        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set(SizeType index, bool value = true) noexcept
        {
            if (index >= bitCount || words == nullptr)
            {
                return;
            }
            UInt64 mask = 1ull << (index % BitsPerWord);
            if (value)
            {
                words[index / BitsPerWord] |= mask;
            }
            else
            {
                words[index / BitsPerWord] &= ~mask;
            }
        }

        /// <summary>提供 <c>Toggle</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        void Toggle(SizeType index) noexcept
        {
            if (index >= bitCount || words == nullptr)
            {
                return;
            }
            words[index / BitsPerWord] ^= (1ull << (index % BitsPerWord));
        }

        /// <summary>便捷下标访问（只读）</summary>
        [[nodiscard]] bool operator[](SizeType index) const noexcept
        {
            return Get(index);
        }

        // --------------------------------------------------------------------
        // 整体操作
        // --------------------------------------------------------------------
        /// <summary>设置 <c>SetAll</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAll(bool value) noexcept
        {
            if (words == nullptr || wordCapacity == 0)
            {
                return;
            }
            std::memset(static_cast<void*>(words), value ? 0xFF : 0x00, wordCapacity * sizeof(UInt64));
            ClearTailBits();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            SetAll(false);
        }

        /// <summary>调整位数；新增位按 value 初始化</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Resize(SizeType count, bool value = false)
        {
            if (count > bitCount)
            {
                EnsureWords(WordsFor(count));
                if (words == nullptr)
                {
                    return;
                }
                SizeType oldCount = bitCount;
                bitCount = count;
                if (value)
                {
                    // 先把新增区域置 1，再恢复旧位的原值
                    for (SizeType i = oldCount; i < count; ++i)
                    {
                        Set(i, true);
                    }
                }
            }
            else if (count < bitCount)
            {
                bitCount = count;
                ClearTailBits();
            }
        }

        /// <summary>1 的个数</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType CountSetBits() const noexcept
        {
            if (words == nullptr || bitCount == 0)
            {
                return 0;
            }
            SizeType total = 0;
            SizeType usedWords = WordsFor(bitCount);
            for (SizeType i = 0; i < usedWords; ++i)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(words[i]));
            }
            return total;
        }

        /// <summary>第一个为 value 的下标；不存在返回 InvalidIndex</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType FindFirst(bool value = true) const noexcept
        {
            if (words == nullptr || bitCount == 0)
            {
                return InvalidIndex;
            }
            SizeType usedWords = WordsFor(bitCount);
            for (SizeType i = 0; i < usedWords; ++i)
            {
                UInt64 word = words[i];
                if (!value)
                {
                    word = ~word;
                }
                if (word == 0)
                {
                    continue;
                }
                SizeType offset = static_cast<SizeType>(BitOperations::CountTrailingZeros(word));
                SizeType index = i * BitsPerWord + offset;
                return index < bitCount ? index : InvalidIndex;
            }
            return InvalidIndex;
        }

        // --------------------------------------------------------------------
        // 按位运算（长度不同时按较小者对齐，多余部分保持不变）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>And</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitArray& And(const BitArray& other) noexcept
        {
            SizeType usedWords = Math::Min(WordsFor(bitCount), WordsFor(other.bitCount));
            for (SizeType i = 0; i < usedWords; ++i)
            {
                words[i] &= other.words[i];
            }
            return *this;
        }

        /// <summary>提供 <c>Or</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitArray& Or(const BitArray& other) noexcept
        {
            SizeType usedWords = Math::Min(WordsFor(bitCount), WordsFor(other.bitCount));
            for (SizeType i = 0; i < usedWords; ++i)
            {
                words[i] |= other.words[i];
            }
            ClearTailBits();
            return *this;
        }

        /// <summary>提供 <c>Xor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitArray& Xor(const BitArray& other) noexcept
        {
            SizeType usedWords = Math::Min(WordsFor(bitCount), WordsFor(other.bitCount));
            for (SizeType i = 0; i < usedWords; ++i)
            {
                words[i] ^= other.words[i];
            }
            ClearTailBits();
            return *this;
        }

        /// <summary>提供 <c>Not</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BitArray& Not() noexcept
        {
            if (words == nullptr)
            {
                return *this;
            }
            for (SizeType i = 0; i < WordsFor(bitCount); ++i)
            {
                words[i] = ~words[i];
            }
            ClearTailBits();
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const BitArray& other) const noexcept
        {
            if (bitCount != other.bitCount)
            {
                return false;
            }
            SizeType usedWords = WordsFor(bitCount);
            for (SizeType i = 0; i < usedWords; ++i)
            {
                if (words[i] != other.words[i])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const BitArray& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>原始字指针（长度 Count 位，尾部多余位为 0）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const UInt64* Words() const noexcept
        {
            return words;
        }

        /// <summary>提供 <c>WordCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType WordCount() const noexcept
        {
            return WordsFor(bitCount);
        }

        /// <summary>提供 <c>Swap</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(BitArray& other) noexcept
        {
            UInt64* temporaryWords = words;
            words = other.words;
            other.words = temporaryWords;

            SizeType temporaryValue = bitCount;
            bitCount = other.bitCount;
            other.bitCount = temporaryValue;

            temporaryValue = wordCapacity;
            wordCapacity = other.wordCapacity;
            other.wordCapacity = temporaryValue;
        }
    };
}  // namespace ASL::Collections
