// ASL/Formats/PostgresStartup.h
// PostgreSQL 启动包（长度 + 协议版本 + 键值参数）
#ifndef ASL_FORMATS_POSTGRESSTARTUP_H
#define ASL_FORMATS_POSTGRESSTARTUP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PostgreSQL 启动包字段。</summary>
    struct PostgresStartupInfo
    {
        /// <summary>报文总长度，大端 4 字节且含长度自身。</summary>
        UInt32 MessageLength = 0;
        /// <summary>协议版本号，3.0 为 196608。</summary>
        UInt32 ProtocolVersion = 0;
        /// <summary>user 参数。</summary>
        String User;
        /// <summary>database 参数。</summary>
        String Database;
        /// <summary>application_name 参数。</summary>
        String ApplicationName;
        /// <summary>参数键值对条数。</summary>
        SizeType ParameterCount = 0;
    };

    /// <summary>PostgreSQL 启动包解析器。</summary>
    class PostgresStartup final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PostgresStartup() = delete;
        /// <summary>解析启动包。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>魔数与协议版本匹配时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, PostgresStartupInfo& info)
        {
            if (data == nullptr || length < 9) { return false; }
            const UInt32 messageLength = ReadBig32(data);
            if (messageLength < 9 || messageLength > length) { return false; }
            const UInt32 version = ReadBig32(data + 4);
            if (!IsVersion30(version)) { return false; }
            PostgresStartupInfo result;
            result.MessageLength = messageLength;
            result.ProtocolVersion = version;
            SizeType offset = 8;
            const SizeType end = static_cast<SizeType>(messageLength);
            while (offset < end)
            {
                StringView key;
                if (!ReadCString(data, end, offset, key) || key.IsEmpty()) { break; }
                StringView value;
                if (!ReadCString(data, end, offset, value)) { break; }
                ++result.ParameterCount;
                if (key.Equals(StringView("user"))) { result.User = String(value); }
                else if (key.Equals(StringView("database"))) { result.Database = String(value); }
                else if (key.Equals(StringView("application_name"))) { result.ApplicationName = String(value); }
            }
            info = std::move(result);
            return true;
        }
        /// <summary>判断协议版本是否为 3.0。</summary>
        /// <param name="version">协议版本号。</param>
        /// <returns>等于 196608 时返回 true。</returns>
        [[nodiscard]] static bool IsVersion30(UInt32 version) noexcept
        {
            return version == 196608u;
        }
    private:
        /// <summary>按大端读取 4 字节整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>主机序数值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                 | (static_cast<UInt32>(data[1]) << 16)
                 | (static_cast<UInt32>(data[2]) << 8)
                 | static_cast<UInt32>(data[3]);
        }
        /// <summary>读取以 NUL 结尾的字符串并推进偏移。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="end">报文结束偏移。</param>
        /// <param name="offset">读写偏移。</param>
        /// <param name="value">输出视图。</param>
        /// <returns>找到 NUL 时返回 true。</returns>
        static bool ReadCString(const Byte* data, SizeType end, SizeType& offset, StringView& value) noexcept
        {
            const SizeType start = offset;
            while (offset < end && data[offset] != 0) { ++offset; }
            if (offset >= end) { return false; }
            value = StringView(reinterpret_cast<const char*>(data) + start, offset - start);
            ++offset;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_POSTGRESSTARTUP_H
