#pragma once

// ============================================================================
//  ASL/Cryptography/Scrypt.h
//  scrypt（RFC 7914）—— 内存硬（memory-hard）口令派生函数
//
//  能力边界
//  --------------------------------------------------------------------------
//    * Scrypt::TryDerive  —— 不抛异常的入口：参数非法或内存超限返回 false；
//    * Scrypt::Derive     —— 便捷入口：返回 List<Byte>，参数非法时抛异常。
//
//  为什么是"内存硬"
//  --------------------------------------------------------------------------
//    PBKDF2 只消耗 CPU：攻击者可以用 GPU / ASIC 把每次猜测摊到成千上万个
//    并行核心上，"时间成本"几乎等于"硅片面积"。scrypt 把成本同时绑定到
//    内存带宽与随机访问：
//      * N（costN，CPU/内存成本因子）—— 顺序填充 N 个 128·r 字节的块，
//        再以数据相关的方式随机回读；N 越大，所需内存越大，GPU 的片上
//        缓存与寄存器就越装不下，必须退化成对 DRAM 的随机访问；
//      * r（blockSizeR，块大小因子）—— 每块 128·r 字节，直接放大工作集，
//        同时增加每个 BlockMix 的 Salsa20/8 调用次数；
//      * p（parallelizationP，并行化因子）—— 独立地重复 p 次 ROMix，
//        用来利用多核而不改变单块内存足迹（时间成本 ∝ p，内存 ∝ N·r）。
//    经验取值：交互式登录 N=2^14~2^15、r=8、p=1；磁盘加密 N=2^20、r=8、p=1
//    （约 1 GiB / 数秒）。N 必须是 2 的幂——Integerify 的取模被实现为
//    "与 N-1 按位与"，这条捷径只在 N 为 2 的幂时与 mod N 等价。
//
//  实现要点
//  --------------------------------------------------------------------------
//   1. 只依赖 PBKDF2-HMAC-SHA256（c=1）：复用 Pbkdf2Core<Sha256>::ComputeBlock，
//      不重复实现 PRF；第一段 PBKDF2 产生 p·128·r 字节的 B，第二段以 B 为盐
//      产生最终密钥。
//   2. BlockMix 的输出重排是"奇偶分离"（Y0,Y2,... 在前，Y1,Y3,... 在后），
//      这是 scrypt 与"salsa20 打乱"最容易写错的地方；
//   3. Integerify 取 X 最后一个 64 字节块的**前 8 字节**按小端解释；因为只用于
//      mod N（N < 2^32 在实践中），低 8 字节足够且避免拼装 128r 字节大整数；
//   4. 内存上限：V 需要 128·r·N 字节，128·r·N 与 p·128·r 都必须先做溢出检查，
//      并各自限制在 1 GiB 以内，再用 std::vector 分配并捕获 std::bad_alloc——
//      口令派生常出现在不可抛异常或不可 OOM 的边界上（服务端认证热路径）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Hash.h"
#include "Pbkdf2.h"   // Pbkdf2Core<Sha256>：本文件唯一的 PRF 来源

#include <cstring>
#include <new>
#include <vector>

namespace ASL::Cryptography
{
    // ------------------------------------------------------------------------
    //  内部实现：全部加 Scrypt 前缀，避免与 Hash.h 的 Implementation::Sha*
    //  以及 Pbkdf2.h 的 Pbkdf2Detail 中的名字冲突。
    //  这些函数不校验参数，调用方（Scrypt::TryDerive）已完成校验。
    // ------------------------------------------------------------------------
    namespace Implementation
    {
        /// <summary>V 与 B 的分配上限（1 GiB）：超过即判定为"参数过大"而不是尝试分配。</summary>
        inline constexpr UInt64 ScryptMaxMemoryBytes = 1ull << 30;

        /// <summary>Salsa20 的 32 位循环左移；bits 恒为常量 7/9/13/18，编译器会折叠。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="bits">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ScryptRotateLeft(UInt32 value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }

