#pragma once

// ============================================================================
//  ASL/Serialization/Utf8JsonWriter.h
//  流式 UTF-8 JSON 写出器（对应 System.Text.Json.Utf8JsonWriter）
//
//  和已有的 JsonValue / JsonSerializer 是什么关系
//  --------------------------------------------------------------------------
//  JsonValue 是 DOM：先把整棵树建在内存里，最后 toString。适合"读一份配置
//  改几个字段再写回去"，但写大对象（几万行的报表、日志聚合）时，中间那棵树
//  纯属浪费——峰值内存是输出的好几倍。
//
//  这个类是流式的：调一次 WriteString 就往缓冲里压一段字节，不建树。用法：
//
//      Utf8JsonWriter writer(true);          // true = 缩进
//      writer.WriteStartObject();
//      writer.WriteString("name", String("xcl"));
//      writer.WriteNumber("version", 3);
//      writer.WriteString(L"标题", L"中文也能直接写");   // 非 char 自动转 UTF-8
//      writer.WriteStartArray("tags");
//      writer.WriteString(String("cpp"));
//      writer.WriteEndArray();
//      writer.WriteEndObject();
//      String json = writer.ToText();
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 状态只有一个 scope 栈 + 一个 pendingName 标志：逗号、换行、缩进全由它们
//    推出来，所以不存在"忘了写逗号"或"多写一个逗号"的中间状态；
//  * 数值格式与 DOM 版保持一致（整数用 %lld，浮点 %.17g 保证无损往返，
//    NaN / Infinity 写 null —— JSON 没有这两个字面量）；
//  * 字符串只做 JSON 必需的转义（" \ 和 < 0x20 的控制字符），非 ASCII 原样
//    输出 UTF-8 字节，不转 \uXXXX（那是 JSON 允许的可选形式，转了体积翻三倍）；
//  * 可以直接写进 IO::Stream（Flush 时落盘），也可以纯内存（ToText）。
// ============================================================================

