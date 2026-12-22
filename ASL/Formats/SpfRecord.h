// ASL/Formats/SpfRecord.h
// SPF 记录（v=spf1）
#ifndef ASL_FORMATS_SPFRECORD_H
#define ASL_FORMATS_SPFRECORD_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SPF 机制。</summary>
    struct SpfMechanism
    {
        /// <summary>限定符（+ - ~ ?）。</summary>
        char Qualifier = '+';
        /// <summary>机制名（all / ip4 / include 等，小写）。</summary>
        String Name;
        /// <summary>参数（如 include 的域名）。</summary>
        String Value;
    };

    /// <summary>SPF 记录摘要。</summary>
    struct SpfRecord
    {
        /// <summary>是否以 v=spf1 开头。</summary>
        bool Valid = false;
        /// <summary>机制列表。</summary>
        Collections::List<SpfMechanism> Mechanisms;

        /// <summary>解析 SPF 记录。</summary>
        /// <param name="text">记录文本（可带引号）。</param>
        /// <returns>解析结果。</returns>
        static SpfRecord Parse(StringView text)
        {
            SpfRecord record;
            StringView body = text.Trim();
            if (body.Length() >= 2 && body.Data()[0] == '"')
            {
                body = body.SubString(1, body.Length() - 2);
            }
            if (!body.StartsWith(StringView("v=spf1")))
            {
                return record;
            }
            record.Valid = true;
            SizeType index = 6;
            while (index < body.Length())
            {
                while (index < body.Length() && body.Data()[index] == ' ') { ++index; }
                const SizeType begin = index;
                while (index < body.Length() && body.Data()[index] != ' ') { ++index; }
                if (index == begin) { break; }
                const StringView token = body.SubString(begin, index - begin);
                SpfMechanism mechanism;
                SizeType cursor = 0;
                if (token.Data()[0] == '+' || token.Data()[0] == '-' || token.Data()[0] == '~'
                    || token.Data()[0] == '?')
                {
                    mechanism.Qualifier = token.Data()[0];
                    cursor = 1;
                }
                SizeType separator = cursor;
                while (separator < token.Length() && token.Data()[separator] != ':'
                       && token.Data()[separator] != '=')
                {
                    ++separator;
                }
                mechanism.Name = token.SubString(cursor, separator - cursor).ToString();
                if (separator < token.Length())
                {
                    mechanism.Value = token.SubString(separator + 1).ToString();
                }
                record.Mechanisms.PushBack(std::move(mechanism));
            }
            return record;
        }
        /// <summary>是否以 -all 结尾（严格策略）。</summary>
        /// <returns>严格拒绝返回 true。</returns>
        [[nodiscard]] bool IsStrict() const
        {
            if (Mechanisms.Count() == 0) { return false; }
            const SpfMechanism& last = Mechanisms[Mechanisms.Count() - 1];
            return last.Name == String("all") && last.Qualifier == '-';
        }
    };
}
#endif  // ASL_FORMATS_SPFRECORD_H
