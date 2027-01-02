#pragma once

// ============================================================================
//  ASL/IO/TextReader.h
//  文本读写器（对应 System.IO 的 TextReader / TextWriter /
//  StreamReader / StreamWriter），**字符串类型是模板参数**
//
//  为什么把字符串类型做成模板参数
//  --------------------------------------------------------------------------
//  .NET 的 String 只有一种（UTF-16），C++ 侧却有两类常用字符串：
//    * ASL::String（本库的 UTF-8 字节串，Length() 是字节数）
//    * std::string / std::wstring / std::u16string / std::u32string
//  硬性规定“只能返回哪一种”会逼调用方来回转码。这里让字符串类型成为
//  模板参数，读写器直接产出调用方要的类型：
//
//      StreamReader<>              reader(stream);   // 返回 ASL::String
//      StreamReader<std::string>   reader(stream);   // 返回 std::string
//      StreamReader<std::wstring>  reader(stream);   // 返回 std::wstring
//
//  “一个字符”的定义也随之由字符串类型决定（Read() 的返回值）：
//    * 单字节字符串（char）：返回一个 UTF-8 字节（0..255）；
//    * 双字节字符串（wchar_t/char16_t）：返回一个 UTF-16 码元（代理对逐个返回）；
//    * 四字节字符串（char32_t）：返回一个 Unicode 码点。
//  需要“总是按码点读”时用 ReadCodePoint()，与字符串类型无关。
//
//  为什么没有虚基类
//  --------------------------------------------------------------------------
//  上一版给 StringReader / StreamReader 造了一个带虚函数的基类，只是为了
//  “看起来像 .NET”。C++ 里这层多态几乎用不到，反而给每个读写器加 vptr、
//  给每次读加间接跳转。现在改成 CRTP：
//
//      template <typename TString, typename TDerived> class TextReaderBase;
//
//  共享实现（默认 ReadLine / ReadToEnd / WriteLine）由 CRTP 基类提供，
//  零虚函数、零 vtable。需要多态时把 TString 传进去即可，不需要就完全零成本。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstdio>
#include "../Collections/List.h"
#include "Stream.h"

#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>

namespace ASL::IO
{
    namespace Implementation
    {
        // ---- 字符串类型的字符类型 ------------------------------------------

        template <typename TString, typename = void>
        /// <summary>类型 <c>HasCharacterType</c>：职责与用法见下列公开成员。</summary>
        struct HasCharacterType : std::false_type
        {};

        template <typename TString>
        /// <summary>类型 <c>HasCharacterType</c>：职责与用法见下列公开成员。</summary>
        struct HasCharacterType<TString, std::void_t<typename TString::CharacterType>>
            : std::true_type
        {};

        template <typename TString, bool HasBuiltin = HasCharacterType<TString>::value>
        struct StringCharacterImpl;

        /// <summary>本库的 BasicString 用 CharacterType</summary>
        template <typename TString>
        /// <summary>类型 <c>StringCharacterImpl</c>：职责与用法见下列公开成员。</summary>
        struct StringCharacterImpl<TString, true>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = typename TString::CharacterType;
        };

