#pragma once

// ============================================================================
//  ASL/Serialization/Utf8JsonReader.h
//  流式 UTF-8 JSON 读取器（对应 System.Text.Json.Utf8JsonReader）
//
//  和 JsonValue::TryParse 是什么关系
//  --------------------------------------------------------------------------
//  JsonValue 是 DOM：一次解析把整棵树建在内存里，读大文件（几十 MB 的日志、
//  OpenAPI 文档）时峰值内存是文件的好几倍，而且一个字段都不用时也得全建。
//
//  Utf8JsonReader 是 token 级的：调一次 Read() 前进一个 token，只记录"当前
//  token 在输入里的区间"，不分配、不建树。用法：
//
//      Utf8JsonReader reader(jsonText);
//      while (reader.Read())
//      {
//          if (reader.TokenType() == JsonTokenType::PropertyName &&
//              reader.GetString() == "id")
//          {
//              reader.Read();
//              Int64 id = 0;
//              if (!reader.TryGetInt64(id)) { ... }
//          }
//      }
//      if (reader.HasError()) { ... reader.ErrorMessage() ... }
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 零拷贝：字符串 / 数字只记区间，GetString() 才解转义；没有转义的字符串
//    直接按原区间构造（一次拷贝，没有解码循环）。
//  * 状态机只有"栈 + 三个标志"：栈记录容器类型，expectName 表示对象里正等
//    属性名，expectValue 表示刚读完属性名正等冒号和值，afterValue 表示
//    "刚读完一个值，该来逗号或闭合符了"。逗号本身不产生 token，语法错误
//    在产生 token 的那一刻就报出来。
//    冒号特意留到下一次 Read() 才消费：如果在读完 PropertyName 时就把
//    position 推过冒号，ValueSpan() 会把冒号算进属性名的原文区间。
//  * 严格按 RFC 8259 校验：数字不允许前导零、必须校验指数；字符串不允许
//    未转义控制字符；\uXXXX 必须成对处理代理项；输入必须是合法 UTF-8。
//  * 出错不抛异常：Read() 返回 false，ErrorMessage() / ErrorOffset() 给出
//    原因和字节偏移。这样解析失败可以走正常控制流。
//  * 注释（CommentHandling）：默认 Disallow；Skip 时把 /* */ 与 // 当空白
//    跳过（部分配置文件会带注释）。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Text/UnicodeString.h"
#include "JsonDocument.h"   // JsonCommentHandling（与 JsonDocument 共用一套枚举）

#include <charconv>
#include <cstdio>
#include <cstring>

