// ============================================================================
//  ASL/Formats/Gedcom.h
//  GEDCOM 5.5.1 文本解析与生成（族谱数据）。
//
//    * 每行：<层级> [@XREF@] <TAG> [值]；层级 0 为记录，其余为子节点；
//    * CONC 续接上一节点值（无换行），CONT 以换行续接；
//    * 值中的 "@@" 还原为单个 '@'，写出时再转义；
//    * 层级跳跃、行格式错误、非数字层级均返回 false 且不修改输出；
//    * 提供按 Xref 查找记录与按标签取子节点/子节点值的便捷方法。
// ============================================================================
#ifndef ASL_FORMATS_GEDCOM_H
#define ASL_FORMATS_GEDCOM_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>GEDCOM 节点（层级 0 的节点即一条记录）。</summary>
    struct GedcomRecord
    {
        /// <summary>层级（0 = 记录）。</summary>
        Int32 Level = 0;
        /// <summary>交叉引用标识（含两侧 '@'，可为空）。</summary>
        String Xref;
        /// <summary>标签（如 HEAD/INDI/NAME/BIRT）。</summary>
        String Tag;
        /// <summary>值（已还原 "@@" 转义，可能含换行）。</summary>
        String Value;
        /// <summary>子节点。</summary>
        Collections::List<GedcomRecord> Children;

        /// <summary>按标签查找第一个子节点。</summary>
        /// <param name="tag">标签（大小写敏感）。</param>
        /// <returns>子节点指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const GedcomRecord* FindChild(StringView tag) const
        {
            const SizeType ChildrenCount = Children.Count();
            for (SizeType index = 0; index < ChildrenCount; ++index)
            {
                if (StringView(Children[index].Tag) == tag) { return &Children[index]; }
            }
            return nullptr;
        }

        /// <summary>取第一个同名子节点的值。</summary>
        /// <param name="tag">标签。</param>
        /// <returns>值；不存在返回空串。</returns>
        [[nodiscard]] String ChildValue(StringView tag) const
        {
            const GedcomRecord* child = FindChild(tag);
            return child == nullptr ? String() : child->Value;
        }

        /// <summary>统计同名子节点数量。</summary>
        /// <param name="tag">标签。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 CountChildren(StringView tag) const
        {
            Int32 count = 0;
            const SizeType ChildrenCount = Children.Count();
            for (SizeType index = 0; index < ChildrenCount; ++index)
            {
                if (StringView(Children[index].Tag) == tag) { ++count; }
            }
            return count;
        }
    };

    /// <summary>GEDCOM 文档。</summary>
    struct GedcomDocument
    {
        /// <summary>层级 0 的记录（通常以 HEAD 开头、TRLR 结尾）。</summary>
        Collections::List<GedcomRecord> Records;

        /// <summary>按 Xref 查找记录（允许省略两侧 '@'）。</summary>
        /// <param name="xref">标识。</param>
        /// <returns>记录指针；未找到返回 nullptr。</returns>
        [[nodiscard]] const GedcomRecord* FindRecord(StringView xref) const
        {
            StringView wanted = xref.Trim();
            if (wanted.IsEmpty()) { return nullptr; }
            String wrapped;
            if (wanted.Data()[0] != '@')
            {
                wrapped.Append("@");
                wrapped.Append(wanted);
                wrapped.PushBack('@');
                wanted = StringView(wrapped);
            }
            const SizeType RecordsCount = Records.Count();
            for (SizeType index = 0; index < RecordsCount; ++index)
            {
                if (StringView(Records[index].Xref) == wanted) { return &Records[index]; }
            }
            return nullptr;
        }

        /// <summary>取指定标签的第一条记录。</summary>
        /// <param name="tag">标签。</param>
        /// <returns>记录指针；未找到返回 nullptr。</returns>
        [[nodiscard]] const GedcomRecord* FindRecordByTag(StringView tag) const
        {
            const SizeType RecordsCount = Records.Count();
            for (SizeType index = 0; index < RecordsCount; ++index)
            {
                if (StringView(Records[index].Tag) == tag) { return &Records[index]; }
            }
            return nullptr;
        }
    };

    /// <summary>GEDCOM 编解码器。</summary>
    class Gedcom final
    {
    public:
        /// <summary>解析 GEDCOM 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, GedcomDocument& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<GedcomRecord> records;
            // stack[d] 指向当前打开的层级为 d 的节点（d = 0 为记录）
            Collections::List<GedcomRecord*> stack;
            SizeType index = 0;
            while (index <= text.Length())
            {
                SizeType end = index;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                StringView line = text.SubString(index, end - index);
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                const StringView trimmed = line.Trim();
                if (trimmed.IsEmpty())
                {
                    if (end >= text.Length()) { break; }
                    index = end + 1;
                    continue;
                }

                Int32 level = 0;
                SizeType cursor = 0;
                while (cursor < trimmed.Length() && trimmed.Data()[cursor] >= '0' &&
                       trimmed.Data()[cursor] <= '9')
                {
                    level = level * 10 + (trimmed.Data()[cursor] - '0');
                    ++cursor;
                    if (cursor > 4)
                    {
                        SetError(error, "层级数字过长");
                        return false;
                    }
                }
                if (cursor == 0 || cursor >= trimmed.Length() ||
                    trimmed.Data()[cursor] != ' ')
                {
                    SetError(error, "行格式非法");
                    return false;
                }
                while (cursor < trimmed.Length() && trimmed.Data()[cursor] == ' ') { ++cursor; }
                if (cursor >= trimmed.Length())
                {
                    SetError(error, "缺少标签");
                    return false;
                }

                GedcomRecord node;
                node.Level = level;
                StringView rest = trimmed.SubString(cursor);
                if (!rest.IsEmpty() && rest.Data()[0] == '@')
                {
                    const SizeType close = rest.IndexOf('@', 1);
                    if (close == InvalidIndex)
                    {
                        SetError(error, "交叉引用缺少结束 '@'");
                        return false;
                    }
                    node.Xref = String(rest.SubString(0, close + 1));
                    rest = rest.SubString(close + 1).Trim();
                }
                SizeType tagEnd = 0;
                while (tagEnd < rest.Length() && rest.Data()[tagEnd] != ' ') { ++tagEnd; }
                node.Tag = String(rest.SubString(0, tagEnd));
                if (node.Tag.IsEmpty())
                {
                    SetError(error, "缺少标签");
                    return false;
                }
                if (!IsValidTag(StringView(node.Tag)))
                {
                    SetError(error, "标签含非法字符");
                    return false;
                }
                StringView value = rest.SubString(tagEnd);
                while (!value.IsEmpty() && value.Data()[0] == ' ') { value = value.SubString(1); }
                node.Value = Unescape(value);

                const bool isContinuation = StringView(node.Tag) == StringView("CONC");
                const bool isLineFeed = StringView(node.Tag) == StringView("CONT");
                if (isContinuation || isLineFeed)
                {
                    if (level == 0 || static_cast<SizeType>(level) > stack.Count())
                    {
                        SetError(error, "CONC/CONT 缺少上级节点");
                        return false;
                    }
                    GedcomRecord& parent = *stack[static_cast<SizeType>(level) - 1];
                    if (isLineFeed) { parent.Value.PushBack('\n'); }
                    parent.Value.Append(node.Value);
                }
                else if (level == 0)
                {
                    records.PushBack(std::move(node));
                    stack.Clear();
                    stack.PushBack(&records[records.Count() - 1]);
                }
                else
                {
                    if (static_cast<SizeType>(level) > stack.Count())
                    {
                        SetError(error, "层级跳跃");
                        return false;
                    }
                    GedcomRecord& parent = *stack[static_cast<SizeType>(level) - 1];
                    parent.Children.PushBack(std::move(node));
                    GedcomRecord* stored = &parent.Children[parent.Children.Count() - 1];
                    while (stack.Count() > static_cast<SizeType>(level))
                    {
                        stack.RemoveAt(static_cast<Int32>(stack.Count()) - 1);
                    }
                    stack.PushBack(stored);
                }
                if (end >= text.Length()) { break; }
                index = end + 1;
            }
            if (records.Count() == 0)
            {
                SetError(error, "没有任何记录");
                return false;
            }
            document.Records = std::move(records);
            return true;
        }

        /// <summary>生成 GEDCOM 文本（LF 换行，末尾带换行）。</summary>
        /// <param name="document">文档。</param>
        /// <returns>文本。</returns>
        static String Write(const GedcomDocument& document)
        {
            String text;
            for (SizeType index = 0; index < document.Records.Count(); ++index)
            {
                WriteNode(text, document.Records[index], 0);
            }
            return text;
        }

        /// <summary>把值中的 '@' 转义为 '@@'。</summary>
        /// <param name="text">原文。</param>
        /// <returns>转义文本。</returns>
        static String Escape(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text.Data()[index] == '@') { result.PushBack('@'); }
                result.PushBack(text.Data()[index]);
            }
            return result;
        }

        /// <summary>把 "@@" 还原为 '@'。</summary>
        /// <param name="text">转义文本。</param>
        /// <returns>原文。</returns>
        static String Unescape(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                result.PushBack(text.Data()[index]);
                if (text.Data()[index] == '@' && index + 1 < text.Length() &&
                    text.Data()[index + 1] == '@')
                {
                    ++index;
                }
            }
            return result;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>校验标签字符：字母、数字与下划线。</summary>
        /// <param name="tag">标签。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidTag(StringView tag) noexcept
        {
            if (tag.IsEmpty()) { return false; }
            const SizeType tagLength = tag.Length();
            for (SizeType index = 0; index < tagLength; ++index)
            {
                const char c = tag.Data()[index];
                const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                                (c >= '0' && c <= '9') || c == '_';
                if (!ok) { return false; }
            }
            return true;
        }

        /// <summary>递归写出节点（值中的换行写成 CONT 续行）。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="node">节点。</param>
        /// <param name="level">层级。</param>
        static void WriteNode(String& text, const GedcomRecord& node, Int32 level)
        {
            AppendLevel(text, level);
            text.PushBack(' ');
            if (!node.Xref.IsEmpty())
            {
                text.Append(node.Xref);
                text.PushBack(' ');
            }
            text.Append(node.Tag);
            SizeType start = 0;
            bool first = true;
            while (start <= node.Value.Length())
            {
                SizeType end = start;
                while (end < node.Value.Length() && node.Value.Data()[end] != '\n') { ++end; }
                if (first)
                {
                    if (!node.Value.IsEmpty() || end > start)
                    {
                        text.PushBack(' ');
                        text.Append(Escape(StringView(node.Value.Data() + start, end - start)));
                    }
                    text.PushBack('\n');
                    first = false;
                }
                else
                {
                    AppendLevel(text, level + 1);
                    text.Append(" CONT");
                    if (end > start)
                    {
                        text.PushBack(' ');
                        text.Append(Escape(StringView(node.Value.Data() + start, end - start)));
                    }
                    text.PushBack('\n');
                }
                if (end >= node.Value.Length()) { break; }
                start = end + 1;
            }
            for (SizeType index = 0; index < node.Children.Count(); ++index)
            {
                WriteNode(text, node.Children[index], level + 1);
            }
        }

        /// <summary>追加十进制层级。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="level">层级。</param>
        static void AppendLevel(String& text, Int32 level)
        {
            if (level <= 0)
            {
                text.PushBack('0');
                return;
            }
            char buffer[8];
            Int32 length = 0;
            while (level > 0 && length < 8)
            {
                buffer[length++] = static_cast<char>('0' + level % 10);
                level /= 10;
            }
            while (length > 0) { text.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_GEDCOM_H
