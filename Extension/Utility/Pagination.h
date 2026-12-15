#pragma once

// ============================================================================
//  Extension/Pagination.h
//  分页：请求换算、切片、以及带校验和的游标
//
//  内容
//  --------------------------------------------------------------------------
//    PageRequest         —— 偏移 + 上限；支持从 1 起算的页码互相换算，
//                           Clamp 把越界参数收进合法区间（不抛异常，
//                           面向 HTTP 入参这种不可信输入）。
//    PageResult<T>       —— 一页数据 + 总数 + 偏移 + 上限，附带
//                           PageCount / HasNext / HasPrevious。
//    Page<T>             —— 从整表切出一页（越界时返回空切片而不是异常）。
//    CursorCodec         —— "v1.<offset hex>.<校验和>" 形式的不透明游标，
//                           防止客户端篡改 offset 后越权翻页。
//
//  约定
//  --------------------------------------------------------------------------
//  * 页码从 1 开始（面向用户/URL），偏移从 0 开始（面向数组）。
//  * Limit 上限由调用方给（默认 500），避免一次拉全表。
//  * 游标里的校验和是对 offset 字节做的 FNV-1a，只用于"防手滑/防篡改"，
//    不是密码学签名；需要防伪时请自行套 HMAC。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstdio>

namespace ASL::Utility
{
    /// <summary>分页请求（偏移 + 上限）。</summary>
    struct PageRequest
    {
        /// <summary>起始偏移（0 起）。</summary>
        SizeType Offset = 0;
        /// <summary>本页上限。</summary>
        SizeType Limit = 20;

        /// <summary>默认构造：第 1 页、每页 20 条。</summary>
        PageRequest() = default;

        /// <summary>直接指定偏移与上限。</summary>
        /// <param name="offset">起始偏移。</param>
        /// <param name="limit">本页上限。</param>
        PageRequest(SizeType offset, SizeType limit)
            : Offset(offset)
            , Limit(limit)
        {}

        /// <summary>由 1 起算的页码构造。</summary>
        /// <param name="page">页码，从 1 开始。</param>
        /// <param name="pageSize">每页条数。</param>
        /// <param name="maxPageSize">每页上限保护值。</param>
        /// <returns>分页请求。</returns>
        [[nodiscard]] static PageRequest FromPage(SizeType page, SizeType pageSize,
                                                  SizeType maxPageSize = 500)
        {
            const SizeType size = pageSize == 0 ? 1 : (pageSize > maxPageSize ? maxPageSize : pageSize);
            const SizeType index = page == 0 ? 1 : page;
            return PageRequest((index - 1) * size, size);
        }

        /// <summary>由偏移与上限构造（同构造函数，便于链式书写）。</summary>
        /// <param name="offset">起始偏移。</param>
        /// <param name="limit">本页上限。</param>
        /// <returns>分页请求。</returns>
        [[nodiscard]] static PageRequest Create(SizeType offset, SizeType limit)
        {
            return PageRequest(offset, limit);
        }

        /// <summary>当前页码（1 起；Limit 为 0 时按 1 处理）。</summary>
        /// <returns>页码。</returns>
        [[nodiscard]] SizeType PageNumber() const noexcept
        {
            const SizeType size = Limit == 0 ? 1 : Limit;
            return Offset / size + 1;
        }

        /// <summary>本页结束位置（不含）。</summary>
        /// <returns>Offset + Limit。</returns>
        [[nodiscard]] SizeType End() const noexcept { return Offset + Limit; }

        /// <summary>把不可信入参收进合法区间：Limit ∈ [1, maxLimit]，Offset 不超过 total。</summary>
        /// <param name="total">数据总数。</param>
        /// <param name="maxLimit">每页上限保护值。</param>
        /// <returns>规整后的请求。</returns>
        [[nodiscard]] PageRequest Clamp(SizeType total, SizeType maxLimit = 500) const noexcept
        {
            PageRequest result;
            result.Limit = Limit == 0 ? 1 : (Limit > maxLimit ? maxLimit : Limit);
            result.Offset = Offset > total ? total : Offset;
            return result;
        }
    };

