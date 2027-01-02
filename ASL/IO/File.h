#pragma once

// ============================================================================
//  ASL/IO/File.h
//  文件读写与元数据
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 全部接口都是"一次性整文件"语义：读 / 写都会在内部完成打开、读写、关闭，
//     适合配置文件、序列化结果这类场景；需要流式处理请用 FileStream。
//  2. 文本默认按 UTF-8 处理，写入时可选 BOM；读取时自动识别
//     UTF-8 BOM / UTF-16 LE / UTF-16 BE 三种常见开头。
//  3. 失败一律返回 false（或空内容），不抛异常；具体错误码见
//     Implementation::GetLastSystemError()。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Text/Encoding.h"
#include "FileSystem.h"
#include "Path.h"

namespace ASL::IO
{
    /// <summary>类型 <c>File</c>：职责与用法见下列公开成员。</summary>
    class File final
    {
    public:
        // --------------------------------------------------------------------
        // 存在性与元数据
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Exists</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Exists(const String& path) noexcept
        {
            Implementation::FileSystemEntry entry = Implementation::QueryEntry(path);
            return entry.exists && !entry.isDirectory;
        }

        /// <summary>文件字节数；不存在或失败返回 -1</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 GetLength(const String& path) noexcept
        {
            Implementation::FileSystemEntry entry = Implementation::QueryEntry(path);
            return (entry.exists && !entry.isDirectory) ? entry.size : -1;
        }

        /// <summary>获取 <c>GetLastWriteTimeUtc</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Time::DateTime GetLastWriteTimeUtc(const String& path) noexcept
        {
            return Implementation::QueryEntry(path).lastWriteTimeUtc;
        }

        /// <summary>获取 <c>GetCreationTimeUtc</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Time::DateTime GetCreationTimeUtc(const String& path) noexcept
        {
            return Implementation::QueryEntry(path).creationTimeUtc;
        }

        // --------------------------------------------------------------------
        // 删除 / 复制 / 移动
        // --------------------------------------------------------------------
        /// <summary>移除 <c>Delete</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Delete(const String& path) noexcept
        {
#if defined(_WIN32)
            return ::DeleteFileW(Implementation::ToNativePath(path).c_str()) != 0;
#else
            return ::unlink(Implementation::ToNativePath(path).c_str()) == 0;
#endif
        }

        /// <summary>提供 <c>Copy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="overwrite">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Copy(const String& source, const String& destination, bool overwrite = false) noexcept
        {
#if defined(_WIN32)
            std::wstring wideSource = Implementation::ToNativePath(source);
            std::wstring wideDestination = Implementation::ToNativePath(destination);
            return ::CopyFileW(wideSource.c_str(), wideDestination.c_str(), overwrite ? 0 : 1) != 0;
#else
            NativePath sourcePath = Implementation::ToNativePath(source);
            NativePath destinationPath = Implementation::ToNativePath(destination);
            if (!overwrite && ::access(destinationPath.c_str(), F_OK) == 0)
            {
                return false;
            }
            std::FILE* input = std::fopen(sourcePath.c_str(), "rb");
            if (input == nullptr)
            {
                return false;
            }
            std::FILE* output = std::fopen(destinationPath.c_str(), "wb");
            if (output == nullptr)
            {
                std::fclose(input);
                return false;
            }
            char buffer[64 * 1024];
            SizeType read = 0;
            bool success = true;
            while ((read = std::fread(buffer, 1, sizeof(buffer), input)) > 0)
            {
                if (std::fwrite(buffer, 1, read, output) != read)
                {
                    success = false;
                    break;
                }
            }
            if (std::ferror(input) != 0)
            {
                success = false;
            }
            std::fclose(input);
            if (std::fclose(output) != 0)
            {
                success = false;
            }
            if (!success)
            {
                ::unlink(destinationPath.c_str());
            }
            return success;
#endif
        }

