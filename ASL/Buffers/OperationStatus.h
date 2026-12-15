#pragma once

// ============================================================================
//  ASL/Buffers/OperationStatus.h
//  缓冲区操作结果（对应 System.Buffers.OperationStatus）
//
//  为什么不用 bool
//  --------------------------------------------------------------------------
//  "解析失败"和"数据还不够"是两种不同的情况：
//    * 读网络包时，NeedMoreData 表示应该继续收数据；
//    * InvalidData 表示对端发来的东西根本不是这个格式。
//  用 bool 会把两者混为一谈，调用方只能靠猜。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Buffers
{
    /// <summary>类型 <c>OperationStatus</c>：职责与用法见下列公开成员。</summary>
    enum class OperationStatus : Int32
    {
        /// <summary>成功</summary>
        Done = 0,
        /// <summary>目标缓冲区太小（数据本身没问题）</summary>
        DestinationTooSmall = 1,
        /// <summary>源数据不完整，需要更多字节</summary>
        NeedMoreData = 2,
        /// <summary>源数据格式非法</summary>
        InvalidData = 3
    };

    // ---- OperationStatusExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>OperationStatusExtensions</c>：职责与用法见下列公开成员。</summary>
    class OperationStatusExtensions
    {
    public:
    /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
    /// <param name="status">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline const char* Name(OperationStatus status) noexcept
    {
        switch (status)
        {
        case OperationStatus::Done: return "Done";
        case OperationStatus::DestinationTooSmall: return "DestinationTooSmall";
        case OperationStatus::NeedMoreData: return "NeedMoreData";
        case OperationStatus::InvalidData: return "InvalidData";
        default: return "Unknown";
        }
    }
    };
}  // namespace ASL::Buffers
