#pragma once

// ============================================================================
//  ASL/Cryptography/HmacDrbg.h
//  HMAC_DRBG —— NIST SP 800-90A Rev.1 §10.1.2 确定性随机比特生成器
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  给定不可预测的种子，HMAC_DRBG 可把有限熵扩展为任意长度、可重现的伪随机字节流。
//  熵、nonce、个人化串与后续附加输入都会被吸收进内部状态，因此既适合密钥/IV 派生，
//  也适合需要逐字节复现的协议实现与测试向量核对。
//
//  算法依据（NIST SP 800-90A Rev.1）
//  --------------------------------------------------------------------------
//    * §10.1.2.2 Update       —— 状态转移：K = HMAC(K, V||0x00||data)，V = HMAC(K,V)，
//                                若 data 非空再走 0x01 一轮
//    * §10.1.2.3 Instantiate  —— K = 0x00..00，V = 0x01..01，Update(entropy||nonce||perso)
//    * §10.1.2.4 Reseed       —— Update(entropy||addin)，counter 归 1
//    * §10.1.2.5 Generate     —— 逐块 V = HMAC(K,V) 输出，末尾再 Update(addin)，counter++
//  reseed_interval 取规范规定的 2^48；超过后必须先 Reseed。
//
//  实现说明
//  --------------------------------------------------------------------------
//  所有 HMAC 均复用 Hash.h 的 Hmac<Hasher>::Compute，不引入第二套哈希实现；
//  状态用 List<Byte> 承载，以便同一模板适配 SHA-256(32 字节) / SHA-512(64 字节)。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Hash.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>
    /// HMAC_DRBG（NIST SP 800-90A Rev.1 §10.1.2）；Hasher 为 Hash.h 中的流式哈希类，缺省 Sha256。
    /// </summary>
    /// <remarks>
    /// 内部状态为 Key、V（均为 outlen = Hasher::DigestSize 字节）与 reseedCounter。
    /// 之所以用定长 List 承载 Key/V 而非裸数组，是为了让同一模板适配不同摘要长度
    /// （SHA-256 为 32 字节、SHA-512 为 64 字节），避免条件编译与缓冲区长度硬编码。
    /// </remarks>
    template <typename Hasher = Sha256>
    class HmacDrbg final
    {
    public:
        /// <summary>单次 Generate 允许请求的最大字节数（64 KiB）。</summary>
        /// <remarks>
        /// SP 800-90A 本身没有规定请求长度上限；此处设 64 KiB 是为了避免调用方一次索取
        /// 过大字节流而长时间占用 CPU，并在入口处即拒绝，而不是生成到一半才失败。
        /// </remarks>
        static constexpr SizeType MaxBytesPerRequest = 1 << 16;

    private:
        /// <summary>outlen：一次 HMAC 输出的字节数，规范中记为 outlen。</summary>
        static constexpr SizeType OutLen = Hasher::DigestSize;

        /// <summary>reseed_interval：SP 800-90A §10.1.2 规定为 2^48。</summary>
        static constexpr UInt64 MaxReseedCounter = UInt64{1} << 48;

        /// <summary>状态变量 V（Generate 时逐块 HMAC 的值）。</summary>
        Collections::List<Byte> V;

        /// <summary>状态变量 Key（HMAC 密钥）。</summary>
        Collections::List<Byte> Key;

        /// <summary>重播种计数器；Instantiate/Reseed 置 1，每次成功 Generate 加一。</summary>
        UInt64 reseedCounter = 0;

        /// <summary>是否已完成 Instantiate；未实例化时 Generate/Reseed 必须拒绝。</summary>
        bool instantiated = false;

        /// <summary>
        /// 把至多三段字节按顺序拼成连续缓冲，供 HMAC 一次性消费。
        /// </summary>
        /// <param name="first">第一段（熵输入）。</param>
        /// <param name="firstLen">第一段字节数。</param>
        /// <param name="second">第二段（nonce 或附加输入，可为空）。</param>
        /// <param name="secondLen">第二段字节数。</param>
        /// <param name="third">第三段（个人化串，可为空）。</param>
        /// <param name="thirdLen">第三段字节数。</param>
        /// <returns>三段顺序拼接后的字节序列。</returns>
        /// <remarks>
        /// 对应 §10.1.2.3 的 seed_material = entropy || nonce || personalization_string
        /// 与 §10.1.2.4 的 seed_material = entropy_input || additional_input。
        /// 空段用空指针或零长度表示，跳过即可，不影响拼接顺序。
        /// </remarks>
        [[nodiscard]] static Collections::List<Byte> Concat(
            const void* first, SizeType firstLen,
            const void* second, SizeType secondLen,
            const void* third, SizeType thirdLen)
        {
            Collections::List<Byte> result;
            result.Resize(firstLen + secondLen + thirdLen);
            Byte* destination = result.Data();
            SizeType offset = 0;
            if (first != nullptr && firstLen != 0)
            {
                std::memcpy(destination + offset, first, firstLen);
                offset += firstLen;
            }
            if (second != nullptr && secondLen != 0)
            {
                std::memcpy(destination + offset, second, secondLen);
                offset += secondLen;
            }
            if (third != nullptr && thirdLen != 0)
            {
                std::memcpy(destination + offset, third, thirdLen);
            }
            return result;
        }

        /// <summary>
        /// 计算 HMAC(Key, V || separator || data)，供 Update 的第 1、4 步复用。
        /// </summary>
        /// <param name="separator">分隔字节：第 1 步为 0x00，第 4 步为 0x01。</param>
        /// <param name="data">附加数据（可为空）。</param>
        /// <param name="dataLen">附加数据字节数。</param>
        /// <returns>长度为 outlen 的 HMAC 值。</returns>
        /// <remarks>
        /// 规范用不同的 0x00/0x01 前缀区分两轮，避免不同长度的提供数据在状态中相互碰撞
        /// （长度扩展式歧义）。这里读取调用时刻的 Key/V，因此调用顺序必须与 §10.1.2.2 一致。
        /// </remarks>
        [[nodiscard]] Collections::List<Byte> HmacWithSeparator(
            Byte separator, const void* data, SizeType dataLen) const
        {
            Collections::List<Byte> input;
            input.Resize(OutLen + 1 + dataLen);
            Byte* destination = input.Data();
            std::memcpy(destination, V.Data(), OutLen);
            destination[OutLen] = separator;
            if (data != nullptr && dataLen != 0)
            {
                std::memcpy(destination + OutLen + 1, data, dataLen);
            }
            return Hmac<Hasher>::Compute(Key.Data(), Key.Count(),
                                         destination, input.Count());
        }

        /// <summary>
        /// 执行 SP 800-90A §10.1.2.2 的 Update，把 providedData 吸收进 Key 与 V。
        /// </summary>
        /// <param name="providedData">待吸收的数据（seed_material 或附加输入）。</param>
        /// <param name="providedDataLen">字节数；0 或空指针表示空串。</param>
        /// <returns>无返回值；直接更新成员状态 Key 与 V。</returns>
        /// <remarks>
        /// 空串时按规范第 3 步提前返回，只做一轮 K/V 刷新；非空时追加 0x01 一轮。
        /// 第 2、5 步必须使用刚更新的 K，故不能在计算 V 之前缓存旧的 Key。
        /// </remarks>
        void Update(const void* providedData, SizeType providedDataLen)
        {
            // 1. K = HMAC(K, V || 0x00 || providedData)
            Key = HmacWithSeparator(0x00, providedData, providedDataLen);
            // 2. V = HMAC(K, V) —— 用第 1 步得到的新 K
            V = Hmac<Hasher>::Compute(Key.Data(), Key.Count(), V.Data(), V.Count());

            // 3. provided_data 为空则提前返回
            if (providedData == nullptr || providedDataLen == 0)
            {
                return;
            }

            // 4. K = HMAC(K, V || 0x01 || providedData)
            Key = HmacWithSeparator(0x01, providedData, providedDataLen);
            // 5. V = HMAC(K, V) —— 用第 4 步得到的新 K
            V = Hmac<Hasher>::Compute(Key.Data(), Key.Count(), V.Data(), V.Count());
        }

    public:
        /// <summary>
        /// 构造一个未实例化的生成器；必须先调用 Instantiate 才能 Generate/Reseed。
        /// </summary>
        /// <remarks>
        /// 采用默认构造，List 成员为空、计数为 0，不分配堆内存；真正的状态在
        /// Instantiate 中按规范一次性建立，从而避免“半初始化”状态被误用。
        /// </remarks>
        HmacDrbg() = default;

        /// <summary>
        /// 按 §10.1.2.3 实例化：Key = 0x00..00、V = 0x01..01，再 Update(entropy||nonce||personalization)。
        /// </summary>
        /// <param name="entropy">熵输入，必须非空；应提供足够的安全强度。</param>
        /// <param name="entropyLen">熵输入字节数。</param>
        /// <param name="nonce">nonce（可为空）。</param>
        /// <param name="nonceLen">nonce 字节数。</param>
        /// <param name="personalization">个人化串（可为空），用于区分不同应用场景。</param>
        /// <param name="personalizationLen">个人化串字节数。</param>
        /// <returns>成功返回 true；entropy 为空时返回 false 且不改变状态。</returns>
        /// <remarks>
        /// 拒绝空熵是必要的：没有熵输入时状态仅由公开常量 0x00/0x01 决定，输出可预测。
        /// 成功后 reseedCounter 置 1，符合规范对首次 Generate 的计数起点要求。
        /// </remarks>
        bool Instantiate(const void* entropy, SizeType entropyLen,
                         const void* nonce = nullptr, SizeType nonceLen = 0,
                         const void* personalization = nullptr, SizeType personalizationLen = 0)
        {
            if (entropy == nullptr || entropyLen == 0)
            {
                return false;
            }

            // §10.1.2.3 步骤 2、3：按 outlen 设定 Key/V 的初值。
            V.Resize(OutLen);
            Key.Resize(OutLen);
            std::memset(V.Data(), 0x01, OutLen);
            std::memset(Key.Data(), 0x00, OutLen);

            // §10.1.2.3 步骤 1、4：seed_material = entropy || nonce || personalization
            const Collections::List<Byte> seedMaterial =
                Concat(entropy, entropyLen, nonce, nonceLen, personalization, personalizationLen);
            Update(seedMaterial.Data(), seedMaterial.Count());

            // §10.1.2.3 步骤 5
            reseedCounter = 1;
            instantiated = true;
            return true;
        }

        /// <summary>
        /// 按 §10.1.2.4 用新的 entropy || addin 重播种，恢复生成能力。
        /// </summary>
        /// <param name="entropy">新的熵输入，必须非空。</param>
        /// <param name="entropyLen">新的熵输入字节数。</param>
        /// <param name="addin">附加输入（可为空）。</param>
        /// <param name="addinLen">附加输入字节数。</param>
        /// <returns>成功返回 true；未实例化或 entropy 为空时返回 false 且不改变状态。</returns>
        /// <remarks>
        /// 重播种同样要求新鲜熵，否则只是用可预测数据搅动状态，无法恢复安全性。
        /// 成功后 reseedCounter 归 1，等价于一次全新的 Instantiate 的计数起点。
        /// </remarks>
        bool Reseed(const void* entropy, SizeType entropyLen,
                    const void* addin = nullptr, SizeType addinLen = 0)
        {
            if (!instantiated || entropy == nullptr || entropyLen == 0)
            {
                return false;
            }

            const Collections::List<Byte> seedMaterial =
                Concat(entropy, entropyLen, addin, addinLen, nullptr, 0);
            Update(seedMaterial.Data(), seedMaterial.Count());
            reseedCounter = 1;
            return true;
        }

        /// <summary>
        /// 按 §10.1.2.5 生成 outputLen 字节伪随机输出。
        /// </summary>
        /// <param name="output">输出缓冲，至少 outputLen 字节。</param>
        /// <param name="outputLen">请求字节数，须不超过 MaxBytesPerRequest。</param>
        /// <param name="addin">附加输入（可为空）。</param>
        /// <param name="addinLen">附加输入字节数。</param>
        /// <returns>成功返回 true；未实例化、计数器超过 2^48、请求超长或缓冲为空时返回 false。</returns>
        /// <remarks>
        /// 生成前后各调用一次 Update(addin)：前者让附加输入影响本次输出，后者是规范要求的
        /// 状态后处理，使同一附加输入不会在连续请求间以完全相同的方式重复注入。
        /// 所有拒绝分支都放在写 output 之前，保证失败时输出缓冲不被部分覆盖。
        /// V 超过请求长度的部分按规范截断（左取 outputLen 字节）。
        /// </remarks>
        bool Generate(Byte* output, SizeType outputLen,
                      const void* addin = nullptr, SizeType addinLen = 0)
        {
            if (!instantiated || reseedCounter > MaxReseedCounter ||
                outputLen > MaxBytesPerRequest || (output == nullptr && outputLen != 0))
            {
                return false;
            }

            // §10.1.2.5 步骤 2：先吸收附加输入。
            if (addin != nullptr && addinLen != 0)
            {
                Update(addin, addinLen);
            }

            // §10.1.2.5 步骤 4：逐块生成，最后一块按剩余长度截断。
            SizeType produced = 0;
            while (produced < outputLen)
            {
                V = Hmac<Hasher>::Compute(Key.Data(), Key.Count(), V.Data(), V.Count());
                const SizeType remaining = outputLen - produced;
                const SizeType take = (remaining < OutLen) ? remaining : OutLen;
                std::memcpy(output + produced, V.Data(), take);
                produced += take;
            }

            // §10.1.2.5 步骤 6、7：后处理并推进计数器。
            Update(addin, addinLen);
            ++reseedCounter;
            return true;
        }
    };
}  // namespace ASL::Cryptography
