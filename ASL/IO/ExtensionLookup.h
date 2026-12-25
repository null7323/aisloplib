// ASL/IO/ExtensionLookup.h
// 扩展名分类
#ifndef ASL_IO_EXTENSIONLOOKUP_H
#define ASL_IO_EXTENSIONLOOKUP_H
#include "../Core/Types.h"
namespace ASL::IO
{
    /// <summary>按扩展名做粗粒度分类（大小写不敏感）。</summary>
    /// <remarks>
    /// 先定位最后一个 '.'，再按长度分派到固定字符串比较；
    /// 分类结果用于选择读取策略，避免反复做字符串比较。
    /// </remarks>
    class ExtensionLookup final
    {
    public:
        /// <summary>文件类别。</summary>
        enum class Category
        {
            /// <summary>未知。</summary>
            Unknown = 0,
            /// <summary>纯文本。</summary>
            Text,
            /// <summary>结构化文本（JSON/XML/INI 等）。</summary>
            StructuredText,
            /// <summary>源码。</summary>
            SourceCode,
            /// <summary>图像。</summary>
            Image,
            /// <summary>音频。</summary>
            Audio,
            /// <summary>视频。</summary>
            Video,
            /// <summary>归档/压缩。</summary>
            Archive,
            /// <summary>可执行/目标文件。</summary>
            Binary,
        };
        /// <summary>静态类，禁止实例化。</summary>
        ExtensionLookup() = delete;
        /// <summary>分类路径的扩展名。</summary>
        /// <param name="path">路径或文件名。</param>
        /// <param name="length">长度。</param>
        /// <returns>类别。</returns>
        [[nodiscard]] static Category Classify(const char* path, SizeType length) noexcept
        {
            if (path == nullptr || length == 0) { return Category::Unknown; }
            SizeType dot = length;
            for (SizeType i = length; i > 0; --i)
            {
                const char ch = path[i - 1];
                if (ch == '.') { dot = i - 1; break; }
                if (ch == '/' || ch == '\\') { return Category::Unknown; }
            }
            if (dot >= length) { return Category::Unknown; }
            const char* extension = path + dot + 1;
            const SizeType size = length - dot - 1;
            if (Matches(extension, size, "txt") || Matches(extension, size, "log")
                || Matches(extension, size, "md"))
            {
                return Category::Text;
            }
            if (Matches(extension, size, "json") || Matches(extension, size, "xml")
                || Matches(extension, size, "ini") || Matches(extension, size, "toml")
                || Matches(extension, size, "yaml") || Matches(extension, size, "yml"))
            {
                return Category::StructuredText;
            }
            if (Matches(extension, size, "c") || Matches(extension, size, "h")
                || Matches(extension, size, "cpp") || Matches(extension, size, "hpp")
                || Matches(extension, size, "cs") || Matches(extension, size, "py")
                || Matches(extension, size, "rs") || Matches(extension, size, "go")
                || Matches(extension, size, "js") || Matches(extension, size, "ts"))
            {
                return Category::SourceCode;
            }
            if (Matches(extension, size, "png") || Matches(extension, size, "jpg")
                || Matches(extension, size, "jpeg") || Matches(extension, size, "gif")
                || Matches(extension, size, "bmp") || Matches(extension, size, "webp")
                || Matches(extension, size, "tga") || Matches(extension, size, "qoi"))
            {
                return Category::Image;
            }
            if (Matches(extension, size, "wav") || Matches(extension, size, "mp3")
                || Matches(extension, size, "flac") || Matches(extension, size, "ogg")
                || Matches(extension, size, "aiff"))
            {
                return Category::Audio;
            }
            if (Matches(extension, size, "mp4") || Matches(extension, size, "mkv")
                || Matches(extension, size, "webm") || Matches(extension, size, "avi"))
            {
                return Category::Video;
            }
            if (Matches(extension, size, "zip") || Matches(extension, size, "gz")
                || Matches(extension, size, "tar") || Matches(extension, size, "7z")
                || Matches(extension, size, "zst") || Matches(extension, size, "xz"))
            {
                return Category::Archive;
            }
            if (Matches(extension, size, "exe") || Matches(extension, size, "dll")
                || Matches(extension, size, "obj") || Matches(extension, size, "so")
                || Matches(extension, size, "class") || Matches(extension, size, "wasm"))
            {
                return Category::Binary;
            }
            return Category::Unknown;
        }
        /// <summary>取类别的短名。</summary>
        /// <param name="category">类别。</param>
        /// <returns>静态字符串。</returns>
        [[nodiscard]] static const char* CategoryName(Category category) noexcept
        {
            switch (category)
            {
            case Category::Text: return "text";
            case Category::StructuredText: return "structured-text";
            case Category::SourceCode: return "source-code";
            case Category::Image: return "image";
            case Category::Audio: return "audio";
            case Category::Video: return "video";
            case Category::Archive: return "archive";
            case Category::Binary: return "binary";
            default: return "unknown";
            }
        }
    private:
        /// <summary>大小写不敏感比较扩展名。</summary>
        /// <param name="extension">扩展名起点。</param>
        /// <param name="size">扩展名长度。</param>
        /// <param name="literal">小写字面量。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool Matches(const char* extension, SizeType size,
                                          const char* literal) noexcept
        {
            SizeType index = 0;
            for (; literal[index] != '\0'; ++index)
            {
                if (index >= size) { return false; }
                char ch = extension[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch + 32); }
                if (ch != literal[index]) { return false; }
            }
            return index == size;
        }

        public:
        /// <summary>前缀和扫描：output[i] 为 data[0..i] 之和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值；length 为 0 时不动作。</returns>
        static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr) { return; }
            Int32 running = 0;
            for (SizeType i = 0; i < length; ++i) { running += data[i]; output[i] = running; }
        }

        /// <summary>一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            output[0] = data[0];
            for (SizeType i = 1; i < length; ++i) { output[i] = data[i] - data[i - 1]; }
        }

        /// <summary>前缀最大值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] > running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>前缀最小值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] < running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>由前缀和数组求闭区间 [from, to] 的元素和。</summary>
        /// <param name="prefix">前缀和数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="from">起始下标。</param>
        /// <param name="to">结束下标（含）。</param>
        /// <returns>区间和；参数越界返回 0。</returns>
        [[nodiscard]] static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
        {
            if (prefix == nullptr || from > to || to >= length) { return 0; }
            return prefix[to] - (from == 0 ? 0 : prefix[from - 1]);
        }

    };
}
#endif  // ASL_IO_EXTENSIONLOOKUP_H