        /// <summary>按小端读取 32 位字（RFC 7914 的 Salsa20/8 与 Integerify 都规定小端）。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ScryptLoad32LittleEndian(const Byte* source) noexcept
        {
            return static_cast<UInt32>(source[0]) |
                   (static_cast<UInt32>(source[1]) << 8) |
                   (static_cast<UInt32>(source[2]) << 16) |
                   (static_cast<UInt32>(source[3]) << 24);
        }

        /// <summary>按小端写入 32 位字。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void ScryptStore32LittleEndian(Byte* destination, UInt32 value) noexcept
        {
            destination[0] = static_cast<Byte>(value & 0xFFu);
            destination[1] = static_cast<Byte>((value >> 8) & 0xFFu);
            destination[2] = static_cast<Byte>((value >> 16) & 0xFFu);
            destination[3] = static_cast<Byte>((value >> 24) & 0xFFu);
        }

        /// <summary>按小端读取 64 位字（Integerify 用；不依赖宿主字节序）。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 ScryptLoad64LittleEndian(const Byte* source) noexcept
        {
            return static_cast<UInt64>(ScryptLoad32LittleEndian(source)) |
                   (static_cast<UInt64>(ScryptLoad32LittleEndian(source + 4)) << 32);
        }

        /// <summary>
        /// Salsa20 核心，**8 轮**（即 4 个 double-round）：
        /// 每轮先做列变换再做行变换，最后把结果加回输入（XOR 无关，是模 2^32 加法）。
        /// 注意 scrypt 用的是 Salsa20/8 而非 Salsa20/20——轮数写错输出会完全不同。
        /// </summary>
        /// <param name="block">64 字节输入输出缓冲区，就地变换。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void ScryptSalsa208(Byte block[64]) noexcept
        {
            UInt32 x[16];
            for (int i = 0; i < 16; ++i)
            {
                x[i] = ScryptLoad32LittleEndian(block + i * 4);
            }

            UInt32 original[16];
            std::memcpy(original, x, sizeof(original));

            // 8 轮 = 4 次 (列变换 + 行变换)
            for (int round = 0; round < 4; ++round)
            {
                // 列变换：每列 4 个字组成一个 quarter-round
                x[4]  ^= ScryptRotateLeft(x[0]  + x[12], 7);
                x[8]  ^= ScryptRotateLeft(x[4]  + x[0],  9);
                x[12] ^= ScryptRotateLeft(x[8]  + x[4],  13);
                x[0]  ^= ScryptRotateLeft(x[12] + x[8],  18);

                x[9]  ^= ScryptRotateLeft(x[5]  + x[1],  7);
                x[13] ^= ScryptRotateLeft(x[9]  + x[5],  9);
                x[1]  ^= ScryptRotateLeft(x[13] + x[9],  13);
                x[5]  ^= ScryptRotateLeft(x[1]  + x[13], 18);

                x[14] ^= ScryptRotateLeft(x[10] + x[6],  7);
                x[2]  ^= ScryptRotateLeft(x[14] + x[10], 9);
                x[6]  ^= ScryptRotateLeft(x[2]  + x[14], 13);
                x[10] ^= ScryptRotateLeft(x[6]  + x[2],  18);

                x[3]  ^= ScryptRotateLeft(x[15] + x[11], 7);
                x[7]  ^= ScryptRotateLeft(x[3]  + x[15], 9);
                x[11] ^= ScryptRotateLeft(x[7]  + x[3],  13);
                x[15] ^= ScryptRotateLeft(x[11] + x[7],  18);

                // 行变换：把行当作列再转一次（对角线置换的逆）
                x[1]  ^= ScryptRotateLeft(x[0]  + x[3],  7);
                x[2]  ^= ScryptRotateLeft(x[1]  + x[0],  9);
                x[3]  ^= ScryptRotateLeft(x[2]  + x[1],  13);
                x[0]  ^= ScryptRotateLeft(x[3]  + x[2],  18);

                x[6]  ^= ScryptRotateLeft(x[5]  + x[4],  7);
                x[7]  ^= ScryptRotateLeft(x[6]  + x[5],  9);
                x[4]  ^= ScryptRotateLeft(x[7]  + x[6],  13);
                x[5]  ^= ScryptRotateLeft(x[4]  + x[7],  18);

                x[11] ^= ScryptRotateLeft(x[10] + x[9],  7);
                x[8]  ^= ScryptRotateLeft(x[11] + x[10], 9);
                x[9]  ^= ScryptRotateLeft(x[8]  + x[11], 13);
                x[10] ^= ScryptRotateLeft(x[9]  + x[8],  18);

                x[12] ^= ScryptRotateLeft(x[15] + x[14], 7);
                x[13] ^= ScryptRotateLeft(x[12] + x[15], 9);
                x[14] ^= ScryptRotateLeft(x[13] + x[12], 13);
                x[15] ^= ScryptRotateLeft(x[14] + x[13], 18);
            }

            for (int i = 0; i < 16; ++i)
            {
                ScryptStore32LittleEndian(block + i * 4, x[i] + original[i]);
            }
        }

