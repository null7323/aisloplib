#pragma once

// ============================================================================
//  Extension/ArgumentParser.h
//  轻量命令行解析器（POSIX/GNU 风格短选项与长选项）
//
//  支持
//  --------------------------------------------------------------------------
//      --name value / --name=value   长选项
//      -n value / -nvalue           短选项
//      -abc                         组合布尔短选项
//      --                           之后全部当作位置参数
//      负数 -5                       可作为选项的值，不会被误认成选项
//      重复的选项值                  GetMany 全部取出
//      必需选项 / 必需位置参数        解析时校验
//      自动帮助文本                  HelpText()
//
//  约定
//  --------------------------------------------------------------------------
//  * 解析失败返回 false 并把原因写进 error，不抛异常；
//  * Parse(argv) 会跳过 argv[0]（程序名），Parse(List) 则不含程序名；
//  * 布尔选项出现一次记一个 "1" 值，可用 Has() 判断、Get() 取到 "1"；
//  * 只做 ASCII 层面的切分，值本身保持 UTF-8 原样。
//
//  用法
//  --------------------------------------------------------------------------
//      ASL::Cli::ArgumentParser parser;
//      parser.AddOption("output", 'o', "输出文件");
//      parser.AddFlag("verbose", 'v', "详细日志");
//      parser.AddPositional("input", "输入文件", true);
//      ASL::String error;
//      if (!parser.Parse(argc, argv, error)) { /* print error + HelpText() */ }
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cerrno>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Cli
{
    /// <summary>命令行解析器。</summary>
    class ArgumentParser final
    {
    private:
        /// <summary>内部选项定义。</summary>
        struct Specification
        {
            /// <summary>保存 <c>longName</c> 的状态；类型与取值范围见声明。</summary>
            std::string longName;
            /// <summary>保存 <c>shortName</c> 的状态；类型与取值范围见声明。</summary>
            char shortName = '\0';
            /// <summary>保存 <c>takesValue</c> 的状态；类型与取值范围见声明。</summary>
            bool takesValue = false;
            /// <summary>保存 <c>required</c> 的状态；类型与取值范围见声明。</summary>
            bool required = false;
            /// <summary>保存 <c>description</c> 的状态；类型与取值范围见声明。</summary>
            std::string description;
            /// <summary>保存 <c>defaultValue</c> 的状态；类型与取值范围见声明。</summary>
            std::string defaultValue;
        };

        /// <summary>保存 <c>specifications_</c> 的状态；类型与取值范围见声明。</summary>
        std::vector<Specification> specifications_;
        /// <summary>保存 <c>positionalSpecifications_</c> 的状态；类型与取值范围见声明。</summary>
        std::vector<Specification> positionalSpecifications_;
        /// <summary>保存 <c>values_</c> 的状态；类型与取值范围见声明。</summary>
        std::map<std::string, std::vector<std::string>> values_;
        /// <summary>保存 <c>positionals_</c> 的状态；类型与取值范围见声明。</summary>
        std::vector<std::string> positionals_;
        /// <summary>保存 <c>programName_</c> 的状态；类型与取值范围见声明。</summary>
        std::string programName_;

        /// <summary>把 ASL 字符串转成内部 std::string。</summary>
        /// <param name="value">输入字符串。</param>
        /// <returns>内部字符串。</returns>
        [[nodiscard]] static std::string ToStd(const String& value)
        {
            return std::string(value.CStr(), value.Length());
        }

        /// <summary>按长名字查找选项。</summary>
        /// <param name="name">不含前缀的长名字。</param>
        /// <returns>找到时返回指针，否则为空。</returns>
        [[nodiscard]] const Specification* FindLong(const std::string& name) const noexcept
        {
            for (const Specification& spec : specifications_)
            {
                if (spec.longName == name)
                {
                    return &spec;
                }
            }
            return nullptr;
        }

        /// <summary>按短名字查找选项。</summary>
        /// <param name="name">短选项字符。</param>
        /// <returns>找到时返回指针，否则为空。</returns>
        [[nodiscard]] const Specification* FindShort(char name) const noexcept
        {
            for (const Specification& spec : specifications_)
            {
                if (spec.shortName != '\0' && spec.shortName == name)
                {
                    return &spec;
                }
            }
            return nullptr;
        }

        /// <summary>判断 token 是否看起来像一个选项（负数除外）。</summary>
        /// <param name="token">待判断的 token。</param>
        /// <returns>像选项时返回 true。</returns>
        [[nodiscard]] static bool LooksLikeOption(const std::string& token) noexcept
        {
            if (token.size() < 2 || token[0] != '-')
            {
                return false;
            }
            return !(token[1] >= '0' && token[1] <= '9');
        }

        /// <summary>记录一次选项出现。</summary>
        /// <param name="name">长名字。</param>
        /// <param name="value">选项值；布尔选项传 "1"。</param>
        void Record(const std::string& name, const std::string& value)
        {
            values_[name].push_back(value);
        }

        /// <summary>设置失败原因。</summary>
        /// <param name="reason">错误文本。</param>
        /// <param name="error">输出参数。</param>
        /// <returns>恒为 false，便于调用处直接 return。</returns>
        [[nodiscard]] static bool Fail(const char* reason, String& error)
        {
            error = String(reason);
            return false;
        }

        /// <summary>把 ASCII 字面量逐字符追加到目标字符串。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="literal">以 NUL 结尾的字面量。</param>
        static void AppendAscii(String& target, const char* literal)
        {
            while (*literal != '\0')
            {
                target.PushBack(*literal);
                ++literal;
            }
        }

        /// <summary>把内部 std::string 逐字符追加到目标字符串。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="value">内部字符串。</param>
        static void AppendStd(String& target, const std::string& value)
        {
            for (char c : value)
            {
                target.PushBack(c);
            }
        }

    public:
        /// <summary>构造空解析器。</summary>
        ArgumentParser() = default;

        /// <summary>设置帮助文本里显示的程序名。</summary>
        /// <param name="name">程序名。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        ArgumentParser& SetProgramName(const String& name)
        {
            programName_ = ToStd(name);
            return *this;
        }

        /// <summary>注册一个需要取值的选项。</summary>
        /// <param name="longName">长名字（不含 --）。</param>
        /// <param name="shortName">短名字字符；传 '\0' 表示没有短名字。</param>
        /// <param name="description">帮助文本里的一行说明。</param>
        /// <param name="defaultValue">未出现时 Get() 返回的默认值。</param>
        /// <param name="required">是否必须出现。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        ArgumentParser& AddOption(const String& longName, char shortName,
                                  const String& description,
                                  const String& defaultValue = String(),
                                  bool required = false)
        {
            Specification spec;
            spec.longName = ToStd(longName);
            spec.shortName = shortName;
            spec.takesValue = true;
            spec.required = required;
            spec.description = ToStd(description);
            spec.defaultValue = ToStd(defaultValue);
            specifications_.push_back(std::move(spec));
            return *this;
        }

        /// <summary>注册一个布尔开关。</summary>
        /// <param name="longName">长名字（不含 --）。</param>
        /// <param name="shortName">短名字字符；传 '\0' 表示没有短名字。</param>
        /// <param name="description">帮助文本里的一行说明。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        ArgumentParser& AddFlag(const String& longName, char shortName,
                                const String& description)
        {
            Specification spec;
            spec.longName = ToStd(longName);
            spec.shortName = shortName;
            spec.takesValue = false;
            spec.description = ToStd(description);
            specifications_.push_back(std::move(spec));
            return *this;
        }

        /// <summary>注册一个位置参数。</summary>
        /// <param name="name">位置参数名（供 Positional() 查询）。</param>
        /// <param name="description">帮助文本里的一行说明。</param>
        /// <param name="required">是否必须出现。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        ArgumentParser& AddPositional(const String& name, const String& description,
                                      bool required = false)
        {
            Specification spec;
            spec.longName = ToStd(name);
            spec.description = ToStd(description);
            spec.required = required;
            positionalSpecifications_.push_back(std::move(spec));
            return *this;
        }

        /// <summary>解析参数列表（不含程序名）。</summary>
        /// <param name="arguments">参数 token 列表。</param>
        /// <param name="error">输出参数；失败时写入原因。</param>
        /// <returns>解析成功时返回 true。</returns>
        [[nodiscard]] bool Parse(const Collections::List<String>& arguments, String& error)
        {
            values_.clear();
            positionals_.clear();
            error.Clear();
            std::vector<std::string> tokens;
            tokens.reserve(arguments.Count());
            for (SizeType i = 0; i < arguments.Count(); ++i)
            {
                tokens.push_back(ToStd(arguments[i]));
            }

            bool onlyPositionals = false;
            for (size_t index = 0; index < tokens.size(); ++index)
            {
                const std::string& token = tokens[index];
                if (onlyPositionals)
                {
                    positionals_.push_back(token);
                    continue;
                }
                if (token == "--")
                {
                    onlyPositionals = true;
                    continue;
                }
                if (token.size() >= 2 && token[0] == '-' && token[1] == '-')
                {
                    const std::string body = token.substr(2);
                    const size_t equals = body.find('=');
                    const std::string name = (equals == std::string::npos) ? body : body.substr(0, equals);
                    const Specification* spec = FindLong(name);
                    if (spec == nullptr)
                    {
                        return Fail("Unknown option", error);
                    }
                    if (equals != std::string::npos)
                    {
                        if (!spec->takesValue)
                        {
                            return Fail("Flag does not take a value", error);
                        }
                        Record(name, body.substr(equals + 1));
                        continue;
                    }
                    if (!spec->takesValue)
                    {
                        Record(name, "1");
                        continue;
                    }
                    if (index + 1 >= tokens.size() || LooksLikeOption(tokens[index + 1]))
                    {
                        return Fail("Missing value for option", error);
                    }
                    Record(name, tokens[++index]);
                    continue;
                }
                if (LooksLikeOption(token))
                {
                    for (size_t k = 1; k < token.size(); ++k)
                    {
                        const Specification* spec = FindShort(token[k]);
                        if (spec == nullptr)
                        {
                            return Fail("Unknown short option", error);
                        }
                        if (!spec->takesValue)
                        {
                            Record(spec->longName, "1");
                            continue;
                        }
                        if (k + 1 < token.size())
                        {
                            Record(spec->longName, token.substr(k + 1));
                        }
                        else if (index + 1 < tokens.size() && !LooksLikeOption(tokens[index + 1]))
                        {
                            Record(spec->longName, tokens[++index]);
                        }
                        else
                        {
                            return Fail("Missing value for short option", error);
                        }
                        break;
                    }
                    continue;
                }
                positionals_.push_back(token);
            }

            for (const Specification& spec : specifications_)
            {
                if (spec.required && values_.find(spec.longName) == values_.end())
                {
                    return Fail("Missing required option", error);
                }
            }
            for (size_t i = 0; i < positionalSpecifications_.size(); ++i)
            {
                if (positionalSpecifications_[i].required && i >= positionals_.size())
                {
                    return Fail("Missing required positional argument", error);
                }
            }
            return true;
        }

        /// <summary>解析 main 的 argc/argv；argv[0] 作为程序名并跳过。</summary>
        /// <param name="argc">参数个数。</param>
        /// <param name="argv">参数数组。</param>
        /// <param name="error">输出参数；失败时写入原因。</param>
        /// <returns>解析成功时返回 true。</returns>
        [[nodiscard]] bool Parse(int argc, const char* const* argv, String& error)
        {
            Collections::List<String> arguments;
            if (argc > 0 && argv != nullptr)
            {
                programName_ = argv[0];
                for (int i = 1; i < argc; ++i)
                {
                    arguments.Add(String(argv[i]));
                }
            }
            return Parse(arguments, error);
        }

        /// <summary>判断选项是否出现过。</summary>
        /// <param name="name">长名字。</param>
        /// <returns>出现过返回 true。</returns>
        [[nodiscard]] bool Has(const String& name) const
        {
            return values_.find(ToStd(name)) != values_.end();
        }

        /// <summary>取选项的第一个值；未出现时回退到注册的默认值或传入默认值。</summary>
        /// <param name="name">长名字。</param>
        /// <param name="defaultValue">都没有时返回的兜底值。</param>
        /// <returns>选项值字符串。</returns>
        [[nodiscard]] String Get(const String& name, const String& defaultValue = String()) const
        {
            const std::string key = ToStd(name);
            const auto found = values_.find(key);
            if (found != values_.end() && !found->second.empty())
            {
                return String(found->second.front().c_str());
            }
            const Specification* spec = FindLong(key);
            if (spec != nullptr && !spec->defaultValue.empty())
            {
                return String(spec->defaultValue.c_str());
            }
            return defaultValue;
        }

        /// <summary>取选项出现过的所有值（按命令行顺序）。</summary>
        /// <param name="name">长名字。</param>
        /// <returns>值列表；未出现时为空。</returns>
        [[nodiscard]] Collections::List<String> GetMany(const String& name) const
        {
            Collections::List<String> result;
            const auto found = values_.find(ToStd(name));
            if (found != values_.end())
            {
                for (const std::string& value : found->second)
                {
                    result.Add(String(value.c_str()));
                }
            }
            return result;
        }

        /// <summary>把选项值解析成 64 位整数（要求整串都是合法数字）。</summary>
        /// <param name="name">长名字。</param>
        /// <param name="result">输出参数。</param>
        /// <returns>值存在且完整解析成功时返回 true。</returns>
        [[nodiscard]] bool TryGetInt(const String& name, Int64& result) const
        {
            const String value = Get(name);
            if (value.IsEmpty())
            {
                return false;
            }
            const char* text = value.CStr();
            char* end = nullptr;
            errno = 0;
            const long long parsed = std::strtoll(text, &end, 10);
            if (errno == ERANGE || end == text || *end != '\0')
            {
                return false;
            }
            result = static_cast<Int64>(parsed);
            return true;
        }

        /// <summary>把选项值解析成 double（要求整串都是合法数字）。</summary>
        /// <param name="name">长名字。</param>
        /// <param name="result">输出参数。</param>
        /// <returns>值存在且完整解析成功时返回 true。</returns>
        [[nodiscard]] bool TryGetDouble(const String& name, double& result) const
        {
            const String value = Get(name);
            if (value.IsEmpty())
            {
                return false;
            }
            const char* text = value.CStr();
            char* end = nullptr;
            errno = 0;
            const double parsed = std::strtod(text, &end);
            if (errno == ERANGE || end == text || *end != '\0')
            {
                return false;
            }
            result = parsed;
            return true;
        }

        /// <summary>取所有位置参数。</summary>
        /// <returns>位置参数列表。</returns>
        [[nodiscard]] Collections::List<String> Positionals() const
        {
            Collections::List<String> result;
            for (const std::string& value : positionals_)
            {
                result.Add(String(value.c_str()));
            }
            return result;
        }

        /// <summary>按注册名取位置参数。</summary>
        /// <param name="name">AddPositional 时使用的名字。</param>
        /// <param name="defaultValue">不存在时返回的兜底值。</param>
        /// <returns>位置参数值。</returns>
        [[nodiscard]] String Positional(const String& name,
                                        const String& defaultValue = String()) const
        {
            const std::string key = ToStd(name);
            for (size_t i = 0; i < positionalSpecifications_.size(); ++i)
            {
                if (positionalSpecifications_[i].longName == key && i < positionals_.size())
                {
                    return String(positionals_[i].c_str());
                }
            }
            return defaultValue;
        }

        /// <summary>生成帮助文本（Usage + 选项 + 位置参数）。</summary>
        /// <returns>多行帮助文本。</returns>
        [[nodiscard]] String HelpText() const
        {
            String text;
            AppendAscii(text, "Usage: ");
            if (!programName_.empty())
            {
                AppendStd(text, programName_);
                text.PushBack(' ');
            }
            AppendAscii(text, "[options]");
            for (const Specification& spec : positionalSpecifications_)
            {
                text.PushBack(' ');
                text.PushBack('<');
                AppendStd(text, spec.longName);
                text.PushBack('>');
            }
            text.PushBack('\n');
            AppendAscii(text, "\nOptions:\n");
            for (const Specification& spec : specifications_)
            {
                AppendAscii(text, "  ");
                if (spec.shortName != '\0')
                {
                    text.PushBack('-');
                    text.PushBack(spec.shortName);
                    AppendAscii(text, ", ");
                }
                AppendAscii(text, "--");
                AppendStd(text, spec.longName);
                if (spec.takesValue)
                {
                    AppendAscii(text, " <value>");
                }
                AppendAscii(text, "   ");
                AppendStd(text, spec.description);
                if (spec.required)
                {
                    AppendAscii(text, " (required)");
                }
                if (!spec.defaultValue.empty())
                {
                    AppendAscii(text, " [default: ");
                    AppendStd(text, spec.defaultValue);
                    text.PushBack(']');
                }
                text.PushBack('\n');
            }
            if (!positionalSpecifications_.empty())
            {
                AppendAscii(text, "\nArguments:\n");
                for (const Specification& spec : positionalSpecifications_)
                {
                    AppendAscii(text, "  <");
                    AppendStd(text, spec.longName);
                    AppendAscii(text, ">   ");
                    AppendStd(text, spec.description);
                    text.PushBack('\n');
                }
            }
            return text;
        }
    };
}  // namespace ASL::Cli
