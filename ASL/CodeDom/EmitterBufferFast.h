// ============================================================================
//  ASL/CodeDom/EmitterBufferFast.h
//  代码生成输出缓冲：定长字符数组直写、缩进与溢出标记
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器常连续输出成千上万个小片段，逐次 String::PushBack 虽会
//  预留容量但仍需维护动态存储。本文件在调用方提供的定长缓冲上直接写入，
//  支持片段、字符、缩进与行尾，任何越界只截断并置 overflow 标记，
//  最后一次性 ToString 生成结果，零中间分配。
// ============================================================================
#ifndef ASL_CODEDOM_EMITTERBUFFERFAST_H
#define ASL_CODEDOM_EMITTERBUFFERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>绑定外部定长缓冲的代码输出器。</summary>
    class EmitterBufferFast final
    {
    public:
        /// <summary>构造未绑定的输出器。</summary>
        EmitterBufferFast() noexcept = default;

        /// <summary>绑定可写字符数组并重置状态。</summary>
        /// <param name="buffer">目标字符数组。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(char* buffer, SizeType capacity) noexcept
        {
            if (buffer == nullptr || capacity == 0) { return false; }
            buffer_ = buffer;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空输出长度与溢出标记。</summary>
        void Clear() noexcept { length_ = 0; overflow_ = false; }

        /// <summary>已写入字符数（截断前的请求不计）。</summary>
        /// <returns>缓冲内字符数。</returns>
        [[nodiscard]] SizeType Length() const noexcept { return length_; }

        /// <summary>缓冲容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>是否曾发生容量不足。</summary>
        /// <returns>发生截断或写入失败返回 true。</returns>
        [[nodiscard]] bool IsOverflow() const noexcept { return overflow_; }

        /// <summary>追加字符串视图。</summary>
        /// <param name="text">待写入文本。</param>
        /// <returns>实际写入字符数；未绑定返回 0。</returns>
        [[nodiscard]] SizeType Write(StringView text) noexcept
        {
            if (buffer_ == nullptr) { return 0; }
            if (text.Length() > capacity_ - length_)
            {
                overflow_ = true;
                const SizeType allowed = capacity_ - length_;
                for (SizeType i = 0; i < allowed; ++i)
                {
                    buffer_[length_++] = text[i];
                }
                return allowed;
            }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                buffer_[length_++] = text[i];
            }
            return text.Length();
        }

        /// <summary>追加单个字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>成功写入返回 true；容量不足或空指针返回 false。</returns>
        [[nodiscard]] bool WriteChar(char ch) noexcept
        {
            if (buffer_ == nullptr || length_ >= capacity_)
            {
                overflow_ = true;
                return false;
            }
            buffer_[length_++] = ch;
            return true;
        }

        /// <summary>写入 level×width 个缩进字符。</summary>
        /// <param name="level">缩进层数。</param>
        /// <param name="width">每层字符数。</param>
        /// <param name="fill">缩进字符。</param>
        /// <returns>实际写入字符数。</returns>
        [[nodiscard]] SizeType WriteIndent(SizeType level,
                                             SizeType width = 4,
                                             char fill = ' ') noexcept
        {
            if (buffer_ == nullptr || width == 0) { return 0; }
            if (level > capacity_ / width)
            {
                overflow_ = true;
                level = capacity_ / width;
            }
            SizeType wanted = level * width;
            const SizeType allowed = capacity_ - length_;
            if (wanted > allowed)
            {
                overflow_ = true;
                wanted = allowed;
            }
            for (SizeType i = 0; i < wanted; ++i) { buffer_[length_++] = fill; }
            return wanted;
        }

        /// <summary>写出当前缓冲内容到 String。</summary>
        /// <returns>长度为 Length() 的字符串；未绑定返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (buffer_ == nullptr) { return String(); }
            String result;
            result.Resize(length_);
            char* target = result.MutableData();
            for (SizeType i = 0; i < length_; ++i) { target[i] = buffer_[i]; }
            return result;
        }

    private:
        char* buffer_ = nullptr;
        SizeType capacity_ = 0;
        SizeType length_ = 0;
        bool overflow_ = false;
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_EMITTERBUFFERFAST_H
