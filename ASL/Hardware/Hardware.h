#pragma once

// ============================================================================
//  ASL/Hardware/Hardware.h
//  硬件建模工具集聚合头
//
//  与库内其它聚合头的关系
//  --------------------------------------------------------------------------
//  `ASL/ASL.h` 是全库入口；本头只聚合 `ASL::Hardware` 下的模块，供只做
//  体系结构实验、性能建模、寄存器位域处理的工具引用，避免拉入完整框架。
//
//  当前包含的模块
//  --------------------------------------------------------------------------
//    * `CacheSimulator.h`      —— CPU 高速缓存（组相联 + LRU）命中率模拟
//    * `BranchPredictor.h`     —— 分支预测器（bimodal / gshare）
//    * `PageTableWalker.h`     —— 二级页表遍历 + TLB
//    * `RegisterFieldCodec.h`  —— 硬件寄存器位域编解码
//    * `HardwareInfo.h`        —— 真实硬件信息查询（CPUID + OS API）
//    * `DramSimulator.h`       —— DRAM 行缓冲与冲突统计
//    * `SmbiosParser.h`        —— SMBIOS/DMI 硬件信息表解析（第 144 轮）
//    * `PipelineSimulator.h`   —— 五级流水线冒险统计（第 145 轮）
//    * `EccSimulator.h`        —— SECDED 32/26 汉明码（第 145 轮）
//    * `MemoryInterleave.h`    —— 物理地址交织拆分（第 145 轮）
//    * `TscClock.h`            —— TSC 频率探测与周期换算（第 146 轮）
//    * `CpuTopology.h`         —— SMT/核心/LLC 共享线程/NUMA（第 146 轮）
//    * `VirtualI2c.h`          —— 虚拟 I2C 总线（第 146 轮）
//    * `VirtualUart.h`         —— 虚拟 UART FIFO（第 146 轮）
//    * `VirtualTimer.h`        —— 虚拟可编程定时器（第 146 轮）
//    * `VirtualGpio.h`         —— 虚拟 GPIO（第 146 轮）
//    * `MesiCoherence.h`       —— 多核 MESI 缓存一致性协议模拟（第 136 轮）
//
//  设计约定
//  --------------------------------------------------------------------------
//  除 `HardwareInfo` 外的模块都是**纯软件模型**：不访问真实硬件，全部可用
//  Python 独立模拟对拍。`HardwareInfo` 则相反——它读取本机真实硬件信息
//  （缓存层次、物理核心、内存），真值由 PowerShell CIM 独立采集交叉验证。
//  需要 CPU 指令集特性检测用 `Core/CpuFeatures.h`，需要 SIMD 类型用
//  `Runtime/Simd.h`。
// ============================================================================

#include "BranchPredictor.h"
#include "CacheSimulator.h"
#include "PageTableWalker.h"
#include "RegisterFieldCodec.h"
#include "HardwareInfo.h"
#include "DramSimulator.h"
#include "SmbiosParser.h"
#include "PipelineSimulator.h"
#include "EccSimulator.h"
#include "MemoryInterleave.h"
#include "TscClock.h"
#include "CpuTopology.h"
#include "VirtualI2c.h"
#include "VirtualUart.h"
#include "VirtualTimer.h"
#include "VirtualGpio.h"
#include "MesiCoherence.h"
#include "CpuBitsPerfKernels.h"