        /// <summary>
        /// BlockMix（RFC 7914 §4）：把 2r 个 64 字节块当作 2r 个 Salsa20/8 单元。
        ///   X = B[2r-1]；for i: X = Salsa20/8(X xor B[i])，Y[i] = X；
        ///   B' = (Y0, Y2, ..., Y_{2r-2}, Y1, Y3, ..., Y_{2r-1})。
        /// 最后的"奇偶分离"是规范要求的重排（它让相邻输入块在下一轮被隔开），
        /// 漏掉它结果会在第二轮之后完全跑偏——这是实现 scrypt 最常见的错误。
        /// </summary>
        /// <param name="b">128·r 字节的输入，就地写入重排后的输出。</param>
        /// <param name="scratch">128·r 字节的临时区，存放未重排的 Y。</param>
        /// <param name="r">块大小因子，>= 1。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void ScryptBlockMix(Byte* b, Byte* scratch, UInt32 r) noexcept
        {
            const SizeType blockBytes = 64;
            const SizeType blockCount = static_cast<SizeType>(2) * r;

            Byte x[64];
            std::memcpy(x, b + (blockCount - 1) * blockBytes, blockBytes);

            for (SizeType i = 0; i < blockCount; ++i)
            {
                const Byte* source = b + i * blockBytes;
                for (SizeType k = 0; k < blockBytes; ++k)
                {
                    x[k] = static_cast<Byte>(x[k] ^ source[k]);
                }
                ScryptSalsa208(x);
                std::memcpy(scratch + i * blockBytes, x, blockBytes);
            }

            // 奇偶分离：偶数下标在前，奇数下标在后
            for (SizeType i = 0; i < static_cast<SizeType>(r); ++i)
            {
                std::memcpy(b + i * blockBytes, scratch + (2 * i) * blockBytes, blockBytes);
                std::memcpy(b + (static_cast<SizeType>(r) + i) * blockBytes,
                            scratch + (2 * i + 1) * blockBytes, blockBytes);
            }
        }

        /// <summary>
        /// Integerify（RFC 7914 §4）：把 X 的最后一个 64 字节块解释为小端整数。
        /// 由于 N 在实践中远小于 2^32，只取该块的前 8 字节即可保证 mod N 正确；
        /// 拼装整个 128·r 字节大整数既慢又无必要。
        /// </summary>
        /// <param name="x">128·r 字节的块。</param>
        /// <param name="blockBytes">128·r。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 ScryptIntegerify(const Byte* x, SizeType blockBytes) noexcept
        {
            return ScryptLoad64LittleEndian(x + blockBytes - 64);
        }

