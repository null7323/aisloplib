#pragma once

// ============================================================================
//  ASL/Hardware/SmbiosParser.h
//  SMBIOS 结构表解析：DMI 硬件信息（BIOS/系统/主板/处理器/内存）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  HardwareInfo.h 通过 CPUID / OS API 读"当前机器"的硬件信息，但 SMBIOS 是
//  固件（BIOS/UEFI）留下的**规范化描述表**，包含 CPUID 拿不到的字段（主板型号、
//  内存颗粒厂商、机箱序列号）。逆向固件、服务器资产管理、虚拟化检测都需要解析它。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 每条结构：type(1) + length(1) + handle(2, LE) + 格式化区 + 字符串表；
//  * 格式化区长度 = length - 4；字符串表从 length 偏移开始，双 NUL 结束，
//    每个字符串以 NUL 分隔，1 起编号（0 表示"无字符串"）；
//  * 解析结果只暴露 type / handle / 字符串列表，字段级解码由调用方按 type 做。
//
//  边界
//  --------------------------------------------------------------------------
//  输入是 structure table 字节（不含 EPS 头）；截断/长度非法时停止并返回已解析项；
//  字符串表缺失（无字符串）时列表为空。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Hardware
{
    /// <summary>一条 SMBIOS 结构。</summary>
    struct SmbiosStructure
    {
        /// <summary>结构类型（0=BIOS、1=System、2=Baseboard、4=Processor、17=Memory Device）。</summary>
        UInt8 Type = 0;
        /// <summary>句柄。</summary>
        UInt16 Handle = 0;
        /// <summary>格式化区长度（不含 type/length/handle 自身，即 length-4）。</summary>
        UInt32 FormattedLength = 0;
        /// <summary>字符串列表（按 1 起编号顺序）。</summary>
        std::vector<std::vector<char>> Strings;
    };

    /// <summary>SMBIOS 结构表解析器（无状态工具类）。</summary>
    class SmbiosParser final
    {
    public:
        /// <summary>构造 <c>SmbiosParser</c>：按参数初始化实例。</summary>
        SmbiosParser() = delete;

        /// <summary>解析 structure table。</summary>
        /// <param name="data">字节起始。</param>
        /// <param name="size">字节数。</param>
        /// <param name="output">输出结构列表。</param>
        /// <returns>至少解析出一条结构返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        std::vector<SmbiosStructure>& output)
        {
            output.clear();
            if (data == nullptr || size < 4)
            {
                return false;
            }
            SizeType offset = 0;
            while (offset + 4 <= size)
            {
                const UInt8 type = data[offset];
                const UInt8 length = data[offset + 1];
                if (type == 127)
                {
                    break;   // End-of-Table
                }
                if (length < 4 || offset + length > size)
                {
                    break;   // 结构头/格式化区越界，停止
                }
                SmbiosStructure structure;
                structure.Type = type;
                structure.Handle = static_cast<UInt16>(
                    static_cast<UInt16>(data[offset + 2]) |
                    (static_cast<UInt16>(data[offset + 3]) << 8));
                structure.FormattedLength = static_cast<UInt32>(length - 4);

                // 字符串表：从 offset+length 开始，连续读到双 NUL
                SizeType cursor = offset + length;
                if (cursor + 2 <= size && !(data[cursor] == 0 && data[cursor + 1] == 0))
                {
                    while (cursor < size)
                    {
                        const SizeType begin = cursor;
                        while (cursor < size && data[cursor] != 0)
                        {
                            ++cursor;
                        }
                        if (cursor >= size)
                        {
                            break;   // 字符串未以 NUL 结束
                        }
                        // 连结尾 NUL 一起存入，保证 data() 是合法 C 字符串
                        std::vector<char> text;
                        text.assign(reinterpret_cast<const char*>(data + begin),
                                    reinterpret_cast<const char*>(data + cursor + 1));
                        structure.Strings.push_back(std::move(text));
                        ++cursor;
                        if (cursor < size && data[cursor] == 0)
                        {
                            ++cursor;   // 双 NUL 结束
                            break;
                        }
                    }
                }
                else
                {
                    cursor += 2;   // 无字符串：跳过双 NUL
                }
                offset = cursor;
                output.push_back(std::move(structure));
                if (cursor + 4 > size)
                {
                    break;
                }
            }
            return !output.empty();
        }

        /// <summary>取某条第 index 个字符串（空指针安全）。</summary>
        /// <param name="structure">结构。</param>
        /// <param name="index">从 0 起的下标。</param>
        /// <returns>字符串指针，不存在返回空串。</returns>
        [[nodiscard]] static const char* StringAt(const SmbiosStructure& structure, SizeType index)
        {
            if (index >= structure.Strings.size())
            {
                return "";
            }
            return structure.Strings[index].empty() ? "" : structure.Strings[index].data();
        }
    };
}  // namespace ASL::Hardware
