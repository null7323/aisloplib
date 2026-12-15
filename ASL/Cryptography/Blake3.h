#pragma once

// ============================================================================
//  ASL/Cryptography/Blake3.h
//  BLAKE3（官方规范 / oconnor663 blake3 参考 C 实现的同构移植）
//
//    * Blake3    —— 流式（Reset → Update → Final）+ 一次性 Compute
//    * 三种模式  —— Hash（默认）/ KeyedHash（32 字节密钥）/ DeriveKey(context)
//    * XOF       —— Final 输出任意长度（默认 32 字节），ROOT 压缩按输出块
//                   计数器持续生成
//
//  结构：chunk = 1024 字节 = 16 × 64 字节块；chunk 封口产出 CV（ChunkEnd），
//  完整子树按"栈深度 = popcnt(总 chunk 数)"合并（PARENT）；Final 时
//  当前 chunk 的 CV 与栈自底向上合并出根，再以 ROOT 生成 XOF。
//  测试锚点：官方 test_vectors（空输入 BLAKE3-256 与 64 字节 XOF）、
//            增量/一次性一致性、三模式互异、跨 chunk 边界一致性。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Cryptography
{
    /// <summary>BLAKE3（三种模式 + 可扩展输出）。</summary>
    class Blake3
    {
    public:
        /// <summary>压缩函数块长度（字节）。</summary>
        static constexpr SizeType BlockSize = 64;
        /// <summary>chunk 长度（字节）。</summary>
        static constexpr SizeType ChunkSize = 1024;
        /// <summary>默认摘要字节数。</summary>
        static constexpr SizeType DigestSize = 32;

    private:
        // ---- 标志位 -----------------------------------------------------------
        /// <summary>chunk 首块。</summary>
        static constexpr UInt32 ChunkStartFlag = 1u;
        /// <summary>chunk 末块。</summary>
        static constexpr UInt32 ChunkEndFlag = 2u;
        /// <summary>父节点。</summary>
        static constexpr UInt32 ParentFlag = 4u;
        /// <summary>根节点（XOF 使能）。</summary>
        static constexpr UInt32 RootFlag = 8u;
        /// <summary>KeyedHash 模式。</summary>
        static constexpr UInt32 KeyedHashFlag = 16u;
        /// <summary>DeriveKey 上下文块。</summary>
        static constexpr UInt32 DeriveKeyContextFlag = 32u;
        /// <summary>DeriveKey 材料块。</summary>
        static constexpr UInt32 DeriveKeyMaterialFlag = 64u;

        /// <summary>压缩函数初始向量（与 SHA-256 IV 相同）。</summary>
        /// <returns>8 字 IV。</returns>
        [[nodiscard]] static const UInt32* InitialVector() noexcept
        {
            static const UInt32 iv[8] = {
                0x6A09E667u, 0xBB67AE85u, 0x3C6EF372u, 0xA54FF53Au,
                0x510E527Fu, 0x9B05688Cu, 0x1F83D9ABu, 0x5BE0CD19u
            };
            return iv;
        }

        /// <summary>循环右移。</summary>
        /// <param name="value">值。</param>
        /// <param name="bits">位数。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static UInt32 RotateRight(UInt32 value, int bits) noexcept
        {
            return (value >> bits) | (value << (32 - bits));
        }

        /// <summary>g 混合函数。</summary>
        /// <param name="state">16 字状态。</param>
        /// <param name="a">下标。</param>
        /// <param name="b">下标。</param>
        /// <param name="c">下标。</param>
        /// <param name="d">下标。</param>
        /// <param name="x">消息字。</param>
        /// <param name="y">消息字。</param>
        static void G(UInt32* state, int a, int b, int c, int d, UInt32 x, UInt32 y) noexcept
        {
            state[a] = state[a] + state[b] + x;
            state[d] = RotateRight(state[d] ^ state[a], 16);
            state[c] = state[c] + state[d];
            state[b] = RotateRight(state[b] ^ state[c], 12);
            state[a] = state[a] + state[b] + y;
            state[d] = RotateRight(state[d] ^ state[a], 8);
            state[c] = state[c] + state[d];
            state[b] = RotateRight(state[b] ^ state[c], 7);
        }

        /// <summary>7 轮消息排布表（已按 MSG_PERMUTATION 逐轮预展开）。</summary>
        /// <returns>排布表首址。</returns>
        [[nodiscard]] static const UInt8* MessageSchedule() noexcept
        {
            static const UInt8 schedule[7][16] = {
                { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 },
                { 2, 6, 3, 10, 7, 0, 4, 13, 1, 11, 12, 5, 9, 14, 15, 8 },
                { 3, 4, 10, 12, 13, 2, 7, 14, 6, 5, 9, 0, 11, 15, 8, 1 },
                { 10, 7, 12, 9, 14, 3, 13, 15, 4, 0, 11, 2, 5, 8, 1, 6 },
                { 12, 13, 9, 11, 15, 10, 14, 8, 7, 2, 5, 3, 0, 1, 6, 4 },
                { 9, 14, 11, 5, 8, 12, 15, 1, 13, 3, 0, 10, 2, 6, 4, 7 },
                { 11, 15, 5, 0, 1, 9, 8, 6, 14, 10, 2, 12, 3, 4, 7, 13 }
            };
            return &schedule[0][0];
        }

        /// <summary>压缩函数。</summary>
        /// <param name="chainingValue">8 字链值。</param>
        /// <param name="block">64 字节块。</param>
        /// <param name="counter">块 / chunk 计数器。</param>
        /// <param name="blockLength">块有效长度（≤64）。</param>
        /// <param name="flags">标志组合。</param>
        /// <param name="chainingOut">输出新 CV（8 字，可空）。</param>
        /// <param name="outputWords">输出 16 字（可空）。</param>
        static void Compress(const UInt32 chainingValue[8], const Byte block[64], UInt64 counter,
                             SizeType blockLength, UInt32 flags,
                             UInt32* chainingOut, UInt32* outputWords) noexcept
        {
            const UInt32* iv = InitialVector();
            UInt32 state[16];
            for (int i = 0; i < 8; ++i)
            {
                state[i] = chainingValue[i];
                state[8 + i] = iv[i];
            }
            state[12] = static_cast<UInt32>(counter & 0xFFFFFFFFull);
            state[13] = static_cast<UInt32>((counter >> 32) & 0xFFFFFFFFull);
            state[14] = static_cast<UInt32>(blockLength);
            state[15] = flags;

            UInt32 message[16];
            for (int i = 0; i < 16; ++i)
            {
                const SizeType offset = static_cast<SizeType>(i) * 4;
                message[i] = static_cast<UInt32>(block[offset]) |
                             (static_cast<UInt32>(block[offset + 1]) << 8) |
                             (static_cast<UInt32>(block[offset + 2]) << 16) |
                             (static_cast<UInt32>(block[offset + 3]) << 24);
            }

            const UInt8* schedule = MessageSchedule();
            for (int round = 0; round < 7; ++round)
            {
                const UInt8* row = schedule + round * 16;
                G(state, 0, 4, 8, 12, message[row[0]], message[row[1]]);
                G(state, 1, 5, 9, 13, message[row[2]], message[row[3]]);
                G(state, 2, 6, 10, 14, message[row[4]], message[row[5]]);
                G(state, 3, 7, 11, 15, message[row[6]], message[row[7]]);
                G(state, 0, 5, 10, 15, message[row[8]], message[row[9]]);
                G(state, 1, 6, 11, 12, message[row[10]], message[row[11]]);
                G(state, 2, 7, 8, 13, message[row[12]], message[row[13]]);
                G(state, 3, 4, 9, 14, message[row[14]], message[row[15]]);
            }
            for (int i = 0; i < 8; ++i)
            {
                state[i] ^= state[i + 8];
                state[i + 8] ^= chainingValue[i];
            }
            if (chainingOut != nullptr)
            {
                for (int i = 0; i < 8; ++i)
                {
                    chainingOut[i] = state[i];
                }
            }
            if (outputWords != nullptr)
            {
                // XOF 输出：前 8 字 = lower ^ upper，后 8 字 = upper ^ 原始 cv
                for (int i = 0; i < 8; ++i)
                {
                    outputWords[i] = state[i];
                    outputWords[i + 8] = state[i + 8];
                }
            }
        }

        /// <summary>把 8 字 CV 写成 32 字节（小端）。</summary>
        /// <param name="cv">链值。</param>
        /// <param name="out">输出 32 字节。</param>
        static void CvToBytes(const UInt32 cv[8], Byte* out) noexcept
        {
            for (int i = 0; i < 8; ++i)
            {
                out[i * 4] = static_cast<Byte>(cv[i] & 0xFFu);
                out[i * 4 + 1] = static_cast<Byte>((cv[i] >> 8) & 0xFFu);
                out[i * 4 + 2] = static_cast<Byte>((cv[i] >> 16) & 0xFFu);
                out[i * 4 + 3] = static_cast<Byte>((cv[i] >> 24) & 0xFFu);
            }
        }

        /// <summary>把 32 字节读为 8 字 CV。</summary>
        /// <param name="bytes">来源。</param>
        /// <param name="cv">输出链值。</param>
        static void BytesToCv(const Byte* bytes, UInt32 cv[8]) noexcept
        {
            for (int i = 0; i < 8; ++i)
            {
                const SizeType offset = static_cast<SizeType>(i) * 4;
                cv[i] = static_cast<UInt32>(bytes[offset]) |
                        (static_cast<UInt32>(bytes[offset + 1]) << 8) |
                        (static_cast<UInt32>(bytes[offset + 2]) << 16) |
                        (static_cast<UInt32>(bytes[offset + 3]) << 24);
            }
        }

        /// <summary>chunk 状态（官方 blake3_chunk_state 的对应物）。</summary>
        struct ChunkState
        {
            /// <summary>保存 <c>cv</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 cv[8];
            /// <summary>保存 <c>chunkCounter</c> 的状态；类型与取值范围见声明。</summary>
            UInt64 chunkCounter = 0;
            /// <summary>保存 <c>block</c> 的状态；类型与取值范围见声明。</summary>
            Byte block[64];
            /// <summary>字段 <c>blockLength</c>（0..64）。</summary>
            UInt32 blockLength = 0;
            /// <summary>字段 <c>blocksCompressed</c>（0..16）。</summary>
            UInt32 blocksCompressed = 0;
            /// <summary>保存 <c>flags</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 flags = 0;

            /// <summary>重置。</summary>
            /// <param name="keyWords">密钥链值。</param>
            /// <param name="counter">chunk 序号。</param>
            /// <param name="baseFlags">模式标志。</param>
            void Reset(const UInt32 keyWords[8], UInt64 counter, UInt32 baseFlags) noexcept
            {
                for (int i = 0; i < 8; ++i)
                {
                    cv[i] = keyWords[i];
                }
                chunkCounter = counter;
                std::memset(block, 0, sizeof(block));
                blockLength = 0;
                blocksCompressed = 0;
                flags = baseFlags;
            }

            /// <summary>当前累计字节数（0..1024）。</summary>
            /// <returns>chunk 内字节数。</returns>
            [[nodiscard]] UInt32 Length() const noexcept
            {
                return 64u * blocksCompressed + blockLength;
            }

            /// <summary>追加数据。注意：最后一个满块保持未压缩，
            /// 留给 Output 带 ChunkEnd 处理（与官方参考一致）。</summary>
            /// <param name="data">数据起点。</param>
            /// <param name="length">字节数（≤ 剩余容量）。</param>
            void Update(const Byte* data, SizeType length)
            {
                while (length != 0)
                {
                    // 旧块已满且还有新数据 → 先压缩旧块（无 ChunkEnd）
                    if (blockLength == BlockSize)
                    {
                        CompressFullBlock();
                    }
                    const SizeType want = BlockSize - blockLength;
                    const SizeType take = (length < want) ? length : want;
                    std::memcpy(block + blockLength, data, take);
                    blockLength += static_cast<UInt32>(take);
                    data += take;
                    length -= take;
                }
            }

            /// <summary>压缩当前满块（无 ChunkEnd；新数据到来时调用）。</summary>
            void CompressFullBlock()
            {
                UInt32 compressFlags = flags;
                if (blocksCompressed == 0)
                {
                    compressFlags |= ChunkStartFlag;
                }
                Compress(cv, block, chunkCounter, BlockSize, compressFlags, cv, nullptr);
                ++blocksCompressed;
                blockLength = 0;
            }

            /// <summary>封口输出：压缩最后一块（带 ChunkEnd）得到 chunk CV。
            /// 最后一块可能是满块（chunk 恰好 1024 字节）或部分块。</summary>
            /// <param name="outCv">输出 CV。</param>
            void Output(UInt32 outCv[8]) const
            {
                UInt32 outputFlags = flags;
                if (blocksCompressed == 0)
                {
                    outputFlags |= ChunkStartFlag;
                }
                outputFlags |= ChunkEndFlag;
                Compress(cv, block, chunkCounter, blockLength, outputFlags, outCv, nullptr);
            }
        };

        /// <summary>字段 <c>key</c>（密钥链值；无密钥时为 IV）。</summary>
        UInt32 key[8];
        /// <summary>字段 <c>flags</c>（模式标志）。</summary>
        UInt32 flags;
        /// <summary>保存 <c>chunk</c> 的状态；类型与取值范围见声明。</summary>
        ChunkState chunk;
        /// <summary>字段 <c>cvStack</c>——已封口 chunk 的 CV 栈（32 字节 / 项）。</summary>
        Collections::List<Byte> cvStack;

        /// <summary>把新 chunk 的 CV 加入合并栈（必要时先做父合并）。</summary>
        /// <param name="newCv">新 chunk 的 CV。</param>
        /// <param name="totalChunks">包含该 chunk 的总数（1 起）。</param>
        void AddChunkCv(UInt32 newCv[8], UInt64 totalChunks)
        {
            // 栈深度超过 totalChunks 的 1 位数时，两两合并
            UInt32 ones = 0;
            UInt64 value = totalChunks;
            while (value != 0)
            {
                ones += static_cast<UInt32>(value & 1ull);
                value >>= 1;
            }
            while (cvStack.Count() / 32 > ones)
            {
                UInt32 popped[8];
                BytesToCv(cvStack.Data() + cvStack.Count() - 32, popped);
                cvStack.Resize(cvStack.Count() - 32);
                ParentCv(popped, newCv);
            }
            const SizeType oldSize = cvStack.Count();
            cvStack.Resize(oldSize + 32);
            CvToBytes(newCv, cvStack.Data() + oldSize);
        }

        /// <summary>parent = compress(key, left || right, 0, 64, flags | PARENT)。</summary>
        /// <param name="left">左子 CV（栈中较老）。</param>
        /// <param name="right">右子 CV（就地更新）。</param>
        void ParentCv(const UInt32 left[8], UInt32 right[8]) const
        {
            Byte parentBlock[64];
            std::memset(parentBlock, 0, sizeof(parentBlock));
            CvToBytes(left, parentBlock);
            CvToBytes(right, parentBlock + 32);
            Compress(key, parentBlock, 0, 64, flags | ParentFlag, right, nullptr);
        }

        /// <summary>公共重置。</summary>
        void CommonReset() noexcept
        {
            cvStack.Clear();
            chunk.Reset(key, 0, flags);
        }

    public:
        /// <summary>构造：无密钥模式。</summary>
        Blake3() noexcept
        {
            Reset();
        }

        /// <summary>构造：KeyedHash 模式。</summary>
        /// <param name="keyBytes">32 字节密钥。</param>
        explicit Blake3(const Byte keyBytes[32]) noexcept
        {
            ResetKeyed(keyBytes);
        }

        /// <summary>重置为无密钥模式。</summary>
        void Reset() noexcept
        {
            const UInt32* iv = InitialVector();
            for (int i = 0; i < 8; ++i)
            {
                key[i] = iv[i];
            }
            flags = 0;
            CommonReset();
        }

        /// <summary>重置为 KeyedHash 模式。</summary>
        /// <param name="keyBytes">32 字节密钥。</param>
        void ResetKeyed(const Byte keyBytes[32]) noexcept
        {
            BytesToCv(keyBytes, key);
            flags = KeyedHashFlag;
            CommonReset();
        }

        /// <summary>重置为 DeriveKey 模式：key = BLAKE3-256(context)，
        /// 模式标志为 DeriveKeyMaterial。</summary>
        /// <param name="context">应用上下文串。</param>
        void ResetDeriveKey(const StringView& context)
        {
            // 上下文哈希：DERIVE_KEY_CONTEXT 模式的独立 BLAKE3
            Blake3 contextHasher;
            contextHasher.flags = DeriveKeyContextFlag;
            contextHasher.chunk.Reset(contextHasher.key, 0, contextHasher.flags);
            contextHasher.Update(context.Data(), context.Length());
            Byte contextKey[32];
            contextHasher.Final(contextKey, 32);
            // 材料阶段：以派生出的 key 进入 KEYED 等价状态
            ResetKeyed(contextKey);
            flags = DeriveKeyMaterialFlag;
            chunk.flags = flags;
        }

        /// <summary>追加消息字节。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        void Update(const void* data, SizeType length)
        {
            if (data == nullptr || length == 0)
            {
                return;
            }
            const Byte* bytes = static_cast<const Byte*>(data);
            while (length != 0)
            {
                // 当前 chunk 已满 → 封口并入树，开启新 chunk
                if (chunk.Length() == ChunkSize)
                {
                    UInt32 cv[8];
                    chunk.Output(cv);
                    AddChunkCv(cv, chunk.chunkCounter + 1);
                    chunk.Reset(key, chunk.chunkCounter + 1, flags);
                }
                const UInt32 room = ChunkSize - chunk.Length();
                const SizeType take = (length < static_cast<SizeType>(room))
                                          ? length
                                          : static_cast<SizeType>(room);
                chunk.Update(bytes, take);
                bytes += take;
                length -= take;
            }
        }

        /// <summary>输出摘要（XOF，任意长度）。与官方 finalize_seek 一致：
        /// 把当前 chunk 的"输出描述符"与 CV 栈折叠成根描述符，
        /// 再以 (inputCv, block, blockLen, counter+i, flags|ROOT) 迭代压缩。</summary>
        /// <param name="digest">输出缓冲。</param>
        /// <param name="outputLength">需要的字节数。</param>
        void Final(Byte* digest, SizeType outputLength = DigestSize)
        {
            // 1) 构造根输出描述符
            UInt32 inputCv[8];
            Byte descriptorBlock[64];
            SizeType descriptorBlockLen;
            UInt64 descriptorCounter;
            UInt32 descriptorFlags;

            // chunk 描述符：inputCv = chunk.cv，block = chunk.block，
            // flags = flags | maybeStart | ChunkEnd
            const UInt32 maybeStart = (chunk.blocksCompressed == 0) ? ChunkStartFlag : 0u;
            UInt32 workCv[8];
            for (int i = 0; i < 8; ++i)
            {
                inputCv[i] = chunk.cv[i];
            }
            std::memcpy(descriptorBlock, chunk.block, 64);
            descriptorBlockLen = chunk.blockLength;
            descriptorCounter = chunk.chunkCounter;
            descriptorFlags = flags | maybeStart | ChunkEndFlag;

            // 2) 与 CV 栈折叠（从栈顶向栈底，父块 = [栈CV || 当前输出CV]）
            for (SizeType index = cvStack.Count() / 32; index > 0; --index)
            {
                UInt32 stackCv[8];
                BytesToCv(cvStack.Data() + (index - 1) * 32, stackCv);
                // output_cv(当前描述符) → workCv
                for (int i = 0; i < 8; ++i)
                {
                    workCv[i] = inputCv[i];
                }
                Compress(workCv, descriptorBlock, descriptorCounter,
                         descriptorBlockLen, descriptorFlags, workCv, nullptr);
                Byte parentBlock[64];
                CvToBytes(stackCv, parentBlock);
                CvToBytes(workCv, parentBlock + 32);
                // 新描述符：inputCv = key，block = 父块，len = 64，counter = 0
                for (int i = 0; i < 8; ++i)
                {
                    inputCv[i] = key[i];
                }
                std::memcpy(descriptorBlock, parentBlock, 64);
                descriptorBlockLen = 64;
                descriptorCounter = 0;
                descriptorFlags = flags | ParentFlag;
            }

            // 3) XOF：每个输出块 = compress(描述符, counter+i, flags|ROOT) 的 16 字
            SizeType produced = 0;
            UInt64 outputBlock = 0;
            while (produced < outputLength)
            {
                UInt32 words[16];
                Compress(inputCv, descriptorBlock, descriptorCounter + outputBlock,
                         descriptorBlockLen, descriptorFlags | RootFlag, nullptr, words);
                for (int i = 0; i < 16 && produced < outputLength; ++i)
                {
                    for (int j = 0; j < 4 && produced < outputLength; ++j)
                    {
                        digest[produced++] = static_cast<Byte>((words[i] >> (8 * j)) & 0xFFu);
                    }
                }
                ++outputBlock;
            }
        }

        /// <summary>一次性计算（无密钥模式）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="length">字节数。</param>
        /// <param name="outputLength">输出长度。</param>
        /// <returns>摘要字节。</returns>
        [[nodiscard]] static Collections::List<Byte> Compute(const void* data, SizeType length,
                                                             SizeType outputLength = DigestSize)
        {
            Blake3 hasher;
            hasher.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(outputLength);
            hasher.Final(digest.Data(), outputLength);
            return digest;
        }

        /// <summary>一次性 KeyedHash。</summary>
        /// <param name="keyBytes">32 字节密钥。</param>
        /// <param name="data">数据。</param>
        /// <param name="length">字节数。</param>
        /// <param name="outputLength">输出长度。</param>
        /// <returns>摘要字节。</returns>
        [[nodiscard]] static Collections::List<Byte> ComputeKeyed(const Byte keyBytes[32],
                                                                  const void* data, SizeType length,
                                                                  SizeType outputLength = DigestSize)
        {
            Blake3 hasher(keyBytes);
            hasher.Update(data, length);
            Collections::List<Byte> digest;
            digest.Resize(outputLength);
            hasher.Final(digest.Data(), outputLength);
            return digest;
        }

        /// <summary>一次性 DeriveKey。</summary>
        /// <param name="context">上下文串。</param>
        /// <param name="material">输入材料。</param>
        /// <param name="materialLength">材料字节数。</param>
        /// <param name="outputLength">输出长度。</param>
        /// <returns>派生密钥。</returns>
        [[nodiscard]] static Collections::List<Byte> DeriveKey(const StringView& context,
                                                               const void* material,
                                                               SizeType materialLength,
                                                               SizeType outputLength = 32)
        {
            Blake3 hasher;
            hasher.ResetDeriveKey(context);
            hasher.Update(material, materialLength);
            Collections::List<Byte> digest;
            digest.Resize(outputLength);
            hasher.Final(digest.Data(), outputLength);
            return digest;
        }

        /// <summary>一次性计算并转十六进制。</summary>
        /// <param name="data">数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>64 个十六进制字符（32 字节）。</returns>
        [[nodiscard]] static String ComputeHex(const void* data, SizeType length)
        {
            const Collections::List<Byte> digest = Compute(data, length);
            static const char* hex = "0123456789abcdef";
            String result;
            for (SizeType index = 0; index < digest.Count(); ++index)
            {
                result.Append(hex[(digest[index] >> 4) & 0x0F]);
                result.Append(hex[digest[index] & 0x0F]);
            }
            return result;
        }
    };
}  // namespace ASL::Cryptography
