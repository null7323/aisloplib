#pragma once

// ============================================================================
//  ASL/Hardware/RegisterFieldCodec.h
//  硬件寄存器位域编解码：按 (offset,width) 在 32/64 位字中打包与提取
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  驱动、固件与逆向分析里，寄存器被切成若干位域（如 ARM32 指令、PCIe 配置
//  空间、DMA 描述符）。手写 `(word >> offset) & ((1<<width)-1)` 易错且重复，
//  特别是跨 32/64 位、宽度非法、保留位掩码等边界。本文件把位域表封装成
//  无状态工具，所有运算是纯位运算，可用 Python 独立对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 字段表存每个字段的 (offset, width)；构造时校验不越界、宽度非 0；
//  * Extract(word, field) = (word >> offset) & ((1<<width)-1)；
//  * Pack(word, field, value) 先清该字段再写入（保留其他位）；
//  * Mask(field) 返回该字段的位掩码，便于保留位断言。
//
//  边界
//  --------------------------------------------------------------------------
//  字段数不超过 64；offset+width<=64、width>=1；越界字段索引返回 false/0。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Hardware
{
    /// <summary>寄存器位域编解码器。</summary>
    class RegisterFieldCodec final
    {
    private:
        /// <summary>一个位域。</summary>
        struct Field
        {
            /// <summary>最低位下标。</summary>
            UInt32 Offset = 0;
            /// <summary>位宽。</summary>
            UInt32 Width = 1;
        };

        /// <summary>字段表。</summary>
        std::vector<Field> fields_;
        /// <summary>字宽（32 或 64）。</summary>
        UInt32 wordBits_ = 32;

    public:
        /// <summary>构造编解码器。</summary>
        /// <param name="wordBits">字宽，32 或 64。</param>
        explicit RegisterFieldCodec(UInt32 wordBits = 32)
            : wordBits_(wordBits == 64 ? 64 : 32)
        {
        }

        /// <summary>添加一个位域。</summary>
        /// <param name="offset">最低位下标。</param>
        /// <param name="width">位宽。</param>
        /// <returns>合法返回 true。</returns>
        bool AddField(UInt32 offset, UInt32 width)
        {
            if (width == 0 || offset >= wordBits_ || width > wordBits_ - offset)
            {
                return false;
            }
            Field field;
            field.Offset = offset;
            field.Width = width;
            fields_.push_back(field);
            return true;
        }

        /// <summary>提取某字段。</summary>
        /// <param name="word">寄存器字。</param>
        /// <param name="fieldIndex">字段下标。</param>
        /// <param name="output">字段值。</param>
        /// <returns>字段下标合法返回 true。</returns>
        bool Extract(UInt64 word, SizeType fieldIndex, UInt64& output) const
        {
            if (fieldIndex >= fields_.size())
            {
                return false;
            }
            const Field& field = fields_[fieldIndex];
            const UInt64 mask = (field.Width == 64) ? ~0ull : ((1ull << field.Width) - 1);
            output = (word >> field.Offset) & mask;
            return true;
        }

        /// <summary>把值写入某字段（保留其他位）。</summary>
        /// <param name="word">原始字。</param>
        /// <param name="fieldIndex">字段下标。</param>
        /// <param name="value">字段值（超出位宽的部分被截断）。</param>
        /// <param name="output">结果字。</param>
        /// <returns>字段下标合法返回 true。</returns>
        bool Pack(UInt64 word, SizeType fieldIndex, UInt64 value, UInt64& output) const
        {
            if (fieldIndex >= fields_.size())
            {
                return false;
            }
            const Field& field = fields_[fieldIndex];
            const UInt64 fieldMask = (field.Width == 64) ? ~0ull : ((1ull << field.Width) - 1);
            const UInt64 mask = fieldMask << field.Offset;
            output = (word & ~mask) | ((value & fieldMask) << field.Offset);
            return true;
        }

        /// <summary>某字段的位掩码。</summary>
        /// <param name="fieldIndex">字段下标。</param>
        /// <returns>掩码；下标非法返回 0。</returns>
        [[nodiscard]] UInt64 Mask(SizeType fieldIndex) const
        {
            if (fieldIndex >= fields_.size())
            {
                return 0;
            }
            const Field& field = fields_[fieldIndex];
            const UInt64 fieldMask = (field.Width == 64) ? ~0ull : ((1ull << field.Width) - 1);
            return fieldMask << field.Offset;
        }

        /// <summary>字段数量。</summary>
        [[nodiscard]] SizeType FieldCount() const noexcept
        {
            return fields_.size();
        }
    };
}  // namespace ASL::Hardware
