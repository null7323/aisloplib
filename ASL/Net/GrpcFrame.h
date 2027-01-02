#pragma once

// ============================================================================
//  ASL/Net/GrpcFrame.h
//  gRPC 长度前缀帧编解码与状态码
//
//  帧格式（gRPC over HTTP/2 的 DATA 帧载荷）
//  --------------------------------------------------------------------------
//      +------------------------------------------+
//      | 压缩标志 (1 字节) | 消息长度 (4 字节大端) | 消息体 ...     |
//      +------------------------------------------+
//  一条 DATA 帧可串联多条消息；本编解码器只负责帧层，
//  消息体内的 protobuf 由调用方处理（本库不引入 protobuf）。
//
//  gRPC-Web / HTTP/1.1 场景同样使用本帧格式（chunked 传输）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cstring>

namespace ASL::Net
{
    /// <summary>gRPC 状态码（grpc-status 头的取值）。</summary>
    enum class GrpcStatus : UInt32
    {
        /// <summary>成功。</summary>
        Ok = 0,
        /// <summary>调用被取消。</summary>
        Cancelled = 1,
        /// <summary>未知错误。</summary>
        Unknown = 2,
        /// <summary>参数无效。</summary>
        InvalidArgument = 3,
        /// <summary>超过截止时间。</summary>
        DeadlineExceeded = 4,
        /// <summary>目标不存在。</summary>
        NotFound = 5,
        /// <summary>资源已存在。</summary>
        AlreadyExists = 6,
        /// <summary>权限不足。</summary>
        PermissionDenied = 7,
        /// <summary>资源耗尽。</summary>
        ResourceExhausted = 8,
        /// <summary>前置条件失败。</summary>
        FailedPrecondition = 9,
        /// <summary>写冲突。</summary>
        Aborted = 10,
        /// <summary>超出有效范围。</summary>
        OutOfRange = 11,
        /// <summary>未实现。</summary>
        Unimplemented = 12,
        /// <summary>内部错误。</summary>
        Internal = 13,
        /// <summary>服务不可用。</summary>
        Unavailable = 14,
        /// <summary>数据损坏或丢失。</summary>
        DataLoss = 15,
        /// <summary>未通过认证。</summary>
        Unauthenticated = 16,
    };

    /// <summary>gRPC 帧编解码器：长度前缀消息的读写与状态码文本。</summary>
    class GrpcFrame final
    {
    public:
        /// <summary>单条 gRPC 消息帧。</summary>
        struct Frame final
        {
            /// <summary>压缩标志（0 未压缩，1 由 grpc-encoding 指定压缩）。</summary>
            UInt8 compressedFlag = 0;
            /// <summary>消息体。</summary>
            Collections::List<Byte> payload;
        };

        /// <summary>取得帧头字节数（压缩标志 1 + 长度 4）。</summary>
        /// <returns>帧头大小。</returns>
        [[nodiscard]] static constexpr SizeType HeaderSize() noexcept { return 5u; }

        /// <summary>把一条消息编码为帧并追加到输出。</summary>
        /// <param name="compressedFlag">压缩标志。</param>
        /// <param name="payload">消息体。</param>
        /// <param name="output">输出字节流（追加）。</param>
        static void Encode(UInt8 compressedFlag, const Collections::List<Byte>& payload,
                           Collections::List<Byte>& output)
        {
            output.Add(compressedFlag);
            const UInt32 length = static_cast<UInt32>(payload.Count());
            output.Add(static_cast<Byte>((length >> 24) & 0xFFu));
            output.Add(static_cast<Byte>((length >> 16) & 0xFFu));
            output.Add(static_cast<Byte>((length >> 8) & 0xFFu));
            output.Add(static_cast<Byte>(length & 0xFFu));
            output.PushRange(payload.Data(), payload.Count());
        }

