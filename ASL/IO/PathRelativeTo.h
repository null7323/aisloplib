// ASL/IO/PathRelativeTo.h
// 相对路径计算工具
#ifndef ASL_IO_PATHRELATIVETO_H
#define ASL_IO_PATHRELATIVETO_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>相对路径计算工具内核。</summary>
    class PathRelativeTo final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathRelativeTo() = delete;
        /// <summary>计算 target 相对于基础目录 base 的相对路径。</summary>
        /// <param name="base">基础目录。</param>
        /// <param name="target">目标路径。</param>
        /// <param name="output">输出相对路径（先清空）。</param>
        /// <returns>参数有效且均能分段返回 true，相同路径输出 .。</returns>
        static bool Compute(StringView base, StringView target, String& output)
        {
            output.Clear();
            output.Reserve(base.Length());
            if (base.IsEmpty() || target.IsEmpty()) { return false; }
            String bp[64], tp[64];
            SizeType nb = 0, nt = 0;
            for (SizeType i = 0; i < base.Length() && nb < 64;)
            {
                while (i < base.Length() && (base[i] == '/' || base[i] == '\\')) { ++i; }
                const SizeType start = i;
                while (i < base.Length() && base[i] != '/' && base[i] != '\\') { ++i; }
                if (i > start) { for (SizeType k = start; k < i; ++k) { bp[nb].PushBack(base[k]); } ++nb; }
            }
            for (SizeType i = 0; i < target.Length() && nt < 64;)
            {
                while (i < target.Length() && (target[i] == '/' || target[i] == '\\')) { ++i; }
                const SizeType start = i;
                while (i < target.Length() && target[i] != '/' && target[i] != '\\') { ++i; }
                if (i > start) { for (SizeType k = start; k < i; ++k) { tp[nt].PushBack(target[k]); } ++nt; }
            }
            SizeType common = 0;
            while (common < nb && common < nt && bp[common] == tp[common]) { ++common; }
            if (common == 0) { return false; }
            for (SizeType i = common; i < nb; ++i)
            {
                if (!output.IsEmpty()) { output.PushBack('/'); }
                output.PushBack('.'); output.PushBack('.');
            }
            for (SizeType i = common; i < nt; ++i)
            {
                if (!output.IsEmpty()) { output.PushBack('/'); }
                for (SizeType k = 0; k < tp[i].Length(); ++k) { output.PushBack(tp[i][k]); }
            }
            if (output.IsEmpty()) { output.PushBack('.'); }
            return true;
        }
    };
}
#endif  // ASL_IO_PATHRELATIVETO_H
