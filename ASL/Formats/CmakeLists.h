// ASL/Formats/CmakeLists.h
// CMakeLists.txt 命令提取
#ifndef ASL_FORMATS_CMAKELISTS_H
#define ASL_FORMATS_CMAKELISTS_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 CMake 命令。</summary>
    struct CmakeCommand
    {
        /// <summary>命令名（小写化）。</summary>
        String Name;
        /// <summary>参数原文（已去引号、去注释）。</summary>
        String Arguments;
    };

    /// <summary>CMakeLists 解析器（只提取顶层命令）。</summary>
    class CmakeLists final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CmakeLists() = delete;
        /// <summary>解析命令列表。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="commands">输出命令（先清空）。</param>
        /// <returns>命令个数。</returns>
        static SizeType Parse(StringView text, Collections::List<CmakeCommand>& commands)
        {
            commands.Clear();
            commands.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (ch == '#')
                {
                    while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                    continue;
                }
                if (!IsNameStart(ch))
                {
                    ++index;
                    continue;
                }
                const SizeType nameBegin = index;
                while (index < text.Length() && IsNameChar(text.Data()[index])) { ++index; }
                CmakeCommand command;
                command.Name = text.SubString(nameBegin, index - nameBegin).ToString();
                for (SizeType i = 0; i < command.Name.Length(); ++i)
                {
                    if (command.Name[i] >= 'A' && command.Name[i] <= 'Z')
                    {
                        command.Name[i] = static_cast<char>(command.Name[i] - 'A' + 'a');
                    }
                }
                while (index < text.Length()
                       && (text.Data()[index] == ' ' || text.Data()[index] == '\t'
                           || text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                if (index >= text.Length() || text.Data()[index] != '(')
                {
                    // 不是命令调用（例如 if(...) 之外的裸标识符），跳过。
                    continue;
                }
                ++index;
                const SizeType argumentsBegin = index;
                int depth = 1;
                bool inQuote = false;
                while (index < text.Length() && depth > 0)
                {
                    const char current = text.Data()[index];
                    if (current == '"') { inQuote = !inQuote; }
                    else if (!inQuote && current == '(') { ++depth; }
                    else if (!inQuote && current == ')') { --depth; }
                    ++index;
                }
                const SizeType argumentsEnd = depth == 0 ? index - 1 : index;
                command.Arguments = text.SubString(argumentsBegin, argumentsEnd - argumentsBegin)
                                        .Trim()
                                        .ToString();
                commands.PushBack(std::move(command));
            }
            return commands.Count();
        }
        /// <summary>按名称查找第一条命令。</summary>
        /// <param name="commands">命令列表。</param>
        /// <param name="name">命令名（小写）。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const CmakeCommand* Find(const Collections::List<CmakeCommand>& commands,
                                                      StringView name)
        {
            for (SizeType index = 0; index < commands.Count(); ++index)
            {
                if (commands[index].Name == String(name)) { return &commands[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>命令名首字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsNameStart(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
        }
        /// <summary>命令名字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsNameChar(char ch) noexcept
        {
            return IsNameStart(ch) || (ch >= '0' && ch <= '9');
        }
    };
}
#endif  // ASL_FORMATS_CMAKELISTS_H
