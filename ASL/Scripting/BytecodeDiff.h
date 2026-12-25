#pragma once

// ============================================================================
//  ASL/Scripting/BytecodeDiff.h
//  字节码模块差异比较 —— 统计规模、操作码直方图与逐块内容差异
//
//  用途
//  --------------------------------------------------------------------------
//  优化器、编译器改动或缓存命中前后的验证：比较两个 ScriptModule 的块数、
//  指令数、常量数、名字数、操作码直方图增量，以及逐 chunk 的指令/常量是否
//  一致。结果只包含摘要与差异条目，不保存模块副本。
// ============================================================================

#include "Disassembler.h"

#include <vector>

namespace ASL::Scripting
{
    /// <summary>两个字节码模块的结构差异比较器。</summary>
    class BytecodeDiff final
    {
    public:
        /// <summary>单个操作码的数量变化。</summary>
        struct OpcodeChange final
        {
            /// <summary>操作码名称。</summary>
            String Name;
            /// <summary>左侧模块出现次数。</summary>
            Int64 Left = 0;
            /// <summary>右侧模块出现次数。</summary>
            Int64 Right = 0;
            /// <summary>右侧减左侧的差值。</summary>
            Int64 Delta = 0;
        };

        /// <summary>单个字节码块的差异摘要。</summary>
        struct ChunkDiff final
        {
            /// <summary>块下标。</summary>
            SizeType Index = 0;
            /// <summary>块名称（优先取右侧，缺失时取左侧）。</summary>
            String Name;
            /// <summary>指令序列（操作码 + 两个操作数）是否完全一致。</summary>
            bool SameCode = true;
            /// <summary>常量池内容与数量是否一致。</summary>
            bool SameConstants = true;
            /// <summary>左侧指令数。</summary>
            SizeType LeftInstructions = 0;
            /// <summary>右侧指令数。</summary>
            SizeType RightInstructions = 0;
            /// <summary>左侧常量数。</summary>
            SizeType LeftConstants = 0;
            /// <summary>右侧常量数。</summary>
            SizeType RightConstants = 0;
        };

        /// <summary>两个模块的比较结果。</summary>
        struct DiffResult final
        {
            /// <summary>成功标志是否一致。</summary>
            bool SameSuccess = true;
            /// <summary>Lua 语义标志是否一致。</summary>
            bool SameLuaSemantics = true;
            /// <summary>块数量是否一致。</summary>
            bool SameChunkCount = true;
            /// <summary>左侧块数。</summary>
            SizeType LeftChunks = 0;
            /// <summary>右侧块数。</summary>
            SizeType RightChunks = 0;
            /// <summary>左侧指令总数。</summary>
            SizeType LeftInstructions = 0;
            /// <summary>右侧指令总数。</summary>
            SizeType RightInstructions = 0;
            /// <summary>左侧常量总数。</summary>
            SizeType LeftConstants = 0;
            /// <summary>右侧常量总数。</summary>
            SizeType RightConstants = 0;
            /// <summary>左侧名字表条目数。</summary>
            SizeType LeftNames = 0;
            /// <summary>右侧名字表条目数。</summary>
            SizeType RightNames = 0;
            /// <summary>非零增量的操作码统计（按 OpCode 枚举顺序）。</summary>
            Collections::List<OpcodeChange> OpcodeChanges;
            /// <summary>存在差异的公共块（代码或常量不同）。</summary>
            Collections::List<ChunkDiff> ChunkChanges;

            /// <summary>两个模块是否在比较维度上完全一致。</summary>
            /// <returns>所有标志与差异列表均一致时返回 true。</returns>
            [[nodiscard]] bool Identical() const noexcept
            {
                return SameSuccess && SameLuaSemantics && SameChunkCount &&
                       LeftInstructions == RightInstructions &&
                       LeftConstants == RightConstants &&
                       LeftNames == RightNames &&
                       OpcodeChanges.IsEmpty() && ChunkChanges.IsEmpty();
            }
        };

