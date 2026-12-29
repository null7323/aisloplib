// ASL/Net/WebSocketFrameLite.h
// WebSocket 帧编解码与掩码工具
#ifndef ASL_NET_WEBSOCKETFRAMELITE_H
#define ASL_NET_WEBSOCKETFRAMELITE_H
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
    /// <summary>WebSocket 帧编解码与掩码工具。</summary>
    class WebSocketFrameLite final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        WebSocketFrameLite() = delete;

        /// <summary>编码 WebSocket 帧头为 64 位小端整数（含 2-8 字节扩展长度）。</summary>
        /// <param name="fin">是否最后一帧。</param>
        /// <param name="opcode">4 位操作码。</param>
        /// <param name="masked">是否带掩码。</param>
        /// <param name="length">负载长度。</param>
        /// <returns>按内存字节序排布的帧头整数。</returns>
        [[nodiscard]] static UInt64 EncodeHeader(bool fin, UInt8 opcode, bool masked, SizeType length) noexcept
        {
            UInt64 head = (fin ? 0x80ull : 0ull) | (static_cast<UInt64>(opcode & 0x0Fu) << 4) |
                             (masked ? 0x80ull : 0ull);
            if (length < 126) { head |= static_cast<UInt64>(length) << 8; }
            else if (length <= 65535) { head |= 126ull << 8; head |= static_cast<UInt64>(length) << 16; }
            else { head |= 127ull << 8; head |= static_cast<UInt64>(length) << 16; }
            return head;
        }

        /// <summary>解析 WebSocket 帧头。</summary>
        /// <param name="data">帧起始字节。</param>
        /// <param name="fin">输出 FIN 标志。</param>
        /// <param name="opcode">输出操作码。</param>
        /// <param name="masked">输出掩码标志。</param>
        /// <param name="length">输出负载长度。</param>
        /// <param name="headerSize">输出帧头字节数（不含掩码键）。</param>
        /// <returns>帧头足够返回 true。</returns>
        [[nodiscard]] static bool ParseHeader(StringView data, bool& fin, UInt8& opcode, bool& masked, UInt64& length, SizeType& headerSize) noexcept
        {
            fin = false; opcode = 0; masked = false; length = 0; headerSize = 0;
            if (data.Length() < 2) { return false; }
            const UInt8 b0 = static_cast<UInt8>(data[0]), b1 = static_cast<UInt8>(data[1]);
            fin = (b0 & 0x80u) != 0;
            opcode = b0 & 0x0Fu;
            masked = (b1 & 0x80u) != 0;
            const UInt8 len7 = b1 & 0x7Fu;
            if (len7 < 126) { length = len7; headerSize = 2; return true; }
            if (len7 == 126)
            {
                if (data.Length() < 4) { return false; }
                length = (static_cast<UInt64>(static_cast<UInt8>(data[2])) << 8) | static_cast<UInt8>(data[3]);
                headerSize = 4;
                return true;
            }
            if (data.Length() < 10) { return false; }
            length = 0;
            for (SizeType i = 2; i < 10; ++i) { length = (length << 8) | static_cast<UInt64>(static_cast<UInt8>(data[i])); }
            headerSize = 10;
            return true;
        }

        /// <summary>判断是否为 WebSocket 控制帧操作码。</summary>
        /// <param name="opcode">4 位操作码。</param>
        /// <returns>控制帧返回 true。</returns>
        [[nodiscard]] static bool IsControlOpcode(UInt8 opcode) noexcept
        {
            return opcode >= 8 && opcode <= 15;
        }

        /// <summary>对负载原地应用或解除 WebSocket 4 字节掩码。</summary>
        /// <param name="payload">负载起始指针。</param>
        /// <param name="length">负载字节数。</param>
        /// <param name="key">4 字节掩码键。</param>
        /// <returns>无返回值。</returns>
        static void ApplyMask(UInt8* payload, SizeType length, const UInt8 key[4]) noexcept
        {
            if (payload == nullptr) { return; }
            for (SizeType i = 0; i < length; ++i) { payload[i] ^= key[i & 3u]; }
        }

        /// <summary>校验客户端发送帧的基本协议约束。</summary>
        /// <param name="fin">FIN 标志。</param>
        /// <param name="opcode">操作码。</param>
        /// <param name="masked">掩码标志。</param>
        /// <param name="length">负载长度。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidClientFrame(bool fin, UInt8 opcode, bool masked, UInt64 length) noexcept
        {
            if (!masked || opcode > 15) { return false; }
            if (IsControlOpcode(opcode) && (!fin || length > 125)) { return false; }
            return true;
        }

    };
}
#endif  // ASL_NET_WEBSOCKETFRAMELITE_H
