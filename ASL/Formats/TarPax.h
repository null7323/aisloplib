// ASL/Formats/TarPax.h
// tar PAX 扩展头
#ifndef ASL_FORMATS_TARPAX_H
#define ASL_FORMATS_TARPAX_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PAX 扩展记录。</summary>
    struct PaxRecord
    {
        /// <summary>关键字（如 path、size、mtime）。</summary>
        String Key;
        /// <summary>值。</summary>
        String Value;
    };

    /// <summary>PAX 扩展头解析器。</summary>
    class TarPax final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TarPax() = delete;
        /// <summary>解析 PAX 负载（"len key=value\n" 序列）。</summary>
        /// <param name="data">负载。</param>
        /// <param name="count">字节数。</param>
        /// <param name="records">输出记录（先清空）。</param>
        /// <returns>记录个数；格式非法时返回已解析个数。</returns>
        static SizeType Parse(const Byte* data, SizeType count, Collections::List<PaxRecord>& records)
        {
            records.Clear();
            records.Reserve(count);
            if (data == nullptr) { return 0; }
            SizeType offset = 0;
            while (offset < count)
            {
                SizeType length = 0;
                SizeType cursor = offset;
                while (cursor < count && data[cursor] >= '0' && data[cursor] <= '9')
                {
                    length = length * 10 + static_cast<SizeType>(data[cursor] - '0');
                    ++cursor;
                }
                if (cursor >= count || data[cursor] != ' ' || length == 0) { break; }
                if (offset + length > count) { break; }
                const SizeType bodyBegin = cursor + 1;
                SizeType bodyEnd = offset + length;
                if (bodyEnd > bodyBegin && data[bodyEnd - 1] == '\n') { --bodyEnd; }
                SizeType equals = bodyBegin;
                while (equals < bodyEnd && data[equals] != '=') { ++equals; }
                if (equals >= bodyEnd) { break; }
                PaxRecord record;
                for (SizeType i = bodyBegin; i < equals; ++i)
                {
                    record.Key.PushBack(static_cast<char>(data[i]));
                }
                for (SizeType i = equals + 1; i < bodyEnd; ++i)
                {
                    record.Value.PushBack(static_cast<char>(data[i]));
                }
                records.PushBack(std::move(record));
                offset += length;
            }
            return records.Count();
        }
        /// <summary>按关键字查找值。</summary>
        /// <param name="records">记录列表。</param>
        /// <param name="key">关键字。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Find(const Collections::List<PaxRecord>& records, StringView key,
                                       String& value)
        {
            for (SizeType index = 0; index < records.Count(); ++index)
            {
                if (records[index].Key == String(key))
                {
                    value = records[index].Value;
                    return true;
                }
            }
            return false;
        }
    };
}
#endif  // ASL_FORMATS_TARPAX_H
