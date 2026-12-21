// ASL/Data/DatasetSplit.h
// 确定性顺序切分训练/测试下标
#ifndef ASL_DATA_DATASETSPLIT_H
#define ASL_DATA_DATASETSPLIT_H
#include "../Core/Types.h"
namespace ASL::Data
{
    /// <summary>数据集顺序切分工具。</summary>
    class DatasetSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DatasetSplit() = delete;
        /// <summary>把 0..count-1 切分为前 trainCount 个训练下标与其余测试下标。</summary>
        /// <param name="count">总样本数。</param>
        /// <param name="trainCount">训练样本数。</param>
        /// <param name="trainOutput">训练下标输出。</param>
        /// <param name="testOutput">测试下标输出。</param>
        /// <param name="trainOutCount">输出训练数量。</param>
        /// <param name="testOutCount">输出测试数量。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool Split(SizeType count, SizeType trainCount,
                                        SizeType* trainOutput, SizeType* testOutput,
                                        SizeType& trainOutCount, SizeType& testOutCount) noexcept
        {
            trainOutCount = 0;
            testOutCount = 0;
            if (trainCount > count) { return false; }
            const SizeType testCount = count - trainCount;
            if ((trainCount != 0 && trainOutput == nullptr) ||
                (testCount != 0 && testOutput == nullptr))
            {
                return false;
            }
            for (SizeType i = 0; i < trainCount; ++i) { trainOutput[i] = i; }
            for (SizeType i = 0; i < testCount; ++i) { testOutput[i] = trainCount + i; }
            trainOutCount = trainCount;
            testOutCount = testCount;
            return true;
        }
    };
}
#endif  // ASL_DATA_DATASETSPLIT_H