        /// <summary>提供 <c>Move</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="overwrite">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Move(const String& source, const String& destination, bool overwrite = false) noexcept
        {
#if defined(_WIN32)
            std::wstring wideSource = Implementation::ToNativePath(source);
            std::wstring wideDestination = Implementation::ToNativePath(destination);
            DWORD flags = overwrite ? MOVEFILE_REPLACE_EXISTING : 0;
            return ::MoveFileExW(wideSource.c_str(), wideDestination.c_str(), flags) != 0;
#else
            NativePath sourcePath = Implementation::ToNativePath(source);
            NativePath destinationPath = Implementation::ToNativePath(destination);
            if (!overwrite && ::access(destinationPath.c_str(), F_OK) == 0)
            {
                return false;
            }
            return ::rename(sourcePath.c_str(), destinationPath.c_str()) == 0;
#endif
        }

        // --------------------------------------------------------------------
        // 读
        // --------------------------------------------------------------------
        /// <summary>执行 <c>ReadAllBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool ReadAllBytes(const String& path, Collections::List<Byte>& output)
        {
            output.Clear();
            std::FILE* stream = OpenStream(path, "rb");
            if (stream == nullptr)
            {
                return false;
            }

            // 先按文件长度一次性分配，避免反复扩容
            Int64 length = GetLength(path);
            if (length > 0)
            {
                output.ResizeUninitialized(static_cast<SizeType>(length));
                SizeType read = std::fread(output.Data(), 1, output.Count(), stream);
                output.Resize(read);
            }

            // 文件可能在取长度之后又变长：继续读到结尾
            Byte buffer[64 * 1024];
            SizeType chunk = 0;
            while ((chunk = std::fread(buffer, 1, sizeof(buffer), stream)) > 0)
            {
                output.PushRange(buffer, chunk);
            }
            bool success = std::ferror(stream) == 0;
            std::fclose(stream);
            return success;
        }

        /// <summary>读取整个文件；失败返回空数组</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> ReadAllBytes(const String& path)
        {
            Collections::List<Byte> content;
            (void)ReadAllBytes(path, content);
            return content;
        }

        /// <summary>读取文本（自动识别 UTF-8 / UTF-16 BOM），输出始终是 UTF-8</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool ReadAllText(const String& path, String& output)
        {
            Collections::List<Byte> raw;
            if (!ReadAllBytes(path, raw))
            {
                return false;
            }
            output = DecodeText(raw);
            return true;
        }

        /// <summary>执行 <c>ReadAllText</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ReadAllText(const String& path)
        {
            String text;
            (void)ReadAllText(path, text);
            return text;
        }

