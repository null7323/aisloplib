// ASL/Formats/UdfVolumeDescriptor.h
// UDF 卷描述符标签解析
#ifndef ASL_FORMATS_UDFVOLUMEDESCRIPTOR_H
#define ASL_FORMATS_UDFVOLUMEDESCRIPTOR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>UDF 卷描述符标签解析内核。</summary>
    class UdfVolumeDescriptor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UdfVolumeDescriptor() = delete;
        /// <summary>在偏移 1..5 匹配 UDF 标识符。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="text">5 字符标识符。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool HasIdentifier(const UInt8* data, SizeType length, const char* text) noexcept
        {
            if (data == nullptr || length < 16) { return false; }
            if (length < 21) { return false; }
            for (SizeType i = 0; i < 5; ++i)
            {
                if (data[16 + i] != static_cast<UInt8>(text[i])) { return false; }
            }
            return true;
        }
        /// <summary>读取 16 位描述符标签号。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>标签号，长度不足返回 0。</returns>
        [[nodiscard]] static UInt16 TagId(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 2) { return 0; }
            return static_cast<UInt16>(data[0] | (static_cast<UInt16>(data[1]) << 8));
        }
        /// <summary>判断是否为 NSR02/NSR03 主卷描述符。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>是卷描述符返回 true。</returns>
        [[nodiscard]] static bool IsVolumeDescriptor(const UInt8* data, SizeType length) noexcept
        {
            return HasIdentifier(data, length, "NSR02") || HasIdentifier(data, length, "NSR03");
        }
    };
}
#endif  // ASL_FORMATS_UDFVOLUMEDESCRIPTOR_H
