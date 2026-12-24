#pragma once

/// <summary>
/// ASL/Agent/BuiltinTools.h —— 开箱即用的 7 个基础工具（header-only）。
/// 提供 calculate / text_stats / json_query / current_time / regex_match /
/// unit_convert / file_read，让新用户注册后立刻可以跑通 tool-calling，
/// 而不必先自己写处理器。
/// </summary>
/// <remarks>
/// 全部工具都是纯函数式的本地计算：不发起网络请求、不读写文件、不修改进程
/// 全局状态，也不依赖 AiClient。唯一与外部世界接触的是 current_time 读取
/// 系统时钟，它只读不写，因此同样没有副作用。所有处理器都不抛异常，失败时
/// 返回以 "error: " 开头的文本，便于模型直接读懂并自我纠正。
/// 依赖：Agent 目录的 ToolRegistry / ToolSchema / ToolHelpers，
/// 以及 Core/Types.h、String.h、Collections/List.h、Serialization/Json.h。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "ToolHelpers.h"
#include "ToolRegistry.h"
#include "ToolSandbox.h"
#include "ToolSchema.h"

#include "../Text/RegularExpressions.h"

#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>

namespace ASL::Agent
{
    /// <summary>
    /// 内置工具集合：只向 ToolRegistry 注册定义与处理器，自身不持有状态，
    /// 因此可以安全地被多处、多次调用（重复注册由 ToolRegistry 拒绝）。
    /// </summary>
    class BuiltinTools final
    {
    public:
        /// <summary>注册全部 6 个纯本地工具（不含 file_read）。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>本次成功注册的数量；已存在的同名工具被跳过，不计入。</returns>
        static SizeType RegisterAll(ToolRegistry& registry)
        {
            SizeType registered = 0;
            if (RegisterCalculator(registry))
            {
                ++registered;
            }
            if (RegisterTextStats(registry))
            {
                ++registered;
            }
            if (RegisterJsonQuery(registry))
            {
                ++registered;
            }
            if (RegisterCurrentTime(registry))
            {
                ++registered;
            }
            if (RegisterRegexMatch(registry))
            {
                ++registered;
            }
            if (RegisterUnitConvert(registry))
            {
                ++registered;
            }
            return registered;
        }

        /// <summary>注册全部 7 个工具（含 file_read，需给定基准目录）。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="fileRoot">
        /// file_read 的基准目录：相对路径相对它解析，且绝对路径必须落在它
        /// 之内（经 ToolSandbox::ResolvePath 边界判定）。
        /// </param>
        /// <param name="maxReadBytes">file_read 单次读取的字节上限（0 = 一个字节也不读，fail-closed）。</param>
        /// <returns>本次成功注册的数量。</returns>
        static SizeType RegisterAll(ToolRegistry& registry, StringView fileRoot,
                                    SizeType maxReadBytes = 64 * 1024)
        {
            SizeType registered = RegisterAll(registry);
            if (RegisterFileRead(registry, fileRoot, maxReadBytes))
            {
                ++registered;
            }
            return registered;
        }

        /// <summary>注册 "calculate"：对算术表达式求值并返回十进制结果文本。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        static bool RegisterCalculator(ToolRegistry& registry)
        {
            return registry.Register(
                String("calculate"),
                String("Evaluate an arithmetic expression using + - * / % ( ) and decimal numbers. "
                       "Returns the decimal result as text."),
                ToolHelpers::Params({ToolHelpers::Text("expression",
                                                       "Arithmetic expression to evaluate, e.g. \"(1+2)*3\".")}),
                [](const Serialization::JsonValue& arguments) { return Calculate(arguments); });
        }

        /// <summary>注册 "text_stats"：统计字符数、词数与行数。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        static bool RegisterTextStats(ToolRegistry& registry)
        {
            return registry.Register(
                String("text_stats"),
                String("Count Unicode code points, whitespace-separated words and lines of a text. "
                       "Returns compact JSON: {\"chars\":N,\"words\":N,\"lines\":N}."),
                ToolHelpers::Params({ToolHelpers::Text("text", "Text to inspect.")}),
                [](const Serialization::JsonValue& arguments) { return TextStats(arguments); });
        }

        /// <summary>注册 "json_query"：按 RFC 6901 JSON Pointer 子集取值。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        static bool RegisterJsonQuery(ToolRegistry& registry)
        {
            return registry.Register(
                String("json_query"),
                String("Resolve an RFC 6901 JSON Pointer (subset: /a/0/b, ~0 for '~', ~1 for '/') "
                       "inside a JSON document. Strings are returned unquoted; other values as JSON text."),
                ToolHelpers::Params({ToolHelpers::Text("json", "JSON document text to query."),
                                     ToolHelpers::Text("pointer", "JSON Pointer, e.g. \"/a/1/b\".")}),
                [](const Serialization::JsonValue& arguments) { return JsonQuery(arguments); });
        }

