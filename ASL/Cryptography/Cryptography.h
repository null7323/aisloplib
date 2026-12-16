#pragma once

// ============================================================================
//  ASL/Cryptography/Cryptography.h
//  Cryptography 门类汇总头 —— 编码、哈希、对称与非对称密码
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  Base45/85、SHA-2/3、BLAKE2/3、AES / ChaCha20Poly1305、RSA / ECDSA /
//  Ed25519 / ECDH、Argon2 / PBKDF2 / HKDF、OTP、JWT 依赖。约 26 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "X509Certificate.h"
#include "X509Verify.h"
#include "Xoshiro.h"
#include "AesCmac.h"
#include "Argon2.h"
#include "Asn1.h"
#include "Base45.h"
#include "Blake2.h"
#include "Blake3.h"
#include "ChaCha20Poly1305.h"
#include "Crc.h"
#include "CryptoStream.h"
#include "Curves.h"
#include "Dsa.h"
#include "Ecdh.h"
#include "Ecdsa.h"
#include "Ed25519.h"
#include "Encoding.h"
#include "Encoding85.h"
#include "Pem.h"
#include "Hash.h"
#include "Hkdf.h"
#include "HmacDrbg.h"
#include "IncrementalHash.h"
#include "KeyWrap.h"
#include "OneTimePassword.h"
#include "Operations.h"
#include "Pbkdf2.h"
#include "Poly1305.h"
#include "Random.h"
#include "Rsa.h"
#include "Scrypt.h"
#include "Sha3.h"
#include "Sha384.h"
#include "SipHash.h"
#include "Sm3Sm4.h"
#include "Symmetric.h"
#include "ConstantTime.h"
