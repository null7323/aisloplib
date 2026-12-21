// ASL/Collections/IntValueIndex.h
// 小规模整数键到整数值的线性索引（保持插入顺序）
#ifndef ASL_COLLECTIONS_INTVALUEINDEX_H
#define ASL_COLLECTIONS_INTVALUEINDEX_H
#include "../Core/Types.h"
#include "List.h"
namespace ASL::Collections
{
    /// <summary>小型整数键值索引。</summary>
    class IntValueIndex final
    {
    public:
        /// <summary>设置键值（存在则覆盖）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新建返回 true，覆盖返回 false。</returns>
        [[nodiscard]] bool Set(Int32 key, Int32 value)
        {
            const SizeType pos = Find(key);
            if (pos != InvalidIndex) { values_[pos] = value; return false; }
            keys_.PushBack(key);
            values_.PushBack(value);
            return true;
        }
        /// <summary>按键查询值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Get(Int32 key, Int32& value) const noexcept
        {
            const SizeType pos = Find(key);
            if (pos == InvalidIndex) { return false; }
            value = values_[pos];
            return true;
        }
        /// <summary>按键删除。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在并删除返回 true。</returns>
        [[nodiscard]] bool Remove(Int32 key)
        {
            const SizeType pos = Find(key);
            if (pos == InvalidIndex) { return false; }
            keys_.RemoveAt(pos);
            values_.RemoveAt(pos);
            return true;
        }
        /// <summary>键值对数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return keys_.Count(); }
        /// <summary>清空索引。</summary>
        void Clear() noexcept { keys_.Clear(); values_.Clear(); }
    private:
        /// <summary>线性查找键下标。</summary>
        /// <param name="key">键。</param>
        /// <returns>下标或 InvalidIndex。</returns>
        [[nodiscard]] SizeType Find(Int32 key) const noexcept
        {
            for (SizeType i = 0; i < keys_.Count(); ++i)
            {
                if (keys_[i] == key) { return i; }
            }
            return InvalidIndex;
        }
        List<Int32> keys_;
        List<Int32> values_;
    };
}
#endif  // ASL_COLLECTIONS_INTVALUEINDEX_H