        /// <summary>注册 "current_time"：返回本地时间文本。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        static bool RegisterCurrentTime(ToolRegistry& registry)
        {
            return registry.Register(
                String("current_time"),
                String("Return the current local time formatted as YYYY-MM-DD HH:MM:SS."),
                ToolHelpers::Params({}),
                [](const Serialization::JsonValue&) { return CurrentTime(); });
        }

        /// <summary>注册 "regex_match"：在文本中查找正则表达式的全部匹配。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 返回紧凑 JSON 数组，每项 {"match":"...","index":N,"groups":["..."]}；
        /// groups 只在模式含有捕获组时输出。max_matches 钳制防灾难性回溯把
        /// 输出撑爆。pattern 非法返回 "error: invalid pattern"。
        /// </remarks>
        static bool RegisterRegexMatch(ToolRegistry& registry)
        {
            return registry.Register(
                String("regex_match"),
                String("Find all matches of a regular expression in a text. Returns a JSON array "
                       "of {\"match\":\"...\",\"index\":N} objects; a \"groups\" array is "
                       "included when the pattern has capture groups."),
                ToolHelpers::Params({ToolHelpers::Text("pattern", "Regular expression."),
                                     ToolHelpers::Text("text", "Text to search."),
                                     ToolHelpers::WholeNumber("max_matches",
                                                              "Maximum number of matches to return.", false)}),
                [](const Serialization::JsonValue& arguments) { return RegexMatch(arguments); });
        }

        /// <summary>注册 "unit_convert"：长度 / 质量 / 温度 / 数据量的单位换算。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 换算因子取官方定义（英寸 2.54 cm、磅 0.45359237 kg 等均为精确值）；
        /// 温度用公式换算而非乘法因子。未知单位返回 "error: unknown unit"。
        /// </remarks>
        static bool RegisterUnitConvert(ToolRegistry& registry)
        {
            return registry.Register(
                String("unit_convert"),
                String("Convert a value between units. Supported: length (m, cm, km, in, ft, mi), "
                       "mass (kg, g, lb, oz), temperature (c, f, k), data (b, kb, kib, mb, mib, gb, gib). "
                       "Returns the converted decimal value as text."),
                ToolHelpers::Params({ToolHelpers::Text("value", "Numeric value to convert."),
                                     ToolHelpers::Text("from", "Source unit symbol (case-sensitive)."),
                                     ToolHelpers::Text("to", "Target unit symbol (case-sensitive).")}),
                [](const Serialization::JsonValue& arguments) { return UnitConvert(arguments); });
        }

        /// <summary>注册 "file_read"：读取基准目录内文本文件（带字节上限）。</summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="fileRoot">基准目录：相对路径相对它解析，绝对路径必须落在它之内。</param>
        /// <param name="maxReadBytes">单次读取字节上限（0 = 一个字节也不读，fail-closed）。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false。</returns>
        /// <remarks>
        /// 与 SystemTools::RegisterReadFile 同一套沙箱边界判定（ResolvePath），
        /// 但作为内置工具按需注册——基准目录由宿主在注册时固定，运行期不可变。
        /// 超过上限在末尾追加 "\n[truncated]"；二进制读取后按文本原样返回。
        /// </remarks>
        static bool RegisterFileRead(ToolRegistry& registry, StringView fileRoot,
                                     SizeType maxReadBytes = 64 * 1024)
        {
            ToolSandbox policy;
            policy.AllowFileRead = true;
            policy.AllowedRoots.Add(String(fileRoot.Data(), fileRoot.Length()));
            policy.MaxReadBytes = maxReadBytes;
            const String rootText(fileRoot.Data(), fileRoot.Length());
            return registry.Register(
                String("file_read"),
                String("Read a text file under the configured root directory, truncated to the "
                       "byte limit with a trailing [truncated] marker."),
                ToolHelpers::Params({ToolHelpers::Text("path",
                                                       "File path; relative paths resolve against the configured root.")}),
                [policy, rootText](const Serialization::JsonValue& arguments)
                {
                    if (!policy.AllowFileRead)
                    {
                        return String("error: path not allowed");
                    }
                    const Serialization::JsonValue pathArgument = arguments.Get("path");
                    if (!pathArgument.IsString() || pathArgument.AsString().IsEmpty())
                    {
                        return String("error: missing 'path'");
                    }
                    // 相对路径以 fileRoot 为基准解析——用进程 cwd 会把
                    // 根目录之外的文件也算进边界内（或反之拒绝根内文件）
                    String resolved;
                    if (!policy.ResolvePath(pathArgument.AsString(), rootText, resolved) ||
                        resolved.IsEmpty())
                    {
                        return String("error: path not allowed");
                    }
                    std::error_code status;
                    #if defined(_WIN32)
                    const std::filesystem::path target =
                        std::filesystem::path(reinterpret_cast<const char8_t*>(resolved.Data()))
                            .generic_u8string();
#else
                    const std::filesystem::path target = std::filesystem::path(resolved.Data());
#endif
                    if (!std::filesystem::is_regular_file(target, status) || status)
                    {
                        return String("error: cannot open");
                    }
                    std::ifstream stream(target, std::ios::binary);
                    if (!stream.is_open())
                    {
                        return String("error: cannot open");
                    }
                    std::string content(static_cast<size_t>(policy.MaxReadBytes), '\0');
                    stream.read(content.data(), static_cast<std::streamsize>(policy.MaxReadBytes));
                    const auto actuallyRead = stream.gcount();
                    if (actuallyRead < 0)
                    {
                        return String("error: cannot open");
                    }
                    bool truncated = false;
                    if (stream.peek() != std::char_traits<char>::eof())
                    {
                        truncated = true;
                    }
                    content.resize(static_cast<size_t>(actuallyRead));
                    if (truncated)
                    {
                        content.append("\n[truncated]");
                    }
                    return String(content.data(), static_cast<SizeType>(content.size()));
                });
        }

