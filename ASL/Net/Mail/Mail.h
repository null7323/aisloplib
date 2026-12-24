#pragma once

// ============================================================================
//  ASL/Net/Mail/Mail.h
//  邮件发送（对应 System.Net.Mail）
//
//    MailAddress   —— 地址 + 显示名，"Name <user@host>" 形式
//    MailMessage   —— 发件人 / 收件人 / 抄送 / 密送 / 主题 / 正文（纯文本或 HTML）
//    SmtpException —— SMTP 应答码异常
//    SmtpClient    —— 最小 SMTP 客户端：EHLO / AUTH LOGIN / MAIL / RCPT / DATA
//
//  用法
//  --------------------------------------------------------------------------
//      MailMessage message;
//      message.SetFrom(MailAddress(String("a@example.com"), String("Alice")));
//      message.AddTo(MailAddress(String("b@example.com")));
//      message.SetSubject(String("Hello"));
//      message.SetBody(String("This is a test."));
//
//      SmtpClient client;
//      client.SetHost(String("127.0.0.1"));
//      client.SetPort(2525);
//      client.Send(message);
//
//  支持 / 不支持
//  --------------------------------------------------------------------------
//  * 支持：纯文本与 HTML 正文、多收件人、AUTH LOGIN 认证、8BITMIME 文本；
//  * 不支持：TLS（EnableSsl 会抛 NotSupportedException）、附件、MIME 多段、
//    服务器投递队列（本类只负责一次 SMTP 会话）。
// ============================================================================

#include "../../Buffers/Text/Base64.h"
#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Network/Dns.h"
#include "../../Network/Tcp.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

#include <utility>

namespace ASL::Net::Mail
{
    /// <summary>别名 <c>ASL::Network::IoStatus</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::IoStatus;

    // ========================================================================
    //  MailAddress
    // ========================================================================
    /// <summary>类型 <c>MailAddress</c>：职责与用法见下列公开成员。</summary>
    class MailAddress
    {
    private:
        /// <summary>保存 <c>address</c> 的状态；类型与取值范围见声明。</summary>
        String address;
        /// <summary>保存 <c>displayName</c> 的状态；类型与取值范围见声明。</summary>
        String displayName;

    public:
        /// <summary>提供 <c>MailAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MailAddress() = default;

        /// <summary>提供 <c>MailAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="mailAddress">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit MailAddress(const String& mailAddress)
            : address(mailAddress)
        {}

        /// <summary>提供 <c>MailAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="mailAddress">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MailAddress(const String& mailAddress, const String& name)
            : address(mailAddress)
            , displayName(name)
        {}

        /// <summary>提供 <c>Address</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Address() const noexcept { return address; }
        /// <summary>提供 <c>DisplayName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& DisplayName() const noexcept { return displayName; }

        /// <summary>设置 <c>SetAddress</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAddress(const String& value) { address = value; }
        /// <summary>设置 <c>SetDisplayName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetDisplayName(const String& value) { displayName = value; }

        /// <summary>形如 "Alice &lt;a@example.com&gt;"；没有显示名时就是裸地址</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToString() const
        {
            if (displayName.IsEmpty())
            {
                return address;
            }
            return String("\"") + displayName + String("\" <") + address + String(">");
        }

        /// <summary>粗略校验：必须有且只有一个 '@'，且两侧非空、域名含点</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsValid() const
        {
            SizeType at = InvalidIndex;
            Int32 atCount = 0;
            const SizeType addressLength = address.Length();
            for (SizeType i = 0; i < addressLength; ++i)
            {
                if (address[i] == '@')
                {
                    at = i;
                    ++atCount;
                }
            }
            if (atCount != 1 || at == 0 || at + 1 >= address.Length())
            {
                return false;
            }
            bool hasDot = false;
            for (SizeType i = at + 1; i < address.Length(); ++i)
            {
                if (address[i] == '.')
                {
                    hasDot = true;
                }
                if (address[i] == ' ' || address[i] == '<' || address[i] == '>')
                {
                    return false;
                }
            }
            return hasDot;
        }
    };

    // ========================================================================
    //  MailMessage
    // ========================================================================
    /// <summary>类型 <c>MailMessage</c>：职责与用法见下列公开成员。</summary>
    class MailMessage
    {
    private:
        /// <summary>保存 <c>from</c> 的状态；类型与取值范围见声明。</summary>
        MailAddress from;
        /// <summary>保存 <c>to</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<MailAddress> to;
        /// <summary>保存 <c>cc</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<MailAddress> cc;
        /// <summary>保存 <c>bcc</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<MailAddress> bcc;
        /// <summary>保存 <c>subject</c> 的状态；类型与取值范围见声明。</summary>
        String subject;
        /// <summary>保存 <c>body</c> 的状态；类型与取值范围见声明。</summary>
        String body;
        /// <summary>保存 <c>bodyIsHtml</c> 的状态；类型与取值范围见声明。</summary>
        bool bodyIsHtml;

