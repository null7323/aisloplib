// ASL/Formats/AdsTxt.h
// ads.txt 授权卖方记录
#ifndef ASL_FORMATS_ADSTXT_H
#define ASL_FORMATS_ADSTXT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 ads.txt 记录。</summary>
    struct AdsTxtRecord
    {
        /// <summary>广告系统域名。</summary>
        String Domain;
        /// <summary>发布者账号 ID。</summary>
        String PublisherId;
        /// <summary>关系（DIRECT / RESELLER）。</summary>
        String Relationship;
        /// <summary>认证机构 ID（可选的第四段）。</summary>
        String AuthorityId;
    };

    /// <summary>ads.txt 摘要。</summary>
    struct AdsTxtDocument
    {
        /// <summary>记录列表。</summary>
        Collections::List<AdsTxtRecord> Records;
        /// <summary>变量行（形如 key=value 的行）。</summary>
        Collections::List<String> Variables;
    };

    /// <summary>ads.txt 解析器。</summary>
    /// <remarks>
    /// 每条记录是逗号分隔的三段或四段，段内允许空白；以 # 开头的是注释，
    /// 不含逗号且形如 key=value 的行是变量声明（如 contact=、managerdomain=）。
    /// 域名统一转小写后保存，便于后续做去重与查找。
    /// </remarks>
    class AdsTxt final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AdsTxt() = delete;
        /// <summary>解析 ads.txt 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>记录条数。</returns>
        static SizeType Parse(StringView text, AdsTxtDocument& document)
        {
            AdsTxtDocument result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty() || line.Data()[0] == '#') { continue; }
                if (line.IndexOf(',') == StringView::NPos)
                {
                    if (line.IndexOf('=') != StringView::NPos)
                    {
                        result.Variables.PushBack(String(line));
                    }
                    continue;
                }
                const Collections::List<StringView> fields = line.Split(',');
                if (fields.Count() < 3) { continue; }
                AdsTxtRecord record;
                record.Domain = String(fields[0].Trim());
                record.Domain.ToLowerInPlace();
                record.PublisherId = String(fields[1].Trim());
                record.Relationship = String(fields[2].Trim());
                if (fields.Count() > 3) { record.AuthorityId = String(fields[3].Trim()); }
                result.Records.PushBack(std::move(record));
            }
            document = std::move(result);
            return document.Records.Count();
        }
        /// <summary>统计直接授权（DIRECT）的记录条数。</summary>
        /// <param name="document">摘要。</param>
        /// <returns>条数（关系字段不区分大小写）。</returns>
        [[nodiscard]] static SizeType CountDirect(const AdsTxtDocument& document) noexcept
        {
            SizeType total = 0;
            for (SizeType index = 0; index < document.Records.Count(); ++index)
            {
                const String& value = document.Records[index].Relationship;
                const bool direct = value.Length() == 6 && (value[0] == 'D' || value[0] == 'd') &&
                                    (value[1] == 'I' || value[1] == 'i') &&
                                    (value[2] == 'R' || value[2] == 'r') &&
                                    (value[3] == 'E' || value[3] == 'e') &&
                                    (value[4] == 'C' || value[4] == 'c') &&
                                    (value[5] == 'T' || value[5] == 't');
                total += direct ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_FORMATS_ADSTXT_H
