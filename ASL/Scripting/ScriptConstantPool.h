// ASL/Scripting/ScriptConstantPool.h
// 脚本常量池去重注册
#ifndef ASL_SCRIPTING_SCRIPTCONSTANTPOOL_H
#define ASL_SCRIPTING_SCRIPTCONSTANTPOOL_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Scripting
{
    /// <summary>脚本常量池去重注册工具。</summary>
    class ScriptConstantPool final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ScriptConstantPool() = delete;
        /// <summary>在以换行分隔的常量池中查找或追加字符串常量。</summary>
        /// <param name="pool">常量池文本引用，新增时追加一行。</param>
        /// <param name="value">待注册常量。</param>
        /// <param name="index">输出常量下标（从 0 开始）。</param>
        /// <returns>注册成功返回 true；常量包含换行时返回 false。</returns>
        [[nodiscard]] static bool Register(String& pool, StringView value, UInt32& index)
        {
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                if (value[i] == '\n' || value[i] == '\r') { return false; }
            }
            UInt32 current = 0;
            SizeType lineStart = 0;
            for (SizeType i = 0; !pool.IsEmpty() && i <= pool.Length(); ++i)
            {
                if (i < pool.Length() && pool[i] != '\n') { continue; }
                SizeType end = i;
                if (end > lineStart && pool[end - 1] == '\r') { --end; }
                StringView entry(pool.Data() + lineStart, end - lineStart);
                if (entry == value) { index = current; return true; }
                ++current;
                lineStart = i + 1;
            }
            if (!pool.IsEmpty() && pool[pool.Length() - 1] != '\n') { pool.PushBack('\n'); }
            for (SizeType i = 0; i < value.Length(); ++i) { pool.PushBack(value[i]); }
            index = current;
            return true;
        }
    };
}
#endif  // ASL_SCRIPTING_SCRIPTCONSTANTPOOL_H