    public:
        /// <summary>提供 <c>MailMessage</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MailMessage() noexcept
            : bodyIsHtml(false)
        {}

        /// <summary>设置 <c>SetFrom</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetFrom(const MailAddress& value) { from = value; }
        /// <summary>从输入构造或解析出 <c>From</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const MailAddress& From() const noexcept { return from; }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddTo(const MailAddress& value) { to.PushBack(value); }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddCc(const MailAddress& value) { cc.PushBack(value); }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddBcc(const MailAddress& value) { bcc.PushBack(value); }

        /// <summary>提供 <c>To</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] const Collections::List<MailAddress>& To() const noexcept { return to; }
        /// <summary>提供 <c>Cc</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<MailAddress>& Cc() const noexcept { return cc; }
        /// <summary>提供 <c>Bcc</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<MailAddress>& Bcc() const noexcept { return bcc; }

        /// <summary>设置 <c>SetSubject</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSubject(const String& value) { subject = value; }
        /// <summary>设置 <c>SetBody</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetBody(const String& value) { body = value; }
        /// <summary>设置 <c>SetIsBodyHtml</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetIsBodyHtml(bool value) { bodyIsHtml = value; }

        /// <summary>提供 <c>Subject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Subject() const noexcept { return subject; }
        /// <summary>提供 <c>Body</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Body() const noexcept { return body; }
        /// <summary>判断 <c>IsBodyHtml</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsBodyHtml() const noexcept { return bodyIsHtml; }

        /// <summary>所有收件人（To + Cc + Bcc），用于 RCPT TO</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] Collections::List<MailAddress> AllRecipients() const
        {
            Collections::List<MailAddress> recipients;
            const SizeType toCount = to.Count();
            for (SizeType i = 0; i < toCount; ++i) recipients.PushBack(to[i]);
            const SizeType ccCount = cc.Count();
            for (SizeType i = 0; i < ccCount; ++i) recipients.PushBack(cc[i]);
            const SizeType bccCount = bcc.Count();
            for (SizeType i = 0; i < bccCount; ++i) recipients.PushBack(bcc[i]);
            return recipients;
        }

        /// <summary>生成 RFC 5322 消息（头部 + 空行 + 正文，CRLF 换行）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ToRfc5322() const
        {
            StringBuilder builder;
            AppendHeader(builder, "From", from.ToString());
            if (!to.IsEmpty())
            {
                AppendAddressList(builder, "To", to);
            }
            if (!cc.IsEmpty())
            {
                AppendAddressList(builder, "Cc", cc);
            }
            // Bcc 不出现在头部（收件人不可见），只参与 RCPT TO
            AppendHeader(builder, "Subject", subject);
            AppendHeader(builder, "MIME-Version", String("1.0"));
            AppendHeader(builder, "Content-Type",
                         bodyIsHtml ? String("text/html; charset=utf-8")
                                    : String("text/plain; charset=utf-8"));
            AppendHeader(builder, "Content-Transfer-Encoding", String("8bit"));
            builder.Append("\r\n");
            builder.Append(body.CStr(), body.Length());
            builder.Append("\r\n");
            return builder.ToStringMove();
        }

    private:
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendHeader(StringBuilder& builder, const char* name, const String& value)
        {
            builder.Append(name);
            builder.Append(": ");
            builder.Append(value.CStr(), value.Length());
            builder.Append("\r\n");
        }

        static void AppendAddressList(StringBuilder& builder, const char* name,
                                      const Collections::List<MailAddress>& addresses)
        {
            StringBuilder list;
            for (SizeType i = 0; i < addresses.Count(); ++i)
            {
                if (i > 0)
                {
                    list.Append(", ");
                }
                String text = addresses[i].ToString();
                list.Append(text.CStr(), text.Length());
            }
            AppendHeader(builder, name, list.ToString());
        }
    };

    // ========================================================================
    //  SmtpException
    // ========================================================================
    /// <summary>类型 <c>SmtpException</c>：职责与用法见下列公开成员。</summary>
    class SmtpException : public Runtime::Exception
    {
    private:
        /// <summary>保存 <c>statusCode</c> 的状态；类型与取值范围见声明。</summary>
        Int32 statusCode;

    public:
        /// <summary>提供 <c>SmtpException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="code">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmtpException(Int32 code, const String& message)
            : Runtime::Exception(message)
            , statusCode(code)
        {}

