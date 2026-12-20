// ============================================================================
//  ASL/Configuration/EnvExpandFast.h
//  环境变量风格展开：$VAR、${VAR} 与 $$ 转义，回调解析单遍写出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置文件、容器启动参数与模板常包含 $NAME 或 ${NAME} 占位符。先正则
//  查找再分段拼接会产生多份临时串；本文件单遍扫描文本，识别合法变量名
//  后一次回调取得替换视图并直接追加到输出，未闭合或非法形式原样保留，
//  $$ 输出单个 $，并附带表驱动重载便于测试与静态配置。
// ============================================================================
#ifndef ASL_CONFIGURATION_ENVEXPANDFAST_H
#define ASL_CONFIGURATION_ENVEXPANDFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Configuration
{
    /// <summary>环境变量占位符展开工具。</summary>
    class EnvExpandFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EnvExpandFast() = delete;

        /// <summary>判断名称是否由字母/下划线开头且仅含字母数字下划线。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>合法返回 true；空串或含非法字符返回 false。</returns>
        [[nodiscard]] static bool IsValidName(StringView name) noexcept
        {
            if (name.IsEmpty() || !IsNameStart(name[0])) { return false; }
            for (SizeType i = 1; i < name.Length(); ++i)
            {
                if (!IsNamePart(name[i])) { return false; }
            }
            return true;
        }

        /// <summary>使用回调解析变量并展开文本。</summary>
        /// <typeparam name="TResolver">可调用类型，接收变量名 StringView 并返回 StringView 替换值。</typeparam>
        /// <param name="text">含占位符的文本。</param>
        /// <param name="resolve">变量解析回调；未知变量返回空视图表示展开为空。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        template <typename TResolver>
        [[nodiscard]] static SizeType Expand(StringView text, TResolver resolve,
                                              String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char ch = text[i];
                if (ch != '$')
                {
                    output.PushBack(ch);
                    ++i;
                    continue;
                }
                if (i + 1 >= length)
                {
                    output.PushBack('$');
                    ++i;
                    continue;
                }
                const char next = text[i + 1];
                if (next == '$')
                {
                    output.PushBack('$');
                    i += 2;
                    continue;
                }
                if (next == '{')
                {
                    SizeType close = i + 2;
                    while (close < length && text[close] != '}') { ++close; }
                    if (close < length)
                    {
                        const StringView name = text.SubView(i + 2, close - (i + 2));
                        if (IsValidName(name))
                        {
                            AppendView(output, resolve(name));
                            i = close + 1;
                            continue;
                        }
                    }
                    output.PushBack('$');
                    ++i;
                    continue;
                }
                if (IsNameStart(next))
                {
                    SizeType end = i + 2;
                    while (end < length && IsNamePart(text[end])) { ++end; }
                    const StringView name = text.SubView(i + 1, end - (i + 1));
                    AppendView(output, resolve(name));
                    i = end;
                    continue;
                }
                output.PushBack('$');
                ++i;
            }
            return output.Length();
        }

        /// <summary>使用名称/值表展开文本（同名取第一次出现）。</summary>
        /// <param name="text">含占位符的文本。</param>
        /// <param name="names">变量名数组。</param>
        /// <param name="values">变量值数组，与 names 等长。</param>
        /// <param name="count">表项个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType ExpandTable(StringView text,
                                                    const StringView* names,
                                                    const StringView* values,
                                                    SizeType count,
                                                    String& output)
        {
            auto lookup = [names, values, count](StringView name) -> StringView
            {
                if (names == nullptr || values == nullptr) { return StringView(); }
                for (SizeType i = 0; i < count; ++i)
                {
                    if (names[i] == name) { return values[i]; }
                }
                return StringView();
            };
            return Expand(text, lookup, output);
        }

    private:
        [[nodiscard]] static bool IsNameStart(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
        }

        [[nodiscard]] static bool IsNamePart(char ch) noexcept
        {
            return IsNameStart(ch) || (ch >= '0' && ch <= '9');
        }

        static void AppendView(String& output, StringView value)
        {
            if (value.IsEmpty()) { return; }
            output.Reserve(output.Length() + value.Length());
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                output.PushBack(value[i]);
            }
        }
    };
}  // namespace ASL::Configuration

#endif  // ASL_CONFIGURATION_ENVEXPANDFAST_H
