// ASL/IO/FileNameHashFast.h
// 文件名哈希（大小写不敏感）
#ifndef ASL_IO_FILENAMEHASHFAST_H
#define ASL_IO_FILENAMEHASHFAST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>文件名的稳定哈希与等价判定。</summary>
    /// <remarks>
    /// 目录索引常需要"文件名 → 桶"的映射；这里把 ASCII 大写折叠为小写后
    /// 做 FNV-1a，保证大小写不同的同名文件命中同一个桶。
    /// </remarks>
    class FileNameHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileNameHashFast() = delete;
        /// <summary>计算文件名哈希。</summary>
        /// <param name="name">文件名。</param>
        /// <param name="ignoreCase">是否忽略 ASCII 大小写。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 Hash(StringView name, bool ignoreCase = true) noexcept
        {
            UInt64 hash = 14695981039346656037ull;
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                char ch = name.Data()[i];
                if (ignoreCase && ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                hash ^= static_cast<Byte>(ch);
                hash *= 1099511628211ull;
            }
            return hash;
        }
        /// <summary>比较两个文件名（可选忽略大小写）。</summary>
        /// <param name="left">左文件名。</param>
        /// <param name="right">右文件名。</param>
        /// <param name="ignoreCase">是否忽略大小写。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool Equals(StringView left, StringView right,
                                         bool ignoreCase = true) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left.Data()[i];
                char b = right.Data()[i];
                if (ignoreCase)
                {
                    if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                    if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>映射到桶下标。</summary>
        /// <param name="name">文件名。</param>
        /// <param name="bucketCount">桶数（2 的幂）。</param>
        /// <returns>桶下标。</returns>
        [[nodiscard]] static SizeType Bucket(StringView name, SizeType bucketCount) noexcept
        {
            if (bucketCount == 0) { return 0; }
            return static_cast<SizeType>(Hash(name) & static_cast<UInt64>(bucketCount - 1));
        }
        /// <summary>取扩展名（含点，大小写保留）。</summary>
        /// <param name="name">文件名。</param>
        /// <returns>扩展名视图；无扩展名返回空视图。</returns>
        [[nodiscard]] static StringView Extension(StringView name) noexcept
        {
            SizeType dot = name.Length();
            for (SizeType i = name.Length(); i > 0; --i)
            {
                const char ch = name.Data()[i - 1];
                if (ch == '.')
                {
                    dot = i - 1;
                    break;
                }
                if (ch == '/' || ch == '\\') { return StringView(); }
            }
            if (dot >= name.Length()) { return StringView(); }
            return name.SubString(dot);
        }
    };
}
#endif  // ASL_IO_FILENAMEHASHFAST_H
