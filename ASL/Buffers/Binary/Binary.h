#pragma once

// ============================================================================
//  ASL/Buffers/Binary/Binary.h
//  Binary 子命名空间汇总头（对应 System.Buffers.Binary）
//
//    * BinaryPrimitives.h —— 大端/小端整数与浮点的读写、TryRead/TryWrite
//    * Endian.h            —— Boost.Endian 风格的 load/store 门面
//    * BitStream.h         —— BitReader / BitWriter：任意位宽、LEB128 变长整数、
//                             zigzag 有符号数（压缩格式与二进制协议用）
//    * ByteStuffing.h      —— COBS 帧编码：用长度前缀消除载荷中的 0x00，
//                             让 0x00 可以安全地当帧结束符（串口 / 分包协议）
// ============================================================================

#include "BinaryPrimitives.h"
#include "BitStream.h"
#include "ByteStuffing.h"
#include "Endian.h"
#include "PrimitiveReaderWriter.h"
