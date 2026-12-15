#pragma once

// ============================================================================
//  ASL/Text/StringAlgorithms.h
//  BasicStringAlgorithms —— Boost.StringAlgo 风格的字符串算法门面
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 全部以 BasicStringView<CharT> 为输入：字面量 / String / std::string_view
//    都能隐式转换，不产生临时字符串；只读类操作（Trim*/Find*/Split/Contains）
//    甚至不分配内存，返回的是指向原串的视图。
//  * 需要生成新串的 *Copy 操作用 BasicString::Build(length, writer)：输出长度
//    先算好，一次分配、一次拷贝，避免 StringBuilder 逐段扩容。
//  * 大小写折叠沿用 CharTraits 的 ASCII 实现，与 String::ToLower/ToUpper 口径
//    完全一致（不做区域性折叠，便于序列化等场景保持确定性）。
//  * 类模板而非函数模板：CharT/Traits 由类固定，参数只做隐式转换，所以
//    StringAlgorithms::TrimCopy("  abc  ") 这类调用不会卡在模板实参推导上。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../String.h"

#include <cstring>

namespace ASL::Text
{
    template <typename CharT, typename Traits = CharTraits<CharT>>
    /// <summary>类型 <c>BasicStringAlgorithms</c>：职责与用法见下列公开成员。</summary>
    class BasicStringAlgorithms
    {
    public:
        /// <summary>别名 <c>View</c>：等价于声明中的目标类型。</summary>
        using View = BasicStringView<CharT, Traits>;
        /// <summary>别名 <c>Text</c>：等价于声明中的目标类型。</summary>
        using Text = BasicString<CharT, Traits>;
        /// <summary>别名 <c>ViewList</c>：等价于声明中的目标类型。</summary>
        using ViewList = Collections::List<View>;

        /// <summary>提供 <c>BasicStringAlgorithms</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BasicStringAlgorithms() = delete;

        /// <summary>ASCII 大小写折叠。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static CharT Fold(CharT value) noexcept
        {
            return static_cast<CharT>(Traits::ToLower(value));
        }

