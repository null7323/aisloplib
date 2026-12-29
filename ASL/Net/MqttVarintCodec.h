// ASL/Net/MqttVarintCodec.h
// MQTT 剩余长度变长整数编解码工具
#ifndef ASL_NET_MQTTVARINTCODEC_H
#define ASL_NET_MQTTVARINTCODEC_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>MQTT 剩余长度变长整数编解码工具。</summary>
    class MqttVarintCodec final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        MqttVarintCodec() = delete;

        /// <summary>将 MQTT 剩余长度编码为 1-4 字节变长整数。</summary>
        /// <param name="value">剩余长度（0-268435455）。</param>
        /// <param name="out">输出 4 字节缓冲。</param>
        /// <returns>写入字节数；value 超限返回 0。</returns>
        [[nodiscard]] static SizeType Encode(UInt32 value, UInt8 out[4]) noexcept
        {
            if (value > 268435455u) { return 0; }
            SizeType n = 0;
            do
            {
                UInt8 byte = static_cast<UInt8>(value % 128u);
                value /= 128u;
                if (value != 0) { byte |= 0x80u; }
                out[n++] = byte;
            } while (value != 0);
            return n;
        }

        /// <summary>解码 MQTT 变长整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="value">输出数值。</param>
        /// <param name="consumed">输出消费字节数。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView data, UInt32& value, SizeType& consumed) noexcept
        {
            value = 0; consumed = 0;
            UInt32 multiplier = 1;
            for (SizeType i = 0; i < 4 && i < data.Length(); ++i)
            {
                const UInt8 byte = static_cast<UInt8>(data[i]);
                value += static_cast<UInt32>(byte & 0x7Fu) * multiplier;
                ++consumed;
                if ((byte & 0x80u) == 0) { return true; }
                multiplier *= 128u;
            }
            return false;
        }

        /// <summary>计算变长整数编码所需字节数。</summary>
        /// <param name="value">剩余长度。</param>
        /// <returns>字节数；超限返回 0。</returns>
        [[nodiscard]] static SizeType EncodedSize(UInt32 value) noexcept
        {
            if (value <= 268435455u)
            {
                if (value < 128u) { return 1; }
                if (value < 16384u) { return 2; }
                if (value < 2097152u) { return 3; }
                return 4;
            }
            return 0;
        }

        /// <summary>判断是否为 MQTT 允许的最大剩余长度。</summary>
        /// <param name="value">剩余长度。</param>
        /// <returns>等于上限返回 true。</returns>
        [[nodiscard]] static bool IsMaxLength(UInt32 value) noexcept
        {
            return value == 268435455u;
        }

        /// <summary>返回 MQTT 协议规定的最大剩余长度。</summary>
        /// <returns>268435455。</returns>
        [[nodiscard]] static UInt32 MaxLength() noexcept
        {
            return 268435455u;
        }

    };
}
#endif  // ASL_NET_MQTTVARINTCODEC_H