    /// <summary>一页数据及其元信息。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    struct PageResult
    {
        /// <summary>本页元素。</summary>
        Collections::List<T> Items;
        /// <summary>总条数。</summary>
        SizeType Total = 0;
        /// <summary>本页起始偏移。</summary>
        SizeType Offset = 0;
        /// <summary>本页上限。</summary>
        SizeType Limit = 0;

        /// <summary>总页数（Limit 为 0 时返回 0）。</summary>
        /// <returns>页数。</returns>
        [[nodiscard]] SizeType PageCount() const noexcept
        {
            if (Limit == 0) { return 0; }
            return (Total + Limit - 1) / Limit;
        }

        /// <summary>是否还有下一页。</summary>
        /// <returns>存在下一页时 true。</returns>
        [[nodiscard]] bool HasNext() const noexcept { return Offset + Items.Count() < Total; }

        /// <summary>是否有上一页。</summary>
        /// <returns>Offset 大于 0 时 true。</returns>
        [[nodiscard]] bool HasPrevious() const noexcept { return Offset > 0; }

        /// <summary>当前页码（1 起）。</summary>
        /// <returns>页码。</returns>
        [[nodiscard]] SizeType PageNumber() const noexcept
        {
            const SizeType size = Limit == 0 ? 1 : Limit;
            return Offset / size + 1;
        }
    };

    /// <summary>把整表按请求切页。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="source">全量数据。</param>
    /// <param name="request">分页请求（内部会 Clamp）。</param>
    /// <returns>本页结果。</returns>
    template <typename T>
    [[nodiscard]] PageResult<T> Page(const Collections::List<T>& source,
                                     const PageRequest& request)
    {
        const PageRequest clamped = request.Clamp(source.Count());
        PageResult<T> result;
        result.Total = source.Count();
        result.Offset = clamped.Offset;
        result.Limit = clamped.Limit;
        const SizeType end = clamped.End() > source.Count() ? source.Count() : clamped.End();
        for (SizeType i = clamped.Offset; i < end; ++i)
        {
            result.Items.Add(source[i]);
        }
        return result;
    }

    /// <summary>不透明游标编解码（"v1.&lt;offset hex&gt;.&lt;checksum&gt;"）。</summary>
    class CursorCodec final
    {
    private:
        /// <summary>FNV-1a 64 位哈希。</summary>
        /// <param name="data">字节串。</param>
        /// <param name="length">长度。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 Checksum(const char* data, SizeType length) noexcept
        {
            UInt64 hash = 1469598103934665603ull;
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<UInt64>(static_cast<unsigned char>(data[i]));
                hash *= 1099511628211ull;
            }
            return hash;
        }

        /// <summary>无符号整数转十六进制串。</summary>
        /// <param name="value">源值。</param>
        /// <returns>小写十六进制串。</returns>
        [[nodiscard]] static String ToHex(UInt64 value)
        {
            char buffer[17];
            std::snprintf(buffer, sizeof(buffer), "%llx",
                          static_cast<unsigned long long>(value));
            return String(buffer);
        }

    public:
        /// <summary>把偏移编码成游标。</summary>
        /// <param name="offset">起始偏移。</param>
        /// <returns>游标串。</returns>
        [[nodiscard]] static String Encode(SizeType offset)
        {
            const String body = ToHex(static_cast<UInt64>(offset));
            const UInt64 checksum = Checksum(body.CStr(), body.Length());
            return String("v1.") + body + String(".") + ToHex(checksum);
        }

        /// <summary>解析游标；校验和不匹配或格式非法时返回 false。</summary>
        /// <param name="cursor">游标串。</param>
        /// <param name="offset">输出：起始偏移。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryDecode(const String& cursor, SizeType& offset)
        {
            const SizeType first = cursor.IndexOf('.');
            if (first == 0 || first + 1 >= cursor.Length()) { return false; }
            const String prefix = cursor.SubString(0, first);
            if (!(prefix == String("v1"))) { return false; }
            const SizeType second = cursor.IndexOf('.', first + 1);
            if (second == SizeType(-1) || second + 1 >= cursor.Length()) { return false; }
            const String body = cursor.SubString(first + 1, second - first - 1);
            const String signature = cursor.SubString(second + 1, cursor.Length() - second - 1);
            if (body.IsEmpty() || signature.IsEmpty()) { return false; }

            UInt64 value = 0;
            for (SizeType i = 0; i < body.Length(); ++i)
            {
                const char character = body[i];
                UInt64 digit = 0;
                if (character >= '0' && character <= '9') { digit = static_cast<UInt64>(character - '0'); }
                else if (character >= 'a' && character <= 'f') { digit = static_cast<UInt64>(character - 'a' + 10); }
                else { return false; }
                if (value > (~0ull - digit) / 16ull) { return false; }
                value = value * 16ull + digit;
            }
            if (!(signature == ToHex(Checksum(body.CStr(), body.Length())))) { return false; }
            offset = static_cast<SizeType>(value);
            return true;
        }
    };
}
