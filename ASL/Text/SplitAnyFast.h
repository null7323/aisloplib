// ============================================================================
//  ASL/Text/SplitAnyFast.h
//  多分隔符零拷贝分词游标：256 项位图 + 单遍推进
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  StringView::SplitAny 一次性构造片段列表（便于批量处理），但流式解析
//  （如逐行读取 CSV 记录、按空白与标点切词）只需要顺序取片段，避免容器
//  分配。本文件复用 256 项分隔符位图，以游标逐段返回视图，支持计数、
//  限量收集与跳过空段，行为与 SplitAny 的非裁剪选项一致。
// ============================================================================
#ifndef ASL_TEXT_SPLITANYFAST_H
#define ASL_TEXT_SPLITANYFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>按任意 ASCII 分隔符集合切分的零拷贝游标。</summary>
    class SplitAnyFast final
    {
    public:
        /// <summary>分词游标：源视图、当前位置与分隔符位图。</summary>
        struct Cursor
        {
            /// <summary>待扫描源文本。</summary>
            StringView Source;
            /// <summary>当前读取偏移。</summary>
            SizeType Offset = 0;
            /// <summary>256 项分隔符位图（1 表示该字节为分隔符）。</summary>
            UInt8 Separators[256] = {};
            /// <summary>是否已产出最后一个片段（用于无分隔符与末尾空段）。</summary>
            bool Done = false;
        };

        /// <summary>静态类，禁止实例化。</summary>
        SplitAnyFast() = delete;

        /// <summary>构建指向文本起点的分词游标。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="separators">任意字符分隔符集合；空集合视为无分隔符。</param>
        /// <returns>已布置位图的游标。</returns>
        [[nodiscard]] static Cursor Begin(StringView text,
                                           StringView separators) noexcept
        {
            Cursor cursor;
            cursor.Source = text;
            for (SizeType i = 0; i < separators.Length(); ++i)
            {
                cursor.Separators[static_cast<unsigned char>(separators[i])] = 1;
            }
            return cursor;
        }

        /// <summary>读取下一个字段视图。</summary>
        /// <param name="cursor">读写游标。</param>
        /// <param name="piece">成功时写入片段视图，结束后为空；片段可为空串。</param>
        /// <returns>仍有片段返回 true，读完返回 false。</returns>
        static bool Next(Cursor& cursor, StringView& piece) noexcept
        {
            if (cursor.Done)
            {
                piece = StringView();
                return false;
            }
            const SizeType length = cursor.Source.Length();
            const SizeType start = cursor.Offset;
            if (start > length)
            {
                cursor.Done = true;
                piece = StringView();
                return false;
            }
            SizeType end = start;
            while (end < length &&
                   cursor.Separators[static_cast<unsigned char>(cursor.Source[end])] == 0)
            {
                ++end;
            }
            piece = cursor.Source.SubView(start, end - start);
            if (end >= length)
            {
                cursor.Offset = length + 1;
                cursor.Done = true;
            }
            else
            {
                cursor.Offset = end + 1;
            }
            return true;
        }

        /// <summary>统计切分后的片段总数（含空片段）。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="separators">分隔符集合。</param>
        /// <returns>片段个数；空文本返回 1。</returns>
        [[nodiscard]] static SizeType Count(StringView text,
                                             StringView separators) noexcept
        {
            Cursor cursor = Begin(text, separators);
            StringView piece;
            SizeType count = 0;
            while (Next(cursor, piece)) { ++count; }
            return count;
        }

        /// <summary>收集全部片段视图。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="separators">分隔符集合。</param>
        /// <param name="removeEmpty">true 时丢弃空片段。</param>
        /// <param name="limit">最多收集片段数；0 表示不限制。</param>
        /// <returns>片段视图列表，生命周期与 text 一致。</returns>
        [[nodiscard]] static Collections::List<StringView> Collect(
            StringView text, StringView separators, bool removeEmpty = false,
            SizeType limit = 0)
        {
            Collections::List<StringView> pieces;
            Cursor cursor = Begin(text, separators);
            StringView piece;
            while (Next(cursor, piece))
            {
                if (removeEmpty && piece.IsEmpty()) { continue; }
                pieces.PushBack(piece);
                if (limit != 0 && pieces.Count() >= limit) { break; }
            }
            return pieces;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_SPLITANYFAST_H
