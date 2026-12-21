// ASL/Cryptography/JenkinsOneAtATime.h
// Jenkins one-at-a-time 32 位哈希（可增量更新后终结）
#ifndef ASL_CRYPTOGRAPHY_JENKINSONEATATIME_H
#define ASL_CRYPTOGRAPHY_JENKINSONEATATIME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>Jenkins one-at-a-time 哈希工具。</summary>
    class JenkinsOneAtATime final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JenkinsOneAtATime() = delete;
        /// <summary>逐字节更新哈希状态。</summary>
        /// <param name="hash">当前状态。</param>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的状态。</returns>
        [[nodiscard]] static UInt32 Update(UInt32 hash, const void* data, SizeType length) noexcept
        {
            const UInt8* bytes = static_cast<const UInt8*>(data);
            if (bytes == nullptr) { return hash; }
            for (SizeType i = 0; i < length; ++i)
            {
                hash += bytes[i];
                hash += hash << 10;
                hash ^= hash >> 6;
            }
            return hash;
        }
        /// <summary>终结哈希（雪崩混合）。</summary>
        /// <param name="hash">更新后的状态。</param>
        /// <returns>最终哈希值。</returns>
        [[nodiscard]] static UInt32 Finalize(UInt32 hash) noexcept
        {
            hash += hash << 3;
            hash ^= hash >> 11;
            hash += hash << 15;
            return hash;
        }
        /// <summary>计算字节序列哈希。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>哈希值；空输入为 0。</returns>
        [[nodiscard]] static UInt32 Hash(const void* data, SizeType length) noexcept
        {
            return Finalize(Update(0, data, length));
        }
        /// <summary>计算字符串哈希。</summary>
        /// <param name="text">文本。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt32 HashString(StringView text) noexcept
        {
            return Hash(text.Data(), text.Length());
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_JENKINSONEATATIME_H
