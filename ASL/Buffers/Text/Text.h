#pragma once

// ============================================================================
//  ASL/Buffers/Text/Text.h
//  Text 子命名空间汇总头（对应 System.Buffers.Text）
//
//    * Base16.h        —— 十六进制（RFC 4648 §8，大小写可选）
//    * Base64.h        —— UTF-8 字节上的 Base64 编解码
//    * Base64Url.h     —— URL 安全 Base64（无填充，'-'/'_' 字母表）
//    * Base58.h        —— Base58 / Base58Check（比特币）/ Ascii85 / Z85
//    * Base32.h        —— Base32 / Base32Hex（RFC 4648，TOTP 密钥格式）
//    * QuotedPrintable.h —— MIME Quoted-Printable（RFC 2045 §6.7）
//    * Utf8Formatter.h —— 标量 → UTF-8 字节（零分配）
//    * Utf8Parser.h    —— UTF-8 字节 → 标量（带 bytesConsumed）
// ============================================================================

#include "Base16.h"
#include "Base32.h"
#include "Base58.h"
#include "Base64.h"
#include "Base64Url.h"
#include "QuotedPrintable.h"
#include "Utf8Formatter.h"
#include "Utf8Parser.h"
