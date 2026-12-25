// ASL/Cryptography/JenkinsFingerprint.h
// Jenkins one-at-a-time 指纹
#ifndef ASL_CRYPTOGRAPHY_JENKINSFINGERPRINT_H
#define ASL_CRYPTOGRAPHY_JENKINSFINGERPRINT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>Jenkins one-at-a-time 指纹。</summary>
    class JenkinsFingerprint final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JenkinsFingerprint() = delete;
        /// <summary>计算文本的 Jenkins one-at-a-time 指纹。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>指纹值。</returns>
        [[nodiscard]] static UInt32 Of(StringView text) noexcept
        {
                UInt32 hash = 0u;
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    hash += static_cast<unsigned char>(text[i]); hash += hash << 10; hash ^= hash >> 6;
                }
                return hash;
        }
        /// <summary>计算字节数组的 Jenkins one-at-a-time 指纹。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>指纹值。</returns>
        [[nodiscard]] static UInt32 OfBytes(const UInt8* data, SizeType length) noexcept
        {
                if (data == nullptr) { return 0u; }
                UInt32 hash = 0u;
                for (SizeType i = 0; i < length; ++i)
                {
                    hash += static_cast<unsigned char>(data[i]); hash += hash << 10; hash ^= hash >> 6;
                }
                return hash;
        }
        /// <summary>顺序敏感地组合两个指纹。</summary>
        /// <param name="left">左侧指纹。</param>
        /// <param name="right">右侧指纹。</param>
        /// <returns>组合指纹。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 left, UInt32 right) noexcept
        {
            return left ^ (right + 0x9E3779B9u + (left << 6) + (left >> 2));
        }
        /// <summary>先比指纹再逐字节确认（避免把哈希碰撞当成相等）。</summary>
        /// <param name="left">左侧文本。</param>
        /// <param name="right">右侧文本。</param>
        /// <returns>内容相等返回 true。</returns>
        [[nodiscard]] static bool Equal(StringView left, StringView right) noexcept
        {
                if (left.Length() != right.Length()) { return false; }
                if (Of(left) != Of(right)) { return false; }
                for (SizeType i = 0; i < left.Length(); ++i) { if (left[i] != right[i]) { return false; } }
                return true;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_JENKINSFINGERPRINT_H