        /// <summary>从字节流解析全部完整帧；末尾残缺帧的字节留在输入流的余量中。</summary>
        /// <param name="bytes">输入字节流（可能含多条消息）。</param>
        /// <param name="frames">输出帧列表（追加）。</param>
        /// <param name="consumed">输出已消费的字节数（完整帧部分）。</param>
        /// <returns>流中至少有一个完整帧返回 true。</returns>
        [[nodiscard]] static bool TryDecode(const Collections::Span<const Byte>& bytes,
                                            Collections::List<Frame>& frames, SizeType& consumed)
        {
            consumed = 0u;
            SizeType cursor = 0u;
            while (cursor + HeaderSize() <= bytes.Count())
            {
                const UInt8 flag = bytes[cursor];
                const UInt32 length = (static_cast<UInt32>(bytes[cursor + 1u]) << 24) |
                                      (static_cast<UInt32>(bytes[cursor + 2u]) << 16) |
                                      (static_cast<UInt32>(bytes[cursor + 3u]) << 8) |
                                       static_cast<UInt32>(bytes[cursor + 4u]);
                if (cursor + HeaderSize() + length > bytes.Count())
                {
                    break;   // 末尾残缺帧：留给下一次调用
                }
                Frame frame;
                frame.compressedFlag = flag;
                frame.payload.Resize(length);
                if (length != 0u)
                {
                    std::memcpy(frame.payload.Data(), bytes.Data() + cursor + HeaderSize(), length);
                }
                frames.Add(std::move(frame));
                cursor += HeaderSize() + length;
            }
            consumed = cursor;
            return cursor != 0u;
        }

        /// <summary>把 grpc-status 整数编码为响应头文本。</summary>
        /// <param name="status">gRPC 状态码。</param>
        /// <returns>十进制状态文本。</returns>
        [[nodiscard]] static String StatusText(GrpcStatus status)
        {
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(static_cast<UInt32>(status)));
            return builder.ToStringMove();
        }

        /// <summary>取得状态码的标准短语（诊断与日志用）。</summary>
        /// <param name="status">gRPC 状态码。</param>
        /// <returns>英文短语。</returns>
        [[nodiscard]] static String StatusName(GrpcStatus status)
        {
            switch (status)
            {
            case GrpcStatus::Ok:                return String("OK");
            case GrpcStatus::Cancelled:         return String("CANCELLED");
            case GrpcStatus::Unknown:           return String("UNKNOWN");
            case GrpcStatus::InvalidArgument:   return String("INVALID_ARGUMENT");
            case GrpcStatus::DeadlineExceeded:  return String("DEADLINE_EXCEEDED");
            case GrpcStatus::NotFound:          return String("NOT_FOUND");
            case GrpcStatus::AlreadyExists:     return String("ALREADY_EXISTS");
            case GrpcStatus::PermissionDenied:  return String("PERMISSION_DENIED");
            case GrpcStatus::ResourceExhausted: return String("RESOURCE_EXHAUSTED");
            case GrpcStatus::FailedPrecondition:return String("FAILED_PRECONDITION");
            case GrpcStatus::Aborted:           return String("ABORTED");
            case GrpcStatus::OutOfRange:        return String("OUT_OF_RANGE");
            case GrpcStatus::Unimplemented:     return String("UNIMPLEMENTED");
            case GrpcStatus::Internal:          return String("INTERNAL");
            case GrpcStatus::Unavailable:       return String("UNAVAILABLE");
            case GrpcStatus::DataLoss:          return String("DATA_LOSS");
            case GrpcStatus::Unauthenticated:   return String("UNAUTHENTICATED");
            default:                            return String("UNKNOWN");
            }
        }

        /// <summary>判断 grpc-status 是否表示成功。</summary>
        /// <param name="status">gRPC 状态码。</param>
        /// <returns>状态为 Ok 返回 true。</returns>
        [[nodiscard]] static bool IsOk(GrpcStatus status) noexcept
        {
            return status == GrpcStatus::Ok;
        }
    };
}  // namespace ASL::Net
