#pragma once

// ============================================================================
//  ASL/Formats/GlbFile.h
//  GLB（glTF 2.0 二进制容器）解析与写出
//
//  背景
//  --------------------------------------------------------------------------
//  GLB 由 12 字节头（魔数 glTF、版本 2、总长度）和若干块组成；每块 8 字节头
//  （4 字节长度、4 字节类型）加数据，长度必须是 4 的倍数。第一块必须是 JSON，
//  第二块可选为 BIN；未知块按规范忽略。JSON 尾部常用空格填充，BIN 尾部用 0。
//  本模块只处理容器与块边界，不解析 glTF JSON 语义或访问器数据。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 魔数必须为 glTF、版本必须为 2、总长度必须等于实际字节数；
//  * 块长度必须是 4 的倍数且不得越过文件；必须恰有一个 JSON 块且位于首位；
//  * BIN 块最多一个且必须位于第二块；未知块允许出现在其后；
//  * JSON 去掉尾部空白/零后必须非空并以左花括号开始；
//  * 写出时 JSON 用空格、BIN 用零补齐到 4 字节边界。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 GLB 容器。</summary>
    struct GlbFile final
    {
        /// <summary>JSON 文本（已去掉尾部填充）。</summary>
        std::string Json;
        /// <summary>BIN 数据（含块内补齐的零字节；无 BIN 块时为空）。</summary>
        std::vector<UInt8> Binary;
        /// <summary>是否存在 BIN 块。</summary>
        bool HasBinary = false;
    };

    /// <summary>GLB 解析与写出。</summary>
    class GlbCodec final
    {
    public:
        /// <summary>头部长度。</summary>
        static constexpr SizeType HeaderSize = 12;
        /// <summary>块头长度。</summary>
        static constexpr SizeType ChunkHeaderSize = 8;
        /// <summary>魔数（小端）。</summary>
        static constexpr UInt32 Magic = 0x46546C67u;
        /// <summary>JSON 块类型（小端）。</summary>
        static constexpr UInt32 JsonType = 0x4E4F534Au;
        /// <summary>BIN 块类型（小端）。</summary>
        static constexpr UInt32 BinType = 0x004E4942u;

        /// <summary>构造 <c>GlbCodec</c>：按参数初始化实例。</summary>
        GlbCodec() = delete;

        /// <summary>解析一个 GLB 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="file">输出；失败时保持原值。</param>
        /// <returns>头、块顺序与边界都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        GlbFile& file)
        {
            if (data == nullptr || size < HeaderSize + ChunkHeaderSize)
            {
                return false;
            }
            if (ReadUInt32(data) != Magic || ReadUInt32(data + 4) != 2
                || ReadUInt32(data + 8) != size)
            {
                return false;
            }
            GlbFile parsed;
            SizeType position = HeaderSize;
            SizeType index = 0;
            bool hasJson = false;
            while (position < size)
            {
                if (size - position < ChunkHeaderSize)
                {
                    return false;
                }
                const UInt32 length = ReadUInt32(data + position);
                const UInt32 type = ReadUInt32(data + position + 4);
                if ((length % 4) != 0
                    || length > size - position - ChunkHeaderSize)
                {
                    return false;
                }
                const UInt8* payload = data + position + ChunkHeaderSize;
                if (index == 0)
                {
                    if (type != JsonType || length == 0)
                    {
                        return false;
                    }
                    parsed.Json = TrimJson(payload, length);
                    if (parsed.Json.empty() || parsed.Json[0] != '{')
                    {
                        return false;
                    }
                    hasJson = true;
                }
                else if (type == JsonType)
                {
                    return false;
                }
                else if (type == BinType)
                {
                    if (index != 1 || parsed.HasBinary)
                    {
                        return false;
                    }
                    parsed.Binary.assign(payload, payload + length);
                    parsed.HasBinary = true;
                }
                position += ChunkHeaderSize + length;
                ++index;
            }
            if (!hasJson || position != size)
            {
                return false;
            }
            file = std::move(parsed);
            return true;
        }

        /// <summary>写出一个 GLB 文件。</summary>
        /// <param name="file">容器内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>JSON 与长度都合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const GlbFile& file,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            SizeType first = 0;
            while (first < file.Json.size()
                   && IsJsonSpace(file.Json[first]))
            {
                ++first;
            }
            if (first >= file.Json.size() || file.Json[first] != '{'
                || file.Json.size() > 0xFFFFFFFFu
                || file.Binary.size() > 0xFFFFFFFFu)
            {
                return false;
            }
            const SizeType jsonLength = (file.Json.size() + 3) / 4 * 4;
            const SizeType binLength = (file.Binary.size() + 3) / 4 * 4;
            const UInt64 total = HeaderSize + ChunkHeaderSize + jsonLength
                                 + (file.HasBinary
                                        ? ChunkHeaderSize + binLength
                                        : 0);
            if (total > 0xFFFFFFFFu)
            {
                return false;
            }
            output.reserve(static_cast<SizeType>(total));
            AppendUInt32(output, Magic);
            AppendUInt32(output, 2);
            AppendUInt32(output, static_cast<UInt32>(total));
            AppendUInt32(output, static_cast<UInt32>(jsonLength));
            AppendUInt32(output, JsonType);
            output.insert(output.end(), file.Json.begin(), file.Json.end());
            output.insert(output.end(), jsonLength - file.Json.size(), ' ');
            if (file.HasBinary)
            {
                AppendUInt32(output, static_cast<UInt32>(binLength));
                AppendUInt32(output, BinType);
                output.insert(output.end(), file.Binary.begin(),
                              file.Binary.end());
                output.insert(output.end(), binLength - file.Binary.size(), 0);
            }
            return true;
        }

    private:
        /// <summary>去掉 JSON 尾部空白与零。</summary>
        [[nodiscard]] static std::string TrimJson(const UInt8* data,
                                                  SizeType size)
        {
            while (size > 0 && IsJsonSpaceByte(data[size - 1]))
            {
                --size;
            }
            return std::string(reinterpret_cast<const char*>(data), size);
        }

        /// <summary>JSON 尾部填充字符。</summary>
        [[nodiscard]] static bool IsJsonSpaceByte(UInt8 value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r'
                   || value == '\n' || value == 0;
        }

        /// <summary>JSON 前导空白字符。</summary>
        [[nodiscard]] static bool IsJsonSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r'
                   || value == '\n';
        }

        /// <summary>读小端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0])
                   | (static_cast<UInt32>(data[1]) << 8)
                   | (static_cast<UInt32>(data[2]) << 16)
                   | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>追加小端 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            output.push_back(static_cast<UInt8>(value >> 24));
        }
    };
}  // namespace ASL::Formats
