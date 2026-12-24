// ASL/Formats/CargoLockFile.h
// Rust 包管理器锁文件 Cargo.lock
#ifndef ASL_FORMATS_CARGOLOCKFILE_H
#define ASL_FORMATS_CARGOLOCKFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Cargo.lock 摘要。</summary>
    struct CargoLockFields
    {
        /// <summary>[[package]] 块数。</summary>
        SizeType PackageCount = 0;
        /// <summary>首个包的名称。</summary>
        String FirstName;
        /// <summary>首个包的版本。</summary>
        String FirstVersion;
        /// <summary>锁文件自身的 version 字段（格式版本）。</summary>
        SizeType FormatVersion = 0;
    };

    /// <summary>Cargo.lock 解析器：按 [[package]] 块统计包，块外的 version 是格式版本。</summary>
    class CargoLockFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CargoLockFile() = delete;
        /// <summary>解析 Cargo.lock 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>至少有一个 [[package]] 块时返回 true。</returns>
        static bool Parse(StringView text, CargoLockFields& fields)
        {
            CargoLockFields result;
            bool inPackage = false;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                if (line.StartsWith(StringView("[[package]]"))) { ++result.PackageCount; inPackage = true; continue; }
                if (line[0] == '[') { inPackage = false; continue; }
                if (inPackage && line.StartsWith(StringView("name =")))
                {
                    if (result.PackageCount == 1) { result.FirstName = String(ReadValue(line)); }
                    continue;
                }
                if (!line.StartsWith(StringView("version ="))) { continue; }
                const StringView value = ReadValue(line);
                SizeType format = 0;
                if (!inPackage) { if (TrySize(value, format)) { result.FormatVersion = format; } continue; }
                if (result.PackageCount == 1) { result.FirstVersion = String(value); }
            }
            fields = std::move(result);
            return fields.PackageCount > 0;
        }
        /// <summary>判断是否解析到首个包名。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>首个包名非空时返回 true。</returns>
        [[nodiscard]] static bool HasFirstPackage(const CargoLockFields& fields) noexcept
        {
            return !fields.FirstName.IsEmpty();
        }
    private:
        /// <summary>读取等号之后的值，带引号则去引号。</summary>
        static StringView ReadValue(StringView line) noexcept
        {
            const SizeType equal = line.IndexOf('=');
            if (equal == StringView::NPos) { return StringView(); }
            const StringView rest = line.SubString(equal + 1).Trim();
            if (rest.IsEmpty() || rest[0] != '"') { return rest; }
            const SizeType close = rest.IndexOf('"', 1);
            if (close == StringView::NPos) { return StringView(); }
            return rest.SubString(1, close - 1);
        }
        /// <summary>把纯数字文本转成整数。</summary>
        static bool TrySize(StringView text, SizeType& value) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] < '0' || text[index] > '9') { return false; }
                result = result * 10 + static_cast<SizeType>(text[index] - '0');
            }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_CARGOLOCKFILE_H
