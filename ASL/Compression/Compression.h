#pragma once

// 压缩模块（本库此前完全没有压缩能力：有 Tar/Bson/MessagePack 这些容器格式，
// 却没有一个能真正压缩字节流的编解码器）。
//
// Bwt.h          BWT（后缀数组 + LF 逆变换）与分块压缩器：适合长距离重复的文本
// DeflateStream.h 增量压缩/解压器：分片输入、按块检查点、内存有界
// Deflate.h      RFC 1951 / 1950 的完整实现：位流、规范 Huffman、LZ77 匹配、zlib 容器
// GZip.h / GZipStreamDecoder.h  RFC 1952 容器与真正的增量解压：尾部校验、多成员串接
// HuffmanCoding.h 长度受限 Huffman 构造与码长游程编码（Deflate 的动态表底座）
// SimpleCodecs.h 不依赖 Deflate 的基础编解码原语：VarInt/ZigZag、RLE、差分、位打包、
//                字节直方图与熵估算
//
// 各头互不依赖（GZip 依赖 Deflate，Deflate 依赖 HuffmanCoding），可以单独使用；
// 本文件只是把它们一起带进来。

#include "Bwt.h"
#include "BwtStream.h"
#include "Deflate.h"
#include "DeflateStream.h"
#include "GZip.h"
#include "GZipStreamDecoder.h"
#include "HuffmanCoding.h"
#include "SimpleCodecs.h"
#include "EliasFano.h"
#include "IntegerCodecs.h"
#include "Lzss.h"
#include "DeltaEncoding.h"
#include "RansCoder.h"
#include "Lz4Block.h"
#include "Lzf.h"
#include "RangeCoder.h"
#include "ReedSolomon.h"
#include "StreamVByte.h"
#include "GolombRice.h"
#include "Simple8b.h"
#include "VarintG8iu.h"
