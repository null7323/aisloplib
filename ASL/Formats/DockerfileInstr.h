// ASL/Formats/DockerfileInstr.h
// Dockerfile 指令解析
#ifndef ASL_FORMATS_DOCKERFILEINSTR_H
#define ASL_FORMATS_DOCKERFILEINSTR_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 Dockerfile 指令。</summary>
    struct DockerInstruction
    {
        /// <summary>指令名（大写）。</summary>
        String Name;
        /// <summary>参数原文（续行已拼接）。</summary>
        String Arguments;
        /// <summary>源行号（1 基）。</summary>
        SizeType Line = 0;
    };

    /// <summary>Dockerfile 解析器。</summary>
    class DockerfileInstr final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DockerfileInstr() = delete;
        /// <summary>解析指令列表（跳过注释与空行，处理 '\' 续行）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="instructions">输出指令（先清空）。</param>
        /// <returns>指令个数。</returns>
        static SizeType Parse(StringView text, Collections::List<DockerInstruction>& instructions)
        {
            instructions.Clear();
            instructions.Reserve(text.Length());
            DockerInstruction pending;
            bool hasPending = false;
            bool continued = false;
            SizeType lineNumber = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                ++lineNumber;
                StringView trimmed = line.Trim();
                if (!continued)
                {
                    if (trimmed.Length() == 0 || trimmed.Data()[0] == '#') { continue; }
                    SizeType space = 0;
                    while (space < trimmed.Length() && trimmed.Data()[space] != ' '
                           && trimmed.Data()[space] != '\t')
                    {
                        ++space;
                    }
                    pending = DockerInstruction();
                    pending.Name = Upper(trimmed.SubString(0, space));
                    pending.Line = lineNumber;
                    pending.Arguments = trimmed.SubString(space).Trim().ToString();
                    hasPending = true;
                }
                else
                {
                    if (trimmed.Length() > 0 && trimmed.Data()[0] != '#')
                    {
                        if (!pending.Arguments.IsEmpty()) { pending.Arguments.Append(StringView(" ")); }
                        pending.Arguments.Append(trimmed);
                    }
                }
                continued = EndsWithBackslash(line);
                if (continued)
                {
                    DropLastCharacter(pending.Arguments);
                    continue;
                }
                if (hasPending)
                {
                    instructions.PushBack(std::move(pending));
                    pending = DockerInstruction();
                    hasPending = false;
                }
            }
            if (hasPending) { instructions.PushBack(std::move(pending)); }
            return instructions.Count();
        }
        /// <summary>按指令名查找第一条。</summary>
        /// <param name="instructions">指令列表。</param>
        /// <param name="name">指令名（大写）。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const DockerInstruction* Find(
            const Collections::List<DockerInstruction>& instructions, StringView name)
        {
            for (SizeType index = 0; index < instructions.Count(); ++index)
            {
                if (instructions[index].Name == String(name)) { return &instructions[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>转大写。</summary>
        /// <param name="view">文本。</param>
        /// <returns>大写字符串。</returns>
        static String Upper(StringView view)
        {
            String result;
            const SizeType viewLength = view.Length();
            for (SizeType index = 0; index < viewLength; ++index)
            {
                char ch = view.Data()[index];
                if (ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 'a' + 'A'); }
                result.PushBack(ch);
            }
            return result;
        }
        /// <summary>行尾是否为续行反斜杠。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>是续行返回 true。</returns>
        [[nodiscard]] static bool EndsWithBackslash(StringView line) noexcept
        {
            SizeType end = line.Length();
            while (end > 0 && (line.Data()[end - 1] == ' ' || line.Data()[end - 1] == '\t')) { --end; }
            return end > 0 && line.Data()[end - 1] == '\\';
        }
        /// <summary>去掉字符串尾部的续行反斜杠。</summary>
        /// <param name="text">字符串。</param>
        static void DropLastCharacter(String& text)
        {
            while (!text.IsEmpty())
            {
                const char last = text[text.Length() - 1];
                if (last == '\\') { text.Resize(text.Length() - 1); return; }
                if (last == ' ' || last == '\t') { text.Resize(text.Length() - 1); continue; }
                return;
            }
        }
    };
}
#endif  // ASL_FORMATS_DOCKERFILEINSTR_H
