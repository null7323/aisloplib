// ============================================================================
//  ASL/Runtime/IdDecodeFast.h
//  Snowflake 风格 ID 位域打包与拆解：固定 41/10/12 位布局
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  分布式 ID 生成与日志追踪常把毫秒时间戳、工作节点号与序号打包到 63 位
//  整数中。手写移位掩码在排查 ID 时容易错位；本文件固定 41 位时间戳、
//  10 位工作节点、12 位序号，提供打包、拆解、仅替换序号与合法性判定，
//  全部纯位运算且越界字段返回 false。
// ============================================================================
#ifndef ASL_RUNTIME_IDDECODEFAST_H
#define ASL_RUNTIME_IDDECODEFAST_H

#include "../Core/Types.h"

namespace ASL::Runtime
{
    /// <summary>Snowflake 风格 63 位 ID 的打包与拆解工具。</summary>
    class IdDecodeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IdDecodeFast() = delete;

        /// <summary>按 41/10/12 位布局打包 ID。</summary>
        /// <param name="timestamp">毫秒时间戳（41 位）。</param>
        /// <param name="worker">工作节点号（10 位）。</param>
        /// <param name="sequence">同毫秒序号（12 位）。</param>
        /// <param name="id">成功时写入 63 位 ID。</param>
        /// <returns>字段均不越界返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool Pack(UInt64 timestamp, UInt32 worker,
                                         UInt32 sequence, UInt64& id) noexcept
        {
            if (timestamp > 0x1FFFFFFFFFFull || worker > 0x3FFu ||
                sequence > 0xFFFu)
            {
                return false;
            }
            id = (timestamp << 22) | (static_cast<UInt64>(worker) << 12) |
                 static_cast<UInt64>(sequence);
            return true;
        }

        /// <summary>拆解 ID 的时间戳、工作节点与序号。</summary>
        /// <param name="id">63 位 ID。</param>
        /// <param name="timestamp">成功时写入时间戳。</param>
        /// <param name="worker">成功时写入工作节点号。</param>
        /// <param name="sequence">成功时写入序号。</param>
        static void Decode(UInt64 id, UInt64& timestamp, UInt32& worker,
                             UInt32& sequence) noexcept
        {
            timestamp = (id >> 22) & 0x1FFFFFFFFFFull;
            worker = static_cast<UInt32>((id >> 12) & 0x3FFu);
            sequence = static_cast<UInt32>(id & 0xFFFu);
        }

        /// <summary>提取 ID 中的毫秒时间戳。</summary>
        /// <param name="id">63 位 ID。</param>
        /// <returns>41 位时间戳。</returns>
        [[nodiscard]] static UInt64 Timestamp(UInt64 id) noexcept
        {
            return (id >> 22) & 0x1FFFFFFFFFFull;
        }

        /// <summary>替换 ID 中的序号字段（保留时间戳与节点）。</summary>
        /// <param name="id">原始 ID。</param>
        /// <param name="sequence">新序号（12 位）。</param>
        /// <param name="result">成功时写入新 ID。</param>
        /// <returns>序号合法返回 true。</returns>
        [[nodiscard]] static bool WithSequence(UInt64 id, UInt32 sequence,
                                                 UInt64& result) noexcept
        {
            if (sequence > 0xFFFu) { return false; }
            result = (id & ~0xFFFull) | static_cast<UInt64>(sequence);
            return true;
        }

        /// <summary>判断 ID 是否携带非零时间戳且不含符号位。</summary>
        /// <param name="id">待检查 ID。</param>
        /// <returns>时间戳非零且最高位为 0 返回 true。</returns>
        [[nodiscard]] static bool IsValid(UInt64 id) noexcept
        {
            return id <= 0x7FFFFFFFFFFFFFFFull && Timestamp(id) != 0;
        }
    };
}  // namespace ASL::Runtime

#endif  // ASL_RUNTIME_IDDECODEFAST_H
