// ASL/Data/OneHotEncoder.h
// 独热编码与解码
#ifndef ASL_DATA_ONEHOTENCODER_H
#define ASL_DATA_ONEHOTENCODER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>独热编码与解码工具。</summary>
    class OneHotEncoder final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OneHotEncoder() = delete;
        /// <summary>对单个标签编码为一行独热字节。</summary>
        /// <param name="label">标签值。</param>
        /// <param name="classes">类别数量。</param>
        /// <param name="output">输出缓冲区，长度至少 classes。</param>
        /// <returns>写入字节数；标签非法返回 0。</returns>
        static SizeType EncodeRow(Int32 label, SizeType classes, UInt8* output) noexcept
        {
            if (output == nullptr || label < 0 || static_cast<SizeType>(label) >= classes) { return 0; }
            for (SizeType i = 0; i < classes; ++i) { output[i] = 0; }
            output[static_cast<SizeType>(label)] = 1;
            return classes;
        }
        /// <summary>解码一行独热字节为标签。</summary>
        /// <param name="row">独热行字节。</param>
        /// <param name="classes">类别数量。</param>
        /// <param name="label">输出标签。</param>
        /// <returns>恰有一个 1 返回 true。</returns>
        [[nodiscard]] static bool DecodeRow(const UInt8* row, SizeType classes, Int32& label) noexcept
        {
            if (row == nullptr) { return false; }
            SizeType ones = 0, index = 0;
            for (SizeType i = 0; i < classes; ++i)
            {
                if (row[i] != 0)
                {
                    if (row[i] != 1) { return false; }
                    ++ones;
                    index = i;
                }
            }
            if (ones != 1) { return false; }
            label = static_cast<Int32>(index);
            return true;
        }
        /// <summary>批量编码标签数组为独热矩阵。</summary>
        /// <param name="labels">标签数组。</param>
        /// <param name="count">标签个数。</param>
        /// <param name="classes">类别数量。</param>
        /// <param name="output">输出矩阵，容量至少 count * classes。</param>
        /// <returns>输出总字节数；存在非法标签返回 0。</returns>
        static SizeType Encode(const Int32* labels, SizeType count, SizeType classes, UInt8* output) noexcept
        {
            if (output == nullptr || classes == 0 || (count > 0 && labels == nullptr)) { return 0; }
            for (SizeType r = 0; r < count; ++r)
            {
                if (EncodeRow(labels[r], classes, output + r * classes) == 0) { return 0; }
            }
            return count * classes;
        }
        /// <summary>批量解码独热矩阵为标签数组。</summary>
        /// <param name="matrix">独热矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="classes">类别数量。</param>
        /// <param name="labels">输出标签数组。</param>
        /// <returns>每行都合法返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* matrix, SizeType rows, SizeType classes,
                                           Int32* labels) noexcept
        {
            if (matrix == nullptr || labels == nullptr || classes == 0) { return false; }
            for (SizeType r = 0; r < rows; ++r)
            {
                if (!DecodeRow(matrix + r * classes, classes, labels[r])) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_DATA_ONEHOTENCODER_H
