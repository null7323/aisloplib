#pragma once

// ============================================================================
//  ASL/IO/Compression/Compression.h
//  压缩子命名空间汇总头
//
//    * Deflate.h —— DEFLATE 编解码（stored / 固定 / 动态 Huffman）+ DeflateStream
//    * GZip.h    —— gzip（RFC 1952）、zlib（RFC 1950）+ GZipStream / ZLibStream
//    * Zip.h     —— ZipArchive / ZipFile（stored + deflate）
//    * Rle.h     —— PackBits / TGA RLE / [count][value] 行程编码
//    * Lz4.h     —— LZ4 块格式（速度优先，比 Deflate 解码快数倍）
//    * Huffman.h —— 独立 canonical Huffman 编解码器（MSB-first，1952/Schwartz 1964）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.IO.Compression.CompressionLevel  → CompressionLevel
//    System.IO.Compression.CompressionMode   → CompressionMode
//    System.IO.Compression.DeflateStream     → DeflateStream
//    System.IO.Compression.GZipStream        → GZipStream
//    System.IO.Compression.ZLibStream        → ZLibStream
//    System.IO.Compression.ZipArchive        → ZipArchive
//    System.IO.Compression.ZipFile           → ZipFile
// ============================================================================

#include "Deflate.h"
#include "GZip.h"
#include "Lz4.h"
#include "Lz4Frame.h"
#include "Lzw.h"
#include "DeltaCoding.h"
#include "Huffman.h"
#include "Snappy.h"
#include "Rle.h"
#include "Zip.h"
#include "ZipStream.h"
#include "ZipStreamReader.h"