        // --------------------------------------------------------------------
        //  大小写
        // --------------------------------------------------------------------
        /// <summary>返回转大写后的副本（boost::to_upper_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text ToUpperCopy(View text)
        {
            const SizeType length = text.Length();
            const CharT* source = text.Data();
            return Text::Build(length, [source, length](CharT* destination)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    destination[i] = static_cast<CharT>(Traits::ToUpper(source[i]));
                }
            });
        }

        /// <summary>返回转小写后的副本（boost::to_lower_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text ToLowerCopy(View text)
        {
            const SizeType length = text.Length();
            const CharT* source = text.Data();
            return Text::Build(length, [source, length](CharT* destination)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    destination[i] = Fold(source[i]);
                }
            });
        }

        /// <summary>原地转大写（boost::to_upper）。</summary>
        /// <param name="text">可变字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ToUpper(Text& text) noexcept { text.ToUpperInPlace(); }

        /// <summary>原地转小写（boost::to_lower）。</summary>
        /// <param name="text">可变字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ToLower(Text& text) noexcept { text.ToLowerInPlace(); }

        // --------------------------------------------------------------------
        //  裁剪（零分配，返回子视图）
        // --------------------------------------------------------------------
        /// <summary>去掉首尾空白（boost::trim_copy 的零拷贝版本）。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static View TrimCopy(View text) noexcept { return text.Trim(); }

        /// <summary>去掉首部空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static View TrimLeftCopy(View text) noexcept { return text.TrimStart(); }

        /// <summary>去掉尾部空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static View TrimRightCopy(View text) noexcept { return text.TrimEnd(); }

        // --------------------------------------------------------------------
        //  谓词
        // --------------------------------------------------------------------
        /// <summary>是否以 prefix 开头（boost::starts_with）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool StartsWith(View text, View prefix) noexcept
        {
            return text.StartsWith(prefix);
        }

        /// <summary>是否以 suffix 结尾（boost::ends_with）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="suffix">后缀。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool EndsWith(View text, View suffix) noexcept
        {
            return text.EndsWith(suffix);
        }

        /// <summary>是否包含子串（boost::contains）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="pattern">子串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Contains(View text, View pattern) noexcept
        {
            return text.IndexOf(pattern) != View::NPos;
        }

        /// <summary>是否包含字符。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="value">字符。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Contains(View text, CharT value) noexcept
        {
            return text.IndexOf(value) != View::NPos;
        }

        /// <summary>序数相等比较（boost::equals）。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Equals(View left, View right) noexcept
        {
            return left.Equals(right);
        }

        /// <summary>忽略大小写的序数相等比较（boost::iequals）。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IEquals(View left, View right) noexcept
        {
            if (left.Length() != right.Length())
            {
                return false;
            }
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                if (Fold(left[i]) != Fold(right[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>忽略大小写的前缀判断。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="prefix">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IStartsWith(View text, View prefix) noexcept
        {
            if (prefix.Length() > text.Length())
            {
                return false;
            }
            return IEquals(text.SubView(0, prefix.Length()), prefix);
        }

        /// <summary>忽略大小写的后缀判断。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="suffix">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IEndsWith(View text, View suffix) noexcept
        {
            if (suffix.Length() > text.Length())
            {
                return false;
            }
            return IEquals(text.SubView(text.Length() - suffix.Length()), suffix);
        }

        /// <summary>忽略大小写的子串查找（boost::icontains）。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IContains(View text, View pattern) noexcept
        {
            if (pattern.Length() > text.Length())
            {
                return false;
            }
            const SizeType limit = text.Length() - pattern.Length();
            for (SizeType start = 0; start <= limit; ++start)
            {
                if (IEquals(text.SubView(start, pattern.Length()), pattern))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>字典序比较（可选择忽略大小写）。</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <param name="ignoreCase">是否折叠大小写。</param>
        /// <returns>负数 / 0 / 正数。</returns>
        [[nodiscard]] static int LexicographicalCompare(View left, View right,
                                                       bool ignoreCase = false) noexcept
        {
            const SizeType common = left.Length() < right.Length() ? left.Length() : right.Length();
            for (SizeType i = 0; i < common; ++i)
            {
                const CharT a = ignoreCase ? Fold(left[i]) : left[i];
                const CharT b = ignoreCase ? Fold(right[i]) : right[i];
                if (a != b)
                {
                    return a < b ? -1 : 1;
                }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }

        /// <summary>字符是否属于给定集合（boost::is_any_of）。</summary>
        /// <param name="value">待判断字符。</param>
        /// <param name="set">候选字符集合。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IsAnyOf(CharT value, View set) noexcept
        {
            return set.IndexOf(value) != View::NPos;
        }

        // --------------------------------------------------------------------
        //  替换 / 删除
        // --------------------------------------------------------------------
        /// <summary>把 [position, position+eraseLength) 替换成 replacement。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="position">替换起点。</param>
        /// <param name="eraseLength">删除长度。</param>
        /// <param name="replacement">替换文本。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text ReplaceAt(View text, SizeType position, SizeType eraseLength,
                                           View replacement)
        {
            const SizeType sourceLength = text.Length();
            if (position > sourceLength)
            {
                return text.ToString();
            }
            if (eraseLength > sourceLength - position)
            {
                eraseLength = sourceLength - position;
            }
            const SizeType replacementLength = replacement.Length();
            const SizeType resultLength = position + replacementLength +
                                      (sourceLength - position - eraseLength);
            const CharT* source = text.Data();
            const CharT* insert = replacement.Data();
            return Text::Build(resultLength, [source, insert, position, eraseLength,
                                              replacementLength, sourceLength](CharT* destination)
            {
                if (position != 0)
                {
                    std::memcpy(destination, source, position * sizeof(CharT));
                }
                if (replacementLength != 0)
                {
                    std::memcpy(destination + position, insert,
                                replacementLength * sizeof(CharT));
                }
                const SizeType tail = sourceLength - position - eraseLength;
                if (tail != 0)
                {
                    std::memcpy(destination + position + replacementLength,
                                source + position + eraseLength, tail * sizeof(CharT));
                }
            });
        }

        /// <summary>替换首个匹配（boost::replace_first_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="search">待替换子串。</param>
        /// <param name="replacement">替换文本。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text ReplaceFirstCopy(View text, View search, View replacement)
        {
            if (search.IsEmpty()) { return text.ToString(); }
            const SizeType found = text.IndexOf(search);
            if (found == View::NPos) { return text.ToString(); }
            return ReplaceAt(text, found, search.Length(), replacement);
        }

        /// <summary>替换最后一个匹配（boost::replace_last_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="search">待替换子串。</param>
        /// <param name="replacement">替换文本。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text ReplaceLastCopy(View text, View search, View replacement)
        {
            if (search.IsEmpty() || search.Length() > text.Length())
            {
                return text.ToString();
            }
            const SizeType limit = text.Length() - search.Length();
            for (SizeType start = limit + 1; start > 0; --start)
            {
                const SizeType candidate = start - 1;
                if (Traits::Compare(text.Data() + candidate, search.Data(), search.Length()) == 0)
                {
                    return ReplaceAt(text, candidate, search.Length(), replacement);
                }
            }
            return text.ToString();
        }

        /// <summary>替换全部非重叠匹配（boost::replace_all_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="search">待替换子串。</param>
        /// <param name="replacement">替换文本。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text ReplaceAllCopy(View text, View search, View replacement)
        {
            if (search.IsEmpty() || search.Length() > text.Length())
            {
                return text.ToString();
            }
            const SizeType sourceLength = text.Length();
            const SizeType searchLength = search.Length();
            const SizeType replacementLength = replacement.Length();

            // 单字符模式是最常见用法（清洗分隔符、去除控制字符）。通用路径
            // 每个位置都调一次 memcmp，2MB/20 万次替换实测 5.4ms；改用
            // Traits::Find 直接跳到下一个匹配点。
            if (searchLength == 1)
            {
                const CharT needle = search.Data()[0];
                const CharT* source = text.Data();
                const CharT* insert = replacement.Data();
                SizeType found = 0;
                SizeType position = 0;
                while (position < sourceLength)
                {
                    const CharT* hit = Traits::Find(source + position,
                                                     sourceLength - position, needle);
                    if (hit == nullptr) { break; }
                    ++found;
                    position = static_cast<SizeType>(hit - source) + 1;
                }
                if (found == 0) { return text.ToString(); }
                const SizeType resultLength = static_cast<SizeType>(
                    static_cast<Int64>(sourceLength)
                    + static_cast<Int64>(found)
                        * (static_cast<Int64>(replacementLength) - 1));
                return Text::Build(resultLength,
                    [source, needle, insert, sourceLength, replacementLength]
                    (CharT* destination)
                {
                    SizeType read = 0;
                    SizeType out = 0;
                    while (read < sourceLength)
                    {
                        const CharT* hit = Traits::Find(source + read,
                                                         sourceLength - read, needle);
                        const SizeType match = (hit == nullptr)
                            ? sourceLength : static_cast<SizeType>(hit - source);
                        if (match > read)
                        {
                            std::memcpy(destination + out, source + read,
                                        (match - read) * sizeof(CharT));
                            out += match - read;
                        }
                        if (hit == nullptr) { break; }
                        if (replacementLength != 0)
                        {
                            std::memcpy(destination + out, insert,
                                        replacementLength * sizeof(CharT));
                            out += replacementLength;
                        }
                        read = match + 1;
                    }
                });
            }

            SizeType matches = 0;
            for (SizeType position = 0; position + searchLength <= sourceLength;)
            {
                if (Traits::Compare(text.Data() + position, search.Data(), searchLength) == 0)
                {
                    ++matches;
                    position += searchLength;
                }
                else
                {
                    ++position;
                }
            }
            if (matches == 0)
            {
                return text.ToString();
            }
            const Int64 delta = static_cast<Int64>(replacementLength) -
                                static_cast<Int64>(searchLength);
            const Int64 resultLength = static_cast<Int64>(sourceLength) +
                                       static_cast<Int64>(matches) * delta;
            const CharT* source = text.Data();
            const CharT* needle = search.Data();
            const CharT* insert = replacement.Data();
            return Text::Build(static_cast<SizeType>(resultLength),
                               [source, needle, insert, sourceLength, searchLength,
                                replacementLength](CharT* destination)
            {
                SizeType read = 0;
                SizeType out = 0;
                while (read < sourceLength)
                {
                    if (read + searchLength <= sourceLength &&
                        Traits::Compare(source + read, needle, searchLength) == 0)
                    {
                        if (replacementLength != 0)
                        {
                            std::memcpy(destination + out, insert,
                                        replacementLength * sizeof(CharT));
                            out += replacementLength;
                        }
                        read += searchLength;
                    }
                    else
                    {
                        destination[out++] = source[read++];
                    }
                }
            });
        }

        /// <summary>删除全部匹配（boost::erase_all_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="search">待删除子串。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text EraseAllCopy(View text, View search)
        {
            return ReplaceAllCopy(text, search, View());
        }

        /// <summary>删除首个匹配（boost::erase_first_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="search">待删除子串。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text EraseFirstCopy(View text, View search)
        {
            return ReplaceFirstCopy(text, search, View());
        }

        /// <summary>删除最后一个匹配（boost::erase_last_copy）。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="search">待删除子串。</param>
        /// <returns>新字符串。</returns>
        [[nodiscard]] static Text EraseLastCopy(View text, View search)
        {
            return ReplaceLastCopy(text, search, View());
        }

        // --------------------------------------------------------------------
        //  切分 / 拼接 / 查找
        // --------------------------------------------------------------------
        /// <summary>按分隔符集合切分（boost::split），返回零拷贝子视图。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="separators">分隔符集合。</param>
        /// <param name="tokenCompress">true 时把连续分隔符当作一个。</param>
        /// <returns>分段视图列表。</returns>
        [[nodiscard]] static ViewList Split(View text, View separators,
                                           bool tokenCompress = false)
        {
            ViewList result;
            const SizeType length = text.Length();
            if (length == 0)
            {
                result.PushBack(text);
                return result;
            }
            SizeType start = 0;
            SizeType index = 0;
            while (index < length)
            {
                if (!IsAnyOf(text[index], separators))
                {
                    ++index;
                    continue;
                }
                result.PushBack(text.SubView(start, index - start));
                ++index;
                if (tokenCompress)
                {
                    while (index < length && IsAnyOf(text[index], separators)) { ++index; }
                }
                start = index;
            }
            result.PushBack(text.SubView(start));
            return result;
        }

        /// <summary>按单个字符切分。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="separator">分隔符。</param>
        /// <param name="tokenCompress">true 时把连续分隔符当作一个。</param>
        /// <returns>分段视图列表。</returns>
        /// <remarks>
        /// 单字符是最常见的切分形式（CSV、路径、行），这里不委托给分隔符集合
        /// 版本：那个版本每字节都要调一次 IsAnyOf + 长度检查。改为用
        /// Traits::Find 直接找下一个分隔符，2MB/20 万段实测快约 2.5 倍。
        /// 空段语义与集合版本完全一致：连续分隔符产生空段（除非压缩）。
        /// </remarks>
        [[nodiscard]] static ViewList Split(View text, CharT separator,
                                           bool tokenCompress = false)
        {
            ViewList result;
            const SizeType length = text.Length();
            if (length == 0)
            {
                result.PushBack(text);
                return result;
            }
            const CharT* data = text.Data();
            SizeType start = 0;
            SizeType index = 0;
            while (index < length)
            {
                const CharT* found = Traits::Find(data + index, length - index, separator);
                if (found == nullptr) { break; }
                index = static_cast<SizeType>(found - data);
                result.PushBack(text.SubView(start, index - start));
                ++index;
                if (tokenCompress)
                {
                    while (index < length && data[index] == separator) { ++index; }
                }
                start = index;
            }
            result.PushBack(text.SubView(start));
            return result;
        }

        /// <summary>用分隔符把分段视图拼成新串（boost::join）。</summary>
        /// <param name="separator">分隔符。</param>
        /// <param name="parts">分段视图列表。</param>
        /// <returns>拼接结果。</returns>
        [[nodiscard]] static Text Join(View separator, const ViewList& parts)
        {
            return Join(separator, Collections::Span<const View>(parts.Data(), parts.Count()));
        }

        /// <summary>用分隔符把分段视图拼成新串（Span 版）。</summary>
        /// <param name="separator">分隔符。</param>
        /// <param name="parts">分段视图。</param>
        /// <returns>拼接结果。</returns>
        [[nodiscard]] static Text Join(View separator, Collections::Span<const View> parts)
        {
            if (parts.IsEmpty())
            {
                return Text();
            }
            SizeType total = separator.Length() * (parts.Count() - 1);
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                total += parts[i].Length();
            }
            const SizeType separatorLength = separator.Length();
            const CharT* separatorData = separator.Data();
            const View* partData = parts.Data();
            const SizeType partCount = parts.Count();
            return Text::Build(total, [separatorData, separatorLength, partData,
                                      partCount](CharT* destination)
            {
                SizeType out = 0;
                for (SizeType i = 0; i < partCount; ++i)
                {
                    if (i != 0 && separatorLength != 0)
                    {
                        std::memcpy(destination + out, separatorData,
                                    separatorLength * sizeof(CharT));
                        out += separatorLength;
                    }
                    const SizeType length = partData[i].Length();
                    if (length != 0)
                    {
                        std::memcpy(destination + out, partData[i].Data(),
                                    length * sizeof(CharT));
                        out += length;
                    }
                }
            });
        }

        /// <summary>找出全部非重叠匹配（boost::find_all），返回零拷贝子视图。</summary>
        /// <param name="text">输入视图。</param>
        /// <param name="pattern">待查找子串。</param>
        /// <returns>匹配视图列表。</returns>
        [[nodiscard]] static ViewList FindAll(View text, View pattern)
        {
            ViewList result;
            if (pattern.IsEmpty() || pattern.Length() > text.Length())
            {
                return result;
            }
            const SizeType limit = text.Length() - pattern.Length();
            for (SizeType start = 0; start <= limit;)
            {
                if (Traits::Compare(text.Data() + start, pattern.Data(), pattern.Length()) == 0)
                {
                    result.PushBack(text.SubView(start, pattern.Length()));
                    start += pattern.Length();
                }
                else
                {
                    ++start;
                }
            }
            return result;
        }
    };

    /// <summary>char（U8String）版本的门面。</summary>
    using StringAlgorithms = BasicStringAlgorithms<char>;
    /// <summary>wchar_t 版本的门面。</summary>
    using WideStringAlgorithms = BasicStringAlgorithms<wchar_t>;
    /// <summary>char16_t 版本的门面。</summary>
    using Char16StringAlgorithms = BasicStringAlgorithms<char16_t>;
    /// <summary>char32_t 版本的门面。</summary>
    using Char32StringAlgorithms = BasicStringAlgorithms<char32_t>;
}  // namespace ASL::Text
