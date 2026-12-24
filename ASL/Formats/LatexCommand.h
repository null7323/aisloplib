// ASL/Formats/LatexCommand.h
// LaTeX 命令与环境扫描
#ifndef ASL_FORMATS_LATEXCOMMAND_H
#define ASL_FORMATS_LATEXCOMMAND_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>LaTeX 命令出现位置。</summary>
    struct LatexCommand
    {
        /// <summary>命令名（不含反斜杠）。</summary>
        String Name;
        /// <summary>命令在原文中的偏移。</summary>
        SizeType Offset = 0;
    };

    /// <summary>LaTeX 扫描器。</summary>
    class LatexCommandScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LatexCommandScan() = delete;
        /// <summary>扫描命令（跳过 \\ 转义与注释）。</summary>
        /// <param name="text">文档文本。</param>
        /// <param name="commands">输出命令（先清空）。</param>
        /// <returns>命令个数。</returns>
        static SizeType Scan(StringView text, Collections::List<LatexCommand>& commands)
        {
            commands.Clear();
            commands.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (ch == '%')
                {
                    while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                    continue;
                }
                if (ch != '\\')
                {
                    ++index;
                    continue;
                }
                if (index + 1 >= text.Length()) { break; }
                const char next = text.Data()[index + 1];
                if (!((next >= 'a' && next <= 'z') || (next >= 'A' && next <= 'Z')))
                {
                    index += 2;
                    continue;
                }
                const SizeType begin = index + 1;
                SizeType end = begin;
                while (end < text.Length()
                       && ((text.Data()[end] >= 'a' && text.Data()[end] <= 'z')
                           || (text.Data()[end] >= 'A' && text.Data()[end] <= 'Z')
                           || text.Data()[end] == '@'))
                {
                    ++end;
                }
                LatexCommand command;
                command.Name = text.SubString(begin, end - begin).ToString();
                command.Offset = index;
                commands.PushBack(std::move(command));
                index = end;
            }
            return commands.Count();
        }
        /// <summary>统计指定命令出现次数。</summary>
        /// <param name="commands">命令列表。</param>
        /// <param name="name">命令名。</param>
        /// <returns>次数。</returns>
        [[nodiscard]] static SizeType CountOf(const Collections::List<LatexCommand>& commands,
                                              StringView name)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < commands.Count(); ++index)
            {
                if (commands[index].Name == String(name)) { ++total; }
            }
            return total;
        }
        /// <summary>提取 \begin{env} 中的环境名列表。</summary>
        /// <param name="text">文档文本。</param>
        /// <param name="environments">输出环境名（先清空）。</param>
        /// <returns>环境个数。</returns>
        static SizeType Environments(StringView text, Collections::List<String>& environments)
        {
            environments.Clear();
            environments.Reserve(text.Length());
            Collections::List<LatexCommand> commands;
            Scan(text, commands);
            for (SizeType index = 0; index < commands.Count(); ++index)
            {
                if (commands[index].Name != String("begin")) { continue; }
                SizeType cursor = commands[index].Offset + 6;
                while (cursor < text.Length() && text.Data()[cursor] != '{') { ++cursor; }
                if (cursor >= text.Length()) { continue; }
                const SizeType begin = cursor + 1;
                while (cursor < text.Length() && text.Data()[cursor] != '}') { ++cursor; }
                if (cursor >= text.Length()) { continue; }
                environments.PushBack(text.SubString(begin, cursor - begin).ToString());
            }
            return environments.Count();
        }
    };
}
#endif  // ASL_FORMATS_LATEXCOMMAND_H