namespace ASL::Serialization
{
    /// <summary>token 类型（与 .NET 的 JsonTokenType 对齐）</summary>
    enum class JsonTokenType : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>StartObject</c>。</summary>
        StartObject = 1,
        /// <summary>枚举值 <c>EndObject</c>。</summary>
        EndObject = 2,
        /// <summary>枚举值 <c>StartArray</c>。</summary>
        StartArray = 3,
        /// <summary>枚举值 <c>EndArray</c>。</summary>
        EndArray = 4,
        /// <summary>枚举值 <c>PropertyName</c>。</summary>
        PropertyName = 5,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 6,
        /// <summary>枚举值 <c>Number</c>。</summary>
        Number = 7,
        /// <summary>枚举值 <c>True</c>。</summary>
        True = 8,
        /// <summary>枚举值 <c>False</c>。</summary>
        False = 9,
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 10
    };

    // JsonCommentHandling（Disallow / Skip / Allow）定义在 JsonDocument.h，
    // 与 JsonDocument 共用。本读取器实现了 Disallow 与 Skip；
    // Allow 目前按 Skip 处理（跳过但不产生 Comment token）。

    /// <summary>类型 <c>JsonReaderOptions</c>：职责与用法见下列公开成员。</summary>
    struct JsonReaderOptions
    {
        /// <summary>保存 <c>CommentHandling</c> 的状态；类型与取值范围见声明。</summary>
        JsonCommentHandling CommentHandling = JsonCommentHandling::Disallow;
        /// <summary>保存 <c>AllowTrailingCommas</c> 的状态；类型与取值范围见声明。</summary>
        bool AllowTrailingCommas = false;
        /// <summary>嵌套深度上限：防止恶意的 "[[[[..." 把栈撑爆（.NET 默认 64）</summary>
        SizeType MaxDepth = 64;
    };

    /// <summary>类型 <c>Utf8JsonReader</c>：职责与用法见下列公开成员。</summary>
    class Utf8JsonReader
    {
    public:
        /// <summary>构造 <c>Utf8JsonReader</c>：按参数初始化实例。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="length">输入参数 <c>length</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        Utf8JsonReader(const Byte* data, SizeType length,
                       JsonReaderOptions options = JsonReaderOptions())
            : data(data)
            , length(length)
            , options(options)
        {
            stack.Reserve(8);
        }

        /// <summary>
        /// 从 UTF-8 字符串构造（String / U8String 就是 UTF-8 字节串）
        ///
        /// 这里刻意**持有一份 String**，而不是只记 text.Data() 裸指针：
        /// 调用方很自然地会写 `Utf8JsonReader reader(writer.ToText())` 或
        /// `Utf8JsonReader reader(String("..."))`，源是临时量，分号之后缓冲
        /// 就失效了，后面每次 Read 都是 use-after-free（而且低优化级别下
        /// 常常"看起来正常"，极难查）。String 是引用计数缓冲，拷贝一次只是
        /// 一次原子增引用，不复制字符。
        /// 已有稳定缓冲、想完全零拷贝时用上面的 (Byte*, SizeType) 构造。
        /// </summary>
        explicit Utf8JsonReader(const String& text,
                               JsonReaderOptions options = JsonReaderOptions())
            : ownedText(text)
            , data(reinterpret_cast<const Byte*>(ownedText.Data()))
            , length(ownedText.Length())
            , options(options)
        {
            stack.Reserve(8);
        }

        /// <summary>复用同一个读取器解析下一份文档</summary>
        /// <param name="newData">其类型与用途由方法签名决定。</param>
        /// <param name="newLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(const Byte* newData, SizeType newLength) noexcept
        {
            data = newData;
            length = newLength;
            position = 0;
            tokenType = JsonTokenType::None;
            tokenStart = 0;
            valueStart = 0;
            valueLength = 0;
            valueIsInteger = false;
            hasEscapes = false;
            escapeCount = 0;
            depth = 0;
            tokenDepth = 0;
            stack.Clear();
            expectName = false;
            expectValue = false;
            afterValue = false;
            finished = false;
            errorMessage = String();
            errorOffset = 0;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset(const String& text) noexcept
        {
            ownedText = text;                 // 先续住缓冲，再让 data 指向它
            Reset(reinterpret_cast<const Byte*>(ownedText.Data()), ownedText.Length());
        }

        // --------------------------------------------------------------------
        //  推进
        // --------------------------------------------------------------------

        /// <summary>前进一个 token。返回 false 表示已到末尾**或**出错（用 HasError 区分）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Read()
        {
            if (HasError() || finished)
            {
                return false;
            }

            SkipWhitespaceAndComments();
            if (HasError())
            {
                return false;
            }

            // 顶层只能有一个值：读完它之后再有任何非空白内容都是错误
            if (depth == 0 && afterValue)
            {
                if (position < length)
                {
                    return Fail("unexpected content after the top-level value");
                }
                finished = true;
                return false;
            }

            if (afterValue)
            {
                // 容器内读完一个值：该来 ',' 或闭合符了
                const Byte separator = Peek();
                if (separator == ',')
                {
                    ++position;
                    afterValue = false;
                    expectName = IsInObject();
                    SkipWhitespaceAndComments();
                    if (HasError())
                    {
                        return false;
                    }
                    if (IsClosingBracket(Peek()))
                    {
                        if (!options.AllowTrailingCommas)
                        {
                            return Fail("trailing comma is not allowed");
                        }
                        tokenDepth = depth;
                        return CloseContainer(Peek());
                    }
                }
                else if (separator == '}' || separator == ']')
                {
                    tokenDepth = depth;
                    return CloseContainer(separator);
                }
                else
                {
                    return Fail("expected ',' or a closing bracket");
                }
            }

            if (position >= length)
            {
                return Fail("unexpected end of input");
            }

            // 对象里刚读完属性名：这里才消费冒号。既挡住 {"a" 1} 这种缺冒号
            // 的输入，又不让 PropertyName 的 ValueSpan 把冒号吞进去。
            if (expectValue)
            {
                if (data[position] != ':')
                {
                    return Fail("expected ':' after property name");
                }
                ++position;
                SkipWhitespaceAndComments();
                if (HasError())
                {
                    return false;
                }
                if (position >= length)
                {
                    return Fail("unexpected end of input");
                }
                expectValue = false;
            }

            /// <summary>保存 <c>current</c> 的状态；类型与取值范围见声明。</summary>
            const Byte current = data[position];

            // 对象里正等属性名
            if (IsInObject() && expectName)
            {
                if (current == '}')
                {
                    tokenDepth = depth;
                    return CloseContainer(current);
                }
                if (current != '"')
                {
                    return Fail("expected a property name");
                }
                if (!ScanString())
                {
                    return false;
                }
                tokenStart = valueStart - 1;   // 指回开头的引号
                tokenType = JsonTokenType::PropertyName;
                tokenDepth = depth;
                expectName = false;
                expectValue = true;
                afterValue = false;
                return true;
            }

            tokenDepth = depth;
            return ReadValue(current);
        }

        /// <summary>跳过当前值（含它的整个子树）。当前 token 不是容器时什么都不做。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Skip()
        {
            if (HasError() || tokenType == JsonTokenType::None)
            {
                return false;
            }
            if (tokenType != JsonTokenType::StartObject && tokenType != JsonTokenType::StartArray)
            {
                return true;
            }

            const SizeType targetDepth = depth - 1;
            while (depth > targetDepth)
            {
                if (!Read())
                {
                    return false;
                }
            }
            return true;
        }

        // --------------------------------------------------------------------
        //  当前 token 信息
        // --------------------------------------------------------------------

        /// <summary>函数 <c>TokenType</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] JsonTokenType TokenType() const noexcept
        {
            return tokenType;
        }

        /// <summary>token 在输入里的起始字节偏移（字符串/属性名从引号算起）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType TokenStartIndex() const noexcept
        {
            return tokenStart;
        }

        /// <summary>已经消费的字节数（token 之后的空白不算）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType BytesConsumed() const noexcept
        {
            return position;
        }

        /// <summary>当前 token 所在深度（StartObject 之后为 1；EndObject 仍是该容器深度）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType CurrentDepth() const noexcept
        {
            return tokenDepth;
        }

        /// <summary>token 是否带可读值（PropertyName / String / Number / True / False / Null）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HasValue() const noexcept
        {
            switch (tokenType)
            {
            case JsonTokenType::PropertyName:
            case JsonTokenType::String:
            case JsonTokenType::Number:
            case JsonTokenType::True:
            case JsonTokenType::False:
            case JsonTokenType::Null:
                return true;
            default:
                return false;
            }
        }

        /// <summary>
        /// 原始字节区间：字符串包含引号与转义序列，数字/字面量是原文。
        /// 与 .NET 一样是"输入里的原文"，不做反转义。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Span<const Byte> ValueSpan() const noexcept
        {
            if (tokenType == JsonTokenType::None)
            {
                return Collections::Span<const Byte>();
            }
            const SizeType start = (data == nullptr) ? 0 : tokenStart;
            const SizeType count = (position > start) ? (position - start) : 0;
            return Collections::Span<const Byte>(data + start, count);
        }

        // --------------------------------------------------------------------
        //  取值
        // --------------------------------------------------------------------

        /// <summary>
        /// 解转义后的字符串（UTF-8）。
        /// 对 PropertyName / String / Number 有效；其它 token 返回空串。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetString() const
        {
            if (tokenType != JsonTokenType::String &&
                tokenType != JsonTokenType::PropertyName &&
                tokenType != JsonTokenType::Number)
            {
                return String();
            }

            // 没有转义序列：原文就是结果，一次拷贝即可
            if (tokenType == JsonTokenType::Number || !hasEscapes)
            {
                return String(reinterpret_cast<const char*>(data + valueStart), valueLength);
            }

            // 转义密集（或字符串短）时 memchr 的逐段调用不划算，走逐字节路径。
            // 输出直接写进一次 Resize 出来的 String 缓冲：转义解码只会变短，
            // valueLength 就是安全上界，省掉 List<Byte> 的逐字节容量检查与
            // 最后那次整段拷贝。
            if (valueLength < 64 || escapeCount * 16 >= valueLength)
            {
                String dense;
                dense.ResizeUninitialized(valueLength);
                char* output = dense.MutableData();
                SizeType written = 0;
                SizeType index = valueStart;
                const SizeType end = valueStart + valueLength;
                while (index < end)
                {
                    const Byte current = data[index];
                    if (current != '\\')
                    {
                        output[written++] = static_cast<char>(current);
                        ++index;
                        continue;
                    }
                    const Byte escape = data[index + 1];
                    index += 2;
                    switch (escape)
                    {
                    case '"': output[written++] = '"'; break;
                    case '\\': output[written++] = '\\'; break;
                    case '/': output[written++] = '/'; break;
                    case 'b': output[written++] = '\b'; break;
                    case 'f': output[written++] = '\f'; break;
                    case 'n': output[written++] = '\n'; break;
                    case 'r': output[written++] = '\r'; break;
                    case 't': output[written++] = '\t'; break;
                    case 'u':
                    {
                        UInt32 codePoint = ReadHex4(index);
                        index += 4;
                        if (codePoint >= 0xD800 && codePoint <= 0xDBFF)
                        {
                            const UInt32 low = ReadHex4(index + 2);
                            index += 6;
                            codePoint = 0x10000u + ((codePoint - 0xD800u) << 10)
                                + (low - 0xDC00u);
                        }
                        // 每个 \uXXXX 至少占 6 字节原文，4 字节落点一定在
                        // valueLength 之内（非 BMP 代理对占 12 字节，更宽裕）。
                        written += Unicode::EncodeCodePoint(
                            codePoint, reinterpret_cast<Byte*>(output + written));
                        break;
                    }
                    default:
                        break;
                    }
                }
                dense.Resize(written);
                return dense;
            }

            // 转义稀疏：两次 memchr 之间是连续原文，整段 Append。
            String decoded;
            decoded.Reserve(valueLength);

            SizeType index = valueStart;
            const SizeType end = valueStart + valueLength;
            while (index < end)
            {
                const void* found = std::memchr(data + index, '\\', end - index);
                const SizeType escapeAt = (found == nullptr)
                    ? end
                    : static_cast<SizeType>(static_cast<const Byte*>(found) - data);
                if (escapeAt > index)
                {
                    decoded.Append(reinterpret_cast<const char*>(data + index),
                                   escapeAt - index);
                }
                if (escapeAt >= end) { break; }

                const Byte escape = data[escapeAt + 1];
                index = escapeAt + 2;
                switch (escape)
                {
                case '"': decoded.PushBack('"'); break;
                case '\\': decoded.PushBack('\\'); break;
                case '/': decoded.PushBack('/'); break;
                case 'b': decoded.PushBack('\b'); break;
                case 'f': decoded.PushBack('\f'); break;
                case 'n': decoded.PushBack('\n'); break;
                case 'r': decoded.PushBack('\r'); break;
                case 't': decoded.PushBack('\t'); break;
                case 'u':
                {
                    UInt32 codePoint = ReadHex4(index);
                    index += 4;
                    if (codePoint >= 0xD800 && codePoint <= 0xDBFF)
                    {
                        // ScanString 已经保证后面是 "\uDCxx"
                        const UInt32 low = ReadHex4(index + 2);
                        index += 6;
                        codePoint = 0x10000u + ((codePoint - 0xD800u) << 10)
                            + (low - 0xDC00u);
                    }

                    Byte encoded[4] = {};
                    const SizeType written = Unicode::EncodeCodePoint<Byte>(codePoint, encoded);
                    decoded.Append(reinterpret_cast<const char*>(encoded), written);
                    break;
                }
                default:
                    break;   // ScanString 已排除非法转义
                }
            }

            return decoded;
        }

        /// <summary>函数 <c>TryGetInt32</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetInt32(Int32& value) const noexcept
        {
            Int64 wide = 0;
            if (!TryGetInt64(wide))
            {
                return false;
            }
            if (wide < -2147483648LL || wide > 2147483647LL)
            {
                return false;
            }
            value = static_cast<Int32>(wide);
            return true;
        }

        /// <summary>函数 <c>TryGetInt64</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetInt64(Int64& value) const noexcept
        {
            if (tokenType != JsonTokenType::Number || !valueIsInteger)
            {
                return false;
            }
            const char* first = reinterpret_cast<const char*>(data + valueStart);
            const char* last = first + valueLength;
            Int64 parsed = 0;
            const std::from_chars_result result = std::from_chars(first, last, parsed);
            if (result.ec != std::errc() || result.ptr != last)
            {
                return false;
            }
            value = parsed;
            return true;
        }

        /// <summary>函数 <c>TryGetUInt64</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetUInt64(UInt64& value) const noexcept
        {
            if (tokenType != JsonTokenType::Number || !valueIsInteger)
            {
                return false;
            }
            const char* first = reinterpret_cast<const char*>(data + valueStart);
            const char* last = first + valueLength;
            if (first != last && *first == '-')
            {
                return false;
            }
            UInt64 parsed = 0;
            const std::from_chars_result result = std::from_chars(first, last, parsed);
            if (result.ec != std::errc() || result.ptr != last)
            {
                return false;
            }
            value = parsed;
            return true;
        }

        /// <summary>函数 <c>TryGetDouble</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetDouble(double& value) const noexcept
        {
            if (tokenType != JsonTokenType::Number)
            {
                return false;
            }
            const char* first = reinterpret_cast<const char*>(data + valueStart);
            const char* last = first + valueLength;
            double parsed = 0;
            const std::from_chars_result result = std::from_chars(first, last, parsed);
            if (result.ec != std::errc() || result.ptr != last)
            {
                return false;
            }
            value = parsed;
            return true;
        }

        /// <summary>函数 <c>GetBoolean</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool GetBoolean() const noexcept
        {
            return tokenType == JsonTokenType::True;
        }

        /// <summary>
        /// 当前 token 是不是 null（比 GetString().IsEmpty() 可靠：
        /// 空字符串 "" 与 null 是两回事）
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsNull() const noexcept
        {
            return tokenType == JsonTokenType::Null;
        }

        // --------------------------------------------------------------------
        //  错误
        // --------------------------------------------------------------------

        /// <summary>函数 <c>HasError</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool HasError() const noexcept
        {
            return !errorMessage.IsEmpty();
        }

        /// <summary>函数 <c>ErrorMessage</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] String ErrorMessage() const
        {
            return errorMessage;
        }

        /// <summary>函数 <c>ErrorOffset</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType ErrorOffset() const noexcept
        {
            return errorOffset;
        }

    private:
        // 声明顺序要紧：data 的初始化依赖 ownedText 已经就绪
        String ownedText;       // 从 String 构造时保活的缓冲（引用计数，非拷贝）
        const Byte* data;
        SizeType length;
        SizeType position = 0;

        JsonTokenType tokenType = JsonTokenType::None;
        SizeType tokenStart = 0;
        SizeType escapeCount = 0;       // 当前字符串里的转义个数（选择解码路径）
        SizeType valueStart = 0;        // 字符串：引号之后；数字/字面量：token 起点
        SizeType valueLength = 0;
        bool valueIsInteger = false;
        bool hasEscapes = false;

        SizeType depth = 0;
        SizeType tokenDepth = 0;
        Collections::List<bool> stack;   // true = object，false = array
        bool expectName = false;
        bool expectValue = false;
        bool afterValue = false;
        bool finished = false;

        JsonReaderOptions options;
        String errorMessage;
        SizeType errorOffset = 0;

        // --------------------------------------------------------------------
        //  基础设施
        // --------------------------------------------------------------------

        [[nodiscard]] Byte Peek() const noexcept
        {
            return position < length ? data[position] : static_cast<Byte>(0);
        }

        [[nodiscard]] bool IsInObject() const noexcept
        {
            return !stack.IsEmpty() && stack[stack.Count() - 1];
        }

        [[nodiscard]] bool IsClosingBracket(Byte value) const noexcept
        {
            return value == '}' || value == ']';
        }

        bool Fail(const char* message)
        {
            if (errorMessage.IsEmpty())
            {
                StringBuilder builder;
                builder.Append(message);
                builder.Append(" at offset ");
                builder.Append(static_cast<Int64>(position));
                errorMessage = builder.ToString();
                errorOffset = position;
            }
            return false;
        }

        void SkipWhitespaceAndComments()
        {
            while (position < length)
            {
                const Byte current = data[position];
                if (current == ' ' || current == '\t' || current == '\n' || current == '\r')
                {
                    ++position;
                    continue;
                }

                if (current != '/')
                {
                    return;
                }

                if (options.CommentHandling == JsonCommentHandling::Disallow)
                {
                    return;   // 交给 ReadValue 报"unexpected character"
                }

                if (position + 1 >= length)
                {
                    Fail("unterminated comment");
                    return;
                }

                if (data[position + 1] == '/')
                {
                    position += 2;
                    while (position < length && data[position] != '\n')
                    {
                        ++position;
                    }
                    continue;
                }

                if (data[position + 1] == '*')
                {
                    position += 2;
                    bool closed = false;
                    while (position + 1 < length)
                    {
                        if (data[position] == '*' && data[position + 1] == '/')
                        {
                            position += 2;
                            closed = true;
                            break;
                        }
                        ++position;
                    }
                    if (!closed)
                    {
                        Fail("unterminated block comment");
                        return;
                    }
                    continue;
                }

                Fail("invalid comment");
                return;
            }
        }

        [[nodiscard]] bool CloseContainer(Byte closing)
        {
            if (stack.IsEmpty())
            {
                return Fail("unexpected closing bracket");
            }
            const bool isObject = stack[stack.Count() - 1];
            if (isObject != (closing == '}'))
            {
                return Fail("mismatched closing bracket");
            }

            ++position;
            stack.PopBack();
            --depth;
            tokenType = isObject ? JsonTokenType::EndObject : JsonTokenType::EndArray;
            afterValue = true;      // 闭合容器本身就是父容器眼里的"一个值"
            expectName = false;
            expectValue = false;
            return true;
        }

        [[nodiscard]] bool ReadValue(Byte current)
        {
            tokenStart = position;
            switch (current)
            {
            case '{':
                if (depth >= options.MaxDepth)
                {
                    return Fail("nesting is too deep");
                }
                ++position;
                stack.PushBack(true);
                ++depth;
                tokenDepth = depth;        // .NET 语义：Start 与 End 都报容器深度
                expectName = true;
                expectValue = false;
                afterValue = false;
                tokenType = JsonTokenType::StartObject;
                return true;

            case '[':
                if (depth >= options.MaxDepth)
                {
                    return Fail("nesting is too deep");
                }
                ++position;
                stack.PushBack(false);
                ++depth;
                tokenDepth = depth;
                expectName = false;
                expectValue = false;
                afterValue = false;
                tokenType = JsonTokenType::StartArray;
                return true;

            case ']':
                if (stack.IsEmpty() || IsInObject())
                {
                    return Fail("unexpected ']'");
                }
                return CloseContainer(current);

            case '}':
                if (stack.IsEmpty() || !IsInObject())
                {
                    return Fail("unexpected '}'");
                }
                if (!expectName)
                {
                    // 刚读完属性名、还没读值就想关对象
                    return Fail("property without a value");
                }
                return CloseContainer(current);

            case '"':
                if (!ScanString())
                {
                    return false;
                }
                tokenType = JsonTokenType::String;
                afterValue = true;
                expectName = false;
                return true;

            case 't':
                if (!MatchLiteral("true", 4))
                {
                    return false;
                }
                tokenType = JsonTokenType::True;
                afterValue = true;
                expectName = false;
                return true;

            case 'f':
                if (!MatchLiteral("false", 5))
                {
                    return false;
                }
                tokenType = JsonTokenType::False;
                afterValue = true;
                expectName = false;
                return true;

            case 'n':
                if (!MatchLiteral("null", 4))
                {
                    return false;
                }
                tokenType = JsonTokenType::Null;
                afterValue = true;
                expectName = false;
                return true;

            default:
                if (current == '-' || (current >= '0' && current <= '9'))
                {
                    return ReadNumber();
                }
                return Fail("unexpected character");
            }
        }

        [[nodiscard]] bool MatchLiteral(const char* literal, SizeType count)
        {
            if (position + count > length)
            {
                return Fail("truncated literal");
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[position + i] != static_cast<Byte>(literal[i]))
                {
                    return Fail("invalid literal");
                }
            }
            position += count;
            valueStart = tokenStart;
            valueLength = count;
            return true;
        }

        [[nodiscard]] bool ReadNumber()
        {
            const SizeType start = position;

            if (Peek() == '-')
            {
                ++position;
            }
            if (position >= length)
            {
                return Fail("invalid number");
            }

            const Byte leading = data[position];
            if (leading == '0')
            {
                ++position;
            }
            else if (leading >= '1' && leading <= '9')
            {
                while (position < length && IsDigit(data[position]))
                {
                    ++position;
                }
            }
            else
            {
                return Fail("invalid number");
            }

            valueIsInteger = true;

            if (position < length && data[position] == '.')
            {
                valueIsInteger = false;
                ++position;
                if (position >= length || !IsDigit(data[position]))
                {
                    return Fail("invalid fractional part");
                }
                while (position < length && IsDigit(data[position]))
                {
                    ++position;
                }
            }

            if (position < length && (data[position] == 'e' || data[position] == 'E'))
            {
                valueIsInteger = false;
                ++position;
                if (position < length && (data[position] == '+' || data[position] == '-'))
                {
                    ++position;
                }
                if (position >= length || !IsDigit(data[position]))
                {
                    return Fail("invalid exponent");
                }
                while (position < length && IsDigit(data[position]))
                {
                    ++position;
                }
            }

            tokenStart = start;
            valueStart = start;
            valueLength = position - start;
            tokenType = JsonTokenType::Number;
            afterValue = true;
            expectName = false;
            return true;
        }

        /// <summary>
        /// 扫描一个字符串 token：position 指向开头引号，成功时停在结尾引号之后。
        /// valueStart / valueLength 记录引号内的原文区间。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ScanString()
        {
            ++position;            // 跳过开头引号
            valueStart = position;
            hasEscapes = false;
            escapeCount = 0;

            while (position < length)
            {
                const Byte current = data[position];

                if (current == '"')
                {
                    valueLength = position - valueStart;
                    ++position;
                    return true;
                }

                if (current == '\\')
                {
                    hasEscapes = true;
                    ++escapeCount;
                    ++position;
                    if (position >= length)
                    {
                        return Fail("unterminated escape sequence");
                    }
                    const Byte escape = data[position++];
                    switch (escape)
                    {
                    case '"':
                    case '\\':
                    case '/':
                    case 'b':
                    case 'f':
                    case 'n':
                    case 'r':
                    case 't':
                        break;
                    case 'u':
                        if (!ScanUnicodeEscape())
                        {
                            return false;
                        }
                        break;
                    default:
                        return Fail("invalid escape sequence");
                    }
                    continue;
                }

                if (current < 0x20)
                {
                    return Fail("unescaped control character in string");
                }

                if (current < 0x80)
                {
                    ++position;
                    continue;
                }

                const SizeType consumed = ValidateUtf8(data + position, length - position);
                if (consumed == 0)
                {
                    return Fail("invalid UTF-8 sequence");
                }
                position += consumed;
            }

            return Fail("unterminated string");
        }

        /// <summary>校验并跳过 \uXXXX（含代理对配对）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ScanUnicodeEscape()
        {
            UInt32 codePoint = 0;
            if (!ScanHex4(codePoint))
            {
                return false;
            }

            if (codePoint >= 0xDC00 && codePoint <= 0xDFFF)
            {
                return Fail("unexpected low surrogate in \\u escape");
            }

            if (codePoint >= 0xD800 && codePoint <= 0xDBFF)
            {
                if (position + 1 >= length || data[position] != '\\' || data[position + 1] != 'u')
                {
                    return Fail("missing low surrogate after high surrogate");
                }
                position += 2;
                UInt32 low = 0;
                if (!ScanHex4(low))
                {
                    return false;
                }
                if (low < 0xDC00 || low > 0xDFFF)
                {
                    return Fail("invalid low surrogate");
                }
            }
            return true;
        }

        [[nodiscard]] bool ScanHex4(UInt32& value)
        {
            UInt32 result = 0;
            for (int i = 0; i < 4; ++i)
            {
                if (position >= length)
                {
                    return Fail("incomplete \\u escape");
                }
                const int digit = HexDigit(data[position]);
                if (digit < 0)
                {
                    return Fail("invalid \\u escape");
                }
                result = (result << 4) | static_cast<UInt32>(digit);
                ++position;
            }
            value = result;
            return true;
        }

        /// <summary>从合法输入里读取 4 位十六进制（GetString 用；ScanString 已校验过）</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 ReadHex4(SizeType index) const noexcept
        {
            UInt32 result = 0;
            for (SizeType i = 0; i < 4; ++i)
            {
                result = (result << 4) | static_cast<UInt32>(HexDigit(data[index + i]));
            }
            return result;
        }

        [[nodiscard]] static bool IsDigit(Byte value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        [[nodiscard]] static int HexDigit(Byte value) noexcept
        {
            if (value >= '0' && value <= '9') return value - '0';
            if (value >= 'a' && value <= 'f') return value - 'a' + 10;
            if (value >= 'A' && value <= 'F') return value - 'A' + 10;
            return -1;
        }

        /// <summary>
        /// 严格的 UTF-8 序列校验（返回字节数，0 表示非法）。
        /// 与 Unicode::DecodeCodePoint 的宽容口径不同：这里拒绝 overlong、
        /// 代理项和超范围码点，因为 JSON 输入不该有"尽力修复"的余地。
        /// </summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="available">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType ValidateUtf8(const Byte* source, SizeType available) noexcept
        {
            const Byte lead = source[0];
            if (lead < 0x80)
            {
                return 1;
            }

            SizeType needed = 0;
            UInt32 minimum = 0;
            UInt32 codePoint = 0;
            if ((lead & 0xE0) == 0xC0)
            {
                needed = 2;
                minimum = 0x80;
                codePoint = lead & 0x1Fu;
            }
            else if ((lead & 0xF0) == 0xE0)
            {
                needed = 3;
                minimum = 0x800;
                codePoint = lead & 0x0Fu;
            }
            else if ((lead & 0xF8) == 0xF0)
            {
                needed = 4;
                minimum = 0x10000;
                codePoint = lead & 0x07u;
            }
            else
            {
                return 0;
            }

            if (available < needed)
            {
                return 0;
            }

            for (SizeType i = 1; i < needed; ++i)
            {
                const Byte continuation = source[i];
                if ((continuation & 0xC0) != 0x80)
                {
                    return 0;
                }
                codePoint = (codePoint << 6) | (continuation & 0x3Fu);
            }

            if (codePoint < minimum || codePoint > 0x10FFFF)
            {
                return 0;
            }
            if (codePoint >= 0xD800 && codePoint <= 0xDFFF)
            {
                return 0;
            }
            return needed;
        }
    };
}  // namespace ASL::Serialization