        /// <summary>
        /// ROMix（RFC 7914 §5）：
        ///   1) X = B；for i in 0..N-1：V[i] = X，X = BlockMix(X)  —— 顺序填满内存；
        ///   2) for i in 0..N-1：j = Integerify(X) mod N，X = BlockMix(X xor V[j])
        ///      —— 数据相关随机回读，这一步把成本绑到内存延迟上。
        /// 第二阶段的 j 依赖 X 的当前内容，因此无法预取、无法用缓存替代内存。
        /// </summary>
        /// <param name="b">128·r 字节的输入输出块 B_i。</param>
        /// <param name="x">128·r 字节工作区（存放 X）。</param>
        /// <param name="y">128·r 字节工作区（BlockMix 的临时 Y）。</param>
        /// <param name="v">128·r·N 字节的大缓冲区，元素长度 128·r。</param>
        /// <param name="n">costN，必须为 2 的幂且 > 1。</param>
        /// <param name="r">块大小因子，>= 1。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void ScryptRomMix(Byte* b, Byte* x, Byte* y, Byte* v,
                                 UInt64 n, UInt32 r) noexcept
        {
            const SizeType blockBytes = static_cast<SizeType>(128) * r;
            std::memcpy(x, b, blockBytes);

            for (UInt64 i = 0; i < n; ++i)
            {
                std::memcpy(v + static_cast<SizeType>(i) * blockBytes, x, blockBytes);
                ScryptBlockMix(x, y, r);
            }

            // N 为 2 的幂时，mod N 等价于与 (N-1) 按位与——省掉 64 位除法
            const UInt64 mask = n - 1;
            for (UInt64 i = 0; i < n; ++i)
            {
                const UInt64 j = ScryptIntegerify(x, blockBytes) & mask;
                const Byte* source = v + static_cast<SizeType>(j) * blockBytes;
                for (SizeType k = 0; k < blockBytes; ++k)
                {
                    x[k] = static_cast<Byte>(x[k] ^ source[k]);
                }
                ScryptBlockMix(x, y, r);
            }

            std::memcpy(b, x, blockBytes);
        }

        /// <summary>
        /// PBKDF2-HMAC-SHA256，迭代次数 c=1（scrypt 的两段派生都只用 c=1，
        /// 抗暴力破解的成本全部由 ROMix 的内存硬性提供）。
        /// 这里直接复用 Pbkdf2Core&lt;Sha256&gt;::ComputeBlock（它按 1-based 的块序号
        /// 生成 T_i = U_1，正好覆盖 c=1 的情形），而不是调用带异常校验的
        /// Derive——本函数在 noexcept 路径上，不能有抛出点。
        /// </summary>
        /// <param name="password">口令字节。</param>
        /// <param name="passwordLength">口令长度。</param>
        /// <param name="salt">盐字节。</param>
        /// <param name="saltLength">盐长度。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="outputLength">输出长度，> 0。</param>
        /// <returns>成功返回 true；块序号溢出返回 false。</returns>
        [[nodiscard]] inline bool ScryptPbkdf2Sha256(const void* password, SizeType passwordLength,
                                                     const void* salt, SizeType saltLength,
                                                     Byte* output, SizeType outputLength) noexcept
        {
            constexpr SizeType digestSize = Sha256::DigestSize;

            SizeType produced = 0;
            UInt32 blockIndex = 1;
            while (produced < outputLength)
            {
                // 块序号是 PBKDF2 的 32 位大端计数器：回绕意味着输出长度超过
                // (2^32-1)·32 字节，早已被内存上限挡住，这里只是防御性检查。
                if (blockIndex == 0)
                {
                    return false;
                }

                Byte block[digestSize];
                Pbkdf2Core<Sha256>::ComputeBlock(password, passwordLength,
                                                 salt, saltLength,
                                                 1, blockIndex, block);

                const SizeType take = (outputLength - produced < digestSize)
                                    ? (outputLength - produced) : digestSize;
                std::memcpy(output + produced, block, take);
                produced += take;
                ++blockIndex;
            }
            return true;
        }

