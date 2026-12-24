// ASL/Formats/SqlMigrationName.h
// SQL 迁移文件名解析
#ifndef ASL_FORMATS_SQLMIGRATIONNAME_H
#define ASL_FORMATS_SQLMIGRATIONNAME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>迁移文件名摘要。</summary>
    struct SqlMigrationName
    {
        /// <summary>版本前缀（数字或 V1_2 形式，原样）。</summary>
        String Version;
        /// <summary>描述部分（下划线转空格）。</summary>
        String Description;
        /// <summary>方向（up/down；未知为空）。</summary>
        String Direction;
        /// <summary>是否可解析。</summary>
        bool Valid = false;

        /// <summary>解析形如 "20240101_create_users.sql" 的文件名。</summary>
        /// <param name="fileName">文件名（可含路径）。</param>
        /// <returns>解析结果。</returns>
        static SqlMigrationName Parse(StringView fileName)
        {
            SqlMigrationName result;
            SizeType slash = fileName.Length();
            for (SizeType index = fileName.Length(); index > 0; --index)
            {
                const char ch = fileName.Data()[index - 1];
                if (ch == '/' || ch == '\\')
                {
                    slash = index - 1;
                    break;
                }
            }
            StringView name = fileName.SubString(slash + (slash < fileName.Length() ? 1 : 0));
            if (slash >= fileName.Length()) { name = fileName; }
            // 去掉扩展名
            const SizeType dot = name.LastIndexOf(StringView("."));
            if (dot != InvalidIndex) { name = name.SubString(0, dot); }
            // 去掉方向后缀
            const SizeType underline = name.LastIndexOf(StringView("."));
            StringView base = name;
            if (underline != InvalidIndex)
            {
                const StringView suffix = name.SubString(underline + 1);
                if (suffix == StringView("up") || suffix == StringView("down"))
                {
                    result.Direction = suffix.ToString();
                    base = name.SubString(0, underline);
                }
            }
            SizeType separator = base.IndexOf(StringView("_"));
            if (separator == InvalidIndex) { return result; }
            result.Version = base.SubString(0, separator).ToString();
            if (result.Version.IsEmpty()) { return result; }
            for (SizeType index = 0; index < result.Version.Length(); ++index)
            {
                const char ch = result.Version[index];
                const bool valid = (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z')
                    || (ch >= 'a' && ch <= 'z') || ch == '.';
                if (!valid) { return result; }
            }
            String description;
            for (SizeType index = separator + 1; index < base.Length(); ++index)
            {
                const char ch = base.Data()[index];
                description.PushBack(ch == '_' ? ' ' : ch);
            }
            result.Description = description;
            result.Valid = !result.Description.IsEmpty();
            return result;
        }
        /// <summary>版本是否全为数字（时间戳式迁移）。</summary>
        /// <returns>全数字返回 true。</returns>
        [[nodiscard]] bool IsTimestampVersion() const
        {
            if (Version.IsEmpty()) { return false; }
            const SizeType VersionLength = Version.Length();
            for (SizeType index = 0; index < VersionLength; ++index)
            {
                if (Version[index] < '0' || Version[index] > '9') { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_SQLMIGRATIONNAME_H
