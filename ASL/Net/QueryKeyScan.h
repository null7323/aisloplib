// ASL/Net/QueryKeyScan.h
// 查询串键值定位
#ifndef ASL_NET_QUERYKEYSCAN_H
#define ASL_NET_QUERYKEYSCAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>查询串中键值的零拷贝定位。</summary>
    /// <remarks>
    /// 按 '&amp;' 切分后逐段比较键，命中后再找 '='；
    /// 返回值只是原文偏移，调用方需要时再做百分号解码，避免无谓分配。
    /// </remarks>
    class QueryKeyScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QueryKeyScan() = delete;
        /// <summary>统计键值对个数。</summary>
        /// <param name="query">查询串（不含 '?'）。</param>
        /// <returns>非空段个数。</returns>
        [[nodiscard]] static SizeType Count(StringView query) noexcept
        {
            if (query.Length() == 0) { return 0; }
            SizeType total = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= query.Length(); ++i)
            {
                const bool atEnd = i == query.Length();
                if (!atEnd && query.Data()[i] != '&') { continue; }
                if (i > start) { ++total; }
                start = i + 1;
            }
            return total;
        }
        /// <summary>查找键对应的值位置。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">键名。</param>
        /// <param name="valueOffset">输出值在原文中的偏移。</param>
        /// <param name="valueLength">输出值长度。</param>
        /// <returns>命中返回 true（无等号时值长度为 0）。</returns>
        static bool Find(StringView query, StringView key, SizeType& valueOffset,
                         SizeType& valueLength) noexcept
        {
            valueOffset = 0;
            valueLength = 0;
            if (query.Length() == 0 || key.Length() == 0) { return false; }
            SizeType start = 0;
            while (start <= query.Length())
            {
                SizeType end = start;
                while (end < query.Length() && query.Data()[end] != '&') { ++end; }
                SizeType equals = start;
                while (equals < end && query.Data()[equals] != '=') { ++equals; }
                if (equals - start == key.Length())
                {
                    bool matched = true;
                    const SizeType keyLength = key.Length();
                    for (SizeType i = 0; i < keyLength; ++i)
                    {
                        if (query.Data()[start + i] != key.Data()[i])
                        {
                            matched = false;
                            break;
                        }
                    }
                    if (matched)
                    {
                        if (equals < end)
                        {
                            valueOffset = equals + 1;
                            valueLength = end - equals - 1;
                        }
                        else
                        {
                            valueOffset = end;
                            valueLength = 0;
                        }
                        return true;
                    }
                }
                if (end >= query.Length()) { break; }
                start = end + 1;
            }
            return false;
        }
        /// <summary>判断键是否存在（值可空）。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">键名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(StringView query, StringView key) noexcept
        {
            SizeType offset = 0;
            SizeType length = 0;
            return Find(query, key, offset, length);
        }
    };
}
#endif  // ASL_NET_QUERYKEYSCAN_H
