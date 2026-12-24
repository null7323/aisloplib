// ============================================================================
//  ASL/Formats/FixProtocol.h
//  FIX（Financial Information eXchange）消息读写
//
//    * 解析 SOH(0x01) 或竖线 | 分隔的 tag=value 字段；
//    * 解析并校验尾部 10=checksum（256 取模，写入时自动重算）；
//    * 字段语法或校验和错误报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_FIXPROTOCOL_H
#define ASL_FORMATS_FIXPROTOCOL_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>FIX 字段。</summary>
    struct FixField final
    {
        /// <summary>数字标签（如 8、35、10）。</summary>
        Int32 Tag = 0;
        /// <summary>字段值。</summary>
        String Value;
    };

    /// <summary>FIX 消息。</summary>
    struct FixMessage final
    {
        /// <summary>字段列表（可含尾部 10 字段）。</summary>
        Collections::List<FixField> Fields;
    };

    /// <summary>FIX 消息解析与写出。</summary>
    class FixProtocol final
    {
    public:
        /// <summary>解析 FIX 文本。</summary>
        /// <param name="text">输入文本（SOH 或 | 分隔）。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, FixMessage& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            FixMessage message;
            SizeType i = 0;
            SizeType checksumStart = InvalidIndex;
            Int32 declaredChecksum = -1;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const SizeType fieldStart = i;
                const SizeType equals = text.IndexOf('=', i);
                if (equals == InvalidIndex) { return Fail(error, "missing ="); }
                Int32 tag = 0;
                if (!ParseInt(StringView(text.Data() + i, equals - i), tag) || tag <= 0)
                {
                    return Fail(error, "invalid tag");
                }
                for (i = equals + 1; i < text.Length() && text[i] != '\x01' && text[i] != '|'; ++i)
                {
                }
                FixField field;
                field.Tag = tag;
                field.Value = String(StringView(text.Data() + equals + 1, i - equals - 1));
                if (tag == 10)
                {
                    if (!ParseInt(StringView(field.Value), declaredChecksum) ||
                        declaredChecksum < 0 || declaredChecksum > 255)
                    {
                        return Fail(error, "invalid checksum");
                    }
                    checksumStart = fieldStart;
                    message.Fields.PushBack(std::move(field));
                    if (i < text.Length()) { ++i; }
                    break;
                }
                message.Fields.PushBack(std::move(field));
                if (i < text.Length()) { ++i; }
            }
            if (message.Fields.Count() == 0) { return Fail(error, "empty message"); }
            if (checksumStart != InvalidIndex)
            {
                UInt32 sum = 0;
                for (SizeType k = 0; k < checksumStart; ++k)
                {
                    sum += static_cast<unsigned char>(text[k]);
                }
                if (static_cast<Int32>(sum % 256u) != declaredChecksum)
                {
                    return Fail(error, "checksum mismatch");
                }
            }
            output = std::move(message);
            return true;
        }

        /// <summary>写出 FIX 消息（SOH 分隔，自动重算 tag 10）。</summary>
        /// <param name="message">FIX 消息。</param>
        /// <param name="separator">分隔符（默认 SOH 0x01，可用 |）。</param>
        /// <returns>FIX 文本；非法字段时返回空串。</returns>
        [[nodiscard]] static String Write(const FixMessage& message, char separator = '\x01')
        {
            if (message.Fields.Count() == 0) { return String(); }
            if (separator != '\x01' && separator != '|') { return String(); }
            String output;
            UInt32 sum = 0;
            for (const FixField& field : message.Fields)
            {
                if (field.Tag <= 0 || field.Tag == 10) { continue; }
                AppendInt(output, field.Tag);
                output.PushBack('=');
                output.Append(field.Value);
                output.PushBack(separator);
            }
            if (output.IsEmpty()) { return String(); }
            for (SizeType i = 0; i < output.Length(); ++i)
            {
                sum += static_cast<unsigned char>(output[i]);
            }
            output.Append(String("10="));
            AppendInt(output, static_cast<Int32>(sum % 256u));
            output.PushBack(separator);
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& output)
        {
            if (text.IsEmpty()) { return false; }
            Int64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                value = value * 10 + (text[i] - '0');
                if (value > 2147483647LL) { return false; }
            }
            output = static_cast<Int32>(value);
            return true;
        }

        static void AppendInt(String& output, Int32 value)
        {
            char buffer[16];
            int n = 0;
            if (value == 0) { buffer[n++] = '0'; }
            while (value > 0)
            {
                buffer[n++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (n > 0) { output.PushBack(buffer[--n]); }
        }
    };
}  // namespace ASL::Formats
#endif
