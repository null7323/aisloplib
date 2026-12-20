// ============================================================================
//  ASL/Net/QueryStringFast.h
//  查询串解析快速路径：零分配键值视图 + 精确百分号解码预校验
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 路由、OAuth 回调与表单处理需要把 a=1&b=two 拆成键值对。先整体
//  解码再按 & 切分会破坏转义后的分隔符；本文件返回原始键值视图，交由
//  调用方按需对单键/单值解码，NextPair 跳过空段与可选前导 ?，百分号
//  解码先做完整合法性校验再写出，失败不改输出且 '+' 处理可选。
// ============================================================================
#ifndef ASL_NET_QUERYSTRINGFAST_H
#define ASL_NET_QUERYSTRINGFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>URL 查询串键值遍历与百分号解码工具。</summary>
    class QueryStringFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QueryStringFast() = delete;

        /// <summary>读取下一个查询键值对。</summary>
        /// <param name="query">查询串（可含前导 ?）。</param>
        /// <param name="offset">读写字节偏移，首次传入 0。</param>
        /// <param name="key">输出等号前的原始键视图。</param>
        /// <param name="value">输出等号后的原始值视图；无等号时为空。</param>
        /// <returns>读到键值对返回 true；结束时返回 false。</returns>
        [[nodiscard]] static bool NextPair(StringView query, SizeType& offset,
                                             StringView& key,
                                             StringView& value) noexcept
        {
            key = StringView();
            value = StringView();
            const SizeType length = query.Length();
            if (length == 0) { offset = 0; return false; }
            if (offset == 0 && query[0] == '?') { ++offset; }
            SizeType pos = offset;
            while (pos < length && query[pos] == '&') { ++pos; }
            if (pos >= length)
            {
                offset = length;
                return false;
            }
            const SizeType start = pos;
            while (pos < length && query[pos] != '&') { ++pos; }
            const SizeType end = pos;
            offset = (pos < length) ? pos + 1 : length;
            SizeType equals = start;
            while (equals < end && query[equals] != '=') { ++equals; }
            if (equals == end)
            {
                key = query.SubView(start, end - start);
            }
            else
            {
                key = query.SubView(start, equals - start);
                value = query.SubView(equals + 1, end - equals - 1);
            }
            return true;
        }

        /// <summary>统计查询串中非空键值对数量。</summary>
        /// <param name="query">查询串。</param>
        /// <returns>键值对个数。</returns>
        [[nodiscard]] static SizeType CountPairs(StringView query) noexcept
        {
            SizeType offset = 0;
            SizeType count = 0;
            StringView key;
            StringView value;
            while (NextPair(query, offset, key, value)) { ++count; }
            return count;
        }

        /// <summary>按键查找第一个匹配的原始值视图。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="wantedKey">要查找的完整键（未解码）。</param>
        /// <param name="value">找到时写入原始值视图。</param>
        /// <returns>找到返回 true；否则返回 false 且不改 value。</returns>
        [[nodiscard]] static bool Find(StringView query, StringView wantedKey,
                                         StringView& value) noexcept
        {
            SizeType offset = 0;
            StringView key;
            StringView current;
            while (NextPair(query, offset, key, current))
            {
                if (key == wantedKey)
                {
                    value = current;
                    return true;
                }
            }
            return false;
        }

        /// <summary>对单个组件做百分号解码。</summary>
        /// <param name="input">原始组件视图。</param>
        /// <param name="plusAsSpace">是否把 '+' 解码为空格。</param>
        /// <param name="output">输出字符串，先清空后写入；非法输入保持不变。</param>
        /// <returns>解码成功返回 true；存在不完整或非法 % 转义返回 false。</returns>
        [[nodiscard]] static bool PercentDecode(StringView input, bool plusAsSpace,
                                                  String& output)
        {
            const SizeType length = input.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                if (input[i] == '%')
                {
                    if (i + 2 >= length || HexValue(input[i + 1]) < 0 ||
                        HexValue(input[i + 2]) < 0)
                    {
                        return false;
                    }
                }
            }
            output.Clear();
            output.Reserve(length);
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = input[i];
                if (ch == '%')
                {
                    const int high = HexValue(input[i + 1]);
                    const int low = HexValue(input[i + 2]);
                    output.PushBack(static_cast<char>((high << 4) | low));
                    i += 2;
                }
                else if (ch == '+' && plusAsSpace)
                {
                    output.PushBack(' ');
                }
                else
                {
                    output.PushBack(ch);
                }
            }
            return true;
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_QUERYSTRINGFAST_H
