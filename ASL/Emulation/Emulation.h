#pragma once

// ============================================================================
//  ASL/Emulation/Emulation.h
//  指令集模拟聚合头
//
//  与库内其它聚合头的关系
//  --------------------------------------------------------------------------
//  `ASL/ASL.h` 是全库入口；本头只聚合 `ASL::Emulation` 下的模块，供只做
//  体系结构实验、机器码生成、指令级测试的工具引用，避免拉入完整框架。
//
//  当前包含的模块
//  --------------------------------------------------------------------------
//    * `RiscV/Rv32Memory.h`       —— 4 GiB 稀疏物理内存（4 KiB 分页按需分配）
//    * `RiscV/Rv32Encoder.h`      —— RV32IM 机器码编码器（constexpr 位域拼装）
//    * `RiscV/Rv32Cpu.h`          —— RV32IM 解释器（单步 / 批量 + 陷阱上报）
//    * `RiscV/Rv32Disassembler.h` —— 指令字 -> 结构化字段 + 助记符，合法性口径与 CPU 一致
//    * `RiscV/Rv32ElfLoader.h`    —— 32 位小端 RISC-V ELF 的 PT_LOAD 解析与装载
//    * `RiscV/Rv32Assembler.h`    —— RV32IM 两遍式文本汇编器（标签/伪指令/错误行号）
//    * `RiscV/Rv32ElfWriter.h`    —— ET_EXEC + PT_LOAD 写出，与装载器往返
//    * `RiscV/Rv32Host.h`         —— ECALL 宿主运行时（write / exit / brk）
//    * `RiscV/Rv32Debugger.h`     —— 断点、单步与运行到地址的调试控制层
//    * `RiscV/Rv32ExprCompiler.h` —— 整数表达式 -> RV32IM 机器码的即时编译器
//    * `RiscV/Rv32MiniCompiler.h` —— 语句级迷你语言（变量/if/while/print/exit）编译器
//    * `RiscV/Rv32PeepholeOptimizer.h` —— 机器码窥孔优化（空操作/合并/死代码 + 偏移重定位）
//    * `RiscV/Rv32CodeBuilder.h`  —— 程序化代码构建器（零分配、前向 fixup 链）
//    * `RiscV/Rv32Linker.h`       —— 多目标文件链接器（跨对象符号 + B/J/绝对重定位）
//    * `RiscV/Rv32ControlFlow.h`  —— 静态控制流图（基本块/后继/可达性/回边）
//    * `RiscV/Rv32Dominance.h`    —— 支配关系/支配树与自然循环（静态分析）
//
//  与相邻模块的分工
//  --------------------------------------------------------------------------
//  * `Scripting/` 是给 JavaScript/Lua 子集用的高层栈式字节码机；
//  * `ReverseEngineering/` 只做**静态**反汇编（ARM/PE/ELF/Mach-O 布局），
//    不执行指令；
//  * `Hardware/` 建模微架构行为（缓存/流水线/DRAM），不解释指令语义。
//  本命名空间补的是"真正执行机器码"这一层。
// ============================================================================

#include "RiscV/Rv32Memory.h"
#include "RiscV/Rv32Encoder.h"
#include "RiscV/Rv32Cpu.h"
#include "RiscV/Rv32Disassembler.h"
#include "RiscV/Rv32ElfLoader.h"
#include "RiscV/Rv32Assembler.h"
#include "RiscV/Rv32ElfWriter.h"
#include "RiscV/Rv32Host.h"
#include "RiscV/Rv32Debugger.h"
#include "RiscV/Rv32ExprCompiler.h"
#include "RiscV/Rv32MiniCompiler.h"
#include "RiscV/Rv32PeepholeOptimizer.h"
#include "RiscV/Rv32CodeBuilder.h"
#include "RiscV/Rv32Linker.h"
#include "RiscV/Rv32ControlFlow.h"
#include "RiscV/Rv32Dominance.h"
#include "ProcessScheduler.h"
#include "Chip8.h"
#include "DecodePerfKernels.h"
