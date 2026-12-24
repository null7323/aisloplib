#pragma once

// ============================================================================
//  ASL/Scripting/BrainfuckInterpreter.h
//  Brainfuck 解释器：8 命令 + 括号跳转，64 字节磁带
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Scripting/ 下有 Promise/表达式编译，但没有最小的图灵完备解释器。Brainfuck
//  只有 8 条命令，是验证解释器循环、I/O、指针边界的经典教学载体。本文件提供
//  确定性实现，可用 Python 独立解释器对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 预先扫描括号建立跳转表；执行时遇 '[' 为 0 跳到 ']' 后，遇 ']' 非 0 回跳；
//  * 磁带 64 字节环形，单元格 mod 256；
//  * 输入用尽时读入 0；输出累计校验和。
//
//  边界
//  --------------------------------------------------------------------------
//  括号不匹配返回 false；执行步数上限防止死循环。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <vector>

namespace ASL::Scripting
{
    /// <summary>Brainfuck 执行结果。</summary>
    struct BrainfuckResult
    {
        /// <summary>是否成功。</summary>
        bool Success = false;
        /// <summary>输出字节校验和。</summary>
        UInt64 OutputChecksum = 0;
        /// <summary>输出字节数。</summary>
        SizeType OutputCount = 0;
        /// <summary>输出文本（最多 1 MiB，超出后只累计校验和）。</summary>
        String Output;
        /// <summary>执行指令数。</summary>
        SizeType Steps = 0;
    };

    /// <summary>Brainfuck 解释器。</summary>
    class BrainfuckInterpreter final
    {
    private:
        /// <summary>磁带大小。</summary>
        static constexpr SizeType TapeSize = 64;
        /// <summary>执行步数上限。</summary>
        static constexpr SizeType StepLimit = 100000;

    public:
        /// <summary>构造 <c>BrainfuckInterpreter</c>：按参数初始化实例。</summary>
        BrainfuckInterpreter() = delete;

        /// <summary>执行一段程序。</summary>
        /// <param name="program">程序文本。</param>
        /// <param name="input">输入文本。</param>
        /// <returns>执行结果。</returns>
        [[nodiscard]] static BrainfuckResult Run(StringView program, StringView input)
        {
            BrainfuckResult result;
            if (program.Length() == 0)
            {
                result.Success = true;
                return result;
            }
            std::vector<SizeType> jumpTable(program.Length(), static_cast<SizeType>(-1));
            std::vector<SizeType> stack;
            const SizeType programLength = program.Length();
            for (SizeType i = 0; i < programLength; ++i)
            {
                if (program[i] == '[')
                {
                    stack.push_back(i);
                }
                else if (program[i] == ']')
                {
                    if (stack.empty())
                    {
                        return result;
                    }
                    const SizeType open = stack.back();
                    stack.pop_back();
                    jumpTable[open] = i;
                    jumpTable[i] = open;
                }
            }
            if (!stack.empty())
            {
                return result;
            }

            UInt8 tape[TapeSize] = {0};
            SizeType pointer = 0;
            SizeType ip = 0;
            SizeType inputIndex = 0;
            while (ip < program.Length() && result.Steps < StepLimit)
            {
                ++result.Steps;
                const char command = program[ip];
                if (command == '+') { tape[pointer] = static_cast<UInt8>(tape[pointer] + 1); }
                else if (command == '-') { tape[pointer] = static_cast<UInt8>(tape[pointer] - 1); }
                else if (command == '>') { pointer = (pointer + 1) % TapeSize; }
                else if (command == '<') { pointer = (pointer + TapeSize - 1) % TapeSize; }
                else if (command == '.')
                {
                    result.OutputChecksum += tape[pointer];
                    ++result.OutputCount;
                    if (result.Output.Length() < 1024u * 1024u)
                    {
                        result.Output.PushBack(static_cast<char>(tape[pointer]));
                    }
                }
                else if (command == ',')
                {
                    tape[pointer] = (inputIndex < input.Length())
                        ? static_cast<UInt8>(input[inputIndex]) : 0;
                    ++inputIndex;
                }
                else if (command == '[')
                {
                    if (tape[pointer] == 0)
                    {
                        ip = jumpTable[ip];
                    }
                }
                else if (command == ']')
                {
                    if (tape[pointer] != 0)
                    {
                        ip = jumpTable[ip];
                    }
                }
                ++ip;
            }
            result.Success = true;
            return result;
        }
    };
}  // namespace ASL::Scripting