    private:
        /// <summary>calculate 的结果文本的小数位数上限：15 位有效数字足以隐藏二进制浮点噪声。</summary>
        static constexpr int ResultPrecision = 15;

        /// <summary>括号与一元符号的最大嵌套层数，防止恶意输入把递归栈打爆。</summary>
        static constexpr int MaxNesting = 128;

        // --------------------------------------------------------------------
        //  calculate：手写递归下降求值器
        // --------------------------------------------------------------------

        /// <summary>
        /// 表达式求值器：表达式 → 项 → 因子 三层递归下降，直接扫描字符。
        /// </summary>
        /// <remarks>
        /// 刻意不使用正则：正则无法表达括号配对与运算符优先级，只能靠反复替换
        /// 拼接字符串，既慢又难以给出精确错误；递归下降一遍扫描 O(n) 完成，
        /// 且天然支持任意深度嵌套（受 MaxNesting 限制）。全程不分配内存、
        /// 不抛异常，出错时只记录第一条错误信息。
        /// </remarks>
        class Calculator final
        {
        public:
            /// <summary>绑定待求值表达式；表达式生命周期需覆盖 Run 调用。</summary>
            /// <param name="expression">表达式文本。</param>
            explicit Calculator(const String& expression) noexcept
                : text_(expression)
            {}

            /// <summary>执行求值。</summary>
            /// <param name="output">成功时写回数值结果。</param>
            /// <returns>成功返回 true；语法错误、除零或溢出返回 false。</returns>
            [[nodiscard]] bool Run(double& output)
            {
                SkipSpaces();
                if (AtEnd())
                {
                    return Fail("empty expression");
                }
                if (!ParseExpression(output))
                {
                    return false;
                }
                SkipSpaces();
                if (!AtEnd())
                {
                    return Fail("unexpected character");
                }
                if (!std::isfinite(output))
                {
                    return Fail("value out of range");
                }
                return true;
            }

            /// <summary>失败原因（静态字符串，无需释放）。</summary>
            /// <returns>错误描述；仅在 Run 返回 false 后有效。</returns>
            [[nodiscard]] const char* Error() const noexcept
            {
                return error_;
            }

        private:
            /// <summary>被求值的表达式。</summary>
            const String& text_;
            /// <summary>当前扫描位置。</summary>
            SizeType position_ = 0;
            /// <summary>第一条错误描述。</summary>
            const char* error_ = nullptr;
            /// <summary>当前嵌套层数。</summary>
            int nesting_ = 0;

            /// <summary>记录第一条错误并返回 false。</summary>
            /// <param name="message">错误描述。</param>
            /// <returns>恒为 false，便于 `return Fail(...)`。</returns>
            bool Fail(const char* message) noexcept
            {
                if (error_ == nullptr)
                {
                    error_ = message;
                }
                return false;
            }

            /// <summary>是否已扫描到末尾。</summary>
            /// <returns>到达末尾返回 true。</returns>
            [[nodiscard]] bool AtEnd() const noexcept
            {
                return position_ >= text_.Length();
            }

            /// <summary>当前字符；越界返回 '\0' 作为哨兵。</summary>
            /// <returns>当前字符。</returns>
            [[nodiscard]] char Peek() const noexcept
            {
                return AtEnd() ? '\0' : text_[position_];
            }

            /// <summary>跳过空白（空格、制表符、回车、换行）。</summary>
            void SkipSpaces() noexcept
            {
                while (!AtEnd())
                {
                    const char character = text_[position_];
                    if (character != ' ' && character != '\t' && character != '\r' && character != '\n')
                    {
                        return;
                    }
                    ++position_;
                }
            }

