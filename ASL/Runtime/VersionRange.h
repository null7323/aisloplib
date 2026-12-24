// ASL/Runtime/VersionRange.h
// 语义化版本范围匹配工具
#ifndef ASL_RUNTIME_VERSIONRANGE_H
#define ASL_RUNTIME_VERSIONRANGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>语义化版本范围匹配工具。</summary>
    class VersionRange final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VersionRange() = delete;
        /// <summary>解析点分三段数字（major.minor.patch）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="major">输出主版本。</param>
        /// <param name="minor">输出次版本。</param>
        /// <param name="patch">输出修订号。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(StringView text, UInt32& major, UInt32& minor, UInt32& patch)
        {
            UInt32 values[3] = { 0, 0, 0 };
            SizeType part = 0, start = 0;
            if (text.IsEmpty()) { return false; }
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == '.')
                {
                    if (i == start || part >= 3) { return false; }
                    UInt32 value = 0;
                    for (SizeType k = start; k < i; ++k)
                    {
                        if (text[k] < '0' || text[k] > '9') { return false; }
                        value = value * 10u + static_cast<UInt32>(text[k] - '0');
                    }
                    values[part++] = value;
                    start = i + 1;
                }
            }
            if (part != 3) { return false; }
            major = values[0]; minor = values[1]; patch = values[2];
            return true;
        }
        /// <summary>判断 version 是否满足 ^range（同主版本且不低于）。</summary>
        /// <param name="version">版本。</param>
        /// <param name="range">范围起点。</param>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] static bool MatchesCaret(StringView version, StringView range) noexcept
        {
            UInt32 vm = 0, vn = 0, vp = 0, rm = 0, rn = 0, rp = 0;
            if (!Parse(version, vm, vn, vp) || !Parse(range, rm, rn, rp)) { return false; }
            if (vm != rm) { return false; }
            return (vn > rn) || (vn == rn && vp >= rp);
        }
    };
}
#endif  // ASL_RUNTIME_VERSIONRANGE_H