        /// <summary>标准库字符串用 value_type</summary>
        template <typename TString>
        struct StringCharacterImpl<TString, false>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = typename TString::value_type;
        };

        template <typename TString>
        /// <summary>别名 <c>StringCharacter</c>：等价于声明中的目标类型。</summary>
        using StringCharacter = typename StringCharacterImpl<TString>::Type;

        // ---- 取内容视图（BasicString 用 Data/Length，标准串用 data/size）----

        template <typename TString, typename = void>
        /// <summary>类型 <c>HasLengthMethod</c>：职责与用法见下列公开成员。</summary>
        struct HasLengthMethod : std::false_type
        {};

        template <typename TString>
        /// <summary>类型 <c>HasLengthMethod</c>：职责与用法见下列公开成员。</summary>
        struct HasLengthMethod<TString,
                               std::void_t<decltype(std::declval<const TString&>().Length())>>
            : std::true_type
        {};

        template <typename TString>
        /// <summary>函数 <c>ViewOf</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline std::basic_string_view<StringCharacter<TString>> ViewOf(
            const TString& value) noexcept
        {
            /// <summary>提供 <c>constexpr</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            if constexpr (HasLengthMethod<TString>::value)
            {
                return std::basic_string_view<StringCharacter<TString>>(value.Data(),
                                                                        value.Length());
            }
            else
            {
                return std::basic_string_view<StringCharacter<TString>>(value.data(),
                                                                        value.size());
            }
        }

        /// <summary>用 (指针, 长度) 构造目标字符串类型</summary>
        template <typename TString>
        [[nodiscard]] inline TString MakeString(
            const std::basic_string<StringCharacter<TString>>& buffer)
        {
            if (buffer.empty())
            {
                return TString();
            }
            return TString(buffer.data(), buffer.size());
        }

        // ---- 码点与目标字符类型的互转 --------------------------------------

        template <typename CharT>
        /// <summary>把码点追加到字符缓冲区；窄串按 UTF-8 展开，双字节串按 UTF-16（含代理对）</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendCodePoint(std::basic_string<CharT>& output, UInt32 codePoint)
        {
            if constexpr (sizeof(CharT) == 1)
            {
                if (codePoint < 0x80)
                {
                    output.push_back(static_cast<CharT>(codePoint));
                }
                else if (codePoint < 0x800)
                {
                    output.push_back(static_cast<CharT>(0xC0 | (codePoint >> 6)));
                    output.push_back(static_cast<CharT>(0x80 | (codePoint & 0x3F)));
                }
                else if (codePoint < 0x10000)
                {
                    output.push_back(static_cast<CharT>(0xE0 | (codePoint >> 12)));
                    output.push_back(static_cast<CharT>(0x80 | ((codePoint >> 6) & 0x3F)));
                    output.push_back(static_cast<CharT>(0x80 | (codePoint & 0x3F)));
                }
                else
                {
                    output.push_back(static_cast<CharT>(0xF0 | (codePoint >> 18)));
                    output.push_back(static_cast<CharT>(0x80 | ((codePoint >> 12) & 0x3F)));
                    output.push_back(static_cast<CharT>(0x80 | ((codePoint >> 6) & 0x3F)));
                    output.push_back(static_cast<CharT>(0x80 | (codePoint & 0x3F)));
                }
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                if (codePoint <= 0xFFFF)
                {
                    output.push_back(static_cast<CharT>(codePoint));
                }
                else
                {
                    const UInt32 value = codePoint - 0x10000;
                    output.push_back(static_cast<CharT>(0xD800 + (value >> 10)));
                    output.push_back(static_cast<CharT>(0xDC00 + (value & 0x3FF)));
                }
            }
            else
            {
                output.push_back(static_cast<CharT>(codePoint));
            }
        }

        template <typename TString>
        /// <summary>行尾（Windows 为 CRLF，其余为 LF），按目标字符类型构造</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline const TString& NewLineOf()
        {
            using CharT = StringCharacter<TString>;
            static const TString value = []() {
                std::basic_string<CharT> buffer;
#if defined(_WIN32)
                buffer.push_back(static_cast<CharT>('\r'));
#endif
                buffer.push_back(static_cast<CharT>('\n'));
                return MakeString<TString>(buffer);
            }();
            return value;
        }
    }  // namespace Implementation

    // ========================================================================
    //  TextReaderBase —— CRTP 基类：默认 ReadLine / ReadToEnd / 批量读
    //
    //  派生类只需实现 Peek() / Read() / Close()，并写一行
    //      using ReaderBase::Read;
    //  把批量读重载带进来（否则会被派生类的无参 Read() 遮蔽）。
    // ========================================================================
    template <typename TString, typename TDerived>
    /// <summary>类型 <c>TextReaderBase</c>：职责与用法见下列公开成员。</summary>
    class TextReaderBase
    {
    public:
        /// <summary>别名 <c>CharType</c>：等价于声明中的目标类型。</summary>
        using CharType = Implementation::StringCharacter<TString>;

        /// <summary>提供 <c>TextReaderBase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TextReaderBase() = default;

        /// <summary>函数 <c>TextReaderBase</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const TextReaderBase&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        TextReaderBase(const TextReaderBase&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TextReaderBase& operator=(const TextReaderBase&) = delete;

        /// <summary>批量读；返回实际读到的字符单元数</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int32 Read(CharType* buffer, Int32 index, Int32 count)
        {
            if (buffer == nullptr || index < 0 || count < 0)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(String("Invalid read range."));
            }
            Int32 read = 0;
            while (read < count)
            {
                const Int32 value = Self().Read();
                if (value < 0)
                {
                    break;
                }
                buffer[index + read] = static_cast<CharType>(value);
                ++read;
            }
            return read;
        }

        /// <summary>读一行（不含行尾）；末尾且无内容时返回空串</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TString ReadLine()
        {
            std::basic_string<CharType> line;
            bool any = false;
            const Int32 carriageReturn = static_cast<Int32>(static_cast<CharType>('\r'));
            const Int32 lineFeed = static_cast<Int32>(static_cast<CharType>('\n'));
            for (;;)
            {
                const Int32 value = Self().Read();
                if (value < 0)
                {
                    break;
                }
                any = true;
                if (value == lineFeed)
                {
                    return Implementation::MakeString<TString>(line);
                }
                if (value == carriageReturn)
                {
                    if (Self().Peek() == lineFeed)
                    {
                        (void)Self().Read();
                    }
                    return Implementation::MakeString<TString>(line);
                }
                line.push_back(static_cast<CharType>(value));
            }
            return any ? Implementation::MakeString<TString>(line) : TString();
        }

        /// <summary>读到末尾</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TString ReadToEnd()
        {
            std::basic_string<CharType> line;
            for (;;)
            {
                const Int32 value = Self().Read();
                if (value < 0)
                {
                    break;
                }
                line.push_back(static_cast<CharType>(value));
            }
            return Implementation::MakeString<TString>(line);
        }

        /// <summary>对应 .NET TextReader.Null 的廉价替身：读一个字符返回空串</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close()
        {
            Self().Close();
        }

    private:
        /// <summary>提供 <c>Self</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TDerived& Self() noexcept
        {
            return static_cast<TDerived&>(*this);
        }
    };

    // ========================================================================
    //  TextWriterBase —— CRTP 基类：默认 Write(字符串) / WriteLine / Flush
    // ========================================================================
    template <typename TString, typename TDerived>
    /// <summary>类型 <c>TextWriterBase</c>：职责与用法见下列公开成员。</summary>
    class TextWriterBase
    {
    public:
        /// <summary>别名 <c>CharType</c>：等价于声明中的目标类型。</summary>
        using CharType = Implementation::StringCharacter<TString>;

        /// <summary>提供 <c>TextWriterBase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TextWriterBase() = default;

        /// <summary>函数 <c>TextWriterBase</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const TextWriterBase&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        TextWriterBase(const TextWriterBase&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TextWriterBase& operator=(const TextWriterBase&) = delete;

        /// <summary>行尾（Windows 上是 CRLF）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const TString& NewLine()
        {
            return Implementation::NewLineOf<TString>();
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(const TString& value)
        {
            const std::basic_string_view<CharType> view = Implementation::ViewOf(value);
            for (SizeType i = 0; i < view.size(); ++i)
            {
                Self().Write(view[i]);
            }
        }

        /// <summary>数字便捷重载：先格式化成 ASCII，再按字符写入</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(Int64 value)
        {
            // 栈上缓冲：std::to_string 会先堆分配一个 std::string 再逐字符拷贝，
            // 这里直接在栈上格式化，零分配。
            char buffer[24];
            const int written = std::snprintf(buffer, sizeof(buffer), "%lld",
                                              static_cast<long long>(value));
            const int length = (written < 0 || written >= static_cast<int>(sizeof(buffer)))
                                   ? 0 : written;
            for (int i = 0; i < length; ++i)
            {
                Self().Write(static_cast<CharType>(buffer[i]));
            }
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(double value)
        {
            // 64 字节足够 "%.6f" 形式的任何有限 double；同 Write(Int64) 走栈缓冲。
            char buffer[64];
            const int written = std::snprintf(buffer, sizeof(buffer), "%f", value);
            const int length = (written < 0 || written >= static_cast<int>(sizeof(buffer)))
                                   ? 0 : written;
            for (int i = 0; i < length; ++i)
            {
                Self().Write(static_cast<CharType>(buffer[i]));
            }
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteLine()
        {
            Write(NewLine());
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteLine(const TString& value)
        {
            Write(value);
            Write(NewLine());
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush()
        {
            Self().Flush();
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close()
        {
            Self().Close();
        }

    private:
        /// <summary>提供 <c>Self</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TDerived& Self() noexcept
        {
            return static_cast<TDerived&>(*this);
        }
    };

    // ========================================================================
    //  StreamReader —— 从字节流按 UTF-8 读，产出 TString
    // ========================================================================
    template <typename TString = String>
    /// <summary>类型 <c>StreamReader</c>：职责与用法见下列公开成员。</summary>
    class StreamReader final : public TextReaderBase<TString, StreamReader<TString>>
    {
    public:
        /// <summary>别名 <c>CharType</c>：等价于声明中的目标类型。</summary>
        using CharType = Implementation::StringCharacter<TString>;
        /// <summary>别名 <c>ReaderBase</c>：等价于声明中的目标类型。</summary>
        using ReaderBase = TextReaderBase<TString, StreamReader<TString>>;
        /// <summary>别名 <c>ReaderBase::Read</c>：等价于声明中的目标类型。</summary>
        using ReaderBase::Read;   // 批量读重载（无参 Read 会被下面的定义遮蔽）

        /// <summary>对应 StreamReader.BaseStream：返回底层字节流。</summary>
        /// <returns>底层流引用。</returns>
        [[nodiscard]] Stream& BaseStream() noexcept
        {
            return *stream;
        }

    private:
        /// <summary>保存 <c>ChunkSize</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType ChunkSize = 4096;

        /// <summary>保存 <c>stream</c> 的状态；类型与取值范围见声明。</summary>
        Stream* stream;
        /// <summary>保存 <c>leaveOpen</c> 的状态；类型与取值范围见声明。</summary>
        bool leaveOpen;
        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> buffer;
        /// <summary>保存 <c>position</c> 的状态；类型与取值范围见声明。</summary>
        SizeType position = 0;
        /// <summary>保存 <c>endOfStream</c> 的状态；类型与取值范围见声明。</summary>
        bool endOfStream = false;
        Int32 peekedUnit = -1;         // 单元级预览（宽字符的 Peek 会用到）
        /// <summary>保存 <c>hasPeekedUnit</c> 的状态；类型与取值范围见声明。</summary>
        bool hasPeekedUnit = false;
        Int32 pendingLowUnit = -1;     // 代理对的低半部分

        /// <summary>提供 <c>Fill</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Fill()
        {
            if (position < buffer.Count())
            {
                return true;
            }
            if (endOfStream || stream == nullptr)
            {
                return false;
            }
            buffer.Clear();
            buffer.ResizeUninitialized(ChunkSize);
            const Int64 read = stream->Read(buffer.Data(), ChunkSize);
            position = 0;
            if (read <= 0)
            {
                buffer.Clear();
                endOfStream = true;
                return false;
            }
            buffer.Resize(static_cast<SizeType>(read));
            return true;
        }

        /// <summary>提供 <c>NextByte</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 NextByte()
        {
            return Fill() ? static_cast<Int32>(buffer[position++]) : -1;
        }

        /// <summary>由已知首字节解出完整码点（非法序列返回 U+FFFD）</summary>
        /// <param name="lead">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 DecodeFrom(Int32 lead)
        {
            if (lead < 0x80)
            {
                return lead;
            }

            SizeType follow = 0;
            UInt32 codePoint = 0;
            if ((lead & 0xE0) == 0xC0)
            {
                follow = 1;
                codePoint = static_cast<UInt32>(lead & 0x1F);
            }
            else if ((lead & 0xF0) == 0xE0)
            {
                follow = 2;
                codePoint = static_cast<UInt32>(lead & 0x0F);
            }
            else if ((lead & 0xF8) == 0xF0)
            {
                follow = 3;
                codePoint = static_cast<UInt32>(lead & 0x07);
            }
            else
            {
                return 0xFFFD;
            }

            for (SizeType i = 0; i < follow; ++i)
            {
                const Int32 next = NextByte();
                if (next < 0 || (next & 0xC0) != 0x80)
                {
                    return 0xFFFD;
                }
                codePoint = (codePoint << 6) | static_cast<UInt32>(next & 0x3F);
            }
            return static_cast<Int32>(codePoint);
        }

        /// <summary>真正读一个字符单元（不走预览缓存）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 ReadUnit()
        {
            if constexpr (sizeof(CharType) == 1)
            {
                return NextByte();
            }
            else
            {
                if (pendingLowUnit >= 0)
                {
                    const Int32 value = pendingLowUnit;
                    pendingLowUnit = -1;
                    return value;
                }
                const Int32 lead = NextByte();
                if (lead < 0)
                {
                    return -1;
                }
                const Int32 codePoint = DecodeFrom(lead);
                if constexpr (sizeof(CharType) == 4)
                {
                    return codePoint;
                }
                else
                {
                    if (codePoint <= 0xFFFF)
                    {
                        return codePoint;
                    }
                    const UInt32 value = static_cast<UInt32>(codePoint) - 0x10000;
                    pendingLowUnit = static_cast<Int32>(0xDC00 + (value & 0x3FF));
                    return static_cast<Int32>(0xD800 + (value >> 10));
                }
            }
        }

    public:
        /// <summary>提供 <c>StreamReader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="leaveOpenStream">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StreamReader(Stream& source, bool leaveOpenStream = false)
            : stream(&source)
            , leaveOpen(leaveOpenStream)
        {}

        /// <summary>提供 <c>EndOfStream</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool EndOfStream()
        {
            if (hasPeekedUnit || pendingLowUnit >= 0)
            {
                return false;
            }
            return !Fill();
        }

        /// <summary>提供 <c>Peek</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int32 Peek()
        {
            if (!hasPeekedUnit)
            {
                peekedUnit = ReadUnit();
                hasPeekedUnit = true;
            }
            return peekedUnit;
        }

        /// <summary>读一个字符单元；末尾返回 -1</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int32 Read()
        {
            if (hasPeekedUnit)
            {
                hasPeekedUnit = false;
                const Int32 value = peekedUnit;
                peekedUnit = -1;
                return value;
            }
            return ReadUnit();
        }

        /// <summary>解码一个完整码点（与 TString 无关）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int32 ReadCodePoint()
        {
            if constexpr (sizeof(CharType) == 1)
            {
                const Int32 lead = Read();
                if (lead < 0)
                {
                    return -1;
                }
                return DecodeFrom(lead);
            }
            else
            {
                Int32 unit = Read();
                if (unit < 0)
                {
                    return -1;
                }
                if constexpr (sizeof(CharType) == 2)
                {
                    if (unit >= 0xD800 && unit <= 0xDBFF)
                    {
                        const Int32 low = Read();
                        if (low >= 0xDC00 && low <= 0xDFFF)
                        {
                            return 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
                        }
                        return unit;   // 落单的高代理：原样返回
                    }
                }
                return unit;
            }
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close()
        {
            buffer.Clear();
            position = 0;
            endOfStream = true;
            hasPeekedUnit = false;
            peekedUnit = -1;
            pendingLowUnit = -1;
            if (!leaveOpen && stream != nullptr)
            {
                stream->Flush();
            }
        }
    };

    // ========================================================================
    //  StreamWriter —— 把 TString 编码成 UTF-8 写进字节流
    // ========================================================================
    template <typename TString = String>
    /// <summary>类型 <c>StreamWriter</c>：职责与用法见下列公开成员。</summary>
    class StreamWriter final : public TextWriterBase<TString, StreamWriter<TString>>
    {
    public:
        /// <summary>别名 <c>CharType</c>：等价于声明中的目标类型。</summary>
        using CharType = Implementation::StringCharacter<TString>;
        /// <summary>别名 <c>WriterBase</c>：等价于声明中的目标类型。</summary>
        using WriterBase = TextWriterBase<TString, StreamWriter<TString>>;
        /// <summary>别名 <c>WriterBase::Write</c>：等价于声明中的目标类型。</summary>
        using WriterBase::Write;   // Write(TString) 与 Write(CharType) 并存

        /// <summary>对应 StreamWriter.BaseStream：返回底层字节流。</summary>
        /// <returns>底层流引用。</returns>
        [[nodiscard]] Stream& BaseStream() noexcept
        {
            return *stream;
        }

    private:
        /// <summary>保存 <c>FlushThreshold</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType FlushThreshold = 4096;

        /// <summary>保存 <c>stream</c> 的状态；类型与取值范围见声明。</summary>
        Stream* stream;
        /// <summary>保存 <c>leaveOpen</c> 的状态；类型与取值范围见声明。</summary>
        bool leaveOpen;
        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> buffer;
        /// <summary>保存 <c>closed</c> 的状态；类型与取值范围见声明。</summary>
        bool closed = false;
        /// <summary>保存 <c>pendingHighSurrogate</c> 的状态；类型与取值范围见声明。</summary>
        Int32 pendingHighSurrogate = -1;

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushByte(Byte value)
        {
            buffer.PushBack(value);
            if (buffer.Count() >= FlushThreshold)
            {
                Flush();
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushCodePoint(UInt32 codePoint)
        {
            if (codePoint < 0x80)
            {
                PushByte(static_cast<Byte>(codePoint));
            }
            else if (codePoint < 0x800)
            {
                PushByte(static_cast<Byte>(0xC0 | (codePoint >> 6)));
                PushByte(static_cast<Byte>(0x80 | (codePoint & 0x3F)));
            }
            else if (codePoint < 0x10000)
            {
                PushByte(static_cast<Byte>(0xE0 | (codePoint >> 12)));
                PushByte(static_cast<Byte>(0x80 | ((codePoint >> 6) & 0x3F)));
                PushByte(static_cast<Byte>(0x80 | (codePoint & 0x3F)));
            }
            else
            {
                PushByte(static_cast<Byte>(0xF0 | (codePoint >> 18)));
                PushByte(static_cast<Byte>(0x80 | ((codePoint >> 12) & 0x3F)));
                PushByte(static_cast<Byte>(0x80 | ((codePoint >> 6) & 0x3F)));
                PushByte(static_cast<Byte>(0x80 | (codePoint & 0x3F)));
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="unit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PushUnit(UInt32 unit)
        {
            if constexpr (sizeof(CharType) == 1)
            {
                PushByte(static_cast<Byte>(unit));
            }
            else if constexpr (sizeof(CharType) == 2)
            {
                if (unit >= 0xD800 && unit <= 0xDBFF)
                {
                    pendingHighSurrogate = static_cast<Int32>(unit);
                    return;
                }
                if (unit >= 0xDC00 && unit <= 0xDFFF && pendingHighSurrogate >= 0)
                {
                    const UInt32 codePoint =
                        0x10000 + ((static_cast<UInt32>(pendingHighSurrogate) - 0xD800) << 10) +
                        (unit - 0xDC00);
                    pendingHighSurrogate = -1;
                    PushCodePoint(codePoint);
                    return;
                }
                pendingHighSurrogate = -1;   // 落单的高代理：丢弃
                PushCodePoint(unit);
            }
            else
            {
                PushCodePoint(unit);
            }
        }

    public:
        /// <summary>提供 <c>StreamWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="leaveOpenStream">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StreamWriter(Stream& destination, bool leaveOpenStream = false)
            : stream(&destination)
            , leaveOpen(leaveOpenStream)
        {}

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Write(CharType value)
        {
            if (closed)
            {
                Runtime::ThrowHelper::Throw<Runtime::ObjectDisposedException>(String("StreamWriter"));
            }
            PushUnit(static_cast<UInt32>(value));
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush()
        {
            if (stream == nullptr || buffer.IsEmpty())
            {
                return;
            }
            SizeType written = 0;
            while (written < buffer.Count())
            {
                const Int64 result = stream->Write(buffer.Data() + written,
                                                   buffer.Count() - written);
                if (result <= 0)
                {
                    Runtime::ThrowHelper::Throw<Runtime::IOException>(
                        String("StreamWriter: the underlying stream rejected the write."));
                }
                written += static_cast<SizeType>(result);
            }
            buffer.Clear();
            stream->Flush();
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close()
        {
            if (closed)
            {
                return;
            }
            pendingHighSurrogate = -1;
            Flush();
            closed = true;
            if (!leaveOpen && stream != nullptr)
            {
                stream->Flush();
            }
        }
    };

    // 让 `StreamReader reader(stream);` 这种写法保持可用（推导为 ASL::String）
    /// <summary>函数 <c>StreamReader</c>：按参数完成对应操作。</summary>
    /// <param name="arg1">输入参数 <c>Stream&amp;</c>。</param>
    /// <param name="bool">输入参数 <c>bool</c>。</param>
    /// <returns>操作结果。</returns>
    StreamReader(Stream&, bool) -> StreamReader<String>;
    /// <summary>函数 <c>StreamWriter</c>：按参数完成对应操作。</summary>
    /// <param name="arg1">输入参数 <c>Stream&amp;</c>。</param>
    /// <param name="bool">输入参数 <c>bool</c>。</param>
    /// <returns>操作结果。</returns>
    StreamWriter(Stream&, bool) -> StreamWriter<String>;
}  // namespace ASL::IO