        /// <summary>提供 <c>StatusCode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 StatusCode() const noexcept
        {
            return statusCode;
        }
    };

    // ========================================================================
    //  SmtpClient
    // ========================================================================
    /// <summary>类型 <c>SmtpClient</c>：职责与用法见下列公开成员。</summary>
    class SmtpClient
    {
    private:
        /// <summary>保存 <c>host</c> 的状态；类型与取值范围见声明。</summary>
        String host;
        /// <summary>保存 <c>port</c> 的状态；类型与取值范围见声明。</summary>
        Int32 port;
        /// <summary>保存 <c>userName</c> 的状态；类型与取值范围见声明。</summary>
        String userName;
        /// <summary>保存 <c>userPassword</c> 的状态；类型与取值范围见声明。</summary>
        String userPassword;
        /// <summary>保存 <c>enableSsl</c> 的状态；类型与取值范围见声明。</summary>
        bool enableSsl;
        /// <summary>保存 <c>timeoutMilliseconds</c> 的状态；类型与取值范围见声明。</summary>
        Int32 timeoutMilliseconds;

        /// <summary>AUTH LOGIN 用的 base64（只处理 ASCII 凭据）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String EncodeBase64(const String& text)
        {
            static constexpr char Table[] =
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            StringBuilder builder;
            SizeType index = 0;
            while (index + 2 < text.Length())
            {
                UInt32 value = (static_cast<UInt32>(static_cast<Byte>(text[index])) << 16) |
                               (static_cast<UInt32>(static_cast<Byte>(text[index + 1])) << 8) |
                               static_cast<UInt32>(static_cast<Byte>(text[index + 2]));
                builder.Append(Table[(value >> 18) & 0x3F]);
                builder.Append(Table[(value >> 12) & 0x3F]);
                builder.Append(Table[(value >> 6) & 0x3F]);
                builder.Append(Table[value & 0x3F]);
                index += 3;
            }
            SizeType remaining = text.Length() - index;
            if (remaining == 1)
            {
                UInt32 value = static_cast<UInt32>(static_cast<Byte>(text[index])) << 16;
                builder.Append(Table[(value >> 18) & 0x3F]);
                builder.Append(Table[(value >> 12) & 0x3F]);
                builder.Append("==");
            }
            else if (remaining == 2)
            {
                UInt32 value = (static_cast<UInt32>(static_cast<Byte>(text[index])) << 16) |
                               (static_cast<UInt32>(static_cast<Byte>(text[index + 1])) << 8);
                builder.Append(Table[(value >> 18) & 0x3F]);
                builder.Append(Table[(value >> 12) & 0x3F]);
                builder.Append(Table[(value >> 6) & 0x3F]);
                builder.Append('=');
            }
            return builder.ToStringMove();
        }

        /// <summary>读一行（以 CRLF 结尾），去掉行尾</summary>
        /// <param name="client">其类型与用途由方法签名决定。</param>
        /// <param name="line">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool ReadLine(Network::TcpClient& client, String& line)
        {
            StringBuilder builder;
            char character = 0;
            while (true)
            {
                IoStatus status = client.Receive(&character, 1);
                if (!status.IsSuccess() || status.Transferred == 0)
                {
                    return false;
                }
                if (character == '\n')
                {
                    break;
                }
                if (character != '\r')
                {
                    builder.Append(character);
                }
            }
            line = builder.ToString();
            return true;
        }

        /// <summary>读取一条（可能多行的）应答，返回状态码</summary>
        /// <param name="client">其类型与用途由方法签名决定。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 ReadResponse(Network::TcpClient& client, String& message)
        {
            Int32 code = 0;
            message = String();
            while (true)
            {
                String line;
                if (!ReadLine(client, line))
                {
                    return -1;
                }
                if (line.Length() < 3)
                {
                    continue;
                }
                code = (line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0');
                if (line.Length() > 4)
                {
                    if (!message.IsEmpty())
                    {
                        message = message + String(" ");
                    }
                    message = message + line.SubString(4);
                }
                // 多行应答：第 4 个字符是 '-' 表示还有后续
                if (line.Length() > 3 && line[3] == '-')
                {
                    continue;
                }
                return code;
            }
        }

        /// <summary>提供 <c>SendLine</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="client">其类型与用途由方法签名决定。</param>
        /// <param name="line">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool SendLine(Network::TcpClient& client, const String& line)
        {
            String payload = line + String("\r\n");
            IoStatus status = client.Send(payload.CStr(), payload.Length());
            return status.IsSuccess();
        }

        /// <summary>提供 <c>Expect</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="client">其类型与用途由方法签名决定。</param>
        /// <param name="expected">其类型与用途由方法签名决定。</param>
        /// <param name="stage">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Expect(Network::TcpClient& client, Int32 expected, const char* stage)
        {
            String message;
            Int32 code = ReadResponse(client, message);
            if (code != expected)
            {
                Runtime::ThrowHelper::Throw<SmtpException>(
                    code, String("SMTP ") + String(stage) + String(" failed: ") + message);
            }
        }

    public:
        /// <summary>提供 <c>SmtpClient</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SmtpClient()
            : host(String("localhost"))
            , port(25)
            , enableSsl(false)
            , timeoutMilliseconds(10000)
        {}

        /// <summary>设置 <c>SetHost</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetHost(const String& value) { host = value; }
        /// <summary>设置 <c>SetPort</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPort(Int32 value) { port = value; }
        /// <summary>设置 <c>SetCredentials</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="password">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCredentials(const String& name, const String& password)
        {
            userName = name;
            userPassword = password;
        }

        /// <summary>本实现不支持 TLS：显式调用会抛 NotSupportedException</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetEnableSsl(bool value)
        {
            if (value)
            {
                Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
                    String("SMTP over TLS is not supported by this implementation"));
            }
            enableSsl = false;
        }