        /// <summary>按行拆分（去掉行尾的 \r）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="lines">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool ReadAllLines(const String& path, Collections::List<String>& lines)
        {
            lines.Clear();
            lines.Reserve(path.Length());
            String text;
            if (!ReadAllText(path, text))
            {
                return false;
            }

            SizeType start = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == '\n')
                {
                    SizeType length = i - start;
                    if (length > 0 && text[start + length - 1] == '\r')
                    {
                        --length;
                    }
                    if (i == text.Length() && length == 0)
                    {
                        break;   // 末尾换行不产生空行
                    }
                    lines.PushBack(text.SubString(start, length));
                    start = i + 1;
                }
            }
            return true;
        }

        // --------------------------------------------------------------------
        // 写
        // --------------------------------------------------------------------
        /// <summary>执行 <c>WriteAllBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool WriteAllBytes(const String& path, const void* data, SizeType length)
        {
            std::FILE* stream = OpenStream(path, "wb");
            if (stream == nullptr)
            {
                return false;
            }
            SizeType written = (length == 0) ? 0 : std::fwrite(data, 1, length, stream);
            bool success = (written == length);
            if (std::fclose(stream) != 0)
            {
                success = false;
            }
            return success;
        }

        /// <summary>执行 <c>WriteAllBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool WriteAllBytes(const String& path, const Collections::List<Byte>& data)
        {
            return WriteAllBytes(path, data.Data(), data.Count());
        }

        /// <summary>执行 <c>WriteAllText</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="withBom">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool WriteAllText(const String& path, const String& text, bool withBom = false)
        {
            if (!withBom)
            {
                return WriteAllBytes(path, text.Data(), text.Length());
            }
            static constexpr Byte bom[3] = { 0xEF, 0xBB, 0xBF };
            std::FILE* stream = OpenStream(path, "wb");
            if (stream == nullptr)
            {
                return false;
            }
            bool success = std::fwrite(bom, 1, 3, stream) == 3 &&
                           (text.Length() == 0 || std::fwrite(text.Data(), 1, text.Length(), stream) == text.Length());
            if (std::fclose(stream) != 0)
            {
                success = false;
            }
            return success;
        }

        /// <summary>函数 <c>WriteAllLines</c>：按参数完成对应操作。</summary>
        /// <param name="path">输入参数 <c>path</c>。</param>
        /// <param name="lines">输入参数 <c>lines</c>。</param>
        /// <param name="lineEnding">输入参数 <c>lineEnding</c>。</param>
        /// <returns>操作结果。</returns>
        static bool WriteAllLines(const String& path, const Collections::List<String>& lines,
                                  const char* lineEnding = "\n")
        {
            StringBuilder builder;
            for (SizeType i = 0; i < lines.Count(); ++i)
            {
                builder.Append(lines[i]);
                builder.Append(lineEnding);
            }
            String text = builder.ToString();
            return WriteAllBytes(path, text.Data(), text.Length());
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool AppendAllText(const String& path, const String& text)
        {
            std::FILE* stream = OpenStream(path, "ab");
            if (stream == nullptr)
            {
                return false;
            }
            SizeType written = (text.Length() == 0) ? 0 : std::fwrite(text.Data(), 1, text.Length(), stream);
            bool success = (written == text.Length());
            if (std::fclose(stream) != 0)
            {
                success = false;
            }
            return success;
        }

    private:
        /// <summary>执行 <c>OpenStream</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static std::FILE* OpenStream(const String& path, const char* mode)
        {
#if defined(_WIN32)
            std::wstring widePath = Implementation::ToNativePath(path);
            std::wstring wideMode(mode, mode + std::strlen(mode));
            std::FILE* stream = nullptr;
            if (::_wfopen_s(&stream, widePath.c_str(), wideMode.c_str()) != 0)
            {
                return nullptr;
            }
            return stream;
#else
            return std::fopen(Implementation::ToNativePath(path).c_str(), mode);
#endif
        }

        /// <summary>BOM 识别 + 转成 UTF-8</summary>
        /// <param name="raw">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String DecodeText(const Collections::List<Byte>& raw)
        {
            if (raw.Count() >= 3 && raw[0] == 0xEF && raw[1] == 0xBB && raw[2] == 0xBF)
            {
                return String(reinterpret_cast<const char*>(raw.Data()) + 3, raw.Count() - 3);
            }
            if (raw.Count() >= 2 && raw[0] == 0xFF && raw[1] == 0xFE)
            {
                const char16_t* wide = reinterpret_cast<const char16_t*>(raw.Data() + 2);
                SizeType wideLength = (raw.Count() - 2) / sizeof(char16_t);
                Collections::List<char> utf8;
                (void)Text::Utf8Codec::ConvertUtf16ToUtf8(Collections::Span<const char16_t>(wide, wideLength), utf8);
                return String(utf8.Data(), utf8.Count());
            }
            if (raw.Count() >= 2 && raw[0] == 0xFE && raw[1] == 0xFF)
            {
                const char16_t* wide = reinterpret_cast<const char16_t*>(raw.Data() + 2);
                SizeType wideLength = (raw.Count() - 2) / sizeof(char16_t);
                Collections::List<char16_t> swapped;
                swapped.Resize(wideLength);
                for (SizeType i = 0; i < wideLength; ++i)
                {
                    swapped[i] = static_cast<char16_t>((wide[i] >> 8) | (wide[i] << 8));   // 大端 → 小端
                }
                Collections::List<char> utf8;
                (void)Text::Utf8Codec::ConvertUtf16ToUtf8(
                    Collections::Span<const char16_t>(swapped.Data(), swapped.Count()), utf8);
                return String(utf8.Data(), utf8.Count());
            }
            return String(reinterpret_cast<const char*>(raw.Data()), raw.Count());
        }
    };
}  // namespace ASL::IO
