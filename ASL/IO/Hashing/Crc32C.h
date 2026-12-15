#pragma once

// ============================================================================
//  ASL/IO/Hashing/Crc32C.h
//  Crc32C —— 对应 System.IO.Hashing.Crc32C（CRC-32C / Castagnoli）
//
//  与 Crc32（ISO-HDLC，多项式 0xEDB88320）的区别是多项式：
//  CRC-32C 用反射形式 0x82F63B78，被 iSCSI / SCTP / ext4 / Btrfs 等采用，
//  检错能力（尤其突发错误）比以太网 CRC-32 更好。
//
//  初值 0xFFFFFFFF、末值取反，标准检查值：Crc32C("123456789") = 0xE3069283。
//  表在编译期生成，Append 逐字节查表，与 Crc32 完全同一套接口。
// ============================================================================

#include "Hashing.h"

#include <array>

namespace ASL::IO::Hashing
{
    namespace Implementation
    {
        /// <summary>CRC-32C 查表（反射多项式 0x82F63B78）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr std::array<UInt32, 256> BuildCrc32CTable() noexcept
        {
            std::array<UInt32, 256> table{};
            for (UInt32 i = 0; i < 256; ++i)
            {
                UInt32 value = i;
                for (int bit = 0; bit < 8; ++bit)
                {
                    value = (value & 1u) != 0 ? (value >> 1) ^ 0x82F63B78u : (value >> 1);
                }
                table[i] = value;
            }
            return table;
        }

        /// <summary>保存 <c>Crc32CTable</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr std::array<UInt32, 256> Crc32CTable = BuildCrc32CTable();
    }  // namespace Implementation

    /// <summary>类型 <c>Crc32C</c>：职责与用法见下列公开成员。</summary>
    class Crc32C final : public NonCryptographicHashAlgorithm<Crc32C, 4>
    {
    private:
        /// <summary>保存 <c>Base</c> 的状态；类型与取值范围见声明。</summary>
        using Base = NonCryptographicHashAlgorithm<Crc32C, 4>;

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 state;

    public:
        /// <summary>别名 <c>Base::Append</c>：等价于声明中的目标类型。</summary>
        using Base::Append;
        /// <summary>别名 <c>Base::GetCurrentHash</c>：等价于声明中的目标类型。</summary>
        using Base::GetCurrentHash;
        /// <summary>别名 <c>Base::GetHashAndReset</c>：等价于声明中的目标类型。</summary>
        using Base::GetHashAndReset;

        /// <summary>提供 <c>Crc32C</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Crc32C() noexcept
            : state(0xFFFFFFFFu)
        {}

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Append(const void* data, SizeType length) noexcept
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            UInt32 value = state;
            for (SizeType i = 0; i < length; ++i)
            {
                value = (value >> 8) ^ Implementation::Crc32CTable[(value ^ bytes[i]) & 0xFFu];
            }
            state = value;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept { state = 0xFFFFFFFFu; }

        /// <summary>获取 <c>GetCurrentHash</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt32 GetCurrentHash() const noexcept { return state ^ 0xFFFFFFFFu; }

        /// <summary>获取 <c>GetHashAndReset</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt32 GetHashAndReset() noexcept
        {
            const UInt32 result = state ^ 0xFFFFFFFFu;
            Reset();
            return result;
        }

        /// <summary>提供 <c>Hash</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static UInt32 Hash(const void* data, SizeType length) noexcept
        {
            Crc32C hash;
            hash.Append(data, length);
            return hash.GetCurrentHash();
        }
    };
}  // namespace ASL::IO::Hashing