            /// <summary>加减层：左结合处理 '+' / '-'。</summary>
            /// <param name="output">结果写回位置。</param>
            /// <returns>成功返回 true。</returns>
            [[nodiscard]] bool ParseExpression(double& output)
            {
                if (!ParseTerm(output))
                {
                    return false;
                }
                while (true)
                {
                    SkipSpaces();
                    const char operation = Peek();
                    if (operation != '+' && operation != '-')
                    {
                        return true;
                    }
                    ++position_;
                    double right = 0.0;
                    if (!ParseTerm(right))
                    {
                        return false;
                    }
                    output = (operation == '+') ? output + right : output - right;
                }
            }

            /// <summary>乘除层：左结合处理 '*' / '/' / '%'，除数为 0 时报错。</summary>
            /// <param name="output">结果写回位置。</param>
            /// <returns>成功返回 true。</returns>
            [[nodiscard]] bool ParseTerm(double& output)
            {
                if (!ParseFactor(output))
                {
                    return false;
                }
                while (true)
                {
                    SkipSpaces();
                    const char operation = Peek();
                    if (operation != '*' && operation != '/' && operation != '%')
                    {
                        return true;
                    }
                    ++position_;
                    double right = 0.0;
                    if (!ParseFactor(right))
                    {
                        return false;
                    }
                    if ((operation == '/' || operation == '%') && right == 0.0)
                    {
                        return Fail("division by zero");
                    }
                    if (operation == '*')
                    {
                        output = output * right;
                    }
                    else if (operation == '/')
                    {
                        output = output / right;
                    }
                    else
                    {
                        output = std::fmod(output, right);
                    }
                }
            }

            /// <summary>因子层：一元正负号、括号、十进制数。</summary>
            /// <param name="output">结果写回位置。</param>
            /// <returns>成功返回 true。</returns>
            [[nodiscard]] bool ParseFactor(double& output)
            {
                SkipSpaces();
                if (AtEnd())
                {
                    return Fail("unexpected end of expression");
                }

                if (++nesting_ > MaxNesting)
                {
                    --nesting_;
                    return Fail("expression too deeply nested");
                }

                bool success = false;
                const char head = Peek();
                if (head == '+')
                {
                    ++position_;
                    success = ParseFactor(output);
                }
                else if (head == '-')
                {
                    ++position_;
                    success = ParseFactor(output);
                    if (success)
                    {
                        output = -output;
                    }
                }
                else if (head == '(')
                {
                    ++position_;
                    success = ParseExpression(output);
                    if (success)
                    {
                        SkipSpaces();
                        if (Peek() != ')')
                        {
                            success = Fail("expected ')'");
                        }
                        else
                        {
                            ++position_;
                        }
                    }
                }
                else
                {
                    success = ParseNumber(output);
                }

                --nesting_;
                return success;
            }

            /// <summary>
            /// 解析十进制字面量（整数部分 + 可选小数部分）。
            /// 逐字符累加而不用 strtod：strtod 依赖 C 区域设置（小数点可能是逗号），
            /// 且需要先复制出以 '\0' 结尾的缓冲；这里原地扫描零分配。
            /// </summary>
            /// <param name="output">结果写回位置。</param>
            /// <returns>成功返回 true；没有数字字符时返回 false。</returns>
            [[nodiscard]] bool ParseNumber(double& output)
            {
                double value = 0.0;
                bool hasDigits = false;

                while (!AtEnd() && Peek() >= '0' && Peek() <= '9')
                {
                    value = value * 10.0 + static_cast<double>(Peek() - '0');
                    ++position_;
                    hasDigits = true;
                }

                if (!AtEnd() && Peek() == '.')
                {
                    ++position_;
                    double scale = 0.1;
                    while (!AtEnd() && Peek() >= '0' && Peek() <= '9')
                    {
                        value += static_cast<double>(Peek() - '0') * scale;
                        scale *= 0.1;
                        ++position_;
                        hasDigits = true;
                    }
                }

                if (!hasDigits)
                {
                    return Fail("expected number");
                }
                output = value;
                return true;
            }
        };

        /// <summary>
        /// 把数值格式化成工具结果文本：整数值不带小数点（"7"），其余保留有效数字。
        /// </summary>
        /// <param name="value">待格式化数值。</param>
        /// <returns>十进制文本。</returns>
        static String FormatNumber(double value)
        {
            char buffer[40];

            // 统一 -0 的符号，避免输出 "-0"
            if (value == 0.0)
            {
                value = 0.0;
            }

            if (std::fabs(value) < 1.0e15 && value == std::floor(value))
            {
                const int written = std::snprintf(buffer, sizeof(buffer), "%lld",
                                                  static_cast<long long>(value));
                return String(buffer, written > 0 ? static_cast<SizeType>(written) : 0);
            }

            const int written = std::snprintf(buffer, sizeof(buffer), "%.*g", ResultPrecision, value);
            return String(buffer, written > 0 ? static_cast<SizeType>(written) : 0);
        }

