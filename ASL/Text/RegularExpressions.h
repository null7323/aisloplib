#pragma once

// ============================================================================
//  ASL/Text/RegularExpressions.h
//  正则表达式（对应 System.Text.RegularExpressions）
//
//  支持的语法
//  --------------------------------------------------------------------------
//    字面量                abc
//    任意字符              .                  （Singleline 时匹配换行）
//    字符类                [a-z_]  [^0-9]  [\d\s]
//    预定义类              \d \D \w \W \s \S
//    锚点                  ^  $  \A  \z  \Z  \b  \B
//    分组                  ( )  (?: )  (?<name> )  (?'name' )
//    分支                  a|b|c
//    量词                  *  +  ?  {n}  {n,}  {n,m}，以及懒惰形式 *? +? ?? {n,m}?
//    反向引用              \1  \k<name>
//    环视                  (?= )  (?! )  (?<= )  (?<! )
//    内联选项              (?i)  (?-i)  (?m)  (?s)（作用于其后的模式）
//
//  实现方式
//  --------------------------------------------------------------------------
//  1. 编译期：递归下降解析，直接发射线性指令
//     （Split / Jump / Char / Class / Save / Assert / Backref / Look /
//       Progress / Match）；
//  2. 运行期：显式栈的回溯虚拟机。用显式栈而非递归，是为了让 `.*` 在
//     长文本上不会打爆调用栈；
//  3. 空匹配保护：每个循环体末尾插入 Progress 指令，一轮下来位置没前进
//     就放弃该分支，避免 `(a?)*` 之类模式死循环。
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//    * 输入先按 UTF-8 解码成码点，因此 `.` 匹配一个中文字符而不是一个字节；
//      Index / Length 仍以**字节**为单位，便于直接切 String；
//    * 大小写折叠只覆盖 ASCII（完整 Unicode 折叠需要几 MB 的表）；
//    * 不支持平衡组、条件表达式等高级语法，遇到会抛 ArgumentException。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstdio>
#include <cstring>