        /// <summary>比较两个脚本模块。</summary>
        /// <param name="left">左侧模块（基线）。</param>
        /// <param name="right">右侧模块（对比对象）。</param>
        /// <returns>差异结果。</returns>
        [[nodiscard]] static DiffResult Compare(const ScriptModule& left,
                                                const ScriptModule& right)
        {
            DiffResult result;
            result.SameSuccess = left.Success == right.Success;
            result.SameLuaSemantics = left.LuaSemantics == right.LuaSemantics;
            result.LeftChunks = left.Chunks.Count();
            result.RightChunks = right.Chunks.Count();
            result.SameChunkCount = result.LeftChunks == result.RightChunks;
            result.LeftNames = left.Names.Count();
            result.RightNames = right.Names.Count();

            const SizeType common = result.LeftChunks < result.RightChunks
                                        ? result.LeftChunks : result.RightChunks;
            for (SizeType i = 0; i < result.LeftChunks; ++i)
            {
                const ScriptChunk& chunk = left.Chunks[i];
                result.LeftInstructions += chunk.Code.Count();
                result.LeftConstants += chunk.Constants.Count();
            }
            for (SizeType i = 0; i < result.RightChunks; ++i)
            {
                const ScriptChunk& chunk = right.Chunks[i];
                result.RightInstructions += chunk.Code.Count();
                result.RightConstants += chunk.Constants.Count();
            }

            const std::vector<UInt64> leftHistogram = Disassembler::Histogram(left);
            const std::vector<UInt64> rightHistogram = Disassembler::Histogram(right);
            const SizeType histogramSize = leftHistogram.size() > rightHistogram.size()
                                              ? leftHistogram.size() : rightHistogram.size();
            for (SizeType i = 0; i < histogramSize; ++i)
            {
                const Int64 leftCount = i < leftHistogram.size()
                                            ? static_cast<Int64>(leftHistogram[i]) : 0;
                const Int64 rightCount = i < rightHistogram.size()
                                             ? static_cast<Int64>(rightHistogram[i]) : 0;
                if (leftCount == rightCount) { continue; }
                OpcodeChange change;
                change.Name = String(Disassembler::OpName(static_cast<OpCode>(i)));
                change.Left = leftCount;
                change.Right = rightCount;
                change.Delta = rightCount - leftCount;
                result.OpcodeChanges.PushBack(std::move(change));
            }

            for (SizeType i = 0; i < common; ++i)
            {
                const ScriptChunk& a = left.Chunks[i];
                const ScriptChunk& b = right.Chunks[i];
                ChunkDiff diff;
                diff.Index = i;
                diff.Name = !b.Name.IsEmpty() ? b.Name : a.Name;
                diff.SameCode = SameCode(a.Code, b.Code);
                diff.SameConstants = SameConstants(a.Constants, b.Constants);
                diff.LeftInstructions = a.Code.Count();
                diff.RightInstructions = b.Code.Count();
                diff.LeftConstants = a.Constants.Count();
                diff.RightConstants = b.Constants.Count();
                if (!diff.SameCode || !diff.SameConstants)
                {
                    result.ChunkChanges.PushBack(std::move(diff));
                }
            }
            return result;
        }

        /// <summary>把比较结果格式化为多行文本。</summary>
        /// <param name="result">比较结果。</param>
        /// <returns>摘要与差异清单。</returns>
        [[nodiscard]] static String Format(const DiffResult& result)
        {
            String text(result.Identical() ? "result: identical" : "result: different");
            text.Append(String("\nchunks: "));
            AppendSize(text, result.LeftChunks);
            text.Append(String(" -> "));
            AppendSize(text, result.RightChunks);
            text.Append(String("\ninstructions: "));
            AppendSize(text, result.LeftInstructions);
            text.Append(String(" -> "));
            AppendSize(text, result.RightInstructions);
            text.Append(String("\nconstants: "));
            AppendSize(text, result.LeftConstants);
            text.Append(String(" -> "));
            AppendSize(text, result.RightConstants);
            text.Append(String("\nnames: "));
            AppendSize(text, result.LeftNames);
            text.Append(String(" -> "));
            AppendSize(text, result.RightNames);
            if (result.OpcodeChanges.IsEmpty())
            {
                text.Append(String("\nopcodes: none"));
            }
            else
            {
                text.Append(String("\nopcodes:"));
                for (SizeType i = 0; i < result.OpcodeChanges.Count(); ++i)
                {
                    const OpcodeChange& change = result.OpcodeChanges[i];
                    text.Append(String("\n  "));
                    text.Append(change.Name);
                    text.Append(String(": "));
                    AppendSize(text, static_cast<SizeType>(change.Left));
                    text.Append(String(" -> "));
                    AppendSize(text, static_cast<SizeType>(change.Right));
                    text.Append(String(" ("));
                    if (change.Delta > 0) { text.PushBack('+'); }
                    AppendSigned(text, change.Delta);
                    text.PushBack(')');
                }
            }
            if (result.ChunkChanges.IsEmpty())
            {
                text.Append(String("\nchunks changed: none"));
            }
            else
            {
                text.Append(String("\nchunks changed:"));
                for (SizeType i = 0; i < result.ChunkChanges.Count(); ++i)
                {
                    const ChunkDiff& diff = result.ChunkChanges[i];
                    text.Append(String("\n  #"));
                    AppendSize(text, diff.Index);
                    text.PushBack(' ');
                    text.Append(diff.Name);
                    text.Append(String(": code="));
                    text.Append(diff.SameCode ? String("same") : String("changed"));
                    text.Append(String(", constants="));
                    text.Append(diff.SameConstants ? String("same") : String("changed"));
                }
            }
            return text;
        }

