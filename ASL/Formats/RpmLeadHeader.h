// ASL/Formats/RpmLeadHeader.h
// RPM lead 头解析
#ifndef ASL_FORMATS_RPMLEADHEADER_H
#define ASL_FORMATS_RPMLEADHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>RPM lead 头解析工具。</summary>
    class RpmLeadHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RpmLeadHeader() = delete;
        /// <summary>RPM lead 信息。</summary>
        struct Info
        {
            /// <summary>主版本号。</summary>
            UInt8 Major = 0;
            /// <summary>次版本号。</summary>
            UInt8 Minor = 0;
            /// <summary>包类型码。</summary>
            UInt16 PackageType = 0;
            /// <summary>架构编号。</summary>
            UInt16 Architecture = 0;
            /// <summary>是否为源码包。</summary>
            bool IsSource = false;
            /// <summary>解析是否成功。</summary>
            bool Valid = false;
        };
        /// <summary>返回 lead 固定长度。</summary>
        /// <returns>96 字节。</returns>
        [[nodiscard]] static SizeType HeaderSize() noexcept { return 96; }
        /// <summary>判断数据是否为 RPM lead。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 96) { return false; }
            return data[0] == 0xED && data[1] == 0xAB && data[2] == 0xEE && data[3] == 0xDB;
        }
        /// <summary>解析 RPM lead。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType length, Info& info) noexcept
        {
            info = Info();
            if (!IsValid(data, length)) { return false; }
            info.Major = data[4];
            info.Minor = data[5];
            info.PackageType = static_cast<UInt16>((data[6] << 8) | data[7]);
            info.Architecture = static_cast<UInt16>((data[8] << 8) | data[9]);
            info.IsSource = info.PackageType == 1;
            info.Valid = true;
            return true;
        }
        /// <summary>提取偏移 10 处的 NUL 结尾包名（最多 66 字节）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="name">输出字符串（先清空）。</param>
        /// <returns>名称长度；数据非法返回 0。</returns>
        static SizeType ExtractName(const UInt8* data, SizeType length, String& name)
        {
            name.Clear();
            name.Reserve(length);
            if (!IsValid(data, length)) { return 0; }
            for (SizeType i = 0; i < 66 && 10 + i < length; ++i)
            {
                const char ch = static_cast<char>(data[10 + i]);
                if (ch == 0) { break; }
                name.PushBack(ch);
            }
            return name.Length();
        }
        /// <summary>返回包类型名称。</summary>
        /// <param name="packageType">类型码。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView PackageTypeName(UInt16 packageType) noexcept
        {
            if (packageType == 0) { return StringView("Binary"); }
            if (packageType == 1) { return StringView("Source"); }
            return StringView("Unknown");
        }
    };
}
#endif  // ASL_FORMATS_RPMLEADHEADER_H
