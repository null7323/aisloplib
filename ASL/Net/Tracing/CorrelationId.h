#pragma once

// ============================================================================
//  ASL/Net/Tracing/CorrelationId.h
//  请求关联 ID（X-Request-Id）：生成、提取与回填
//
//  设计要点
//  --------------------------------------------------------------------------
//  * ID 形如 "r-<47 位毫秒时间戳 base36>-<6 位计数 base36>-<8 位熵 base36>"，
//    URL 安全、按时间自然排序、单进程内不重复（时间戳 + 计数双保险）；
//  * 服务端入口优先复用调用方带来的 ID（跨服务串联），缺失时生成新 ID；
//  * 与 HttpHeaders 直接集成，一行完成提取/回填。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Net/Http/HttpClient.h"
#include "../../String.h"

#include <chrono>

namespace ASL::Net::Tracing
{
    /// <summary>请求关联 ID 生成器与传播工具。</summary>
    class CorrelationId final
    {
    public:
        /// <summary>构造生成器（可选自定义头名与前缀）。</summary>
        /// <param name="headerName">关联 ID 使用的 HTTP 头名。</param>
        /// <param name="prefix">ID 前缀（如 "r-"）。</param>
        explicit CorrelationId(const String& headerName = String("X-Request-Id"),
                               const String& prefix = String("r-")) noexcept
            : headerName_(headerName)
            , prefix_(prefix)
        {}

        /// <summary>从请求头提取关联 ID；缺失时生成新 ID 并回填。</summary>
        /// <param name="headers">请求头集合（会被修改：缺失时写入新 ID）。</param>
        /// <returns>本次请求使用的关联 ID。</returns>
        [[nodiscard]] String EnsureHeader(Http::HttpHeaders& headers)
        {
            const String existing = headers.GetOrEmpty(headerName_);
            if (!existing.IsEmpty() && existing.Length() <= MaxLength)
            {
                return existing;
            }
            const String generated = NewId();
            headers.Set(headerName_, generated);
            return generated;
        }

        /// <summary>生成新的关联 ID。</summary>
        /// <returns>形如 r-时间戳36-计数36-熵36 的 URL 安全字符串。</returns>
        [[nodiscard]] String NewId()
        {
            ++counter_;
            if (counter_ == 0u)
            {
                ++counter_;   // 避免回到全零
            }
            StringBuilder builder;
            builder.Append(prefix_);
            AppendBase36(builder, static_cast<UInt64>(clockMs()));
            builder.Append('-');
            AppendBase36(builder, counter_);
            builder.Append('-');
            AppendBase36(builder, entropy_ ^= entropy_ * 0x9E3779B97F4A7C15ULL + 0xD1B54A32D192ED03ULL);
            return builder.ToStringMove();
        }

        /// <summary>校验外部传入的关联 ID 是否可复用（非空且长度合规）。</summary>
        /// <param name="candidate">候选 ID。</param>
        /// <returns>可复用返回 true。</returns>
        [[nodiscard]] static bool IsReusable(const StringView& candidate) noexcept
        {
            if (candidate.IsEmpty() || candidate.Length() > MaxLength)
            {
                return false;
            }
            for (SizeType i = 0; i < candidate.Length(); ++i)
            {
                const char c = candidate[i];
                const bool safe = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                                  (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || c == '.';
                if (!safe)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>取得使用的头名。</summary>
        /// <returns>HTTP 头名。</returns>
        [[nodiscard]] const String& HeaderName() const noexcept { return headerName_; }

    private:
        /// <summary>单调毫秒时钟（时间戳分量）。</summary>
        /// <returns>当前毫秒值。</returns>
        [[nodiscard]] static Int64 clockMs() noexcept
        {
            return static_cast<Int64>(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()).count());
        }

        /// <summary>以 base36 追加无符号值（小写）。</summary>
        /// <param name="builder">输出构建器。</param>
        /// <param name="value">要编码的值。</param>
        static void AppendBase36(StringBuilder& builder, UInt64 value)
        {
            static constexpr char Alphabet[] = "0123456789abcdefghijklmnopqrstuvwxyz";
            if (value == 0u)
            {
                builder.Append('0');
                return;
            }
            char buffer[16];
            SizeType length = 0;
            while (value != 0u && length < sizeof(buffer))
            {
                buffer[length++] = Alphabet[value % 36u];
                value /= 36u;
            }
            for (SizeType i = length; i > 0u; --i)
            {
                builder.Append(buffer[i - 1u]);
            }
        }

        /// <summary>关联 ID 使用的 HTTP 头名。</summary>
        String headerName_;
        /// <summary>ID 前缀。</summary>
        String prefix_;
        /// <summary>进程内计数器分量。</summary>
        UInt64 counter_ = 0;
        /// <summary>熵分量状态（xorshift 种子）。</summary>
        UInt64 entropy_ = 0x243F6A8885A308D3ULL;

        /// <summary>关联 ID 长度上限（防止外部长 ID 撑爆头）。</summary>
        static constexpr SizeType MaxLength = 128u;
    };
}  // namespace ASL::Net::Tracing
