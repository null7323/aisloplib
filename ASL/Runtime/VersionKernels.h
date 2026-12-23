// ASL/Runtime/VersionKernels.h
// 版本号解析与比较内核
#ifndef ASL_RUNTIME_VERSIONKERNELS_H
#define ASL_RUNTIME_VERSIONKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>版本号解析与比较内核工具。</summary>
    class VersionKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VersionKernels() = delete;
        /// <summary>解析 1-3 段点分十进制版本号（缺省段补 0）。</summary>
        /// <param name="version">版本文本。</param>
        /// <param name="parts">输出三段数值。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView version, UInt32 parts[3]) noexcept
        {
            if (parts == nullptr || version.IsEmpty()) { return false; }
            parts[0] = 0; parts[1] = 0; parts[2] = 0;
            SizeType index = 0;
            for (SizeType part = 0; part < 3; ++part)
            {
                if (index >= version.Length()) { return true; }
                if (version[index] < '0' || version[index] > '9') { return false; }
                UInt64 value = 0;
                while (index < version.Length() && version[index] >= '0' && version[index] <= '9')
                {
                    value = value * 10 + static_cast<UInt64>(version[index] - '0');
                    if (value > 0xFFFFFFFFull) { return false; }
                    ++index;
                }
                parts[part] = static_cast<UInt32>(value);
                if (index >= version.Length()) { return true; }
                if (version[index] != '.' || part == 2) { return false; }
                ++index;
                if (index >= version.Length()) { return false; }
            }
            return index == version.Length();
        }
        /// <summary>比较两个版本串。</summary>
        /// <param name="left">左版本。</param>
        /// <param name="right">右版本。</param>
        /// <returns>左小于右返回 -1，相等返回 0，大于返回 1。</returns>
        [[nodiscard]] static int Compare(StringView left, StringView right) noexcept
        {
            UInt32 a[3] = {}, b[3] = {};
            const bool validA = Parse(left, a);
            const bool validB = Parse(right, b);
            if (!validA && !validB) { return 0; }
            if (!validA) { return -1; }
            if (!validB) { return 1; }
            for (SizeType i = 0; i < 3; ++i)
            {
                if (a[i] != b[i]) { return a[i] < b[i] ? -1 : 1; }
            }
            return 0;
        }
        /// <summary>判断实际版本是否兼容需求版本（主版本相同且不低于需求版本）。</summary>
        /// <param name="required">需求版本。</param>
        /// <param name="actual">实际版本。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] static bool IsCompatible(StringView required, StringView actual) noexcept
        {
            UInt32 a[3] = {}, b[3] = {};
            if (!Parse(required, a) || !Parse(actual, b)) { return false; }
            if (a[0] != b[0]) { return false; }
            return Compare(actual, required) >= 0;
        }
        /// <summary>把三段版本号格式化为文本。</summary>
        /// <param name="parts">三段数值。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType ToString(const UInt32 parts[3], String& output)
        {
            output.Clear();
            for (SizeType i = 0; i < 3; ++i)
            {
                if (i > 0) { output.PushBack('.'); }
                char digits[12] = {};
                SizeType count = 0;
                UInt32 value = parts[i];
                do { digits[count++] = static_cast<char>('0' + (value % 10u)); value /= 10u; }
                while (value > 0 && count < 12);
                while (count > 0) { output.PushBack(digits[--count]); }
            }
            return output.Length();
        }
        /// <summary>判断版本号是否仅由数字与点组成且合法。</summary>
        /// <param name="version">版本文本。</param>
        /// <returns>稳定格式返回 true。</returns>
        [[nodiscard]] static bool IsStable(StringView version) noexcept
        {
            UInt32 parts[3] = {};
            return Parse(version, parts);
        }
    };
}
#endif  // ASL_RUNTIME_VERSIONKERNELS_H