        /// <summary>calculate 的处理器：读取 "expression" 并求值。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <returns>结果文本；任何失败都返回以 "error: " 开头的文本，不抛异常。</returns>
        static String Calculate(const Serialization::JsonValue& arguments)
        {
            const Serialization::JsonValue expressionArgument = arguments.Get("expression");
            if (!expressionArgument.IsString())
            {
                return String("error: missing 'expression'");
            }

            const String expression = expressionArgument.AsString();
            Calculator calculator(expression);
            double value = 0.0;
            if (!calculator.Run(value))
            {
                return String("error: ") + calculator.Error();
            }
            return FormatNumber(value);
        }

        // --------------------------------------------------------------------
        //  text_stats：Unicode 码点 / 词 / 行
        // --------------------------------------------------------------------

        /// <summary>text_stats 的处理器：统计码点数、词数、行数。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <returns>紧凑 JSON 文本 {"chars":N,"words":N,"lines":N}。</returns>
        /// <remarks>
        /// chars 按 Unicode 码点计数而非字节：UTF-8 里一个码点由 1~4 个字节组成，
        /// 只有续字节的高两位为 10，因此统计"非续字节"即得到码点数——不需要
        /// 解码出具体码点，也就不会因非法字节序列失败。词按 ASCII 空白切分，
        /// 而所有多字节序列的字节都 >= 0x80，不会被误判成空白。
        /// </remarks>
        static String TextStats(const Serialization::JsonValue& arguments)
        {
            const Serialization::JsonValue textArgument = arguments.Get("text");
            if (!textArgument.IsString())
            {
                return String("error: missing 'text'");
            }

            const String text = textArgument.AsString();
            SizeType chars = 0;
            SizeType words = 0;
            SizeType lines = 0;
            bool insideWord = false;

            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const unsigned char byte = static_cast<unsigned char>(text[index]);

                if ((byte & 0xC0) != 0x80)
                {
                    ++chars;
                }

                const bool isSpace = byte == ' ' || byte == '\t' || byte == '\r' ||
                                     byte == '\n' || byte == '\v' || byte == '\f';
                if (isSpace)
                {
                    insideWord = false;
                }
                else if (!insideWord)
                {
                    insideWord = true;
                    ++words;
                }

                if (byte == '\n')
                {
                    ++lines;
                }
            }

            // 空串没有行；非空串即使不含 '\n' 也有一行（末尾换行不算额外空行）
            if (text.Length() != 0)
            {
                ++lines;
            }

            Serialization::JsonValue stats = Serialization::JsonValue::MakeObject();
            stats.Set("chars", Serialization::JsonValue(static_cast<UInt64>(chars)));
            stats.Set("words", Serialization::JsonValue(static_cast<UInt64>(words)));
            stats.Set("lines", Serialization::JsonValue(static_cast<UInt64>(lines)));
            return stats.ToText(false, 0);
        }

        // --------------------------------------------------------------------
        //  json_query：RFC 6901 JSON Pointer 子集
        // --------------------------------------------------------------------

        /// <summary>json_query 的处理器：解析 JSON 文档并按指针取值。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <returns>命中值文本；未命中返回 "error: not found"；解析失败返回 "error: invalid json"。</returns>
        static String JsonQuery(const Serialization::JsonValue& arguments)
        {
            const Serialization::JsonValue jsonArgument = arguments.Get("json");
            const Serialization::JsonValue pointerArgument = arguments.Get("pointer");
            if (!jsonArgument.IsString())
            {
                return String("error: missing 'json'");
            }
            if (!pointerArgument.IsString())
            {
                return String("error: missing 'pointer'");
            }

            Serialization::JsonValue document;
            if (!Serialization::JsonValue::TryParse(jsonArgument.AsString(), document))
            {
                return String("error: invalid json");
            }

            const Serialization::JsonValue* matched = nullptr;
            if (!ResolvePointer(document, pointerArgument.AsString(), matched))
            {
                return String("error: not found");
            }

            // 字符串直接返回内容（不加引号），其余类型给出紧凑 JSON 文本
            if (matched->IsString())
            {
                return matched->AsString();
            }
            return matched->ToText(false, 0);
        }

