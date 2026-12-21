// ASL/Runtime/VersionCompareLite.h
// 点分版本号比较
#ifndef ASL_RUNTIME_VERSIONCOMPARELITE_H
#define ASL_RUNTIME_VERSIONCOMPARELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>点分版本号比较工具。</summary>
    class VersionCompareLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VersionCompareLite() = delete;
        /// <summary>比较两个点分十进制版本串，缺失段按 0 处理。</summary>
        /// <param name="a">版本串 a。</param>
        /// <param name="b">版本串 b。</param>
        /// <returns>a 小于 b 返回 -1，相等返回 0，大于返回 1。</returns>
        [[nodiscard]] static int Compare(StringView a, StringView b)
        {
            SizeType ia = 0, ib = 0;
            while (ia < a.Length() || ib < b.Length())
            {
                UInt64 va = 0, vb = 0;
                while (ia < a.Length() && a[ia] != '.')
                {
                    if (a[ia] >= '0' && a[ia] <= '9') { va = va * 10 + static_cast<UInt64>(a[ia] - '0'); }
                    ++ia;
                }
                while (ib < b.Length() && b[ib] != '.')
                {
                    if (b[ib] >= '0' && b[ib] <= '9') { vb = vb * 10 + static_cast<UInt64>(b[ib] - '0'); }
                    ++ib;
                }
                if (va != vb) { return va < vb ? -1 : 1; }
                if (ia < a.Length() && a[ia] == '.') { ++ia; }
                if (ib < b.Length() && b[ib] == '.') { ++ib; }
            }
            return 0;
        }
    };
}
#endif  // ASL_RUNTIME_VERSIONCOMPARELITE_H
