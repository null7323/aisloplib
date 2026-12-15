#pragma once

// ============================================================================
//  ASL/Formats/IccProfile.h
//  ICC 色彩配置文件头与标签表解析
//
//  背景
//  --------------------------------------------------------------------------
//  ICC 配置文件以 128 字节头开始：配置文件大小、CMM、版本、设备类别、
//  色彩空间、PCS、创建时间、acsp 签名、平台、标志、厂商/型号、属性、
//  渲染意图、D50 光源 XYZ（s15Fixed16）与 16 字节 ID。头之后是标签表：
//  4 字节数量加每项 12 字节（签名、偏移、大小），标签数据紧随其后。
//  本模块只解析头与标签索引，不解释具体标签类型内容。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 文件至少 132 字节，头部声明的大小必须等于实际字节数；
//  * 偏移 36 的签名必须为 acsp；
//  * 标签数量上限 256，标签表必须落在文件内；
//  * 每个标签偏移不小于 132、大小至少 8，且偏移加大小不越界；
//  * s15Fixed16 光源值按 有符号32位/65536 解释。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 ICC 标签索引项。</summary>
    struct IccTag final
    {
        /// <summary>四字符签名。</summary>
        std::string Signature;
        /// <summary>数据偏移。</summary>
        UInt32 Offset = 0;
        /// <summary>数据大小。</summary>
        UInt32 Size = 0;
    };

    /// <summary>解析后的 ICC 配置文件。</summary>
    struct IccProfile final
    {
        /// <summary>版本原始值。</summary>
        UInt32 Version = 0;
        /// <summary>设备类别（如 mntr）。</summary>
        std::string DeviceClass;
        /// <summary>数据色彩空间（如 RGB ）。</summary>
        std::string ColorSpace;
        /// <summary>PCS（如 XYZ ）。</summary>
        std::string Pcs;
        /// <summary>渲染意图原始值。</summary>
        UInt32 RenderingIntent = 0;
        /// <summary>D50 光源 XYZ。</summary>
        float Illuminant[3] = {0.0f, 0.0f, 0.0f};
        /// <summary>标签索引。</summary>
        std::vector<IccTag> Tags;
    };

    /// <summary>ICC 头与标签表解析。</summary>
    class IccCodec final
    {
    public:
        /// <summary>头长度。</summary>
        static constexpr SizeType HeaderSize = 128;
        /// <summary>标签数量上限。</summary>
        static constexpr SizeType MaximumTags = 256;

        /// <summary>构造 <c>IccCodec</c>：按参数初始化实例。</summary>
        IccCodec() = delete;

        /// <summary>解析 ICC 配置文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="profile">输出；失败时保持原值。</param>
        /// <returns>头、签名与标签表都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        IccProfile& profile)
        {
            if (data == nullptr || size < HeaderSize + 4)
            {
                return false;
            }
            if (ReadUInt32(data) != size)
            {
                return false;
            }
            if (data[36] != 'a' || data[37] != 'c' || data[38] != 's'
                || data[39] != 'p')
            {
                return false;
            }
            const SizeType tagCount = ReadUInt32(data + HeaderSize);
            if (tagCount > MaximumTags
                || HeaderSize + 4 + tagCount * 12 > size)
            {
                return false;
            }
            IccProfile parsed;
            parsed.Version = ReadUInt32(data + 8);
            parsed.DeviceClass = ReadSignature(data + 12);
            parsed.ColorSpace = ReadSignature(data + 16);
            parsed.Pcs = ReadSignature(data + 20);
            parsed.RenderingIntent = ReadUInt32(data + 64);
            for (SizeType index = 0; index < 3; ++index)
            {
                const Int32 fixed = static_cast<Int32>(
                    ReadUInt32(data + 68 + index * 4));
                parsed.Illuminant[index] =
                    static_cast<float>(fixed) / 65536.0f;
            }
            parsed.Tags.reserve(tagCount);
            for (SizeType index = 0; index < tagCount; ++index)
            {
                const UInt8* entry = data + HeaderSize + 4 + index * 12;
                IccTag tag;
                tag.Signature = ReadSignature(entry);
                tag.Offset = ReadUInt32(entry + 4);
                tag.Size = ReadUInt32(entry + 8);
                if (tag.Offset < HeaderSize + 4
                    || tag.Size < 8
                    || tag.Offset > size
                    || tag.Size > size - tag.Offset)
                {
                    return false;
                }
                parsed.Tags.push_back(std::move(tag));
            }
            profile = std::move(parsed);
            return true;
        }

    private:
        /// <summary>读四字符签名。</summary>
        [[nodiscard]] static std::string ReadSignature(const UInt8* data)
        {
            return std::string(reinterpret_cast<const char*>(data), 4);
        }

        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }
    };
}  // namespace ASL::Formats