        /// <summary>
        /// 按指针在文档中定位节点。空指针指向根；仅支持 '/' 开头的绝对指针。
        /// </summary>
        /// <param name="document">已解析的根节点。</param>
        /// <param name="pointer">指针文本。</param>
        /// <param name="matched">命中节点的地址（指向 document 内部）。</param>
        /// <returns>命中返回 true。</returns>
        static bool ResolvePointer(const Serialization::JsonValue& document, const String& pointer,
                                   const Serialization::JsonValue*& matched)
        {
            matched = &document;
            if (pointer.IsEmpty())
            {
                return true;
            }
            if (pointer[0] != '/')
            {
                return false;
            }

            SizeType start = 1;
            while (true)
            {
                SizeType end = pointer.IndexOf('/', start);
                if (end == InvalidIndex)
                {
                    end = pointer.Length();
                }

                String token;
                if (!UnescapeToken(pointer, start, end, token))
                {
                    return false;
                }

                if (matched->IsArray())
                {
                    SizeType index = 0;
                    if (!ParseArrayIndex(token, index) || index >= matched->Count())
                    {
                        return false;
                    }
                    // 用指针推进而不是拷贝赋值：右值是 *matched 内部的子节点，
                    // 先析构再拷贝会读到已释放的存储
                    matched = &(*matched)[index];
                }
                else if (matched->IsObject())
                {
                    const Serialization::JsonValue* found = matched->Find(token.CStr());
                    if (found == nullptr)
                    {
                        return false;
                    }
                    matched = found;
                }
                else
                {
                    // 标量（字符串/数字/布尔/null）没有子节点
                    return false;
                }

                if (end == pointer.Length())
                {
                    return true;
                }
                start = end + 1;
            }
        }

        /// <summary>反转义一个引用 token：~1 → '/', ~0 → '~'。</summary>
        /// <param name="pointer">指针原文。</param>
        /// <param name="start">token 起始下标（'/' 之后）。</param>
        /// <param name="end">token 结束下标（下一个 '/' 或末尾，不含）。</param>
        /// <param name="output">反转义结果。</param>
        /// <returns>转义序列非法时返回 false。</returns>
        /// <remarks>
        /// 顺序必须先处理 ~1 再处理 ~0，否则 "~01" 会被错误地先解成 "~1" 再解成 "/"；
        /// 本实现逐个消费 '~'+数字 的两字符组合，因此天然满足该顺序要求。
        /// </remarks>
        static bool UnescapeToken(const String& pointer, SizeType start, SizeType end, String& output)
        {
            StringBuilder builder;
            for (SizeType index = start; index < end; ++index)
            {
                const char character = pointer[index];
                if (character != '~')
                {
                    builder.Append(character);
                    continue;
                }
                if (index + 1 >= end)
                {
                    return false;
                }
                const char escape = pointer[++index];
                if (escape == '0')
                {
                    builder.Append('~');
                }
                else if (escape == '1')
                {
                    builder.Append('/');
                }
                else
                {
                    return false;
                }
            }
            output = builder.ToString();
            return true;
        }

        /// <summary>把数组下标 token 解析为非负整数；RFC 6901 不允许 "01" 这类前导零。</summary>
        /// <param name="token">已反转义的 token。</param>
        /// <param name="index">解析结果。</param>
        /// <returns>合法下标返回 true。</returns>
        static bool ParseArrayIndex(const String& token, SizeType& index)
        {
            if (token.IsEmpty())
            {
                return false;
            }
            if (token.Length() > 1 && token[0] == '0')
            {
                return false;
            }

            UInt64 value = 0;
            const SizeType tokenLength = token.Length();
            for (SizeType position = 0; position < tokenLength; ++position)
            {
                const char digit = token[position];
                if (digit < '0' || digit > '9')
                {
                    return false;
                }
                value = value * 10 + static_cast<UInt64>(digit - '0');
                if (value > 0xFFFFFFFFull)
                {
                    return false;
                }
            }

            index = static_cast<SizeType>(value);
            return true;
        }

        // --------------------------------------------------------------------
        //  regex_match：基于 Text::RegularExpressions 的全量匹配
        // --------------------------------------------------------------------

