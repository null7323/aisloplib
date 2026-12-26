# ASL API 参考 · Cryptography

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 73 |
| 类型 / 别名 | 184 |
| 方法 / 函数 | 797 |
| 字段 | 152 |
| 枚举值 | 52 |
| 符号总数 | 1185 |
| 已文档化 | 1185 |

## 头文件

- `ASL/Cryptography/AesCmac.h`
- `ASL/Cryptography/Argon2.h`
- `ASL/Cryptography/Asn1.h`
- `ASL/Cryptography/Base32Crockford.h`
- `ASL/Cryptography/Base32Kernels.h`
- `ASL/Cryptography/Base45.h`
- `ASL/Cryptography/Base58CheckLite.h`
- `ASL/Cryptography/Base64StreamKernels.h`
- `ASL/Cryptography/Blake2.h`
- `ASL/Cryptography/Blake3.h`
- `ASL/Cryptography/ChaCha20Poly1305.h`
- `ASL/Cryptography/ConstantTime.h`
- `ASL/Cryptography/Crc.h`
- `ASL/Cryptography/Crc16.h`
- `ASL/Cryptography/Crc32Combine.h`
- `ASL/Cryptography/Crc8.h`
- `ASL/Cryptography/CryptoStream.h`
- `ASL/Cryptography/Cryptography.h`
- `ASL/Cryptography/CtCompareBytes.h`
- `ASL/Cryptography/Curves.h`
- `ASL/Cryptography/DigestMixKernels.h`
- `ASL/Cryptography/DigestPerfKernels.h`
- `ASL/Cryptography/Djb2Fingerprint.h`
- `ASL/Cryptography/Djb2Hash.h`
- `ASL/Cryptography/Dsa.h`
- `ASL/Cryptography/Ecdh.h`
- `ASL/Cryptography/Ecdsa.h`
- `ASL/Cryptography/Ed25519.h`
- `ASL/Cryptography/Encoding.h`
- `ASL/Cryptography/Encoding85.h`
- `ASL/Cryptography/Fnv1a32.h`
- `ASL/Cryptography/FnvFingerprint.h`
- `ASL/Cryptography/Hash.h`
- `ASL/Cryptography/HashMixKernels.h`
- `ASL/Cryptography/HexNibbleDecode.h`
- `ASL/Cryptography/Hkdf.h`
- `ASL/Cryptography/HmacDrbg.h`
- `ASL/Cryptography/HmacXorPad.h`
- `ASL/Cryptography/IncrementalHash.h`
- `ASL/Cryptography/JenkinsFingerprint.h`
- `ASL/Cryptography/JenkinsOneAtATime.h`
- `ASL/Cryptography/KeyWrap.h`
- `ASL/Cryptography/LuhnCheck.h`
- `ASL/Cryptography/Mix32.h`
- `ASL/Cryptography/Mix64.h`
- `ASL/Cryptography/ModularArithmetic.h`
- `ASL/Cryptography/MurmurFinalizerLite.h`
- `ASL/Cryptography/OneTimePassword.h`
- `ASL/Cryptography/Operations.h`
- `ASL/Cryptography/ParityCheck.h`
- `ASL/Cryptography/Pbkdf2.h`
- `ASL/Cryptography/Pem.h`
- `ASL/Cryptography/Poly1305.h`
- `ASL/Cryptography/Random.h`
- `ASL/Cryptography/RotateBits.h`
- `ASL/Cryptography/Rsa.h`
- `ASL/Cryptography/Scrypt.h`
- `ASL/Cryptography/SdbmFingerprint.h`
- `ASL/Cryptography/SdbmHash.h`
- `ASL/Cryptography/Sha3.h`
- `ASL/Cryptography/Sha384.h`
- `ASL/Cryptography/SipHash.h`
- `ASL/Cryptography/SipRoundLite.h`
- `ASL/Cryptography/Sm3Sm4.h`
- `ASL/Cryptography/Symmetric.h`
- `ASL/Cryptography/X509Certificate.h`
- `ASL/Cryptography/X509Verify.h`
- `ASL/Cryptography/XorFold32.h`
- `ASL/Cryptography/XorFoldKernels.h`
- `ASL/Cryptography/XorMaskApply.h`
- `ASL/Cryptography/XorStreamKernels.h`
- `ASL/Cryptography/Xoshiro.h`
- `ASL/Cryptography/XteaBlock.h`

## ASL/Cryptography/AesCmac.h

#### `AesCmac`（类型）

```cpp
class AesCmac final {
```

AES-CMAC 消息认证码（NIST SP 800-38B §6.2）。

