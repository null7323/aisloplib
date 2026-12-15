#pragma once

// ============================================================================
//  ASL/Compression/LzwCompression.h
//  LZW 字典压缩：从 256 起始码表动态扩展，输出码序列 + 解码
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Compression/ 下有 LZSS（窗口匹配）与 Deflate，但 LZW 是基于**字典增长**的
//  另一类算法（GIF/TIFF 使用）。两者机制不同，LZW 的"编码器比解码器早一步
//  建表"是经典陷阱。本文件提供编码与解码，可用 Python 独立实现对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 编码：维护 dict（字节串 -> 码），每遇新串分配新码；
//  * 解码：维护码 -> 字节串表，新码在解码到该码时才创建（比编码晚一步）；
//  * 码从 256 起，9 位起（本实现只输出码值，不做位打包）。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入返回空；解码遇到未知码返回空（非法流）。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Compression
{
    /// <summary>LZW 编解码器。</summary>
    class LzwCompression final
    {
    public:
        /// <summary>构造 <c>LzwCompression</c>：按参数初始化实例。</summary>
        LzwCompression() = delete;

        /// <summary>编码。</summary>
        /// <param name="data">字节序列。</param>
        /// <returns>码序列。</returns>
        [[nodiscard]] static std::vector<UInt32> Encode(const std::vector<UInt8>& data)
        {
            std::vector<UInt32> codes;
            if (data.empty())
            {
                return codes;
            }
            // 用 (前缀码, 字节) 作为字典键，避免字符串比较
            std::vector<std::pair<UInt32, UInt8>> keys;
            std::vector<UInt32> values;
            auto lookup = [&](UInt32 prefix, UInt8 byte, UInt32& found) -> bool
            {
                for (SizeType i = 0; i < keys.size(); ++i)
                {
                    if (keys[i].first == prefix && keys[i].second == byte)
                    {
                        found = values[i];
                        return true;
                    }
                }
                return false;
            };

            UInt32 nextCode = 256;
            UInt32 prefix = data[0];
            for (SizeType i = 1; i < data.size(); ++i)
            {
                UInt32 found = 0;
                if (lookup(prefix, data[i], found))
                {
                    prefix = found;
                }
                else
                {
                    codes.push_back(prefix);
                    keys.push_back(std::make_pair(prefix, data[i]));
                    values.push_back(nextCode++);
                    prefix = data[i];
                }
            }
            codes.push_back(prefix);
            return codes;
        }

        /// <summary>解码。</summary>
        /// <param name="codes">码序列。</param>
        /// <returns>原始字节序列；非法流返回空。</returns>
        [[nodiscard]] static std::vector<UInt8> Decode(const std::vector<UInt32>& codes)
        {
            std::vector<UInt8> output;
            if (codes.empty())
            {
                return output;
            }
            std::vector<std::vector<UInt8>> table(256);
            for (UInt32 i = 0; i < 256; ++i)
            {
                table[i].push_back(static_cast<UInt8>(i));
            }
            UInt32 nextCode = 256;
            if (codes[0] >= table.size() || table[codes[0]].empty())
            {
                return {};
            }
            std::vector<UInt8> previous = table[codes[0]];
            output.insert(output.end(), previous.begin(), previous.end());
            for (SizeType i = 1; i < codes.size(); ++i)
            {
                const UInt32 code = codes[i];
                std::vector<UInt8> entry;
                if (code < table.size() && !table[code].empty())
                {
                    entry = table[code];
                }
                else if (code == nextCode && !previous.empty())
                {
                    entry = previous;
                    entry.push_back(previous[0]);   // KwKwK 情形
                }
                else
                {
                    return {};   // 非法码
                }
                output.insert(output.end(), entry.begin(), entry.end());
                std::vector<UInt8> fresh = previous;
                fresh.push_back(entry[0]);
                table.push_back(fresh);
                ++nextCode;
                previous = entry;
            }
            return output;
        }
    };
}  // namespace ASL::Compression