        /// <summary>regex_match 的处理器：返回全部匹配的紧凑 JSON 数组。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <returns>JSON 数组文本；模式非法返回 "error: invalid pattern"。</returns>
        /// <remarks>
        /// Text::RegularExpressions 的构造即编译并校验模式，失败经异常抛出，
        /// 此处转为错误文本（工具协议约定不抛异常）。max_matches 缺省 100、
        /// 钳制到 [1, 10000]，防止灾难性回溯把输出撑爆。
        /// </remarks>
        static String RegexMatch(const Serialization::JsonValue& arguments)
        {
            const Serialization::JsonValue patternArgument = arguments.Get("pattern");
            const Serialization::JsonValue textArgument = arguments.Get("text");
            if (!patternArgument.IsString())
            {
                return String("error: missing 'pattern'");
            }
            if (!textArgument.IsString())
            {
                return String("error: missing 'text'");
            }

            const Int64 maxMatchesArgument = arguments.Get("max_matches").AsInteger(100);
            SizeType maxMatches = maxMatchesArgument <= 0
                                      ? 100
                                      : static_cast<SizeType>(
                                            maxMatchesArgument > 10000 ? 10000 : maxMatchesArgument);

            Collections::List<Text::Match> all;
            try
            {
                const Text::Regex regex(patternArgument.AsString());
                all = regex.Matches(textArgument.AsString());
            }
            catch (const Runtime::Exception&)
            {
                return String("error: invalid pattern");
            }

            Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
            SizeType emitted = 0;
            for (SizeType i = 0; i < all.Count() && emitted < maxMatches; ++i)
            {
                const auto& match = all[i];
                if (!match.Success())
                {
                    continue;
                }
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("match", Serialization::JsonValue(match.Value()));
                entry.Set("index", Serialization::JsonValue(static_cast<UInt64>(match.Index())));
                if (match.GroupCount() > 1)
                {
                    Serialization::JsonValue groupArray = Serialization::JsonValue::MakeArray();
                    for (SizeType g = 1; g < match.GroupCount(); ++g)
                    {
                        const auto& group = match.Groups(g);
                        groupArray.Add(group.Success()
                                           ? Serialization::JsonValue(group.Value())
                                           : Serialization::JsonValue());
                    }
                    entry.Set("groups", groupArray);
                }
                array.Add(std::move(entry));
                ++emitted;
            }
            return array.ToText(false, 0);
        }

        // --------------------------------------------------------------------
        //  unit_convert：官方定义因子的单位换算
        // --------------------------------------------------------------------

        /// <summary>unit_convert 支持的单位类别。</summary>
        enum class UnitKind
        {
            /// <summary>长度（米基准）。</summary>
            Length,
            /// <summary>质量（千克基准）。</summary>
            Mass,
            /// <summary>数据量（字节基准）。</summary>
            Data,
            /// <summary>温度（公式换算，非乘法因子）。</summary>
            Temperature,
            /// <summary>未知单位。</summary>
            Unknown,
        };

        /// <summary>单位换算因子：值为"1 单位 = 多少基准单位"。</summary>
        /// <remarks>
        /// 因子全部取官方定义：英寸 = 2.54 cm 与磅 = 0.45359237 kg 来自
        /// 1959 年国际码与磅协议（精确值）；KiB/MiB/GiB 按 IEC 80000-13
        /// 的 2 次幂，KB/MB/GB 按 SI 的 10 次幂——两族并存便于模型按
        /// 用户上下文选择。温度不是比例量，走独立的公式换算。
        /// </remarks>
        struct UnitFactor final
        {
            /// <summary>单位符号（小写；与输入大小写无关的比较在查找处做）。</summary>
            const char* Symbol;
            /// <summary>单位类别。</summary>
            UnitKind Kind;
            /// <summary>1 单位 = 多少基准单位（长度：米；质量：千克；数据：字节）。</summary>
            double Factor;
        };

        /// <summary>单位表（按字母序，供查找）。</summary>
        /// <returns>静态表指针与长度。</returns>
        static const UnitFactor* UnitTable(SizeType& count)
        {
            static const UnitFactor table[] = {
                {"b", UnitKind::Data, 1.0},
                {"c", UnitKind::Temperature, 0.0},
                {"cm", UnitKind::Length, 0.01},
                {"f", UnitKind::Temperature, 0.0},
                {"ft", UnitKind::Length, 0.3048},
                {"g", UnitKind::Mass, 0.001},
                {"gb", UnitKind::Data, 1.0e9},
                {"gib", UnitKind::Data, 1073741824.0},
                {"in", UnitKind::Length, 0.0254},
                {"k", UnitKind::Temperature, 0.0},
                {"kb", UnitKind::Data, 1000.0},
                {"kg", UnitKind::Mass, 1.0},
                {"kib", UnitKind::Data, 1024.0},
                {"km", UnitKind::Length, 1000.0},
                {"m", UnitKind::Length, 1.0},
                {"mb", UnitKind::Data, 1.0e6},
                {"mib", UnitKind::Data, 1048576.0},
                {"mi", UnitKind::Length, 1609.344},
                {"oz", UnitKind::Mass, 0.028349523125},
                {"lb", UnitKind::Mass, 0.45359237},
            };
            count = sizeof(table) / sizeof(table[0]);
            return table;
        }

