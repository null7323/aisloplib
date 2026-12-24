// ASL/Formats/SemverBump.h
// SemVer 版本号递增
#ifndef ASL_FORMATS_SEMVERBUMP_H
#define ASL_FORMATS_SEMVERBUMP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SemVer 版本号递增工具。</summary>
    class SemverBump final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SemverBump() = delete;
        /// <summary>递增三段式语义化版本号的指定段并清零低位段。</summary>
        /// <param name="version">输入版本，形如 major.minor.patch。</param>
        /// <param name="component">0 主版本、1 次版本、2 修订号。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>格式合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool Bump(StringView version, UInt32 component, String& output)
        {
            output.Clear();
            output.Reserve(version.Length());
            if (component > 2) { return false; }
            UInt32 parts[3] = {0, 0, 0};
            SizeType index = 0;
            for (UInt32 part = 0; part < 3; ++part)
            {
                if (index >= version.Length() ||
                    version[index] < '0' || version[index] > '9') { return false; }
                UInt64 value = 0;
                while (index < version.Length() &&
                       version[index] >= '0' && version[index] <= '9')
                {
                    value = value * 10 + static_cast<UInt64>(version[index] - '0');
                    if (value > 0xFFFFFFFFull) { return false; }
                    ++index;
                }
                parts[part] = static_cast<UInt32>(value);
                if (part < 2)
                {
                    if (index >= version.Length() || version[index] != '.') { return false; }
                    ++index;
                }
            }
            if (index != version.Length()) { return false; }
            if (parts[component] == 0xFFFFFFFFu) { return false; }
            ++parts[component];
            for (UInt32 part = component + 1; part < 3; ++part) { parts[part] = 0; }
            for (UInt32 part = 0; part < 3; ++part)
            {
                if (part > 0) { output.PushBack('.'); }
                AppendUInt(parts[part], output);
            }
            return true;
        }
    private:
        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="value">待输出数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUInt(UInt32 value, String& output)
        {
            char digits[16] = {};
            SizeType length = 0;
            do
            {
                digits[length++] = static_cast<char>('0' + (value % 10u));
                value /= 10u;
            } while (value > 0);
            while (length > 0) { output.PushBack(digits[--length]); }
        }
    };
}
#endif  // ASL_FORMATS_SEMVERBUMP_H