namespace ASL::Text
{
    // ========================================================================
    //  RegexOptions
    // ========================================================================
    /// <summary>类型 <c>RegexOptions</c>：职责与用法见下列公开成员。</summary>
    enum class RegexOptions : UInt32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>IgnoreCase</c>。</summary>
        IgnoreCase = 1u << 0,
        /// <summary>枚举值 <c>Multiline</c>。</summary>
        Multiline = 1u << 1,
        /// <summary>枚举值 <c>ExplicitCapture</c>。</summary>
        ExplicitCapture = 1u << 2,
        /// <summary>枚举值 <c>Singleline</c>。</summary>
        Singleline = 1u << 3,
        /// <summary>枚举值 <c>IgnorePatternWhitespace</c>。</summary>
        IgnorePatternWhitespace = 1u << 4,
        /// <summary>枚举值 <c>CultureInvariant</c>。</summary>
        CultureInvariant = 1u << 5
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] constexpr RegexOptions operator|(RegexOptions left, RegexOptions right) noexcept
    {
        return static_cast<RegexOptions>(static_cast<UInt32>(left) | static_cast<UInt32>(right));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] constexpr RegexOptions operator&(RegexOptions left, RegexOptions right) noexcept
    {
        return static_cast<RegexOptions>(static_cast<UInt32>(left) & static_cast<UInt32>(right));
    }

    // ---- RegexOptionsExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>RegexOptionsExtensions</c>：职责与用法见下列公开成员。</summary>
    class RegexOptionsExtensions
    {
    public:
    /// <summary>判断当前对象是否具有 <c>HasOption</c> 描述的特征或成员。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="flag">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] static constexpr bool HasOption(RegexOptions value, RegexOptions flag) noexcept
    {
        return (static_cast<UInt32>(value) & static_cast<UInt32>(flag)) != 0;
    }
    };

    // ========================================================================
    //  Group / Match
    // ========================================================================

    /// <summary>一个捕获组的一次匹配</summary>
    class Group
    {
    private:
        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        String text;
        /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
        SizeType index;
        /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
        SizeType length;

    public:
        /// <summary>提供 <c>Group</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Group() noexcept
            : index(0)
            , length(InvalidIndex)
        {}

        /// <summary>提供 <c>Group</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="byteIndex">其类型与用途由方法签名决定。</param>
        /// <param name="byteLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Group(String value, SizeType byteIndex, SizeType byteLength)
            : text(std::move(value))
            , index(byteIndex)
            , length(byteLength)
        {}

        /// <summary>提供 <c>Success</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Success() const noexcept
        {
            return length != InvalidIndex;
        }

        /// <summary>在原始输入中的字节偏移</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Index() const noexcept
        {
            return index;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return length == InvalidIndex ? 0 : length;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const noexcept
        {
            return text;
        }
    };

    /// <summary>一次整体匹配</summary>
    class Match
    {
    private:
        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        String text;
        /// <summary>保存 <c>index</c> 的状态；类型与取值范围见声明。</summary>
        SizeType index;
        /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
        SizeType length;
        /// <summary>保存 <c>groups</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Group> groups;
        /// <summary>保存 <c>groupNames</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> groupNames;

    public:
        /// <summary>提供 <c>Match</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Match() noexcept
            : index(0)
            , length(InvalidIndex)
        {}

        /// <summary>构造 <c>Match</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="byteIndex">输入参数 <c>byteIndex</c>。</param>
        /// <param name="capturedGroups">输入参数 <c>capturedGroups</c>。</param>
        /// <param name="names">输入参数 <c>names</c>。</param>
        Match(String value, SizeType byteIndex, Collections::List<Group> capturedGroups,
              Collections::List<String> names)
            : text(std::move(value))
            , index(byteIndex)
            , length(InvalidIndex)
            , groups(std::move(capturedGroups))
            , groupNames(std::move(names))
        {
            if (groups.Count() > 0 && groups[0].Success())
            {
                length = groups[0].Length();
            }
        }

        /// <summary>提供 <c>Success</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Success() const noexcept
        {
            return length != InvalidIndex;
        }

        /// <summary>提供 <c>Index</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Index() const noexcept
        {
            return index;
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return length == InvalidIndex ? 0 : length;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const noexcept
        {
            return text;
        }

        /// <summary>第 groupIndex 组（0 是整体匹配）</summary>
        /// <param name="groupIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Group& Groups(SizeType groupIndex) const
        {
            if (groupIndex >= groups.Count())
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(String("groupIndex"));
            }
            return groups[groupIndex];
        }

        /// <summary>提供 <c>GroupCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType GroupCount() const noexcept
        {
            return groups.Count();
        }

        /// <summary>Int32 重载：避免 Groups(0) 在 SizeType 与 const char* 之间产生二义性</summary>
        /// <param name="groupIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Group& Groups(Int32 groupIndex) const
        {
            if (groupIndex < 0)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(String("groupIndex"));
            }
            return Groups(static_cast<SizeType>(groupIndex));
        }

        /// <summary>按名字取组；不存在抛 ArgumentException</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Group& Groups(const char* name) const
        {
            const SizeType groupNamesCount = groupNames.Count();
            for (SizeType i = 0; i < groupNamesCount; ++i)
            {
                if (groupNames[i] == name)
                {
                    return groups[i];
                }
            }
            Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("Unknown group name: ") + String(name));
        }

        /// <summary>判断当前对象是否具有 <c>HasGroup</c> 描述的特征或成员。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasGroup(const char* name) const noexcept
        {
            const SizeType groupNamesCount = groupNames.Count();
            for (SizeType i = 0; i < groupNamesCount; ++i)
            {
                if (groupNames[i] == name)
                {
                    return true;
                }
            }
            return false;
        }
    };

    // ========================================================================
    //  内部实现
    // ========================================================================
    namespace Implementation
    {
        /// <summary>类型 <c>RegexOp</c>：职责与用法见下列公开成员。</summary>
        enum class RegexOp : UInt8
        {
            /// <summary>枚举值 <c>Char</c>。</summary>
            Char,                  // a = 码点
            /// <summary>枚举值 <c>Any</c>。</summary>
            Any,                   // a = 1 表示允许换行
            /// <summary>枚举值 <c>Class</c>。</summary>
            Class,                 // a = 字符类下标
            /// <summary>枚举值 <c>Split</c>。</summary>
            Split,                 // a = 优先分支, b = 备选分支
            /// <summary>枚举值 <c>Jump</c>。</summary>
            Jump,                  // a = 目标
            /// <summary>枚举值 <c>Save</c>。</summary>
            Save,                  // a = 捕获槽位
            /// <summary>枚举值 <c>AssertBegin</c>。</summary>
            AssertBegin,           // \A 或非多行的 ^
            /// <summary>枚举值 <c>AssertEnd</c>。</summary>
            AssertEnd,             // \z
            /// <summary>枚举值 <c>AssertBeginLine</c>。</summary>
            AssertBeginLine,       // 多行 ^
            /// <summary>枚举值 <c>AssertEndLine</c>。</summary>
            AssertEndLine,         // 多行 $
            /// <summary>枚举值 <c>AssertWordBoundary</c>。</summary>
            AssertWordBoundary,    // \b
            /// <summary>枚举值 <c>AssertNotWordBoundary</c>。</summary>
            AssertNotWordBoundary, // \B
            /// <summary>枚举值 <c>Backref</c>。</summary>
            Backref,               // a = 组号
            /// <summary>枚举值 <c>Look</c>。</summary>
            Look,                  // a = 子程序结束位置, b: bit0=否定 bit1=后视
            /// <summary>枚举值 <c>Progress</c>。</summary>
            Progress,              // a = 循环槽位, b = 回跳目标
            /// <summary>枚举值 <c>Match</c>。</summary>
            Match                  // 成功
        };

        /// <summary>类型 <c>RegexInstruction</c>：职责与用法见下列公开成员。</summary>
        struct RegexInstruction
        {
            /// <summary>保存 <c>code</c> 的状态；类型与取值范围见声明。</summary>
            RegexOp code;
            /// <summary>保存 <c>a</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 a;
            /// <summary>保存 <c>b</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 b;
        };

        /// <summary>类型 <c>RegexRange</c>：职责与用法见下列公开成员。</summary>
        struct RegexRange
        {
            /// <summary>保存 <c>low</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 low;
            /// <summary>保存 <c>high</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 high;
        };

        /// <summary>类型 <c>RegexCharClass</c>：职责与用法见下列公开成员。</summary>
        struct RegexCharClass
        {
            /// <summary>保存 <c>negated</c> 的状态；类型与取值范围见声明。</summary>
            bool negated;
            /// <summary>保存 <c>digit</c> 的状态；类型与取值范围见声明。</summary>
            bool digit;
            /// <summary>保存 <c>word</c> 的状态；类型与取值范围见声明。</summary>
            bool word;
            /// <summary>保存 <c>space</c> 的状态；类型与取值范围见声明。</summary>
            bool space;
            /// <summary>保存 <c>ranges</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<RegexRange> ranges;
        };

        /// <summary>UTF-8 -&gt; 码点数组；byteOffsets 末尾多一项表示总字节数</summary>
        inline void DecodeUtf8(const String& text,
                               Collections::List<UInt32>& codePoints,
                               Collections::List<SizeType>& byteOffsets)
        {
            codePoints.Clear();
            codePoints.Reserve(text.Length());
            byteOffsets.Clear();
            byteOffsets.Reserve(text.Length());

            const Byte* bytes = reinterpret_cast<const Byte*>(text.Data());
            SizeType length = text.Length();
            SizeType index = 0;

            while (index < length)
            {
                byteOffsets.PushBack(index);
                UInt32 codePoint = 0;
                Byte first = bytes[index];

                if (first < 0x80)
                {
                    codePoint = first;
                    index += 1;
                }
                else if ((first & 0xE0) == 0xC0 && index + 1 < length)
                {
                    codePoint = ((first & 0x1Fu) << 6) | (bytes[index + 1] & 0x3Fu);
                    index += 2;
                }
                else if ((first & 0xF0) == 0xE0 && index + 2 < length)
                {
                    codePoint = ((first & 0x0Fu) << 12) |
                                ((bytes[index + 1] & 0x3Fu) << 6) |
                                (bytes[index + 2] & 0x3Fu);
                    index += 3;
                }
                else if ((first & 0xF8) == 0xF0 && index + 3 < length)
                {
                    codePoint = ((first & 0x07u) << 18) |
                                ((bytes[index + 1] & 0x3Fu) << 12) |
                                ((bytes[index + 2] & 0x3Fu) << 6) |
                                (bytes[index + 3] & 0x3Fu);
                    index += 4;
                }
                else
                {
                    // 非法序列按单字节处理，保证不会越界或死循环
                    codePoint = first;
                    index += 1;
                }
                codePoints.PushBack(codePoint);
            }
            byteOffsets.PushBack(length);
        }

        /// <summary>ASCII 大小写折叠</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 FoldCase(UInt32 codePoint) noexcept
        {
            if (codePoint >= 'A' && codePoint <= 'Z')
            {
                return codePoint + ('a' - 'A');
            }
            return codePoint;
        }

        /// <summary>判断 <c>IsDigitCodePoint</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsDigitCodePoint(UInt32 codePoint) noexcept
        {
            return codePoint >= '0' && codePoint <= '9';
        }

        /// <summary>判断 <c>IsWordCodePoint</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsWordCodePoint(UInt32 codePoint) noexcept
        {
            return (codePoint >= '0' && codePoint <= '9') ||
                   (codePoint >= 'a' && codePoint <= 'z') ||
                   (codePoint >= 'A' && codePoint <= 'Z') ||
                   codePoint == '_' ||
                   codePoint >= 0x80;
        }

        /// <summary>判断 <c>IsSpaceCodePoint</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsSpaceCodePoint(UInt32 codePoint) noexcept
        {
            return codePoint == ' ' || codePoint == '\t' || codePoint == '\n' ||
                   codePoint == '\r' || codePoint == '\f' || codePoint == '\v';
        }

        /// <summary>执行 <c>ClassContains</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="charClass">其类型与用途由方法签名决定。</param>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool ClassContains(const RegexCharClass& charClass, UInt32 codePoint) noexcept
        {
            bool hit = false;
            if (charClass.digit && IsDigitCodePoint(codePoint)) { hit = true; }
            if (!hit && charClass.word && IsWordCodePoint(codePoint)) { hit = true; }
            if (!hit && charClass.space && IsSpaceCodePoint(codePoint)) { hit = true; }

            if (!hit)
            {
                for (SizeType i = 0; i < charClass.ranges.Count(); ++i)
                {
                    if (codePoint >= charClass.ranges[i].low && codePoint <= charClass.ranges[i].high)
                    {
                        hit = true;
                        break;
                    }
                }
            }
            return charClass.negated ? !hit : hit;
        }
    }  // namespace Implementation

    // ========================================================================
    //  Regex
    // ========================================================================
    /// <summary>类型 <c>Regex</c>：职责与用法见下列公开成员。</summary>
    class Regex
    {
    private:
        /// <summary>别名 <c>RegexOp</c>：等价于声明中的目标类型。</summary>
        using RegexOp = Implementation::RegexOp;
        /// <summary>别名 <c>Instruction</c>：等价于声明中的目标类型。</summary>
        using Instruction = Implementation::RegexInstruction;

        // 类型别名：类内同名成员函数会隐藏同名类型，内部一律用别名
        /// <summary>别名 <c>MatchResult</c>：等价于声明中的目标类型。</summary>
        using MatchResult = Match;
        /// <summary>别名 <c>GroupResult</c>：等价于声明中的目标类型。</summary>
        using GroupResult = Group;

        /// <summary>保存 <c>patternText</c> 的状态；类型与取值范围见声明。</summary>
        String patternText;
        /// <summary>保存 <c>options</c> 的状态；类型与取值范围见声明。</summary>
        RegexOptions options;
        /// <summary>保存 <c>program</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Instruction> program;
        /// <summary>保存 <c>classes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Implementation::RegexCharClass> classes;
        /// <summary>保存 <c>groupNames</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> groupNames;
        /// <summary>保存 <c>groupCount</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 groupCount;
        /// <summary>保存 <c>loopSlotCount</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 loopSlotCount;

        // 解析状态
        /// <summary>保存 <c>patternCodePoints</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<UInt32> patternCodePoints;
        /// <summary>保存 <c>parseIndex</c> 的状态；类型与取值范围见声明。</summary>
        SizeType parseIndex;
        /// <summary>保存 <c>ignoreCase</c> 的状态；类型与取值范围见声明。</summary>
        bool ignoreCase;
        /// <summary>保存 <c>multiline</c> 的状态；类型与取值范围见声明。</summary>
        bool multiline;
        /// <summary>保存 <c>singleline</c> 的状态；类型与取值范围见声明。</summary>
        bool singleline;
        /// <summary>保存 <c>explicitCapture</c> 的状态；类型与取值范围见声明。</summary>
        bool explicitCapture;

        // --------------------------------------------------------------------
        //  解析辅助
        // --------------------------------------------------------------------
        /// <summary>提供 <c>AtEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool AtEnd() const noexcept
        {
            return parseIndex >= patternCodePoints.Count();
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt32 Peek(SizeType offset = 0) const noexcept
        {
            SizeType index = parseIndex + offset;
            return index < patternCodePoints.Count() ? patternCodePoints[index] : 0;
        }

        /// <summary>提供 <c>Take</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Take() noexcept
        {
            return parseIndex < patternCodePoints.Count() ? patternCodePoints[parseIndex++] : 0;
        }

        /// <summary>提供 <c>Accept</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Accept(UInt32 codePoint) noexcept
        {
            if (Peek() == codePoint)
            {
                ++parseIndex;
                return true;
            }
            return false;
        }

        /// <summary>提供 <c>PositionText</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String PositionText() const
        {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%zu", static_cast<SizeType>(parseIndex));
            return String(buffer);
        }

        [[noreturn]] void Fail(const char* reason) const
        {
            Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(
                String("Invalid regular expression: ") + String(reason) +
                String(" (at position ") + PositionText() + String(")"));
        }

        /// <summary>提供 <c>Emit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="code">其类型与用途由方法签名决定。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UInt32 Emit(RegexOp code, UInt32 a = 0, UInt32 b = 0)
        {
            Instruction instruction;
            instruction.code = code;
            instruction.a = a;
            instruction.b = b;
            program.PushBack(instruction);
            return static_cast<UInt32>(program.Count() - 1);
        }

        /// <summary>提供 <c>Patch</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Patch(UInt32 index, UInt32 a, UInt32 b)
        {
            program[index].a = a;
            program[index].b = b;
        }

        /// <summary>提供 <c>CurrentPosition</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 CurrentPosition() const noexcept
        {
            return static_cast<UInt32>(program.Count());
        }

        // --------------------------------------------------------------------
        //  字符类
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="charClass">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AddRange(Implementation::RegexCharClass& charClass, UInt32 low, UInt32 high)
        {
            Implementation::RegexRange range;
            range.low = low;
            range.high = high;
            charClass.ranges.PushBack(range);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <param name="charClass">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ResetClass(Implementation::RegexCharClass& charClass)
        {
            charClass.negated = false;
            charClass.digit = false;
            charClass.word = false;
            charClass.space = false;
            charClass.ranges.Clear();
        }

        /// <summary>
        /// 解析转义序列（调用时反斜杠已被消费）
        /// isClassEscape 为 true 表示这是 \d / \w / \s 这类"类转义"，
        /// 结果已写入 charClass，返回值无意义。
        /// </summary>
        /// <param name="charClass">其类型与用途由方法签名决定。</param>
        /// <param name="isClassEscape">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UInt32 ParseEscape(Implementation::RegexCharClass& charClass, bool& isClassEscape)
        {
            isClassEscape = false;
            UInt32 character = Take();
            switch (character)
            {
            case 'd': isClassEscape = true; charClass.digit = true; return 0;
            case 'D': isClassEscape = true; charClass.digit = true; charClass.negated = !charClass.negated; return 0;
            case 'w': isClassEscape = true; charClass.word = true; return 0;
            case 'W': isClassEscape = true; charClass.word = true; charClass.negated = !charClass.negated; return 0;
            case 's': isClassEscape = true; charClass.space = true; return 0;
            case 'S': isClassEscape = true; charClass.space = true; charClass.negated = !charClass.negated; return 0;
            case 'n': return '\n';
            case 'r': return '\r';
            case 't': return '\t';
            case 'f': return '\f';
            case 'v': return '\v';
            case '0': return 0;
            case 'a': return 7;
            case 'e': return 27;
            case 'x':
            {
                UInt32 value = 0;
                for (int i = 0; i < 2 && !AtEnd(); ++i)
                {
                    UInt32 digit = Peek();
                    UInt32 contribution = 0;
                    if (digit >= '0' && digit <= '9') { contribution = digit - '0'; }
                    else if (digit >= 'a' && digit <= 'f') { contribution = digit - 'a' + 10; }
                    else if (digit >= 'A' && digit <= 'F') { contribution = digit - 'A' + 10; }
                    else { break; }
                    ++parseIndex;
                    value = value * 16 + contribution;
                }
                return value;
            }
            case 'u':
            {
                UInt32 value = 0;
                for (int i = 0; i < 4; ++i)
                {
                    if (AtEnd())
                    {
                        Fail("truncated \\u escape");
                    }
                    UInt32 digit = Take();
                    UInt32 contribution = 0;
                    if (digit >= '0' && digit <= '9') { contribution = digit - '0'; }
                    else if (digit >= 'a' && digit <= 'f') { contribution = digit - 'a' + 10; }
                    else if (digit >= 'A' && digit <= 'F') { contribution = digit - 'A' + 10; }
                    else { Fail("invalid \\u escape"); }
                    value = value * 16 + contribution;
                }
                return value;
            }
            default:
                // 其余标点按字面量处理（\\. \\* \\[ ...）
                return character;
            }
        }

        /// <summary>从输入构造或解析出 <c>ParseClass</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UInt32 ParseClass()
        {
            Implementation::RegexCharClass charClass;
            ResetClass(charClass);

            if (Accept('^'))
            {
                charClass.negated = true;
            }

            bool first = true;
            while (!AtEnd())
            {
                if (Peek() == ']' && !first)
                {
                    ++parseIndex;
                    break;
                }
                first = false;

                UInt32 low = 0;
                if (Peek() == '\\')
                {
                    ++parseIndex;
                    UInt32 marker = Peek();
                    if (marker == 'd' || marker == 'D' || marker == 'w' || marker == 'W' ||
                        marker == 's' || marker == 'S')
                    {
                        bool isClassEscape = false;
                        (void)ParseEscape(charClass, isClassEscape);
                        continue;
                    }
                    bool isClassEscape = false;
                    low = ParseEscape(charClass, isClassEscape);
                }
                else
                {
                    low = Take();
                }

                // 区间 a-z
                if (Peek() == '-' && Peek(1) != ']' && Peek(1) != 0)
                {
                    ++parseIndex;
                    UInt32 high = 0;
                    if (Peek() == '\\')
                    {
                        ++parseIndex;
                        bool isClassEscape = false;
                        high = ParseEscape(charClass, isClassEscape);
                    }
                    else
                    {
                        high = Take();
                    }
                    if (high < low)
                    {
                        Fail("character range is out of order");
                    }
                    AddRange(charClass, low, high);
                    if (ignoreCase && low >= 'a' && high <= 'z')
                    {
                        AddRange(charClass, low - 32, high - 32);
                    }
                }
                else
                {
                    AddRange(charClass, low, low);
                    if (ignoreCase)
                    {
                        if (low >= 'a' && low <= 'z')
                        {
                            AddRange(charClass, low - 32, low - 32);
                        }
                        else if (low >= 'A' && low <= 'Z')
                        {
                            AddRange(charClass, low + 32, low + 32);
                        }
                    }
                }
            }

            classes.PushBack(charClass);
            return static_cast<UInt32>(classes.Count() - 1);
        }

        // --------------------------------------------------------------------
        //  语法
        // --------------------------------------------------------------------
        /// <summary>在 index 处插入一条指令，并把其后所有跳转目标整体后移一位</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="instruction">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void InsertInstruction(SizeType index, Instruction instruction)
        {
            program.PushBack(instruction);                  // 先扩容
            for (SizeType i = program.Count() - 1; i > index; --i)
            {
                program[i] = program[i - 1];
            }
            program[index] = instruction;

            auto shift = [index](UInt32 target) -> UInt32
            {
                return target >= index ? target + 1 : target;
            };

            for (SizeType i = 0; i < program.Count(); ++i)
            {
                if (i == index)
                {
                    continue;
                }
                switch (program[i].code)
                {
                case RegexOp::Jump:
                case RegexOp::Look:
                    program[i].a = shift(program[i].a);
                    break;
                case RegexOp::Split:
                    program[i].a = shift(program[i].a);
                    program[i].b = shift(program[i].b);
                    break;
                case RegexOp::Progress:
                    program[i].b = shift(program[i].b);
                    break;
                default:
                    break;
                }
            }
        }

        /// <summary>从输入构造或解析出 <c>ParseAlternation</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ParseAlternation()
        {
            // 先按顺序发射第一个分支；只有真的遇到 '|' 时才补 Split。
            // 否则会凭空多出一条"匹配空串"的分支（\d 能匹配 "abc" 这种错误）。
            SizeType start = program.Count();
            ParseSequence();

            if (Peek() != '|')
            {
                return;
            }
            ++parseIndex;

            Instruction split;
            split.code = RegexOp::Split;
            split.a = static_cast<UInt32>(start) + 1;
            split.b = 0;
            InsertInstruction(start, split);

            UInt32 jump = Emit(RegexOp::Jump);
            UInt32 secondStart = CurrentPosition();
            program[start].b = secondStart;

            ParseAlternation();
            Patch(jump, CurrentPosition(), 0);
        }

        /// <summary>从输入构造或解析出 <c>ParseSequence</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ParseSequence()
        {
            while (!AtEnd() && Peek() != '|' && Peek() != ')')
            {
                // 原子起点：量词要把这一整段包起来
                SizeType atomStart = program.Count();
                bool quantifiable = true;

                if (Accept('('))
                {
                    ParseGroup();
                }
                else if (Accept('['))
                {
                    UInt32 classIndex = ParseClass();
                    Emit(RegexOp::Class, classIndex);
                }
                else if (Accept('.'))
                {
                    Emit(RegexOp::Any, singleline ? 1u : 0u);
                }
                else if (Accept('^'))
                {
                    Emit(multiline ? RegexOp::AssertBeginLine : RegexOp::AssertBegin);
                    quantifiable = false;
                }
                else if (Accept('$'))
                {
                    Emit(multiline ? RegexOp::AssertEndLine : RegexOp::AssertEnd);
                    quantifiable = false;
                }
                else if (Peek() == '\\')
                {
                    ++parseIndex;
                    ParseBackslash();
                }
                else if (Peek() == '*' || Peek() == '+' || Peek() == '?')
                {
                    Fail("quantifier without preceding expression");
                }
                else if (Peek() == '{' && program.IsEmpty())
                {
                    Fail("quantifier without preceding expression");
                }
                else
                {
                    UInt32 literal = Take();
                    Emit(RegexOp::Char, literal);
                }

                if (quantifiable)
                {
                    ParseQuantifier(atomStart);
                }
            }
        }

        void ParseBackslash()
        {
            UInt32 marker = Peek();
            switch (marker)
            {
            case 'A':
                ++parseIndex;
                Emit(RegexOp::AssertBegin);
                return;
            case 'z':
            case 'Z':
                ++parseIndex;
                Emit(RegexOp::AssertEnd);
                return;
            case 'b':
                ++parseIndex;
                Emit(RegexOp::AssertWordBoundary);
                return;
            case 'B':
                ++parseIndex;
                Emit(RegexOp::AssertNotWordBoundary);
                return;
            case 'k':
                if (Peek(1) == '<')
                {
                    parseIndex += 2;
                    StringBuilder builder;
                    while (!AtEnd() && Peek() != '>')
                    {
                        builder.Append(static_cast<char>(Take()));
                    }
                    Accept('>');
                    Emit(RegexOp::Backref, ResolveGroupNumber(builder.ToString()));
                    return;
                }
                break;
            default:
                break;
            }

            if (marker >= '1' && marker <= '9')
            {
                UInt32 groupNumber = 0;
                while (Peek() >= '0' && Peek() <= '9')
                {
                    groupNumber = groupNumber * 10 + (Take() - '0');
                }
                if (groupNumber == 0 || groupNumber >= groupCount)
                {
                    Fail("backreference to undefined group");
                }
                Emit(RegexOp::Backref, groupNumber);
                return;
            }

            Implementation::RegexCharClass dummy;
            ResetClass(dummy);
            bool isClassEscape = false;
            UInt32 literal = ParseEscape(dummy, isClassEscape);
            if (isClassEscape)
            {
                classes.PushBack(dummy);
                Emit(RegexOp::Class, static_cast<UInt32>(classes.Count() - 1));
            }
            else
            {
                Emit(RegexOp::Char, literal);
            }
        }

        UInt32 ResolveGroupNumber(const String& name)
        {
            for (SizeType i = 0; i < groupNames.Count(); ++i)
            {
                if (groupNames[i] == name)
                {
                    return static_cast<UInt32>(i);
                }
            }
            Fail("backreference to undefined group name");
        }

        void ParseGroup()
        {
            bool capturing = true;
            bool lookahead = false;
            bool lookbehind = false;
            bool negative = false;
            String name;

            if (Accept('?'))
            {
                if (Accept(':'))
                {
                    capturing = false;
                }
                else if (Accept('='))
                {
                    capturing = false;
                    lookahead = true;
                }
                else if (Accept('!'))
                {
                    capturing = false;
                    lookahead = true;
                    negative = true;
                }
                else if (Peek() == '<')
                {
                    ++parseIndex;
                    if (Accept('='))
                    {
                        capturing = false;
                        lookbehind = true;
                    }
                    else if (Accept('!'))
                    {
                        capturing = false;
                        lookbehind = true;
                        negative = true;
                    }
                    else
                    {
                        StringBuilder builder;
                        while (!AtEnd() && Peek() != '>')
                        {
                            builder.Append(static_cast<char>(Take()));
                        }
                        Accept('>');
                        name = builder.ToString();
                        if (name.IsEmpty())
                        {
                            Fail("empty group name");
                        }
                    }
                }
                else if (Accept('\''))
                {
                    StringBuilder builder;
                    while (!AtEnd() && Peek() != '\'')
                    {
                        builder.Append(static_cast<char>(Take()));
                    }
                    Accept('\'');
                    name = builder.ToString();
                }
                else if (Peek() == 'i' || Peek() == 'm' || Peek() == 's' || Peek() == 'x' || Peek() == '-')
                {
                    // 内联选项：(?i) (?im) (?-i)，作用于其后的模式
                    bool enabling = true;
                    while (!AtEnd() && Peek() != ')')
                    {
                        UInt32 flag = Take();
                        if (flag == '-') { enabling = false; continue; }
                        if (flag == 'i') { ignoreCase = enabling; }
                        else if (flag == 'm') { multiline = enabling; }
                        else if (flag == 's') { singleline = enabling; }
                        else if (flag == 'x') { /* 忽略空白：暂不支持 */ }
                        else { Fail("unknown inline option"); }
                    }
                    Accept(')');
                    return;
                }
                else
                {
                    Fail("unsupported group construct");
                }
            }

            if (lookahead || lookbehind)
            {
                UInt32 look = Emit(RegexOp::Look);
                UInt32 flags = (negative ? 1u : 0u) | (lookbehind ? 2u : 0u);
                ParseAlternation();
                if (!Accept(')'))
                {
                    Fail("missing ')'");
                }
                Patch(look, CurrentPosition(), flags);
                return;
            }

            // 显式捕获模式下只有具名分组才捕获
            const bool actuallyCapture = capturing && (!explicitCapture || !name.IsEmpty());

            UInt32 groupIndex = 0;
            if (actuallyCapture)
            {
                groupIndex = groupCount;
                ++groupCount;
                groupNames.PushBack(name.IsEmpty() ? NumberToName(groupIndex) : name);
                Emit(RegexOp::Save, groupIndex * 2);
            }

            ParseAlternation();
            if (!Accept(')'))
            {
                Fail("missing ')'");
            }

            if (actuallyCapture)
            {
                Emit(RegexOp::Save, groupIndex * 2 + 1);
            }
        }

        [[nodiscard]] static String NumberToName(UInt32 number)
        {
            char buffer[16];
            std::snprintf(buffer, sizeof(buffer), "%u", number);
            return String(buffer);
        }

        void ParseQuantifier(SizeType atomStart)
        {
            if (AtEnd())
            {
                return;
            }

            UInt32 minimum = 0;
            UInt32 maximum = 0;
            UInt32 marker = Peek();

            if (marker == '*')
            {
                ++parseIndex;
                minimum = 0;
                maximum = 0xFFFFFFFFu;
            }
            else if (marker == '+')
            {
                ++parseIndex;
                minimum = 1;
                maximum = 0xFFFFFFFFu;
            }
            else if (marker == '?')
            {
                ++parseIndex;
                minimum = 0;
                maximum = 1;
            }
            else if (marker == '{')
            {
                SizeType saved = parseIndex;
                ++parseIndex;
                UInt32 low = 0;
                UInt32 high = 0;
                bool parsed = false;

                if (Peek() >= '0' && Peek() <= '9')
                {
                    while (Peek() >= '0' && Peek() <= '9')
                    {
                        low = low * 10 + (Take() - '0');
                    }
                    if (Accept(','))
                    {
                        if (Peek() >= '0' && Peek() <= '9')
                        {
                            high = 0;
                            while (Peek() >= '0' && Peek() <= '9')
                            {
                                high = high * 10 + (Take() - '0');
                            }
                        }
                        else
                        {
                            high = 0xFFFFFFFFu;
                        }
                    }
                    else
                    {
                        high = low;
                    }
                    parsed = Accept('}');
                }

                if (!parsed)
                {
                    parseIndex = saved;   // 不是量词，退回去当字面量 '{'
                    return;
                }
                minimum = low;
                maximum = high;
            }
            else
            {
                return;
            }

            bool lazy = Accept('?');
            ApplyQuantifier(minimum, maximum, lazy, atomStart);
        }

        /// <summary>把量词作用到 [atomStart, program.Count()) 这一段</summary>
        /// <param name="minimum">其类型与用途由方法签名决定。</param>
        /// <param name="maximum">其类型与用途由方法签名决定。</param>
        /// <param name="lazy">其类型与用途由方法签名决定。</param>
        /// <param name="atomStart">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ApplyQuantifier(UInt32 minimum, UInt32 maximum, bool lazy, SizeType atomStart)
        {
            SizeType bodyEnd = program.Count();
            if (atomStart >= bodyEnd)
            {
                Fail("quantifier without expression");
            }

            // 先把原子段拷贝出来，后面可能要多份发射
            Collections::List<Instruction> body;
            body.ResizeUninitialized(bodyEnd - atomStart);
            for (SizeType i = 0; i < body.Count(); ++i)
            {
                body[i] = program[atomStart + i];
            }

            /// <summary>在新位置重新发射原子段，并把段内跳转目标整体平移</summary>
            auto emitBody = [&]()
            {
                UInt32 label = CurrentPosition();
                Int64 delta = static_cast<Int64>(label) - static_cast<Int64>(atomStart);
                for (SizeType i = 0; i < body.Count(); ++i)
                {
                    Instruction instruction = body[i];
                    switch (instruction.code)
                    {
                    case RegexOp::Jump:
                    case RegexOp::Look:
                        instruction.a = static_cast<UInt32>(static_cast<Int64>(instruction.a) + delta);
                        break;
                    case RegexOp::Split:
                        instruction.a = static_cast<UInt32>(static_cast<Int64>(instruction.a) + delta);
                        instruction.b = static_cast<UInt32>(static_cast<Int64>(instruction.b) + delta);
                        break;
                    case RegexOp::Progress:
                        instruction.b = static_cast<UInt32>(static_cast<Int64>(instruction.b) + delta);
                        break;
                    default:
                        break;
                    }
                    program.PushBack(instruction);
                }
            };

            // ----------------------------------------------------------------
            //  无上界量词（* / + / {n,}）统一按"先重复 n 次，再套一个星号循环"生成
            //
            //      loop:  Split(body, exit)        ← 每次迭代都会经过这里，
            //      body:  <body>                     这样"少匹配一次"的回溯点
            //             Progress(→exit)             才会随位置推进不断出现
            //             Jump(loop)
            //      exit:
            //
            //  一开始把 Jump 指向 body 而不是 loop 是个隐蔽的坑：只有第一次
            //  进了 Split，后续迭代没有新的回溯点，`^[a-z]{2,}$` 这类模式
            //  会整体匹配失败（无法回退到"少吞一个字符"的分支）。
            // ----------------------------------------------------------------
            if (maximum == 0xFFFFFFFFu)
            {
                program.Resize(atomStart);

                for (UInt32 i = 0; i < minimum; ++i)
                {
                    emitBody();
                }

                UInt32 slot = loopSlotCount++;
                UInt32 split = Emit(RegexOp::Split);
                UInt32 bodyLabel = CurrentPosition();
                emitBody();
                UInt32 progress = Emit(RegexOp::Progress, slot, 0);
                Emit(RegexOp::Jump, split);
                UInt32 exit = CurrentPosition();
                program[progress].b = exit;

                if (lazy)
                {
                    Patch(split, exit, bodyLabel);
                }
                else
                {
                    Patch(split, bodyLabel, exit);
                }
                return;
            }

            // 有界量词：展开（上限保护）
            if (maximum > 1000)
            {
                Fail("bounded quantifier is too large");
            }

            program.Resize(atomStart);

            for (UInt32 i = 0; i < minimum; ++i)
            {
                emitBody();
            }

            Collections::List<UInt32> splitSites;
            for (UInt32 i = minimum; i < maximum; ++i)
            {
                UInt32 split = Emit(RegexOp::Split);
                splitSites.PushBack(split);
                UInt32 bodyLabel = CurrentPosition();
                emitBody();
                if (lazy)
                {
                    Patch(split, CurrentPosition(), bodyLabel);
                }
            }

            UInt32 exit = CurrentPosition();
            if (!lazy)
            {
                for (SizeType i = 0; i < splitSites.Count(); ++i)
                {
                    program[splitSites[i]].b = exit;
                }
            }
        }

        // --------------------------------------------------------------------
        //  虚拟机
        // --------------------------------------------------------------------
        /// <summary>类型 <c>Frame</c>：职责与用法见下列公开成员。</summary>
        struct Frame
        {
            /// <summary>保存 <c>pc</c> 的状态；类型与取值范围见声明。</summary>
            SizeType pc;
            /// <summary>保存 <c>position</c> 的状态；类型与取值范围见声明。</summary>
            SizeType position;
            /// <summary>保存 <c>captures</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<SizeType> captures;
            /// <summary>保存 <c>loopPositions</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<SizeType> loopPositions;
        };

        [[nodiscard]] bool Execute(const Collections::List<UInt32>& codePoints,
                                   SizeType startPc,
                                   SizeType startPosition,
                                   SizeType stopPc,
                                   Collections::List<SizeType>& captures,
                                   Collections::List<SizeType>& loopPositions,
                                   SizeType* finalPosition = nullptr) const
        {
            Collections::List<Frame> stack;
            Frame initial;
            initial.pc = startPc;
            initial.position = startPosition;
            initial.captures = captures;
            initial.loopPositions = loopPositions;
            stack.PushBack(std::move(initial));

            const SizeType count = codePoints.Count();
            const SizeType captureSlots = captures.Count();

            while (!stack.IsEmpty())
            {
                Frame frame = std::move(stack.Back());
                stack.PopBack();

                SizeType pc = frame.pc;
                SizeType position = frame.position;
                bool failed = false;

                while (!failed)
                {
                    if (pc == stopPc)
                    {
                        captures = std::move(frame.captures);
                        loopPositions = std::move(frame.loopPositions);
                        if (finalPosition != nullptr)
                        {
                            *finalPosition = position;
                        }
                        return true;
                    }
                    if (pc >= program.Count())
                    {
                        failed = true;
                        break;
                    }

                    const Instruction instruction = program[pc];
                    switch (instruction.code)
                    {
                    case RegexOp::Char:
                    {
                        if (position < count)
                        {
                            UInt32 actual = codePoints[position];
                            UInt32 expected = instruction.a;
                            if (ignoreCase)
                            {
                                actual = Implementation::FoldCase(actual);
                                expected = Implementation::FoldCase(expected);
                            }
                            if (actual == expected)
                            {
                                ++position;
                                ++pc;
                                break;
                            }
                        }
                        failed = true;
                        break;
                    }
                    case RegexOp::Any:
                    {
                        if (position < count)
                        {
                            if (codePoints[position] != '\n' || instruction.a != 0)
                            {
                                ++position;
                                ++pc;
                                break;
                            }
                        }
                        failed = true;
                        break;
                    }
                    case RegexOp::Class:
                    {
                        if (position < count)
                        {
                            UInt32 actual = codePoints[position];
                            const Implementation::RegexCharClass& charClass = classes[instruction.a];
                            bool hit = Implementation::ClassContains(charClass, actual);
                            if (!hit && ignoreCase)
                            {
                                hit = Implementation::ClassContains(charClass, Implementation::FoldCase(actual));
                            }
                            if (hit)
                            {
                                ++position;
                                ++pc;
                                break;
                            }
                        }
                        failed = true;
                        break;
                    }
                    case RegexOp::Split:
                    {
                        Frame alternative;
                        alternative.pc = instruction.b;
                        alternative.position = position;
                        alternative.captures = frame.captures;
                        alternative.loopPositions = frame.loopPositions;
                        stack.PushBack(std::move(alternative));
                        pc = instruction.a;
                        break;
                    }
                    case RegexOp::Jump:
                    {
                        pc = instruction.a;
                        break;
                    }
                    case RegexOp::Save:
                    {
                        if (instruction.a < captureSlots)
                        {
                            frame.captures[instruction.a] = position;
                        }
                        ++pc;
                        break;
                    }
                    case RegexOp::AssertBegin:
                    {
                        if (position != 0) { failed = true; break; }
                        ++pc;
                        break;
                    }
                    case RegexOp::AssertEnd:
                    {
                        if (position != count) { failed = true; break; }
                        ++pc;
                        break;
                    }
                    case RegexOp::AssertBeginLine:
                    {
                        if (position != 0 && codePoints[position - 1] != '\n') { failed = true; break; }
                        ++pc;
                        break;
                    }
                    case RegexOp::AssertEndLine:
                    {
                        bool atEnd = position == count;
                        bool beforeFinalNewline = position + 1 == count && codePoints[position] == '\n';
                        if (!atEnd && !beforeFinalNewline && codePoints[position] != '\n')
                        {
                            failed = true;
                            break;
                        }
                        ++pc;
                        break;
                    }
                    case RegexOp::AssertWordBoundary:
                    case RegexOp::AssertNotWordBoundary:
                    {
                        bool leftWord = position > 0 && Implementation::IsWordCodePoint(codePoints[position - 1]);
                        bool rightWord = position < count && Implementation::IsWordCodePoint(codePoints[position]);
                        bool boundary = leftWord != rightWord;
                        if (boundary != (instruction.code == RegexOp::AssertWordBoundary))
                        {
                            failed = true;
                            break;
                        }
                        ++pc;
                        break;
                    }
                    case RegexOp::Backref:
                    {
                        SizeType slot = static_cast<SizeType>(instruction.a) * 2;
                        SizeType start = frame.captures[slot];
                        SizeType end = frame.captures[slot + 1];
                        if (start == InvalidIndex || end == InvalidIndex || end < start)
                        {
                            failed = true;
                            break;
                        }
                        SizeType length = end - start;
                        if (position + length > count)
                        {
                            failed = true;
                            break;
                        }
                        bool same = true;
                        for (SizeType i = 0; i < length; ++i)
                        {
                            UInt32 left = codePoints[start + i];
                            UInt32 right = codePoints[position + i];
                            if (ignoreCase)
                            {
                                left = Implementation::FoldCase(left);
                                right = Implementation::FoldCase(right);
                            }
                            if (left != right)
                            {
                                same = false;
                                break;
                            }
                        }
                        if (!same)
                        {
                            failed = true;
                            break;
                        }
                        position += length;
                        ++pc;
                        break;
                    }
                    case RegexOp::Look:
                    {
                        const bool negative = (instruction.b & 1u) != 0;
                        const bool behind = (instruction.b & 2u) != 0;
                        const SizeType subStop = instruction.a;

                        Collections::List<SizeType> probeCaptures = frame.captures;
                        Collections::List<SizeType> probeLoops = frame.loopPositions;
                        bool matched = false;

                        if (behind)
                        {
                            // 后视：从更早的位置起跑，要求恰好结束在当前这一格
                            for (SizeType start = 0; start <= position && !matched; ++start)
                            {
                                Collections::List<SizeType> attemptCaptures = frame.captures;
                                Collections::List<SizeType> attemptLoops = frame.loopPositions;
                                SizeType endPosition = InvalidIndex;
                                if (Execute(codePoints, pc + 1, start, subStop, attemptCaptures,
                                            attemptLoops, &endPosition) &&
                                    endPosition == position)
                                {
                                    matched = true;
                                    probeCaptures = std::move(attemptCaptures);
                                    probeLoops = std::move(attemptLoops);
                                }
                            }
                        }
                        else
                        {
                            matched = Execute(codePoints, pc + 1, position, subStop, probeCaptures, probeLoops);
                        }

                        if (matched == negative)
                        {
                            failed = true;
                            break;
                        }
                        if (matched)
                        {
                            frame.captures = std::move(probeCaptures);
                            frame.loopPositions = std::move(probeLoops);
                        }
                        pc = subStop;
                        break;
                    }
                    case RegexOp::Progress:
                    {
                        // 语义：本轮位置没前进就跳到出口（b），否则记录下来继续
                        SizeType slot = instruction.a;
                        if (frame.loopPositions[slot] == position)
                        {
                            pc = instruction.b;
                            break;
                        }
                        frame.loopPositions[slot] = position;
                        ++pc;
                        break;
                    }
                    case RegexOp::Match:
                    {
                        captures = std::move(frame.captures);
                        loopPositions = std::move(frame.loopPositions);
                        return true;
                    }
                    default:
                        failed = true;
                        break;
                    }
                }
            }
            return false;
        }

        /// <summary>在指定码点位置尝试匹配；失败返回 false</summary>
        [[nodiscard]] bool TryMatchAt(const Collections::List<UInt32>& codePoints,
                                      SizeType position,
                                      Collections::List<SizeType>& captures) const
        {
            // List::Resize 缩小时保留容量，所以「缩到 0 再长回去」不会重新分配；
            // 直接 Resize 到目标尺寸再整体写值，省掉一次 DestroyRange。
            const SizeType captureSlots = static_cast<SizeType>(groupCount) * 2;
            captures.ResizeUninitialized(captureSlots);
            for (SizeType i = 0; i < captureSlots; ++i)
            {
                captures[i] = InvalidIndex;
            }

            // loopPositions 是每「尝试起点」都要重建的局部量。它也走
            // List 的容量复用，但尺寸很小（正则里环的数量通常个位数），
            // 这里不引入成员状态：保持函数可重入比省一次小分配更重要。
            Collections::List<SizeType> loopPositions;
            loopPositions.ResizeUninitialized(loopSlotCount);
            for (SizeType i = 0; i < loopSlotCount; ++i)
            {
                loopPositions[i] = InvalidIndex;
            }

            SizeType stopPc = program.Count() - 1;   // 最后一条是 Match
            SizeType endPosition = InvalidIndex;
            if (!Execute(codePoints, 0, position, stopPc, captures, loopPositions, &endPosition))
            {
                return false;
            }

            // 0 号组代表整体匹配，没有对应的 Save 指令，这里手工填入
            captures[0] = position;
            captures[1] = endPosition;
            return true;
        }

        /// <summary>构造 Match：码点下标 -&gt; 字节偏移</summary>
        [[nodiscard]] MatchResult BuildMatch(const String& input,
                                             const Collections::List<SizeType>& byteOffsets,
                                             const Collections::List<SizeType>& captures) const
        {
            Collections::List<GroupResult> groups;
            groups.Resize(groupNames.Count());

            for (SizeType i = 0; i < groupNames.Count(); ++i)
            {
                SizeType startCodePoint = captures[i * 2];
                SizeType endCodePoint = captures[i * 2 + 1];
                if (startCodePoint == InvalidIndex || endCodePoint == InvalidIndex ||
                    endCodePoint < startCodePoint)
                {
                    groups[i] = GroupResult(String(), 0, InvalidIndex);
                    continue;
                }
                SizeType startByte = byteOffsets[startCodePoint];
                SizeType endByte = byteOffsets[endCodePoint];
                groups[i] = GroupResult(input.SubString(startByte, endByte - startByte),
                                        startByte, endByte - startByte);
            }

            SizeType matchStart = byteOffsets[captures[0]];
            // 先落到具名局部变量再传参：临时 String 与 List 的求值顺序
            // 在 C++ 里未规定，拆开后不再依赖编译器的选择。
            String matchedText = input.SubString(matchStart, groups[0].Length());
            Collections::List<String> namesCopy = groupNames;
            return MatchResult(std::move(matchedText), matchStart, std::move(groups), std::move(namesCopy));
        }

        /// <summary>从 startCodePoint 开始找下一个匹配；成功时填入 matchEnd（码点下标）</summary>
        [[nodiscard]] bool FindNext(const Collections::List<UInt32>& codePoints,
                                    SizeType startCodePoint,
                                    Collections::List<SizeType>& captures) const
        {
            for (SizeType position = startCodePoint; position <= codePoints.Count(); ++position)
            {
                if (TryMatchAt(codePoints, position, captures))
                {
                    return true;
                }
            }
            return false;
        }

    public:
        /// <summary>构造 <c>Regex</c>：按参数初始化实例。</summary>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="regexOptions">输入参数 <c>regexOptions</c>。</param>
        explicit Regex(const String& pattern, RegexOptions regexOptions = RegexOptions::None)
            : patternText(pattern)
            , options(regexOptions)
            , groupCount(1)          // 0 号组代表整体匹配
            , loopSlotCount(1)       // 0 号槽位留给"未使用"
            , parseIndex(0)
        {
            ignoreCase = RegexOptionsExtensions::HasOption(options, RegexOptions::IgnoreCase);
            multiline = RegexOptionsExtensions::HasOption(options, RegexOptions::Multiline);
            singleline = RegexOptionsExtensions::HasOption(options, RegexOptions::Singleline);
            explicitCapture = RegexOptionsExtensions::HasOption(options, RegexOptions::ExplicitCapture);

            Collections::List<SizeType> byteOffsets;
            Implementation::DecodeUtf8(pattern, patternCodePoints, byteOffsets);

            groupNames.PushBack(String("0"));

            ParseAlternation();
            if (!AtEnd())
            {
                Fail("unexpected ')'");
            }
            Emit(RegexOp::Match);
        }

        /// <summary>函数 <c>Pattern</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const String& Pattern() const noexcept
        {
            return patternText;
        }

        /// <summary>函数 <c>Options</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] RegexOptions Options() const noexcept
        {
            return options;
        }

        /// <summary>函数 <c>GroupCount</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType GroupCount() const noexcept
        {
            return groupCount;
        }

        // --------------------------------------------------------------------
        //  匹配
        // --------------------------------------------------------------------
        /// <summary>从 startAt（字节偏移）开始找第一个匹配</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="startAt">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] MatchResult Match(const String& input, SizeType startAt = 0) const
        {
            Collections::List<UInt32> codePoints;
            Collections::List<SizeType> byteOffsets;
            Implementation::DecodeUtf8(input, codePoints, byteOffsets);

            SizeType begin = 0;
            while (begin < byteOffsets.Count() && byteOffsets[begin] < startAt)
            {
                ++begin;
            }

            Collections::List<SizeType> captures;
            if (!FindNext(codePoints, begin, captures))
            {
                return MatchResult();
            }
            MatchResult result = BuildMatch(input, byteOffsets, captures);
            return result;
        }

        /// <summary>函数 <c>IsMatch</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="startAt">输入参数 <c>startAt</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsMatch(const String& input, SizeType startAt = 0) const
        {
            Collections::List<UInt32> codePoints;
            Collections::List<SizeType> byteOffsets;
            Implementation::DecodeUtf8(input, codePoints, byteOffsets);

            SizeType begin = 0;
            while (begin < byteOffsets.Count() && byteOffsets[begin] < startAt)
            {
                ++begin;
            }
            Collections::List<SizeType> captures;
            return FindNext(codePoints, begin, captures);
        }

        /// <summary>全部匹配（不重叠；空匹配会强制前进一个码点）</summary>
        /// <param name="input">输入数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<MatchResult> Matches(const String& input) const
        {
            Collections::List<MatchResult> results;
            Collections::List<UInt32> codePoints;
            Collections::List<SizeType> byteOffsets;
            Implementation::DecodeUtf8(input, codePoints, byteOffsets);

            SizeType searchStart = 0;
            while (searchStart <= codePoints.Count())
            {
                Collections::List<SizeType> captures;
                if (!FindNext(codePoints, searchStart, captures))
                {
                    break;
                }
                SizeType matchStart = captures[0];
                SizeType matchEnd = captures[1];
                results.PushBack(BuildMatch(input, byteOffsets, captures));
                searchStart = (matchEnd <= matchStart) ? matchStart + 1 : matchEnd;
            }
            return results;
        }

        // --------------------------------------------------------------------
        //  替换
        // --------------------------------------------------------------------
        /// <summary>函数 <c>Replace</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="replacement">输入参数 <c>replacement</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] String Replace(const String& input, const String& replacement) const
        {
            StringBuilder builder;
            Collections::List<UInt32> codePoints;
            Collections::List<SizeType> byteOffsets;
            Implementation::DecodeUtf8(input, codePoints, byteOffsets);

            SizeType searchStart = 0;
            SizeType lastByte = 0;

            while (searchStart <= codePoints.Count())
            {
                Collections::List<SizeType> captures;
                if (!FindNext(codePoints, searchStart, captures))
                {
                    break;
                }
                SizeType matchStart = captures[0];
                SizeType matchEnd = captures[1];

                MatchResult match = BuildMatch(input, byteOffsets, captures);
                builder.Append(input.Data() + lastByte, match.Index() - lastByte);
                AppendReplacement(builder, match, replacement);
                lastByte = match.Index() + match.Length();

                searchStart = (matchEnd <= matchStart) ? matchStart + 1 : matchEnd;
            }

            if (lastByte < input.Length())
            {
                builder.Append(input.Data() + lastByte, input.Length() - lastByte);
            }
            return builder.ToStringMove();
        }

        /// <summary>展开替换串中的 $1 / ${name} / $&amp; / $$</summary>
        static void AppendReplacement(StringBuilder& builder, const MatchResult& match,
                                      const String& replacement)
        {
            SizeType index = 0;
            while (index < replacement.Length())
            {
                char current = replacement[index];
                if (current != '$' || index + 1 >= replacement.Length())
                {
                    builder.Append(current);
                    ++index;
                    continue;
                }

                char next = replacement[index + 1];
                if (next == '$')
                {
                    builder.Append('$');
                    index += 2;
                }
                else if (next == '&')
                {
                    builder.Append(match.Groups(0).Value());
                    index += 2;
                }
                else if (next >= '0' && next <= '9')
                {
                    SizeType groupIndex = static_cast<SizeType>(next - '0');
                    if (groupIndex < match.GroupCount())
                    {
                        builder.Append(match.Groups(groupIndex).Value());
                    }
                    index += 2;
                }
                else if (next == '{')
                {
                    SizeType end = index + 2;
                    while (end < replacement.Length() && replacement[end] != '}')
                    {
                        ++end;
                    }
                    if (end < replacement.Length())
                    {
                        String name = replacement.SubString(index + 2, end - index - 2);
                        if (match.HasGroup(name.CStr()))
                        {
                            builder.Append(match.Groups(name.CStr()).Value());
                        }
                        index = end + 1;
                    }
                    else
                    {
                        builder.Append(current);
                        ++index;
                    }
                }
                else
                {
                    builder.Append(current);
                    ++index;
                }
            }
        }

        // --------------------------------------------------------------------
        //  拆分
        // --------------------------------------------------------------------
        /// <summary>函数 <c>Split</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Collections::List<String> Split(const String& input) const
        {
            Collections::List<String> parts;
            Collections::List<UInt32> codePoints;
            Collections::List<SizeType> byteOffsets;
            Implementation::DecodeUtf8(input, codePoints, byteOffsets);

            SizeType searchStart = 0;
            SizeType lastByte = 0;

            while (searchStart <= codePoints.Count())
            {
                Collections::List<SizeType> captures;
                if (!FindNext(codePoints, searchStart, captures))
                {
                    break;
                }
                SizeType matchStart = captures[0];
                SizeType matchEnd = captures[1];

                SizeType startByte = byteOffsets[matchStart];
                SizeType endByte = byteOffsets[matchEnd];
                parts.PushBack(input.SubString(lastByte, startByte - lastByte));
                lastByte = endByte;

                searchStart = (matchEnd <= matchStart) ? matchStart + 1 : matchEnd;
            }
            parts.PushBack(input.SubString(lastByte, input.Length() - lastByte));
            return parts;
        }

        // --------------------------------------------------------------------
        //  静态便捷方法
        // --------------------------------------------------------------------
        /// <summary>函数 <c>IsMatch</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="regexOptions">输入参数 <c>regexOptions</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool IsMatch(const String& input, const String& pattern,
                                          RegexOptions regexOptions = RegexOptions::None)
        {
            return Regex(pattern, regexOptions).IsMatch(input);
        }

        /// <summary>函数 <c>Match</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="regexOptions">输入参数 <c>regexOptions</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static MatchResult Match(const String& input, const String& pattern,
                                               RegexOptions regexOptions = RegexOptions::None)
        {
            return Regex(pattern, regexOptions).Match(input);
        }

        /// <summary>函数 <c>Matches</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="regexOptions">输入参数 <c>regexOptions</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<MatchResult> Matches(const String& input, const String& pattern,
                                                                   RegexOptions regexOptions = RegexOptions::None)
        {
            return Regex(pattern, regexOptions).Matches(input);
        }

        /// <summary>函数 <c>Replace</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="replacement">输入参数 <c>replacement</c>。</param>
        /// <param name="regexOptions">输入参数 <c>regexOptions</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static String Replace(const String& input, const String& pattern,
                                            const String& replacement,
                                            RegexOptions regexOptions = RegexOptions::None)
        {
            return Regex(pattern, regexOptions).Replace(input, replacement);
        }

        /// <summary>函数 <c>Split</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="regexOptions">输入参数 <c>regexOptions</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<String> Split(const String& input, const String& pattern,
                                                            RegexOptions regexOptions = RegexOptions::None)
        {
            return Regex(pattern, regexOptions).Split(input);
        }

        /// <summary>把文本中的正则元字符全部转义</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Escape(const String& text)
        {
            static const char* metacharacters = "\\*+?|{}[]()^$.#";
            StringBuilder builder;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char character = text[i];
                bool needsEscape = false;
                for (const char* cursor = metacharacters; *cursor != '\0'; ++cursor)
                {
                    if (*cursor == character)
                    {
                        needsEscape = true;
                        break;
                    }
                }
                if (needsEscape)
                {
                    builder.Append('\\');
                }
                builder.Append(character);
            }
            return builder.ToStringMove();
        }

        /// <summary>反转义：把 "\x" 还原成 "x"</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Unescape(const String& text)
        {
            StringBuilder builder;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '\\' && i + 1 < text.Length())
                {
                    builder.Append(text[i + 1]);
                    ++i;
                }
                else
                {
                    builder.Append(text[i]);
                }
            }
            return builder.ToStringMove();
        }
    };
}  // namespace ASL::Text