    private:
        /// <summary>逐条比较指令序列。</summary>
        /// <param name="left">左侧指令列表。</param>
        /// <param name="right">右侧指令列表。</param>
        /// <returns>长度与全部字段均相同返回 true。</returns>
        [[nodiscard]] static bool SameCode(const Collections::List<Instruction>& left,
                                           const Collections::List<Instruction>& right)
        {
            if (left.Count() != right.Count()) { return false; }
            for (SizeType i = 0; i < left.Count(); ++i)
            {
                if (left[i].Op != right[i].Op || left[i].A != right[i].A ||
                    left[i].B != right[i].B)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>逐项比较常量池。</summary>
        /// <param name="left">左侧常量列表。</param>
        /// <param name="right">右侧常量列表。</param>
        /// <returns>数量与每个常量类型/值均相同返回 true。</returns>
        [[nodiscard]] static bool SameConstants(const Collections::List<ScriptValue>& left,
                                                const Collections::List<ScriptValue>& right)
        {
            if (left.Count() != right.Count()) { return false; }
            for (SizeType i = 0; i < left.Count(); ++i)
            {
                const ScriptValue& a = left[i];
                const ScriptValue& b = right[i];
                if (a.Type() != b.Type()) { return false; }
                switch (a.Type())
                {
                case ScriptType::Number:
                    if (a.AsNumber() != b.AsNumber()) { return false; }
                    break;
                case ScriptType::String:
                    if (a.AsString() != b.AsString()) { return false; }
                    break;
                case ScriptType::Boolean:
                    if (a.AsBoolean() != b.AsBoolean()) { return false; }
                    break;
                default:
                    break;
                }
            }
            return true;
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendSize(String& output, SizeType value)
        {
            char buffer[24];
            int count = 0;
            SizeType current = value;
            do
            {
                buffer[count++] = static_cast<char>('0' + current % 10);
                current /= 10;
            } while (current > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }

        /// <summary>追加带符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendSigned(String& output, Int64 value)
        {
            if (value < 0)
            {
                output.PushBack('-');
                AppendSize(output, static_cast<SizeType>(-value));
            }
            else
            {
                AppendSize(output, static_cast<SizeType>(value));
            }
        }

        public:
        /// <summary>逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-32 校验值。</returns>
        [[nodiscard]] static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
                    }
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>逐位 CRC-16/IBM（反射多项式 0xA001）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC-16 校验值。</returns>
        [[nodiscard]] static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
        {
            UInt16 crc = 0xFFFFu;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    crc ^= data[i];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        crc = static_cast<UInt16>((crc >> 1) ^ (0xA001u & (0u - (crc & 1u))));
                    }
                }
            }
            return crc;
        }

        /// <summary>Adler-32 滚动校验（模 65521）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Adler-32 校验值。</returns>
        [[nodiscard]] static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt32 a = 1, b = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    a = (a + data[i]) % 65521u;
                    b = (b + a) % 65521u;
                }
            }
            return (b << 16) | a;
        }

        /// <summary>Fletcher-16 校验（模 255）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Fletcher-16 校验值。</returns>
        [[nodiscard]] static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt16 sum1 = 0, sum2 = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    sum1 = static_cast<UInt16>((sum1 + data[i]) % 255u);
                    sum2 = static_cast<UInt16>((sum2 + sum1) % 255u);
                }
            }
            return static_cast<UInt16>((sum2 << 8) | sum1);
        }

        /// <summary>8 位异或折叠校验（极简完整性检测）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>异或校验字节。</returns>
        [[nodiscard]] static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
        {
            UInt8 result = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i) { result ^= data[i]; }
            }
            return result;
        }

    };
}  // namespace ASL::Scripting