        /// <summary>设置 <c>SetTimeout</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTimeout(Int32 milliseconds) { timeoutMilliseconds = milliseconds; }

        /// <summary>提供 <c>Host</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Host() const noexcept { return host; }
        /// <summary>提供 <c>Port</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Port() const noexcept { return port; }

        /// <summary>执行一次完整的 SMTP 会话</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Send(const MailMessage& message)
        {
            if (!message.From().IsValid())
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(
                    String("Invalid sender address: ") + message.From().Address());
            }
            Collections::List<MailAddress> recipients = message.AllRecipients();
            if (recipients.IsEmpty())
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("MailMessage has no recipients"));
            }

            Network::IPEndPoint server;
            if (!Network::Dns::TryResolve(host.CStr(), static_cast<UInt16>(port), server))
            {
                Runtime::ThrowHelper::Throw<SmtpException>(
                    -1, String("Cannot resolve SMTP host: ") + host);
            }

            Network::TcpClient client;
            if (client.Connect(server, timeoutMilliseconds) != Network::SocketError::None)
            {
                Runtime::ThrowHelper::Throw<SmtpException>(
                    -1, String("Cannot connect to SMTP server: ") + host);
            }
            client.SetReceiveTimeout(timeoutMilliseconds);
            client.SetSendTimeout(timeoutMilliseconds);

            Expect(client, 220, "greeting");

            String reply;
            SendLine(client, String("EHLO xcl"));
            (void)ReadResponse(client, reply);
            if (reply.IsEmpty())
            {
                SendLine(client, String("HELO xcl"));
                Expect(client, 250, "HELO");
            }

            if (!userName.IsEmpty())
            {
                SendLine(client, String("AUTH LOGIN"));
                Expect(client, 334, "AUTH");
                SendLine(client, EncodeBase64(userName));
                Expect(client, 334, "AUTH username");
                SendLine(client, EncodeBase64(userPassword));
                Expect(client, 235, "AUTH password");
            }

            SendLine(client, String("MAIL FROM:<") + message.From().Address() + String(">"));
            Expect(client, 250, "MAIL FROM");

            for (SizeType i = 0; i < recipients.Count(); ++i)
            {
                SendLine(client, String("RCPT TO:<") + recipients[i].Address() + String(">"));
                Expect(client, 250, "RCPT TO");
            }

            SendLine(client, String("DATA"));
            Expect(client, 354, "DATA");

            // 点填充：行首的 '.' 需要再补一个 '.'，否则会被当成结束标记
            String payload = message.ToRfc5322();
            StringBuilder escaped;
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                if (payload[i] == '\n' && i + 1 < payload.Length() && payload[i + 1] == '.')
                {
                    escaped.Append('\n');
                    escaped.Append('.');
                    continue;
                }
                escaped.Append(payload[i]);
            }
            String escapedText = escaped.ToString();
            IoStatus bodyStatus = client.Send(escapedText.CStr(), escapedText.Length());
            if (!bodyStatus.IsSuccess())
            {
                Runtime::ThrowHelper::Throw<SmtpException>(-1, String("Cannot send message body"));
            }
            if (!SendLine(client, String(".")))
            {
                Runtime::ThrowHelper::Throw<SmtpException>(-1, String("Cannot finish message"));
            }
            Expect(client, 250, "message");

            SendLine(client, String("QUIT"));
            (void)ReadResponse(client, reply);
            client.Close();
        }
    };
}  // namespace ASL::Net::Mail
