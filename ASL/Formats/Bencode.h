#pragma once

// ============================================================================
//  ASL/Formats/Bencode.h
//  Bencode（BitTorrent 元信息格式）：整数 / 字节串 / 列表 / 有序字典
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  .torrent 文件、DHT 消息、Tracker 响应都用 bencode。格式很小，但“长度前缀
//  字节串 + 嵌套列表/字典 + 字典键排序”有一套严格规则，手写解析容易在长度、
//  前导零和嵌套深度上出错。本模块提供值树、编码与严格解码。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 整数 i<decimal>e：禁止前导零、禁止 -0、Int64 溢出报错；
//  * 字节串 <len>:<bytes>；长度必须与剩余输入匹配；
//  * 列表 l...e、字典 d<key><value>...e；编码时按字节序排序键；
//  * 解码深度上限 64，防止恶意嵌套；解码要求消费完整输入；
//  * 字典允许重复键（解码保留全部；Find 返回第一个），编码不主动去重。
//
//  边界
//  --------------------------------------------------------------------------
//  * 空输入、截断、非法字符、长度溢出、超深嵌套均返回 false；
//  * 字节串按原始字节保存，不校验 UTF-8；
//  * 整数只支持 Int64 范围。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>Bencode 值。</summary>
    struct BencodeValue final
    {
        /// <summary>值种类。</summary>
        enum class Kind : UInt8
        {
            /// <summary>整数。</summary>
            Integer = 0,
            /// <summary>字节串。</summary>
            String = 1,
            /// <summary>列表。</summary>
            List = 2,
            /// <summary>字典。</summary>
            Dictionary = 3
        };

        /// <summary>种类。</summary>
        Kind Type = Kind::Integer;
        /// <summary>整数值。</summary>
        Int64 IntegerValue = 0;
        /// <summary>字节串值。</summary>
        String Text;
        /// <summary>列表元素。</summary>
        std::vector<BencodeValue> Items;
        /// <summary>字典键值对。</summary>
        std::vector<std::pair<String, BencodeValue>> Entries;

        /// <summary>构造整数。</summary>
        [[nodiscard]] static BencodeValue FromInteger(Int64 value)
        {
            BencodeValue result;
            result.Type = Kind::Integer;
            result.IntegerValue = value;
            return result;
        }

        /// <summary>构造字节串。</summary>
        [[nodiscard]] static BencodeValue FromString(StringView text)
        {
            BencodeValue result;
            result.Type = Kind::String;
            result.Text = String(text);
            return result;
        }

        /// <summary>构造空列表。</summary>
        [[nodiscard]] static BencodeValue MakeList()
        {
            BencodeValue result;
            result.Type = Kind::List;
            return result;
        }

        /// <summary>构造空字典。</summary>
        [[nodiscard]] static BencodeValue MakeDictionary()
        {
            BencodeValue result;
            result.Type = Kind::Dictionary;
            return result;
        }

        /// <summary>追加列表元素。</summary>
        void AddItem(BencodeValue value) { Items.push_back(std::move(value)); }

        /// <summary>设置字典键（存在则覆盖）。</summary>
        void Set(StringView key, BencodeValue value)
        {
            for (auto& entry : Entries)
            {
                if (entry.first == key)
                {
                    entry.second = std::move(value);
                    return;
                }
            }
            Entries.push_back({String(key), std::move(value)});
        }

        /// <summary>查找字典键。</summary>
        /// <param name="key">键。</param>
        /// <returns>值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const BencodeValue* Find(StringView key) const
        {
            for (const auto& entry : Entries)
            {
                if (entry.first == key) { return &entry.second; }
            }
            return nullptr;
        }
    };

    /// <summary>Bencode 编解码器。</summary>
    class Bencode final
    {
    private:
        /// <summary>解码深度上限。</summary>
        static constexpr UInt32 MaximumDepth = 64;

        /// <summary>追加 Int64 文本。</summary>
        static void AppendInteger(StringBuilder& builder, Int64 value)
        {
            char digits[24];
            std::size_t count = 0;
            const bool negative = value < 0;
            UInt64 magnitude = negative
                ? (~static_cast<UInt64>(value) + 1ull)
                : static_cast<UInt64>(value);
            do
            {
                digits[count++] = static_cast<char>('0' + (magnitude % 10));
                magnitude /= 10;
            } while (magnitude != 0);
            if (negative) { builder.Append('-'); }
            while (count > 0) { builder.Append(digits[--count]); }
        }

        /// <summary>递归编码。</summary>
        static void EncodeValue(const BencodeValue& value, StringBuilder& builder)
        {
            switch (value.Type)
            {
            case BencodeValue::Kind::Integer:
                builder.Append('i');
                AppendInteger(builder, value.IntegerValue);
                builder.Append('e');
                return;
            case BencodeValue::Kind::String:
                builder.Append(value.Text.Length()).Append(':').Append(value.Text);
                return;
            case BencodeValue::Kind::List:
                builder.Append('l');
                for (const BencodeValue& item : value.Items) { EncodeValue(item, builder); }
                builder.Append('e');
                return;
            default:
            {
                builder.Append('d');
                std::vector<std::pair<String, BencodeValue>> sorted = value.Entries;
                std::sort(sorted.begin(), sorted.end(),
                          [](const auto& left, const auto& right)
                          {
                              return left.first < right.first;
                          });
                for (const auto& entry : sorted)
                {
                    builder.Append(entry.first.Length()).Append(':')
                        .Append(entry.first);
                    EncodeValue(entry.second, builder);
                }
                builder.Append('e');
                return;
            }
            }
        }

        /// <summary>解析上下文。</summary>
        struct Reader final
        {
            /// <summary>字段 <c>Data</c>：保存所属类型的状态。</summary>
            const char* Data = nullptr;
            /// <summary>字段 <c>Size</c>：保存所属类型的状态。</summary>
            SizeType Size = 0;
            /// <summary>字段 <c>Position</c>：保存所属类型的状态。</summary>
            SizeType Position = 0;

            /// <summary>是否到末尾。</summary>
            [[nodiscard]] bool AtEnd() const noexcept { return Position >= Size; }
            /// <summary>当前字符。</summary>
            [[nodiscard]] char Peek() const noexcept { return Data[Position]; }
        };

        /// <summary>递归解析。</summary>
        static bool DecodeValue(Reader& reader, UInt32 depth, BencodeValue& value)
        {
            if (depth > MaximumDepth || reader.AtEnd()) { return false; }
            const char marker = reader.Peek();
            if (marker == 'i')
            {
                ++reader.Position;
                const bool negative = !reader.AtEnd() && reader.Peek() == '-';
                if (negative) { ++reader.Position; }
                if (reader.AtEnd() || reader.Peek() < '0' || reader.Peek() > '9')
                {
                    return false;
                }
                UInt64 magnitude = 0;
                bool any = false;
                if (reader.Peek() == '0')
                {
                    any = true;
                    ++reader.Position;
                    if (!reader.AtEnd() && reader.Peek() >= '0' && reader.Peek() <= '9')
                    {
                        return false;   // 前导零
                    }
                }
                while (!reader.AtEnd() && reader.Peek() >= '0' && reader.Peek() <= '9')
                {
                    any = true;
                    const UInt64 digit = static_cast<UInt64>(reader.Peek() - '0');
                    if (magnitude > (18446744073709551615ull - digit) / 10ull)
                    {
                        return false;
                    }
                    magnitude = magnitude * 10ull + digit;
                    ++reader.Position;
                }
                if (!any || reader.AtEnd() || reader.Peek() != 'e') { return false; }
                ++reader.Position;
                if (negative)
                {
                    if (magnitude == 0 || magnitude > 9223372036854775808ull)
                    {
                        return false;
                    }
                    if (magnitude == 9223372036854775808ull)
                    {
                        value = BencodeValue::FromInteger(
                            std::numeric_limits<Int64>::min());
                    }
                    else
                    {
                        value = BencodeValue::FromInteger(-static_cast<Int64>(magnitude));
                    }
                }
                else
                {
                    if (magnitude > 9223372036854775807ull) { return false; }
                    value = BencodeValue::FromInteger(static_cast<Int64>(magnitude));
                }
                return true;
            }
            if (marker == 'l')
            {
                ++reader.Position;
                value = BencodeValue::MakeList();
                while (!reader.AtEnd() && reader.Peek() != 'e')
                {
                    BencodeValue item;
                    if (!DecodeValue(reader, depth + 1, item)) { return false; }
                    value.AddItem(std::move(item));
                }
                if (reader.AtEnd()) { return false; }
                ++reader.Position;
                return true;
            }
            if (marker == 'd')
            {
                ++reader.Position;
                value = BencodeValue::MakeDictionary();
                while (!reader.AtEnd() && reader.Peek() != 'e')
                {
                    if (reader.Peek() < '0' || reader.Peek() > '9') { return false; }
                    BencodeValue key;
                    if (!DecodeValue(reader, depth + 1, key)
                        || key.Type != BencodeValue::Kind::String)
                    {
                        return false;
                    }
                    BencodeValue item;
                    if (!DecodeValue(reader, depth + 1, item)) { return false; }
                    value.Entries.push_back({std::move(key.Text), std::move(item)});
                }
                if (reader.AtEnd()) { return false; }
                ++reader.Position;
                return true;
            }
            if (marker >= '0' && marker <= '9')
            {
                UInt64 length = 0;
                bool any = false;
                while (!reader.AtEnd() && reader.Peek() >= '0' && reader.Peek() <= '9')
                {
                    any = true;
                    const UInt64 digit = static_cast<UInt64>(reader.Peek() - '0');
                    if (length > (18446744073709551615ull - digit) / 10ull)
                    {
                        return false;
                    }
                    length = length * 10ull + digit;
                    ++reader.Position;
                }
                if (!any || reader.AtEnd() || reader.Peek() != ':') { return false; }
                ++reader.Position;
                if (length > static_cast<UInt64>(reader.Size - reader.Position))
                {
                    return false;
                }
                value = BencodeValue::FromString(
                    StringView(reader.Data + reader.Position,
                               static_cast<SizeType>(length)));
                reader.Position += static_cast<SizeType>(length);
                return true;
            }
            return false;
        }

    public:
        /// <summary>构造 <c>Bencode</c>：按参数初始化实例。</summary>
        Bencode() = delete;

        /// <summary>编码。</summary>
        /// <param name="value">值树。</param>
        /// <returns>Bencode 文本。</returns>
        [[nodiscard]] static String Encode(const BencodeValue& value)
        {
            StringBuilder builder;
            EncodeValue(value, builder);
            return builder.ToString();
        }

        /// <summary>解码。</summary>
        /// <param name="text">Bencode 文本。</param>
        /// <param name="value">输出值树。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, BencodeValue& value)
        {
            Reader reader;
            reader.Data = text.Data();
            reader.Size = text.Length();
            if (reader.Size == 0) { return false; }
            if (!DecodeValue(reader, 0, value)) { return false; }
            return reader.AtEnd();
        }
    };
}  // namespace ASL::Formats