        /// <summary>把单位符号小写化后查表。</summary>
        /// <param name="symbol">单位符号（原大小写）。</param>
        /// <param name="factor">输出因子与类别。</param>
        /// <returns>已知单位返回 true。</returns>
        static bool LookupUnit(const String& symbol, UnitFactor& factor)
        {
            std::string lowered;
            lowered.reserve(symbol.Length());
            const SizeType symbolLength = symbol.Length();
            for (SizeType i = 0; i < symbolLength; ++i)
            {
                const char character = symbol[i];
                lowered.push_back((character >= 'A' && character <= 'Z')
                                      ? static_cast<char>(character - 'A' + 'a')
                                      : character);
            }
            SizeType count = 0;
            const UnitFactor* table = UnitTable(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (lowered == table[i].Symbol)
                {
                    factor = table[i];
                    return true;
                }
            }
            return false;
        }

        /// <summary>温度换算：c/f/k 三角互转。</summary>
        /// <param name="value">输入温度。</param>
        /// <param name="from">源单位（已小写）。</param>
        /// <param name="to">目标单位（已小写）。</param>
        /// <returns>换算结果。</returns>
        [[nodiscard]] static double ConvertTemperature(double value, char from, char to)
        {
            // 先归一到摄氏度
            double celsius = value;
            if (from == 'f')
            {
                celsius = (value - 32.0) * 5.0 / 9.0;
            }
            else if (from == 'k')
            {
                celsius = value - 273.15;
            }
            double output = celsius;
            if (to == 'f')
            {
                output = celsius * 9.0 / 5.0 + 32.0;
            }
            else if (to == 'k')
            {
                output = celsius + 273.15;
            }
            return output;
        }

        /// <summary>unit_convert 的处理器：读 value/from/to 并换算。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <returns>换算结果文本；未知单位/非法数值返回 "error: ..."。</returns>
        static String UnitConvert(const Serialization::JsonValue& arguments)
        {
            const Serialization::JsonValue valueArgument = arguments.Get("value");
            const Serialization::JsonValue fromArgument = arguments.Get("from");
            const Serialization::JsonValue toArgument = arguments.Get("to");
            if (!valueArgument.IsString() && !valueArgument.IsNumber())
            {
                return String("error: missing 'value'");
            }
            if (!fromArgument.IsString())
            {
                return String("error: missing 'from'");
            }
            if (!toArgument.IsString())
            {
                return String("error: missing 'to'");
            }

            double value = 0.0;
            bool parsed = false;
            if (valueArgument.IsNumber())
            {
                value = valueArgument.AsNumber();
                parsed = true;
            }
            else
            {
                Calculator calculator(valueArgument.AsString());
                parsed = calculator.Run(value);
            }
            if (!parsed)
            {
                return String("error: invalid value");
            }

            const String fromText = fromArgument.AsString();
            const String toText = toArgument.AsString();

            UnitFactor from;
            UnitFactor to;
            if (!LookupUnit(fromText, from) || from.Kind == UnitKind::Unknown)
            {
                return String("error: unknown unit '") + fromText + String("'");
            }
            if (!LookupUnit(toText, to) || to.Kind == UnitKind::Unknown)
            {
                return String("error: unknown unit '") + toText + String("'");
            }
            if (from.Kind != to.Kind)
            {
                return String("error: incompatible unit kinds");
            }

            double output = 0.0;
            if (from.Kind == UnitKind::Temperature)
            {
                // 温度符号取小写后首字符（c/f/k）
                const char fromChar = from.Symbol[0];
                const char toChar = to.Symbol[0];
                output = ConvertTemperature(value, fromChar, toChar);
            }
            else
            {
                output = value * from.Factor / to.Factor;
            }
            return FormatNumber(output);
        }

        // --------------------------------------------------------------------
        //  current_time：本地时间文本
        // --------------------------------------------------------------------

        /// <summary>current_time 的处理器：读取系统时钟并格式化。</summary>
        /// <returns>YYYY-MM-DD HH:MM:SS 文本；取时间失败返回 "error: time unavailable"。</returns>
        /// <remarks>
        /// 只读取系统时钟，不写文件、不发网络请求，因此对运行环境无副作用；
        /// 但它依赖真实时间，故结果不确定，测试只能断言格式而不能断言具体值。
        /// localtime_s / localtime_r 是线程安全版本，避免共享静态 tm 的竞争。
        /// </remarks>
        static String CurrentTime()
        {
            const std::time_t now = std::time(nullptr);
            std::tm local{};

#if defined(_MSC_VER)
            if (localtime_s(&local, &now) != 0)
            {
                return String("error: time unavailable");
            }
#else
            if (localtime_r(&now, &local) == nullptr)
            {
                return String("error: time unavailable");
            }
#endif

            char buffer[20];  // 19 个字符 + '\0'
            const int written = std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
                                              local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                                              local.tm_hour, local.tm_min, local.tm_sec);
            if (written <= 0)
            {
                return String("error: time unavailable");
            }
            return String(buffer, static_cast<SizeType>(written));
        }
    };
}  // namespace ASL::Agent