#include "../Buffers/Text/Base64.h"
#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../IO/Stream.h"
#include "../Text/UnicodeString.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace ASL::Serialization
{
    /// <summary>类型 <c>Utf8JsonWriter</c>：职责与用法见下列公开成员。</summary>
    class Utf8JsonWriter
    {
    public:
        /// <summary>纯内存模式：结果用 ToText() / WrittenBytes() 取</summary>
        /// <param name="indented">是否美化输出；<c>true</c> 时每个值前插入换行与 2×depth 个空格，默认 <c>false</c> 输出紧凑形式。</param>
        /// <remarks>写入过程始终校验状态机（属性名须在对象内、每个名后须跟值、闭合符须匹配），违例抛 <c>InvalidOperationException</c>。与 .NET 的 <c>JsonWriterOptions.SkipValidation</c> 不同，这里没有关闭校验的开关：跳过校验虽能减少分支、略微提升吞吐，代价是可能静默产出非法 JSON 且错误延后到消费端才暴露。</remarks>
        explicit Utf8JsonWriter(bool indented = false)
            : destination(nullptr)
            , writeIndented(indented)
        {}

        /// <summary>流模式：Flush() 把缓冲写进流</summary>
        /// <param name="output">目标流，以引用保存，须在写出器使用期间保持有效；<c>Flush</c> 成功后缓冲被清空。</param>
        /// <param name="indented">是否美化输出；仅影响换行与缩进字节，不改变 JSON 语义。</param>
        /// <remarks>与纯内存模式共用同一状态机和校验规则；未调用 <c>Flush</c> 前数据仅在内存缓冲中。</remarks>
        explicit Utf8JsonWriter(IO::Stream& output, bool indented = false)
            : destination(&output)
            , writeIndented(indented)
        {}

        // --------------------------------------------------------------------
        //  容器
        // --------------------------------------------------------------------

        /// <summary>开始对象作用域：先处理值前分隔再写 <c>{</c> 并入栈，随后用 <c>WritePropertyName</c> 写字段。</summary>
        /// <remarks>对象内不允许直接写值，否则 <c>BeforeValue</c> 抛异常；必须用 <c>WriteEndObject</c> 闭合。</remarks>
        void WriteStartObject()
        {
            BeforeValue();
            WriteByte('{');
            PushScope(true);
        }

        /// <summary>函数 <c>WriteEndObject</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void WriteEndObject()
        {
            CloseScope(true, '}');
        }

        /// <summary>开始数组作用域：先处理值前分隔再写 <c>[</c> 并入栈，数组内可直接连续写值。</summary>
        /// <remarks>数组元素由逗号分隔，逗号由 <c>BeforeValue</c> 依据 <c>itemCount</c> 自动插入；须用 <c>WriteEndArray</c> 闭合。</remarks>
        void WriteStartArray()
        {
            BeforeValue();
            WriteByte('[');
            PushScope(false);
        }

        /// <summary>闭合当前数组作用域：校验栈顶确为数组且无挂起属性名，按需缩进后写 <c>]</c> 出栈。</summary>
        /// <remarks>作用域类型不匹配或存在未写值的属性名时抛 <c>InvalidOperationException</c>。</remarks>
        void WriteEndArray()
        {
            CloseScope(false, ']');
        }

        /// <summary>先写属性名再开始对象，等价于依次调用 <c>WritePropertyName(name)</c> 与 <c>WriteStartObject()</c>。</summary>
        /// <param name="name">属性名，仅可在对象作用域内写；按 JSON 规则转义，重复名不去重。</param>
        void WriteStartObject(const String& name)
        {
            WritePropertyName(name);
            WriteStartObject();
        }

        /// <summary>先写属性名再开始数组，等价于依次调用 <c>WritePropertyName(name)</c> 与 <c>WriteStartArray()</c>。</summary>
        /// <param name="name">属性名，仅可在对象作用域内写；按 JSON 规则转义。</param>
        void WriteStartArray(const String& name)
        {
            WritePropertyName(name);
            WriteStartArray();
        }

        /// <summary>
        /// 写属性名；下一个值会直接跟在这个冒号后面（不加逗号）。
        ///
        /// 有 const char* 重载是刻意的：`WritePropertyName("id")` 不该为了一个
        /// 字面量去构造 String（一次分配 + 一次拷贝）。写 6 万条记录时，
        /// 光这一项就占了端到端耗时的大头。
        /// </summary>
        /// <param name="name">以空字符结尾的属性名；传 <c>nullptr</c> 按空串处理，内容只在本次调用内被读取。</param>
        /// <remarks>写完后 <c>pendingName</c> 置位，下一个值不加逗号直接跟在冒号后；连续写名或就此闭合容器会抛异常。</remarks>
        void WritePropertyName(const char* name)
        {
            WritePropertyNameText(name, name == nullptr ? 0 : std::strlen(name));
        }

        /// <summary>以 <c>String</c> 形式写属性名，语义与 <c>const char*</c> 重载一致。</summary>
        /// <param name="name">属性名，按内容长度写出并转义；允许空串。</param>
        /// <remarks>与 const char* 重载共用底层状态处理，仅省去调用方自行构造字符串的步骤。</remarks>
        void WritePropertyName(const String& name)
        {
            WritePropertyNameText(name.CStr(), name.Length());
        }

        // --------------------------------------------------------------------
        //  带属性名的便捷重载（const char* 版本同样避免构造 String）
        // --------------------------------------------------------------------

        /// <summary>写一个字符串属性：先写属性名，再写字符串值，整体等价于两次独立调用。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效；传 <c>nullptr</c> 按空串处理。</param>
        /// <param name="value">字符串值，按 JSON 规则转义；非 ASCII 字节原样输出为 UTF-8。</param>
        /// <remarks>属性名与值各触发一次状态机，值写入时消费 <c>pendingName</c>。</remarks>
        void WriteString(const char* name, const String& value)
        {
            WritePropertyName(name);
            WriteString(value);
        }

        /// <summary>写字符串属性，值与名都用 C 字符串，避免为字面量构造 <c>String</c>。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效；传 <c>nullptr</c> 按空串处理。</param>
        /// <param name="value">以空字符结尾的字符串值；<c>nullptr</c> 按空串写入。</param>
        /// <remarks>值必须经 <c>WriteString</c> 写出以消费 <c>pendingName</c>，否则下一个属性名会因"已有名未写值"而抛异常。</remarks>
        void WriteString(const char* name, const char* value)
        {
            WritePropertyName(name);
            // 必须走 WriteString 而不是直接 WriteStringText：前者会调 BeforeValue()
            // 把 pendingName 消费掉。漏了这一步，下一个 WritePropertyName 会以为
            // "属性名还没写值" 而抛异常（这是真踩过的坑）。
            WriteString(value);
        }

        /// <summary>写一个 32 位整数属性。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        /// <param name="value">整数值，按十进制写入，可为负数。</param>
        void WriteNumber(const char* name, Int32 value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>写一个 64 位整数属性，覆盖 <c>Int64</c> 全范围。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        /// <param name="value">整数值，按十进制写出，可为负数。</param>
        void WriteNumber(const char* name, Int64 value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>写一个无符号 64 位整数属性，用于超过 <c>Int64</c> 上限的计数或位模式。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        /// <param name="value">无符号整数值，按十进制写出。</param>
        void WriteNumber(const char* name, UInt64 value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>写一个双精度浮点属性，NaN 与无穷大写成 <c>null</c>，其余按无损往返格式输出。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        /// <param name="value">浮点值；整数值写成整数形式，其余用 <c>%.17g</c> 保证往返精度。</param>
        void WriteNumber(const char* name, double value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>写一个布尔属性，输出 JSON 字面量 <c>true</c> 或 <c>false</c>。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        /// <param name="value">布尔值，决定写出的字面量。</param>
        void WriteBoolean(const char* name, bool value)
        {
            WritePropertyName(name);
            WriteBoolean(value);
        }

        /// <summary>写一个值为 <c>null</c> 的属性。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        void WriteNull(const char* name)
        {
            WritePropertyName(name);
            WriteNull();
        }

        /// <summary>写属性名并开始对象值，C 字符串版本省去构造 <c>String</c>。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效；<c>nullptr</c> 按空串处理。</param>
        /// <remarks>等价于先 <c>WritePropertyName</c> 再 <c>WriteStartObject</c>，须以 <c>WriteEndObject</c> 闭合。</remarks>
        void WriteStartObject(const char* name)
        {
            WritePropertyName(name);
            WriteStartObject();
        }

        /// <summary>写属性名并开始数组值，C 字符串版本省去构造 <c>String</c>。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效；<c>nullptr</c> 按空串处理。</param>
        /// <remarks>等价于先 <c>WritePropertyName</c> 再 <c>WriteStartArray</c>，须以 <c>WriteEndArray</c> 闭合。</remarks>
        void WriteStartArray(const char* name)
        {
            WritePropertyName(name);
            WriteStartArray();
        }

    private:
        /// <summary>属性名的实现：检查作用域 + 逗号 + 缩进 + 转义</summary>
        /// <param name="name">属性名原始字节缓冲，按 <c>length</c> 读取，不以空字符判定结尾；<c>length</c> 为 0 时允许为空指针。</param>
        /// <param name="length">缓冲中的字节数；UTF-8 多字节字符按原样计数，为 0 时写出空属性名。</param>
        /// <remarks>仅栈顶为对象且无挂起的上一属性名时合法；成功后 <c>itemCount</c> 加一并置位 <c>pendingName</c>。</remarks>
        void WritePropertyNameText(const char* name, SizeType length)
        {
            if (scopes.Count() == 0 || !scopes[scopes.Count() - 1].isObject)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Utf8JsonWriter: WritePropertyName is only valid inside an object."));
            }
            if (pendingName)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Utf8JsonWriter: a property name is already pending."));
            }

            Scope& scope = scopes[scopes.Count() - 1];
            if (scope.itemCount > 0)
            {
                WriteByte(',');
            }
            if (writeIndented)
            {
                WriteNewLine(scopes.Count());
            }
            WriteEscapedText(name, length);
            WriteByte(':');
            if (writeIndented)
            {
                WriteByte(' ');
            }

            pendingName = true;
            ++scope.itemCount;
        }

    public:
        // --------------------------------------------------------------------
        //  值（带属性名的便捷重载）
        // --------------------------------------------------------------------

        /// <summary>用 <c>String</c> 形式的名和值写一个字符串属性。</summary>
        /// <param name="name">属性名，按内容长度写出并转义；仅在对象作用域内有效。</param>
        /// <param name="value">字符串值，非 ASCII 字节原样输出为 UTF-8，不转成 <c>\uXXXX</c>。</param>
        void WriteString(const String& name, const String& value)
        {
            WritePropertyName(name);
            WriteString(value);
        }

        /// <summary>用 <c>String</c> 属性名写 32 位整数值。</summary>
        /// <param name="name">属性名，按内容长度转义后写出；仅在对象作用域内有效。</param>
        /// <param name="value">整数值，按十进制写出，可为负数。</param>
        void WriteNumber(const String& name, Int32 value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>用 <c>String</c> 属性名写无符号 64 位整数值。</summary>
        /// <param name="name">属性名，按内容长度转义后写出；仅在对象作用域内有效。</param>
        /// <param name="value">无符号整数值，按十进制写出。</param>
        void WriteNumber(const String& name, UInt64 value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>用 <c>String</c> 属性名写 64 位整数值。</summary>
        /// <param name="name">属性名，按内容长度转义后写出；仅在对象作用域内有效。</param>
        /// <param name="value">整数值，覆盖 <c>Int64</c> 全范围。</param>
        void WriteNumber(const String& name, Int64 value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>用 <c>String</c> 属性名写双精度浮点值，NaN 与无穷大写成 <c>null</c>。</summary>
        /// <param name="name">属性名，按内容长度转义后写出；仅在对象作用域内有效。</param>
        /// <param name="value">浮点值；整数值写成整数形式，其余用 <c>%.17g</c> 保证无损往返。</param>
        void WriteNumber(const String& name, double value)
        {
            WritePropertyName(name);
            WriteNumber(value);
        }

        /// <summary>用 <c>String</c> 属性名写布尔值。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        /// <param name="value">布尔值，写出 <c>true</c> 或 <c>false</c> 字面量。</param>
        void WriteBoolean(const String& name, bool value)
        {
            WritePropertyName(name);
            WriteBoolean(value);
        }

        /// <summary>用 <c>String</c> 属性名写值为 <c>null</c> 的属性。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        void WriteNull(const String& name)
        {
            WritePropertyName(name);
            WriteNull();
        }

        // --------------------------------------------------------------------
        //  值（不带属性名）
        // --------------------------------------------------------------------

        /// <summary>写字符串值：先经 <c>BeforeValue</c> 处理分隔，再追加转义后的内容。</summary>
        /// <param name="value">字符串值；仅转义引号、反斜杠及 <c>0x20</c> 以下控制字符，非 ASCII 字节原样输出为 UTF-8。</param>
        /// <remarks>按连续无需转义的区间批量追加，普通文本一次 <c>memcpy</c> 完成，不逐字节写入。</remarks>
        void WriteString(const String& value)
        {
            BeforeValue();
            WriteEscaped(value);
        }

        /// <summary>用 C 字符串写字符串值，字面量无需先构造 <c>String</c>。</summary>
        /// <param name="value">以空字符结尾的字符串；传 <c>nullptr</c> 按空串写入。</param>
        /// <remarks>仍经 <c>BeforeValue</c> 消费 <c>pendingName</c>，转义规则与 <c>String</c> 版本一致。</remarks>
        void WriteString(const char* value)
        {
            BeforeValue();
            WriteStringText(value, value == nullptr ? 0 : std::strlen(value));
        }

        /// <summary>写 32 位整数值，作为数组元素或对象中属性名后的值。</summary>
        /// <param name="value">整数值，按 <c>%d</c> 十进制写出，可为负数。</param>
        void WriteNumber(Int32 value)
        {
            BeforeValue();
            char numberBuffer[16] = {};
            const int written = std::snprintf(numberBuffer, sizeof(numberBuffer), "%d", value);
            WriteRaw(numberBuffer, static_cast<SizeType>(written));
        }

        /// <summary>写 64 位整数值，按 <c>%lld</c> 格式化以支持完整范围。</summary>
        /// <param name="value">整数值，覆盖 <c>Int64</c> 全范围。</param>
        void WriteNumber(Int64 value)
        {
            BeforeValue();
            char numberBuffer[24] = {};
            const int written = std::snprintf(numberBuffer, sizeof(numberBuffer), "%lld", static_cast<long long>(value));
            WriteRaw(numberBuffer, static_cast<SizeType>(written));
        }

        /// <summary>写无符号 64 位整数值，按 <c>%llu</c> 格式化。</summary>
        /// <param name="value">无符号整数值，不会输出负号。</param>
        void WriteNumber(UInt64 value)
        {
            BeforeValue();
            char numberBuffer[24] = {};
            const int written = std::snprintf(numberBuffer, sizeof(numberBuffer), "%llu",
                                              static_cast<unsigned long long>(value));
            WriteRaw(numberBuffer, static_cast<SizeType>(written));
        }

        /// <summary>写双精度浮点值：NaN 与无穷大写成 <c>null</c>，其余走最短往返格式。</summary>
        /// <param name="value">浮点值；值为整数且在安全范围内时写成整数形式，避免 <c>1.0000000000000001</c> 这类冗余。</param>
        /// <remarks>非整数用 <c>%.17g</c> 保证二进制往返无损；NaN/Infinity 写 <c>null</c> 因为 JSON 无对应字面量。</remarks>
        void WriteNumber(double value)
        {
            BeforeValue();
            if (std::isnan(value) || std::isinf(value))
            {
                WriteRaw("null", 4);   // JSON 没有 NaN / Infinity
                return;
            }
            // 整数值的浮点写成整数形式：输出更短，也不会出现 "1.0000000000000001"
            if (value == static_cast<double>(static_cast<Int64>(value)) &&
                value >= -9.0e15 && value <= 9.0e15)
            {
                char numberBuffer[24] = {};
                const int written = std::snprintf(numberBuffer, sizeof(numberBuffer), "%lld",
                                                  static_cast<long long>(value));
                WriteRaw(numberBuffer, static_cast<SizeType>(written));
                return;
            }
            char numberBuffer[40] = {};
            const int written = std::snprintf(numberBuffer, sizeof(numberBuffer), "%.17g", value);
            WriteRaw(numberBuffer, static_cast<SizeType>(written));
        }

        /// <summary>写单精度浮点值，先提升为 <c>double</c> 再复用双精度格式化路径。</summary>
        /// <param name="value">单精度浮点值；提升到双精度不改变其数值，故输出与直接写该 double 一致。</param>
        void WriteNumber(float value)
        {
            WriteNumber(static_cast<double>(value));
        }

        /// <summary>写布尔值，输出 JSON 字面量 <c>true</c> 或 <c>false</c>。</summary>
        /// <param name="value">布尔值，决定写出的字面量。</param>
        void WriteBoolean(bool value)
        {
            BeforeValue();
            if (value)
            {
                WriteRaw("true", 4);
            }
            else
            {
                WriteRaw("false", 5);
            }
        }

        /// <summary>写 JSON 字面量 <c>null</c>，表示空值。</summary>
        /// <remarks>与布尔、数值一样先经 <c>BeforeValue</c>，保证数组中元素间自动补逗号。</remarks>
        void WriteNull()
        {
            BeforeValue();
            WriteRaw("null", 4);
        }

        /// <summary>写成 Base64 字符串（对应 JsonSerializer 的 byte[] 约定）</summary>
        /// <param name="data">待编码字节缓冲；可与 <c>count</c> 同为 0 或空指针表示空数组。</param>
        /// <param name="count">缓冲中的字节数；<c>data</c> 为空指针时须为 0。</param>
        /// <remarks>先按编码上限预留空间再按实际长度收窄；若编码未完成则回滚，只保留空引号对。</remarks>
        void WriteBase64String(const Byte* data, SizeType count)
        {
            BeforeValue();
            WriteByte('"');

            if (data != nullptr && count != 0)
            {
                const Int32 capacity = Buffers::Text::Base64::GetMaxEncodedToUtf8Length(count);
                if (capacity > 0)
                {
                    // 先按上限开好空间，再用 bytesWritten 收窄到实际长度
                    const SizeType offset = buffer.Count();
                    buffer.ResizeUninitialized(offset + static_cast<SizeType>(capacity));

                    SizeType consumed = 0;
                    SizeType encoded = 0;
                    const Buffers::OperationStatus status = Buffers::Text::Base64::EncodeToUtf8(
                        Collections::Span<const Byte>(data, count),
                        Collections::Span<Byte>(buffer.Data() + offset, static_cast<SizeType>(capacity)),
                        consumed, encoded);
                    buffer.Resize(status == Buffers::OperationStatus::Done ? offset + encoded : offset);
                }
            }

            WriteByte('"');
        }

        /// <summary>用属性名写 Base64 字符串值，等价于先写名再写字节数组。</summary>
        /// <param name="name">属性名，仅在对象作用域内有效。</param>
        /// <param name="data">待编码字节缓冲，允许为空指针（需 <c>count</c> 为 0）。</param>
        /// <param name="count">字节数，决定编码后的字符串长度。</param>
        void WriteBase64String(const String& name, const Byte* data, SizeType count)
        {
            WritePropertyName(name);
            WriteBase64String(data, count);
        }

        // --------------------------------------------------------------------
        //  任意字符宽度的重载
        //
        //  上面所有 const char* / String 版本都是快路径：字面量不分配、不转码。
        //  下面这组模板负责 wchar_t / char16_t / char32_t，例如
        //      writer.WriteString(L"名称", L"值");
        //  非 char 的输入先转成 UTF-8——输出本身永远是 UTF-8，把 wchar_t 的
        //  '中'（0x4E2D）逐字节写进去只会得到乱码。
        //
        //  enable_if 把 CharT=char 排除掉，重载解析会落回上面的非模板版本，
        //  所以 char 路径一个字节的开销都没变。
        // --------------------------------------------------------------------

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>写任意宽度的 C 字符串属性名，先转码为 UTF-8 再交给同一套属性名逻辑。</summary>
        /// <param name="name">宽字符 C 字符串，传 <c>nullptr</c> 按空串处理。</param>
        /// <remarks><c>CharT</c> 为 <c>char</c> 时本模板被排除，落回不转码的非模板快路径。</remarks>
        void WritePropertyName(const CharT* name)
        {
            const U8String utf8 = ToUtf8Text(name);
            WritePropertyNameText(utf8.CStr(), utf8.Length());
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>写 <c>BasicString</c> 形式的宽字符属性名，按内容长度转码为 UTF-8。</summary>
        /// <param name="name">任意字符宽度的字符串，允许为空串。</param>
        void WritePropertyName(const BasicString<CharT>& name)
        {
            const U8String utf8 = Unicode::ConvertString<char>(name);
            WritePropertyNameText(utf8.CStr(), utf8.Length());
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>写任意宽度的 C 字符串值，先转码为 UTF-8 再走相同的转义路径。</summary>
        /// <param name="value">宽字符 C 字符串，传 <c>nullptr</c> 按空串处理。</param>
        /// <remarks>输出永远是 UTF-8；<c>char</c> 输入落回非模板快路径，不产生转码开销。</remarks>
        void WriteString(const CharT* value)
        {
            const U8String utf8 = ToUtf8Text(value);
            BeforeValue();
            WriteStringText(utf8.CStr(), utf8.Length());
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>写 <c>BasicString</c> 形式的宽字符值，按内容长度转码为 UTF-8。</summary>
        /// <param name="value">任意字符宽度的字符串，允许为空串。</param>
        void WriteString(const BasicString<CharT>& value)
        {
            const U8String utf8 = Unicode::ConvertString<char>(value);
            BeforeValue();
            WriteStringText(utf8.CStr(), utf8.Length());
        }

        template <typename NameChar, typename ValueChar,
                  std::enable_if_t<!std::is_same_v<NameChar, char> || !std::is_same_v<ValueChar, char>,
                                   int> = 0>
        /// <summary>
        /// 属性名任意字符宽度，值可以是任意字符宽度的 BasicString
        /// （覆盖 `WriteString(L"名", String("值"))` 这类组合；
        ///  (char, char) 被 enable_if 排除，落回上面的非模板快路径）
        /// </summary>
        /// <param name="name">宽字符属性名，先转码为 UTF-8 再写出。</param>
        /// <param name="value">任意字符宽度的值字符串，按 <c>ValueChar</c> 转码后写出。</param>
        void WriteString(const NameChar* name, const BasicString<ValueChar>& value)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WritePropertyName(utf8Name.CStr());
            WriteString(value);
        }

        template <typename NameChar, typename ValueChar,
                  std::enable_if_t<!std::is_same_v<NameChar, char> || !std::is_same_v<ValueChar, char>,
                                   int> = 0>
        /// <summary>属性名与值都可以是任意字符宽度（可以不同：L"名" 配 "值" 也行）</summary>
        /// <param name="name">宽字符属性名 C 字符串，先转码为 UTF-8。</param>
        /// <param name="value">宽字符值 C 字符串，可与名的字符宽度不同，按 <c>ValueChar</c> 转码。</param>
        void WriteString(const NameChar* name, const ValueChar* value)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WritePropertyName(utf8Name.CStr());
            WriteString(value);
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写 32 位整数值，名先转码为 UTF-8。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <param name="value">整数值，按十进制写出。</param>
        void WriteNumber(const CharT* name, Int32 value)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteNumber(utf8Name.CStr(), value);
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写 64 位整数值，覆盖 <c>Int64</c> 全范围。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <param name="value">整数值，按十进制写出。</param>
        void WriteNumber(const CharT* name, Int64 value)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteNumber(utf8Name.CStr(), value);
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写无符号 64 位整数值。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <param name="value">无符号整数值，按十进制写出。</param>
        void WriteNumber(const CharT* name, UInt64 value)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteNumber(utf8Name.CStr(), value);
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写双精度浮点值，NaN 与无穷大写成 <c>null</c>。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <param name="value">浮点值，按整数或 <c>%.17g</c> 形式写出。</param>
        void WriteNumber(const CharT* name, double value)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteNumber(utf8Name.CStr(), value);
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写布尔值。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <param name="value">布尔值，写出 <c>true</c> 或 <c>false</c>。</param>
        void WriteBoolean(const CharT* name, bool value)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteBoolean(utf8Name.CStr(), value);
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写值为 <c>null</c> 的属性。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        void WriteNull(const CharT* name)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteNull(utf8Name.CStr());
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写名并开始对象值，名先转码为 UTF-8。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <remarks>须以 <c>WriteEndObject</c> 闭合。</remarks>
        void WriteStartObject(const CharT* name)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteStartObject(utf8Name.CStr());
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写名并开始数组值，名先转码为 UTF-8。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <remarks>须以 <c>WriteEndArray</c> 闭合。</remarks>
        void WriteStartArray(const CharT* name)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteStartArray(utf8Name.CStr());
        }

        template <typename CharT, std::enable_if_t<!std::is_same_v<CharT, char>, int> = 0>
        /// <summary>用宽字符属性名写 Base64 字符串值，名先转码为 UTF-8。</summary>
        /// <param name="name">宽字符属性名，转码后按 JSON 规则转义。</param>
        /// <param name="data">待编码字节缓冲，允许为空指针（需 <c>count</c> 为 0）。</param>
        /// <param name="count">字节数，决定编码后的字符串长度。</param>
        void WriteBase64String(const CharT* name, const Byte* data, SizeType count)
        {
            const U8String utf8Name = ToUtf8Text(name);
            WriteBase64String(utf8Name.CStr(), data, count);
        }

        // --------------------------------------------------------------------
        //  收尾
        // --------------------------------------------------------------------

        /// <summary>把缓冲写进底层流（纯内存模式下什么都不做）</summary>
        /// <returns>成功时返回 <c>true</c>，包括流为空或纯内存模式的短路情况；底层写入返回负值时返回 <c>false</c> 且保留缓冲。</returns>
        /// <remarks>成功后只清空字节缓冲，不重置作用域栈与 <c>pendingName</c>；要完全复用请调用 <c>Reset</c>。</remarks>
        bool Flush()
        {
            if (destination == nullptr || buffer.Count() == 0)
            {
                return true;
            }
            const Int64 written = destination->Write(buffer.Data(), buffer.Count());
            if (written < 0)
            {
                return false;
            }
            buffer.Clear();
            return true;
        }

        /// <summary>清空所有状态，可复用同一个写出器写下一个文档</summary>
        /// <remarks>同时清空缓冲、作用域栈并复位 <c>pendingName</c>；不解除与底层流的绑定关系。</remarks>
        void Reset() noexcept
        {
            buffer.Clear();
            scopes.Clear();
            pendingName = false;
        }

        /// <summary>还没闭合的对象 / 数组层数（写完一个完整文档后应为 0）</summary>
        /// <returns>返回当前作用域栈深度；顶层单值文档为 0，每打开一个容器加一。</returns>
        [[nodiscard]] SizeType Depth() const noexcept
        {
            return scopes.Count();
        }

        /// <summary>读取当前累积的 UTF-8 字节缓冲，供直接写出或调试检查。</summary>
        /// <returns>返回内部字节列表的常量引用，包含尚未 <c>Flush</c> 的内容；流模式下 <c>Flush</c> 后会清空。</returns>
        [[nodiscard]] const Collections::List<Byte>& WrittenBytes() const noexcept
        {
            return buffer;
        }

        /// <summary>
        /// 取全部输出（纯内存模式）。空文档返回**空字符串**而不是默认构造的 String——
        /// 后者 CStr() 是 nullptr，调用方 `std::string(writer.ToText().CStr())` 会崩。
        /// </summary>
        /// <returns>返回由缓冲字节直接构造的 <c>String</c>（按 UTF-8 解释）；空缓冲返回空串而非空指针。</returns>
        [[nodiscard]] String ToText() const
        {
            if (buffer.Count() == 0)
            {
                return String("");
            }
            return String(reinterpret_cast<const char*>(buffer.Data()), buffer.Count());
        }

    private:
        template <typename CharT>
        /// <summary>
        /// 把任意字符宽度的 C 字符串转成 UTF-8。
        ///
        /// 返回的是值而不是视图：转码结果必须有确定的生命周期，调用方拿它去
        /// WritePropertyNameText，临时量在语句结束时才释放，指针在那之前一直有效。
        /// nullptr 按空串处理，与 const char* 版本的语义一致。
        /// </summary>
        /// <param name="text">任意字符宽度的 C 字符串，传 <c>nullptr</c> 按空串处理。</param>
        /// <returns>返回按值持有的 UTF-8 字符串，而非视图：调用方可在语句内安全使用其 <c>CStr()</c>。</returns>
        [[nodiscard]] static U8String ToUtf8Text(const CharT* text)
        {
            if (text == nullptr)
            {
                return U8String();
            }
            return Unicode::ConvertString<char>(text, CharTraits<CharT>::Length(text));
        }

        /// <summary>类型 <c>Scope</c>：职责与用法见下列公开成员。</summary>
        struct Scope
        {
            /// <summary>作用域类型：<c>true</c> 为对象（值前须有属性名），<c>false</c> 为数组。</summary>
            bool isObject = true;
            /// <summary>已写入的子项数，决定写下一个值时是否插入逗号。</summary>
            SizeType itemCount = 0;
        };

        /// <summary>底层流指针；<c>nullptr</c> 表示纯内存模式。</summary>
        IO::Stream* destination;
        /// <summary>是否输出换行与缩进空白；仅影响格式，不改变 JSON 语义。</summary>
        bool writeIndented;
        /// <summary>已写属性名但尚未写值的标志；由 <c>WritePropertyName</c> 置位、<c>BeforeValue</c> 复位。</summary>
        bool pendingName = false;
        /// <summary>累积的 UTF-8 字节缓冲，<c>Flush</c> 成功后清空。</summary>
        Collections::List<Byte> buffer;
        /// <summary>作用域栈，栈顶是当前容器；空栈表示正在写顶层单值。</summary>
        Collections::List<Scope> scopes;

        /// <summary>向缓冲追加单个字节，是所有格式化写入的最底层原语。</summary>
        /// <param name="value">要追加的字节值；可能只是某个 UTF-8 多字节序列的一部分。</param>
        void WriteByte(char value)
        {
            buffer.PushBack(static_cast<Byte>(value));
        }

        /// <summary>批量追加：走 List::AddRange(ptr, count)，一次 memcpy 而不是逐字节 PushBack</summary>
        /// <param name="text">源字节缓冲，按 <c>length</c> 读取，不要求以空字符结尾。</param>
        /// <param name="length">要追加的字节数；为 0 时直接返回。</param>
        void WriteRaw(const char* text, SizeType length)
        {
            if (length != 0)
            {
                buffer.AddRange(reinterpret_cast<const Byte*>(text), length);
            }
        }

        /// <summary>判断一个字节是否属于 JSON 字符串必须转义的字符。</summary>
        /// <param name="character">待判断的字节，按无符号解释以避免符号扩展误判。</param>
        /// <returns>为控制字符（小于 <c>0x20</c>）、双引号或反斜杠时返回 <c>true</c>；其余非 ASCII 字节返回 <c>false</c>，原样写成 UTF-8。</returns>
        [[nodiscard]] static bool NeedsEscape(char character) noexcept
        {
            const unsigned char value = static_cast<unsigned char>(character);
            return value < 0x20 || character == '"' || character == '\\';
        }

        /// <summary>writeIndented 时换行 + 2×depth 个空格</summary>
        /// <param name="depth">当前作用域深度，每层缩进两个空格；数组与对象同等计入。</param>
        void WriteNewLine(SizeType depth)
        {
            WriteByte('\n');
            for (SizeType i = 0; i < depth * 2; ++i)
            {
                WriteByte(' ');
            }
        }

        /// <summary>压入一个新容器作用域并把子项计数清零。</summary>
        /// <param name="isObject"><c>true</c> 压入对象作用域，<c>false</c> 压入数组作用域。</param>
        /// <remarks>调用方负责随后写入起始括号；本函数只维护状态。</remarks>
        void PushScope(bool isObject)
        {
            Scope scope;
            scope.isObject = isObject;
            scope.itemCount = 0;
            scopes.PushBack(scope);
        }

        /// <summary>校验并闭合栈顶容器：核对类型、检查挂起属性名，按需缩进后写闭合符并出栈。</summary>
        /// <param name="expectObject">期望的栈顶类型；与实际 <c>isObject</c> 不符时抛 <c>InvalidOperationException</c>。</param>
        /// <param name="closing">要写入的闭合字节，对象为 <c>}</c>、数组为 <c>]</c>。</param>
        void CloseScope(bool expectObject, char closing)
        {
            if (scopes.Count() == 0 || scopes[scopes.Count() - 1].isObject != expectObject)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Utf8JsonWriter: mismatched WriteEndObject / WriteEndArray."));
            }
            if (pendingName)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Utf8JsonWriter: property name without a value."));
            }

            const Scope scope = scopes[scopes.Count() - 1];
            if (writeIndented && scope.itemCount > 0)
            {
                WriteNewLine(scopes.Count() - 1);
            }
            WriteByte(closing);
            scopes.PopBack();
        }

        /// <summary>写值之前的统一处理：逗号、换行、缩进、计数</summary>
        /// <remarks>顶层单值直接返回；对象内若没有挂起的属性名会抛异常；有挂起名则消费它并跳过逗号。</remarks>
        void BeforeValue()
        {
            if (scopes.Count() == 0)
            {
                return;   // 顶层单个值，前面不加任何东西
            }

            Scope& scope = scopes[scopes.Count() - 1];
            if (scope.isObject && !pendingName)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Utf8JsonWriter: a value inside an object needs a property name."));
            }

            if (pendingName)
            {
                pendingName = false;   // 属性名后直接跟值，逗号已经在属性名那里写过了
                return;
            }

            if (scope.itemCount > 0)
            {
                WriteByte(',');
            }
            if (writeIndented)
            {
                WriteNewLine(scopes.Count());
            }
            ++scope.itemCount;
        }

        /// <summary>
        /// JSON 字符串转义：只处理必需的那几个，非 ASCII 原样输出 UTF-8。
        ///
        /// 按"连续无需转义的区间"批量追加：普通文本（绝大多数情况）一次 memcpy 就完了，
        /// 不会退化成逐字节写入。
        /// </summary>
        /// <param name="text">待写出的字符串，按 <c>Length()</c> 读取内容，不会修改它。</param>
        void WriteEscaped(const String& text)
        {
            WriteEscapedText(text.CStr(), text.Length());
        }

        /// <summary>把字符缓冲写成带两端引号的 JSON 字符串字面量。</summary>
        /// <param name="data">源字符缓冲，按 <c>length</c> 读取，不以空字符判定结尾。</param>
        /// <param name="length">要处理的字节数，UTF-8 多字节按原样计数。</param>
        void WriteStringText(const char* data, SizeType length)
        {
            WriteEscapedText(data, length);
        }

        /// <summary>转义实现：写开引号，按区间批量追加并转义必要字符，最后写闭引号。</summary>
        /// <param name="data">源字节缓冲，按 <c>length</c> 读取；<c>length</c> 为 0 时允许为空指针。</param>
        /// <param name="length">字节数；控制字符与引号、反斜杠才额外转义，其余原样写出。</param>
        /// <remarks>连续无需转义的区间一次 <c>AddRange</c> 追加，时间复杂度与长度线性相关。</remarks>
        void WriteEscapedText(const char* data, SizeType length)
        {
            WriteByte('"');
            SizeType runStart = 0;

            for (SizeType i = 0; i < length; ++i)
            {
                const char character = data[i];
                if (!NeedsEscape(character))
                {
                    continue;
                }

                if (i > runStart)
                {
                    WriteRaw(data + runStart, i - runStart);
                }

                switch (character)
                {
                case '"': WriteRaw("\\\"", 2); break;
                case '\\': WriteRaw("\\\\", 2); break;
                case '\b': WriteRaw("\\b", 2); break;
                case '\f': WriteRaw("\\f", 2); break;
                case '\n': WriteRaw("\\n", 2); break;
                case '\r': WriteRaw("\\r", 2); break;
                case '\t': WriteRaw("\\t", 2); break;
                default:
                {
                    char escape[8] = {};
                    const int written = std::snprintf(escape, sizeof(escape), "\\u%04x",
                                                      static_cast<unsigned>(
                                                          static_cast<unsigned char>(character)));
                    WriteRaw(escape, static_cast<SizeType>(written));
                    break;
                }
                }

                runStart = i + 1;
            }

            if (length > runStart)
            {
                WriteRaw(data + runStart, length - runStart);
            }

            WriteByte('"');
        }
    };
}  // namespace ASL::Serialization
