// ASL/Scripting/StackFrameLite.h
// 脚本调用栈帧轻量工具
#ifndef ASL_SCRIPTING_STACKFRAMELITE_H
#define ASL_SCRIPTING_STACKFRAMELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>脚本调用栈帧轻量工具内核。</summary>
    class StackFrameLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StackFrameLite() = delete;
        /// <summary>压入调用帧名称。</summary>
        /// <param name="frames">栈帧数组。</param>
        /// <param name="depth">当前深度。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="name">帧名称。</param>
        /// <returns>未溢出返回 true。</returns>
        static bool Push(StringView* frames, SizeType& depth, SizeType capacity, StringView name)
        {
            if (depth >= capacity) { return false; }
            frames[depth++] = name;
            return true;
        }
        /// <summary>弹出栈顶帧。</summary>
        /// <param name="frames">栈帧数组。</param>
        /// <param name="depth">当前深度。</param>
        /// <param name="name">输出帧名。</param>
        /// <returns>栈非空返回 true。</returns>
        static bool Pop(StringView* frames, SizeType& depth, StringView& name)
        {
            if (depth == 0) { return false; }
            name = frames[--depth];
            return true;
        }
        /// <summary>从栈顶向下查找同名帧的深度偏移。</summary>
        /// <param name="frames">栈帧数组。</param>
        /// <param name="depth">当前深度。</param>
        /// <param name="name">目标名称。</param>
        /// <returns>距栈顶的帧数，未找到返回 depth。</returns>
        [[nodiscard]] static SizeType FindDepth(const StringView* frames, SizeType depth, StringView name) noexcept
        {
            for (SizeType i = depth; i > 0; --i)
            {
                if (frames[i - 1] == name) { return depth - (i - 1); }
            }
            return depth;
        }
    };
}
#endif  // ASL_SCRIPTING_STACKFRAMELITE_H