        /// <summary>
        /// 参数校验与内存量计算（溢出安全）。
        /// 所有乘法先做除法检查再相乘，因此不会在 64 位里回绕；同时把
        /// V（128·r·N）与 B（p·128·r）限制在 1 GiB 内——超大参数应当返回 false，
        /// 而不是让进程去 try 分配 16 GiB 后被杀掉。
        /// </summary>
        /// <param name="costN">其类型与用途由方法签名决定。</param>
        /// <param name="blockSizeR">其类型与用途由方法签名决定。</param>
        /// <param name="parallelizationP">其类型与用途由方法签名决定。</param>
        /// <param name="blockBytes">输出：128·r。</param>
        /// <param name="bBytes">输出：p·128·r。</param>
        /// <param name="vBytes">输出：N·128·r。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] inline bool ScryptValidateParameters(UInt64 costN,
                                                           UInt32 blockSizeR,
                                                           UInt32 parallelizationP,
                                                           UInt64& blockBytes,
                                                           UInt64& bBytes,
                                                           UInt64& vBytes) noexcept
        {
            // RFC 7914 §5/§6：N 必须是大于 1 的 2 的幂（mod N 被实现为按位与），
            // r、p 至少为 1。
            if (costN <= 1)
            {
                return false;
            }
            if ((costN & (costN - 1)) != 0)
            {
                return false;
            }
            if (blockSizeR == 0 || parallelizationP == 0)
            {
                return false;
            }

            const UInt64 maxSize = static_cast<UInt64>(NumericLimits::MaxValue<SizeType>());

            // 128·r：r 是 32 位，结果最大 2^39，64 位里不会溢出
            blockBytes = 128ull * static_cast<UInt64>(blockSizeR);

            // p·128·r：先除后乘，避免 64 位回绕
            if (static_cast<UInt64>(parallelizationP) > maxSize / blockBytes)
            {
                return false;
            }
            bBytes = blockBytes * static_cast<UInt64>(parallelizationP);

            // N·128·r：同样先除后乘，再套 1 GiB 上限
            if (costN > maxSize / blockBytes)
            {
                return false;
            }
            vBytes = costN * blockBytes;

            if (bBytes > ScryptMaxMemoryBytes || vBytes > ScryptMaxMemoryBytes)
            {
                return false;
            }
            return true;
        }
    }  // namespace Implementation

    // ========================================================================
    //  Scrypt —— RFC 7914 密钥派生
    // ========================================================================
    /// <summary>类型 <c>Scrypt</c>：职责与用法见下列公开成员。</summary>
    class Scrypt final
    {
    public:
        /// <summary>
        /// 尝试派生密钥（RFC 7914 §5/§6）。
        ///
        /// 步骤：
        ///   1. B = PBKDF2-HMAC-SHA256(P, S, c=1, dkLen = p·128·r)；
        ///   2. 对 p 个 128·r 字节的块各做 ROMix(B_i, N)；
        ///   3. DK = PBKDF2-HMAC-SHA256(P, B, c=1, dkLen = outputLength)。
        ///
        /// 参数校验（任一不满足即返回 false，不抛异常）：
        ///   * output 非空且 outputLength >= 1；
        ///   * costN 为 2 的幂且 > 1（Integerify 的 mod N 依赖这一性质）；
        ///   * blockSizeR >= 1、parallelizationP >= 1；
        ///   * 128·r·N 与 p·128·r 均不超过 1 GiB，且乘法不回绕。
        /// </summary>
        /// <param name="password">口令字节（可为空指针，此时视为空口令）。</param>
        /// <param name="passwordLength">口令长度（字节）。</param>
        /// <param name="salt">盐字节（RFC 7914 未规定最小长度，但建议 >= 16 字节随机值）。</param>
        /// <param name="saltLength">盐长度（字节）。</param>
        /// <param name="costN">CPU/内存成本因子 N，必须是 2 的幂且 > 1。</param>
        /// <param name="blockSizeR">块大小因子 r >= 1，每块 128·r 字节。</param>
        /// <param name="parallelizationP">并行化因子 p >= 1，独立 ROMix 的重复次数。</param>
        /// <param name="output">输出缓冲区，容量至少 outputLength。</param>
        /// <param name="outputLength">期望密钥长度（字节），>= 1。</param>
        /// <returns>参数合法且分配成功返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool TryDerive(const void* password, SizeType passwordLength,
                                            const void* salt, SizeType saltLength,
                                            UInt64 costN, UInt32 blockSizeR, UInt32 parallelizationP,
                                            Byte* output, SizeType outputLength) noexcept
        {
            if (output == nullptr || outputLength == 0)
            {
                return false;
            }

            UInt64 blockBytes = 0;
            UInt64 bBytes = 0;
            UInt64 vBytes = 0;
            if (!Implementation::ScryptValidateParameters(costN, blockSizeR, parallelizationP,
                                                          blockBytes, bBytes, vBytes))
            {
                return false;
            }

            // 口令派生常位于服务端认证热路径：这里的"内存不足"是可预期的失败，
            // 用 false 表达，而不是让 std::bad_alloc 逃出去变成 500。
            std::vector<Byte> bBuffer;
            std::vector<Byte> vBuffer;
            std::vector<Byte> workBuffer;
            try
            {
                bBuffer.resize(static_cast<SizeType>(bBytes));
                vBuffer.resize(static_cast<SizeType>(vBytes));
                workBuffer.resize(static_cast<SizeType>(2) * static_cast<SizeType>(blockBytes));
            }
            catch (const std::bad_alloc&)
            {
                return false;
            }

            Byte* const b = bBuffer.data();
            Byte* const v = vBuffer.data();
            Byte* const x = workBuffer.data();
            Byte* const y = x + static_cast<SizeType>(blockBytes);

            if (!Implementation::ScryptPbkdf2Sha256(password, passwordLength,
                                                    salt, saltLength,
                                                    b, static_cast<SizeType>(bBytes)))
            {
                return false;
            }

            // p 个独立块：共享同一份 V（内存足迹 ∝ N·r，与 p 无关）
            for (UInt32 i = 0; i < parallelizationP; ++i)
            {
                Byte* chunk = b + static_cast<SizeType>(i) * static_cast<SizeType>(blockBytes);
                Implementation::ScryptRomMix(chunk, x, y, v, costN, blockSizeR);
            }

            // 第二段 PBKDF2 以整个 B 为盐，从而把 p 个块的结果混合进同一密钥
            return Implementation::ScryptPbkdf2Sha256(password, passwordLength,
                                                      b, static_cast<SizeType>(bBytes),
                                                      output, outputLength);
        }

        /// <summary>
        /// 便捷入口：参数非法时抛异常（ArgumentOutOfRangeException），
        /// 内存不足时抛 OutOfMemoryException。需要"不抛异常"语义请用 TryDerive。
        /// </summary>
        /// <param name="password">口令字节。</param>
        /// <param name="passwordLength">口令长度（字节）。</param>
        /// <param name="salt">盐字节。</param>
        /// <param name="saltLength">盐长度（字节）。</param>
        /// <param name="costN">CPU/内存成本因子 N。</param>
        /// <param name="blockSizeR">块大小因子 r。</param>
        /// <param name="parallelizationP">并行化因子 p。</param>
        /// <param name="outputLength">期望密钥长度（字节）。</param>
        /// <returns>长度为 outputLength 的密钥字节。</returns>
        [[nodiscard]] static Collections::List<Byte> Derive(const void* password, SizeType passwordLength,
                                                            const void* salt, SizeType saltLength,
                                                            UInt64 costN, UInt32 blockSizeR,
                                                            UInt32 parallelizationP,
                                                            SizeType outputLength)
        {
            if (outputLength == 0)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("Scrypt: outputLength must be positive."));
            }

            UInt64 blockBytes = 0;
            UInt64 bBytes = 0;
            UInt64 vBytes = 0;
            if (!Implementation::ScryptValidateParameters(costN, blockSizeR, parallelizationP,
                                                          blockBytes, bBytes, vBytes))
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("Scrypt: costN must be a power of two greater than 1, "
                                 "r and p must be positive, and 128*r*N must not exceed 1 GiB."));
            }

            Collections::List<Byte> result(outputLength);
            if (!TryDerive(password, passwordLength, salt, saltLength,
                           costN, blockSizeR, parallelizationP,
                           result.Data(), outputLength))
            {
                // 走到这里说明参数已通过校验，只可能是底层分配失败
                ASL_THROW(Runtime::OutOfMemoryException,
                          String("Scrypt: failed to allocate the ROMix working memory."));
            }
            return result;
        }
    };
}  // namespace ASL::Cryptography