- 说明：支持 AES-128 / AES-192 / AES-256 三种密钥长度（16 / 24 / 32 字节）。 一次性入口 `TryCompute` 与流式入口 `Streaming` 共用同一份状态机，因此对同一消息两者结果必然相同。 需要短标签（例如 CMAC-96）时用 `TryComputeTruncated`， 它取完整 128 位标签的前缀，而不是另算一个短标签算法。 所有入口都不分配内存、不抛异常：密钥长度非法时返回 false， 并且在返回 false 之前不会触碰输出缓冲区。
#### `AesCmac::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 16
```

AES 分组长度（字节）。CMAC 的标签长度与此相同。

#### `AesCmac::MinimumKeySize`（字段）

```cpp
static constexpr SizeType MinimumKeySize = 16
```

最短可用密钥长度：AES-128。

#### `AesCmac::MaximumKeySize`（字段）

```cpp
static constexpr SizeType MaximumKeySize = 32
```

最长可用密钥长度：AES-256。

#### `AesCmac::IsSupportedKeyLength`（方法）

```cpp
static constexpr bool IsSupportedKeyLength(SizeType keyLength) noexcept
```

判断密钥长度是否被底层 AES 支持（16 / 24 / 32 字节）。

- 参数 `keyLength`：密钥字节数。
- 返回：受支持返回 true。
- 说明：暴露此函数是为了让调用方在构造 `Streaming` 之前自检： 流式构造函数无法返回错误（签名由库的既有风格决定）， 提前判断可以避免走到"非法密钥"的降级路径。
#### `AesCmac::TryCompute`（方法）

```cpp
static bool TryCompute(const Byte* key, SizeType keyLength, const void* message, SizeType messageLength, Byte tag[BlockSize]) noexcept
```

一次性计算 128 位 CMAC 标签。

- 参数 `key`：密钥起点； 必须为 16 / 24 / 32。
- 参数 `keyLength`：密钥字节数。
- 参数 `message`：消息起点； 为 0 时可为 nullptr。
- 参数 `messageLength`：消息字节数；0 表示空消息（仍会产生合法标签）。
- 参数 `tag`：输出缓冲区，恰好 16 字节；失败时不被写入。
- 返回：密钥长度合法且参数可用时返回 true，否则 false。
- 说明：内部直接驱动 `Streaming`，所以"一次性 = 任意分片流式" 是结构上成立的，而不是靠两套代码互相对齐。
#### `AesCmac::TryComputeTruncated`（方法）

```cpp
static bool TryComputeTruncated(const Byte* key, SizeType keyLength, const void* message, SizeType messageLength, Byte* tag, SizeType tagLength) noexcept
```

计算任意长度截断的 CMAC 标签（AES-CMAC-96 等）。

- 参数 `key`：密钥起点； 必须为 16 / 24 / 32。
- 参数 `keyLength`：密钥字节数。
- 参数 `message`：消息起点； 为 0 时可为 nullptr。
- 参数 `messageLength`：消息字节数。
- 参数 `tag`：输出缓冲区，至少 字节；失败时不被写入。
- 参数 `tagLength`：需要的标签字节数，取值 1..16。
- 返回：参数全部合法时返回 true，否则 false。
- 说明：截断取的是完整 128 位标签的前缀（MSB 侧），这是 SP 800-38B 与 RFC 4493 对短标签的约定：先算完整 CMAC 再丢弃尾部，而不是改变 最后一块的处理。取 0 字节没有意义，按非法参数处理。
#### `AesCmac::Streaming`（类型）

```cpp
class Streaming final {
```

CMAC 的流式版本：适合网络包、文件分块等无法一次性给出完整消息的场景。

- 说明：使用顺序：构造时传入密钥 → 任意次 `Update` → `Final`。 状态机内部始终"扣留"最后一块不压缩。原因：CMAC 的最后一块要按 "消息总长度是否为 16 的整数倍"选择 K1 或 K2，而流式输入在读完之前 无法知道当前块是不是最后一块。扣留一块的代价只是 16 字节缓冲， 却让 Update 的边界处理完全与分片方式无关（自检里用 1/7/16/17/31 字节分片验证过结果一致）。 `Final` 不改变对象状态：它在栈上复制链值再终结， 因此可以重复调用得到相同标签，也可以在 Final 之后继续 Update （例如"先算前缀摘要，再补算后缀"）。 密钥长度非法（或密钥为空指针）时，构造函数无法报错，此对象进入 降级状态：`Final` 输出全零标签。全零是任何密钥都不可能 产生的 CMAC 值，因此这种失败是"显眼"的，而不是悄悄用一个错误的 密钥算出看似正常的标签。需要在运行期确定合法性时，先用 `IsSupportedKeyLength` 判断。 对象不持有堆内存，拷贝语义为隐式按值拷贝，可用于分叉计算。
#### `AesCmac::Streaming::Streaming`（方法）

```cpp
explicit Streaming(const Byte* key, SizeType keyLength) : cipher(key != nullptr ? key : ZeroKey(), IsSupportedKeyLength(keyLength) ? keyLength : MinimumKeySize) , subkey1
```

以给定密钥初始化：派生子密钥并清零链值。

- 参数 `key`：密钥起点；长度必须为 16 / 24 / 32 字节。
- 参数 `keyLength`：密钥字节数。
#### `AesCmac::Streaming::DeriveSubkeys`（方法）

```cpp
DeriveSubkeys()
```

函数 `DeriveSubkeys`：按参数完成对应操作。

- 返回：操作结果。
#### `AesCmac::Streaming::memset`（方法）

```cpp
std::memset(chain, 0, BlockSize)
```

函数 `memset`：按参数完成对应操作。

- 参数 `chain`：输入参数 `chain`。
- 参数 `arg2`：输入参数 `0`。
- 参数 `BlockSize`：输入参数 `BlockSize`。
- 返回：操作结果。
#### `AesCmac::Streaming::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

追加一段消息。

- 参数 `data`：消息字节起点； 为 0 时可为 nullptr。
- 参数 `length`：本段字节数。
- 说明：分片方式不影响结果：只有当缓冲区已满且后面还有数据时，才把这块 当作"非最后一块"压缩进链，因此结束时缓冲区里保存的正是候选的 最后一块（可能是空消息的 0 字节）。
#### `AesCmac::Streaming::Final`（方法）

```cpp
void Final(Byte tag[BlockSize]) const noexcept
```

终结并输出 16 字节标签；不改变对象状态，可重复调用。

- 参数 `tag`：输出缓冲区，恰好 16 字节。
- 说明：最后一块的选择规则（SP 800-38B §6.2 第 2.3/2.4 步）： 消息非空且长度为 16 的整数倍时补 K1，否则（含空消息）先做 0x80||0* 填充再补 K2。两步都会把"长度是否整块"编码进最后一块， 这正是 CMAC 相对裸 CBC-MAC 的域分离来源。
## ASL/Cryptography/Argon2.h

#### `Argon2Type`（类型）

```cpp
enum class Argon2Type : UInt32 {
```

Argon2 变体（数值与 RFC 9106 的 y 参数一致）。

#### `D`（枚举值）

```cpp
D = 0
```

数据相关寻址（最快，抗 GPU，但存在侧信道风险）。

#### `I`（枚举值）

```cpp
I = 1
```

数据无关寻址（抗侧信道，但抗 GPU 能力稍弱）。

#### `Id`（枚举值）

```cpp
Id = 2
```

混合模式（前两轮数据无关），口令哈希的推荐选择。

#### `Argon2Parameters`（类型）

```cpp
struct Argon2Parameters final {
```

Argon2 参数。

#### `Argon2Parameters::Type`（字段）

```cpp
Argon2Type Type = Argon2Type::Id
```

变体，默认 Argon2id。

#### `Argon2Parameters::MemoryKiB`（字段）

```cpp
UInt32 MemoryKiB = 65536
```

内存开销（KiB），至少为 8 * Parallelism。

#### `Argon2Parameters::Iterations`（字段）

```cpp
UInt32 Iterations = 3
```

迭代轮数，至少为 1。

#### `Argon2Parameters::Parallelism`（字段）

```cpp
UInt32 Parallelism = 4
```

并行度（lane 数），至少为 1。

#### `Argon2Parameters::TagLength`（字段）

```cpp
SizeType TagLength = 32
```

输出长度（字节），至少为 4。

#### `Argon2Parameters::Secret`（字段）

```cpp
const void* Secret = nullptr
```

可选密钥（pepper），可为空。

#### `Argon2Parameters::SecretLength`（字段）

```cpp
SizeType SecretLength
```

密钥长度。

#### `Argon2Parameters::AssociatedData`（字段）

```cpp
const void* AssociatedData = nullptr
```

可选关联数据，可为空。

#### `Argon2Parameters::AssociatedDataLength`（字段）

```cpp
SizeType AssociatedDataLength
```

关联数据长度。

#### `Argon2`（类型）

```cpp
class Argon2 final {
```

Argon2 实现。

#### `Argon2::Version`（字段）

```cpp
static constexpr UInt32 Version = 0x13
```

协议版本 0x13（19）。

#### `Argon2::BlockWords`（字段）

```cpp
static constexpr SizeType BlockWords = 128
```

每个内存块的 64 位字数。

#### `Argon2::BlockBytes`（字段）

```cpp
static constexpr SizeType BlockBytes = 1024
```

每个内存块的字节数。

#### `Argon2::MinTagLength`（字段）

```cpp
static constexpr SizeType MinTagLength = 4
```

最小输出长度。

#### `Argon2::MinSaltLength`（字段）

```cpp
static constexpr SizeType MinSaltLength = 8
```

最小盐长度。

#### `Argon2::Name`（方法）

```cpp
static const char* Name(Argon2Type type) noexcept
```

变体的规范名称（PHC 字符串里用）。

- 参数 `type`：变体。
- 返回：形如 `argon2id` 的字符串。
#### `Argon2::TryParseName`（方法）

```cpp
static bool TryParseName(const String& name, Argon2Type& type) noexcept
```

解析变体名称。

- 参数 `name`：名称，如 `argon2id`。
- 参数 `type`：输出。
- 返回：可识别时 true。
#### `Argon2::DeriveKey`（方法）

```cpp
static bool DeriveKey(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, const Argon2Parameters& parameters, Collections::List<Byte>& tag)
```

派生密钥 / 计算口令哈希。

- 参数 `password`：口令字节。
- 参数 `passwordLength`：口令长度，可为 0。
- 参数 `salt`：盐字节。
- 参数 `saltLength`：盐长度，至少 8。
- 参数 `parameters`：参数。
- 参数 `tag`：输出（长度等于 `TagLength`）。
- 返回：参数非法或内存分配失败时 false。
#### `Argon2::DeriveKey`（方法）

```cpp
static bool DeriveKey(const String& password, const String& salt, const Argon2Parameters& parameters, Collections::List<Byte>& tag)
```

派生密钥（字符串口令版本，按 UTF-8 字节处理）。

- 参数 `password`：口令。
- 参数 `salt`：盐。
- 参数 `parameters`：参数。
- 参数 `tag`：输出。
- 返回：参数非法时 false。
#### `Argon2::ToPhcString`（方法）

```cpp
static String ToPhcString(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, const Argon2Parameters& parameters)
```

生成 PHC 字符串（含参数、盐与哈希）。

- 参数 `password`：口令。
- 参数 `passwordLength`：口令长度。
- 参数 `salt`：盐，至少 8 字节。
- 参数 `saltLength`：盐长度。
- 参数 `parameters`：参数。
- 返回：形如 `$argon2id$v=19$m=65536,t=3,p=4$salt$hash`；失败返回空串。
#### `Argon2::TryParsePhcString`（方法）

```cpp
static bool TryParsePhcString(const String& text, Argon2Parameters& parameters, Collections::List<Byte>& salt, Collections::List<Byte>& hash)
```

解析 PHC 字符串。

- 参数 `text`：PHC 字符串。
- 参数 `parameters`：输出的参数（含 Type/Memory/Iterations/Parallelism/TagLength）。
- 参数 `salt`：输出的盐字节。
- 参数 `hash`：输出的哈希字节。
- 返回：格式合法时 true。
#### `Argon2::Verify`（方法）

```cpp
static bool Verify(const void* password, SizeType passwordLength, const String& phcString, bool* needsRehash = nullptr)
```

校验口令是否与 PHC 字符串匹配（恒定时间比较）。

- 参数 `password`：口令。
- 参数 `passwordLength`：口令长度。
- 参数 `phcString`：PHC 字符串。
- 参数 `needsRehash`：可选输出：参数是否弱于当前推荐值。
- 返回：匹配时 true；字符串非法或不匹配时 false。
#### `Argon2::Verify`（方法）

```cpp
static bool Verify(const String& password, const String& phcString, bool* needsRehash = nullptr)
```

校验口令是否与 PHC 字符串匹配（字符串版本）。

- 参数 `password`：口令。
- 参数 `phcString`：PHC 字符串。
- 参数 `needsRehash`：可选输出：参数是否偏弱。
- 返回：匹配时 true。
## ASL/Cryptography/Asn1.h

#### `TagClass`（类型）

```cpp
enum class TagClass : UInt8 {
```

类型 `TagClass`：职责与用法见下列公开成员。

#### `Universal`（枚举值）

```cpp
Universal = 0
```

枚举值 `Universal`。

#### `Application`（枚举值）

```cpp
Application = 1
```

枚举值 `Application`。

#### `ContextSpecific`（枚举值）

```cpp
ContextSpecific = 2
```

枚举值 `ContextSpecific`。

#### `Private`（枚举值）

```cpp
Private = 3
```

枚举值 `Private`。

#### `UniversalTag`（类型）

```cpp
enum class UniversalTag : UInt8 {
```

类型 `UniversalTag`：职责与用法见下列公开成员。

#### `EndOfContents`（枚举值）

```cpp
EndOfContents = 0
```

枚举值 `EndOfContents`。

#### `Boolean`（枚举值）

```cpp
Boolean = 1
```

枚举值 `Boolean`。

#### `Integer`（枚举值）

```cpp
Integer = 2
```

枚举值 `Integer`。

#### `BitString`（枚举值）

```cpp
BitString = 3
```

枚举值 `BitString`。

#### `OctetString`（枚举值）

```cpp
OctetString = 4
```

枚举值 `OctetString`。

#### `Null`（枚举值）

```cpp
Null = 5
```

枚举值 `Null`。

#### `ObjectIdentifier`（枚举值）

```cpp
ObjectIdentifier = 6
```

枚举值 `ObjectIdentifier`。

#### `ObjectDescriptor`（枚举值）

```cpp
ObjectDescriptor = 7
```

枚举值 `ObjectDescriptor`。

#### `External`（枚举值）

```cpp
External = 8
```

枚举值 `External`。

#### `Real`（枚举值）

```cpp
Real = 9
```

枚举值 `Real`。

#### `Enumerated`（枚举值）

```cpp
Enumerated = 10
```

枚举值 `Enumerated`。

#### `Utf8String`（枚举值）

```cpp
Utf8String = 12
```

枚举值 `Utf8String`。

#### `RelativeObjectIdentifier`（枚举值）

```cpp
RelativeObjectIdentifier = 13
```

枚举值 `RelativeObjectIdentifier`。

#### `Sequence`（枚举值）

```cpp
Sequence = 16
```

枚举值 `Sequence`。

#### `Set`（枚举值）

```cpp
Set = 17
```

枚举值 `Set`。

#### `NumericString`（枚举值）

```cpp
NumericString = 18
```

枚举值 `NumericString`。

#### `PrintableString`（枚举值）

```cpp
PrintableString = 19
```

枚举值 `PrintableString`。

#### `T61String`（枚举值）

```cpp
T61String = 20
```

枚举值 `T61String`。

#### `VideotexString`（枚举值）

```cpp
VideotexString = 21
```

枚举值 `VideotexString`。

#### `Ia5String`（枚举值）

```cpp
Ia5String = 22
```

枚举值 `Ia5String`。

#### `UtcTime`（枚举值）

```cpp
UtcTime = 23
```

枚举值 `UtcTime`。

#### `GeneralizedTime`（枚举值）

```cpp
GeneralizedTime = 24
```

枚举值 `GeneralizedTime`。

#### `GraphicString`（枚举值）

```cpp
GraphicString = 25
```

枚举值 `GraphicString`。

#### `VisibleString`（枚举值）

```cpp
VisibleString = 26
```

枚举值 `VisibleString`。

#### `GeneralString`（枚举值）

```cpp
GeneralString = 27
```

枚举值 `GeneralString`。

#### `UniversalString`（枚举值）

```cpp
UniversalString = 28
```

枚举值 `UniversalString`。

#### `BmpString`（枚举值）

```cpp
BmpString = 30
```

枚举值 `BmpString`。

#### `Asn1Exception`（类型）

```cpp
class Asn1Exception : public Runtime::FormatException {
```

类型 `Asn1Exception`：职责与用法见下列公开成员。

#### `Asn1Exception::Asn1Exception`（方法）

```cpp
Asn1Exception() noexcept : Runtime::FormatException(String("Invalid ASN.1 data"))
```

提供 `Asn1Exception` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Asn1Exception::Asn1Exception`（方法）

```cpp
explicit Asn1Exception(String text) noexcept : Runtime::FormatException(std::move(text))
```

提供 `Asn1Exception` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThrowAsn1`（方法）

```cpp
inline void ThrowAsn1(const char* message)
```

函数 `ThrowAsn1`：按参数完成对应操作。

- 参数 `message`：输入参数 `message`。
- 返回：操作结果。
#### `FromBigEndian`（方法）

```cpp
inline Mathematics::BigInt FromBigEndian(const Byte* data, SizeType length)
```

从输入构造或解析出 `FromBigEndian` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToTwosComplement`（方法）

```cpp
inline Collections::List<Byte> ToTwosComplement(const Mathematics::BigInt& value)
```

最短补码编码（大端）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader`（类型）

```cpp
class DerReader {
```

类型 `DerReader`：职责与用法见下列公开成员。

#### `DerReader::Header`（类型）

```cpp
struct Header {
```

类型 `Header`：职责与用法见下列公开成员。

#### `DerReader::Header::Class`（字段）

```cpp
TagClass Class = TagClass::Universal
```

保存 `Class` 的状态；类型与取值范围见声明。

#### `DerReader::Header::Constructed`（字段）

```cpp
bool Constructed = false
```

保存 `Constructed` 的状态；类型与取值范围见声明。

#### `DerReader::Header::TagNumber`（字段）

```cpp
UInt32 TagNumber
```

保存 `TagNumber` 的状态；类型与取值范围见声明。

#### `DerReader::Header::HeaderSize`（字段）

```cpp
SizeType HeaderSize
```

保存 `HeaderSize` 的状态；类型与取值范围见声明。

#### `DerReader::Header::ContentLength`（字段）

```cpp
SizeType ContentLength
```

保存 `ContentLength` 的状态；类型与取值范围见声明。

#### `DerReader::Header::TotalSize`（方法）

```cpp
SizeType TotalSize() const noexcept
```

提供 `TotalSize` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DerReader::DerReader`（方法）

```cpp
DerReader()
```

提供 `DerReader` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::DerReader`（方法）

```cpp
DerReader(const Byte* data, SizeType length) noexcept : dataPointer(data) , totalSize(data == nullptr ? 0 : length)
```

提供 `DerReader` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::DerReader`（方法）

```cpp
explicit DerReader(const Collections::List<Byte>& data) noexcept : DerReader(data.Data(), data.Count())
```

提供 `DerReader` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::HasData`（方法）

```cpp
bool HasData() const noexcept
```

判断当前对象是否具有 `HasData` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DerReader::Remaining`（方法）

```cpp
SizeType Remaining() const noexcept
```

提供 `Remaining` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::Position`（方法）

```cpp
SizeType Position() const noexcept
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::Peek`（方法）

```cpp
Header Peek() const
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `DerReader::ReadHeader`（方法）

```cpp
Header ReadHeader()
```

执行 `ReadHeader` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadBoolean`（方法）

```cpp
bool ReadBoolean()
```

执行 `ReadBoolean` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadInteger`（方法）

```cpp
Mathematics::BigInt ReadInteger()
```

执行 `ReadInteger` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadIntegerBytes`（方法）

```cpp
Collections::List<Byte> ReadIntegerBytes()
```

原始补码字节（用于序列号等需要原样展示的场景）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadObjectIdentifier`（方法）

```cpp
String ReadObjectIdentifier()
```

执行 `ReadObjectIdentifier` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadOctetString`（方法）

```cpp
Collections::List<Byte> ReadOctetString()
```

执行 `ReadOctetString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadBitString`（方法）

```cpp
Collections::List<Byte> ReadBitString()
```

去掉未使用位数后的比特串内容

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadBitStringUnusedBits`（方法）

```cpp
Byte ReadBitStringUnusedBits()
```

执行 `ReadBitStringUnusedBits` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadCharacterString`（方法）

```cpp
String ReadCharacterString()
```

字符串：UTF8String / PrintableString / IA5String / VisibleString / T61String

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadTimeString`（方法）

```cpp
String ReadTimeString()
```

UTCTime / GeneralizedTime → ISO 8601（"YYYY-MM-DDTHH:MM:SSZ"）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadNull`（方法）

```cpp
void ReadNull()
```

执行 `ReadNull` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadSequence`（方法）

```cpp
DerReader ReadSequence()
```

执行 `ReadSequence` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadSet`（方法）

```cpp
DerReader ReadSet()
```

执行 `ReadSet` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadContextSpecific`（方法）

```cpp
DerReader ReadContextSpecific(UInt32 tagNumber, bool* constructed = nullptr)
```

上下文标签：[n] EXPLICIT 或隐式原始内容

- 参数 `tagNumber`：其类型与用途由方法签名决定。
- 参数 `constructed`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadEncodedValue`（方法）

```cpp
Collections::List<Byte> ReadEncodedValue()
```

完整 TLV 的原始字节

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::Skip`（方法）

```cpp
void Skip()
```

提供 `Skip` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerReader::ReadRemaining`（方法）

```cpp
Collections::List<Byte> ReadRemaining()
```

剩余内容的原始视图（不做标签检查）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter`（类型）

```cpp
class DerWriter {
```

类型 `DerWriter`：职责与用法见下列公开成员。

#### `DerWriter::BodyWriter`（别名）

```cpp
using BodyWriter = Delegate<void(DerWriter&)>
```

别名 `BodyWriter`：等价于声明中的目标类型。

#### `DerWriter::DerWriter`（方法）

```cpp
DerWriter()
```

提供 `DerWriter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::Bytes`（方法）

```cpp
const Collections::List<Byte>& Bytes() const noexcept
```

提供 `Bytes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `DerWriter::Encode`（方法）

```cpp
Collections::List<Byte> Encode() const
```

提供 `Encode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteNull`（方法）

```cpp
void WriteNull()
```

执行 `WriteNull` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteBoolean`（方法）

```cpp
void WriteBoolean(bool value)
```

执行 `WriteBoolean` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteInteger`（方法）

```cpp
void WriteInteger(const Mathematics::BigInt& value)
```

执行 `WriteInteger` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteInteger`（方法）

```cpp
void WriteInteger(Int64 value)
```

执行 `WriteInteger` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteOctetString`（方法）

```cpp
void WriteOctetString(const Byte* data, SizeType length)
```

执行 `WriteOctetString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteOctetString`（方法）

```cpp
void WriteOctetString(const Collections::List<Byte>& data)
```

执行 `WriteOctetString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteBitString`（方法）

```cpp
void WriteBitString(const Byte* data, SizeType length, Byte unusedBits = 0)
```

执行 `WriteBitString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `unusedBits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteBitString`（方法）

```cpp
void WriteBitString(const Collections::List<Byte>& data, Byte unusedBits = 0)
```

执行 `WriteBitString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `unusedBits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteObjectIdentifier`（方法）

```cpp
void WriteObjectIdentifier(const String& oid)
```

执行 `WriteObjectIdentifier` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `oid`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteUtf8String`（方法）

```cpp
void WriteUtf8String(const String& text)
```

执行 `WriteUtf8String` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteUtcTime`（方法）

```cpp
void WriteUtcTime(const String& isoTime)
```

ISO 8601（"2024-01-01T00:00:00Z"）-> UTCTime（"240101000000Z"）

- 参数 `isoTime`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteGeneralizedTime`（方法）

```cpp
void WriteGeneralizedTime(const String& isoTime)
```

ISO 8601 -> GeneralizedTime（"20240101000000Z"）

- 参数 `isoTime`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WritePrintableString`（方法）

```cpp
void WritePrintableString(const String& text)
```

执行 `WritePrintableString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteSequence`（方法）

```cpp
void WriteSequence(const BodyWriter& body)
```

执行 `WriteSequence` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteSet`（方法）

```cpp
void WriteSet(const BodyWriter& body)
```

执行 `WriteSet` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteContextSpecific`（方法）

```cpp
void WriteContextSpecific(UInt32 tagNumber, bool constructed, const BodyWriter& body)
```

执行 `WriteContextSpecific` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `tagNumber`：其类型与用途由方法签名决定。
- 参数 `constructed`：其类型与用途由方法签名决定。
- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DerWriter::WriteEncodedValue`（方法）

```cpp
void WriteEncodedValue(const Collections::List<Byte>& encoded)
```

直接写入一段已经编码好的 TLV

- 参数 `encoded`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Cryptography/Base32Crockford.h

#### `Base32Crockford`（类型）

```cpp
class Base32Crockford final {
```

Crockford Base32 编解码器。

#### `Base32Crockford::Base32Crockford`（方法）

```cpp
Base32Crockford()
```

静态类，禁止实例化。

#### `Base32Crockford::Alphabet`（方法）

```cpp
static const char* Alphabet() noexcept
```

字母表。

- 返回：32 字符表指针。
#### `Base32Crockford::Encode`（方法）

```cpp
static String Encode(const UInt8* data, SizeType length)
```

编码字节串为 Crockford Base32（无填充）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：编码文本；空输入返回空串。
#### `Base32Crockford::Decode`（方法）

```cpp
static bool Decode(StringView text, Collections::List<UInt8>& output)
```

解码 Crockford Base32。

- 参数 `text`：输入文本（忽略连字符与大小写）。
- 参数 `output`：输出字节列表（失败时清空）。
- 返回：字符合法返回 true。
#### `Base32Crockford::ValueOf`（方法）

```cpp
static int ValueOf(char ch) noexcept
```

字符转 5 位数值（I/L→1，O→0，大小写不敏感）。

- 参数 `ch`：输入字符。
- 返回：0-31 或 -1。
## ASL/Cryptography/Base32Kernels.h

#### `Base32Kernels`（类型）

```cpp
class Base32Kernels final {
```

RFC 4648 Base32 编解码内核工具。

#### `Base32Kernels::Base32Kernels`（方法）

```cpp
Base32Kernels()
```

静态类，禁止实例化。

#### `Base32Kernels::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(SizeType length, bool padded = true) noexcept
```

计算 Base32 编码长度。

- 参数 `length`：输入字节数。
- 参数 `padded`：是否含 '=' 填充。
- 返回：输出字符数。
#### `Base32Kernels::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* data, SizeType length, char* output, SizeType capacity, bool padded = true) noexcept
```

Base32 编码。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `output`：输出缓冲区（不写结尾零）。
- 参数 `capacity`：输出容量。
- 参数 `padded`：是否补齐 '='。
- 返回：写入字符数；容量不足返回 0。
#### `Base32Kernels::Decode`（方法）

```cpp
static bool Decode(const char* text, SizeType length, UInt8* output, SizeType capacity, SizeType& written) noexcept
```

Base32 解码（大小写不敏感，支持填充）。

- 参数 `text`：编码文本。
- 参数 `length`：字符数。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：输出容量。
- 参数 `written`：输出字节数（失败清零）。
- 返回：合法且容量足够返回 true。
#### `Base32Kernels::IsBase32Char`（方法）

```cpp
static bool IsBase32Char(char ch) noexcept
```

判断字符是否为 Base32 字母表字符（含填充）。

- 参数 `ch`：字符。
- 返回：合法返回 true。
#### `Base32Kernels::Validate`（方法）

```cpp
static bool Validate(const char* text, SizeType length) noexcept
```

校验 Base32 文本格式与填充。

- 参数 `text`：输入文本。
- 参数 `length`：字符数。
- 返回：合法返回 true。
#### `Base32Kernels::Mix64`（方法）

```cpp
static UInt64 Mix64(UInt64 value) noexcept
```

Murmur3 64 位雪崩混合（无分支、无随机访问）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `Base32Kernels::Mix32`（方法）

```cpp
static UInt64 Mix32(UInt32 value) noexcept
```

32 位整数扩位混合（低位分辨率友好）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `Base32Kernels::CombineHash`（方法）

```cpp
static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
```

顺序敏感哈希组合（黄金比例混合）。

- 参数 `seed`：已有哈希。
- 参数 `value`：待混入的值。
- 返回：组合后的哈希。
#### `Base32Kernels::HashBytesLite`（方法）

```cpp
static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
```

短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：可选种子。
- 返回：64 位指纹；空输入返回种子混合值。
#### `Base32Kernels::HashStringLite`（方法）

```cpp
static UInt64 HashStringLite(const char* text) noexcept
```

以空字符结尾字符串的快速指纹。

- 参数 `text`：输入 C 字符串，可为 nullptr。
- 返回：64 位指纹。
## ASL/Cryptography/Base45.h

#### `Base45`（类型）

```cpp
class Base45 final {
```

Base45 编解码（RFC 9285）。

#### `Base45::Base45`（方法）

```cpp
Base45()
```

禁用实例化，编码解码都是静态函数。

#### `Base45::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length)
```

编码字节序列。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 返回：Base45 文本。
#### `Base45::Encode`（方法）

```cpp
static String Encode(const Collections::List<Byte>& data)
```

编码字节列表。

- 参数 `data`：数据列表。
- 返回：Base45 文本。
#### `Base45::Decode`（方法）

```cpp
static bool Decode(const StringView& text, Collections::List<Byte>& output)
```

解码 Base45 文本。

- 参数 `text`：编码文本。
- 参数 `output`：输出字节；失败时不修改。
- 返回：长度非法 / 字符越界时 false。
## ASL/Cryptography/Base58CheckLite.h

#### `Base58CheckLite`（类型）

```cpp
class Base58CheckLite final {
```

Base58 编解码与校验工具。

#### `Base58CheckLite::Base58CheckLite`（方法）

```cpp
Base58CheckLite()
```

静态类，禁止实例化。

#### `Base58CheckLite::DigitValue`（方法）

```cpp
static int DigitValue(char ch) noexcept
```

Base58 字符值。

- 参数 `ch`：输入字符。
- 返回：0..57，非法返回 -1。
#### `Base58CheckLite::Checksum32`（方法）

```cpp
static UInt32 Checksum32(const UInt8* data, SizeType length) noexcept
```

FNV-1a 32 位校验和。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：校验和。
#### `Base58CheckLite::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* data, SizeType length, String& output)
```

把字节编码为 Base58 文本。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `Base58CheckLite::Decode`（方法）

```cpp
static bool Decode(StringView text, UInt8* output, SizeType capacity, SizeType& written)
```

解码 Base58 文本为字节。

- 参数 `text`：输入文本。
- 参数 `output`：输出数组。
- 参数 `capacity`：容量。
- 参数 `written`：输出字节数。
- 返回：合法且容量足够返回 true。
## ASL/Cryptography/Base64StreamKernels.h

#### `Base64StreamKernels`（类型）

```cpp
class Base64StreamKernels final {
```

分块 Base64 流式编解码内核内核。

#### `Base64StreamKernels::Base64StreamKernels`（方法）

```cpp
Base64StreamKernels()
```

静态类，禁止实例化。

#### `Base64StreamKernels::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(SizeType byteCount) noexcept
```

计算编码后字符数（含填充）。

- 参数 `byteCount`：输入字节数。
- 返回：输出字符数。
#### `Base64StreamKernels::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* input, SizeType length, char* output) noexcept
```

按 3 字节分组编码为标准 Base64。

- 参数 `input`：输入字节。
- 参数 `length`：字节数。
- 参数 `output`：输出缓冲。
- 返回：输出字符数。
#### `Base64StreamKernels::DecodeChar`（方法）

```cpp
static int DecodeChar(char ch) noexcept
```

将 Base64 字符映射到 0..63。

- 参数 `ch`：输入字符。
- 返回：映射值，非法返回 -1。
#### `Base64StreamKernels::Decode`（方法）

```cpp
static SizeType Decode(const char* text, SizeType length, UInt8* output, SizeType& written) noexcept
```

解码标准 Base64 文本。

- 参数 `text`：输入文本。
- 参数 `length`：字符数。
- 参数 `output`：输出缓冲。
- 参数 `written`：输出字节数。
- 返回：消耗字符数，非法返回 0。
#### `Base64StreamKernels::ExtractBits`（方法）

```cpp
static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
```

从 64 位字中提取任意位段；width 为 0 返回 0。

- 参数 `value`：源字。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：提取的位段值。
#### `Base64StreamKernels::InsertBits`（方法）

```cpp
static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
```

把位段写入目标字的指定位置（先清零再写入）。

- 参数 `target`：目标字。
- 参数 `field`：待写入位段。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：更新后的字。
#### `Base64StreamKernels::BitLength`（方法）

```cpp
static SizeType BitLength(UInt64 value) noexcept
```

整数最高置位位置加一（0 返回 0）。

- 参数 `value`：输入无符号整数。
- 返回：有效二进制位数。
#### `Base64StreamKernels::RoundUpPow2`（方法）

```cpp
static UInt64 RoundUpPow2(UInt64 value) noexcept
```

向上取整到 2 的幂（不超过 2 的 63 次方）。

- 参数 `value`：输入整数。
- 返回：不小于输入的最小 2 的幂。
#### `Base64StreamKernels::AlignDown`（方法）

```cpp
static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
```

按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。

- 参数 `value`：输入值。
- 参数 `alignment`：对齐粒度。
- 返回：对齐后的值。
## ASL/Cryptography/Blake2.h

#### `Blake2b`（类型）

```cpp
class Blake2b final {
```

BLAKE2b 哈希（RFC 7693）。

#### `Blake2b::MaxDigestSize`（字段）

```cpp
static constexpr SizeType MaxDigestSize = 64
```

最大摘要长度（字节）。

#### `Blake2b::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 128
```

压缩函数的分组长度（字节）。

#### `Blake2b::MaxKeySize`（字段）

```cpp
static constexpr SizeType MaxKeySize = 64
```

最大密钥长度（字节）。

#### `Blake2b::Blake2b`（方法）

```cpp
Blake2b() noexcept
```

构造 64 字节摘要、无密钥的哈希器。

#### `Blake2b::Blake2b`（方法）

```cpp
explicit Blake2b(SizeType length) noexcept
```

构造指定摘要长度的哈希器。

- 参数 `length`：摘要长度，1..64；越界按 64 处理。
#### `Blake2b::Blake2b`（方法）

```cpp
Blake2b(SizeType length, const void* key, SizeType keyLength) noexcept
```

构造带密钥的哈希器（MAC 用法）。

- 参数 `length`：摘要长度，1..64。
- 参数 `key`：密钥；为空表示无密钥。
- 参数 `keyLength`：密钥长度，最多 64 字节。
#### `Blake2b::DigestLength`（方法）

```cpp
SizeType DigestLength() const noexcept
```

当前摘要长度。

- 返回：字节数。
#### `Blake2b::Reset`（方法）

```cpp
void Reset() noexcept
```

复位为 64 字节、无密钥状态。

#### `Blake2b::Reset`（方法）

```cpp
void Reset(SizeType length) noexcept
```

复位为指定摘要长度、无密钥状态。

- 参数 `length`：摘要长度，1..64。
#### `Blake2b::Reset`（方法）

```cpp
void Reset(SizeType length, const void* key, SizeType keyLength) noexcept
```

复位并可选设置密钥。

- 参数 `length`：摘要长度，1..64；越界按 64 处理。
- 参数 `key`：密钥；为空表示无密钥。
- 参数 `keyLength`：密钥长度，超过 64 会被截断为 64。
#### `Blake2b::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

追加数据。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
#### `Blake2b::Final`（方法）

```cpp
void Final(Byte* output) noexcept
```

结束并输出摘要。

- 参数 `output`：输出缓冲，至少 `DigestLength()` 字节。
#### `Blake2b::Final`（方法）

```cpp
Collections::List<Byte> Final()
```

结束并返回摘要。

- 返回：长度等于 `DigestLength()` 的字节列表。
#### `Blake2b::HashData`（方法）

```cpp
static Collections::List<Byte> HashData(const void* data, SizeType length, SizeType digestLength = MaxDigestSize)
```

一次性计算摘要。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 参数 `digestLength`：摘要长度，1..64。
- 返回：摘要。
#### `Blake2b::HashData`（方法）

```cpp
static Collections::List<Byte> HashData(const void* data, SizeType length, const void* key, SizeType keyLength, SizeType digestLength = MaxDigestSize)
```

一次性计算带密钥的摘要（MAC）。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 参数 `key`：密钥。
- 参数 `keyLength`：密钥长度。
- 参数 `digestLength`：摘要长度，1..64。
- 返回：摘要。
## ASL/Cryptography/Blake3.h

#### `Blake3`（类型）

```cpp
class Blake3 {
```

BLAKE3（三种模式 + 可扩展输出）。

#### `Blake3::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 64
```

压缩函数块长度（字节）。

#### `Blake3::ChunkSize`（字段）

```cpp
static constexpr SizeType ChunkSize = 1024
```

chunk 长度（字节）。

#### `Blake3::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = 32
```

默认摘要字节数。

#### `Blake3::Blake3`（方法）

```cpp
Blake3() noexcept
```

构造：无密钥模式。

#### `Blake3::Blake3`（方法）

```cpp
explicit Blake3(const Byte keyBytes[32]) noexcept
```

构造：KeyedHash 模式。

- 参数 `keyBytes`：32 字节密钥。
#### `Blake3::Reset`（方法）

```cpp
void Reset() noexcept
```

重置为无密钥模式。

#### `Blake3::ResetKeyed`（方法）

```cpp
void ResetKeyed(const Byte keyBytes[32]) noexcept
```

重置为 KeyedHash 模式。

- 参数 `keyBytes`：32 字节密钥。
#### `Blake3::ResetDeriveKey`（方法）

```cpp
void ResetDeriveKey(const StringView& context)
```

重置为 DeriveKey 模式：key = BLAKE3-256(context)， 模式标志为 DeriveKeyMaterial。

- 参数 `context`：应用上下文串。
#### `Blake3::Update`（方法）

```cpp
void Update(const void* data, SizeType length)
```

追加消息字节。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
#### `Blake3::Final`（方法）

```cpp
void Final(Byte* digest, SizeType outputLength = DigestSize)
```

输出摘要（XOF，任意长度）。与官方 finalize_seek 一致： 把当前 chunk 的"输出描述符"与 CV 栈折叠成根描述符， 再以 (inputCv, block, blockLen, counter+i, flags|ROOT) 迭代压缩。

- 参数 `digest`：输出缓冲。
- 参数 `outputLength`：需要的字节数。
#### `Blake3::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* data, SizeType length, SizeType outputLength = DigestSize)
```

一次性计算（无密钥模式）。

- 参数 `data`：数据。
- 参数 `length`：字节数。
- 参数 `outputLength`：输出长度。
- 返回：摘要字节。
#### `Blake3::ComputeKeyed`（方法）

```cpp
static Collections::List<Byte> ComputeKeyed(const Byte keyBytes[32], const void* data, SizeType length, SizeType outputLength = DigestSize)
```

一次性 KeyedHash。

- 参数 `keyBytes`：32 字节密钥。
- 参数 `data`：数据。
- 参数 `length`：字节数。
- 参数 `outputLength`：输出长度。
- 返回：摘要字节。
#### `Blake3::DeriveKey`（方法）

```cpp
static Collections::List<Byte> DeriveKey(const StringView& context, const void* material, SizeType materialLength, SizeType outputLength = 32)
```

一次性 DeriveKey。

- 参数 `context`：上下文串。
- 参数 `material`：输入材料。
- 参数 `materialLength`：材料字节数。
- 参数 `outputLength`：输出长度。
- 返回：派生密钥。
#### `Blake3::ComputeHex`（方法）

```cpp
static String ComputeHex(const void* data, SizeType length)
```

一次性计算并转十六进制。

- 参数 `data`：数据。
- 参数 `length`：字节数。
- 返回：64 个十六进制字符（32 字节）。
## ASL/Cryptography/ChaCha20Poly1305.h

#### `ChaCha20Poly1305`（类型）

```cpp
class ChaCha20Poly1305 {
```

AEAD_CHACHA20_POLY1305（RFC 8439）

#### `ChaCha20Poly1305::KeySize`（字段）

```cpp
static constexpr SizeType KeySize = 32
```

保存 `KeySize` 的状态；类型与取值范围见声明。

#### `ChaCha20Poly1305::NonceSize`（字段）

```cpp
static constexpr SizeType NonceSize = 12
```

保存 `NonceSize` 的状态；类型与取值范围见声明。

#### `ChaCha20Poly1305::TagSize`（字段）

```cpp
static constexpr SizeType TagSize = 16
```

保存 `TagSize` 的状态；类型与取值范围见声明。

#### `ChaCha20Poly1305::ChaCha20Poly1305`（方法）

```cpp
explicit ChaCha20Poly1305(const Byte keyBytes[KeySize]) noexcept
```

构造 `ChaCha20Poly1305`：按参数初始化实例。

- 参数 `keyBytes`：输入参数 `keyBytes`。
#### `ChaCha20Poly1305::Encrypt`（方法）

```cpp
void Encrypt(const void* plaintext, SizeType length, const Byte nonce[NonceSize], const void* aad, SizeType aadLength, Byte* ciphertext, Byte tag[TagSize]) const noexcept
```

函数 `Encrypt`：按参数完成对应操作。

- 参数 `plaintext`：输入参数 `plaintext`。
- 参数 `length`：输入参数 `length`。
- 参数 `nonce`：输入参数 `nonce`。
- 参数 `aad`：输入参数 `aad`。
- 参数 `aadLength`：输入参数 `aadLength`。
- 参数 `ciphertext`：输入参数 `ciphertext`。
- 参数 `tag`：输入参数 `tag`。
- 返回：操作结果。
#### `ChaCha20Poly1305::Decrypt`（方法）

```cpp
bool Decrypt(const void* ciphertext, SizeType length, const Byte nonce[NonceSize], const void* aad, SizeType aadLength, const Byte tag[TagSize], Byte* plaintext) const noexcept
```

校验失败返回 false，且不写出任何明文

#### `ChaCha20Poly1305::Encrypt`（方法）

```cpp
Collections::List<Byte> Encrypt(const void* plaintext, SizeType length, const Byte nonce[NonceSize], const void* aad, SizeType aadLength) const
```

便捷重载：返回 ciphertext||tag（与常见 AEAD API 习惯一致）

#### `Cryptography::ChaCha20Poly1305`（别名）

```cpp
using Cryptography::ChaCha20Poly1305
```

别名 `Cryptography::ChaCha20Poly1305`：等价于声明中的目标类型。

#### `Cryptography::Poly1305`（别名）

```cpp
using Cryptography::Poly1305
```

别名 `Cryptography::Poly1305`：等价于声明中的目标类型。

## ASL/Cryptography/ConstantTime.h

#### `ConstantTime`（类型）

```cpp
class ConstantTime final {
```

常量时间原语工具类，全部为静态函数。

- 说明：不可实例化；所有函数均为 `noexcept`。
#### `ConstantTime::ConstantTime`（方法）

```cpp
ConstantTime()
```

禁用实例化，所有操作都是静态函数。

#### `ConstantTime::Equals`（方法）

```cpp
static bool Equals(StringView left, StringView right) noexcept
```

常量时间比较两个字符串视图的内容与长度。

- 参数 `left`：左视图；允许为空视图（内部 Data() 可为 nullptr）。
- 参数 `right`：右视图；允许为空视图。
- 返回：仅当长度相同且逐字节内容一致时为 true。
- 说明：循环上界固定为 max(left.Length(), right.Length())：长度不同也照常走满整个区间， 越界一侧读位置 0 并用掩码清成 0（即与 0 配对），不因发现差异而提前退出。 差异用 `UInt32` 累加 OR，任一字节不同都会置位且不会被后续字节清除。 长度是否相等只在循环之后参与一次合并判定，避免通过提前返回泄露长度信息。
#### `ConstantTime::Equals`（方法）

```cpp
static bool Equals(const Byte* left, const Byte* right, SizeType count) noexcept
```

常量时间比较 count 个字节。

- 参数 `left`：左缓冲；count == 0 时可为 nullptr。
- 参数 `right`：右缓冲；count == 0 时可为 nullptr。
- 参数 `count`：比较的字节数。
- 返回：仅当全部 count 个字节一致时为 true。
- 说明：无符号累加 OR 汇总差异，遇差异不早退；循环次数只由 count 决定。
#### `ConstantTime::Select`（方法）

```cpp
static UInt32 Select(UInt32 conditionNonZero, UInt32 a, UInt32 b) noexcept
```

无分支选择：条件非零返回 a，条件为零返回 b。

- 参数 `conditionNonZero`：任意 UInt32 条件值，非 0 视为真。
- 参数 `a`：条件非 0 时选中的值。
- 参数 `b`：条件为 0 时选中的值。
- 返回：a 或 b，取决于条件是否为 0。
- 说明：先把任意非零条件归一化为 1，再取 0u - 1 得到全 1 掩码，全程无分支。
#### `ConstantTime::SelectByte`（方法）

```cpp
static Byte SelectByte(UInt32 conditionNonZero, Byte a, Byte b) noexcept
```

无分支选择单字节：条件非零返回 a，条件为零返回 b。

- 参数 `conditionNonZero`：任意 UInt32 条件值，非 0 视为真。
- 参数 `a`：条件非 0 时选中的字节。
- 参数 `b`：条件为 0 时选中的字节。
- 返回：a 或 b，取决于条件是否为 0。
- 说明：复用 `Select` 的掩码逻辑，运算在 UInt32 上完成后收窄为 Byte。
#### `ConstantTime::Xor`（方法）

```cpp
static void Xor(Byte* destination, const Byte* left, const Byte* right, SizeType count) noexcept
```

逐字节异或：destination[i] = left[i] ^ right[i]。

- 参数 `destination`：目的缓冲；可与 left 或 right 相同（原地）。
- 参数 `left`：左源缓冲。
- 参数 `right`：右源缓冲。
- 参数 `count`：异或的字节数；为 0 时三个指针均可为 nullptr。
- 说明：每个字节先完整读出两个源再写目的，故原地与分离缓冲都安全；count == 0 时不解引用。
#### `ConstantTime::IsZero`（方法）

```cpp
static bool IsZero(const UInt8* data, SizeType length) noexcept
```

常量时间判断字节缓冲是否全部为 0。

- 参数 `data`：字节数组；length 为 0 时可为空。
- 参数 `length`：字节数。
- 返回：全部为 0 返回 true（空缓冲返回 true）。
#### `ConstantTime::XorInto`（方法）

```cpp
static void XorInto(UInt8* dst, const UInt8* src, SizeType length) noexcept
```

原地异或：dst[i] ^= src[i]。

- 参数 `dst`：目标可写缓冲。
- 参数 `src`：源字节数组。
- 参数 `length`：字节数。
#### `ConstantTime::SelectBytes`（方法）

```cpp
static void SelectBytes(UInt8* dst, const UInt8* first, const UInt8* second, SizeType length, bool pickSecond) noexcept
```

无分支按布尔开关从两个等长数组选择字节写入目标。

- 参数 `dst`：目标缓冲。
- 参数 `first`：pickSecond 为 false 时选取的数组。
- 参数 `second`：pickSecond 为 true 时选取的数组。
- 参数 `length`：字节数。
- 参数 `pickSecond`：选择开关。
#### `ConstantTime::Zeroize`（方法）

```cpp
static void Zeroize(void* buffer, SizeType length) noexcept
```

使用 volatile 写入把缓冲清零，避免被优化器消除。

- 参数 `buffer`：目标缓冲。
- 参数 `length`：字节数。
#### `ConstantTime::SimdCountByte`（方法）

```cpp
static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：命中字节数。
#### `ConstantTime::SimdIndexOfByte`（方法）

```cpp
static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：首次下标；未找到返回 InvalidIndex。
#### `ConstantTime::SimdCountEq`（方法）

```cpp
static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

统计两个字节数组相同位置相等的个数（SSE2 并行比较）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：相等位置的个数。
#### `ConstantTime::SimdEqual`（方法）

```cpp
static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：全部相等返回 true。
#### `ConstantTime::SimdXorFold`（方法）

```cpp
static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
```

按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：折叠得到的 64 位摘要。
## ASL/Cryptography/Crc.h

#### `Crc`（类型）

```cpp
class Crc final {
```

参数化 CRC 计算器（CRC-8/16/32/64）。

- 说明：参数语义与 CRC RevEng 目录一致：poly 用正常式（MSB-first）表示， 例如 CRC-32 的 0x04C11DB7、CRC-32C 的 0x1EDC6F41，而不是它们反射后 的 0xEDB88320 / 0x82F63B78。反射由 ReflectIn / ReflectOut 表达。
#### `Crc::Parameters`（类型）

```cpp
struct Parameters final {
```

CRC 算法参数（对应 CRC RevEng 目录的六元组）。

#### `Crc::Parameters::Width`（字段）

```cpp
UInt8 Width
```

寄存器宽度，仅支持 8 / 16 / 32 / 64。

#### `Crc::Parameters::Polynomial`（字段）

```cpp
UInt64 Polynomial
```

生成多项式，正常式（MSB-first），不含最高位的 x^width 项。

- 说明：正常式是「显式写了 x^16 项」的写法，例如 CRC-16/ARC 写作 0x8005 表示 x^16 + x^15 + x^2 + 1；反射式 0xA001 不作为输入。
#### `Crc::Parameters::InitialValue`（字段）

```cpp
UInt64 InitialValue
```

寄存器初值。

#### `Crc::Parameters::XorOut`（字段）

```cpp
UInt64 XorOut
```

输出异或掩码。

#### `Crc::Parameters::ReflectIn`（字段）

```cpp
bool ReflectIn
```

true 表示每个输入字节先按位反转（refin）。

#### `Crc::Parameters::ReflectOut`（字段）

```cpp
bool ReflectOut
```

true 表示输出前把 width 位寄存器整体反转（refout）。

#### `Crc::Crc`（方法）

```cpp
Crc()
```

禁用实例化：全部能力都是静态函数或嵌套的 Streaming。

#### `Crc::Compute`（方法）

```cpp
static UInt64 Compute(const Parameters& p, const void* data, SizeType length)
```

对一段连续内存计算 CRC。

- 参数 `p`：算法参数。
- 参数 `data`：数据起点；length 为 0 时可为 nullptr。
- 参数 `length`：数据字节数。
- 返回：width 位有效、高位为 0 的校验值。
- 说明：这里故意没有标 noexcept：Width 非法时必须抛异常把问题暴露出来。 若标了 noexcept，抛出会直接 std::terminate，调用方连参数名都看不到， 反而比明确声明「可能抛」更难排查。
- 异常 `Runtime::ArgumentOutOfRangeException`：Width 不是 8/16/32/64。
#### `Crc::Streaming`（类型）

```cpp
class Streaming final {
```

流式 CRC：可把任意多个分片依次喂进来。

- 说明：语义与「把所有分片拼起来再算一次」完全等价；表在构造时按参数 生成一次，之后每次 Update 只做查表，不重复付建表代价。 对象自身不持有任何共享状态，可以在线程间传递（不要并发调用）。
#### `Crc::Streaming::Streaming`（方法）

```cpp
explicit Streaming(const Parameters& p) : parameters_(p), register_(0)
```

按参数初始化寄存器并生成查找表。

- 参数 `p`：算法参数。
- 说明：同 Compute：为了能抛异常，这里不标 noexcept。
- 异常 `Runtime::ArgumentOutOfRangeException`：Width 不是 8/16/32/64。
#### `Crc::Streaming::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

追加一段数据。

- 参数 `data`：数据起点；length 为 0 时可为 nullptr。
- 参数 `length`：数据字节数。
#### `Crc::Streaming::Final`（方法）

```cpp
UInt64 Final() const noexcept
```

取得当前校验值。

- 返回：width 位有效、高位为 0 的校验值。
- 说明：纯函数：不改变内部寄存器，可以在任意时刻反复调用（例如边收边 比对），之后继续 Update 仍从同一状态往后推进。
#### `Crc::Crc32IsoHdlc`（方法）

```cpp
static Parameters Crc32IsoHdlc() noexcept
```

CRC-32/ISO-HDLC：以太网 FCS、ZIP、gzip、PNG。

- 返回：width=32 poly=0x04C11DB7 init=0xFFFFFFFF refin=true refout=true xorout=0xFFFFFFFF check=0xCBF43926。
#### `Crc::Crc32c`（方法）

```cpp
static Parameters Crc32c() noexcept
```

CRC-32C（Castagnoli）：iSCSI、ext4、Btrfs、SSE4.2 crc32 指令。

- 返回：width=32 poly=0x1EDC6F41 init=0xFFFFFFFF refin=true refout=true xorout=0xFFFFFFFF check=0xE3069283。
#### `Crc::Crc16Arc`（方法）

```cpp
static Parameters Crc16Arc() noexcept
```

CRC-16/ARC（IBM）：老式磁盘控制器与大量工控协议。

- 返回：width=16 poly=0x8005 init=0x0000 refin=true refout=true xorout=0x0000 check=0xBB3D。
#### `Crc::Crc16CcittFalse`（方法）

```cpp
static Parameters Crc16CcittFalse() noexcept
```

CRC-16/CCITT-FALSE：X.25/HDLC 的常见「非反射」变体。

- 返回：width=16 poly=0x1021 init=0xFFFF refin=false refout=false xorout=0x0000 check=0x29B1。
#### `Crc::Crc64Xz`（方法）

```cpp
static Parameters Crc64Xz() noexcept
```

CRC-64/XZ：xz 容器与 7-Zip 使用的 CRC-64（ECMA-182 多项式）。

- 返回：width=64 poly=0x42F0E1EBA9EA3693 init=0xFFFFFFFFFFFFFFFF refin=true refout=true xorout=0xFFFFFFFFFFFFFFFF check=0x995DC9BBDF1939FA。
#### `Crc::Crc8`（方法）

```cpp
static Parameters Crc8() noexcept
```

CRC-8：poly 0x07，SMBus PEC / 1-Wire / MIFARE 等使用（与 CRC-8/ATM 同参数）。

- 返回：width=8 poly=0x07 init=0x00 refin=false refout=false xorout=0x00 check=0xF4。
#### `Crc::LoHexDigit`（方法）

```cpp
static char LoHexDigit(UInt8 value) noexcept
```

查表取 4 位值的十六进制小写字符。

- 参数 `value`：低 4 位有效的值。
- 返回：对应十六进制字符。
#### `Crc::FromHexDigit`（方法）

```cpp
static UInt8 FromHexDigit(char value) noexcept
```

十六进制字符转 4 位值；非法字符返回 255。

- 参数 `value`：十六进制字符。
- 返回：0 到 15 的值或 255。
#### `Crc::DecimalDigits`（方法）

```cpp
static SizeType DecimalDigits(UInt64 value) noexcept
```

分支友好的十进制位数计算（按 10 的幂二分）。

- 参数 `value`：无符号整数。
- 返回：十进制位数，0 返回 1。
#### `Crc::WriteDecimal`（方法）

```cpp
static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成十进制字节序列（不写结尾空字符）。

- 参数 `value`：无符号整数。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：缓冲区容量。
- 返回：实际写入字符数；容量不足返回 0。
#### `Crc::ParseDecimalPrefix`（方法）

```cpp
static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
```

解析十进制数字前缀，遇到非数字停止。

- 参数 `text`：输入文本。
- 参数 `length`：输入长度。
- 参数 `value`：输出数值。
- 返回：消费的字符数。
## ASL/Cryptography/Crc16.h

#### `Crc16`（类型）

```cpp
class Crc16 final {
```

CRC-16/CCITT-FALSE 校验工具。

#### `Crc16::Crc16`（方法）

```cpp
Crc16()
```

静态类，禁止实例化。

#### `Crc16::Compute`（方法）

```cpp
static UInt16 Compute(const UInt8* data, SizeType length) noexcept
```

计算 CRC-16 校验值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：16 位校验值。
#### `Crc16::Table`（方法）

```cpp
static const UInt16* Table() noexcept
```

返回 256 项 CRC-16/CCITT 表。

- 返回：只读表指针。
#### `Crc16::Update`（方法）

```cpp
static UInt16 Update(UInt16 crc, const UInt8* data, SizeType length) noexcept
```

在已有 CRC 状态上继续累计字节。

- 参数 `crc`：当前 CRC 状态，新计算使用 0xFFFF。
- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：更新后的 CRC 状态。
#### `Crc16::ComputeWithInit`（方法）

```cpp
static UInt16 ComputeWithInit(const UInt8* data, SizeType length, UInt16 initial) noexcept
```

使用给定初值计算字节串 CRC。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `initial`：初始 CRC 状态。
- 返回：CRC 结果。
#### `Crc16::BlMin`（方法）

```cpp
static Int32 BlMin(Int32 left, Int32 right) noexcept
```

无分支最小值（算术选择，适合不可预测数据）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较小者。
#### `Crc16::BlMax`（方法）

```cpp
static Int32 BlMax(Int32 left, Int32 right) noexcept
```

无分支最大值（算术选择）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较大者。
#### `Crc16::BlClamp`（方法）

```cpp
static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
```

无分支区间钳位（lower 不大于 upper）。

- 参数 `value`：待钳位值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位结果。
#### `Crc16::BlAbs`（方法）

```cpp
static Int32 BlAbs(Int32 value) noexcept
```

无分支绝对值（INT32_MIN 按位返回其本身）。

- 参数 `value`：输入整数。
- 返回：绝对值。
#### `Crc16::BlSign`（方法）

```cpp
static Int32 BlSign(Int32 value) noexcept
```

无分支符号函数：负数 -1，零 0，正数 1。

- 参数 `value`：输入整数。
- 返回：符号值。
## ASL/Cryptography/Crc32Combine.h

#### `Crc32Combine`（类型）

```cpp
class Crc32Combine final {
```

CRC-32（IEEE 反射多项式）拼接。

- 说明：combine(crc1, crc2, len2) 等价于把两段数据连起来算一次 CRC， 因此分块并行计算后可以低成本合并，不必重新扫描数据。
#### `Crc32Combine::Crc32Combine`（方法）

```cpp
Crc32Combine()
```

静态类，禁止实例化。

#### `Crc32Combine::Compute`（方法）

```cpp
static UInt32 Compute(const Byte* data, SizeType count, UInt32 initial = 0) noexcept
```

计算一段数据的 CRC-32。

- 参数 `data`：数据。
- 参数 `count`：字节数。
- 参数 `initial`：初始值（首段用 0）。
- 返回：CRC-32 值。
#### `Crc32Combine::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 first, UInt32 second, UInt64 secondLength) noexcept
```

拼接两段 CRC。

- 参数 `first`：前一段的 CRC。
- 参数 `second`：后一段的 CRC。
- 参数 `secondLength`：后一段的字节数。
- 返回：拼接后的 CRC。
## ASL/Cryptography/Crc8.h

#### `Crc8`（类型）

```cpp
class Crc8 final {
```

CRC-8/SMBus 校验工具。

#### `Crc8::Crc8`（方法）

```cpp
Crc8()
```

静态类，禁止实例化。

#### `Crc8::Compute`（方法）

```cpp
static UInt8 Compute(const UInt8* data, SizeType length) noexcept
```

计算 CRC-8 校验值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：8 位校验值。
#### `Crc8::Table`（方法）

```cpp
static const UInt8* Table() noexcept
```

返回 256 项 CRC-8 表。

- 返回：只读表指针。
#### `Crc8::Update`（方法）

```cpp
static UInt8 Update(UInt8 crc, const UInt8* data, SizeType length) noexcept
```

在已有 CRC 状态上继续累计字节。

- 参数 `crc`：当前 CRC 状态，新计算使用 0x00。
- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：更新后的 CRC 状态。
#### `Crc8::ComputeWithInit`（方法）

```cpp
static UInt8 ComputeWithInit(const UInt8* data, SizeType length, UInt8 initial) noexcept
```

使用给定初值计算字节串 CRC-8。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `initial`：初始 CRC 状态。
- 返回：CRC 结果。
## ASL/Cryptography/CryptoStream.h

#### `CryptoStreamMode`（类型）

```cpp
enum class CryptoStreamMode : UInt8 {
```

类型 `CryptoStreamMode`：职责与用法见下列公开成员。

#### `Read`（枚举值）

```cpp
Read = 0,    // 从 inner 读密文，向上游交付明文
```

枚举值 `Read`。

#### `Write`（枚举值）

```cpp
Write = 1    // 上游写入明文，向 inner 输出密文
```

枚举值 `Write`。

#### `CryptoStream`（类型）

```cpp
class CryptoStream : public IO::Stream {
```

类型 `CryptoStream`：职责与用法见下列公开成员。

#### `CryptoStream::CryptoStream`（方法）

```cpp
CryptoStream(IO::Stream& innerStream, CryptoStreamMode streamMode, const Byte streamKey[32], const Byte streamNonce[12], UInt32 counter = 0) : inner(&innerStream) , mode(streamMode) , cipher(streamKey, streamNonce, 0) , blockCounter(counter) , keyPosition(64) , finalized(false)
```

counter 是起始块号（默认 0）；读写两侧必须一致。

#### `CryptoStream::CryptoStream`（方法）

```cpp
CryptoStream(const CryptoStream&)
```

构造 `CryptoStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const CryptoStream&`。
#### `CryptoStream::operator`（方法）

```cpp
CryptoStream& operator=(const CryptoStream&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `CryptoStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CryptoStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CryptoStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CryptoStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CryptoStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

函数 `SetPosition`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 position`。
- 返回：操作结果。
#### `CryptoStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `CryptoStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CryptoStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CryptoStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CryptoStream::FlushFinalBlock`（方法）

```cpp
bool FlushFinalBlock()
```

ChaCha20 没有尾部块，这里只是把缓冲刷干净并封口，防止后续再写。 保留这个名字是为了让 .NET 迁移代码里的 FlushFinalBlock() 直接可用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CryptoStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

函数 `Seek`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 offset`。
- 参数 `arg2`：输入参数 `int origin`。
- 返回：操作结果。
## ASL/Cryptography/Cryptography.h

#### `Crc64Ops`（类型）

```cpp
class Crc64Ops final {
```

CRC-64/XZ 切片表快速实现。

#### `Crc64Ops::Crc64Ops`（方法）

```cpp
Crc64Ops()
```

静态类，禁止实例化。

#### `Crc64Ops::Init`（方法）

```cpp
static UInt64 Init() noexcept
```

CRC-64/XZ 初始内部状态（全 1）。

- 返回：未取反初始余数。
#### `Crc64Ops::Finalize`（方法）

```cpp
static UInt64 Finalize(UInt64 state) noexcept
```

CRC-64/XZ 终点取反。

- 参数 `state`：Update 返回的内部状态。
- 返回：最终校验值。
#### `Crc64Ops::Update`（方法）

```cpp
static UInt64 Update(UInt64 state, const UInt8* data, SizeType length) noexcept
```

按 8 字节切片更新 CRC-64/XZ 内部状态。

- 参数 `state`：当前状态（首次传 Init()）。
- 参数 `data`：字节起点（length 为 0 时可为空）。
- 参数 `length`：字节数。
- 返回：更新后的内部状态。
#### `Crc64Ops::Compute`（方法）

```cpp
static UInt64 Compute(const UInt8* data, SizeType length) noexcept
```

计算 CRC-64/XZ 校验值。

- 参数 `data`：字节起点。
- 参数 `length`：字节数。
- 返回：64 位校验值；空输入返回 0。
#### `Crc64Ops::Compute`（方法）

```cpp
static UInt64 Compute(StringView text) noexcept
```

计算字符串字节的 CRC-64/XZ 校验值。

- 参数 `text`：输入文本。
- 返回：64 位校验值。
#### `FnvHash`（类型）

```cpp
class FnvHash final {
```

FNV-1a 32/64 位哈希计算工具。

#### `FnvHash::FnvHash`（方法）

```cpp
FnvHash()
```

静态类，禁止实例化。

#### `FnvHash::Basis32`（方法）

```cpp
static constexpr UInt32 Basis32() noexcept
```

FNV-1a 32 位偏移基数。

- 返回：2166136261。
#### `FnvHash::Prime32`（方法）

```cpp
static constexpr UInt32 Prime32() noexcept
```

FNV-1a 32 位素数。

- 返回：16777619。
#### `FnvHash::Basis64`（方法）

```cpp
static constexpr UInt64 Basis64() noexcept
```

FNV-1a 64 位偏移基数。

- 返回：14695981039346656037。
#### `FnvHash::Prime64`（方法）

```cpp
static constexpr UInt64 Prime64() noexcept
```

FNV-1a 64 位素数。

- 返回：1099511628211。
#### `FnvHash::Update32`（方法）

```cpp
static UInt32 Update32(UInt32 state, const UInt8* data, SizeType length) noexcept
```

在已有 32 位状态上累计字节。

- 参数 `state`：当前状态，新哈希使用 Basis32()。
- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：更新后的 32 位状态。
#### `FnvHash::Hash32`（方法）

```cpp
static UInt32 Hash32(const UInt8* data, SizeType length, UInt32 basis = Basis32()) noexcept
```

计算字节串的 32 位 FNV-1a 哈希。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `basis`：初始状态，默认为标准基数。
- 返回：32 位哈希值；空输入返回 basis。
#### `FnvHash::Update64`（方法）

```cpp
static UInt64 Update64(UInt64 state, const UInt8* data, SizeType length) noexcept
```

在已有 64 位状态上累计字节。

- 参数 `state`：当前状态，新哈希使用 Basis64()。
- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：更新后的 64 位状态。
#### `FnvHash::Hash64`（方法）

```cpp
static UInt64 Hash64(const UInt8* data, SizeType length, UInt64 basis = Basis64()) noexcept
```

计算字节串的 64 位 FNV-1a 哈希。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `basis`：初始状态，默认为标准基数。
- 返回：64 位哈希值；空输入返回 basis。
#### `Crc16Ccitt`（类型）

```cpp
class Crc16Ccitt final {
```

CRC-16/CCITT-FALSE（多项式 0x1021，初值 0xFFFF）。

- 说明：用 256 项查表把逐位循环摊到编译期；表在首次调用时按位生成， 之后每次更新只需一次查表与一次异或移位。
#### `Crc16Ccitt::Crc16Ccitt`（方法）

```cpp
Crc16Ccitt()
```

静态类，禁止实例化。

#### `Crc16Ccitt::Polynomial`（字段）

```cpp
static constexpr UInt16 Polynomial = 0x1021u
```

多项式。

#### `Crc16Ccitt::Compute`（方法）

```cpp
static UInt16 Compute(const Byte* data, SizeType count) noexcept
```

计算 CRC。

- 参数 `data`：数据。
- 参数 `count`：字节数。
- 返回：CRC 值。
#### `Crc16Ccitt::Update`（方法）

```cpp
static UInt16 Update(UInt16 crc, const Byte* data, SizeType count) noexcept
```

在已有 CRC 上追加数据。

- 参数 `crc`：当前 CRC。
- 参数 `data`：数据。
- 参数 `count`：字节数。
- 返回：更新后的 CRC。
#### `Crc16Ccitt::Step`（方法）

```cpp
static UInt16 Step(UInt16 crc, Byte value) noexcept
```

单字节更新（供流式调用）。

- 参数 `crc`：当前 CRC。
- 参数 `value`：字节。
- 返回：更新后的 CRC。
#### `Crc8Table`（类型）

```cpp
class Crc8Table final {
```

CRC-8（poly 0x07，init 0x00）查表实现。

- 说明：8 位 CRC 常见于传感器总线与短报文校验；256 项表把逐位循环 压缩成一次查表与一次异或，适合逐字节流式更新。
#### `Crc8Table::Crc8Table`（方法）

```cpp
Crc8Table()
```

静态类，禁止实例化。

#### `Crc8Table::Polynomial`（字段）

```cpp
static constexpr Byte Polynomial = 0x07u
```

多项式。

#### `Crc8Table::Compute`（方法）

```cpp
static Byte Compute(const Byte* data, SizeType count) noexcept
```

计算 CRC。

- 参数 `data`：数据。
- 参数 `count`：字节数。
- 返回：CRC-8 值。
#### `Crc8Table::Update`（方法）

```cpp
static Byte Update(Byte crc, const Byte* data, SizeType count) noexcept
```

在已有 CRC 上追加数据。

- 参数 `crc`：当前 CRC。
- 参数 `data`：数据。
- 参数 `count`：字节数。
- 返回：更新后的 CRC。
#### `Crc8Table::Step`（方法）

```cpp
static Byte Step(Byte crc, Byte value) noexcept
```

单字节更新。

- 参数 `crc`：当前 CRC。
- 参数 `value`：字节。
- 返回：更新后的 CRC。
#### `Fnv1a64`（类型）

```cpp
class Fnv1a64 final {
```

FNV-1a 64 位非加密哈希。

- 说明：每字节一次异或 + 一次乘法，实现极短；质数与偏移基为规范常量， 增量接口允许把多次写入串成一条哈希（例如分块计算）。
#### `Fnv1a64::Fnv1a64`（方法）

```cpp
Fnv1a64()
```

静态类，禁止实例化。

#### `Fnv1a64::OffsetBasis`（字段）

```cpp
static constexpr UInt64 OffsetBasis = 14695981039346656037ull
```

FNV 偏移基。

#### `Fnv1a64::Prime`（字段）

```cpp
static constexpr UInt64 Prime = 1099511628211ull
```

FNV 质数。

#### `Fnv1a64::Hash`（方法）

```cpp
static UInt64 Hash(const Byte* data, SizeType count) noexcept
```

计算字节序列哈希。

- 参数 `data`：数据。
- 参数 `count`：字节数。
- 返回：64 位哈希。
#### `Fnv1a64::HashText`（方法）

```cpp
static UInt64 HashText(StringView text) noexcept
```

计算文本哈希。

- 参数 `text`：文本。
- 返回：64 位哈希。
#### `Fnv1a64::Update`（方法）

```cpp
static UInt64 Update(UInt64 hash, const Byte* data, SizeType count) noexcept
```

在已有哈希上继续累加。

- 参数 `hash`：当前哈希值。
- 参数 `data`：追加数据。
- 参数 `count`：字节数。
- 返回：更新后的哈希。
#### `Fnv1a64::Bucket`（方法）

```cpp
static SizeType Bucket(UInt64 hash, SizeType bucketCount) noexcept
```

把哈希映射到 2 的幂大小的桶。

- 参数 `hash`：哈希值。
- 参数 `bucketCount`：桶数（2 的幂）。
- 返回：桶下标。
#### `XorBytes`（类型）

```cpp
class XorBytes final {
```

字节缓冲异或（8 字节字批处理）。

- 说明：掩码/密钥长度远小于数据时，异或本身是带宽瓶颈； 按 8 字节字写比逐字节写减少约 7/8 的存储指令。
#### `XorBytes::XorBytes`（方法）

```cpp
XorBytes()
```

静态类，禁止实例化。

#### `XorBytes::ApplyInPlace`（方法）

```cpp
static SizeType ApplyInPlace(Byte* data, SizeType count, const Byte* mask, SizeType maskLength) noexcept
```

就地异或掩码（掩码循环复用）。

- 参数 `data`：待处理缓冲。
- 参数 `count`：字节数。
- 参数 `mask`：掩码。
- 参数 `maskLength`：掩码长度（可为 0，此时直接返回）。
- 返回：处理的字节数。
#### `XorBytes::Combine`（方法）

```cpp
static SizeType Combine(Byte* destination, const Byte* left, const Byte* right, SizeType count) noexcept
```

异或结果写入目标缓冲。

- 参数 `destination`：目标缓冲。
- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 参数 `count`：字节数。
- 返回：写入的字节数。
#### `XorBytes::ApplyByte`（方法）

```cpp
static SizeType ApplyByte(Byte* data, SizeType count, Byte value) noexcept
```

把固定单字节掩码应用到缓冲。

- 参数 `data`：缓冲。
- 参数 `count`：字节数。
- 参数 `value`：掩码字节。
- 返回：处理的字节数。
#### `XorBytes::DifferenceCount`（方法）

```cpp
static SizeType DifferenceCount(const Byte* left, const Byte* right, SizeType count) noexcept
```

统计异或结果中非零字节个数。

- 参数 `left`：左缓冲。
- 参数 `right`：右缓冲。
- 参数 `count`：字节数。
- 返回：不同字节的个数。
## ASL/Cryptography/CtCompareBytes.h

#### `CtCompareBytes`（类型）

```cpp
class CtCompareBytes final {
```

常量时间字节比较（供 MAC/令牌校验使用）。

- 说明：不用提前返回：差异累积到掩码里，最后一次性判定； 循环次数只取决于长度，不泄漏首个不同字节的位置。
#### `CtCompareBytes::CtCompareBytes`（方法）

```cpp
CtCompareBytes()
```

静态类，禁止实例化。

#### `CtCompareBytes::Equal`（方法）

```cpp
static bool Equal(const Byte* left, const Byte* right, SizeType count) noexcept
```

常量时间比较两段等长数据。

- 参数 `left`：左缓冲。
- 参数 `right`：右缓冲。
- 参数 `count`：字节数。
- 返回：完全相同返回 true；任一为空或长度不等返回 false。
#### `CtCompareBytes::Equal`（方法）

```cpp
static bool Equal(const Byte* left, SizeType leftCount, const Byte* right, SizeType rightCount) noexcept
```

比较两段不同长度的数据（长度不等直接失败）。

- 参数 `left`：左缓冲。
- 参数 `leftCount`：左长度。
- 参数 `right`：右缓冲。
- 参数 `rightCount`：右长度。
- 返回：长度与内容都相同返回 true。
#### `CtCompareBytes::DifferenceMask`（方法）

```cpp
static Byte DifferenceMask(const Byte* left, const Byte* right, SizeType count) noexcept
```

返回差异掩码（0 表示相同，非 0 表示存在差异）。

- 参数 `left`：左缓冲。
- 参数 `right`：右缓冲。
- 参数 `count`：字节数。
- 返回：所有字节异或的按位或。
#### `CtCompareBytes::Select`（方法）

```cpp
static UInt32 Select(bool flag, UInt32 whenTrue, UInt32 whenFalse) noexcept
```

常量时间选择：flag 为真取 whenTrue，否则取 whenFalse。

- 参数 `flag`：选择位。
- 参数 `whenTrue`：真值分支。
- 参数 `whenFalse`：假值分支。
- 返回：选中的值。
## ASL/Cryptography/Curves.h

#### `X25519`（类型）

```cpp
class X25519 {
```

类型 `X25519`：职责与用法见下列公开成员。

#### `X25519::KeySize`（字段）

```cpp
static constexpr SizeType KeySize = 32
```

保存 `KeySize` 的状态；类型与取值范围见声明。

#### `X25519::Prime`（方法）

```cpp
static const Mathematics::BigInt& Prime() noexcept
```

提供 `Prime` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::FromLittleEndian`（方法）

```cpp
static Mathematics::BigInt FromLittleEndian(const Byte* data)
```

32 字节小端 -> BigInt

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::ToLittleEndian`（方法）

```cpp
static void ToLittleEndian(const Mathematics::BigInt& value, Byte* out) noexcept
```

BigInt -> 32 字节小端（超出 256 位的高位被截断）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `out`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::FieldAdd`（方法）

```cpp
static Mathematics::BigInt FieldAdd(const Mathematics::BigInt& a, const Mathematics::BigInt& b)
```

函数 `FieldAdd`：按参数完成对应操作。

- 参数 `a`：输入参数 `a`。
- 参数 `b`：输入参数 `b`。
- 返回：操作结果。
#### `X25519::FieldSub`（方法）

```cpp
static Mathematics::BigInt FieldSub(const Mathematics::BigInt& a, const Mathematics::BigInt& b)
```

函数 `FieldSub`：按参数完成对应操作。

- 参数 `a`：输入参数 `a`。
- 参数 `b`：输入参数 `b`。
- 返回：操作结果。
#### `X25519::FieldMul`（方法）

```cpp
static Mathematics::BigInt FieldMul(const Mathematics::BigInt& a, const Mathematics::BigInt& b)
```

函数 `FieldMul`：按参数完成对应操作。

- 参数 `a`：输入参数 `a`。
- 参数 `b`：输入参数 `b`。
- 返回：操作结果。
#### `X25519::FieldSquare`（方法）

```cpp
static Mathematics::BigInt FieldSquare(const Mathematics::BigInt& value)
```

提供 `FieldSquare` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::FieldInverse`（方法）

```cpp
static Mathematics::BigInt FieldInverse(const Mathematics::BigInt& value)
```

模逆：a^(p-2) mod p（费马小定理）；a == 0 时返回 0

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::ConditionalSwap`（方法）

```cpp
static void ConditionalSwap(Mathematics::BigInt& a, Mathematics::BigInt& b, int mask)
```

常数时间的条件交换（mask 只能是 0 或 1）

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `mask`：位掩码。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::ClampScalar`（方法）

```cpp
static void ClampScalar(Byte* scalar) noexcept
```

私钥 clamp（RFC 7748 §5）

- 参数 `scalar`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::GeneratePrivateKey`（方法）

```cpp
static Collections::List<Byte> GeneratePrivateKey()
```

生成临时密钥对所需的私钥

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519::ScalarMultiply`（方法）

```cpp
static Collections::List<Byte> ScalarMultiply(const Byte* scalar, SizeType scalarLength, const Byte* point, SizeType pointLength)
```

X25519(k, u)：返回 32 字节共享值

#### `X25519::PublicFromPrivate`（方法）

```cpp
static Collections::List<Byte> PublicFromPrivate(const Byte* privateKey, SizeType privateKeyLength)
```

由私钥算公钥：pub = k · 9

#### `X25519::ComputeSharedSecret`（方法）

```cpp
static Collections::List<Byte> ComputeSharedSecret(const Byte* privateKey, SizeType privateKeyLength, const Byte* publicKey, SizeType publicKeyLength)
```

公开的函数式共享密钥计算（不校验全零输出）

#### `X25519::TryComputeSharedSecret`（方法）

```cpp
static bool TryComputeSharedSecret(const Byte* privateKey, SizeType privateKeyLength, const Byte* publicKey, SizeType publicKeyLength, Collections::List<Byte>& sharedSecret)
```

带校验版本：结果为全零说明对端给出的是低阶点，返回 false

#### `X25519KeyExchange`（类型）

```cpp
class X25519KeyExchange {
```

类型 `X25519KeyExchange`：职责与用法见下列公开成员。

#### `X25519KeyExchange::X25519KeyExchange`（方法）

```cpp
X25519KeyExchange()
```

生成临时密钥对

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519KeyExchange::X25519KeyExchange`（方法）

```cpp
explicit X25519KeyExchange(const Collections::List<Byte>& suppliedPrivateKey) : privateKey(suppliedPrivateKey)
```

用指定私钥构造（便于复现测试向量）

- 参数 `suppliedPrivateKey`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519KeyExchange::PrivateKey`（方法）

```cpp
const Collections::List<Byte>& PrivateKey() const noexcept
```

提供 `PrivateKey` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519KeyExchange::PublicKey`（方法）

```cpp
const Collections::List<Byte>& PublicKey() const noexcept
```

提供 `PublicKey` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X25519KeyExchange::DeriveSharedSecret`（方法）

```cpp
Collections::List<Byte> DeriveSharedSecret(const Byte* peerPublicKey, SizeType peerPublicKeyLength) const
```

函数 `DeriveSharedSecret`：按参数完成对应操作。

- 参数 `peerPublicKey`：输入参数 `peerPublicKey`。
- 参数 `peerPublicKeyLength`：输入参数 `peerPublicKeyLength`。
- 返回：操作结果。
#### `X25519KeyExchange::TryDeriveSharedSecret`（方法）

```cpp
bool TryDeriveSharedSecret(const Byte* peerPublicKey, SizeType peerPublicKeyLength, Collections::List<Byte>& sharedSecret) const
```

函数 `TryDeriveSharedSecret`：按参数完成对应操作。

- 参数 `peerPublicKey`：输入参数 `peerPublicKey`。
- 参数 `peerPublicKeyLength`：输入参数 `peerPublicKeyLength`。
- 参数 `sharedSecret`：输入参数 `sharedSecret`。
- 返回：操作结果。
#### `HkdfSha256`（类型）

```cpp
class HkdfSha256 {
```

类型 `HkdfSha256`：职责与用法见下列公开成员。

#### `HkdfSha256::HmacType`（别名）

```cpp
using HmacType = Hmac<Sha256>
```

别名 `HmacType`：等价于声明中的目标类型。

#### `HkdfSha256::Extract`（方法）

```cpp
static Collections::List<Byte> Extract(const Byte* salt, SizeType saltLength, const Byte* inputKey, SizeType inputKeyLength)
```

RFC 5869 Extract：PRK = HMAC(salt, IKM)

#### `HkdfSha256::Expand`（方法）

```cpp
static Collections::List<Byte> Expand(const Byte* prk, SizeType prkLength, const Byte* info, SizeType infoLength, SizeType outputLength)
```

RFC 5869 Expand：OKM = T(1) | T(2) | …

#### `HkdfSha256::Derive`（方法）

```cpp
static Collections::List<Byte> Derive(const Byte* salt, SizeType saltLength, const Byte* inputKey, SizeType inputKeyLength, const Byte* info, SizeType infoLength, SizeType outputLength)
```

一步完成 Extract + Expand

#### `Tls13Schedule`（类型）

```cpp
class Tls13Schedule {
```

类型 `Tls13Schedule`：职责与用法见下列公开成员。

#### `Tls13Schedule::ExpandLabel`（方法）

```cpp
static Collections::List<Byte> ExpandLabel( const Collections::List<Byte>& secret, const String& label, const Collections::List<Byte>& context, SizeType length)
```

HKDF-Expand-Label(Secret, Label, Context, Length)

#### `Tls13Schedule::DeriveSecret`（方法）

```cpp
static Collections::List<Byte> DeriveSecret( const Collections::List<Byte>& secret, const String& label, const Collections::List<Byte>& transcriptHash)
```

Derive-Secret(Secret, Label, Messages)

#### `Tls13Schedule::EmptyTranscriptHash`（方法）

```cpp
static Collections::List<Byte> EmptyTranscriptHash()
```

Transcript-Hash("")：空消息集的哈希。 Derive-Secret 的第三个参数是“消息的哈希”而不是“消息本身”， 因此 "derived" 标签的 context 是空串的 SHA-256，不是零长度串。 （这里曾经写成零长度 context，导致握手密钥全错、首条加密记录认证失败。）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Schedule::HandshakeSecret`（方法）

```cpp
static Collections::List<Byte> HandshakeSecret( const Collections::List<Byte>& earlySecret, const Collections::List<Byte>& sharedSecret)
```

从 ECDHE 共享密钥得到 handshake secret

#### `Tls13Schedule::TrafficKeys`（方法）

```cpp
static void TrafficKeys(const Collections::List<Byte>& trafficSecret, SizeType keyLength, Collections::List<Byte>& key, Collections::List<Byte>& iv)
```

由 handshake traffic secret 派生 AEAD 密钥与 IV

#### `Tls13Schedule::EmptyEarlySecret`（方法）

```cpp
static Collections::List<Byte> EmptyEarlySecret()
```

全零的 early secret（没有 PSK 时）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Cryptography/DigestMixKernels.h

#### `DigestMixKernels`（类型）

```cpp
class DigestMixKernels final {
```

32/64 位雪崩混合与摘要内核内核。

#### `DigestMixKernels::DigestMixKernels`（方法）

```cpp
DigestMixKernels()
```

静态类，禁止实例化。

#### `DigestMixKernels::Mix32`（方法）

```cpp
static UInt32 Mix32(UInt32 value, UInt32 seed) noexcept
```

32 位雪崩混合。

- 参数 `value`：输入值。
- 参数 `seed`：混合种子。
- 返回：混合结果。
#### `DigestMixKernels::Mix64`（方法）

```cpp
static UInt64 Mix64(UInt64 value, UInt64 seed) noexcept
```

64 位 SplitMix 风格混合。

- 参数 `value`：输入值。
- 参数 `seed`：混合种子。
- 返回：混合结果。
#### `DigestMixKernels::Avalanche`（方法）

```cpp
static UInt32 Avalanche(const UInt8* data, SizeType length, UInt32 seed = 0u) noexcept
```

对字节流执行 32 位混合摘要。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：初始种子。
- 返回：32 位摘要。
## ASL/Cryptography/DigestPerfKernels.h

#### `DigestPerfKernels`（类型）

```cpp
class DigestPerfKernels final {
```

摘要混合与编码内核。

#### `DigestPerfKernels::DigestPerfKernels`（方法）

```cpp
DigestPerfKernels()
```

静态类，禁止实例化。

#### `DigestPerfKernels::DigestPerfKernelsHash64`（方法）

```cpp
static UInt64 DigestPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `DigestPerfKernels::DigestPerfKernelsEncodeHex`（方法）

```cpp
static void DigestPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `DigestPerfKernels::DigestPerfKernelsCountByte`（方法）

```cpp
static SizeType DigestPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/Cryptography/Djb2Fingerprint.h

#### `Djb2Fingerprint`（类型）

```cpp
class Djb2Fingerprint final {
```

DJB2 32 位指纹。

#### `Djb2Fingerprint::Djb2Fingerprint`（方法）

```cpp
Djb2Fingerprint()
```

静态类，禁止实例化。

#### `Djb2Fingerprint::Of`（方法）

```cpp
static UInt32 Of(StringView text) noexcept
```

计算文本的 DJB2 32 位指纹。

- 参数 `text`：输入文本。
- 返回：指纹值。
#### `Djb2Fingerprint::OfBytes`（方法）

```cpp
static UInt32 OfBytes(const UInt8* data, SizeType length) noexcept
```

计算字节数组的 DJB2 32 位指纹。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：指纹值。
#### `Djb2Fingerprint::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 left, UInt32 right) noexcept
```

顺序敏感地组合两个指纹。

- 参数 `left`：左侧指纹。
- 参数 `right`：右侧指纹。
- 返回：组合指纹。
#### `Djb2Fingerprint::Equal`（方法）

```cpp
static bool Equal(StringView left, StringView right) noexcept
```

先比指纹再逐字节确认（避免把哈希碰撞当成相等）。

- 参数 `left`：左侧文本。
- 参数 `right`：右侧文本。
- 返回：内容相等返回 true。
## ASL/Cryptography/Djb2Hash.h

#### `Djb2Hash`（类型）

```cpp
class Djb2Hash final {
```

DJB2 哈希工具。

#### `Djb2Hash::Djb2Hash`（方法）

```cpp
Djb2Hash()
```

静态类，禁止实例化。

#### `Djb2Hash::Update`（方法）

```cpp
static UInt64 Update(UInt64 hash, const void* data, SizeType length) noexcept
```

在已有哈希上继续更新。

- 参数 `hash`：当前哈希。
- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：更新后的哈希。
#### `Djb2Hash::Hash`（方法）

```cpp
static UInt64 Hash(const void* data, SizeType length) noexcept
```

计算字节缓冲 DJB2 哈希（种子 5381）。

- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：哈希值。
#### `Djb2Hash::HashString`（方法）

```cpp
static UInt64 HashString(StringView text) noexcept
```

计算字符串 DJB2 哈希。

- 参数 `text`：文本。
- 返回：哈希值。
## ASL/Cryptography/Dsa.h

#### `DsaParameters`（类型）

```cpp
struct DsaParameters {
```

DSA 参数（对应 .NET 的 DSAParameters）

#### `DsaParameters::y`（字段）

```cpp
Mathematics::BigInt Y; // 公钥 y = g^x mod p
```

字段 `y`：保存所属类型的状态。

#### `Dsa`（类型）

```cpp
class Dsa {
```

类型 `Dsa`：职责与用法见下列公开成员。

#### `Dsa::Dsa`（方法）

```cpp
Dsa()
```

提供 `Dsa` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::Dsa`（方法）

```cpp
explicit Dsa(const DsaParameters& source)
```

提供 `Dsa` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::FromPrivateKey`（方法）

```cpp
static Dsa FromPrivateKey(const Mathematics::BigInt& p, const Mathematics::BigInt& q, const Mathematics::BigInt& g, const Mathematics::BigInt& x)
```

用私钥 x 与公开参数构造（公钥 y 由 g^x 算出）

#### `Dsa::FromPublicKey`（方法）

```cpp
static Dsa FromPublicKey(const Mathematics::BigInt& p, const Mathematics::BigInt& q, const Mathematics::BigInt& g, const Mathematics::BigInt& y)
```

只用公钥构造（验证签名用）

#### `Dsa::ImportParameters`（方法）

```cpp
void ImportParameters(const DsaParameters& source)
```

提供 `ImportParameters` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::ExportParameters`（方法）

```cpp
DsaParameters ExportParameters(bool includePrivateKey) const
```

提供 `ExportParameters` 相关的功能；具体语义见实现。

- 参数 `includePrivateKey`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::HasPrivateKey`（方法）

```cpp
bool HasPrivateKey() const noexcept
```

判断当前对象是否具有 `HasPrivateKey` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Dsa::KeySize`（方法）

```cpp
SizeType KeySize() const
```

密钥位数（p 的位数）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Dsa::GenerateKey`（方法）

```cpp
static Dsa GenerateKey(SizeType keySizeBits = 2048)
```

构造并返回 `GenerateKey` 描述的新实例或结果。

- 参数 `keySizeBits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::SignHash`（方法）

```cpp
Collections::List<Byte> SignHash(const Byte* hash, SizeType hashLength) const
```

DER 编码（SEQUENCE{r,s}）

- 参数 `hash`：其类型与用途由方法签名决定。
- 参数 `hashLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::SignHashP1363`（方法）

```cpp
Collections::List<Byte> SignHashP1363(const Byte* hash, SizeType hashLength) const
```

P1363 定长 r||s（.NET 在 Windows CNG 下用的格式）

- 参数 `hash`：其类型与用途由方法签名决定。
- 参数 `hashLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::TrySignHash`（方法）

```cpp
bool TrySignHash(const Byte* hash, SizeType hashLength, Mathematics::BigInt& r, Mathematics::BigInt& s) const
```

函数 `TrySignHash`：按参数完成对应操作。

- 参数 `hash`：输入参数 `hash`。
- 参数 `hashLength`：输入参数 `hashLength`。
- 参数 `r`：输入参数 `r`。
- 参数 `s`：输入参数 `s`。
- 返回：操作结果。
#### `Dsa::VerifyHash`（方法）

```cpp
bool VerifyHash(const Byte* hash, SizeType hashLength, const Byte* signature, SizeType signatureLength) const
```

函数 `VerifyHash`：按参数完成对应操作。

- 参数 `hash`：输入参数 `hash`。
- 参数 `hashLength`：输入参数 `hashLength`。
- 参数 `signature`：输入参数 `signature`。
- 参数 `signatureLength`：输入参数 `signatureLength`。
- 返回：操作结果。
#### `Dsa::VerifyHashP1363`（方法）

```cpp
bool VerifyHashP1363(const Byte* hash, SizeType hashLength, const Byte* signature, SizeType signatureLength) const
```

函数 `VerifyHashP1363`：按参数完成对应操作。

- 参数 `hash`：输入参数 `hash`。
- 参数 `hashLength`：输入参数 `hashLength`。
- 参数 `signature`：输入参数 `signature`。
- 参数 `signatureLength`：输入参数 `signatureLength`。
- 返回：操作结果。
#### `Dsa::VerifyHash`（方法）

```cpp
bool VerifyHash(const Byte* hash, SizeType hashLength, const Mathematics::BigInt& r, const Mathematics::BigInt& s) const
```

函数 `VerifyHash`：按参数完成对应操作。

- 参数 `hash`：输入参数 `hash`。
- 参数 `hashLength`：输入参数 `hashLength`。
- 参数 `r`：输入参数 `r`。
- 参数 `s`：输入参数 `s`。
- 返回：操作结果。
#### `Dsa::WriteFixed`（方法）

```cpp
static void WriteFixed(const Mathematics::BigInt& value, Byte* output, SizeType size) noexcept
```

执行 `WriteFixed` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `size`：大小（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dsa::ReadFixed`（方法）

```cpp
static Mathematics::BigInt ReadFixed(const Byte* data, SizeType size)
```

执行 `ReadFixed` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `size`：大小（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Cryptography/Ecdh.h

#### `EcdhKeyPair`（类型）

```cpp
struct EcdhKeyPair {
```

一对 ECDH 密钥

#### `EcdhKeyPair::Q`（字段）

```cpp
EcPoint PublicPoint; ///< 公钥 Q = d·G
```

字段 `Q`：保存所属类型的状态。

#### `EcdhKeyPair::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `EcdhP256`（类型）

```cpp
class EcdhP256 {
```

类型 `EcdhP256`：职责与用法见下列公开成员。

#### `EcdhP256::SecretSize`（字段）

```cpp
static constexpr SizeType SecretSize = 32
```

共享秘密（x 坐标）的字节数

#### `EcdhP256::PublicKeySize`（字段）

```cpp
static constexpr SizeType PublicKeySize = 64
```

未压缩公钥去掉 0x04 前缀后的长度（x || y，各 32 字节）

#### `EcdhP256::GenerateKeyPair`（方法）

```cpp
static EcdhKeyPair GenerateKeyPair()
```

构造并返回 `GenerateKeyPair` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EcdhP256::FromPrivateKey`（方法）

```cpp
static EcdhKeyPair FromPrivateKey(const Mathematics::BigInt& privateKey)
```

由私钥恢复密钥对（公钥重新算出来）

- 参数 `privateKey`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EcdhP256::IsValidPrivateKey`（方法）

```cpp
static bool IsValidPrivateKey(const Mathematics::BigInt& privateKey)
```

判断 `IsValidPrivateKey` 描述的条件是否成立。

- 参数 `privateKey`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `EcdhP256::IsValidPublicPoint`（方法）

```cpp
static bool IsValidPublicPoint(const EcPoint& point)
```

点是否可用于 ECDH：在曲线上、非无穷、非基点阶的小子群（P-256 的阶是素数， 因此在曲线上的非无穷点天然就在大群里）

- 参数 `point`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `EcdhP256::TryDeriveSecret`（方法）

```cpp
static bool TryDeriveSecret(const Mathematics::BigInt& privateKey, const EcPoint& peerPublic, Byte* output, SizeType outputSize)
```

计算共享秘密（S 的 x 坐标，32 字节大端）。 对方公钥非法 / 私钥越界 / 结果为无穷远点时返回 false。

#### `EcdhP256::TryDeriveKey`（方法）

```cpp
static bool TryDeriveKey(const Mathematics::BigInt& privateKey, const EcPoint& peerPublic, const Byte* info, SizeType infoSize, Byte* output, SizeType outputSize)
```

协商并直接用 HKDF-SHA256 派生出 outputSize 字节密钥。 info 是上下文标签（例如 "handshake key"），可为空。

#### `EcdhP256::TryExportPublicKey`（方法）

```cpp
static bool TryExportPublicKey(const EcPoint& publicPoint, Byte* output, SizeType outputSize)
```

尝试完成 `TryExportPublicKey` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `publicPoint`：其类型与用途由方法签名决定。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `outputSize`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `EcdhP256::TryImportPublicKey`（方法）

```cpp
static bool TryImportPublicKey(const Byte* data, SizeType count, EcPoint& point)
```

尝试完成 `TryImportPublicKey` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 参数 `point`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
## ASL/Cryptography/Ecdsa.h

#### `EcPoint`（类型）

```cpp
struct EcPoint {
```

曲线上的一个点（仿射坐标；Infinity 为无穷远点）

#### `EcPoint::X`（字段）

```cpp
Mathematics::BigInt X
```

保存 `X` 的状态；类型与取值范围见声明。

#### `EcPoint::Y`（字段）

```cpp
Mathematics::BigInt Y
```

保存 `Y` 的状态；类型与取值范围见声明。

#### `EcPoint::Infinity`（字段）

```cpp
bool Infinity = true
```

保存 `Infinity` 的状态；类型与取值范围见声明。

#### `EcPoint::EcPoint`（方法）

```cpp
EcPoint()
```

提供 `EcPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EcPoint::EcPoint`（方法）

```cpp
EcPoint(Mathematics::BigInt x, Mathematics::BigInt y) : X(std::move(x)) , Y(std::move(y)) , Infinity(false)
```

提供 `EcPoint` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EcPoint::IsInfinity`（方法）

```cpp
bool IsInfinity() const noexcept
```

判断 `IsInfinity` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `EcPoint::operator`（方法）

```cpp
bool operator==(const EcPoint& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EcPoint::operator`（方法）

```cpp
bool operator!=(const EcPoint& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EcdsaParameters`（类型）

```cpp
struct EcdsaParameters {
```

ECDSA 参数（对应 .NET 的 ECParameters 的常用子集）

#### `EcdsaParameters::String`（方法）

```cpp
String CurveName = String("P-256")
```

保存 `CurveName` 的状态；类型与取值范围见声明。

#### `EcdsaParameters::a`（字段）

```cpp
Mathematics::BigInt A; // 曲线系数 a
```

字段 `a`：保存所属类型的状态。

#### `EcdsaParameters::b`（字段）

```cpp
Mathematics::BigInt B; // 曲线系数 b
```

字段 `b`：保存所属类型的状态。

#### `EcdsaParameters::X`（字段）

```cpp
Mathematics::BigInt Gx; // 基点 X
```

字段 `X`：保存所属类型的状态。

#### `EcdsaParameters::Y`（字段）

```cpp
Mathematics::BigInt Gy; // 基点 Y
```

字段 `Y`：保存所属类型的状态。

#### `EcdsaParameters::X`（字段）

```cpp
Mathematics::BigInt Qx; // 公钥点 X
```

字段 `X`：保存所属类型的状态。

#### `EcdsaParameters::Y`（字段）

```cpp
Mathematics::BigInt Qy; // 公钥点 Y
```

字段 `Y`：保存所属类型的状态。

#### `Ecdsa`（类型）

```cpp
class Ecdsa {
```

类型 `Ecdsa`：职责与用法见下列公开成员。

#### `Ecdsa::CoordinateSize`（字段）

```cpp
static constexpr SizeType CoordinateSize = 32; // P-256 的坐标字节数
```

字段 `CoordinateSize`：保存所属类型的状态。

#### `Ecdsa::SignatureSize`（字段）

```cpp
static constexpr SizeType SignatureSize = 64; // P1363: r || s
```

字段 `SignatureSize`：保存所属类型的状态。

#### `Ecdsa::Ecdsa`（方法）

```cpp
Ecdsa()
```

提供 `Ecdsa` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::Ecdsa`（方法）

```cpp
explicit Ecdsa(const EcdsaParameters& source)
```

提供 `Ecdsa` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::CreateP256`（方法）

```cpp
static Ecdsa CreateP256()
```

生成一对 P-256 密钥

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::P256CurveParameters`（方法）

```cpp
static EcdsaParameters P256CurveParameters()
```

曲线参数（供调用方填充自定义参数；只读副本）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::Parameters`（方法）

```cpp
const EcdsaParameters& Parameters() const noexcept
```

当前引擎使用的曲线参数（只读引用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::MultiplyP256`（方法）

```cpp
static EcPoint MultiplyP256(const Mathematics::BigInt& scalar, const EcPoint& point)
```

P-256 上的标量乘 k·point。 不需要先构造带密钥的引擎；ECDH 之类的场景直接用它。 **非常数时间**（double-and-add），见文件头的安全边界说明。

- 参数 `scalar`：其类型与用途由方法签名决定。
- 参数 `point`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::IsPointOnCurveP256`（方法）

```cpp
static bool IsPointOnCurveP256(const EcPoint& point)
```

点是否落在 P-256 上（ECDH 校验对方公钥用）

- 参数 `point`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::FromPrivateKey`（方法）

```cpp
static Ecdsa FromPrivateKey(const Mathematics::BigInt& d)
```

用私钥 d 构造（公钥由 d·G 算出）

- 参数 `d`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::FromPublicKey`（方法）

```cpp
static Ecdsa FromPublicKey(const Mathematics::BigInt& qx, const Mathematics::BigInt& qy)
```

只用公钥构造（验证签名用）

#### `Ecdsa::ImportParameters`（方法）

```cpp
void ImportParameters(const EcdsaParameters& source)
```

提供 `ImportParameters` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::ExportParameters`（方法）

```cpp
EcdsaParameters ExportParameters(bool includePrivateKey) const
```

提供 `ExportParameters` 相关的功能；具体语义见实现。

- 参数 `includePrivateKey`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::HasPrivateKey`（方法）

```cpp
bool HasPrivateKey() const noexcept
```

判断当前对象是否具有 `HasPrivateKey` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Ecdsa::PublicX`（方法）

```cpp
const Mathematics::BigInt& PublicX() const noexcept
```

公钥点 X 坐标（由私钥生成时非零）。

- 返回：X 坐标。
#### `Ecdsa::PublicY`（方法）

```cpp
const Mathematics::BigInt& PublicY() const noexcept
```

公钥点 Y 坐标（由私钥生成时非零）。

- 返回：Y 坐标。
#### `Ecdsa::HasValidPublicKey`（方法）

```cpp
bool HasValidPublicKey() const noexcept
```

仅用公钥构造时，该公钥是否通过了曲线归属校验。私钥构造恒为 true。 X509 等调用方可据此在验签前拒绝不可信的离曲线点。

- 返回：公钥有效返回 true。
#### `Ecdsa::CurveName`（方法）

```cpp
const String& CurveName() const noexcept
```

提供 `CurveName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::SignHash`（方法）

```cpp
Collections::List<Byte> SignHash(const Byte* hash, SizeType hashLength) const
```

对摘要签名，返回 DER 编码的 SEQUENCE{r,s}（.NET 的默认格式）

- 参数 `hash`：其类型与用途由方法签名决定。
- 参数 `hashLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::SignHashP1363`（方法）

```cpp
Collections::List<Byte> SignHashP1363(const Byte* hash, SizeType hashLength) const
```

P1363 定长格式：r(32) || s(32)，TLS / JOSE 用这个

- 参数 `hash`：其类型与用途由方法签名决定。
- 参数 `hashLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::TrySignHash`（方法）

```cpp
bool TrySignHash(const Byte* hash, SizeType hashLength, Mathematics::BigInt& r, Mathematics::BigInt& s) const
```

函数 `TrySignHash`：按参数完成对应操作。

- 参数 `hash`：输入参数 `hash`。
- 参数 `hashLength`：输入参数 `hashLength`。
- 参数 `r`：输入参数 `r`。
- 参数 `s`：输入参数 `s`。
- 返回：操作结果。
#### `Ecdsa::VerifyHash`（方法）

```cpp
bool VerifyHash(const Byte* hash, SizeType hashLength, const Byte* signature, SizeType signatureLength) const
```

验证 DER 签名

#### `Ecdsa::VerifyHashP1363`（方法）

```cpp
bool VerifyHashP1363(const Byte* hash, SizeType hashLength, const Byte* signature, SizeType signatureLength) const
```

验证 P1363 定长签名

#### `Ecdsa::VerifyHash`（方法）

```cpp
bool VerifyHash(const Byte* hash, SizeType hashLength, const Mathematics::BigInt& r, const Mathematics::BigInt& s) const
```

函数 `VerifyHash`：按参数完成对应操作。

- 参数 `hash`：输入参数 `hash`。
- 参数 `hashLength`：输入参数 `hashLength`。
- 参数 `r`：输入参数 `r`。
- 参数 `s`：输入参数 `s`。
- 返回：操作结果。
#### `Ecdsa::WriteFixed`（方法）

```cpp
static void WriteFixed(const Mathematics::BigInt& value, Byte* output) noexcept
```

大端定长写坐标（32 字节）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::ReadFixed`（方法）

```cpp
static Mathematics::BigInt ReadFixed(const Byte* data, SizeType length = CoordinateSize)
```

执行 `ReadFixed` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::ExportPublicPoint`（方法）

```cpp
Collections::List<Byte> ExportPublicPoint() const
```

导出未压缩点：0x04 || X(32) || Y(32)

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::TryImportPublicPoint`（方法）

```cpp
bool TryImportPublicPoint(const Byte* data, SizeType length)
```

导入未压缩点（只接受 0x04 前缀）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Ecdsa::IsOnCurve`（方法）

```cpp
bool IsOnCurve(const Mathematics::BigInt& x, const Mathematics::BigInt& y) const
```

点是否在曲线上：y² == x³ + ax + b (mod p)

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Cryptography/Ed25519.h

#### `Ed25519`（类型）

```cpp
class Ed25519 final {
```

Ed25519（RFC 8032）。

#### `Ed25519::KeySize`（字段）

```cpp
static constexpr SizeType KeySize = 32
```

种子 / 公钥 / 签名字节数。

#### `Ed25519::SignatureSize`（字段）

```cpp
static constexpr SizeType SignatureSize = 64
```

签名字节数（R || S）。

#### `Ed25519::Point`（类型）

```cpp
struct Point {
```

扩展坐标点（X/Y/Z/T，全部 mod P）。

#### `Ed25519::Point::X`（字段）

```cpp
Mathematics::BigInt X
```

X。

#### `Ed25519::Point::Y`（字段）

```cpp
Mathematics::BigInt Y
```

Y。

#### `Ed25519::Point::Z`（字段）

```cpp
Mathematics::BigInt Z
```

Z。

#### `Ed25519::Point::T`（字段）

```cpp
Mathematics::BigInt T
```

T = XY/Z。

#### `Ed25519::FieldPrime`（方法）

```cpp
static const Mathematics::BigInt& FieldPrime()
```

域素数 P = 2^255 - 19。

- 返回：P。
#### `Ed25519::GroupOrder`（方法）

```cpp
static const Mathematics::BigInt& GroupOrder()
```

群阶 L = 2^252 + 27742317777372353535851937790883648493。

- 返回：L。
#### `Ed25519::CurveD`（方法）

```cpp
static const Mathematics::BigInt& CurveD()
```

曲线常数 d = -121665/121666 mod P。

- 返回：d。
#### `Ed25519::BasePoint`（方法）

```cpp
static Point BasePoint()
```

基点 B 的编码 y（其公钥编码就是标准基点）。

- 返回：基点。
#### `Ed25519::HexToBigInt`（方法）

```cpp
static Mathematics::BigInt HexToBigInt(const char* hex)
```

十六进制 → BigInt（大端）。

- 参数 `hex`：十六进制文本。
- 返回：整数。
#### `Ed25519::ModP`（方法）

```cpp
static Mathematics::BigInt ModP(const Mathematics::BigInt& value)
```

非负模 P。

- 参数 `value`：任意整数。
- 返回：[0, P) 内的值。
#### `Ed25519::ModL`（方法）

```cpp
static Mathematics::BigInt ModL(const Mathematics::BigInt& value)
```

非负模 L。

- 参数 `value`：任意整数。
- 返回：[0, L) 内的值。
#### `Ed25519::FromLittleEndian`（方法）

```cpp
static Mathematics::BigInt FromLittleEndian(const Byte* bytes, SizeType length)
```

小端字节 → BigInt。

- 参数 `bytes`：小端字节。
- 参数 `length`：字节数。
- 返回：整数。
#### `Ed25519::ToLittleEndian`（方法）

```cpp
static void ToLittleEndian(const Mathematics::BigInt& value, Byte* output, SizeType length)
```

BigInt → 定长小端字节。

- 参数 `value`：整数。
- 参数 `output`：输出缓冲。
- 参数 `length`：目标字节数。
#### `Ed25519::PointAdd`（方法）

```cpp
static Point PointAdd(const Point& left, const Point& right)
```

点加法（ twisted Edwards a=-1，加法与倍点统一公式）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：和点。
#### `Ed25519::ScalarMultiply`（方法）

```cpp
static Point ScalarMultiply(const Mathematics::BigInt& scalar, const Point& base)
```

标量乘（MSB 双倍加；结果不约化到仿射）。

- 参数 `scalar`：标量。
- 参数 `base`：基点。
- 返回：scalar * base。
#### `Ed25519::EncodePoint`（方法）

```cpp
static Collections::List<Byte> EncodePoint(const Point& point)
```

点编码：y 的小端 32 字节，最高字节最高位 = x 的奇偶。

- 参数 `point`：点。
- 返回：32 字节编码。
#### `Ed25519::TryDecodePoint`（方法）

```cpp
static bool TryDecodePoint(const Byte* encoded, Point& point)
```

点解码（RFC 8032 5.1.3）。

- 参数 `encoded`：32 字节编码。
- 参数 `point`：输出点。
- 返回：格式非法 / 点不在曲线上时 false。
#### `Ed25519::ClampScalar`（方法）

```cpp
static void ClampScalar(const Byte hash[32], Mathematics::BigInt& scalar)
```

标量裁剪（clamp）：a = clamp(SHA512(seed)[0..31])。

- 参数 `hash`：SHA512(seed) 的前 32 字节。
- 参数 `scalar`：输出裁剪后的标量（小端语义）。
#### `Ed25519::PointsEqual`（方法）

```cpp
static bool PointsEqual(const Point& left, const Point& right)
```

点相等（投影坐标交叉相等）。

- 参数 `left`：左点。
- 参数 `right`：右点。
- 返回：相等时 true。
#### `Ed25519::Ed25519`（方法）

```cpp
Ed25519()
```

禁用实例化，签名与验签都是静态函数。

#### `Ed25519::PublicKeyFromSeed`（方法）

```cpp
static Collections::List<Byte> PublicKeyFromSeed(const Byte seed[32])
```

由种子计算公钥。

- 参数 `seed`：32 字节种子。
- 返回：32 字节公钥。
#### `Ed25519::Sign`（方法）

```cpp
static Collections::List<Byte> Sign(const Byte seed[32], const void* message, SizeType messageLength)
```

签名。

- 参数 `seed`：32 字节种子。
- 参数 `message`：消息起点。
- 参数 `messageLength`：消息字节数。
- 返回：64 字节签名（R || S）。
#### `Ed25519::Verify`（方法）

```cpp
static bool Verify(const Byte publicKey[32], const void* message, SizeType messageLength, const Byte signature[SignatureSize])
```

验签。

- 参数 `publicKey`：32 字节公钥。
- 参数 `message`：消息起点。
- 参数 `messageLength`：消息字节数。
- 参数 `signature`：64 字节签名。
- 返回：有效时 true。
## ASL/Cryptography/Encoding.h

#### `Hex`（类型）

```cpp
class Hex final {
```

类型 `Hex`：职责与用法见下列公开成员。

#### `Hex::LowerPairTable`（方法）

```cpp
static const char* LowerPairTable() noexcept
```

返回小写双字符表（长度 512，每个字节占两项）。

- 返回：只读字符表指针。
#### `Hex::UpperPairTable`（方法）

```cpp
static const char* UpperPairTable() noexcept
```

返回大写双字符表（长度 512）。

- 返回：只读字符表指针。
#### `Hex::NibbleTable`（方法）

```cpp
static const UInt8* NibbleTable() noexcept
```

返回 256 项半字节反查表（非法字符为 0xFF）。

- 返回：只读表指针。
#### `Hex::Nibble`（方法）

```cpp
static int Nibble(char ch) noexcept
```

查询单个十六进制字符的半字节值。

- 参数 `ch`：输入字符。
- 返回：0-15；非法字符返回 -1。
#### `Hex::IsHex`（方法）

```cpp
static bool IsHex(StringView text) noexcept
```

判断文本是否为严格偶数长度的十六进制串。

- 参数 `text`：输入文本。
- 返回：长度偶数且全部字符合法返回 true（空串返回 true）。
#### `Hex::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length, bool upperCase = false)
```

编码字节缓冲为十六进制字符串。

- 参数 `data`：字节指针；length 为 0 时可为空。
- 参数 `length`：字节数。
- 参数 `upperCase`：是否使用大写字母。
- 返回：十六进制文本；空输入返回空串。
#### `Hex::Encode`（方法）

```cpp
static String Encode(const Collections::List<Byte>& data, bool upperCase = false)
```

编码字节列表为十六进制字符串。

- 参数 `data`：字节列表。
- 参数 `upperCase`：是否使用大写字母。
- 返回：十六进制文本。
#### `Hex::AppendEncode`（方法）

```cpp
static void AppendEncode(StringView bytes, String& output, bool upper = false)
```

把字节串追加编码为十六进制文本。

- 参数 `bytes`：原始字节视图。
- 参数 `output`：追加目标。
- 参数 `upper`：true 使用大写字母，false 使用小写。
#### `Hex::Encode`（方法）

```cpp
static String Encode(StringView bytes, bool upper = false)
```

把字节串编码为十六进制字符串。

- 参数 `bytes`：原始字节视图。
- 参数 `upper`：是否使用大写字母。
- 返回：十六进制文本；空输入返回空串。
#### `Hex::TryDecode`（方法）

```cpp
static bool TryDecode(StringView hex, String& output, bool allowWhitespace = false)
```

严格解码十六进制文本为字节串。

- 参数 `hex`：十六进制文本；allowWhitespace 为 true 时忽略 ASCII 空白。
- 参数 `output`：追加目标；失败时保持不变。
- 参数 `allowWhitespace`：是否跳过空格/制表/换行。
- 返回：全部合法且高半字节齐全返回 true。
#### `Hex::DecodeOrEmpty`（方法）

```cpp
static String DecodeOrEmpty(StringView hex, bool allowWhitespace = false)
```

解码为独立字节串；失败返回空串。

- 参数 `hex`：十六进制文本。
- 参数 `allowWhitespace`：是否忽略 ASCII 空白。
- 返回：解码字节；非法输入返回空串。
#### `Hex::Decode`（方法）

```cpp
static bool Decode(const char* text, SizeType length, Collections::List<Byte>& output)
```

解码十六进制文本为字节列表；奇数长度或非法字符返回 false。

- 参数 `text`：输入文本。
- 参数 `length`：文本长度。
- 参数 `output`：输出列表（先清空）。
- 返回：全部字符合法返回 true。
#### `Hex::Decode`（方法）

```cpp
static Collections::List<Byte> Decode(const char* text, SizeType length)
```

解码十六进制文本为字节列表。

- 参数 `text`：输入文本。
- 参数 `length`：文本长度。
- 返回：解码结果；失败时为空列表。
#### `Base64`（类型）

```cpp
class Base64 final {
```

类型 `Base64`：职责与用法见下列公开成员。

#### `Base64::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length, bool urlSafe = false)
```

编码为 Base64 文本；urlSafe 使用 -_ 字母表并省略填充。

- 参数 `data`：字节指针；length 非零时不可为空。
- 参数 `length`：字节数。
- 参数 `urlSafe`：是否使用 URL 安全字母表且不写 '=' 填充。
- 返回：编码结果；空输入返回空串。
#### `Base64::Encode`（方法）

```cpp
static String Encode(const Collections::List<Byte>& data, bool urlSafe = false)
```

编码字节列表为 Base64 文本。

- 参数 `data`：字节列表。
- 参数 `urlSafe`：是否使用 URL 安全字母表。
- 返回：编码结果。
#### `Base64::Decode`（方法）

```cpp
static bool Decode(const char* text, SizeType length, Collections::List<Byte>& output)
```

解码 Base64 文本（同时接受标准与 URL 安全字母表）。

- 参数 `text`：输入文本。
- 参数 `length`：文本长度。
- 参数 `output`：输出列表；失败时被清空。
- 返回：全部字符合法返回 true。
#### `Base64::Decode`（方法）

```cpp
static Collections::List<Byte> Decode(const char* text, SizeType length)
```

解码 Base64 文本并返回字节列表。

- 参数 `text`：输入文本。
- 参数 `length`：文本长度。
- 返回：解码结果；失败时为空列表。
#### `Base64::Decode`（方法）

```cpp
static bool Decode(StringView text, Collections::List<Byte>& output)
```

解码 Base64 文本视图（同时接受两种字母表）。

- 参数 `text`：输入文本视图。
- 参数 `output`：输出列表；失败时被清空。
- 返回：成功返回 true。
#### `Base64::Decode`（方法）

```cpp
static Collections::List<Byte> Decode(StringView text)
```

解码 Base64 文本视图并返回字节列表。

- 参数 `text`：输入文本视图。
- 返回：解码结果；失败时为空列表。
#### `Base64::StandardAlphabet`（方法）

```cpp
static const char* StandardAlphabet() noexcept
```

标准 Base64 字母表。

- 返回：64 字符表指针。
#### `Base64::UrlAlphabet`（方法）

```cpp
static const char* UrlAlphabet() noexcept
```

URL 安全 Base64 字母表。

- 返回：64 字符表指针。
#### `Base64::DecodeTable`（方法）

```cpp
static const UInt8* DecodeTable() noexcept
```

解码查表（0-63 为有效值，0xFF 为非法）。

- 返回：256 项表指针。
#### `Base32`（类型）

```cpp
class Base32 {
```

类型 `Base32`：职责与用法见下列公开成员。

#### `Base32::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length, bool withPadding = true)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `withPadding`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base32::Decode`（方法）

```cpp
static bool Decode(const char* text, SizeType length, Collections::List<Byte>& output)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Cryptography/Encoding85.h

#### `Encoding85`（类型）

```cpp
class Encoding85 final {
```

Ascii85（Adobe）与 Z85 编解码。

#### `Encoding85::Encoding85`（方法）

```cpp
Encoding85()
```

禁用实例化，编码解码都是静态函数。

#### `Encoding85::Ascii85Encode`（方法）

```cpp
static String Ascii85Encode(const void* data, SizeType length, bool useZForZeros = true)
```

Ascii85 编码。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 参数 `useZForZeros`：是否用 'z' 简写全零组（Adobe 默认开启）。
- 返回：编码文本。
#### `Encoding85::Ascii85Decode`（方法）

```cpp
static bool Ascii85Decode(const StringView& text, Collections::List<Byte>& output)
```

Ascii85 解码（忽略空白；接受 'z' 简写与 Adobe 定界符）。

- 参数 `text`：编码文本。
- 参数 `output`：输出字节；失败时不修改。
- 返回：格式非法（字符越界 / 组内字符过多）时 false。
#### `Encoding85::Z85Encode`（方法）

```cpp
static String Z85Encode(const void* data, SizeType length)
```

Z85 编码（ZeroMQ 字母表）；输入必须是 4 的倍数。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数（4 的倍数）。
- 返回：编码文本（length * 5/4 字符）；长度非法时为空。
#### `Encoding85::Z85Decode`（方法）

```cpp
static bool Z85Decode(const StringView& text, Collections::List<Byte>& output)
```

Z85 解码；文本长度必须是 5 的倍数。

- 参数 `text`：编码文本。
- 参数 `output`：输出字节；失败时不修改。
- 返回：长度非法或字符越界时 false。
## ASL/Cryptography/Fnv1a32.h

#### `Fnv1a32`（类型）

```cpp
class Fnv1a32 final {
```

FNV-1a 32 位哈希工具。

#### `Fnv1a32::Fnv1a32`（方法）

```cpp
Fnv1a32()
```

静态类，禁止实例化。

#### `Fnv1a32::Compute`（方法）

```cpp
static UInt32 Compute(const UInt8* data, SizeType length)
```

计算字节序列的 FNV-1a 32 位非加密哈希。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：32 位哈希值。
#### `Fnv1a32::Compute`（方法）

```cpp
static UInt32 Compute(StringView text)
```

计算字符串视图的 FNV-1a 32 位哈希。

- 参数 `text`：输入文本。
- 返回：32 位哈希值。
## ASL/Cryptography/FnvFingerprint.h

#### `FnvFingerprint`（类型）

```cpp
class FnvFingerprint final {
```

FNV-1a 64 位指纹。

#### `FnvFingerprint::FnvFingerprint`（方法）

```cpp
FnvFingerprint()
```

静态类，禁止实例化。

#### `FnvFingerprint::Of`（方法）

```cpp
static UInt32 Of(StringView text) noexcept
```

计算文本的 FNV-1a 64 位指纹。

- 参数 `text`：输入文本。
- 返回：指纹值。
#### `FnvFingerprint::OfBytes`（方法）

```cpp
static UInt32 OfBytes(const UInt8* data, SizeType length) noexcept
```

计算字节数组的 FNV-1a 64 位指纹。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：指纹值。
#### `FnvFingerprint::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 left, UInt32 right) noexcept
```

顺序敏感地组合两个指纹。

- 参数 `left`：左侧指纹。
- 参数 `right`：右侧指纹。
- 返回：组合指纹。
#### `FnvFingerprint::Equal`（方法）

```cpp
static bool Equal(StringView left, StringView right) noexcept
```

先比指纹再逐字节确认（避免把哈希碰撞当成相等）。

- 参数 `left`：左侧文本。
- 参数 `right`：右侧文本。
- 返回：内容相等返回 true。
## ASL/Cryptography/Hash.h

#### `Crc32`（类型）

```cpp
class Crc32 final {
```

类型 `Crc32`：职责与用法见下列公开成员。

#### `Crc32::Crc32`（方法）

```cpp
Crc32() noexcept : state(0xFFFFFFFFu)
```

提供 `Crc32` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Final`（方法）

```cpp
UInt32 Final() const noexcept
```

提供 `Final` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Compute`（方法）

```cpp
static UInt32 Compute(const void* data, SizeType length) noexcept
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Init`（方法）

```cpp
static UInt32 Init() noexcept
```

CRC-32 初始余数（0xFFFFFFFF）。

- 返回：未取反的初始状态。
#### `Crc32::Finalize`（方法）

```cpp
static UInt32 Finalize(UInt32 state) noexcept
```

CRC-32 终点取反。

- 参数 `state`：Update 返回的内部状态。
- 返回：最终校验值。
#### `Crc32::UpdateIso`（方法）

```cpp
static UInt32 UpdateIso(UInt32 state, const UInt8* data, SizeType length) noexcept
```

按 4 字节切片更新 CRC-32（IEEE 多项式 0xEDB88320）内部状态。

- 参数 `state`：当前内部状态（首次传 Init()）。
- 参数 `data`：字节起点（length 为 0 时可为空）。
- 参数 `length`：字节数。
- 返回：更新后的内部状态。
#### `Crc32::UpdateCastagnoli`（方法）

```cpp
static UInt32 UpdateCastagnoli(UInt32 state, const UInt8* data, SizeType length) noexcept
```

按 4 字节切片更新 CRC-32C（Castagnoli 多项式 0x82F63B78）。

- 参数 `state`：当前内部状态（首次传 Init()）。
- 参数 `data`：字节起点。
- 参数 `length`：字节数。
- 返回：更新后的内部状态。
#### `Crc32::ComputeIso`（方法）

```cpp
static UInt32 ComputeIso(const UInt8* data, SizeType length) noexcept
```

计算 CRC-32（IEEE）校验值。

- 参数 `data`：字节起点。
- 参数 `length`：字节数。
- 返回：32 位校验值；空输入返回 0。
#### `Crc32::ComputeCastagnoli`（方法）

```cpp
static UInt32 ComputeCastagnoli(const UInt8* data, SizeType length) noexcept
```

计算 CRC-32C（Castagnoli）校验值。

- 参数 `data`：字节起点。
- 参数 `length`：字节数。
- 返回：32 位校验值；空输入返回 0。
#### `Crc32::ComputeIso`（方法）

```cpp
static UInt32 ComputeIso(StringView text) noexcept
```

计算字符串字节的 CRC-32（IEEE）校验值。

- 参数 `text`：输入文本。
- 返回：32 位校验值。
#### `Crc32::UInt32`（方法）

```cpp
static const UInt32 (*Table(bool castagnoli))[256]
```

获取指定多项式的 4 字节切片查表。

- 参数 `castagnoli`：true 返回 Castagnoli 多项式表，false 返回 IEEE 表。
- 返回：4×256 查表指针。
#### `Md5`（类型）

```cpp
class Md5 {
```

类型 `Md5`：职责与用法见下列公开成员。

#### `Md5::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = 16
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `Md5::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 64
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Md5::Md5`（方法）

```cpp
Md5() noexcept
```

提供 `Md5` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Md5::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Md5::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Md5::Final`（方法）

```cpp
void Final(Byte digest[DigestSize]) noexcept
```

函数 `Final`：按参数完成对应操作。

- 参数 `digest`：输入参数 `digest`。
- 返回：操作结果。
#### `Md5::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* data, SizeType length)
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha1`（类型）

```cpp
class Sha1 {
```

类型 `Sha1`：职责与用法见下列公开成员。

#### `Sha1::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = 20
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `Sha1::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 64
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Sha1::Sha1`（方法）

```cpp
Sha1() noexcept
```

提供 `Sha1` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha1::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha1::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha1::Final`（方法）

```cpp
void Final(Byte digest[DigestSize]) noexcept
```

函数 `Final`：按参数完成对应操作。

- 参数 `digest`：输入参数 `digest`。
- 返回：操作结果。
#### `Sha1::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* data, SizeType length)
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaVector`（别名）

```cpp
using ShaVector = unsigned int __attribute__((vector_size(16)))
```

别名 `ShaVector`：等价于声明中的目标类型。

#### `ShaVectorInt`（别名）

```cpp
using ShaVectorInt = int __attribute__((vector_size(16)))
```

别名 `ShaVectorInt`：等价于声明中的目标类型。

#### `ShaVectorChar`（别名）

```cpp
using ShaVectorChar = char __attribute__((vector_size(16)))
```

别名 `ShaVectorChar`：等价于声明中的目标类型。

#### `ShaVectorShort`（别名）

```cpp
using ShaVectorShort = short __attribute__((vector_size(16)))
```

别名 `ShaVectorShort`：等价于声明中的目标类型。

#### `ShaVector`（别名）

```cpp
using ShaVector = __m128i
```

别名 `ShaVector`：等价于声明中的目标类型。

#### `ShaLoad`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaLoad(const Byte* source) noexcept
```

执行 `ShaLoad` 定义的操作；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaMake`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaMake(UInt64 high, UInt64 low) noexcept
```

由两个 64 位字构造向量（高 64 位在前，与 _mm_set_epi64x 一致）

- 参数 `high`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaAdd`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaAdd(ShaVector left, ShaVector right) noexcept
```

32 位 lane 相加（paddd，不做跨 lane 进位）

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaShuffle32`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaShuffle32(ShaVector value) noexcept
```

按 32 位 lane 重排；Imm 的含义与 pshufd 相同

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaShuffleBytes`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaShuffleBytes(ShaVector value, ShaVector mask) noexcept
```

按字节重排（pshufb），用于把大端输入转成小端 lane

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `mask`：位掩码。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaAlignRight`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaAlignRight(ShaVector high, ShaVector low) noexcept
```

把两个向量按字节拼接后右移 Imm 字节（palignr）

- 参数 `high`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaBlend16`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaBlend16(ShaVector left, ShaVector right) noexcept
```

执行 `ShaBlend16` 定义的操作；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaRounds2`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaRounds2(ShaVector state1, ShaVector state0, ShaVector message) noexcept
```

两轮压缩：state1 视为 (C,D,G,H)、state0 视为 (A,B,E,F)

#### `ShaMessage1`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaMessage1(ShaVector left, ShaVector right) noexcept
```

执行 `ShaMessage1` 定义的操作；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ShaMessage2`（方法）

```cpp
ASL_TARGET_SHANI inline ShaVector ShaMessage2(ShaVector left, ShaVector right) noexcept
```

执行 `ShaMessage2` 定义的操作；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha256TransformHardware`（方法）

```cpp
ASL_TARGET_SHANI inline void Sha256TransformHardware(UInt32 state[8], const Byte* data, const UInt32* constants) noexcept
```

单块变换：state 就地更新 16 组 × 4 轮，消息调度用 4 个向量寄存器轮转： W[g] = W[g-4] + σ0(W[g-3]) + W[g-7] + σ1(W[g-2]) 注意必须先取齐 4 个"旧"向量再写回当前槽位——一旦提前覆盖， alignr 拿到的就是被 msg1 改过一半的值，摘要会整体错掉。

#### `Sha256`（类型）

```cpp
class Sha256 {
```

类型 `Sha256`：职责与用法见下列公开成员。

#### `Sha256::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = 32
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `Sha256::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 64
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Sha256::Sha256`（方法）

```cpp
Sha256() noexcept
```

提供 `Sha256` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha256::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha256::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha256::Final`（方法）

```cpp
void Final(Byte digest[DigestSize]) noexcept
```

函数 `Final`：按参数完成对应操作。

- 参数 `digest`：输入参数 `digest`。
- 返回：操作结果。
#### `Sha256::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* data, SizeType length)
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha512RoundConstants`（方法）

```cpp
inline const UInt64* Sha512RoundConstants() noexcept
```

SHA-512 / SHA-384 共用的 80 个 64 位轮常数（FIPS 180-4）。

- 返回：指向 80 项常量表的指针，生命周期为静态存储。
#### `Sha512`（类型）

```cpp
class Sha512 {
```

类型 `Sha512`：职责与用法见下列公开成员。

#### `Sha512::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = 64
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `Sha512::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 128
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Sha512::Sha512`（方法）

```cpp
Sha512() noexcept
```

提供 `Sha512` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha512::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha512::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Sha512::Final`（方法）

```cpp
void Final(Byte digest[DigestSize]) noexcept
```

函数 `Final`：按参数完成对应操作。

- 参数 `digest`：输入参数 `digest`。
- 返回：操作结果。
#### `Sha512::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* data, SizeType length)
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hmac`（类型）

```cpp
class Hmac {
```

类型 `Hmac`：职责与用法见下列公开成员。

#### `Hmac::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = Hasher::DigestSize
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `Hmac::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = Hasher::BlockSize
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Hmac::Hmac`（方法）

```cpp
Hmac() noexcept
```

提供 `Hmac` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hmac::Reset`（方法）

```cpp
void Reset(const void* key, SizeType keyLength) noexcept
```

用密钥初始化（密钥长于块大小时先哈希）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `keyLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hmac::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hmac::Final`（方法）

```cpp
void Final(Byte digest[DigestSize]) noexcept
```

函数 `Final`：按参数完成对应操作。

- 参数 `digest`：输入参数 `digest`。
- 返回：操作结果。
#### `Hmac::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* key, SizeType keyLength, const void* data, SizeType length)
```

函数 `Compute`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 参数 `keyLength`：输入参数 `keyLength`。
- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 返回：操作结果。
#### `Pbkdf2`（类型）

```cpp
class Pbkdf2 {
```

类型 `Pbkdf2`：职责与用法见下列公开成员。

#### `Pbkdf2::Derive`（方法）

```cpp
static void Derive(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt32 iterations, Byte* output, SizeType outputLength)
```

派生出 outputLength 字节密钥（HMAC-SHA256，盐长度不受限制）

#### `Pbkdf2::Derive`（方法）

```cpp
static Collections::List<Byte> Derive(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt32 iterations, SizeType outputLength)
```

函数 `Derive`：按参数完成对应操作。

- 参数 `password`：输入参数 `password`。
- 参数 `passwordLength`：输入参数 `passwordLength`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `outputLength`：输入参数 `outputLength`。
- 返回：操作结果。
## ASL/Cryptography/HashMixKernels.h

#### `HashMixKernels`（类型）

```cpp
class HashMixKernels final {
```

哈希混合与状态推进内核工具。

#### `HashMixKernels::HashMixKernels`（方法）

```cpp
HashMixKernels()
```

静态类，禁止实例化。

#### `HashMixKernels::SplitMix64`（方法）

```cpp
static UInt64 SplitMix64(UInt64& state) noexcept
```

推进 SplitMix64 状态并返回混合值。

- 参数 `state`：状态引用。
- 返回：64 位伪随机输出。
#### `HashMixKernels::Fnv1a64`（方法）

```cpp
static UInt64 Fnv1a64(const UInt8* data, SizeType length) noexcept
```

计算 FNV-1a 64 位哈希。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：哈希值。
#### `HashMixKernels::Wang32`（方法）

```cpp
static UInt32 Wang32(UInt32 value) noexcept
```

Thomas Wang 32 位整数混合函数。

- 参数 `value`：输入值。
- 返回：混合后的值。
#### `HashMixKernels::Combine`（方法）

```cpp
static UInt64 Combine(UInt64 seed, UInt64 value) noexcept
```

把两个哈希值组合为一个。

- 参数 `seed`：种子哈希。
- 参数 `value`：附加哈希。
- 返回：组合结果。
#### `HashMixKernels::RotateMix`（方法）

```cpp
static UInt64 RotateMix(UInt64 value, UInt32 rotation) noexcept
```

循环左移后乘以奇常数混合。

- 参数 `value`：输入值。
- 参数 `rotation`：移位量（按 64 取模）。
- 返回：混合结果。
## ASL/Cryptography/HexNibbleDecode.h

#### `HexNibbleDecode`（类型）

```cpp
class HexNibbleDecode final {
```

十六进制半字节解码工具。

#### `HexNibbleDecode::HexNibbleDecode`（方法）

```cpp
HexNibbleDecode()
```

静态类，禁止实例化。

#### `HexNibbleDecode::Decode`（方法）

```cpp
static bool Decode(char ch, UInt8& value)
```

把单个十六进制字符解码为 0-15 的半字节值。

- 参数 `ch`：输入字符。
- 参数 `value`：输出半字节值。
- 返回：字符合法返回 true。
## ASL/Cryptography/Hkdf.h

#### `Hkdf`（类型）

```cpp
class Hkdf {
```

HKDF（RFC 5869），Hasher 为流式哈希类。

#### `Hkdf::Hkdf`（方法）

```cpp
Hkdf()
```

禁用实例化，所有操作都是静态函数。

#### `Hkdf::Extract`（方法）

```cpp
static Collections::List<Byte> Extract(const void* salt, SizeType saltLength, const void* ikm, SizeType ikmLength)
```

Extract 阶段：从输入密钥材料提取伪随机密钥 PRK。

- 参数 `salt`：盐（可为空；缺省为 Hasher::DigestSize 个零字节）。
- 参数 `saltLength`：盐字节数。
- 参数 `ikm`：输入密钥材料。
- 参数 `ikmLength`：输入密钥材料字节数。
- 返回：PRK（长度 = 摘要长度）。
#### `Hkdf::Expand`（方法）

```cpp
static void Expand(const void* prk, SizeType prkLength, const void* info, SizeType infoLength, Byte* output, SizeType outputLength)
```

Expand 阶段：把 PRK 扩展为任意长度输出密钥材料 OKM。

- 参数 `prk`：伪随机密钥。
- 参数 `prkLength`：PRK 字节数。
- 参数 `info`：上下文信息（可为空）。
- 参数 `infoLength`：info 字节数。
- 参数 `output`：输出缓冲（outputLength 字节）。
- 参数 `outputLength`：需要的 OKM 字节数（≤ 255 * HashLen）。
#### `Hkdf::Derive`（方法）

```cpp
static Collections::List<Byte> Derive(const void* salt, SizeType saltLength, const void* ikm, SizeType ikmLength, const void* info, SizeType infoLength, SizeType outputLength)
```

一步式 HKDF：Extract + Expand。

- 参数 `salt`：盐。
- 参数 `saltLength`：盐字节数。
- 参数 `ikm`：输入密钥材料。
- 参数 `ikmLength`：IKM 字节数。
- 参数 `info`：上下文信息。
- 参数 `infoLength`：info 字节数。
- 参数 `outputLength`：输出长度。
- 返回：OKM 字节序列。
## ASL/Cryptography/HmacDrbg.h

#### `HmacDrbg`（类型）

```cpp
class HmacDrbg final {
```

HMAC_DRBG（NIST SP 800-90A Rev.1 §10.1.2）；Hasher 为 Hash.h 中的流式哈希类，缺省 Sha256。

- 说明：内部状态为 Key、V（均为 outlen = Hasher::DigestSize 字节）与 reseedCounter。 之所以用定长 List 承载 Key/V 而非裸数组，是为了让同一模板适配不同摘要长度 （SHA-256 为 32 字节、SHA-512 为 64 字节），避免条件编译与缓冲区长度硬编码。
#### `HmacDrbg::MaxBytesPerRequest`（字段）

```cpp
static constexpr SizeType MaxBytesPerRequest = 1 << 16
```

单次 Generate 允许请求的最大字节数（64 KiB）。

- 说明：SP 800-90A 本身没有规定请求长度上限；此处设 64 KiB 是为了避免调用方一次索取 过大字节流而长时间占用 CPU，并在入口处即拒绝，而不是生成到一半才失败。
#### `HmacDrbg::HmacDrbg`（方法）

```cpp
HmacDrbg()
```

构造一个未实例化的生成器；必须先调用 Instantiate 才能 Generate/Reseed。

- 说明：采用默认构造，List 成员为空、计数为 0，不分配堆内存；真正的状态在 Instantiate 中按规范一次性建立，从而避免“半初始化”状态被误用。
#### `HmacDrbg::Instantiate`（方法）

```cpp
bool Instantiate(const void* entropy, SizeType entropyLen, const void* nonce = nullptr, SizeType nonceLen = 0, const void* personalization = nullptr, SizeType personalizationLen = 0)
```

按 §10.1.2.3 实例化：Key = 0x00..00、V = 0x01..01，再 Update(entropy||nonce||personalization)。

- 参数 `entropy`：熵输入，必须非空；应提供足够的安全强度。
- 参数 `entropyLen`：熵输入字节数。
- 参数 `nonce`：nonce（可为空）。
- 参数 `nonceLen`：nonce 字节数。
- 参数 `personalization`：个人化串（可为空），用于区分不同应用场景。
- 参数 `personalizationLen`：个人化串字节数。
- 返回：成功返回 true；entropy 为空时返回 false 且不改变状态。
- 说明：拒绝空熵是必要的：没有熵输入时状态仅由公开常量 0x00/0x01 决定，输出可预测。 成功后 reseedCounter 置 1，符合规范对首次 Generate 的计数起点要求。
#### `HmacDrbg::Reseed`（方法）

```cpp
bool Reseed(const void* entropy, SizeType entropyLen, const void* addin = nullptr, SizeType addinLen = 0)
```

按 §10.1.2.4 用新的 entropy || addin 重播种，恢复生成能力。

- 参数 `entropy`：新的熵输入，必须非空。
- 参数 `entropyLen`：新的熵输入字节数。
- 参数 `addin`：附加输入（可为空）。
- 参数 `addinLen`：附加输入字节数。
- 返回：成功返回 true；未实例化或 entropy 为空时返回 false 且不改变状态。
- 说明：重播种同样要求新鲜熵，否则只是用可预测数据搅动状态，无法恢复安全性。 成功后 reseedCounter 归 1，等价于一次全新的 Instantiate 的计数起点。
#### `HmacDrbg::Generate`（方法）

```cpp
bool Generate(Byte* output, SizeType outputLen, const void* addin = nullptr, SizeType addinLen = 0)
```

按 §10.1.2.5 生成 outputLen 字节伪随机输出。

- 参数 `output`：输出缓冲，至少 outputLen 字节。
- 参数 `outputLen`：请求字节数，须不超过 MaxBytesPerRequest。
- 参数 `addin`：附加输入（可为空）。
- 参数 `addinLen`：附加输入字节数。
- 返回：成功返回 true；未实例化、计数器超过 2^48、请求超长或缓冲为空时返回 false。
- 说明：生成前后各调用一次 Update(addin)：前者让附加输入影响本次输出，后者是规范要求的 状态后处理，使同一附加输入不会在连续请求间以完全相同的方式重复注入。 所有拒绝分支都放在写 output 之前，保证失败时输出缓冲不被部分覆盖。 V 超过请求长度的部分按规范截断（左取 outputLen 字节）。
## ASL/Cryptography/HmacXorPad.h

#### `HmacXorPad`（类型）

```cpp
class HmacXorPad final {
```

HMAC 密钥填充与掩码工具内核。

#### `HmacXorPad::HmacXorPad`（方法）

```cpp
HmacXorPad()
```

静态类，禁止实例化。

#### `HmacXorPad::MakePads`（方法）

```cpp
static void MakePads(const UInt8* key, SizeType length, UInt8* inner, UInt8* outer) noexcept
```

按块大小 64 生成 ipad/opad 密钥块。

- 参数 `key`：输入密钥。
- 参数 `length`：密钥长度。
- 参数 `inner`：输出 64 字节 ipad 块。
- 参数 `outer`：输出 64 字节 opad 块。
- 返回：无返回值。
#### `HmacXorPad::XorWithMask`（方法）

```cpp
static void XorWithMask(UInt8* data, SizeType length, const UInt8* mask, SizeType maskLength) noexcept
```

原地按循环掩码异或数据块。

- 参数 `data`：目标字节。
- 参数 `length`：字节数。
- 参数 `mask`：掩码字节。
- 参数 `maskLength`：掩码长度。
- 返回：无返回值。
## ASL/Cryptography/IncrementalHash.h

#### `HashAlgorithmName`（类型）

```cpp
enum class HashAlgorithmName : Int32 {
```

与 .NET 的 HashAlgorithmName 对应（只列本库实现了的）。 这是全库唯一的算法名枚举：IncrementalHash / Pbkdf2 / Rfc2898DeriveBytes 共用，避免同一个语义出现多个不兼容的类型。

#### `Md5`（枚举值）

```cpp
Md5 = 0
```

枚举值 `Md5`。

#### `Sha1`（枚举值）

```cpp
Sha1 = 1
```

枚举值 `Sha1`。

#### `Sha256`（枚举值）

```cpp
Sha256 = 2
```

枚举值 `Sha256`。

#### `Sha512`（枚举值）

```cpp
Sha512 = 3
```

枚举值 `Sha512`。

#### `Sha3_256`（枚举值）

```cpp
Sha3_256 = 4
```

枚举值 `Sha3_256`。

#### `Sha3_384`（枚举值）

```cpp
Sha3_384 = 5
```

枚举值 `Sha3_384`。

#### `Sha3_512`（枚举值）

```cpp
Sha3_512 = 6
```

枚举值 `Sha3_512`。

#### `SHA1`（枚举值）

```cpp
SHA1     = Sha1
```

枚举值 `SHA1`。

#### `SHA256`（枚举值）

```cpp
SHA256   = Sha256
```

枚举值 `SHA256`。

#### `SHA512`（枚举值）

```cpp
SHA512   = Sha512
```

枚举值 `SHA512`。

#### `SHA3_256`（枚举值）

```cpp
SHA3_256 = Sha3_256
```

枚举值 `SHA3_256`。

#### `SHA3_384`（枚举值）

```cpp
SHA3_384 = Sha3_384
```

枚举值 `SHA3_384`。

#### `SHA3_512`（枚举值）

```cpp
SHA3_512 = Sha3_512
```

枚举值 `SHA3_512`。

#### `IncrementalHash`（类型）

```cpp
class IncrementalHash {
```

类型 `IncrementalHash`：职责与用法见下列公开成员。

#### `IncrementalHash::AppendFunction`（别名）

```cpp
using AppendFunction = Delegate<void(const void*, SizeType)>
```

别名 `AppendFunction`：等价于声明中的目标类型。

#### `IncrementalHash::FinishFunction`（别名）

```cpp
using FinishFunction = Delegate<Collections::List<Byte>()>
```

别名 `FinishFunction`：等价于声明中的目标类型。

#### `IncrementalHash::IncrementalHash`（方法）

```cpp
IncrementalHash()
```

提供 `IncrementalHash` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IncrementalHash::CreateHash`（方法）

```cpp
static IncrementalHash CreateHash(HashAlgorithmName name)
```

构造并返回 `CreateHash` 描述的新实例或结果。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IncrementalHash::CreateHmac`（方法）

```cpp
static IncrementalHash CreateHmac(HashAlgorithmName name, const Byte* key, SizeType keyLength)
```

构造并返回 `CreateHmac` 描述的新实例或结果。

- 参数 `name`：名称标识。
- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `keyLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IncrementalHash::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

构造是否成功（传了非法参数时为 false）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IncrementalHash::HashSizeInBytes`（方法）

```cpp
SizeType HashSizeInBytes() const noexcept
```

摘要长度（字节）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IncrementalHash::AppendData`（方法）

```cpp
void AppendData(const void* data, SizeType length)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IncrementalHash::AppendData`（方法）

```cpp
void AppendData(Collections::Span<const Byte> data)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IncrementalHash::GetHashAndReset`（方法）

```cpp
Collections::List<Byte> GetHashAndReset()
```

取摘要并把状态复位（下一次 Append 从空开始）——与 .NET 语义一致

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Cryptography/JenkinsFingerprint.h

#### `JenkinsFingerprint`（类型）

```cpp
class JenkinsFingerprint final {
```

Jenkins one-at-a-time 指纹。

#### `JenkinsFingerprint::JenkinsFingerprint`（方法）

```cpp
JenkinsFingerprint()
```

静态类，禁止实例化。

#### `JenkinsFingerprint::Of`（方法）

```cpp
static UInt32 Of(StringView text) noexcept
```

计算文本的 Jenkins one-at-a-time 指纹。

- 参数 `text`：输入文本。
- 返回：指纹值。
#### `JenkinsFingerprint::OfBytes`（方法）

```cpp
static UInt32 OfBytes(const UInt8* data, SizeType length) noexcept
```

计算字节数组的 Jenkins one-at-a-time 指纹。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：指纹值。
#### `JenkinsFingerprint::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 left, UInt32 right) noexcept
```

顺序敏感地组合两个指纹。

- 参数 `left`：左侧指纹。
- 参数 `right`：右侧指纹。
- 返回：组合指纹。
#### `JenkinsFingerprint::Equal`（方法）

```cpp
static bool Equal(StringView left, StringView right) noexcept
```

先比指纹再逐字节确认（避免把哈希碰撞当成相等）。

- 参数 `left`：左侧文本。
- 参数 `right`：右侧文本。
- 返回：内容相等返回 true。
## ASL/Cryptography/JenkinsOneAtATime.h

#### `JenkinsOneAtATime`（类型）

```cpp
class JenkinsOneAtATime final {
```

Jenkins one-at-a-time 哈希工具。

#### `JenkinsOneAtATime::JenkinsOneAtATime`（方法）

```cpp
JenkinsOneAtATime()
```

静态类，禁止实例化。

#### `JenkinsOneAtATime::Update`（方法）

```cpp
static UInt32 Update(UInt32 hash, const void* data, SizeType length) noexcept
```

逐字节更新哈希状态。

- 参数 `hash`：当前状态。
- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：更新后的状态。
#### `JenkinsOneAtATime::Finalize`（方法）

```cpp
static UInt32 Finalize(UInt32 hash) noexcept
```

终结哈希（雪崩混合）。

- 参数 `hash`：更新后的状态。
- 返回：最终哈希值。
#### `JenkinsOneAtATime::Hash`（方法）

```cpp
static UInt32 Hash(const void* data, SizeType length) noexcept
```

计算字节序列哈希。

- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：哈希值；空输入为 0。
#### `JenkinsOneAtATime::HashString`（方法）

```cpp
static UInt32 HashString(StringView text) noexcept
```

计算字符串哈希。

- 参数 `text`：文本。
- 返回：哈希值。
## ASL/Cryptography/KeyWrap.h

#### `AesKeyWrap`（类型）

```cpp
class AesKeyWrap {
```

类型 `AesKeyWrap`：职责与用法见下列公开成员。

#### `AesKeyWrap::Wrap`（方法）

```cpp
static bool Wrap(const Aes& key, const Byte* plaintext, SizeType length, Collections::List<Byte>& output)
```

RFC 3394：明文必须是 8 字节的整数倍且至少 16 字节

#### `AesKeyWrap::Unwrap`（方法）

```cpp
static bool Unwrap(const Aes& key, const Byte* ciphertext, SizeType length, Collections::List<Byte>& output)
```

RFC 3394 解包

#### `AesKeyWrap::WrapWithPadding`（方法）

```cpp
static bool WrapWithPadding(const Aes& key, const Byte* plaintext, SizeType length, Collections::List<Byte>& output)
```

RFC 5649：任意长度（≥ 1 字节），用零填充到 8 的倍数

#### `AesKeyWrap::UnwrapWithPadding`（方法）

```cpp
static bool UnwrapWithPadding(const Aes& key, const Byte* ciphertext, SizeType length, Collections::List<Byte>& output)
```

RFC 5649 解包；校验 AIV 前缀与 MLI 的合法性

## ASL/Cryptography/LuhnCheck.h

#### `LuhnCheck`（类型）

```cpp
class LuhnCheck final {
```

Luhn 校验位验证工具。

#### `LuhnCheck::LuhnCheck`（方法）

```cpp
LuhnCheck()
```

静态类，禁止实例化。

#### `LuhnCheck::Validate`（方法）

```cpp
static bool Validate(StringView digits)
```

验证纯数字串是否满足 Luhn 模 10 校验。

- 参数 `digits`：数字串，不接受空白或其他字符。
- 返回：校验通过返回 true。
## ASL/Cryptography/Mix32.h

#### `Mix32`（类型）

```cpp
class Mix32 final {
```

32 位雪崩混合函数工具。

#### `Mix32::Mix32`（方法）

```cpp
Mix32()
```

静态类，禁止实例化。

#### `Mix32::Apply`（方法）

```cpp
static UInt32 Apply(UInt32 value)
```

执行 MurmurHash3 风格的 32 位雪崩混合（fmix32）。

- 参数 `value`：输入 32 位值。
- 返回：混合后的 32 位值。
## ASL/Cryptography/Mix64.h

#### `Mix64`（类型）

```cpp
class Mix64 final {
```

splitmix64 风格的 64 位雪崩混合。

- 说明：两次乘加 + 三次移位异或即可让单个输入位的改变扩散到全部输出位， 常用于把顺序 ID 打散成均匀分布的哈希值（非加密用途）。
#### `Mix64::Mix64`（方法）

```cpp
Mix64()
```

静态类，禁止实例化。

#### `Mix64::Mix`（方法）

```cpp
static UInt64 Mix(UInt64 value) noexcept
```

混合一个 64 位值。

- 参数 `value`：输入值。
- 返回：混合后的值。
#### `Mix64::MixWithSeed`（方法）

```cpp
static UInt64 MixWithSeed(UInt64 value, UInt64 seed) noexcept
```

带种子的混合。

- 参数 `value`：输入值。
- 参数 `seed`：种子。
- 返回：混合后的值。
#### `Mix64::Avalanche32`（方法）

```cpp
static UInt32 Avalanche32(UInt32 value) noexcept
```

把 32 位值扩散为 32 位（乘加 + 异或移位）。

- 参数 `value`：输入值。
- 返回：混合后的 32 位值。
#### `Mix64::Bounded`（方法）

```cpp
static UInt64 Bounded(UInt64 value, UInt64 range) noexcept
```

映射到区间 [0, range)。

- 参数 `value`：输入值。
- 参数 `range`：区间上界（为 0 返回 0）。
- 返回：映射结果。
## ASL/Cryptography/ModularArithmetic.h

#### `ModularArithmetic`（类型）

```cpp
class ModularArithmetic final {
```

模运算工具工具。

#### `ModularArithmetic::ModularArithmetic`（方法）

```cpp
ModularArithmetic()
```

静态类，禁止实例化。

#### `ModularArithmetic::Gcd`（方法）

```cpp
static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
```

求两个无符号整数的最大公约数。

- 参数 `left`：第一个数。
- 参数 `right`：第二个数。
- 返回：最大公约数。
#### `ModularArithmetic::Add`（方法）

```cpp
static bool Add(UInt64 left, UInt64 right, UInt64 modulus, UInt64& result) noexcept
```

计算 (a + b) mod modulus（防溢出）。

- 参数 `left`：加数。
- 参数 `right`：加数。
- 参数 `modulus`：模数，需大于 0。
- 参数 `result`：输出结果。
- 返回：模数非零返回 true。
#### `ModularArithmetic::Multiply`（方法）

```cpp
static bool Multiply(UInt64 left, UInt64 right, UInt64 modulus, UInt64& result) noexcept
```

计算 (a * b) mod modulus（逐位加倍防溢出）。

- 参数 `left`：乘数。
- 参数 `right`：乘数。
- 参数 `modulus`：模数，需大于 0。
- 参数 `result`：输出结果。
- 返回：模数非零返回 true。
#### `ModularArithmetic::Power`（方法）

```cpp
static bool Power(UInt64 base, UInt64 exponent, UInt64 modulus, UInt64& result) noexcept
```

计算模幂 base^exponent mod modulus。

- 参数 `base`：底数。
- 参数 `exponent`：指数。
- 参数 `modulus`：模数，需大于 0。
- 参数 `result`：输出结果。
- 返回：模数非零返回 true。
#### `ModularArithmetic::Inverse`（方法）

```cpp
static bool Inverse(UInt64 value, UInt64 modulus, UInt64& inverse) noexcept
```

求模逆元（扩展欧几里得，模数需小于 2^63）。

- 参数 `value`：待求逆的值。
- 参数 `modulus`：模数。
- 参数 `inverse`：输出逆元。
- 返回：存在逆元返回 true。
## ASL/Cryptography/MurmurFinalizerLite.h

#### `MurmurFinalizerLite`（类型）

```cpp
class MurmurFinalizerLite final {
```

MurmurHash3 终结混合工具内核。

#### `MurmurFinalizerLite::MurmurFinalizerLite`（方法）

```cpp
MurmurFinalizerLite()
```

静态类，禁止实例化。

#### `MurmurFinalizerLite::Fmix32`（方法）

```cpp
static UInt32 Fmix32(UInt32 value) noexcept
```

32 位 Murmur3 终结混合。

- 参数 `value`：输入值。
- 返回：混合结果。
#### `MurmurFinalizerLite::Fmix64`（方法）

```cpp
static UInt64 Fmix64(UInt64 value) noexcept
```

64 位 Murmur3 终结混合。

- 参数 `value`：输入值。
- 返回：混合结果。
#### `MurmurFinalizerLite::HashBytes`（方法）

```cpp
static UInt32 HashBytes(const UInt8* data, SizeType length, UInt32 seed = 0u) noexcept
```

按 4 字节块计算 Murmur3 风格 32 位摘要。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：初始种子。
- 返回：32 位摘要。
## ASL/Cryptography/OneTimePassword.h

#### `OtpHashMode`（类型）

```cpp
enum class OtpHashMode : UInt8 {
```

TOTP/HOTP 使用的底层摘要算法。

#### `Sha1`（枚举值）

```cpp
Sha1
```

HMAC-SHA1（默认，兼容性最好）。

#### `Sha256`（枚举值）

```cpp
Sha256
```

HMAC-SHA256。

#### `Sha512`（枚举值）

```cpp
Sha512
```

HMAC-SHA512。

#### `HmacForMode`（方法）

```cpp
inline Collections::List<Byte> HmacForMode(OtpHashMode mode, const void* key, SizeType keyLength, const void* data, SizeType dataLength)
```

按 OtpHashMode 派发 HMAC 计算。

- 参数 `mode`：摘要算法。
- 参数 `key`：HMAC 密钥（OTP 共享密钥）。
- 参数 `keyLength`：密钥字节数。
- 参数 `data`：消息字节。
- 参数 `dataLength`：消息字节数。
- 返回：HMAC 摘要字节序列（长度即所选算法的摘要长度）。
#### `FormatCode`（方法）

```cpp
inline String FormatCode(UInt32 value, int digits)
```

把整数按指定位数左侧补零（digits 限制在 1..8）。

- 参数 `value`：动态截断后的整数（小于 10^digits）。
- 参数 `digits`：目标位数（1..8，RFC 允许 6..8）。
- 返回：补零后的口令文本。
#### `AppendDecimal`（方法）

```cpp
inline void AppendDecimal(String& target, Int64 value)
```

把十进制整数追加到字符串（无符号语义，负值按无符号位型输出）。

- 参数 `target`：目标字符串。
- 参数 `value`：要追加的整数。
#### `TryParseCodeText`（方法）

```cpp
inline bool TryParseCodeText(const StringView& text, int digits, UInt32& value)
```

把口令文本解析为整数；含非数字或位数不符时返回 false。

- 参数 `text`：口令文本。
- 参数 `digits`：期望位数。
- 参数 `value`：解析结果。
- 返回：是否解析成功。
#### `ConstantTimeTextEquals`（方法）

```cpp
inline bool ConstantTimeTextEquals(const StringView& left, const StringView& right)
```

常数时间比较两段等长文本；不等长立即 false（位数不匹配不属于秘密差异）。

- 参数 `left`：左侧文本。
- 参数 `right`：右侧文本。
- 返回：内容是否逐字节相同。
#### `DynamicTruncate`（方法）

```cpp
inline UInt32 DynamicTruncate(OtpHashMode mode, const Byte* secret, SizeType secretLength, UInt64 counter)
```

HOTP 核心：对 8 字节大端计数器做 HMAC 后动态截断。

- 参数 `mode`：摘要算法。
- 参数 `secret`：共享密钥。
- 参数 `secretLength`：密钥字节数。
- 参数 `counter`：HOTP 计数器（大端写入消息）。
- 返回：截断后的整数（0 .. 2^31-1），调用方再对 10^digits 取模。
#### `Pow10`（方法）

```cpp
constexpr UInt32 Pow10(int digits) noexcept
```

取 10^digits（digits 限制在 1..9）。

- 参数 `digits`：位数。
- 返回：10 的 digits 次幂。
#### `PercentEncode`（方法）

```cpp
inline String PercentEncode(const StringView& text)
```

URI 组件百分号编码（RFC 3986 unreserved 之外的都转义，空格转 %20）。

- 参数 `text`：待编码文本。
- 返回：编码后文本。
#### `PercentDecode`（方法）

```cpp
inline String PercentDecode(const StringView& text)
```

百分号解码；非法序列原样保留。

- 参数 `text`：待解码文本。
- 返回：解码后文本。
#### `Hotp`（类型）

```cpp
class Hotp final {
```

类型 `Hotp`：职责与用法见下列公开成员。

#### `Hotp::DefaultDigits`（字段）

```cpp
static constexpr int DefaultDigits = 6
```

默认口令位数（RFC 4226 推荐 6）。

#### `Hotp::MaxLookAhead`（字段）

```cpp
static constexpr UInt64 MaxLookAhead = 64
```

验证时允许的最大前瞻窗口（RFC 4226 7.4 节建议 9）。

#### `Hotp::Hotp`（方法）

```cpp
Hotp()
```

构造 `Hotp`：按参数初始化实例。

#### `Hotp::Compute`（方法）

```cpp
static UInt32 Compute(const Byte* secret, SizeType secretLength, UInt64 counter, int digits = DefaultDigits)
```

计算指定计数器的 HOTP 整数值（对 10^digits 取模之后）。

- 参数 `secret`：共享密钥字节。
- 参数 `secretLength`：密钥字节数。
- 参数 `counter`：8 字节大端计数器。
- 参数 `digits`：口令位数（1..8）。
- 返回：口令整数值。
#### `Hotp::ComputeText`（方法）

```cpp
static String ComputeText(const Byte* secret, SizeType secretLength, UInt64 counter, int digits = DefaultDigits)
```

计算指定计数器的 HOTP 文本（左侧补零到 digits 位）。

- 参数 `secret`：共享密钥字节。
- 参数 `secretLength`：密钥字节数。
- 参数 `counter`：8 字节大端计数器。
- 参数 `digits`：口令位数（1..8）。
- 返回：口令文本。
#### `Hotp::TryVerify`（方法）

```cpp
static bool TryVerify(const Byte* secret, SizeType secretLength, const StringView& code, UInt64 counter, int digits = DefaultDigits, UInt64 lookAhead = 0, UInt64* matchedCounter = nullptr)
```

验证口令文本；允许在 lookAhead 窗口内重同步（RFC 4226 7.4）。

- 参数 `secret`：共享密钥字节。
- 参数 `secretLength`：密钥字节数。
- 参数 `code`：待验证口令文本。
- 参数 `counter`：当前计数器。
- 参数 `digits`：口令位数。
- 参数 `lookAhead`：允许前瞻的步数（0 表示只比对 counter 本身）。
- 参数 `matchedCounter`：验证成功时输出实际命中的计数器（应写回服务端状态）。
- 返回：验证是否成功。
#### `Totp`（类型）

```cpp
class Totp final {
```

类型 `Totp`：职责与用法见下列公开成员。

#### `Totp::DefaultPeriodSeconds`（字段）

```cpp
static constexpr Int64 DefaultPeriodSeconds = 30
```

默认时间步长（秒）。

#### `Totp::DefaultStartTime`（字段）

```cpp
static constexpr Int64 DefaultStartTime
```

默认起始时间 T0（Unix 秒，RFC 规定 0）。

#### `Totp::DefaultDigits`（字段）

```cpp
static constexpr int DefaultDigits = 6
```

默认口令位数（RFC 6238 向量用 8，生态常用 6；这里取 6）。

#### `Totp::DefaultWindowSteps`（字段）

```cpp
static constexpr Int64 DefaultWindowSteps = 1
```

默认验证窗口（允许 ±1 个步长的时钟漂移）。

#### `Totp::Totp`（方法）

```cpp
Totp()
```

构造 `Totp`：按参数初始化实例。

#### `Totp::Compute`（方法）

```cpp
static UInt32 Compute(const Byte* secret, SizeType secretLength, Int64 unixTimeSeconds, OtpHashMode mode = OtpHashMode::Sha1, int digits = DefaultDigits, Int64 period = DefaultPeriodSeconds)
```

计算指定时刻的 TOTP 整数值。

- 参数 `secret`：共享密钥字节。
- 参数 `secretLength`：密钥字节数。
- 参数 `unixTimeSeconds`：Unix 时间（秒）。
- 参数 `mode`：摘要算法。
- 参数 `digits`：口令位数（1..8）。
- 参数 `period`：时间步长（秒，必须为正）。
- 返回：口令整数值。
#### `Totp::ComputeText`（方法）

```cpp
static String ComputeText(const Byte* secret, SizeType secretLength, Int64 unixTimeSeconds, OtpHashMode mode = OtpHashMode::Sha1, int digits = DefaultDigits, Int64 period = DefaultPeriodSeconds)
```

计算指定时刻的 TOTP 文本（左侧补零）。

- 参数 `secret`：共享密钥字节。
- 参数 `secretLength`：密钥字节数。
- 参数 `unixTimeSeconds`：Unix 时间（秒）。
- 参数 `mode`：摘要算法。
- 参数 `digits`：口令位数（1..8）。
- 参数 `period`：时间步长（秒）。
- 返回：口令文本。
#### `Totp::TryVerify`（方法）

```cpp
static bool TryVerify(const Byte* secret, SizeType secretLength, const StringView& code, Int64 unixTimeSeconds, OtpHashMode mode = OtpHashMode::Sha1, int digits = DefaultDigits, Int64 period = DefaultPeriodSeconds, Int64 windowSteps = DefaultWindowSteps, Int64* matchedTime = nullptr)
```

验证口令文本；允许 ±windowSteps 个步长的时钟漂移。

- 参数 `secret`：共享密钥字节。
- 参数 `secretLength`：密钥字节数。
- 参数 `code`：待验证口令文本。
- 参数 `unixTimeSeconds`：当前 Unix 时间（秒）。
- 参数 `mode`：摘要算法。
- 参数 `digits`：口令位数。
- 参数 `period`：时间步长（秒）。
- 参数 `windowSteps`：允许的漂移步数（非负）。
- 参数 `matchedTime`：验证成功时输出实际命中的时间（秒）。
- 返回：验证是否成功。
#### `Totp::RemainingSeconds`（方法）

```cpp
static Int64 RemainingSeconds(Int64 unixTimeSeconds, Int64 period = DefaultPeriodSeconds) noexcept
```

当前步长内剩余秒数（倒计时用；period <= 0 时返回 0）。

- 参数 `unixTimeSeconds`：Unix 时间（秒）。
- 参数 `period`：时间步长（秒）。
- 返回：距离下一个步长开始的秒数。
#### `Totp::TimeStep`（方法）

```cpp
static Int64 TimeStep(Int64 unixTimeSeconds, Int64 period) noexcept
```

把 Unix 时间换算成步数 T = (t - T0) / period。

- 参数 `unixTimeSeconds`：Unix 时间（秒）。
- 参数 `period`：时间步长（秒）。
- 返回：步数；时间早于 T0 时返回负值。
#### `OtpSecret`（类型）

```cpp
class OtpSecret final {
```

类型 `OtpSecret`：职责与用法见下列公开成员。

#### `OtpSecret::RecommendedBytes`（字段）

```cpp
static constexpr SizeType RecommendedBytes = 20
```

推荐的密钥字节数（RFC 4226 4 节：至少 16 字节，推荐 20+）。

#### `OtpSecret::OtpSecret`（方法）

```cpp
OtpSecret()
```

构造 `OtpSecret`：按参数初始化实例。

#### `OtpSecret::Generate`（方法）

```cpp
static Collections::List<Byte> Generate(SizeType byteCount = RecommendedBytes)
```

用系统安全随机数生成共享密钥。

- 参数 `byteCount`：密钥字节数（默认 20）。
- 返回：密钥字节序列。
#### `OtpSecret::EncodeBase32`（方法）

```cpp
static String EncodeBase32(const Byte* secret, SizeType length)
```

把密钥编码成 otpauth:// URI 使用的 Base32 文本（无填充）。

- 参数 `secret`：密钥字节。
- 参数 `length`：密钥字节数。
- 返回：Base32 文本。
#### `OtpSecret::TryDecodeBase32`（方法）

```cpp
static bool TryDecodeBase32(const StringView& text, Collections::List<Byte>& output)
```

解析 Base32 文本（自动忽略大小写与填充）。

- 参数 `text`：Base32 文本。
- 参数 `output`：输出密钥字节。
- 返回：是否解析成功。
#### `OtpAuthInfo`（类型）

```cpp
struct OtpAuthInfo {
```

otpauth:// URI 解析结果。

#### `OtpAuthInfo::IsTotp`（字段）

```cpp
bool IsTotp = true
```

true 为 totp，false 为 hotp。

#### `OtpAuthInfo::Label`（字段）

```cpp
String Label
```

标签（"Issuer:Account" 或裸账户名，已做百分号解码）。

#### `OtpAuthInfo::Issuer`（字段）

```cpp
String Issuer
```

签发方（issuer 参数；缺失时回退到标签前缀）。

#### `OtpAuthInfo::Account`（字段）

```cpp
String Account
```

账户名（标签冒号之后的部分；无冒号即整段标签）。

#### `OtpAuthInfo::Secret`（字段）

```cpp
String Secret
```

Base32 密钥文本（原样保存）。

#### `OtpAuthInfo::Digits`（字段）

```cpp
int Digits = 6
```

口令位数。

#### `OtpAuthInfo::Period`（字段）

```cpp
Int64 Period = Totp::DefaultPeriodSeconds
```

TOTP 时间步长（秒）；HOTP 忽略。

#### `OtpAuthInfo::Mode`（字段）

```cpp
OtpHashMode Mode = OtpHashMode::Sha1
```

摘要算法。

#### `OtpAuthInfo::Counter`（字段）

```cpp
UInt64 Counter
```

HOTP 初始计数器（totp 忽略）。

#### `OtpAuthUri`（类型）

```cpp
class OtpAuthUri final {
```

类型 `OtpAuthUri`：职责与用法见下列公开成员。

#### `OtpAuthUri::OtpAuthUri`（方法）

```cpp
OtpAuthUri()
```

构造 `OtpAuthUri`：按参数初始化实例。

#### `OtpAuthUri::Build`（方法）

```cpp
static String Build(bool isTotp, const StringView& issuer, const StringView& account, const StringView& base32Secret, int digits = Totp::DefaultDigits, Int64 period = Totp::DefaultPeriodSeconds, OtpHashMode mode = OtpHashMode::Sha1, UInt64 counter = 0)
```

构造 otpauth:// URI。

- 参数 `isTotp`：true 为 totp，false 为 hotp。
- 参数 `issuer`：签发方名称（会同时写进标签与 issuer 参数）。
- 参数 `account`：账户名（如邮箱）。
- 参数 `base32Secret`：Base32 密钥文本。
- 参数 `digits`：口令位数。
- 参数 `period`：TOTP 时间步长（秒）。
- 参数 `mode`：摘要算法。
- 参数 `counter`：HOTP 初始计数器（isTotp=false 时使用）。
- 返回：形如 `otpauth://totp/Issuer:Account?secret=...&issuer=...` 的 URI 文本。
#### `OtpAuthUri::TryParse`（方法）

```cpp
static bool TryParse(const StringView& uri, OtpAuthInfo& info)
```

解析 otpauth:// URI；不识别的算法/参数组合返回 false。

- 参数 `uri`：URI 文本。
- 参数 `info`：输出解析结果。
- 返回：是否解析成功。
## ASL/Cryptography/Operations.h

#### `CryptographicOperations`（类型）

```cpp
class CryptographicOperations final {
```

类型 `CryptographicOperations`：职责与用法见下列公开成员。

#### `CryptographicOperations::FixedTimeEquals`（方法）

```cpp
static bool FixedTimeEquals(const void* left, const void* right, SizeType length) noexcept
```

常量时间比较；长度不同直接返回 false（长度本身不是秘密）

#### `CryptographicOperations::ClearMemory`（方法）

```cpp
static void ClearMemory(void* destination, SizeType length) noexcept
```

擦除敏感内存（不会被编译器优化掉） 注意：.NET 里这个方法叫 ZeroMemory，但 Windows SDK 把 ZeroMemory 定义 成了 RtlZeroMemory 的宏，同名函数会被预处理器改写；这里改名为 ClearMemory，语义完全相同。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomNumberGenerator`（类型）

```cpp
class RandomNumberGenerator final {
```

类型 `RandomNumberGenerator`：职责与用法见下列公开成员。

#### `RandomNumberGenerator::Fill`（方法）

```cpp
static void Fill(void* destination, SizeType length)
```

提供 `Fill` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomNumberGenerator::GetBytes`（方法）

```cpp
static Collections::List<Byte> GetBytes(SizeType length)
```

获取 `GetBytes` 对应的值；只读，不改变对象状态。

- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RandomNumberGenerator::GetInt32`（方法）

```cpp
static Int32 GetInt32(Int32 fromInclusive, Int32 toExclusive)
```

[fromInclusive, toExclusive) 内的均匀整数；越界抛 ArgumentOutOfRange

- 参数 `fromInclusive`：其类型与用途由方法签名决定。
- 参数 `toExclusive`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RandomNumberGenerator::GetUInt64`（方法）

```cpp
static UInt64 GetUInt64()
```

获取 `GetUInt64` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Cryptography/ParityCheck.h

#### `ParityCheck`（类型）

```cpp
class ParityCheck final {
```

奇偶校验位计算工具。

#### `ParityCheck::ParityCheck`（方法）

```cpp
ParityCheck()
```

静态类，禁止实例化。

#### `ParityCheck::ParityBit`（方法）

```cpp
static UInt8 ParityBit(UInt32 value) noexcept
```

计算 32 位值的奇偶校验位（1 的个数为奇数时返回 1）。

- 参数 `value`：输入值。
- 返回：0 或 1。
#### `ParityCheck::IsEven`（方法）

```cpp
static bool IsEven(UInt32 value) noexcept
```

判断 32 位值是否具有偶数个 1。

- 参数 `value`：输入值。
- 返回：偶校验成立返回 true。
#### `ParityCheck::FoldParity`（方法）

```cpp
static UInt8 FoldParity(UInt64 value) noexcept
```

计算 64 位值全部字节合并后的奇偶校验位。

- 参数 `value`：输入值。
- 返回：0 或 1。
## ASL/Cryptography/Pbkdf2.h

#### `GetName`（方法）

```cpp
inline const char* GetName(HashAlgorithmName algorithm) noexcept
```

获取 `GetName` 对应的值；只读，不改变对象状态。

- 参数 `algorithm`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TryParseHashAlgorithmName`（方法）

```cpp
inline bool TryParseHashAlgorithmName(const String& name, HashAlgorithmName& result) noexcept
```

函数 `TryParseHashAlgorithmName`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `HashInfo`（类型）

```cpp
struct HashInfo {
```

统一 Hash.h 系列（DigestSize/BlockSize）与 Sha3.h 海绵（DigestSizeBytes/Rate）

#### `HashInfo::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = Hasher::DigestSize
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `HashInfo::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = Hasher::BlockSize
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `HashInfo`（类型）

```cpp
struct HashInfo<KeccakSponge<Rate, Suffix, Digest>> {
```

类型 `HashInfo`：职责与用法见下列公开成员。

#### `HashInfo::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = Digest
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `HashInfo::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = Rate; // HMAC-SHA3 的块大小 = sponge rate
```

字段 `BlockSize`：保存所属类型的状态。

#### `Prf`（类型）

```cpp
class Prf {
```

可复用的 HMAC-PRF：key pad 构造一次，之后可多次 Compute

#### `Prf::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = HashInfo<Hasher>::DigestSize
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `Prf::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = HashInfo<Hasher>::BlockSize
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Prf::Prf`（方法）

```cpp
explicit Prf(const void* key, SizeType keyLength) noexcept
```

提供 `Prf` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `keyLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Prf::Compute`（方法）

```cpp
void Compute(const void* a, SizeType aLength, const void* b, SizeType bLength, Byte output[DigestSize]) const noexcept
```

计算 HMAC(key, a || b)，a/b 都可以为空

#### `Pbkdf2Core`（类型）

```cpp
class Pbkdf2Core {
```

类型 `Pbkdf2Core`：职责与用法见下列公开成员。

#### `Pbkdf2Core::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = Pbkdf2Detail::HashInfo<Hasher>::DigestSize
```

保存 `DigestSize` 的状态；类型与取值范围见声明。

#### `Pbkdf2Core::ComputeBlock`（方法）

```cpp
static void ComputeBlock(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt32 iterations, UInt32 blockIndex, Byte output[DigestSize]) noexcept
```

生成第 blockIndex 个（1-based）输出块 T_i

#### `Pbkdf2Core::Derive`（方法）

```cpp
static void Derive(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt32 iterations, Byte* output, SizeType outputLength)
```

一次性派生 outputLength 字节（对应 .NET 的静态 Pbkdf2）

#### `Pbkdf2Core::Derive`（方法）

```cpp
static Collections::List<Byte> Derive( const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt32 iterations, SizeType outputLength)
```

函数 `Derive`：按参数完成对应操作。

- 参数 `password`：输入参数 `password`。
- 参数 `passwordLength`：输入参数 `passwordLength`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `outputLength`：输入参数 `outputLength`。
- 返回：操作结果。
#### `Rfc2898DeriveBytes`（类型）

```cpp
class Rfc2898DeriveBytes {
```

类型 `Rfc2898DeriveBytes`：职责与用法见下列公开成员。

#### `Rfc2898DeriveBytes::MaxDigestSize`（字段）

```cpp
static constexpr SizeType MaxDigestSize = 64; // SHA-512 / SHA3-512
```

字段 `MaxDigestSize`：保存所属类型的状态。

#### `Rfc2898DeriveBytes::DefaultIterations`（字段）

```cpp
static constexpr UInt32 DefaultIterations = 1000
```

保存 `DefaultIterations` 的状态；类型与取值范围见声明。

#### `Rfc2898DeriveBytes::Rfc2898DeriveBytes`（方法）

```cpp
Rfc2898DeriveBytes(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt32 iterations = DefaultIterations, HashAlgorithmName hashAlgorithm = HashAlgorithmName::Sha256) : iterationCount(0) , algorithm(HashAlgorithmName::Sha256) , nextBlockIndex(1) , digestSize(...
```

构造 `Rfc2898DeriveBytes`：按参数初始化实例。

- 参数 `password`：输入参数 `password`。
- 参数 `passwordLength`：输入参数 `passwordLength`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `hashAlgorithm`：输入参数 `hashAlgorithm`。
#### `Rfc2898DeriveBytes::Initialize`（方法）

```cpp
Initialize(password, passwordLength, salt, saltLength, iterations, hashAlgorithm)
```

函数 `Initialize`：按参数完成对应操作。

- 参数 `password`：输入参数 `password`。
- 参数 `passwordLength`：输入参数 `passwordLength`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `hashAlgorithm`：输入参数 `hashAlgorithm`。
- 返回：操作结果。
#### `Rfc2898DeriveBytes::Rfc2898DeriveBytes`（方法）

```cpp
Rfc2898DeriveBytes(const String& password, const void* salt, SizeType saltLength, UInt32 iterations = DefaultIterations, HashAlgorithmName hashAlgorithm = HashAlgorithmName::Sha256) : Rfc2898DeriveBytes(password.CStr(), password.Length(), salt, saltLength, iterations, hashAlgorithm)
```

构造 `Rfc2898DeriveBytes`：按参数初始化实例。

- 参数 `password`：输入参数 `password`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `hashAlgorithm`：输入参数 `hashAlgorithm`。
#### `Rfc2898DeriveBytes::Rfc2898DeriveBytes`（方法）

```cpp
Rfc2898DeriveBytes(const char* password, const void* salt, SizeType saltLength, UInt32 iterations = DefaultIterations, HashAlgorithmName hashAlgorithm = HashAlgorithmName::Sha256) : Rfc2898DeriveBytes(String(password), salt, saltLength, iterations, hashAlgorithm)
```

构造 `Rfc2898DeriveBytes`：按参数初始化实例。

- 参数 `password`：输入参数 `password`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `hashAlgorithm`：输入参数 `hashAlgorithm`。
#### `Rfc2898DeriveBytes::GetBytes`（方法）

```cpp
Collections::List<Byte> GetBytes(SizeType count)
```

取出后续 count 字节；多次调用得到连续的块序列

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rfc2898DeriveBytes::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rfc2898DeriveBytes::IterationCount`（方法）

```cpp
UInt32 IterationCount() const noexcept
```

提供 `IterationCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rfc2898DeriveBytes::SetIterationCount`（方法）

```cpp
void SetIterationCount(UInt32 value)
```

设置 `SetIterationCount` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rfc2898DeriveBytes::HashAlgorithm`（方法）

```cpp
HashAlgorithmName HashAlgorithm() const noexcept
```

提供 `HashAlgorithm` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rfc2898DeriveBytes::SetHashAlgorithm`（方法）

```cpp
void SetHashAlgorithm(HashAlgorithmName value)
```

设置 `SetHashAlgorithm` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rfc2898DeriveBytes::Salt`（方法）

```cpp
const Collections::List<Byte>& Salt() const noexcept
```

提供 `Salt` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rfc2898DeriveBytes::SetSalt`（方法）

```cpp
void SetSalt(const void* salt, SizeType saltLength)
```

设置 `SetSalt` 对应的值；校验与副作用见实现。

- 参数 `salt`：其类型与用途由方法签名决定。
- 参数 `saltLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rfc2898DeriveBytes::Pbkdf2`（方法）

```cpp
static Collections::List<Byte> Pbkdf2( const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt32 iterations, HashAlgorithmName algorithm, SizeType outputLength)
```

函数 `Pbkdf2`：按参数完成对应操作。

- 参数 `password`：输入参数 `password`。
- 参数 `passwordLength`：输入参数 `passwordLength`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `algorithm`：输入参数 `algorithm`。
- 参数 `outputLength`：输入参数 `outputLength`。
- 返回：操作结果。
#### `Rfc2898DeriveBytes::Pbkdf2`（方法）

```cpp
static Collections::List<Byte> Pbkdf2( const String& password, const void* salt, SizeType saltLength, UInt32 iterations, HashAlgorithmName algorithm, SizeType outputLength)
```

函数 `Pbkdf2`：按参数完成对应操作。

- 参数 `password`：输入参数 `password`。
- 参数 `salt`：输入参数 `salt`。
- 参数 `saltLength`：输入参数 `saltLength`。
- 参数 `iterations`：输入参数 `iterations`。
- 参数 `algorithm`：输入参数 `algorithm`。
- 参数 `outputLength`：输入参数 `outputLength`。
- 返回：操作结果。
#### `Cryptography::HashAlgorithmName`（别名）

```cpp
using Cryptography::HashAlgorithmName
```

别名 `Cryptography::HashAlgorithmName`：等价于声明中的目标类型。

#### `Cryptography::Rfc2898DeriveBytes`（别名）

```cpp
using Cryptography::Rfc2898DeriveBytes
```

别名 `Cryptography::Rfc2898DeriveBytes`：等价于声明中的目标类型。

## ASL/Cryptography/Pem.h

#### `PemHeader`（类型）

```cpp
struct PemHeader {
```

一条 RFC 1421 头部（如 `Proc-Type: 4,ENCRYPTED`）。

#### `PemHeader::Name`（字段）

```cpp
String Name
```

头部名（保留原始大小写）。

#### `PemHeader::Value`（字段）

```cpp
String Value
```

头部值（已去掉首尾空白）。

#### `PemBlock`（类型）

```cpp
class PemBlock final {
```

一个 PEM / ASCII armor 块。

#### `PemBlock::Label`（字段）

```cpp
String Label
```

块标签，如 `CERTIFICATE`、`PGP MESSAGE`。

#### `PemBlock::Headers`（字段）

```cpp
Collections::List<PemHeader> Headers
```

RFC 1421 头部；普通 PEM 通常为空。

#### `PemBlock::Data`（字段）

```cpp
Collections::List<Byte> Data
```

Base64 解码后的正文。

#### `PemBlock::HasChecksum`（字段）

```cpp
bool HasChecksum = false
```

块内是否带有 "=CRC" 校验行。

#### `PemBlock::ChecksumValid`（字段）

```cpp
bool ChecksumValid = false
```

校验行是否与正文 CRC-24 一致（无校验行时恒为 false）。

#### `PemBlock::FindHeader`（方法）

```cpp
const String* FindHeader(StringView name) const
```

按名称查找头部（ASCII 大小写不敏感）。

- 参数 `name`：头部名。
- 返回：值指针；不存在返回 nullptr。
#### `PemBlock::HeaderValue`（方法）

```cpp
String HeaderValue(StringView name) const
```

取头部值（不存在返回空串）。

- 参数 `name`：头部名。
- 返回：头部值。
#### `PemBlock::SetHeader`（方法）

```cpp
void SetHeader(StringView name, StringView value)
```

设置头部（存在则覆盖值，否则追加）。

- 参数 `name`：头部名。
- 参数 `value`：头部值。
#### `PemBlock::RemoveHeader`（方法）

```cpp
bool RemoveHeader(StringView name)
```

删除指定头部。

- 参数 `name`：头部名。
- 返回：删除成功返回 true。
#### `PemBlock::IsEncrypted`（方法）

```cpp
bool IsEncrypted() const
```

是否为加密块：`Proc-Type` 含 ENCRYPTED 或存在 `DEK-Info`。

- 返回：加密返回 true。
#### `PemBlock::EqualsIgnoreCase`（方法）

```cpp
static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
```

ASCII 大小写不敏感比较。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：相等返回 true。
#### `PemBlock::ContainsIgnoreCase`（方法）

```cpp
static bool ContainsIgnoreCase(StringView text, StringView pattern) noexcept
```

ASCII 大小写不敏感子串查找。

- 参数 `text`：被查找文本。
- 参数 `pattern`：模式（非空）。
- 返回：包含返回 true。
#### `PemOptions`（类型）

```cpp
struct PemOptions {
```

PEM 生成选项。

#### `PemOptions::LineWidth`（字段）

```cpp
SizeType LineWidth = 64
```

Base64 每行字符数；0 表示不换行，非 0 时钳制到 [4, 76]。

#### `PemOptions::UseCrlf`（字段）

```cpp
bool UseCrlf = false
```

使用 CRLF 换行（默认 LF）。

#### `PemOptions::WriteHeaders`（字段）

```cpp
bool WriteHeaders = true
```

写出 RFC 1421 头部段。

#### `PemOptions::IncludeChecksum`（字段）

```cpp
bool IncludeChecksum = false
```

在正文之后写出 PGP 风格 "=CRC" 校验行。

#### `PemOptions::BlockSpacing`（字段）

```cpp
SizeType BlockSpacing
```

块之间插入的空行数（`EncodeAll` 使用）。

#### `Pem`（类型）

```cpp
class Pem final {
```

PEM / ASCII armor 编解码器。

#### `Pem::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Collections::List<PemBlock>& blocks)
```

解析文本中的全部块。

- 参数 `text`：输入文本，可含 BEGIN 之前的无关文本。
- 参数 `blocks`：输出列表；解析失败时保持不变。
- 返回：至少解析出一个块且所有块合法时返回 true。
#### `Pem::TryParseFirst`（方法）

```cpp
static bool TryParseFirst(StringView text, PemBlock& block)
```

解析第一个块。

- 参数 `text`：输入文本。
- 参数 `block`：输出块；失败时保持不变。
- 返回：成功返回 true。
#### `Pem::IsValidLabel`（方法）

```cpp
static bool IsValidLabel(StringView label) noexcept
```

校验标签是否可写回文本：非空、可打印 ASCII、不含 '-'、首尾无空白。

- 参数 `label`：标签。
- 返回：合法返回 true。
#### `Pem::Encode`（方法）

```cpp
static String Encode(const PemBlock& block, const PemOptions& options = PemOptions())
```

生成单个块的文本（末尾带一个换行）。

- 参数 `block`：块。
- 参数 `options`：生成选项。
- 返回：PEM 文本；标签非法时返回空串。
#### `Pem::EncodeAll`（方法）

```cpp
static String EncodeAll(const Collections::List<PemBlock>& blocks, const PemOptions& options = PemOptions())
```

生成多个块的文本。

- 参数 `blocks`：块列表。
- 参数 `options`：生成选项。
- 返回：PEM 文本；任一标签非法时返回空串。
#### `Pem::Crc24`（方法）

```cpp
static UInt32 Crc24(const void* data, SizeType length) noexcept
```

PGP / OpenSSL ASCII armor 使用的 CRC-24（初值 0xB704CE）。

- 参数 `data`：数据指针，可为空（此时长度应为 0）。
- 参数 `length`：字节数。
- 返回：24 位校验值。
## ASL/Cryptography/Poly1305.h

#### `PolyLoad32`（方法）

```cpp
inline UInt32 PolyLoad32(const Byte* source) noexcept
```

执行 `PolyLoad32` 定义的操作；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PolyStore32`（方法）

```cpp
inline void PolyStore32(Byte* destination, UInt32 value) noexcept
```

执行 `PolyStore32` 定义的操作；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PolyStore64`（方法）

```cpp
inline void PolyStore64(Byte* destination, UInt64 value) noexcept
```

执行 `PolyStore64` 定义的操作；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Poly1305`（类型）

```cpp
class Poly1305 {
```

Poly1305 消息认证码（一次性密钥 32 字节，标签 16 字节）

#### `Poly1305::KeySize`（字段）

```cpp
static constexpr SizeType KeySize = 32
```

保存 `KeySize` 的状态；类型与取值范围见声明。

#### `Poly1305::TagSize`（字段）

```cpp
static constexpr SizeType TagSize = 16
```

保存 `TagSize` 的状态；类型与取值范围见声明。

#### `Poly1305::LimbMask`（字段）

```cpp
static constexpr UInt32 LimbMask = 0x03FFFFFFu
```

保存 `LimbMask` 的状态；类型与取值范围见声明。

#### `Poly1305::Poly1305`（方法）

```cpp
Poly1305() noexcept
```

提供 `Poly1305` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Poly1305::Poly1305`（方法）

```cpp
explicit Poly1305(const Byte key[KeySize]) noexcept
```

构造 `Poly1305`：按参数初始化实例。

- 参数 `key`：输入参数 `key`。
#### `Poly1305::Reset`（方法）

```cpp
void Reset(const Byte key[KeySize]) noexcept
```

函数 `Reset`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `Poly1305::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Poly1305::Final`（方法）

```cpp
void Final(Byte tag[TagSize]) noexcept
```

函数 `Final`：按参数完成对应操作。

- 参数 `tag`：输入参数 `tag`。
- 返回：操作结果。
#### `Poly1305::Compute`（方法）

```cpp
static void Compute(const Byte key[KeySize], const void* data, SizeType length, Byte tag[TagSize]) noexcept
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `tag`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Poly1305::Verify`（方法）

```cpp
static bool Verify(const Byte key[KeySize], const void* data, SizeType length, const Byte tag[TagSize]) noexcept
```

一步式常量时间校验：标签匹配返回 true。

- 参数 `key`：一次性密钥（32 字节）。
- 参数 `data`：消息字节。
- 参数 `length`：消息长度。
- 参数 `tag`：待校验的 16 字节标签。
- 返回：标签与计算值一致时为 true。
#### `Cryptography::Poly1305`（别名）

```cpp
using Cryptography::Poly1305
```

别名 `Cryptography::Poly1305`：等价于声明中的目标类型。

## ASL/Cryptography/Random.h

#### `SplitMix64`（类型）

```cpp
class SplitMix64 {
```

类型 `SplitMix64`：职责与用法见下列公开成员。

#### `SplitMix64::SplitMix64`（方法）

```cpp
explicit SplitMix64(UInt64 seed) noexcept : state(seed)
```

提供 `SplitMix64` 相关的功能；具体语义见实现。

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SplitMix64::Next`（方法）

```cpp
UInt64 Next() noexcept
```

提供 `Next` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Xoshiro256StarStar`（类型）

```cpp
class Xoshiro256StarStar {
```

类型 `Xoshiro256StarStar`：职责与用法见下列公开成员。

#### `Xoshiro256StarStar::Xoshiro256StarStar`（方法）

```cpp
explicit Xoshiro256StarStar(UInt64 seed = 0x123456789ABCDEFull)
```

提供 `Xoshiro256StarStar` 相关的功能；具体语义见实现。

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Xoshiro256StarStar::Next`（方法）

```cpp
UInt64 Next() noexcept
```

提供 `Next` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Xoshiro256StarStar::NextBelow`（方法）

```cpp
UInt64 NextBelow(UInt64 bound) noexcept
```

生成 [0, bound) 内的整数（拒绝采样，避免取模偏差）

- 参数 `bound`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Xoshiro256StarStar::NextInt64`（方法）

```cpp
Int64 NextInt64(Int64 minimum, Int64 maximum)
```

生成 [min, max] 内的整数

- 参数 `minimum`：其类型与用途由方法签名决定。
- 参数 `maximum`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Xoshiro256StarStar::NextDouble`（方法）

```cpp
double NextDouble() noexcept
```

生成 [0, 1) 内的 double

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Xoshiro256StarStar::FillBytes`（方法）

```cpp
void FillBytes(void* destination, SizeType length) noexcept
```

提供 `FillBytes` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pcg32`（类型）

```cpp
class Pcg32 {
```

类型 `Pcg32`：职责与用法见下列公开成员。

#### `Pcg32::Pcg32`（方法）

```cpp
explicit Pcg32(UInt64 seed = 0x853C49E6748FEA9Bull, UInt64 sequence = 0xDA3E39CB94B95BDBull) : state(0) , increment((sequence << 1) | 1)
```

提供 `Pcg32` 相关的功能；具体语义见实现。

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 参数 `sequence`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pcg32::Next`（方法）

```cpp
UInt32 Next() noexcept
```

提供 `Next` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pcg32::NextBelow`（方法）

```cpp
UInt32 NextBelow(UInt32 bound) noexcept
```

提供 `NextBelow` 相关的功能；具体语义见实现。

- 参数 `bound`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemRandom`（类型）

```cpp
class SystemRandom {
```

类型 `SystemRandom`：职责与用法见下列公开成员。

#### `SystemRandom::FillBytes`（方法）

```cpp
static void FillBytes(void* destination, SizeType length)
```

用操作系统熵源填充缓冲区

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemRandom::NextUInt64`（方法）

```cpp
static UInt64 NextUInt64()
```

生成一个 64 位随机数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemRandom::NextInt64`（方法）

```cpp
static Int64 NextInt64(Int64 minimum, Int64 maximum)
```

生成 [minimum, maximum] 内的整数

- 参数 `minimum`：其类型与用途由方法签名决定。
- 参数 `maximum`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random`（类型）

```cpp
class Random {
```

类型 `Random`：职责与用法见下列公开成员。

#### `Random::Random`（方法）

```cpp
Random() : generator(SystemRandom::NextUInt64())
```

提供 `Random` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Random`（方法）

```cpp
explicit Random(UInt64 seed) : generator(seed)
```

提供 `Random` 相关的功能；具体语义见实现。

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Reseed`（方法）

```cpp
void Reseed() noexcept
```

提供 `Reseed` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Next`（方法）

```cpp
UInt64 Next() noexcept
```

提供 `Next` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextInt64`（方法）

```cpp
Int64 NextInt64(Int64 minimum, Int64 maximum)
```

提供 `NextInt64` 相关的功能；具体语义见实现。

- 参数 `minimum`：其类型与用途由方法签名决定。
- 参数 `maximum`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextDouble`（方法）

```cpp
double NextDouble() noexcept
```

提供 `NextDouble` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::FillBytes`（方法）

```cpp
void FillBytes(void* destination, SizeType length) noexcept
```

提供 `FillBytes` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Cryptography/RotateBits.h

#### `RotateBits`（类型）

```cpp
class RotateBits final {
```

整数位循环旋转工具。

#### `RotateBits::RotateBits`（方法）

```cpp
RotateBits()
```

静态类，禁止实例化。

#### `RotateBits::Rotl32`（方法）

```cpp
static UInt32 Rotl32(UInt32 value, UInt32 shift) noexcept
```

32 位值循环左移，移位量按 32 取模。

- 参数 `value`：输入值。
- 参数 `shift`：左移位数。
- 返回：旋转结果。
#### `RotateBits::Rotr32`（方法）

```cpp
static UInt32 Rotr32(UInt32 value, UInt32 shift) noexcept
```

32 位值循环右移，移位量按 32 取模。

- 参数 `value`：输入值。
- 参数 `shift`：右移位数。
- 返回：旋转结果。
#### `RotateBits::Rotl64`（方法）

```cpp
static UInt64 Rotl64(UInt64 value, UInt32 shift) noexcept
```

64 位值循环左移，移位量按 64 取模。

- 参数 `value`：输入值。
- 参数 `shift`：左移位数。
- 返回：旋转结果。
#### `RotateBits::Rotr64`（方法）

```cpp
static UInt64 Rotr64(UInt64 value, UInt32 shift) noexcept
```

64 位值循环右移，移位量按 64 取模。

- 参数 `value`：输入值。
- 参数 `shift`：右移位数。
- 返回：旋转结果。
## ASL/Cryptography/Rsa.h

#### `RsaPrimitives`（类型）

```cpp
class RsaPrimitives {
```

类型 `RsaPrimitives`：职责与用法见下列公开成员。

#### `RsaPrimitives::BytesToInteger`（方法）

```cpp
static Mathematics::BigInt BytesToInteger(const Byte* data, SizeType length)
```

大端字节串 → 非负大整数

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPrimitives::IntegerToBytes`（方法）

```cpp
static void IntegerToBytes(const Mathematics::BigInt& value, Byte* output, SizeType length)
```

非负大整数 → 定长大端字节串

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPublicKey`（类型）

```cpp
class RsaPublicKey {
```

类型 `RsaPublicKey`：职责与用法见下列公开成员。

#### `RsaPublicKey::n`（字段）

```cpp
Mathematics::BigInt Modulus; // n
```

字段 `n`：保存所属类型的状态。

#### `RsaPublicKey::e`（字段）

```cpp
Mathematics::BigInt Exponent; // e
```

字段 `e`：保存所属类型的状态。

#### `RsaPublicKey::RsaPublicKey`（方法）

```cpp
RsaPublicKey()
```

提供 `RsaPublicKey` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPublicKey::RsaPublicKey`（方法）

```cpp
RsaPublicKey(Mathematics::BigInt modulus, Mathematics::BigInt exponent) : Modulus(std::move(modulus)) , Exponent(std::move(exponent))
```

提供 `RsaPublicKey` 相关的功能；具体语义见实现。

- 参数 `modulus`：其类型与用途由方法签名决定。
- 参数 `exponent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPublicKey::ModulusSize`（方法）

```cpp
SizeType ModulusSize() const
```

模长（字节）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPublicKey::EncryptInteger`（方法）

```cpp
Mathematics::BigInt EncryptInteger(const Mathematics::BigInt& message) const
```

原始 RSA 运算：c = m^e mod n

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPublicKey::VerifyHash`（方法）

```cpp
bool VerifyHash(const Byte* digest, SizeType digestLength, const Mathematics::BigInt& signature) const
```

验证签名：恢复摘要并比对

#### `RsaPrivateKey`（类型）

```cpp
class RsaPrivateKey {
```

类型 `RsaPrivateKey`：职责与用法见下列公开成员。

#### `RsaPrivateKey::n`（字段）

```cpp
Mathematics::BigInt Modulus; // n = p·q
```

字段 `n`：保存所属类型的状态。

#### `RsaPrivateKey::e`（字段）

```cpp
Mathematics::BigInt PublicExponent; // e
```

字段 `e`：保存所属类型的状态。

#### `RsaPrivateKey::d`（字段）

```cpp
Mathematics::BigInt PrivateExponent;// d
```

字段 `d`：保存所属类型的状态。

#### `RsaPrivateKey::p`（字段）

```cpp
Mathematics::BigInt Prime1; // p
```

字段 `p`：保存所属类型的状态。

#### `RsaPrivateKey::q`（字段）

```cpp
Mathematics::BigInt Prime2; // q
```

字段 `q`：保存所属类型的状态。

#### `RsaPrivateKey::RsaPrivateKey`（方法）

```cpp
RsaPrivateKey()
```

提供 `RsaPrivateKey` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPrivateKey::ModulusSize`（方法）

```cpp
SizeType ModulusSize() const
```

提供 `ModulusSize` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPrivateKey::DecryptInteger`（方法）

```cpp
Mathematics::BigInt DecryptInteger(const Mathematics::BigInt& cipher) const
```

原始 RSA 运算：m = c^d mod n（带 CRT 加速）

- 参数 `cipher`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPrivateKey::SignHash`（方法）

```cpp
Mathematics::BigInt SignHash(const Byte* digest, SizeType digestLength) const
```

对摘要签名（PKCS#1 v1.5：0x00 01 FF..FF 00 || DigestInfo）

- 参数 `digest`：其类型与用途由方法签名决定。
- 参数 `digestLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPrivateKey::GetPublicKey`（方法）

```cpp
RsaPublicKey GetPublicKey() const
```

提取公钥

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RsaPss`（类型）

```cpp
class RsaPss {
```

类型 `RsaPss`：职责与用法见下列公开成员。

#### `RsaPss::MaskGenerate`（方法）

```cpp
static Collections::List<Byte> MaskGenerate(const Byte* seed, SizeType seedLength, SizeType maskLength)
```

MGF1（掩码生成函数）：T = Hash(seed || counter)，counter 为 4 字节大端

#### `RsaPss::Encode`（方法）

```cpp
static bool Encode(const Byte* hash, SizeType hashLength, SizeType emBits, const Byte* salt, SizeType saltLength, Collections::List<Byte>& encoded)
```

EMSA-PSS 编码。emBits = 模数位数 - 1；失败（盐放不下）返回 false

#### `RsaPss::Verify`（方法）

```cpp
static bool Verify(const Byte* hash, SizeType hashLength, SizeType emBits, const Byte* encoded, SizeType encodedLength, SizeType saltLength = 32)
```

EMSA-PSS 校验（saltLength 为期望的盐长度，SHA-256 下通常 32）

#### `RsaPss::SignHash`（方法）

```cpp
static Collections::List<Byte> SignHash(const RsaPrivateKey& key, const Byte* hash, SizeType hashLength, const Byte* salt, SizeType saltLength)
```

用私钥对摘要做 PSS 签名（签名值以模长大端字节返回）

#### `RsaPss::VerifyHash`（方法）

```cpp
static bool VerifyHash(const RsaPublicKey& key, const Byte* hash, SizeType hashLength, const Byte* signature, SizeType signatureLength, SizeType saltLength = 32)
```

用公钥验证 PSS 签名

#### `Rsa`（类型）

```cpp
class Rsa {
```

类型 `Rsa`：职责与用法见下列公开成员。

#### `Rsa::ApplyEncryptionPadding`（方法）

```cpp
static void ApplyEncryptionPadding(Collections::List<Byte>& block, SizeType modulusBytes, const Byte* message, SizeType messageLength, SizeType& dataStart)
```

PKCS#1 v1.5 加密填充：0x00 02 || 非零随机 PS || 0x00 || M

#### `Rsa::GenerateKeyPair`（方法）

```cpp
static void GenerateKeyPair(SizeType bitLength, RsaPrivateKey& privateKey, RsaPublicKey& publicKey, UInt32 exponent = 65537)
```

生成密钥对。exponent 通常用 65537。

#### `Rsa::Encrypt`（方法）

```cpp
static Collections::List<Byte> Encrypt(const RsaPublicKey& key, const Byte* message, SizeType length)
```

加密（带 PKCS#1 v1.5 随机填充）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rsa::Decrypt`（方法）

```cpp
static bool Decrypt(const RsaPrivateKey& key, const Byte* cipher, SizeType length, Collections::List<Byte>& message)
```

解密（去掉 PKCS#1 v1.5 填充）

## ASL/Cryptography/Scrypt.h

#### `ScryptMaxMemoryBytes`（字段）

```cpp
inline constexpr UInt64 ScryptMaxMemoryBytes = 1ull << 30
```

V 与 B 的分配上限（1 GiB）：超过即判定为"参数过大"而不是尝试分配。

#### `ScryptRotateLeft`（方法）

```cpp
inline UInt32 ScryptRotateLeft(UInt32 value, int bits) noexcept
```

Salsa20 的 32 位循环左移；bits 恒为常量 7/9/13/18，编译器会折叠。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptLoad32LittleEndian`（方法）

```cpp
inline UInt32 ScryptLoad32LittleEndian(const Byte* source) noexcept
```

按小端读取 32 位字（RFC 7914 的 Salsa20/8 与 Integerify 都规定小端）。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptStore32LittleEndian`（方法）

```cpp
inline void ScryptStore32LittleEndian(Byte* destination, UInt32 value) noexcept
```

按小端写入 32 位字。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptLoad64LittleEndian`（方法）

```cpp
inline UInt64 ScryptLoad64LittleEndian(const Byte* source) noexcept
```

按小端读取 64 位字（Integerify 用；不依赖宿主字节序）。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptSalsa208`（方法）

```cpp
inline void ScryptSalsa208(Byte block[64]) noexcept
```

Salsa20 核心，**8 轮**（即 4 个 double-round）： 每轮先做列变换再做行变换，最后把结果加回输入（XOR 无关，是模 2^32 加法）。 注意 scrypt 用的是 Salsa20/8 而非 Salsa20/20——轮数写错输出会完全不同。

- 参数 `block`：64 字节输入输出缓冲区，就地变换。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptBlockMix`（方法）

```cpp
inline void ScryptBlockMix(Byte* b, Byte* scratch, UInt32 r) noexcept
```

BlockMix（RFC 7914 §4）：把 2r 个 64 字节块当作 2r 个 Salsa20/8 单元。 X = B[2r-1]；for i: X = Salsa20/8(X xor B[i])，Y[i] = X； B' = (Y0, Y2, ..., Y_{2r-2}, Y1, Y3, ..., Y_{2r-1})。 最后的"奇偶分离"是规范要求的重排（它让相邻输入块在下一轮被隔开）， 漏掉它结果会在第二轮之后完全跑偏——这是实现 scrypt 最常见的错误。

- 参数 `b`：128·r 字节的输入，就地写入重排后的输出。
- 参数 `scratch`：128·r 字节的临时区，存放未重排的 Y。
- 参数 `r`：块大小因子，>= 1。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptIntegerify`（方法）

```cpp
inline UInt64 ScryptIntegerify(const Byte* x, SizeType blockBytes) noexcept
```

Integerify（RFC 7914 §4）：把 X 的最后一个 64 字节块解释为小端整数。 由于 N 在实践中远小于 2^32，只取该块的前 8 字节即可保证 mod N 正确； 拼装整个 128·r 字节大整数既慢又无必要。

- 参数 `x`：128·r 字节的块。
- 参数 `blockBytes`：128·r。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptRomMix`（方法）

```cpp
inline void ScryptRomMix(Byte* b, Byte* x, Byte* y, Byte* v, UInt64 n, UInt32 r) noexcept
```

ROMix（RFC 7914 §5）： 1) X = B；for i in 0..N-1：V[i] = X，X = BlockMix(X) —— 顺序填满内存； 2) for i in 0..N-1：j = Integerify(X) mod N，X = BlockMix(X xor V[j]) —— 数据相关随机回读，这一步把成本绑到内存延迟上。 第二阶段的 j 依赖 X 的当前内容，因此无法预取、无法用缓存替代内存。

- 参数 `b`：128·r 字节的输入输出块 B_i。
- 参数 `x`：128·r 字节工作区（存放 X）。
- 参数 `y`：128·r 字节工作区（BlockMix 的临时 Y）。
- 参数 `v`：128·r·N 字节的大缓冲区，元素长度 128·r。
- 参数 `n`：costN，必须为 2 的幂且 > 1。
- 参数 `r`：块大小因子，>= 1。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScryptPbkdf2Sha256`（方法）

```cpp
inline bool ScryptPbkdf2Sha256(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, Byte* output, SizeType outputLength) noexcept
```

PBKDF2-HMAC-SHA256，迭代次数 c=1（scrypt 的两段派生都只用 c=1， 抗暴力破解的成本全部由 ROMix 的内存硬性提供）。 这里直接复用 Pbkdf2Core<Sha256>::ComputeBlock（它按 1-based 的块序号 生成 T_i = U_1，正好覆盖 c=1 的情形），而不是调用带异常校验的 Derive——本函数在 noexcept 路径上，不能有抛出点。

- 参数 `password`：口令字节。
- 参数 `passwordLength`：口令长度。
- 参数 `salt`：盐字节。
- 参数 `saltLength`：盐长度。
- 参数 `output`：输出缓冲区。
- 参数 `outputLength`：输出长度，> 0。
- 返回：成功返回 true；块序号溢出返回 false。
#### `ScryptValidateParameters`（方法）

```cpp
inline bool ScryptValidateParameters(UInt64 costN, UInt32 blockSizeR, UInt32 parallelizationP, UInt64& blockBytes, UInt64& bBytes, UInt64& vBytes) noexcept
```

参数校验与内存量计算（溢出安全）。 所有乘法先做除法检查再相乘，因此不会在 64 位里回绕；同时把 V（128·r·N）与 B（p·128·r）限制在 1 GiB 内——超大参数应当返回 false， 而不是让进程去 try 分配 16 GiB 后被杀掉。

- 参数 `costN`：其类型与用途由方法签名决定。
- 参数 `blockSizeR`：其类型与用途由方法签名决定。
- 参数 `parallelizationP`：其类型与用途由方法签名决定。
- 参数 `blockBytes`：输出：128·r。
- 参数 `bBytes`：输出：p·128·r。
- 参数 `vBytes`：输出：N·128·r。
- 返回：参数合法返回 true。
#### `Scrypt`（类型）

```cpp
class Scrypt final {
```

类型 `Scrypt`：职责与用法见下列公开成员。

#### `Scrypt::TryDerive`（方法）

```cpp
static bool TryDerive(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt64 costN, UInt32 blockSizeR, UInt32 parallelizationP, Byte* output, SizeType outputLength) noexcept
```

尝试派生密钥（RFC 7914 §5/§6）。 步骤： 1. B = PBKDF2-HMAC-SHA256(P, S, c=1, dkLen = p·128·r)； 2. 对 p 个 128·r 字节的块各做 ROMix(B_i, N)； 3. DK = PBKDF2-HMAC-SHA256(P, B, c=1, dkLen = outputLength)。 参数校验（任一不满足即返回 false，不抛异常）： * output 非空且 outputLength >= 1； * costN 为 2 的幂且 > 1（Integerify 的 mod N 依赖这一性质）； * blockSizeR >= 1、parallelizationP >= 1； * 128·r·N 与 p·128·r 均不超过 1 GiB，且乘法不回绕。

- 参数 `password`：口令字节（可为空指针，此时视为空口令）。
- 参数 `passwordLength`：口令长度（字节）。
- 参数 `salt`：盐字节（RFC 7914 未规定最小长度，但建议 >= 16 字节随机值）。
- 参数 `saltLength`：盐长度（字节）。
- 参数 `costN`：CPU/内存成本因子 N，必须是 2 的幂且 > 1。
- 参数 `blockSizeR`：块大小因子 r >= 1，每块 128·r 字节。
- 参数 `parallelizationP`：并行化因子 p >= 1，独立 ROMix 的重复次数。
- 参数 `output`：输出缓冲区，容量至少 outputLength。
- 参数 `outputLength`：期望密钥长度（字节），>= 1。
- 返回：参数合法且分配成功返回 true；否则返回 false。
#### `Scrypt::Derive`（方法）

```cpp
static Collections::List<Byte> Derive(const void* password, SizeType passwordLength, const void* salt, SizeType saltLength, UInt64 costN, UInt32 blockSizeR, UInt32 parallelizationP, SizeType outputLength)
```

便捷入口：参数非法时抛异常（ArgumentOutOfRangeException）， 内存不足时抛 OutOfMemoryException。需要"不抛异常"语义请用 TryDerive。

- 参数 `password`：口令字节。
- 参数 `passwordLength`：口令长度（字节）。
- 参数 `salt`：盐字节。
- 参数 `saltLength`：盐长度（字节）。
- 参数 `costN`：CPU/内存成本因子 N。
- 参数 `blockSizeR`：块大小因子 r。
- 参数 `parallelizationP`：并行化因子 p。
- 参数 `outputLength`：期望密钥长度（字节）。
- 返回：长度为 outputLength 的密钥字节。
## ASL/Cryptography/SdbmFingerprint.h

#### `SdbmFingerprint`（类型）

```cpp
class SdbmFingerprint final {
```

SDBM 32 位指纹。

#### `SdbmFingerprint::SdbmFingerprint`（方法）

```cpp
SdbmFingerprint()
```

静态类，禁止实例化。

#### `SdbmFingerprint::Of`（方法）

```cpp
static UInt32 Of(StringView text) noexcept
```

计算文本的 SDBM 32 位指纹。

- 参数 `text`：输入文本。
- 返回：指纹值。
#### `SdbmFingerprint::OfBytes`（方法）

```cpp
static UInt32 OfBytes(const UInt8* data, SizeType length) noexcept
```

计算字节数组的 SDBM 32 位指纹。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：指纹值。
#### `SdbmFingerprint::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 left, UInt32 right) noexcept
```

顺序敏感地组合两个指纹。

- 参数 `left`：左侧指纹。
- 参数 `right`：右侧指纹。
- 返回：组合指纹。
#### `SdbmFingerprint::Equal`（方法）

```cpp
static bool Equal(StringView left, StringView right) noexcept
```

先比指纹再逐字节确认（避免把哈希碰撞当成相等）。

- 参数 `left`：左侧文本。
- 参数 `right`：右侧文本。
- 返回：内容相等返回 true。
## ASL/Cryptography/SdbmHash.h

#### `SdbmHash`（类型）

```cpp
class SdbmHash final {
```

SDBM 哈希计算工具。

#### `SdbmHash::SdbmHash`（方法）

```cpp
SdbmHash()
```

静态类，禁止实例化。

#### `SdbmHash::Update`（方法）

```cpp
static UInt64 Update(UInt64 hash, const void* data, SizeType length) noexcept
```

在已有哈希上继续更新。

- 参数 `hash`：当前哈希值。
- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：更新后的哈希。
#### `SdbmHash::Hash`（方法）

```cpp
static UInt64 Hash(const void* data, SizeType length) noexcept
```

计算字节缓冲的 SDBM 哈希。

- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：哈希值；空输入返回 0。
#### `SdbmHash::HashString`（方法）

```cpp
static UInt64 HashString(StringView text) noexcept
```

计算字符串视图的 SDBM 哈希。

- 参数 `text`：文本。
- 返回：哈希值。
## ASL/Cryptography/Sha3.h

#### `KeccakRotateLeft`（方法）

```cpp
inline UInt64 KeccakRotateLeft(UInt64 value, int bits) noexcept
```

执行 `KeccakRotateLeft` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LoadLittleEndian64`（方法）

```cpp
inline UInt64 LoadLittleEndian64(const Byte* source) noexcept
```

执行 `LoadLittleEndian64` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StoreLittleEndian64`（方法）

```cpp
inline void StoreLittleEndian64(Byte* destination, UInt64 value) noexcept
```

执行 `StoreLittleEndian64` 定义的操作；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakPermute`（方法）

```cpp
inline void KeccakPermute(UInt64 state[25]) noexcept
```

Keccak-f[1600]：24 轮 theta / rho+pi / chi / iota

#### `KeccakSponge`（类型）

```cpp
class KeccakSponge {
```

RateBytes 是海绵的速率（字节）；Suffix 是域分隔符；DigestBytes=0 表示 XOF

#### `KeccakSponge::Rate`（字段）

```cpp
static constexpr SizeType Rate = RateBytes
```

保存 `Rate` 的状态；类型与取值范围见声明。

#### `KeccakSponge::DigestSizeBytes`（字段）

```cpp
static constexpr SizeType DigestSizeBytes = DigestBytes
```

保存 `DigestSizeBytes` 的状态；类型与取值范围见声明。

#### `KeccakSponge::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = DigestBytes
```

与 Hash.h 系列一致的静态常量，使 Hmac<KeccakSponge> 与 IncrementalHash / PBKDF2 的泛型模板都能直接复用（HMAC 块大小 = rate）

#### `KeccakSponge::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = RateBytes
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `KeccakSponge::KeccakSponge`（方法）

```cpp
KeccakSponge() noexcept
```

提供 `KeccakSponge` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakSponge::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakSponge::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakSponge::Squeeze`（方法）

```cpp
void Squeeze(Byte* output, SizeType length) noexcept
```

挤出任意长度的输出（XOF 可跨多个 rate 块，多次调用可继续）

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakSponge::Final`（方法）

```cpp
void Final(Byte* output) noexcept
```

固定摘要长度的输出（SHA3 用）

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakSponge::Final`（方法）

```cpp
void Final(Byte* output, SizeType length) noexcept
```

提供 `Final` 相关的功能；具体语义见实现。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakSponge::Final`（方法）

```cpp
void Final(Collections::List<Byte>& digest, SizeType length) noexcept
```

提供 `Final` 相关的功能；具体语义见实现。

- 参数 `digest`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeccakSponge::HashData`（方法）

```cpp
static Collections::List<Byte> HashData(const void* data, SizeType length, SizeType outputLength = DigestSize)
```

一次性计算，对应 .NET 的 SHA3_256.HashData / Shake128.HashData

#### `Sha3_224`（别名）

```cpp
using Sha3_224 = KeccakSponge<144, 0x06, 28>
```

别名 `Sha3_224`：等价于声明中的目标类型。

#### `Sha3_256`（别名）

```cpp
using Sha3_256 = KeccakSponge<136, 0x06, 32>
```

别名 `Sha3_256`：等价于声明中的目标类型。

#### `Sha3_384`（别名）

```cpp
using Sha3_384 = KeccakSponge<104, 0x06, 48>
```

别名 `Sha3_384`：等价于声明中的目标类型。

#### `Sha3_512`（别名）

```cpp
using Sha3_512 = KeccakSponge<72, 0x06, 64>
```

别名 `Sha3_512`：等价于声明中的目标类型。

#### `Shake128`（别名）

```cpp
using Shake128 = KeccakSponge<168, 0x1F, 0>
```

别名 `Shake128`：等价于声明中的目标类型。

#### `Shake256`（别名）

```cpp
using Shake256 = KeccakSponge<136, 0x1F, 0>
```

别名 `Shake256`：等价于声明中的目标类型。

#### `SHA3_224`（别名）

```cpp
using SHA3_224 = Sha3_224
```

别名 `SHA3_224`：等价于声明中的目标类型。

#### `SHA3_256`（别名）

```cpp
using SHA3_256 = Sha3_256
```

别名 `SHA3_256`：等价于声明中的目标类型。

#### `SHA3_384`（别名）

```cpp
using SHA3_384 = Sha3_384
```

别名 `SHA3_384`：等价于声明中的目标类型。

#### `SHA3_512`（别名）

```cpp
using SHA3_512 = Sha3_512
```

别名 `SHA3_512`：等价于声明中的目标类型。

#### `Cryptography::Sha3_224`（别名）

```cpp
using Cryptography::Sha3_224
```

别名 `Cryptography::Sha3_224`：等价于声明中的目标类型。

#### `Cryptography::Sha3_256`（别名）

```cpp
using Cryptography::Sha3_256
```

别名 `Cryptography::Sha3_256`：等价于声明中的目标类型。

#### `Cryptography::Sha3_384`（别名）

```cpp
using Cryptography::Sha3_384
```

别名 `Cryptography::Sha3_384`：等价于声明中的目标类型。

#### `Cryptography::Sha3_512`（别名）

```cpp
using Cryptography::Sha3_512
```

别名 `Cryptography::Sha3_512`：等价于声明中的目标类型。

#### `Cryptography::SHA3_224`（别名）

```cpp
using Cryptography::SHA3_224
```

别名 `Cryptography::SHA3_224`：等价于声明中的目标类型。

#### `Cryptography::SHA3_256`（别名）

```cpp
using Cryptography::SHA3_256
```

别名 `Cryptography::SHA3_256`：等价于声明中的目标类型。

#### `Cryptography::SHA3_384`（别名）

```cpp
using Cryptography::SHA3_384
```

别名 `Cryptography::SHA3_384`：等价于声明中的目标类型。

#### `Cryptography::SHA3_512`（别名）

```cpp
using Cryptography::SHA3_512
```

别名 `Cryptography::SHA3_512`：等价于声明中的目标类型。

#### `Cryptography::Shake128`（别名）

```cpp
using Cryptography::Shake128
```

别名 `Cryptography::Shake128`：等价于声明中的目标类型。

#### `Cryptography::Shake256`（别名）

```cpp
using Cryptography::Shake256
```

别名 `Cryptography::Shake256`：等价于声明中的目标类型。

## ASL/Cryptography/Sha384.h

#### `Sha384`（类型）

```cpp
class Sha384 {
```

SHA-384：流式（Reset → Update → Final）+ 一次性 Compute。

#### `Sha384::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = 48
```

摘要字节数（48）。

#### `Sha384::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 128
```

分组字节数（128）。

#### `Sha384::Sha384`（方法）

```cpp
Sha384() noexcept
```

提供 `Sha384` 相关的功能；具体语义见实现。

#### `Sha384::Reset`（方法）

```cpp
void Reset() noexcept
```

重置到初始向量（FIPS 180-4 的 SHA-384 IV）。

#### `Sha384::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

追加消息字节。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
#### `Sha384::Final`（方法）

```cpp
void Final(Byte digest[DigestSize]) noexcept
```

输出摘要（48 字节 = 前 6 个状态字的大端拼接）。

- 参数 `digest`：输出缓冲（48 字节）。
#### `Sha384::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* data, SizeType length)
```

一次性计算。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：48 字节摘要。
#### `Sha384::ComputeHex`（方法）

```cpp
static String ComputeHex(const void* data, SizeType length)
```

一次性计算（返回十六进制文本）。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：96 个十六进制字符。
## ASL/Cryptography/SipHash.h

#### `SipHash`（类型）

```cpp
class SipHash final {
```

SipHash 带密钥哈希（Aumasson & Bernstein, 2012）。

- 说明：提供两种参数化：`Compute24`（2 轮压缩 / 4 轮终结，论文推荐） 与 `Compute13`（1 轮压缩 / 3 轮终结，更快、抗碰撞更弱）。 两者对同一输入必然给出不同结果，且不可互相替代——c/d 是算法身份的一部分。 一次性入口直接遍历输入、不分配内存；`Streaming` 适合需要 分段喂数据（网络包、文件块）的大输入场景，且只实现 2-4 这一组参数， 因为流式接口若同时支持 1-3 需要再复制一份状态机，收益不足以抵消复杂度。 全部运算只依赖 64 位无符号加、异或、循环移位，不涉及乘法与查表， 因此没有数据相关的内存访问模式，天然抵抗缓存计时侧信道；这也是论文 选择 ARX 结构的理由之一。
#### `SipHash::Compute24`（方法）

```cpp
static UInt64 Compute24(const Byte key[16], const void* data, SizeType length) noexcept
```

计算 SipHash-2-4：2 轮压缩、4 轮终结。

- 参数 `key`：16 字节密钥；前 8 字节为 k0，后 8 字节为 k1（均按小端解释）。
- 参数 `data`：输入字节起点； 为 0 时可为 nullptr。
- 参数 `length`：输入字节长度。
- 返回：64 位哈希值。
- 说明：这是论文推荐的主力参数，也是参考实现 siphash24.c 的行为： 每 8 字节做 2 轮 SipRound，终结做 4 轮。对短键（哈希表场景） 约每字节 1 个周期量级，明显快于 SHA-256。
#### `SipHash::Compute13`（方法）

```cpp
static UInt64 Compute13(const Byte key[16], const void* data, SizeType length) noexcept
```

计算 SipHash-1-3：更快的变体，抗碰撞弱于 2-4。

- 参数 `key`：16 字节密钥；前 8 字节为 k0，后 8 字节为 k1（均按小端解释）。
- 参数 `data`：输入字节起点； 为 0 时可为 nullptr。
- 参数 `length`：输入字节长度。
- 返回：64 位哈希值。
- 说明：论文把 1-3 列为性能优先的备选参数：压缩轮数与终结轮数各减 1， 每 8 字节少 2 次 SipRound，短输入上大致快 1.5 倍。代价是差分 / 伪造攻击的安全裕度下降（论文给出的攻击复杂度随之显著降低）， 因此除非协议已经固定该参数，否则应优先使用 `Compute24`。 注意 1-3 与 2-4 的结果不兼容，混用会造成静默的校验失败。
#### `SipHash::Streaming`（类型）

```cpp
class Streaming final {
```

SipHash-2-4 的流式版本（大输入避免一次性缓冲）。

- 说明：使用顺序：构造时传入密钥 → 任意次 `Update` → `Final`。 `Final` 是 const 的，可在同一状态上重复调用并得到相同结果 （内部先复制状态再终结），便于"算一次摘要、同时输出到多处"的场景。 只支持 2-4：长度字节与轮数参数在构造时固定，不提供 1-3 的流式入口， 以避免两套状态机并存带来的误用（例如对一个流一半用 2-4、一半用 1-3）。 若确需 1-3，用 `Compute13` 一次性计算。 对象自身不做动态分配；拷贝语义为隐式生成的按值拷贝，可用于"分叉" 计算（例如对同一前缀的两个不同后缀分别求值）。
#### `SipHash::Streaming::Streaming`（方法）

```cpp
explicit Streaming(const Byte key[16]) noexcept
```

以 16 字节密钥初始化状态。

- 参数 `key`：16 字节密钥；前 8 字节为 k0，后 8 字节为 k1（均按小端解释）。
- 说明：初态由四个固定常量与 k0/k1 异或得到，与一次性入口完全一致； 因此对同一消息，流式与一次性结果必然相同（自检中已逐条核对）。
#### `SipHash::Streaming::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

追加一段输入。

- 参数 `data`：输入字节起点； 为 0 时可为 nullptr。
- 参数 `length`：本段字节数。
- 说明：段边界无关紧要：内部把不足 8 字节的残余留在缓冲区，凑满一个 64 位字立即压缩。这里之所以能"凑满即压"，是因为 SipHash 的 末块判定不依赖"后面还有没有数据"——尾部规则只作用于最终不足 8 字节的部分，长度字节在 `Final` 时才并入。 总长度按 64 位累加，只取低 8 位进入末块，与参考实现一致。
#### `SipHash::Streaming::Final`（方法）

```cpp
UInt64 Final() const noexcept
```

终结并返回 64 位哈希值；不改变对象状态，可重复调用。

- 返回：64 位哈希值，与 `Compute24` 对同一消息的结果相同。
- 说明：在状态副本上执行：把残余字节与 `(length & 0xff) << 56` 拼成末块， 做 `v3 ^= b` / 2 轮 SipRound / `v0 ^= b`，再 `v2 ^= 0xff` 并做 4 轮终结，最后返回四个状态字的异或。先复制再终结是为了让 调用方无需"再算一次"就能取到结果，且避免 const 接口修改成员。
## ASL/Cryptography/SipRoundLite.h

#### `SipRoundLite`（类型）

```cpp
class SipRoundLite final {
```

SipHash 单轮变换工具内核。

#### `SipRoundLite::SipRoundLite`（方法）

```cpp
SipRoundLite()
```

静态类，禁止实例化。

#### `SipRoundLite::SipRound`（方法）

```cpp
static void SipRound(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3) noexcept
```

执行一轮 SipHash 状态变换。

- 参数 `v0`：状态字 0（输入输出）。
- 参数 `v1`：状态字 1（输入输出）。
- 参数 `v2`：状态字 2（输入输出）。
- 参数 `v3`：状态字 3（输入输出）。
- 返回：无返回值。
#### `SipRoundLite::DigestBlock`（方法）

```cpp
static UInt64 DigestBlock(UInt64 k0, UInt64 k1, UInt64 word) noexcept
```

对单个 64 位消息字执行 2+4+2 轮 SipHash。

- 参数 `k0`：密钥字 0。
- 参数 `k1`：密钥字 1。
- 参数 `word`：消息字。
- 返回：64 位摘要。
## ASL/Cryptography/Sm3Sm4.h

#### `Sm3`（类型）

```cpp
class Sm3 final {
```

SM3 密码杂凑算法（GB/T 32905-2016），输出固定 256 位（32 字节）摘要。

- 说明：支持增量计算：可多次 `Update` 后调用一次 `Final`。 内部保存 8 个 32 位链值、一个 64 字节分组缓冲和 64 位字节计数器； 消息长度上限为 2^61-1 字节（国标填充域只有 64 位）。
#### `Sm3::DigestSize`（字段）

```cpp
static constexpr SizeType DigestSize = 32
```

摘要长度（字节），恒为 32。

#### `Sm3::Sm3`（方法）

```cpp
Sm3() noexcept
```

构造处于初始 IV 状态的哈希器。

- 说明：等价于默认构造后立即调用 `Reset`。
#### `Sm3::Reset`（方法）

```cpp
void Reset() noexcept
```

复位到初始 IV 状态，丢弃已累积的数据。

- 说明：链值取 GB/T 32905-2016 第 3.4 节 IV，缓冲与计数器清零。
#### `Sm3::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

追加一段数据。

- 参数 `data`：数据起点；为空或 为 0 时忽略。
- 参数 `length`：字节数。
- 说明：满 64 字节即压缩，未满部分留在缓冲中等待后续数据或 `Final`。
#### `Sm3::Final`（方法）

```cpp
void Final(Byte out[DigestSize]) noexcept
```

结束消息并输出 32 字节摘要。

- 参数 `out`：输出缓冲，至少 `DigestSize` 字节。
- 说明：按 GB/T 32905-2016 第 4.1 节填充：先置 0x80，再补 0 至 56 字节， 最后写入 64 位大端比特长度；若余量不足则在额外一个分组中完成。 调用后哈希器处于"已终结"状态，再次获取摘要请先 `Reset`。
#### `Sm3::Compute`（方法）

```cpp
static Collections::List<Byte> Compute(const void* data, SizeType length)
```

一次性计算消息的 SM3 摘要。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：长度为 `DigestSize` 的摘要字节列表。
- 说明：内部构造临时哈希器，因此不影响任何已有实例。
#### `Sm4`（类型）

```cpp
class Sm4 final {
```

SM4 分组密码算法（GB/T 32907-2016），分组长度与密钥长度均为 128 位。

- 说明：本类只提供单分组加密 / 解密原语；ECB、CBC、CTR 等工作模式及填充方案 属于对称密码层的职责（见 Symmetric.h）。加解密共用同一轮函数， 解密仅将 32 个轮密钥逆序使用（GB/T 32907 第 6 节）。
#### `Sm4::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 16
```

分组长度（字节），国标规定为 128 位。

#### `Sm4::KeySize`（字段）

```cpp
static constexpr SizeType KeySize = 16
```

密钥长度（字节），国标规定为 128 位。

#### `Sm4::Sm4`（方法）

```cpp
Sm4() noexcept
```

构造实例，轮密钥全零；使用前必须调用 `SetKey`。

#### `Sm4::SetKey`（方法）

```cpp
void SetKey(const Byte key[KeySize]) noexcept
```

设置 128 位密钥并执行 32 轮密钥扩展。

- 参数 `key`：16 字节密钥（大端读入，每 4 字节一个字）。
- 说明：密钥扩展：K[i] = key[i] ⊕ FK[i]，X[i+4] = X[i] ⊕ T'(X[i+1] ⊕ X[i+2] ⊕ X[i+3] ⊕ CK[i])， rk[i] = X[i+4]，i = 0..31（GB/T 32907-2016 第 5.2 节）。
#### `Sm4::EncryptBlock`（方法）

```cpp
void EncryptBlock(const Byte in[BlockSize], Byte out[BlockSize]) const noexcept
```

加密一个 16 字节分组。

- 参数 `in`：16 字节明文。
- 参数 `out`：16 字节密文，可与 指向同一缓冲。
#### `Sm4::DecryptBlock`（方法）

```cpp
void DecryptBlock(const Byte in[BlockSize], Byte out[BlockSize]) const noexcept
```

解密一个 16 字节分组。

- 参数 `in`：16 字节密文。
- 参数 `out`：16 字节明文，可与 指向同一缓冲。
## ASL/Cryptography/Symmetric.h

#### `Aes`（类型）

```cpp
class Aes {
```

类型 `Aes`：职责与用法见下列公开成员。

#### `Aes::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 16
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Aes::Aes`（方法）

```cpp
explicit Aes(const void* key, SizeType keyBytes) : roundCount(0) , keyLength(keyBytes)
```

密钥长度必须为 16 / 24 / 32 字节

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `keyBytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Aes::SetKey`（方法）

```cpp
void SetKey(const void* key, SizeType keyBytes)
```

设置 `SetKey` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `keyBytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Aes::Vector128`（别名）

```cpp
using Vector128 = long long __attribute__((vector_size(16)))
```

别名 `Vector128`：等价于声明中的目标类型。

#### `Aes::Vector128`（别名）

```cpp
using Vector128 = __m128i
```

别名 `Vector128`：等价于声明中的目标类型。

#### `Aes::LoadBlock`（方法）

```cpp
ASL_TARGET_AESNI static Vector128 LoadBlock(const Byte* source) noexcept
```

执行 `LoadBlock` 描述的读写或生命周期操作；失败条件见返回值说明。

#### `Aes::StoreBlock`（方法）

```cpp
ASL_TARGET_AESNI static void StoreBlock(Byte* destination, Vector128 value) noexcept
```

提供 `StoreBlock` 相关的功能；具体语义见实现。

#### `Aes::XorBlock`（方法）

```cpp
ASL_TARGET_AESNI static Vector128 XorBlock(Vector128 left, Vector128 right) noexcept
```

提供 `XorBlock` 相关的功能；具体语义见实现。

#### `Aes::AesRound`（方法）

```cpp
ASL_TARGET_AESNI static Vector128 AesRound(Vector128 state, Vector128 roundKey) noexcept
```

提供 `AesRound` 相关的功能；具体语义见实现。

#### `Aes::AesLastRound`（方法）

```cpp
ASL_TARGET_AESNI static Vector128 AesLastRound(Vector128 state, Vector128 roundKey) noexcept
```

提供 `AesLastRound` 相关的功能；具体语义见实现。

#### `Aes::AesInverseRound`（方法）

```cpp
ASL_TARGET_AESNI static Vector128 AesInverseRound(Vector128 state, Vector128 roundKey) noexcept
```

提供 `AesInverseRound` 相关的功能；具体语义见实现。

#### `Aes::AesInverseLastRound`（方法）

```cpp
ASL_TARGET_AESNI static Vector128 AesInverseLastRound(Vector128 state, Vector128 roundKey) noexcept
```

提供 `AesInverseLastRound` 相关的功能；具体语义见实现。

#### `Aes::InverseMixColumns`（方法）

```cpp
ASL_TARGET_AESNI static Vector128 InverseMixColumns(Vector128 roundKey) noexcept
```

提供 `InverseMixColumns` 相关的功能；具体语义见实现。

#### `Aes::LoadRoundKey`（方法）

```cpp
ASL_TARGET_AESNI Vector128 LoadRoundKey(int round) const noexcept
```

取第 round 轮的 128 位轮密钥

#### `Aes::EncryptBlockHardware`（方法）

```cpp
ASL_TARGET_AESNI void EncryptBlockHardware(const Byte input[16], Byte output[16]) const noexcept
```

AES-NI 加密：一轮一条指令。 轮密钥在内存里就是标准字节序的状态布局，直接 load 进 XMM 即可， 不需要做行列重排。

#### `Aes::DecryptBlockHardware`（方法）

```cpp
ASL_TARGET_AESNI void DecryptBlockHardware(const Byte input[16], Byte output[16]) const noexcept
```

AES-NI 解密：使用等价逆密码（Equivalent Inverse Cipher）。 中间轮密钥要先过一遍 InvMixColumns（aesimc），最后一轮用原始密钥。

#### `Aes::EncryptBlock`（方法）

```cpp
void EncryptBlock(const Byte input[16], Byte output[16]) const noexcept
```

加密单个 16 字节块（列优先输入）

#### `Aes::DecryptBlock`（方法）

```cpp
void DecryptBlock(const Byte input[16], Byte output[16]) const noexcept
```

解密单个 16 字节块

#### `Aes::KeyLength`（方法）

```cpp
SizeType KeyLength() const noexcept
```

提供 `KeyLength` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Aes::PadPkcs7`（方法）

```cpp
static Collections::List<Byte> PadPkcs7(const void* input, SizeType length)
```

PKCS#7 填充：总补齐到 16 的整数倍（即使已经是整数倍也补满一整块）

- 参数 `input`：输入数据。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Aes::UnpadPkcs7`（方法）

```cpp
static bool UnpadPkcs7(Collections::List<Byte>& buffer)
```

去掉 PKCS#7 填充；填充非法时返回 false（长度保持原样）

- 参数 `buffer`：目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Aes::EncryptEcb`（方法）

```cpp
Collections::List<Byte> EncryptEcb(const void* input, SizeType length) const
```

ECB 加密（自动做 PKCS#7 填充）

- 参数 `input`：输入数据。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Aes::DecryptEcb`（方法）

```cpp
Collections::List<Byte> DecryptEcb(const void* input, SizeType length) const
```

ECB 解密（自动去掉 PKCS#7 填充）

- 参数 `input`：输入数据。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Aes::EncryptCbc`（方法）

```cpp
Collections::List<Byte> EncryptCbc(const void* input, SizeType length, const Byte iv[16]) const
```

CBC 加密（自动做 PKCS#7 填充；iv 为 16 字节）

#### `Aes::DecryptCbc`（方法）

```cpp
Collections::List<Byte> DecryptCbc(const void* input, SizeType length, const Byte iv[16]) const
```

CBC 解密（自动去掉 PKCS#7 填充）

#### `Aes::EncryptCtr`（方法）

```cpp
Collections::List<Byte> EncryptCtr(const void* input, SizeType length, const Byte nonce[12], UInt32 counter = 0) const
```

CTR 模式：流模式，长度任意；nonce 前 12 字节 + 4 字节计数器（大端）

#### `Aes::DecryptCtr`（方法）

```cpp
Collections::List<Byte> DecryptCtr(const void* input, SizeType length, const Byte nonce[12], UInt32 counter = 0) const
```

CTR 是对称运算，解密与加密同

#### `AesGcm`（类型）

```cpp
class AesGcm {
```

类型 `AesGcm`：职责与用法见下列公开成员。

#### `AesGcm::TagSize`（字段）

```cpp
static constexpr SizeType TagSize = 16
```

保存 `TagSize` 的状态；类型与取值范围见声明。

#### `AesGcm::IvSize`（字段）

```cpp
static constexpr SizeType IvSize = 12
```

保存 `IvSize` 的状态；类型与取值范围见声明。

#### `AesGcm::AesGcm`（方法）

```cpp
explicit AesGcm(const void* key, SizeType keyBytes) : cipher(key, keyBytes)
```

提供 `AesGcm` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `keyBytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AesGcm::Encrypt`（方法）

```cpp
void Encrypt(const void* plaintext, SizeType length, const Byte iv[12], const void* aad, SizeType aadLength, Byte* ciphertext, Byte tag[16]) const
```

加密并生成标签；aad 可为 nullptr

#### `AesGcm::Decrypt`（方法）

```cpp
bool Decrypt(const void* ciphertext, SizeType length, const Byte iv[12], const void* aad, SizeType aadLength, const Byte tag[16], Byte* plaintext) const
```

校验并解密；标签不匹配返回 false，且不写出任何明文

#### `ChaCha20`（类型）

```cpp
class ChaCha20 {
```

类型 `ChaCha20`：职责与用法见下列公开成员。

#### `ChaCha20::ChaCha20`（方法）

```cpp
ChaCha20(const Byte key[32], const Byte nonce[12], UInt32 counter = 0)
```

key 32 字节，nonce 12 字节，counter 为起始块计数

#### `ChaCha20::GenerateKeystreamBlock`（方法）

```cpp
void GenerateKeystreamBlock(UInt32 counter, Byte output[64]) const noexcept
```

生成指定块号的整块 keystream（流式调用方按块推进时用）。 不改动对象状态；blockCounter 由调用方维护，避免 nonce 重用。

#### `ChaCha20::GenerateKeystream`（方法）

```cpp
void GenerateKeystream(Byte* output, SizeType length) const noexcept
```

生成 keystream（长度任意）

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChaCha20::Process`（方法）

```cpp
void Process(const Byte* input, Byte* output, SizeType length) const noexcept
```

加 / 解密（流式，长度任意）

- 参数 `input`：输入数据。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Des`（类型）

```cpp
class Des {
```

类型 `Des`：职责与用法见下列公开成员。

#### `Des::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 8
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `Des::KeySize`（字段）

```cpp
static constexpr SizeType KeySize = 8
```

保存 `KeySize` 的状态；类型与取值范围见声明。

#### `Des::Des`（方法）

```cpp
explicit Des(const Byte key[8])
```

构造 `Des`：按参数初始化实例。

- 参数 `key`：输入参数 `key`。
#### `Des::EncryptBlock`（方法）

```cpp
void EncryptBlock(const Byte input[8], Byte output[8]) const noexcept
```

函数 `EncryptBlock`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `Des::DecryptBlock`（方法）

```cpp
void DecryptBlock(const Byte input[8], Byte output[8]) const noexcept
```

函数 `DecryptBlock`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `Des::EncryptCbc`（方法）

```cpp
Collections::List<Byte> EncryptCbc(const void* data, SizeType length, const Byte iv[8]) const
```

CBC 加密并做 PKCS#7 补齐（与 .NET DES 的默认行为一致）

#### `Des::DecryptCbc`（方法）

```cpp
Collections::List<Byte> DecryptCbc(const void* data, SizeType length, const Byte iv[8]) const
```

CBC 解密并校验/剥离 PKCS#7 补齐；补齐非法时返回空列表

#### `TripleDes`（类型）

```cpp
class TripleDes {
```

类型 `TripleDes`：职责与用法见下列公开成员。

#### `TripleDes::BlockSize`（字段）

```cpp
static constexpr SizeType BlockSize = 8
```

保存 `BlockSize` 的状态；类型与取值范围见声明。

#### `TripleDes::KeySize`（字段）

```cpp
static constexpr SizeType KeySize = 24
```

保存 `KeySize` 的状态；类型与取值范围见声明。

#### `TripleDes::TripleDes`（方法）

```cpp
explicit TripleDes(const Byte key[24]) : first(key) , second(key + 8) , third(key + 16)
```

24 字节三密钥

#### `TripleDes::TripleDes`（方法）

```cpp
TripleDes(const Byte key[16], bool /*twoKey*/) : first(key) , second(key + 8) , third(key)
```

16 字节双密钥（K1, K2, K1）

#### `TripleDes::EncryptBlock`（方法）

```cpp
void EncryptBlock(const Byte input[8], Byte output[8]) const noexcept
```

函数 `EncryptBlock`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `TripleDes::DecryptBlock`（方法）

```cpp
void DecryptBlock(const Byte input[8], Byte output[8]) const noexcept
```

函数 `DecryptBlock`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `TripleDes::EncryptCbc`（方法）

```cpp
Collections::List<Byte> EncryptCbc(const void* data, SizeType length, const Byte iv[8]) const
```

函数 `EncryptCbc`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `iv`：输入参数 `iv`。
- 返回：操作结果。
#### `TripleDes::DecryptCbc`（方法）

```cpp
Collections::List<Byte> DecryptCbc(const void* data, SizeType length, const Byte iv[8]) const
```

函数 `DecryptCbc`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `iv`：输入参数 `iv`。
- 返回：操作结果。
## ASL/Cryptography/X509Certificate.h

#### `ShortAttributeName`（方法）

```cpp
inline const char* ShortAttributeName(StringView oid) noexcept
```

RFC 5280 第 4.1.2.4 节：把已知的属性类型 OID 映射为短名；未知 OID 返回 nullptr。

- 参数 `oid`：点分 OID 视图。
- 返回：短名或 nullptr。
#### `KnownExtensionOid`（方法）

```cpp
inline const char* KnownExtensionOid(StringView name) noexcept
```

RFC 5280 第 4.2 节：已知扩展短名。仅用于让 TryGetExtension 同时接受短名， 点分 OID 永远原样保存，绝不改写证书里的真实 OID。

- 参数 `name`：短名视图。
- 返回：点分 OID 或 nullptr。
#### `TryParseIso8601Utc`（方法）

```cpp
inline bool TryParseIso8601Utc(StringView text, Int64& seconds) noexcept
```

把 DerReader::ReadTimeString() 产生的 "YYYY-MM-DDTHH:MM:SSZ" 转成 Unix 秒。

- 参数 `text`：ISO 8601 UTC 文本。
- 参数 `seconds`：输出 Unix 秒。
- 返回：解析成功为 true。
- 说明：用 civil-date → days-since-epoch 的整数算法，避免 `mktime` 的本地时区依赖； strict 校验每个分隔符与数字位，畸形输入返回 false 而不是读出脏值。
#### `SerialNumberToHex`（方法）

```cpp
inline String SerialNumberToHex(const Collections::List<Byte>& bytes)
```

RFC 5280 第 4.1.2.2 节：序列号的 INTEGER 原始补码字节 → 大写十六进制。

- 参数 `bytes`：INTEGER 内容字节（大端补码）。
- 返回：大写十六进制串。
- 说明：只剥掉 DER 为正数添加的那 **一个** 0x00 填充字节（后一字节最高位为 1 时）； 其余前导零原样保留，因为它们是序列号的一部分，转成整数再格式化会丢信息。
#### `X509Certificate`（类型）

```cpp
class X509Certificate final {
```

一张 DER/PEM 编码的 X.509 证书（RFC 5280 第 4.1 节）。

- 说明：注意：本类只解析结构、提取字段；**不验证签名，不验证有效期策略之外的路径/信任关系**。
#### `X509Certificate::DistinguishedName`（类型）

```cpp
struct DistinguishedName final {
```

RFC 5280 第 4.1.2.4 节：Name（RDNSequence）。

- 说明：Attributes 按 DER 里的编码顺序保存（从根到叶，如 C → O → CN）；ToString 反向展示。
#### `X509Certificate::DistinguishedName::Attributes`（字段）

```cpp
Collections::List<std::pair<String, String>> Attributes
```

OID 短名（或未知 OID 的点分串）→ 属性值。

#### `X509Certificate::DistinguishedName::ToString`（方法）

```cpp
String ToString() const
```

反向拼成 "CN=example.com,O=Test" 形式（与常见证书展示顺序一致，RFC 5280 第 4.1.2.4 节）。

- 返回：逗号分隔、无空格的展示串。
#### `X509Certificate::DistinguishedName::TryGet`（方法）

```cpp
bool TryGet(const StringView& name, String& value) const
```

按短名（或点分 OID）查找属性值。

- 参数 `name`：短名或点分 OID。
- 参数 `value`：命中时写入属性值。
- 返回：找到为 true。
#### `X509Certificate::Validity`（类型）

```cpp
struct Validity final {
```

RFC 5280 第 4.1.2.5 节：Validity。

- 说明：两个字段都是 Unix 秒（不是 DateTime tick）；IsValidAt 用闭区间 [NotBefore, NotAfter]。
#### `X509Certificate::Validity::NotBeforeTicks`（字段）

```cpp
Int64 NotBeforeTicks
```

notBefore，Unix 秒。

#### `X509Certificate::Validity::NotAfterTicks`（字段）

```cpp
Int64 NotAfterTicks
```

notAfter，Unix 秒。

#### `X509Certificate::Validity::IsValidAt`（方法）

```cpp
bool IsValidAt(Int64 ticks) const noexcept
```

给定 Unix 秒是否落在有效期内（RFC 5280 第 4.1.2.5 节）。

- 参数 `ticks`：Unix 秒。
- 返回：闭区间内为 true。
#### `X509Certificate::Extension`（类型）

```cpp
struct Extension final {
```

RFC 5280 第 4.2 节：单个扩展。

#### `X509Certificate::Extension::Oid`（字段）

```cpp
String Oid
```

点分 OID（如 "2.5.29.19"）。

#### `X509Certificate::Extension::Critical`（字段）

```cpp
bool Critical = false
```

critical 缺省为 false（RFC 5280 第 4.2 节）。

#### `X509Certificate::Extension::Value`（字段）

```cpp
Collections::List<Byte> Value
```

extnValue 的 OCTET STRING 原始内容（未进一步解析）。

#### `X509Certificate::TryParseDer`（方法）

```cpp
static bool TryParseDer(const Byte* der, SizeType length, X509Certificate& result)
```

从 DER 缓冲区解析证书。任何错误都返回 false，result 保持不变。

- 参数 `der`：DER 首字节。
- 参数 `length`：DER 字节数。
- 参数 `result`：成功时写入解析结果。
- 返回：成功为 true。
#### `X509Certificate::TryParsePem`（方法）

```cpp
static bool TryParsePem(StringView pem, X509Certificate& result)
```

从 PEM 文本解析证书：定位 BEGIN/END CERTIFICATE 之间的 Base64 再走 TryParseDer。

- 参数 `pem`：PEM 文本。
- 参数 `result`：成功时写入解析结果。
- 返回：成功为 true。
#### `X509Certificate::Subject`（方法）

```cpp
DistinguishedName Subject() const
```

获取 subject（RFC 5280 第 4.1.2.6 节）。

- 返回：subject 的副本。
#### `X509Certificate::Issuer`（方法）

```cpp
DistinguishedName Issuer() const
```

获取 issuer（RFC 5280 第 4.1.2.4 节）。

- 返回：issuer 的副本。
#### `X509Certificate::SerialNumberHex`（方法）

```cpp
const String& SerialNumberHex() const noexcept
```

获取序列号的大写十六进制串（RFC 5280 第 4.1.2.2 节）。

- 返回：序列号字符串。
#### `X509Certificate::Version`（方法）

```cpp
Int32 Version() const noexcept
```

获取版本号：0=v1，1=v2，2=v3（RFC 5280 第 4.1.2.1 节）。

- 返回：版本号。
#### `X509Certificate::SignatureAlgorithmOid`（方法）

```cpp
String SignatureAlgorithmOid() const
```

获取 Certificate.signatureAlgorithm 的 OID（RFC 5280 第 4.1.1.2 节）。

- 返回：点分 OID。
#### `X509Certificate::GetValidity`（方法）

```cpp
Validity GetValidity() const noexcept
```

获取有效期，字段为 Unix 秒（RFC 5280 第 4.1.2.5 节）。

- 返回：有效期副本。
#### `X509Certificate::Extensions`（方法）

```cpp
const Collections::List<Extension>& Extensions() const noexcept
```

获取全部扩展（RFC 5280 第 4.2 节）。

- 返回：扩展列表常量引用。
#### `X509Certificate::TryGetExtension`（方法）

```cpp
bool TryGetExtension(const StringView& oid, Extension& result) const
```

按点分 OID（或已知短名）查找扩展。

- 参数 `oid`：点分 OID 或已知扩展短名。
- 参数 `result`：命中时写入扩展副本。
- 返回：找到为 true。
#### `X509Certificate::RawBytes`（方法）

```cpp
const Collections::List<Byte>& RawBytes() const noexcept
```

获取解析所使用的原始 DER 字节（含 PEM 解码后的字节）。

- 返回：原始字节常量引用。
## ASL/Cryptography/X509Verify.h

#### `DerTlvSpan`（类型）

```cpp
struct DerTlvSpan final {
```

TLV 定位结果：内容起点、内容长度、含头的总长。

#### `DerTlvSpan::ContentStart`（字段）

```cpp
SizeType ContentStart
```

字段 `ContentStart`：保存所属类型的状态。

#### `DerTlvSpan::ContentLength`（字段）

```cpp
SizeType ContentLength
```

字段 `ContentLength`：保存所属类型的状态。

#### `DerTlvSpan::TotalLength`（字段）

```cpp
SizeType TotalLength
```

字段 `TotalLength`：保存所属类型的状态。

#### `IsUniversalTag`（方法）

```cpp
inline bool IsUniversalTag(Byte headerByte, Asn1::UniversalTag tag, bool constructed)
```

判断 DER 头字节是否为指定 Universal 标签：头字节 = 类别(2 位) + 构造位(0x20) + 标签号(低 5 位)。Universal SEQUENCE 的完整字节是 0x30（构造位 | 16），不能拿裸标签号 16 与整字节直接比较。

- 参数 `headerByte`：TLV 首字节。
- 参数 `tag`：期望的 Universal 标签号。
- 参数 `constructed`：期望的构造位（SEQUENCE true，BIT STRING false）。
- 返回：匹配为 true。
#### `ReadTlv`（方法）

```cpp
inline bool ReadTlv(const Byte* der, SizeType length, SizeType cursor, DerTlvSpan& out)
```

读取一个 TLV 的头并给出内容范围。X.509 只用单字节标签与 短/标准长格式长度；长度最多 4 字节（16 MiB 覆盖一切证书）。

- 参数 `der`：缓冲区首字节。
- 参数 `length`：缓冲区长度。
- 参数 `cursor`：TLV 起点。
- 参数 `out`：定位结果。
- 返回：成功为 true。
#### `TryReadAlgorithmOid`（方法）

```cpp
inline bool TryReadAlgorithmOid(const Byte* der, SizeType length, const DerTlvSpan& span, String& oid)
```

从 AlgorithmIdentifier SEQUENCE 的 TLV 范围里读出算法 OID。

- 参数 `der`：缓冲区首字节。
- 参数 `length`：缓冲区长度。
- 参数 `span`：AlgorithmIdentifier 的 TLV 范围。
- 参数 `oid`：输出点分 OID。
- 返回：成功为 true。
- 说明：复用 DerReader 的 OID 解码器：对内容开一个子读取器，先读 OID。 剩余部分（EC 曲线参数 / RSA 的 NULL / Ed25519 无参数）不影响本判定。
#### `TryReadSubjectPublicKeyInfo`（方法）

```cpp
inline bool TryReadSubjectPublicKeyInfo( const Byte* der, SizeType length, const DerTlvSpan& tbs, String& algorithmOid, Collections::List<Byte>& keyBytes)
```

在 tbsCertificate 的固定字段序里定位 subjectPublicKeyInfo 并读出 算法 OID 与公钥 BIT STRING 内容。

- 参数 `der`：缓冲区首字节。
- 参数 `length`：缓冲区长度。
- 参数 `tbs`：tbsCertificate 的 TLV 范围。
- 参数 `algorithmOid`：输出公钥算法 OID。
- 参数 `keyBytes`：输出公钥字节（BIT STRING 去掉未用位）。
- 返回：成功为 true。
- 说明：字段序（RFC 5280 第 4.1.2 节）：[0] version?、serialNumber、 signature、issuer、validity、subject、subjectPublicKeyInfo、 [1]/[2]/[3]?。前六个字段逐个跳过，第七个就是要找的 SPKI。
#### `TryReadRsaPublicKey`（方法）

```cpp
inline bool TryReadRsaPublicKey(const Collections::List<Byte>& keyBytes, Mathematics::BigInt& modulus, Mathematics::BigInt& exponent)
```

解析 RSAPublicKey ::= SEQUENCE { modulus, publicExponent }。

- 参数 `keyBytes`：公钥 BIT STRING 内容（DER 编码）。
- 参数 `modulus`：输出模数 n。
- 参数 `exponent`：输出指数 e。
- 返回：成功为 true。
#### `X509SelfSignedVerifyResult`（类型）

```cpp
struct X509SelfSignedVerifyResult final {
```

自签名验证结果。

#### `X509SelfSignedVerifyResult::Valid`（字段）

```cpp
bool Valid = false
```

签名验证通过时为 true。

#### `X509SelfSignedVerifyResult::Error`（字段）

```cpp
String Error
```

失败原因：malformed certificate（结构定位失败）/ unsupported signature algorithm / unsupported public key / signature mismatch。 Valid=true 时为空串。

#### `X509Verifier`（类型）

```cpp
class X509Verifier final {
```

X.509 自签名验证静态门面。

#### `X509Verifier::X509Verifier`（方法）

```cpp
X509Verifier()
```

禁用实例化。

#### `X509Verifier::VerifySelfSigned`（方法）

```cpp
static X509SelfSignedVerifyResult VerifySelfSigned( const X509Certificate& certificate)
```

验证证书是用自身公钥签署的自签名证书。

- 参数 `certificate`：已解析的证书（TryParseDer/TryParsePem 产物）。
- 返回：验证结果；失败时 Error 说明原因类别。
- 说明：签名输入是完整的 tbsCertificate DER（含自身 TLV 头），签名值是 Certificate.signatureValue 去掉未用位数后的字节；公钥取自 subjectPublicKeyInfo。三个字段都从 RawBytes() 直接定位，不依赖 解析器保存的中间状态。
#### `X509Verifier::VerifySignature`（方法）

```cpp
static X509SelfSignedVerifyResult VerifySignature( const X509Certificate& certificate, const X509Certificate& issuer)
```

验证 certificate 的签名确实由 issuer 的公钥签署（信任链的每一级）。

- 参数 `certificate`：被签名的证书。
- 参数 `issuer`：签发者证书（其 subjectPublicKeyInfo 提供验签公钥）。
- 返回：签名有效返回 Valid=true；否则 Error 说明原因类别。
- 说明：与 `VerifySelfSigned` 共用同一套定位与分发逻辑，差异只在 验签公钥来自签发者而非证书自身。issuer 自身的结构合法性由定位过程 顺带校验（tbsCertificate 定位失败即视为签名无法验证）。
#### `X509ChainResult`（类型）

```cpp
struct X509ChainResult final {
```

信任链校验结果。

#### `X509ChainResult::Valid`（字段）

```cpp
bool Valid = false
```

整条链验证通过时为 true。

#### `X509ChainResult::Error`（字段）

```cpp
String Error
```

失败环节说明（Valid=true 时为空串）。

#### `X509ChainResult::ChainLength`（字段）

```cpp
UInt32 ChainLength
```

实际校验的证书数（leaf + intermediates + root）。

#### `X509ChainVerifier`（类型）

```cpp
class X509ChainVerifier final {
```

X.509 信任链校验：leaf → intermediates（按序给出）→ root 的逐级验证。

- 说明：校验内容（RFC 5280 §6.1 的可行子集，刻意不做的事见文件头）： 1. **有效期**：链上每张证书在 nowTicks 时点必须有效； 2. **名字链**：每级 child.Issuer 与 parent.Subject 的展示串完全一致 （按编码顺序比较，不做 RFC 5280 的空白/大小写规范化——那是 StringPrep/LDAP 级别的规范化，超出布局视图职责）； 3. **CA 约束**：除 leaf 外的每张证书必须带 BasicConstraints 且 cA=TRUE （RFC 5280 §4.2.1.9；没有该扩展 = 非_CA，不能签发他人）； 4. **签名链**：每级签名用签发者公钥验证（复用第 80 轮的三算法实现）， root 的自签签名同样验证（锚定"它确实是它声称的那个根"）。 pathLenConstraint / 名称约束 / 策略约束 / 吊销（CRL/OCSP）刻意不做。
#### `X509ChainVerifier::X509ChainVerifier`（方法）

```cpp
X509ChainVerifier()
```

禁用实例化。

#### `X509ChainVerifier::VerifyChain`（方法）

```cpp
static X509ChainResult VerifyChain( const X509Certificate& leaf, const Collections::List<X509Certificate>& intermediates, const X509Certificate& root, Int64 nowTicks)
```

校验完整信任链。

- 参数 `leaf`：终端实体证书（可以不带 BasicConstraints）。
- 参数 `intermediates`：中间 CA，按 leaf → root 方向排列（可为空）。
- 参数 `root`：信任锚（必须自签且 cA=TRUE）。
- 参数 `nowTicks`：校验时点的 Unix 秒（调用方传入以支持确定性测试）。
- 返回：校验结果；失败时 Error 指明第一个出问题的环节。
#### `Cryptography::X509Verifier`（别名）

```cpp
using Cryptography::X509Verifier
```

别名 `Cryptography::X509Verifier`：等价于声明中的目标类型。

#### `Cryptography::X509SelfSignedVerifyResult`（别名）

```cpp
using Cryptography::X509SelfSignedVerifyResult
```

别名 `Cryptography::X509SelfSignedVerifyResult`：等价于声明中的目标类型。

#### `Cryptography::X509ChainVerifier`（别名）

```cpp
using Cryptography::X509ChainVerifier
```

别名 `Cryptography::X509ChainVerifier`：等价于声明中的目标类型。

#### `Cryptography::X509ChainResult`（别名）

```cpp
using Cryptography::X509ChainResult
```

别名 `Cryptography::X509ChainResult`：等价于声明中的目标类型。

## ASL/Cryptography/XorFold32.h

#### `XorFold32`（类型）

```cpp
class XorFold32 final {
```

32 位字异或折叠校验工具。

#### `XorFold32::XorFold32`（方法）

```cpp
XorFold32()
```

静态类，禁止实例化。

#### `XorFold32::Compute`（方法）

```cpp
static UInt32 Compute(const UInt8* data, SizeType length)
```

按小端序把字节流折叠为 32 位异或校验值，尾部补零。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：32 位折叠校验值。
## ASL/Cryptography/XorFoldKernels.h

#### `XorFoldKernels`（类型）

```cpp
class XorFoldKernels final {
```

异或折叠与流式异或内核内核。

#### `XorFoldKernels::XorFoldKernels`（方法）

```cpp
XorFoldKernels()
```

静态类，禁止实例化。

#### `XorFoldKernels::Fold32`（方法）

```cpp
static UInt32 Fold32(const UInt8* data, SizeType length, UInt32 seed = 0u) noexcept
```

按 4 字节异或折叠成 32 位值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：初始值。
- 返回：折叠结果。
#### `XorFoldKernels::XorBuffer`（方法）

```cpp
static void XorBuffer(UInt8* target, SizeType length, const UInt8* key, SizeType keyLength) noexcept
```

原地按循环密钥异或缓冲区。

- 参数 `target`：目标缓冲区。
- 参数 `length`：字节数。
- 参数 `key`：密钥字节。
- 参数 `keyLength`：密钥长度。
- 返回：无返回值。
#### `XorFoldKernels::RollingXor`（方法）

```cpp
static UInt8 RollingXor(const UInt8* data, SizeType length, UInt8 seed) noexcept
```

逐字节滚动异或。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：初始字节。
- 返回：滚动异或结果。
## ASL/Cryptography/XorMaskApply.h

#### `XorMaskApply`（类型）

```cpp
class XorMaskApply final {
```

循环密钥异或掩码工具。

#### `XorMaskApply::XorMaskApply`（方法）

```cpp
XorMaskApply()
```

静态类，禁止实例化。

#### `XorMaskApply::Apply`（方法）

```cpp
static SizeType Apply(UInt8* data, SizeType length, const UInt8* key, SizeType keyLength)
```

使用循环密钥对字节缓冲区原地异或，常用于轻量混淆。

- 参数 `data`：目标字节数组。
- 参数 `length`：字节数。
- 参数 `key`：密钥字节数组。
- 参数 `keyLength`：密钥长度。
- 返回：处理的字节数；密钥为空时返回 0。
## ASL/Cryptography/XorStreamKernels.h

#### `XorStreamKernels`（类型）

```cpp
class XorStreamKernels final {
```

循环密钥异或流内核工具。

#### `XorStreamKernels::XorStreamKernels`（方法）

```cpp
XorStreamKernels()
```

静态类，禁止实例化。

#### `XorStreamKernels::Xor`（方法）

```cpp
static SizeType Xor(UInt8* data, SizeType length, const UInt8* key, SizeType keyLength) noexcept
```

原地异或字节流与循环密钥。

- 参数 `data`：目标字节。
- 参数 `length`：字节数。
- 参数 `key`：密钥字节。
- 参数 `keyLength`：密钥长度。
- 返回：处理字节数；密钥为空返回 0。
#### `XorStreamKernels::XorOffset`（方法）

```cpp
static SizeType XorOffset(UInt8* data, SizeType length, const UInt8* key, SizeType keyLength, SizeType offset) noexcept
```

带起始偏移的原地循环密钥异或。

- 参数 `data`：目标字节。
- 参数 `length`：字节数。
- 参数 `key`：密钥字节。
- 参数 `keyLength`：密钥长度。
- 参数 `offset`：密钥起始偏移。
- 返回：处理字节数；密钥为空返回 0。
#### `XorStreamKernels::RepeatKey`（方法）

```cpp
static SizeType RepeatKey(const UInt8* key, SizeType keyLength, UInt8* output, SizeType length) noexcept
```

把密钥循环展开到输出缓冲区。

- 参数 `key`：密钥字节。
- 参数 `keyLength`：密钥长度。
- 参数 `output`：输出缓冲区。
- 参数 `length`：输出字节数。
- 返回：写入字节数；密钥为空返回 0。
#### `XorStreamKernels::XorBuffers`（方法）

```cpp
static SizeType XorBuffers(const UInt8* left, const UInt8* right, SizeType length, UInt8* output) noexcept
```

把两段等长字节异或写入输出缓冲区。

- 参数 `left`：左字节。
- 参数 `right`：右字节。
- 参数 `length`：字节数。
- 参数 `output`：输出缓冲区。
- 返回：输出字节数。
#### `XorStreamKernels::Fold`（方法）

```cpp
static UInt8 Fold(const UInt8* data, SizeType length, SizeType blockSize) noexcept
```

把字节流按块宽折叠为单字节异或值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `blockSize`：块宽（大于 0）。
- 返回：折叠结果；参数非法返回 0。
## ASL/Cryptography/Xoshiro.h

#### `SplitMix64Seeder`（类型）

```cpp
class SplitMix64Seeder final {
```

内部使用的 SplitMix64 播种类：把单个 64 位种子确定性地扩展成多个 互不相关的状态字。仅供本文件两个发生器使用。

#### `SplitMix64Seeder::SplitMix64Seeder`（方法）

```cpp
explicit SplitMix64Seeder(UInt64 seed) noexcept : state(seed)
```

以给定种子构造播种器。

- 参数 `seed`：64 位种子。
#### `SplitMix64Seeder::Next`（方法）

```cpp
UInt64 Next() noexcept
```

产生下一个 64 位混合值。

- 返回：下一个 64 位输出。
#### `Xoshiro256`（类型）

```cpp
class Xoshiro256 final {
```

类型 `Xoshiro256`：职责与用法见下列公开成员。

#### `Xoshiro256::StateType`（别名）

```cpp
using StateType = UInt64
```

状态字类型：64 位无符号整数。

#### `Xoshiro256::Xoshiro256`（方法）

```cpp
explicit Xoshiro256(UInt64 seed) noexcept
```

用单个种子构造，内部用 SplitMix64 扩展为 4 个状态字。

- 参数 `seed`：64 位种子。
#### `Xoshiro256::Xoshiro256`（方法）

```cpp
explicit Xoshiro256(const StateType state[4]) noexcept
```

用显式 4 字状态构造（例如参考测试向量 {1,2,3,4}）。

- 参数 `state`：指向 4 个状态字的数组；不得全为零。
#### `Xoshiro256::Next`（方法）

```cpp
UInt64 Next() noexcept
```

产生下一个 64 位输出（xoshiro256** 变换）并推进状态。

- 返回：[0, 2^64) 内的输出。
#### `Xoshiro256::NextUInt32`（方法）

```cpp
UInt32 NextUInt32() noexcept
```

产生 32 位输出：取 Next() 的高 32 位。

- 返回：[0, 2^32) 内的输出。
#### `Xoshiro256::NextDouble`（方法）

```cpp
Float64 NextDouble() noexcept
```

产生 [0, 1) 内的 64 位浮点数：取 Next() 高 53 位乘 2^-53。

- 返回：[0, 1) 内的 Float64。
#### `Xoshiro256::Jump`（方法）

```cpp
void Jump() noexcept
```

跳跃 2^128 步，等价于连续调用 Next() 2^128 次。

#### `Xoshiro256::LongJump`（方法）

```cpp
void LongJump() noexcept
```

长跳跃 2^192 步，等价于连续调用 Next() 2^192 次。

#### `Xoshiro256::SetState`（方法）

```cpp
void SetState(const StateType state[4]) noexcept
```

用 4 字数组设置当前状态。

- 参数 `state`：指向 4 个状态字的数组；不得全为零。
#### `Xoshiro256::GetState`（方法）

```cpp
void GetState(StateType state[4]) const noexcept
```

把当前状态导出到 4 字数组。

- 参数 `state`：接收 4 个状态字的数组，长度至少为 4。
#### `Xoshiro128`（类型）

```cpp
class Xoshiro128 final {
```

类型 `Xoshiro128`：职责与用法见下列公开成员。

#### `Xoshiro128::StateType`（别名）

```cpp
using StateType = UInt32
```

状态字类型：32 位无符号整数。

#### `Xoshiro128::Xoshiro128`（方法）

```cpp
explicit Xoshiro128(UInt64 seed) noexcept
```

用单个种子构造：SplitMix64 两次输出拆成 4 个 32 位状态字。

- 参数 `seed`：64 位种子。
#### `Xoshiro128::Xoshiro128`（方法）

```cpp
explicit Xoshiro128(const StateType state[4]) noexcept
```

用显式 4 字状态构造（例如参考测试向量 {1,2,3,4}）。

- 参数 `state`：指向 4 个状态字的数组；不得全为零。
#### `Xoshiro128::Next`（方法）

```cpp
UInt32 Next() noexcept
```

产生下一个 32 位输出（xoshiro128++ 变换）并推进状态。

- 返回：[0, 2^32) 内的输出。
#### `Xoshiro128::NextUInt32`（方法）

```cpp
UInt32 NextUInt32() noexcept
```

32 位版本无需截断，直接等价于 Next()（为 API 对称性保留）。

- 返回：[0, 2^32) 内的输出。
#### `Xoshiro128::NextDouble`（方法）

```cpp
Float64 NextDouble() noexcept
```

产生 [0, 1) 内的 64 位浮点数：取 Next() 高 23 位乘 2^-23。

- 返回：[0, 1) 内的 Float64。
#### `Xoshiro128::Jump`（方法）

```cpp
void Jump() noexcept
```

跳跃 2^64 步，等价于连续调用 Next() 2^64 次。

#### `Xoshiro128::LongJump`（方法）

```cpp
void LongJump() noexcept
```

长跳跃 2^96 步，等价于连续调用 Next() 2^96 次。

#### `Xoshiro128::SetState`（方法）

```cpp
void SetState(const StateType state[4]) noexcept
```

用 4 字数组设置当前状态。

- 参数 `state`：指向 4 个状态字的数组；不得全为零。
#### `Xoshiro128::GetState`（方法）

```cpp
void GetState(StateType state[4]) const noexcept
```

把当前状态导出到 4 字数组。

- 参数 `state`：接收 4 个状态字的数组，长度至少为 4。
## ASL/Cryptography/XteaBlock.h

#### `XteaBlock`（类型）

```cpp
class XteaBlock final {
```

XTEA 64 位分组加解密工具。

#### `XteaBlock::XteaBlock`（方法）

```cpp
XteaBlock()
```

静态类，禁止实例化。

#### `XteaBlock::BlockSize`（方法）

```cpp
static SizeType BlockSize() noexcept
```

返回分组字节数。

- 返回：固定 8 字节。
#### `XteaBlock::DeriveKeyWords`（方法）

```cpp
static SizeType DeriveKeyWords(const UInt8 key[16], UInt32 words[4]) noexcept
```

把 16 字节密钥按小端拆为 4 个 32 位字。

- 参数 `key`：密钥字节。
- 参数 `words`：输出 4 个字。
- 返回：写入字数（固定 4）；密钥为空返回 0。
#### `XteaBlock::EncryptBlock`（方法）

```cpp
static bool EncryptBlock(UInt32& v0, UInt32& v1, const UInt8 key[16]) noexcept
```

加密一个 64 位分组（64 轮 XTEA）。

- 参数 `v0`：左半字引用。
- 参数 `v1`：右半字引用。
- 参数 `key`：16 字节密钥。
- 返回：密钥非空返回 true。
#### `XteaBlock::DecryptBlock`（方法）

```cpp
static bool DecryptBlock(UInt32& v0, UInt32& v1, const UInt8 key[16]) noexcept
```

解密一个 64 位分组（64 轮 XTEA）。

- 参数 `v0`：左半字引用。
- 参数 `v1`：右半字引用。
- 参数 `key`：16 字节密钥。
- 返回：密钥非空返回 true。