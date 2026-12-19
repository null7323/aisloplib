// ============================================================================
//  ASL/Text/WhitespaceSplitFast.h
//  ASCII 空白分词零拷贝游标：单遍查表跳过空白、不构造中间列表
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志与命令行常见"按空白取词"场景，只需要逐个读取 token 而不需要一次性
//  分配 List<StringView>。本文件以 256 项空白表单遍扫描，提供游标式 Next、
//  计数、限量收集与 token 序列比较；空白集合与
//  StringView::SplitAny(" \t\r\n\v\f", RemoveEmptyEntries) 一致。
// ============================================================================
#ifndef ASL_TEXT_WHITESPACESPLITFAST_H
#define ASL_TEXT_WHITESPACESPLITFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 空白分词的零拷贝扫描器。</summary>
    class WhitespaceSplitFast final
    {
    public:
        /// <summary>分词游标：保存源视图与当前读取位置。</summary>
        struct Cursor
        {
            /// <summary>待扫描的源文本视图。</summary>
            StringView Source;
            /// <summary>当前字节偏移。</summary>
            SizeType Offset = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        WhitespaceSplitFast() = delete;

        /// <summary>返回 256 项 ASCII 空白标记表。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* WhitespaceTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    for (int i = 0x09; i <= 0x0D; ++i) { values[i] = 1; }
                    values[0x20] = 1;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>创建指向文本起点的游标。</summary>
        /// <param name="text">待扫描文本。</param>
        /// <returns>初始游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView text) noexcept
        {
            return Cursor{text, 0};
        }

        /// <summary>读取下一个非空白 token（不复制字节）。</summary>
        /// <param name="cursor">读写游标，成功后推进到 token 末尾。</param>
        /// <param name="token">输出的 token 视图；无更多 token 时清空。</param>
        /// <returns>读到 token 返回 true，否则 false。</returns>
        static bool Next(Cursor& cursor, StringView& token) noexcept
        {
            const UInt8* table = WhitespaceTable();
            const SizeType length = cursor.Source.Length();
            SizeType i = cursor.Offset;
            while (i < length && table[static_cast<unsigned char>(cursor.Source[i])] != 0)
            {
                ++i;
            }
            if (i >= length)
            {
                cursor.Offset = length;
                token = StringView();
                return false;
            }
            const SizeType start = i;
            while (i < length && table[static_cast<unsigned char>(cursor.Source[i])] == 0)
            {
                ++i;
            }
            token = cursor.Source.SubView(start, i - start);
            cursor.Offset = i;
            return true;
        }

        /// <summary>跳过当前位置的空白，返回下一个非空白偏移。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="start">起始偏移（越界时按末尾处理）。</param>
        /// <returns>下一个非空白偏移；若已到末尾则返回 text.Length()。</returns>
        [[nodiscard]] static SizeType SkipWhitespace(StringView text,
                                                     SizeType start = 0) noexcept
        {
            const UInt8* table = WhitespaceTable();
            SizeType i = start > text.Length() ? text.Length() : start;
            while (i < text.Length() &&
                   table[static_cast<unsigned char>(text[i])] != 0)
            {
                ++i;
            }
            return i;
        }

        /// <summary>统计文本中非空白 token 的个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>token 数量。</returns>
        [[nodiscard]] static SizeType Count(StringView text) noexcept
        {
            SizeType count = 0;
            Cursor cursor = Begin(text);
            StringView token;
            while (Next(cursor, token)) { ++count; }
            return count;
        }

        /// <summary>收集最多 limit 个 token 视图（limit 为 0 表示不限制）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="limit">最大 token 个数。</param>
        /// <returns>token 视图列表，生命周期与 text 一致。</returns>
        [[nodiscard]] static Collections::List<StringView> Collect(StringView text,
                                                                   SizeType limit = 0)
        {
            Collections::List<StringView> tokens;
            Cursor cursor = Begin(text);
            StringView token;
            while (Next(cursor, token))
            {
                tokens.PushBack(token);
                if (limit != 0 && tokens.Count() >= limit) { break; }
            }
            return tokens;
        }

        /// <summary>逐 token 比较两个文本的空白分词结果是否一致。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>token 数量与内容逐项一致返回 true。</returns>
        [[nodiscard]] static bool EqualsTokens(StringView left, StringView right) noexcept
        {
            Cursor a = Begin(left);
            Cursor b = Begin(right);
            StringView leftToken;
            StringView rightToken;
            for (;;)
            {
                const bool aOk = Next(a, leftToken);
                const bool bOk = Next(b, rightToken);
                if (aOk != bOk) { return false; }
                if (!aOk) { return true; }
                if (leftToken != rightToken) { return false; }
            }
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_WHITESPACESPLITFAST_H
