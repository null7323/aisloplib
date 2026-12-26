# ASL API 参考 · Security

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 42 |
| 方法 / 函数 | 284 |
| 字段 | 17 |
| 枚举值 | 58 |
| 符号总数 | 401 |
| 已文档化 | 401 |

## 头文件

- `ASL/Security/AclScanPerfKernels.h`
- `ASL/Security/ChecksumAlgorithms.h`
- `ASL/Security/Claims.h`
- `ASL/Security/PasswordHasher.h`
- `ASL/Security/PasswordStrength.h`
- `ASL/Security/Principal.h`
- `ASL/Security/SecretSharing.h`
- `ASL/Security/Security.h`
- `ASL/Security/Srp.h`
- `ASL/Security/AccessControl/AccessControl.h`
- `ASL/Security/Cryptography/X509Certificates.h`

## ASL/Security/AclScanPerfKernels.h

#### `AclScanPerfKernels`（类型）

```cpp
class AclScanPerfKernels final {
```

策略文本扫描与哈希内核。

#### `AclScanPerfKernels::AclScanPerfKernels`（方法）

```cpp
AclScanPerfKernels()
```

静态类，禁止实例化。

#### `AclScanPerfKernels::AclScanPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType AclScanPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `AclScanPerfKernels::AclScanPerfKernelsHash64`（方法）

```cpp
static UInt64 AclScanPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `AclScanPerfKernels::AclScanPerfKernelsCountAsciiClasses`（方法）

```cpp
static void AclScanPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
## ASL/Security/ChecksumAlgorithms.h

#### `ChecksumAlgorithms`（类型）

```cpp
class ChecksumAlgorithms final {
```

校验与哈希算法集。

#### `ChecksumAlgorithms::ChecksumAlgorithms`（方法）

```cpp
ChecksumAlgorithms()
```

构造 `ChecksumAlgorithms`：按参数初始化实例。

#### `ChecksumAlgorithms::Crc16`（方法）

```cpp
static UInt16 Crc16(const UInt8* data, SizeType length) noexcept
```

CRC16-CCITT（多项式 0x1021，初值 0xFFFF）。

- 参数 `data`：字节。
- 参数 `length`：长度。
- 返回：16 位 CRC。
#### `ChecksumAlgorithms::Adler32`（方法）

```cpp
static UInt32 Adler32(const UInt8* data, SizeType length) noexcept
```

Adler-32（zlib 校验和，初值 1）。

- 参数 `data`：字节。
- 参数 `length`：长度。
- 返回：32 位校验和。
#### `ChecksumAlgorithms::Luhn`（方法）

```cpp
static bool Luhn(const char* digits, SizeType length) noexcept
```

Luhn 校验（信用卡号）。

- 参数 `digits`：数字串。
- 参数 `length`：长度。
- 返回：合法返回 true。
#### `ChecksumAlgorithms::Damm`（方法）

```cpp
static bool Damm(const char* digits, SizeType length) noexcept
```

Damm 校验（防相邻换位）。

- 参数 `digits`：数字串。
- 参数 `length`：长度。
- 返回：合法返回 true。
#### `ChecksumAlgorithms::Fnv1a32`（方法）

```cpp
static UInt32 Fnv1a32(const UInt8* data, SizeType length) noexcept
```

FNV-1a 32 位。

- 参数 `data`：字节。
- 参数 `length`：长度。
- 返回：哈希。
#### `ChecksumAlgorithms::Murmur3_32`（方法）

```cpp
static UInt32 Murmur3_32(const UInt8* data, SizeType length, UInt32 seed = 0) noexcept
```

MurmurHash3 x86_32。

- 参数 `data`：字节。
- 参数 `length`：长度。
- 参数 `seed`：种子。
- 返回：哈希。
#### `ChecksumAlgorithms::SipHash24`（方法）

```cpp
static UInt64 SipHash24(const UInt8* data, SizeType length, UInt64 key0 = 0, UInt64 key1 = 0) noexcept
```

SipHash-2-4（带密钥，默认键 0）。

- 参数 `data`：字节。
- 参数 `length`：长度。
- 参数 `key0`：密钥 0。
- 参数 `key1`：密钥 1。
- 返回：64 位哈希。
#### `ChecksumAlgorithms::XxHash32`（方法）

```cpp
static UInt32 XxHash32(const UInt8* data, SizeType length, UInt32 seed = 0) noexcept
```

xxHash32。

- 参数 `data`：字节。
- 参数 `length`：长度。
- 参数 `seed`：种子。
- 返回：哈希。
## ASL/Security/Claims.h

#### `Claim`（类型）

```cpp
class Claim {
```

类型 `Claim`：职责与用法见下列公开成员。

#### `Claim::Claim`（方法）

```cpp
Claim()
```

提供 `Claim` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Claim::Claim`（方法）

```cpp
Claim(String claimType, String claimValue, String claimIssuer = String("LOCAL AUTHORITY"), String claimOriginalIssuer = String()) : type(std::move(claimType)) , value(std::move(claimValue)) , issuer(std::move(claimIssuer)) , originalIssuer(claimOriginalIssuer.IsEmpty() ? issuer : std::move(claimO...
```

构造 `Claim`：按参数初始化实例。

- 参数 `claimType`：输入参数 `claimType`。
- 参数 `claimValue`：输入参数 `claimValue`。
- 参数 `claimIssuer`：输入参数 `claimIssuer`。
- 参数 `claimOriginalIssuer`：输入参数 `claimOriginalIssuer`。
#### `Claim::Type`（方法）

```cpp
const String& Type() const noexcept
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Claim::Value`（方法）

```cpp
const String& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Claim::Issuer`（方法）

```cpp
const String& Issuer() const noexcept
```

提供 `Issuer` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Claim::OriginalIssuer`（方法）

```cpp
const String& OriginalIssuer() const noexcept
```

提供 `OriginalIssuer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Claim::ValueType`（方法）

```cpp
const String& ValueType() const noexcept
```

提供 `ValueType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Claim::SetValueType`（方法）

```cpp
void SetValueType(const String& value_)
```

设置 `SetValueType` 对应的值；校验与副作用见实现。

- 参数 `value_`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes`（类型）

```cpp
class ClaimTypes {
```

类型 `ClaimTypes`：职责与用法见下列公开成员。

#### `ClaimTypes::Name`（方法）

```cpp
static const char* Name() noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::Role`（方法）

```cpp
static const char* Role() noexcept
```

提供 `Role` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::Email`（方法）

```cpp
static const char* Email() noexcept
```

提供 `Email` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::NameIdentifier`（方法）

```cpp
static const char* NameIdentifier() noexcept
```

提供 `NameIdentifier` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::GivenName`（方法）

```cpp
static const char* GivenName() noexcept
```

提供 `GivenName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::Surname`（方法）

```cpp
static const char* Surname() noexcept
```

提供 `Surname` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::Country`（方法）

```cpp
static const char* Country() noexcept
```

提供 `Country` 相关的功能；具体语义见实现。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ClaimTypes::DateOfBirth`（方法）

```cpp
static const char* DateOfBirth() noexcept
```

提供 `DateOfBirth` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::PostalCode`（方法）

```cpp
static const char* PostalCode() noexcept
```

提供 `PostalCode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::AuthenticationMethod`（方法）

```cpp
static const char* AuthenticationMethod() noexcept
```

提供 `AuthenticationMethod` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::AuthenticationInstant`（方法）

```cpp
static const char* AuthenticationInstant() noexcept
```

提供 `AuthenticationInstant` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::Thumbprint`（方法）

```cpp
static const char* Thumbprint() noexcept
```

提供 `Thumbprint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimTypes::Uri`（方法）

```cpp
static const char* Uri() noexcept
```

提供 `Uri` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity`（类型）

```cpp
class ClaimsIdentity : public Principal::IIdentity {
```

类型 `ClaimsIdentity`：职责与用法见下列公开成员。

#### `ClaimsIdentity::ClaimsIdentity`（方法）

```cpp
ClaimsIdentity()
```

提供 `ClaimsIdentity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::ClaimsIdentity`（方法）

```cpp
ClaimsIdentity(Collections::List<Claim> initialClaims, String authenticationType = String()) : claims(std::move(initialClaims)) , authenticationTypeName(std::move(authenticationType))
```

提供 `ClaimsIdentity` 相关的功能；具体语义见实现。

- 参数 `initialClaims`：其类型与用途由方法签名决定。
- 参数 `authenticationType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::ClaimsIdentity`（方法）

```cpp
ClaimsIdentity(String name, String authenticationType) : authenticationTypeName(std::move(authenticationType))
```

提供 `ClaimsIdentity` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `authenticationType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::Name`（方法）

```cpp
String Name() const override
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::AuthenticationType`（方法）

```cpp
String AuthenticationType() const override
```

提供 `AuthenticationType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::IsAuthenticated`（方法）

```cpp
bool IsAuthenticated() const override
```

判断 `IsAuthenticated` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ClaimsIdentity::Claims`（方法）

```cpp
const Collections::List<Claim>& Claims() const noexcept
```

提供 `Claims` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::AddClaim`（方法）

```cpp
void AddClaim(const Claim& claim)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `claim`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::RemoveClaim`（方法）

```cpp
void RemoveClaim(const Claim& claim)
```

移除 `RemoveClaim` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `claim`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::HasClaim`（方法）

```cpp
bool HasClaim(const String& claimType, const String& claimValue) const
```

判断当前对象是否具有 `HasClaim` 描述的特征或成员。

- 参数 `claimType`：其类型与用途由方法签名决定。
- 参数 `claimValue`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ClaimsIdentity::FindFirst`（方法）

```cpp
const Claim* FindFirst(const String& claimType) const
```

提供 `FindFirst` 相关的功能；具体语义见实现。

- 参数 `claimType`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ClaimsIdentity::FindAll`（方法）

```cpp
Collections::List<Claim> FindAll(const String& claimType) const
```

提供 `FindAll` 相关的功能；具体语义见实现。

- 参数 `claimType`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ClaimsIdentity::SetLabel`（方法）

```cpp
void SetLabel(const String& value)
```

设置 `SetLabel` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsIdentity::Label`（方法）

```cpp
const String& Label() const noexcept
```

提供 `Label` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsPrincipal`（类型）

```cpp
class ClaimsPrincipal : public Principal::IPrincipal {
```

类型 `ClaimsPrincipal`：职责与用法见下列公开成员。

#### `ClaimsPrincipal::ClaimsPrincipal`（方法）

```cpp
ClaimsPrincipal()
```

提供 `ClaimsPrincipal` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsPrincipal::ClaimsPrincipal`（方法）

```cpp
explicit ClaimsPrincipal(Collections::List<ClaimsIdentity> identities) : identities(std::move(identities))
```

提供 `ClaimsPrincipal` 相关的功能；具体语义见实现。

- 参数 `identities`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsPrincipal::ClaimsPrincipal`（方法）

```cpp
explicit ClaimsPrincipal(const ClaimsIdentity& identity)
```

提供 `ClaimsPrincipal` 相关的功能；具体语义见实现。

- 参数 `identity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsPrincipal::Identity`（方法）

```cpp
Memory::SharedPointer<Principal::IIdentity> Identity() const override
```

提供 `Identity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsPrincipal::IsInRole`（方法）

```cpp
bool IsInRole(const String& role) const override
```

判断 `IsInRole` 描述的条件是否成立。

- 参数 `role`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ClaimsPrincipal::Identities`（方法）

```cpp
const Collections::List<ClaimsIdentity>& Identities() const noexcept
```

提供 `Identities` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClaimsPrincipal::FindAll`（方法）

```cpp
Collections::List<Claim> FindAll(const String& claimType) const
```

提供 `FindAll` 相关的功能；具体语义见实现。

- 参数 `claimType`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ClaimsPrincipal::FindFirst`（方法）

```cpp
const Claim* FindFirst(const String& claimType) const
```

提供 `FindFirst` 相关的功能；具体语义见实现。

- 参数 `claimType`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ClaimsPrincipal::HasClaim`（方法）

```cpp
bool HasClaim(const String& claimType, const String& claimValue) const
```

判断当前对象是否具有 `HasClaim` 描述的特征或成员。

- 参数 `claimType`：其类型与用途由方法签名决定。
- 参数 `claimValue`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ClaimsPrincipal::AddIdentity`（方法）

```cpp
void AddIdentity(const ClaimsIdentity& identity)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `identity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Security/PasswordHasher.h

#### `PasswordHashOptions`（类型）

```cpp
struct PasswordHashOptions final {
```

口令哈希参数。

#### `PasswordHashOptions::Iterations`（字段）

```cpp
UInt32 Iterations = 100000
```

PBKDF2 迭代次数，默认 100000（OWASP 2023 的 SHA256 下限）。

#### `PasswordHashOptions::SaltBytes`（字段）

```cpp
SizeType SaltBytes = 16
```

盐长度（字节），默认 16。

#### `PasswordHashOptions::HashBytes`（字段）

```cpp
SizeType HashBytes = 32
```

派生密钥长度（字节），默认 32（等于 SHA256 摘要长度）。

#### `PasswordHasher`（类型）

```cpp
class PasswordHasher final {
```

口令哈希与校验。

#### `PasswordHasher::IsArgon2Record`（方法）

```cpp
static bool IsArgon2Record(const String& encoded)
```

记录是否采用 Argon2 格式（PHC 字符串）。

- 参数 `encoded`：记录文本。
- 返回：以 `$argon2` 开头时 true。
#### `PasswordHasher::HashArgon2id`（方法）

```cpp
static String HashArgon2id(const String& password, UInt32 memoryKiB = 65536, UInt32 iterations = 3, UInt32 parallelism = 4)
```

用 Argon2id 生成口令记录（PHC 字符串）。

- 参数 `password`：口令（UTF-8 原文）。
- 参数 `memoryKiB`：内存开销（KiB），默认 64 MiB。
- 参数 `iterations`：迭代轮数，默认 3。
- 参数 `parallelism`：并行度，默认 4。
- 返回：形如 `$argon2id$v=19$m=65536,t=3,p=4$salt$hash` 的记录； 参数非法或熵源失败时返回空串。
#### `PasswordHasher::Hash`（方法）

```cpp
static String Hash(const String& password)
```

用默认参数生成口令记录。

- 参数 `password`：口令（UTF-8 原文）。
- 返回：形如 `$pbkdf2-sha256$i=...$salt$hash` 的记录。
#### `PasswordHasher::Hash`（方法）

```cpp
static String Hash(const String& password, const PasswordHashOptions& options)
```

用指定参数生成口令记录。

- 参数 `password`：口令（UTF-8 原文）。
- 参数 `options`：参数。
- 返回：记录文本；参数非法时返回空串。
#### `PasswordHasher::Verify`（方法）

```cpp
static bool Verify(const String& password, const String& encoded)
```

校验口令。

- 参数 `password`：口令原文。
- 参数 `encoded`：记录文本。
- 返回：匹配时 true；记录格式非法也返回 false。
#### `PasswordHasher::Verify`（方法）

```cpp
static bool Verify(const String& password, const String& encoded, const PasswordHashOptions& options, bool& needsRehash)
```

校验口令，并报告是否需要按新参数重算。

- 参数 `password`：口令原文。
- 参数 `encoded`：记录文本。
- 参数 `options`：当前策略参数。
- 参数 `needsRehash`：输出：记录参数低于策略时为 true。
- 返回：匹配时 true。
#### `PasswordHasher::NeedsRehash`（方法）

```cpp
static bool NeedsRehash(const String& encoded, const PasswordHashOptions& options)
```

记录是否低于当前策略参数（需要重新哈希）。

- 参数 `encoded`：记录文本。
- 参数 `options`：当前策略参数。
- 返回：需要升级时 true；记录非法时也返回 true（应当重算）。
#### `PasswordHasher::IterationsOf`（方法）

```cpp
static UInt32 IterationsOf(const String& encoded)
```

记录中的迭代次数（用于诊断与统计）。

- 参数 `encoded`：记录文本。
- 返回：迭代次数；记录非法时返回 0。
## ASL/Security/PasswordStrength.h

#### `PasswordStrengthResult`（类型）

```cpp
struct PasswordStrengthResult final {
```

口令强度评估结果。

#### `PasswordStrengthResult::EntropyBits`（字段）

```cpp
double EntropyBits
```

估算熵（比特），已计入弱口令/连续序列的降权；空密码为 0。

#### `PasswordStrengthResult::Score`（字段）

```cpp
UInt32 Score
```

强度等级，0..4，依次对应 VeryWeak / Weak / Fair / Strong / VeryStrong。

#### `PasswordStrengthResult::Label`（字段）

```cpp
String Label
```

强度标签：VeryWeak / Weak / Fair / Strong / VeryStrong。

#### `PasswordStrengthResult::Warnings`（字段）

```cpp
Collections::List<String> Warnings
```

告警列表：空密码、长度不足、常见弱口令、连续序列、重复字符。

#### `PasswordStrength`（类型）

```cpp
class PasswordStrength final {
```

口令强度评估器：纯函数式，无内部状态，不依赖正则表达式。

- 说明：调用 `Evaluate` 即可得到一条完整结果；所有辅助过程均为私有静态函数， 不引入任何全局可变状态，可安全地在多线程中并发调用。
#### `PasswordStrength::Evaluate`（方法）

```cpp
static PasswordStrengthResult Evaluate(StringView password)
```

评估给定口令的强度。

- 参数 `password`：待评估口令的 UTF-8 只读视图。
- 返回：包含熵、分数、标签与告警的结果。
## ASL/Security/Principal.h

#### `SecurityException`（类型）

```cpp
class SecurityException : public Runtime::SystemException {
```

类型 `SecurityException`：职责与用法见下列公开成员。

#### `SecurityException::SecurityException`（方法）

```cpp
SecurityException() noexcept : Runtime::SystemException(String("Security error"))
```

提供 `SecurityException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SecurityException::SecurityException`（方法）

```cpp
explicit SecurityException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `SecurityException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IIdentity`（类型）

```cpp
class IIdentity {
```

类型 `IIdentity`：职责与用法见下列公开成员。

#### `IIdentity::~IIdentity`（方法）

```cpp
virtual ~IIdentity()
```

提供 `~IIdentity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IIdentity::Name`（方法）

```cpp
virtual String Name() const
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IIdentity::AuthenticationType`（方法）

```cpp
virtual String AuthenticationType() const
```

提供 `AuthenticationType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IIdentity::IsAuthenticated`（方法）

```cpp
virtual bool IsAuthenticated() const
```

判断 `IsAuthenticated` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IPrincipal`（类型）

```cpp
class IPrincipal {
```

类型 `IPrincipal`：职责与用法见下列公开成员。

#### `IPrincipal::~IPrincipal`（方法）

```cpp
virtual ~IPrincipal()
```

提供 `~IPrincipal` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPrincipal::Identity`（方法）

```cpp
virtual Memory::SharedPointer<IIdentity> Identity() const
```

提供 `Identity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPrincipal::IsInRole`（方法）

```cpp
virtual bool IsInRole(const String& role) const
```

判断 `IsInRole` 描述的条件是否成立。

- 参数 `role`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GenericIdentity`（类型）

```cpp
class GenericIdentity : public IIdentity {
```

类型 `GenericIdentity`：职责与用法见下列公开成员。

#### `GenericIdentity::GenericIdentity`（方法）

```cpp
GenericIdentity(String name, String authenticationType = String("Generic")) : identityName(std::move(name)) , authenticationTypeName(std::move(authenticationType))
```

提供 `GenericIdentity` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `authenticationType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericIdentity::Name`（方法）

```cpp
String Name() const override
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericIdentity::AuthenticationType`（方法）

```cpp
String AuthenticationType() const override
```

提供 `AuthenticationType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericIdentity::IsAuthenticated`（方法）

```cpp
bool IsAuthenticated() const override
```

判断 `IsAuthenticated` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GenericIdentity::SetName`（方法）

```cpp
void SetName(const String& value)
```

设置 `SetName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericIdentity::SetAuthenticationType`（方法）

```cpp
void SetAuthenticationType(const String& value)
```

设置 `SetAuthenticationType` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericPrincipal`（类型）

```cpp
class GenericPrincipal : public IPrincipal {
```

类型 `GenericPrincipal`：职责与用法见下列公开成员。

#### `GenericPrincipal::GenericPrincipal`（方法）

```cpp
explicit GenericPrincipal(Memory::SharedPointer<IIdentity> identityValue, Collections::List<String> roleList = Collections::List<String>()) : identityPointer(std::move(identityValue)) , roles(std::move(roleList))
```

构造 `GenericPrincipal`：按参数初始化实例。

- 参数 `identityValue`：输入参数 `identityValue`。
- 参数 `roleList`：输入参数 `roleList`。
#### `GenericPrincipal::Identity`（方法）

```cpp
Memory::SharedPointer<IIdentity> Identity() const override
```

提供 `Identity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericPrincipal::IsInRole`（方法）

```cpp
bool IsInRole(const String& role) const override
```

判断 `IsInRole` 描述的条件是否成立。

- 参数 `role`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GenericPrincipal::Roles`（方法）

```cpp
const Collections::List<String>& Roles() const noexcept
```

提供 `Roles` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericPrincipal::AddRole`（方法）

```cpp
void AddRole(const String& role)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `role`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GenericPrincipal::ClearRoles`（方法）

```cpp
void ClearRoles()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsBuiltInRole`（类型）

```cpp
enum class WindowsBuiltInRole : Int32 {
```

类型 `WindowsBuiltInRole`：职责与用法见下列公开成员。

#### `User`（枚举值）

```cpp
User = 1
```

枚举值 `User`。

#### `Administrator`（枚举值）

```cpp
Administrator = 2
```

枚举值 `Administrator`。

#### `Guest`（枚举值）

```cpp
Guest = 3
```

枚举值 `Guest`。

#### `PowerUser`（枚举值）

```cpp
PowerUser = 4
```

枚举值 `PowerUser`。

#### `AccountOperator`（枚举值）

```cpp
AccountOperator = 5
```

枚举值 `AccountOperator`。

#### `SystemOperator`（枚举值）

```cpp
SystemOperator = 6
```

枚举值 `SystemOperator`。

#### `PrintOperator`（枚举值）

```cpp
PrintOperator = 7
```

枚举值 `PrintOperator`。

#### `BackupOperator`（枚举值）

```cpp
BackupOperator = 8
```

枚举值 `BackupOperator`。

#### `Replicator`（枚举值）

```cpp
Replicator = 9
```

枚举值 `Replicator`。

#### `WindowsIdentity`（字段）

```cpp
friend class WindowsIdentity
```

字段 `WindowsIdentity`：保存所属类型的状态。

#### `WindowsImpersonationContext`（方法）

```cpp
WindowsImpersonationContext()
```

提供 `WindowsImpersonationContext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `~WindowsImpersonationContext`（方法）

```cpp
~WindowsImpersonationContext()
```

提供 `~WindowsImpersonationContext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsImpersonationContext`（方法）

```cpp
WindowsImpersonationContext(const WindowsImpersonationContext&)
```

函数 `WindowsImpersonationContext`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const WindowsImpersonationContext&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
WindowsImpersonationContext& operator=(const WindowsImpersonationContext&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `WindowsImpersonationContext`（方法）

```cpp
WindowsImpersonationContext(WindowsImpersonationContext&& other) noexcept : undone(other.undone)
```

提供 `WindowsImpersonationContext` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `operator`（方法）

```cpp
WindowsImpersonationContext& operator=(WindowsImpersonationContext&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Undo`（方法）

```cpp
void Undo()
```

提供 `Undo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsUndone`（方法）

```cpp
bool IsUndone() const noexcept
```

判断 `IsUndone` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `undone`（字段）

```cpp
bool undone = false
```

保存 `undone` 的状态；类型与取值范围见声明。

#### `WindowsIdentity`（类型）

```cpp
class WindowsIdentity : public IIdentity {
```

类型 `WindowsIdentity`：职责与用法见下列公开成员。

#### `WindowsIdentity::WindowsIdentity`（方法）

```cpp
WindowsIdentity()
```

提供 `WindowsIdentity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsIdentity::~WindowsIdentity`（方法）

```cpp
~WindowsIdentity() override
```

提供 `~WindowsIdentity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsIdentity::WindowsIdentity`（方法）

```cpp
WindowsIdentity(const WindowsIdentity&)
```

构造 `WindowsIdentity`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const WindowsIdentity&`。
#### `WindowsIdentity::operator`（方法）

```cpp
WindowsIdentity& operator=(const WindowsIdentity&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `WindowsIdentity::GetCurrent`（方法）

```cpp
static Memory::SharedPointer<WindowsIdentity> GetCurrent()
```

当前进程令牌

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsIdentity::GetAnonymous`（方法）

```cpp
static Memory::SharedPointer<WindowsIdentity> GetAnonymous()
```

匿名令牌（不打开进程令牌，仅用于表示"未认证"）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsIdentity::Name`（方法）

```cpp
String Name() const override
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsIdentity::AuthenticationType`（方法）

```cpp
String AuthenticationType() const override
```

提供 `AuthenticationType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsIdentity::IsAuthenticated`（方法）

```cpp
bool IsAuthenticated() const override
```

判断 `IsAuthenticated` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WindowsIdentity::Token`（方法）

```cpp
void* Token() const noexcept
```

提供 `Token` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `WindowsIdentity::IsInRole`（方法）

```cpp
bool IsInRole(WindowsBuiltInRole role) const
```

是否属于某个内建角色

- 参数 `role`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `WindowsIdentity::Impersonate`（方法）

```cpp
Memory::SharedPointer<WindowsImpersonationContext> Impersonate() const
```

模拟该身份；失败抛 SecurityException

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `WindowsPrincipal`（类型）

```cpp
class WindowsPrincipal : public IPrincipal {
```

类型 `WindowsPrincipal`：职责与用法见下列公开成员。

#### `WindowsPrincipal::WindowsPrincipal`（方法）

```cpp
explicit WindowsPrincipal(Memory::SharedPointer<WindowsIdentity> identityValue) : windowsIdentity(std::move(identityValue))
```

提供 `WindowsPrincipal` 相关的功能；具体语义见实现。

- 参数 `identityValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsPrincipal::Identity`（方法）

```cpp
Memory::SharedPointer<IIdentity> Identity() const override
```

提供 `Identity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WindowsPrincipal::IsInRole`（方法）

```cpp
bool IsInRole(const String& role) const override
```

判断 `IsInRole` 描述的条件是否成立。

- 参数 `role`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WindowsPrincipal::IsInRole`（方法）

```cpp
bool IsInRole(WindowsBuiltInRole role) const
```

判断 `IsInRole` 描述的条件是否成立。

- 参数 `role`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WindowsPrincipal::WindowsIdentityValue`（方法）

```cpp
Memory::SharedPointer<WindowsIdentity> WindowsIdentityValue() const
```

提供 `WindowsIdentityValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Security/SecretSharing.h

#### `AppendHexByte`（方法）

```cpp
inline void AppendHexByte(String& target, UInt8 value)
```

把单个字节按两位小写十六进制写入字符串。

- 参数 `target`：目标字符串。
- 参数 `value`：待写入的字节。
#### `AppendDecimal`（方法）

```cpp
inline void AppendDecimal(String& target, UInt32 value)
```

把无符号整数按十进制写入字符串（无前导零）。

- 参数 `target`：目标字符串。
- 参数 `value`：待写入的数值。
#### `ParseDecimal`（方法）

```cpp
inline bool ParseDecimal(const String& text, UInt32& value)
```

解析纯十进制无符号整数（不接受符号、空串或非数字）。

- 参数 `text`：待解析文本。
- 参数 `value`：输出数值。
- 返回：全部字符都是数字且未溢出时 true。
#### `HexNibble`（方法）

```cpp
inline int HexNibble(char character) noexcept
```

十六进制字符转半字节；非法字符返回 -1。

- 参数 `character`：待转换字符。
- 返回：0..15，或 -1。
#### `Gf256`（类型）

```cpp
class Gf256 final {
```

GF(2^8) 有限域运算（模多项式 0x11B，生成元 3）。

- 说明：所有成员都是无状态的静态函数，可并发调用。
#### `Gf256::Gf256`（方法）

```cpp
Gf256()
```

禁用实例化，只提供域运算。

#### `Gf256::Multiply`（方法）

```cpp
static UInt8 Multiply(UInt8 a, UInt8 b) noexcept
```

GF(2^8) 乘法。

- 参数 `a`：左操作数。
- 参数 `b`：右操作数。
- 返回：a·b mod 0x11B；任一操作数为 0 时结果为 0。
#### `Gf256::Divide`（方法）

```cpp
static UInt8 Divide(UInt8 a, UInt8 b) noexcept
```

GF(2^8) 除法。

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 返回：a/b；b 为 0 时返回 0（调用方应先校验除数）。
#### `Gf256::Inverse`（方法）

```cpp
static UInt8 Inverse(UInt8 a) noexcept
```

乘法逆元。

- 参数 `a`：操作数。
- 返回：a 的逆元；a 为 0 时返回 0（0 在域中没有逆元）。
#### `Gf256::Power`（方法）

```cpp
static UInt8 Power(UInt8 a, UInt32 exponent) noexcept
```

幂运算（平方-乘，O(log exponent)）。

- 参数 `a`：底数。
- 参数 `exponent`：指数。
- 返回：a^exponent；0^0 按惯例为 1，0 的正数次幂为 0。
#### `Share`（类型）

```cpp
struct Share {
```

一份秘密份额：x 坐标与等长的 y 值序列。

#### `Share::Index`（字段）

```cpp
UInt8 Index
```

x 坐标（1..255）。0 保留给秘密本身（即常数项），不能用作索引。

#### `Share::Data`（字段）

```cpp
Collections::List<UInt8> Data
```

各字节多项式在该 x 处的取值，长度与原始秘密相同。

#### `Share::ToHex`（方法）

```cpp
String ToHex() const
```

渲染为便于阅读的十六进制文本。

- 返回：形如 `01:ab12...` 的字符串（索引两位、数据逐字节两位）。
#### `SecretSharing`（类型）

```cpp
class SecretSharing final {
```

Shamir 门限拆分与还原。

#### `SecretSharing::SecretSharing`（方法）

```cpp
SecretSharing()
```

禁用实例化，全部为静态函数。

#### `SecretSharing::Split`（方法）

```cpp
static bool Split(const UInt8* secret, SizeType length, UInt8 threshold, UInt8 shareCount, Collections::List<Share>& out, String& error, Delegate<UInt8()> random = nullptr)
```

把秘密拆分为多份份额。

- 参数 `secret`：秘密字节；长度可为 0（此时各份额数据为空）。
- 参数 `length`：秘密字节数。
- 参数 `threshold`：门限 t（2..255）：至少需要这么多份才能还原。
- 参数 `shareCount`：份额总数 n（t..255）。
- 参数 `out`：输出份额，索引依次为 1..n。
- 参数 `error`：失败原因；成功时为空。
- 参数 `random`：可选的随机字节源；为空时使用系统熵源。
- 返回：成功时 true。
- 说明：每个秘密字节独立生成次数为 t-1 的多项式，常数项为该字节；随机源必须 提供均匀的 0..255 字节，否则门限性质不成立。
#### `SecretSharing::Combine`（方法）

```cpp
static bool Combine(const Collections::List<Share>& shares, UInt8 threshold, Collections::List<UInt8>& secret, String& error)
```

用份额还原秘密（拉格朗日插值在 x=0 求值）。

- 参数 `shares`：份额集合，至少 threshold 份。
- 参数 `threshold`：拆分时使用的门限 t。
- 参数 `secret`：输出秘密字节。
- 参数 `error`：失败原因；成功时为空。
- 返回：成功时 true。
- 说明：只使用前 threshold 份参与插值；但所有传入份额都会校验索引非 0、索引互异 且长度一致，以免混入损坏的分片。
#### `SecretSharing::SplitString`（方法）

```cpp
static bool SplitString(const String& secret, UInt8 threshold, UInt8 shareCount, Collections::List<Share>& out, String& error)
```

按 UTF-8/字节原文拆分字符串秘密。

- 参数 `secret`：秘密文本（按字节拆分，不做编码转换）。
- 参数 `threshold`：门限 t（2..255）。
- 参数 `shareCount`：份额总数 n（t..255）。
- 参数 `out`：输出份额。
- 参数 `error`：失败原因；成功时为空。
- 返回：成功时 true。
#### `SecretSharing::CombineString`（方法）

```cpp
static bool CombineString(const Collections::List<Share>& shares, UInt8 threshold, String& secret, String& error)
```

还原字符串秘密。

- 参数 `shares`：份额集合，至少 threshold 份。
- 参数 `threshold`：拆分时使用的门限 t。
- 参数 `secret`：输出文本（逐字节还原，可能包含任意字节）。
- 参数 `error`：失败原因；成功时为空。
- 返回：成功时 true。
#### `ShareCodec`（类型）

```cpp
class ShareCodec final {
```

份额的文本序列化：`ASLSS1;<threshold>;<index>;<hexdata>`。

#### `ShareCodec::ShareCodec`（方法）

```cpp
ShareCodec()
```

禁用实例化。

#### `ShareCodec::Encode`（方法）

```cpp
static String Encode(const Share& share, UInt8 threshold)
```

把份额编码为单行文本。

- 参数 `share`：份额。
- 参数 `threshold`：该份额所属的门限 t。
- 返回：形如 `ASLSS1;3;2;9f0a` 的文本。
#### `ShareCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Share& share, UInt8& threshold, String& error)
```

解析份额文本。

- 参数 `text`：编码文本。
- 参数 `share`：输出份额（失败时保持为空）。
- 参数 `threshold`：输出门限。
- 参数 `error`：失败原因；成功时为空。
- 返回：前缀、阈值、索引、十六进制数据全部合法时 true。
## ASL/Security/Srp.h

#### `SrpGroup`（类型）

```cpp
struct SrpGroup {
```

SRP 素数群。

#### `SrpGroup::Name`（字段）

```cpp
String Name
```

群名称（如 "RFC5054-1024"）。

#### `SrpGroup::Modulus`（字段）

```cpp
ASL::Mathematics::BigInt Modulus
```

素数模数 N。

#### `SrpGroup::Generator`（字段）

```cpp
ASL::Mathematics::BigInt Generator
```

生成元 g。

#### `SrpGroups`（类型）

```cpp
class SrpGroups final {
```

RFC 5054 附录 A 推荐群。

#### `SrpGroups::SrpGroups`（方法）

```cpp
SrpGroups()
```

禁用实例化，只提供内置群参数。

#### `SrpGroups::Rfc5054_1024`（方法）

```cpp
static SrpGroup Rfc5054_1024()
```

1024 位群（测试与兼容旧实现；新部署建议 2048+）。

- 返回：1024 位 SRP 群。
#### `Srp6a`（类型）

```cpp
class Srp6a {
```

SRP-6a 会话（Hasher 决定 H）。

#### `Srp6a::Srp6a`（方法）

```cpp
Srp6a()
```

禁用实例化，协议步骤都是静态函数。

#### `Srp6a::GeneratePrivateScalar`（方法）

```cpp
static ASL::Mathematics::BigInt GeneratePrivateScalar()
```

生成随机临时私钥（256 位随机数）。

- 返回：私钥标量 a / b。
#### `Srp6a::GenerateVerifier`（方法）

```cpp
static ASL::Mathematics::BigInt GenerateVerifier(const SrpGroup& group, const StringView& identity, const StringView& password, const Byte* salt, SizeType saltLength)
```

计算口令验证器 v = g^x mod N。

- 参数 `group`：SRP 群。
- 参数 `identity`：用户名 I。
- 参数 `password`：口令 P。
- 参数 `salt`：盐字节。
- 参数 `saltLength`：盐字节数。
- 返回：验证器 v。
#### `Srp6a::GenerateClientPublic`（方法）

```cpp
static ASL::Mathematics::BigInt GenerateClientPublic(const SrpGroup& group, const ASL::Mathematics::BigInt& privateScalar)
```

客户端临时公钥 A = g^a mod N。

- 参数 `group`：SRP 群。
- 参数 `privateScalar`：私钥 a。
- 返回：公钥 A。
#### `Srp6a::GenerateServerPublic`（方法）

```cpp
static ASL::Mathematics::BigInt GenerateServerPublic(const SrpGroup& group, const ASL::Mathematics::BigInt& verifier, const ASL::Mathematics::BigInt& privateScalar)
```

服务端临时公钥 B = (k·v + g^b) mod N。

- 参数 `group`：SRP 群。
- 参数 `verifier`：验证器 v。
- 参数 `privateScalar`：私钥 b。
- 返回：公钥 B；非法（B ≡ 0）时返回 0。
#### `Srp6a::TryComputeClientSession`（方法）

```cpp
static bool TryComputeClientSession( const SrpGroup& group, const StringView& identity, const StringView& password, const Byte* salt, SizeType saltLength, const ASL::Mathematics::BigInt& clientPrivate, const ASL::Mathematics::BigInt& clientPublic, const ASL::Mathematics::BigInt& serverPublic, ASL...
```

客户端会话密钥 S = (B − k·g^x)^(a + u·x) mod N。

- 参数 `group`：SRP 群。
- 参数 `identity`：用户名。
- 参数 `password`：口令。
- 参数 `salt`：盐。
- 参数 `saltLength`：盐字节数。
- 参数 `clientPrivate`：客户端私钥 a。
- 参数 `clientPublic`：客户端公钥 A。
- 参数 `serverPublic`：服务端公钥 B。
- 参数 `premasterSecret`：输出预共享密钥 S。
- 返回：B 非法（≡0 或 ≡1）时 false。
#### `Srp6a::TryComputeServerSession`（方法）

```cpp
static bool TryComputeServerSession( const SrpGroup& group, const ASL::Mathematics::BigInt& verifier, const ASL::Mathematics::BigInt& clientPublic, const ASL::Mathematics::BigInt& serverPublic, const ASL::Mathematics::BigInt& serverPrivate, ASL::Mathematics::BigInt& premasterSecret)
```

服务端会话密钥 S = (A · v^u)^b mod N。

- 参数 `group`：SRP 群。
- 参数 `verifier`：验证器 v。
- 参数 `clientPublic`：客户端公钥 A（必须非 0、非 ≡N）。
- 参数 `serverPublic`：服务端公钥 B。
- 参数 `serverPrivate`：服务端私钥 b。
- 参数 `premasterSecret`：输出预共享密钥 S。
- 返回：A 非法时 false（防 N-1 攻击）。
#### `Srp6a::ComputeK`（方法）

```cpp
static ASL::Mathematics::BigInt ComputeK(const SrpGroup& group)
```

k = H(N | PAD(g))（PAD 到 N 的字节长度）。

- 参数 `group`：SRP 群。
- 返回：k 值。
#### `Srp6a::ComputeX`（方法）

```cpp
static ASL::Mathematics::BigInt ComputeX(const StringView& identity, const StringView& password, const Byte* salt, SizeType saltLength)
```

x = H(s | H(I ":" P))。

- 参数 `identity`：用户名。
- 参数 `password`：口令。
- 参数 `salt`：盐。
- 参数 `saltLength`：盐字节数。
- 返回：x 值。
#### `Srp6a::ComputeU`（方法）

```cpp
static ASL::Mathematics::BigInt ComputeU(const SrpGroup& group, const ASL::Mathematics::BigInt& clientPublic, const ASL::Mathematics::BigInt& serverPublic)
```

u = H(PAD(A) | PAD(B))。

- 参数 `group`：SRP 群。
- 参数 `clientPublic`：A。
- 参数 `serverPublic`：B。
- 返回：u 值。
#### `Srp6a::AppendBigIntPadded`（方法）

```cpp
static void AppendBigIntPadded(Hasher& hasher, const ASL::Mathematics::BigInt& value, const ASL::Mathematics::BigInt& modulus)
```

把 BigInt 以大端定长字节写入哈希（PAD 到 modulus 的字节数）。

- 参数 `hasher`：哈希实例。
- 参数 `value`：整数。
- 参数 `modulus`：用于确定 PAD 长度的模数。
## ASL/Security/AccessControl/AccessControl.h

#### `AccessControlType`（类型）

```cpp
enum class AccessControlType : UInt8 {
```

类型 `AccessControlType`：职责与用法见下列公开成员。

#### `Allow`（枚举值）

```cpp
Allow = 0
```

枚举值 `Allow`。

#### `Deny`（枚举值）

```cpp
Deny = 1
```

枚举值 `Deny`。

#### `InheritanceFlags`（类型）

```cpp
enum class InheritanceFlags : UInt8 {
```

类型 `InheritanceFlags`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `ContainerInherit`（枚举值）

```cpp
ContainerInherit = 1
```

枚举值 `ContainerInherit`。

#### `ObjectInherit`（枚举值）

```cpp
ObjectInherit = 2
```

枚举值 `ObjectInherit`。

#### `operator`（方法）

```cpp
inline InheritanceFlags operator|(InheritanceFlags left, InheritanceFlags right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline InheritanceFlags& operator|=(InheritanceFlags& left, InheritanceFlags right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `PropagationFlags`（类型）

```cpp
enum class PropagationFlags : UInt8 {
```

类型 `PropagationFlags`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `NoPropagateInherit`（枚举值）

```cpp
NoPropagateInherit = 1
```

枚举值 `NoPropagateInherit`。

#### `InheritOnly`（枚举值）

```cpp
InheritOnly = 2
```

枚举值 `InheritOnly`。

#### `AccessControlSections`（类型）

```cpp
enum class AccessControlSections : UInt8 {
```

类型 `AccessControlSections`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Owner`（枚举值）

```cpp
Owner = 1
```

枚举值 `Owner`。

#### `Group`（枚举值）

```cpp
Group = 2
```

枚举值 `Group`。

#### `Access`（枚举值）

```cpp
Access = 4
```

枚举值 `Access`。

#### `Audit`（枚举值）

```cpp
Audit = 8
```

枚举值 `Audit`。

#### `All`（枚举值）

```cpp
All = 15
```

枚举值 `All`。

#### `operator`（方法）

```cpp
inline AccessControlSections operator|(AccessControlSections left, AccessControlSections right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `FileSystemRights`（类型）

```cpp
enum class FileSystemRights : UInt32 {
```

与 System.Security.AccessControl.FileSystemRights 的数值保持一致

#### `ListDirectory`（枚举值）

```cpp
ListDirectory = 0x1
```

枚举值 `ListDirectory`。

#### `ReadData`（枚举值）

```cpp
ReadData = 0x1
```

枚举值 `ReadData`。

#### `WriteData`（枚举值）

```cpp
WriteData = 0x2
```

枚举值 `WriteData`。

#### `CreateFiles`（枚举值）

```cpp
CreateFiles = 0x2
```

枚举值 `CreateFiles`。

#### `AppendData`（枚举值）

```cpp
AppendData = 0x4
```

枚举值 `AppendData`。

#### `CreateDirectories`（枚举值）

```cpp
CreateDirectories = 0x4
```

枚举值 `CreateDirectories`。

#### `ReadExtendedAttributes`（枚举值）

```cpp
ReadExtendedAttributes = 0x8
```

枚举值 `ReadExtendedAttributes`。

#### `WriteExtendedAttributes`（枚举值）

```cpp
WriteExtendedAttributes = 0x10
```

枚举值 `WriteExtendedAttributes`。

#### `Traverse`（枚举值）

```cpp
Traverse = 0x20
```

枚举值 `Traverse`。

#### `ExecuteFile`（枚举值）

```cpp
ExecuteFile = 0x20
```

枚举值 `ExecuteFile`。

#### `DeleteSubdirectoriesAndFiles`（枚举值）

```cpp
DeleteSubdirectoriesAndFiles = 0x40
```

枚举值 `DeleteSubdirectoriesAndFiles`。

#### `ReadAttributes`（枚举值）

```cpp
ReadAttributes = 0x80
```

枚举值 `ReadAttributes`。

#### `WriteAttributes`（枚举值）

```cpp
WriteAttributes = 0x100
```

枚举值 `WriteAttributes`。

#### `Delete`（枚举值）

```cpp
Delete = 0x10000
```

枚举值 `Delete`。

#### `ReadPermissions`（枚举值）

```cpp
ReadPermissions = 0x20000
```

枚举值 `ReadPermissions`。

#### `ChangePermissions`（枚举值）

```cpp
ChangePermissions = 0x40000
```

枚举值 `ChangePermissions`。

#### `TakeOwnership`（枚举值）

```cpp
TakeOwnership = 0x80000
```

枚举值 `TakeOwnership`。

#### `Synchronize`（枚举值）

```cpp
Synchronize = 0x100000
```

枚举值 `Synchronize`。

#### `FullControl`（枚举值）

```cpp
FullControl = 0x1F01FF
```

枚举值 `FullControl`。

#### `Modify`（枚举值）

```cpp
Modify = 0x301BF
```

枚举值 `Modify`。

#### `ReadAndExecute`（枚举值）

```cpp
ReadAndExecute = 0x200A9
```

枚举值 `ReadAndExecute`。

#### `Read`（枚举值）

```cpp
Read = 0x20089
```

枚举值 `Read`。

#### `Write`（枚举值）

```cpp
Write = 0x116
```

枚举值 `Write`。

#### `operator`（方法）

```cpp
inline FileSystemRights operator|(FileSystemRights left, FileSystemRights right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `WellKnownSidType`（类型）

```cpp
enum class WellKnownSidType : UInt8 {
```

知名 SID

#### `WorldSid`（枚举值）

```cpp
WorldSid = 0,               // S-1-1-0
```

枚举值 `WorldSid`。

#### `LocalSid`（枚举值）

```cpp
LocalSid = 1,               // S-1-2-0
```

枚举值 `LocalSid`。

#### `CreatorOwnerSid`（枚举值）

```cpp
CreatorOwnerSid = 2,        // S-1-3-0
```

枚举值 `CreatorOwnerSid`。

#### `NetworkSid`（枚举值）

```cpp
NetworkSid = 3,             // S-1-5-2
```

枚举值 `NetworkSid`。

#### `LocalSystemSid`（枚举值）

```cpp
LocalSystemSid = 4,         // S-1-5-18
```

枚举值 `LocalSystemSid`。

#### `LocalServiceSid`（枚举值）

```cpp
LocalServiceSid = 5,        // S-1-5-19
```

枚举值 `LocalServiceSid`。

#### `NetworkServiceSid`（枚举值）

```cpp
NetworkServiceSid = 6,      // S-1-5-20
```

枚举值 `NetworkServiceSid`。

#### `BuiltinAdministratorsSid`（枚举值）

```cpp
BuiltinAdministratorsSid = 7,   // S-1-5-32-544
```

枚举值 `BuiltinAdministratorsSid`。

#### `BuiltinUsersSid`（枚举值）

```cpp
BuiltinUsersSid = 8,            // S-1-5-32-545
```

枚举值 `BuiltinUsersSid`。

#### `BuiltinGuestsSid`（枚举值）

```cpp
BuiltinGuestsSid = 9,           // S-1-5-32-546
```

枚举值 `BuiltinGuestsSid`。

#### `AuthenticatedUserSid`（枚举值）

```cpp
AuthenticatedUserSid = 10,      // S-1-5-11
```

枚举值 `AuthenticatedUserSid`。

#### `AnonymousSid`（枚举值）

```cpp
AnonymousSid = 11               // S-1-5-7
```

枚举值 `AnonymousSid`。

#### `SecurityIdentifier`（类型）

```cpp
class SecurityIdentifier {
```

类型 `SecurityIdentifier`：职责与用法见下列公开成员。

#### `SecurityIdentifier::SecurityIdentifier`（方法）

```cpp
SecurityIdentifier()
```

提供 `SecurityIdentifier` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SecurityIdentifier::SecurityIdentifier`（方法）

```cpp
explicit SecurityIdentifier(const String& sidText) : text(sidText)
```

提供 `SecurityIdentifier` 相关的功能；具体语义见实现。

- 参数 `sidText`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SecurityIdentifier::FromWellKnown`（方法）

```cpp
static SecurityIdentifier FromWellKnown(WellKnownSidType type)
```

从输入构造或解析出 `FromWellKnown` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SecurityIdentifier::TryParse`（方法）

```cpp
static bool TryParse(const String& text, SecurityIdentifier& identifier)
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `identifier`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SecurityIdentifier::Value`（方法）

```cpp
const String& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SecurityIdentifier::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SecurityIdentifier::IsWellKnown`（方法）

```cpp
bool IsWellKnown(WellKnownSidType type) const
```

判断 `IsWellKnown` 描述的条件是否成立。

- 参数 `type`：类型标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SecurityIdentifier::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SecurityIdentifier::operator`（方法）

```cpp
bool operator==(const SecurityIdentifier& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SecurityIdentifier::operator`（方法）

```cpp
bool operator!=(const SecurityIdentifier& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IdentityReference`（类型）

```cpp
class IdentityReference {
```

类型 `IdentityReference`：职责与用法见下列公开成员。

#### `IdentityReference::IdentityReference`（方法）

```cpp
IdentityReference()
```

提供 `IdentityReference` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdentityReference::IdentityReference`（方法）

```cpp
explicit IdentityReference(const String& value) : raw(value) , sidForm(value.StartsWith("S-1-"))
```

提供 `IdentityReference` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdentityReference::Value`（方法）

```cpp
const String& Value() const noexcept
```

"DOMAIN\\user" 或 "S-1-5-21-..."

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdentityReference::IsSidForm`（方法）

```cpp
bool IsSidForm() const noexcept
```

判断 `IsSidForm` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IdentityReference::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IdentityReference::TranslateToSid`（方法）

```cpp
String TranslateToSid() const
```

转成 SID 文本（NTAccount 形式需要查询本机账户）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IdentityReference::ToSecurityIdentifier`（方法）

```cpp
SecurityIdentifier ToSecurityIdentifier() const
```

提供 `ToSecurityIdentifier` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IdentityReference::operator`（方法）

```cpp
bool operator==(const IdentityReference& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `FileSystemAccessRule`（类型）

```cpp
class FileSystemAccessRule {
```

类型 `FileSystemAccessRule`：职责与用法见下列公开成员。

#### `FileSystemAccessRule::FileSystemAccessRule`（方法）

```cpp
FileSystemAccessRule()
```

提供 `FileSystemAccessRule` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::FileSystemAccessRule`（方法）

```cpp
FileSystemAccessRule(IdentityReference identity, FileSystemRights rights, AccessControlType type) : identityValue(std::move(identity)) , rightsValue(rights) , typeValue(type)
```

构造 `FileSystemAccessRule`：按参数初始化实例。

- 参数 `identity`：输入参数 `identity`。
- 参数 `rights`：输入参数 `rights`。
- 参数 `type`：输入参数 `type`。
#### `FileSystemAccessRule::FileSystemAccessRule`（方法）

```cpp
FileSystemAccessRule(IdentityReference identity, FileSystemRights rights, InheritanceFlags inheritance, PropagationFlags propagation, AccessControlType type) : identityValue(std::move(identity)) , rightsValue(rights) , typeValue(type) , inheritanceValue(inheritance) , propagationValue(propagation)
```

构造 `FileSystemAccessRule`：按参数初始化实例。

- 参数 `identity`：输入参数 `identity`。
- 参数 `rights`：输入参数 `rights`。
- 参数 `inheritance`：输入参数 `inheritance`。
- 参数 `propagation`：输入参数 `propagation`。
- 参数 `type`：输入参数 `type`。
#### `FileSystemAccessRule::Identity`（方法）

```cpp
const IdentityReference& Identity() const noexcept
```

提供 `Identity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::Rights`（方法）

```cpp
FileSystemRights Rights() const noexcept
```

提供 `Rights` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::AccessControlTypeValue`（方法）

```cpp
AccessControlType AccessControlTypeValue() const noexcept
```

提供 `AccessControlTypeValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::Inheritance`（方法）

```cpp
InheritanceFlags Inheritance() const noexcept
```

提供 `Inheritance` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::Propagation`（方法）

```cpp
PropagationFlags Propagation() const noexcept
```

提供 `Propagation` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::IsInherited`（方法）

```cpp
bool IsInherited() const noexcept
```

判断 `IsInherited` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemAccessRule::SetInherited`（方法）

```cpp
void SetInherited(bool value) noexcept
```

设置 `SetInherited` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::SetIdentity`（方法）

```cpp
void SetIdentity(const IdentityReference& value)
```

设置 `SetIdentity` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::SetRights`（方法）

```cpp
void SetRights(FileSystemRights value) noexcept
```

设置 `SetRights` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::SetAccessControlType`（方法）

```cpp
void SetAccessControlType(AccessControlType value) noexcept
```

设置 `SetAccessControlType` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::SetInheritance`（方法）

```cpp
void SetInheritance(InheritanceFlags value) noexcept
```

设置 `SetInheritance` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemAccessRule::SetPropagation`（方法）

```cpp
void SetPropagation(PropagationFlags value) noexcept
```

设置 `SetPropagation` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity`（类型）

```cpp
class FileSystemSecurity {
```

类型 `FileSystemSecurity`：职责与用法见下列公开成员。

#### `FileSystemSecurity::FileSystemSecurity`（方法）

```cpp
FileSystemSecurity()
```

提供 `FileSystemSecurity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::FileSystemSecurity`（方法）

```cpp
explicit FileSystemSecurity(String targetPath) : path(std::move(targetPath))
```

提供 `FileSystemSecurity` 相关的功能；具体语义见实现。

- 参数 `targetPath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::Path`（方法）

```cpp
const String& Path() const noexcept
```

提供 `Path` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::SetPath`（方法）

```cpp
void SetPath(const String& value)
```

设置 `SetPath` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::GetAccessRules`（方法）

```cpp
Collections::List<FileSystemAccessRule> GetAccessRules( bool includeExplicit, bool includeInherited) const
```

读取访问规则（includeExplicit / includeInherited 决定是否过滤）

#### `FileSystemSecurity::GetAccessRules`（方法）

```cpp
Collections::List<FileSystemAccessRule> GetAccessRules() const
```

获取 `GetAccessRules` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `FileSystemSecurity::AddAccessRule`（方法）

```cpp
void AddAccessRule(const FileSystemAccessRule& rule)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `rule`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::RemoveAccessRule`（方法）

```cpp
void RemoveAccessRule(const FileSystemAccessRule& rule)
```

移除 `RemoveAccessRule` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `rule`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::SetAccessRule`（方法）

```cpp
void SetAccessRule(const FileSystemAccessRule& rule)
```

设置 `SetAccessRule` 对应的值；校验与副作用见实现。

- 参数 `rule`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::ResetAccessRule`（方法）

```cpp
void ResetAccessRule(const FileSystemAccessRule& rule)
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 参数 `rule`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::PurgeAccessRules`（方法）

```cpp
void PurgeAccessRules(const IdentityReference& identity)
```

提供 `PurgeAccessRules` 相关的功能；具体语义见实现。

- 参数 `identity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::HasAccessRule`（方法）

```cpp
bool HasAccessRule(const FileSystemAccessRule& rule) const
```

判断当前对象是否具有 `HasAccessRule` 描述的特征或成员。

- 参数 `rule`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemSecurity::GetOwner`（方法）

```cpp
IdentityReference GetOwner() const
```

获取 `GetOwner` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `FileSystemSecurity::SetOwner`（方法）

```cpp
void SetOwner(const IdentityReference& owner)
```

设置 `SetOwner` 对应的值；校验与副作用见实现。

- 参数 `owner`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::SetAccessRuleProtection`（方法）

```cpp
void SetAccessRuleProtection(bool isProtected, bool preserveInheritance)
```

把当前规则写回文件系统 对应 ObjectSecurity.SetAccessRuleProtection： isProtected = true 断开从父容器继承的 ACE； preserveInheritance = true 时把当前继承来的 ACE 复制成本对象的显式 ACE。

- 参数 `isProtected`：其类型与用途由方法签名决定。
- 参数 `preserveInheritance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::IsDaclProtected`（方法）

```cpp
bool IsDaclProtected() const noexcept
```

判断 `IsDaclProtected` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemSecurity::Persist`（方法）

```cpp
bool Persist(const String& targetPath, AccessControlSections sections = AccessControlSections::Access)
```

函数 `Persist`：按参数完成对应操作。

- 参数 `targetPath`：输入参数 `targetPath`。
- 参数 `sections`：输入参数 `sections`。
- 返回：操作结果。
#### `FileSystemSecurity::Persist`（方法）

```cpp
bool Persist()
```

提供 `Persist` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemSecurity::AddFullControl`（方法）

```cpp
void AddFullControl(const IdentityReference& identity)
```

添加一条允许完全控制的规则（常用快捷方式）

- 参数 `identity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSecurity`（类型）

```cpp
class FileSecurity final : public FileSystemSecurity {
```

类型 `FileSecurity`：职责与用法见下列公开成员。

#### `FileSecurity::FileSecurity`（方法）

```cpp
FileSecurity()
```

提供 `FileSecurity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSecurity::FileSecurity`（方法）

```cpp
explicit FileSecurity(const String& path) : FileSystemSecurity(path)
```

提供 `FileSecurity` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectorySecurity`（类型）

```cpp
class DirectorySecurity final : public FileSystemSecurity {
```

类型 `DirectorySecurity`：职责与用法见下列公开成员。

#### `DirectorySecurity::DirectorySecurity`（方法）

```cpp
DirectorySecurity()
```

提供 `DirectorySecurity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectorySecurity::DirectorySecurity`（方法）

```cpp
explicit DirectorySecurity(const String& path) : FileSystemSecurity(path)
```

提供 `DirectorySecurity` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToWide`（方法）

```cpp
inline std::wstring ToWide(const String& text)
```

执行 `ToWide` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FromWide`（方法）

```cpp
inline String FromWide(const wchar_t* text)
```

从输入构造或解析出 `FromWide` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SidToText`（方法）

```cpp
inline String SidToText(PSID sid)
```

执行 `SidToText` 定义的操作；具体语义见实现。

- 参数 `sid`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AccountNameToSid`（方法）

```cpp
inline String AccountNameToSid(const String& account)
```

用 LookupAccountName 把 "user" / "DOMAIN\\user" 转成 SID

- 参数 `account`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RightsFromMask`（方法）

```cpp
inline FileSystemRights RightsFromMask(UInt32 mask) noexcept
```

执行 `RightsFromMask` 定义的操作；具体语义见实现。

- 参数 `mask`：位掩码。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InheritanceFromMask`（方法）

```cpp
inline InheritanceFlags InheritanceFromMask(Byte mask) noexcept
```

执行 `InheritanceFromMask` 定义的操作；具体语义见实现。

- 参数 `mask`：位掩码。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropagationFromMask`（方法）

```cpp
inline PropagationFlags PropagationFromMask(Byte mask) noexcept
```

执行 `PropagationFromMask` 定义的操作；具体语义见实现。

- 参数 `mask`：位掩码。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TranslateToSid`（方法）

```cpp
inline String IdentityReference::TranslateToSid() const
```

函数 `TranslateToSid`：按参数完成对应操作。

- 返回：操作结果。
#### `GetAccessRules`（方法）

```cpp
inline Collections::List<FileSystemAccessRule> FileSystemSecurity::GetAccessRules( bool includeExplicit, bool includeInherited) const
```

函数 `GetAccessRules`：按参数完成对应操作。

- 参数 `includeExplicit`：输入参数 `includeExplicit`。
- 参数 `includeInherited`：输入参数 `includeInherited`。
- 返回：操作结果。
#### `Persist`（方法）

```cpp
inline bool FileSystemSecurity::Persist(const String& targetPath, AccessControlSections sections)
```

函数 `Persist`：按参数完成对应操作。

- 参数 `targetPath`：输入参数 `targetPath`。
- 参数 `sections`：输入参数 `sections`。
- 返回：操作结果。
#### `AddAccessRule`（方法）

```cpp
inline void FileSystemSecurity::AddAccessRule(const FileSystemAccessRule& rule)
```

函数 `AddAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `RemoveAccessRule`（方法）

```cpp
inline void FileSystemSecurity::RemoveAccessRule(const FileSystemAccessRule& rule)
```

函数 `RemoveAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `SetAccessRule`（方法）

```cpp
inline void FileSystemSecurity::SetAccessRule(const FileSystemAccessRule& rule)
```

函数 `SetAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `ResetAccessRule`（方法）

```cpp
inline void FileSystemSecurity::ResetAccessRule(const FileSystemAccessRule& rule)
```

函数 `ResetAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `PurgeAccessRules`（方法）

```cpp
inline void FileSystemSecurity::PurgeAccessRules(const IdentityReference& identity)
```

函数 `PurgeAccessRules`：按参数完成对应操作。

- 参数 `identity`：输入参数 `identity`。
- 返回：操作结果。
#### `HasAccessRule`（方法）

```cpp
inline bool FileSystemSecurity::HasAccessRule(const FileSystemAccessRule& rule) const
```

函数 `HasAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `GetOwner`（方法）

```cpp
inline IdentityReference FileSystemSecurity::GetOwner() const
```

函数 `GetOwner`：按参数完成对应操作。

- 返回：操作结果。
#### `SetOwner`（方法）

```cpp
inline void FileSystemSecurity::SetOwner(const IdentityReference& value)
```

函数 `SetOwner`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `TranslateToSid`（方法）

```cpp
inline String IdentityReference::TranslateToSid() const
```

函数 `TranslateToSid`：按参数完成对应操作。

- 返回：操作结果。
#### `GetAccessRules`（方法）

```cpp
inline Collections::List<FileSystemAccessRule> FileSystemSecurity::GetAccessRules( bool includeExplicit, bool includeInherited) const
```

函数 `GetAccessRules`：按参数完成对应操作。

- 参数 `includeExplicit`：输入参数 `includeExplicit`。
- 参数 `includeInherited`：输入参数 `includeInherited`。
- 返回：操作结果。
#### `Persist`（方法）

```cpp
inline bool FileSystemSecurity::Persist(const String& targetPath, AccessControlSections sections)
```

函数 `Persist`：按参数完成对应操作。

- 参数 `targetPath`：输入参数 `targetPath`。
- 参数 `sections`：输入参数 `sections`。
- 返回：操作结果。
#### `AddAccessRule`（方法）

```cpp
inline void FileSystemSecurity::AddAccessRule(const FileSystemAccessRule& rule)
```

函数 `AddAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `RemoveAccessRule`（方法）

```cpp
inline void FileSystemSecurity::RemoveAccessRule(const FileSystemAccessRule& rule)
```

函数 `RemoveAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `SetAccessRule`（方法）

```cpp
inline void FileSystemSecurity::SetAccessRule(const FileSystemAccessRule& rule)
```

函数 `SetAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `ResetAccessRule`（方法）

```cpp
inline void FileSystemSecurity::ResetAccessRule(const FileSystemAccessRule& rule)
```

函数 `ResetAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `PurgeAccessRules`（方法）

```cpp
inline void FileSystemSecurity::PurgeAccessRules(const IdentityReference& identity)
```

函数 `PurgeAccessRules`：按参数完成对应操作。

- 参数 `identity`：输入参数 `identity`。
- 返回：操作结果。
#### `HasAccessRule`（方法）

```cpp
inline bool FileSystemSecurity::HasAccessRule(const FileSystemAccessRule& rule) const
```

函数 `HasAccessRule`：按参数完成对应操作。

- 参数 `rule`：输入参数 `rule`。
- 返回：操作结果。
#### `GetOwner`（方法）

```cpp
inline IdentityReference FileSystemSecurity::GetOwner() const
```

函数 `GetOwner`：按参数完成对应操作。

- 返回：操作结果。
#### `SetOwner`（方法）

```cpp
inline void FileSystemSecurity::SetOwner(const IdentityReference& value)
```

函数 `SetOwner`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
## ASL/Security/Cryptography/X509Certificates.h

#### `CryptographicException`（类型）

```cpp
class CryptographicException : public Runtime::SystemException {
```

类型 `CryptographicException`：职责与用法见下列公开成员。

#### `CryptographicException::CryptographicException`（方法）

```cpp
CryptographicException() noexcept : Runtime::SystemException(String("Cryptographic operation failed"))
```

提供 `CryptographicException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CryptographicException::CryptographicException`（方法）

```cpp
explicit CryptographicException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `CryptographicException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToHex`（方法）

```cpp
inline String ToHex(const Collections::List<Byte>& bytes, bool upperCase)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `upperCase`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `AttributeShortName`（方法）

```cpp
inline String AttributeShortName(const String& oid)
```

OID -> 短名（RFC 4514 / RFC 5280）

- 参数 `oid`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SignatureAlgorithmInfo`（类型）

```cpp
struct SignatureAlgorithmInfo {
```

签名算法 OID -> 友好名 + 摘要 OID

#### `SignatureAlgorithmInfo::friendlyName`（字段）

```cpp
String friendlyName
```

保存 `friendlyName` 的状态；类型与取值范围见声明。

#### `SignatureAlgorithmInfo::digestOid`（字段）

```cpp
String digestOid
```

保存 `digestOid` 的状态；类型与取值范围见声明。

#### `SignatureAlgorithmInfo::supported`（字段）

```cpp
bool supported = false
```

保存 `supported` 的状态；类型与取值范围见声明。

#### `DescribeSignatureAlgorithm`（方法）

```cpp
inline SignatureAlgorithmInfo DescribeSignatureAlgorithm(const String& oid)
```

执行 `DescribeSignatureAlgorithm` 定义的操作；具体语义见实现。

- 参数 `oid`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashByOid`（方法）

```cpp
inline Collections::List<Byte> HashByOid(const String& digestOid, const void* data, SizeType length)
```

函数 `HashByOid`：按参数完成对应操作。

- 参数 `digestOid`：输入参数 `digestOid`。
- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 返回：操作结果。
#### `DigestInfoPrefix`（方法）

```cpp
inline Collections::List<Byte> DigestInfoPrefix(const String& digestOid)
```

PKCS#1 v1.5 DigestInfo 的 DER 前缀（00 01 FF..FF 00 之后的部分）

- 参数 `digestOid`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FindText`（方法）

```cpp
inline SizeType FindText(const String& text, const String& pattern, SizeType start)
```

从 start 起查找子串（String 没有带起点的 IndexOf(String)）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `pattern`：其类型与用途由方法签名决定。
- 参数 `start`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FormatName`（方法）

```cpp
inline String FormatName(ASL::Cryptography::Asn1::DerReader nameReader)
```

执行 `FormatName` 定义的操作；具体语义见实现。

- 参数 `nameReader`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ReadCertificateTime`（方法）

```cpp
inline DateTime ReadCertificateTime(ASL::Cryptography::Asn1::DerReader& reader)
```

执行 `ReadCertificateTime` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `reader`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X500DistinguishedName`（类型）

```cpp
class X500DistinguishedName {
```

类型 `X500DistinguishedName`：职责与用法见下列公开成员。

#### `X500DistinguishedName::X500DistinguishedName`（方法）

```cpp
X500DistinguishedName()
```

提供 `X500DistinguishedName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X500DistinguishedName::X500DistinguishedName`（方法）

```cpp
explicit X500DistinguishedName(String value) : nameText(std::move(value))
```

提供 `X500DistinguishedName` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X500DistinguishedName::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X500DistinguishedName::Format`（方法）

```cpp
String Format() const
```

提供 `Format` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `X509Certificate2`（类型）

```cpp
class X509Certificate2 {
```

类型 `X509Certificate2`：职责与用法见下列公开成员。

#### `X509Certificate2::X509Certificate2`（方法）

```cpp
X509Certificate2()
```

提供 `X509Certificate2` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::CreateFromDer`（方法）

```cpp
static X509Certificate2 CreateFromDer(const Byte* data, SizeType length)
```

构造并返回 `CreateFromDer` 描述的新实例或结果。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::CreateFromDer`（方法）

```cpp
static X509Certificate2 CreateFromDer(const Collections::List<Byte>& data)
```

构造并返回 `CreateFromDer` 描述的新实例或结果。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::TryCreateFromDer`（方法）

```cpp
static bool TryCreateFromDer(const Collections::List<Byte>& data, X509Certificate2& certificate) noexcept
```

函数 `TryCreateFromDer`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `certificate`：输入参数 `certificate`。
- 返回：操作结果。
#### `X509Certificate2::CreateFromPem`（方法）

```cpp
static X509Certificate2 CreateFromPem(const String& pem)
```

构造并返回 `CreateFromPem` 描述的新实例或结果。

- 参数 `pem`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::TryCreateFromPem`（方法）

```cpp
static bool TryCreateFromPem(const String& pem, X509Certificate2& certificate)
```

尝试完成 `TryCreateFromPem` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `pem`：其类型与用途由方法签名决定。
- 参数 `certificate`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `X509Certificate2::CreateFromFile`（方法）

```cpp
static X509Certificate2 CreateFromFile(const String& path)
```

构造并返回 `CreateFromFile` 描述的新实例或结果。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::FromPemBundle`（方法）

```cpp
static Collections::List<X509Certificate2> FromPemBundle(const String& pem)
```

从 PEM 文本里解析出全部证书（"-----BEGIN CERTIFICATE-----" 块）

- 参数 `pem`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::Version`（方法）

```cpp
Int32 Version() const noexcept
```

提供 `Version` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::Subject`（方法）

```cpp
const String& Subject() const noexcept
```

提供 `Subject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::Issuer`（方法）

```cpp
const String& Issuer() const noexcept
```

提供 `Issuer` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2::NotBefore`（方法）

```cpp
const DateTime& NotBefore() const noexcept
```

提供 `NotBefore` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::NotAfter`（方法）

```cpp
const DateTime& NotAfter() const noexcept
```

提供 `NotAfter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::SignatureAlgorithm`（方法）

```cpp
const String& SignatureAlgorithm() const noexcept
```

提供 `SignatureAlgorithm` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::SerialNumber`（方法）

```cpp
const String& SerialNumber() const noexcept
```

提供 `SerialNumber` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::Thumbprint`（方法）

```cpp
const String& Thumbprint() const noexcept
```

提供 `Thumbprint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::RawData`（方法）

```cpp
const Collections::List<Byte>& RawData() const noexcept
```

提供 `RawData` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::GetRawCertData`（方法）

```cpp
Collections::List<Byte> GetRawCertData() const
```

获取 `GetRawCertData` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `X509Certificate2::HasPrivateKey`（方法）

```cpp
bool HasPrivateKey() const noexcept
```

判断当前对象是否具有 `HasPrivateKey` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2::HasRsaPublicKey`（方法）

```cpp
bool HasRsaPublicKey() const noexcept
```

判断当前对象是否具有 `HasRsaPublicKey` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2::SubjectName`（方法）

```cpp
X500DistinguishedName SubjectName() const
```

提供 `SubjectName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2::IssuerName`（方法）

```cpp
X500DistinguishedName IssuerName() const
```

提供 `IssuerName` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2::GetRSAPublicKey`（方法）

```cpp
ASL::Cryptography::RsaPublicKey GetRSAPublicKey() const
```

获取 `GetRSAPublicKey` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `X509Certificate2::IsValidNow`（方法）

```cpp
bool IsValidNow() const
```

当前时间是否落在有效期内

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `X509Certificate2::IsSelfSigned`（方法）

```cpp
bool IsSelfSigned() const
```

判断 `IsSelfSigned` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2::Verify`（方法）

```cpp
bool Verify() const
```

自签名证书验签（主体 == 颁发者）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2::VerifySignature`（方法）

```cpp
bool VerifySignature(const X509Certificate2& issuerCertificate) const
```

用颁发者证书的公钥验签

- 参数 `issuerCertificate`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `X509Certificate2Collection`（类型）

```cpp
class X509Certificate2Collection {
```

类型 `X509Certificate2Collection`：职责与用法见下列公开成员。

#### `X509Certificate2Collection::X509Certificate2Collection`（方法）

```cpp
X509Certificate2Collection()
```

提供 `X509Certificate2Collection` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2Collection::Add`（方法）

```cpp
void Add(const X509Certificate2& certificate)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `certificate`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `X509Certificate2Collection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `X509Certificate2Collection::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2Collection::operator`（方法）

```cpp
X509Certificate2& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `X509Certificate2Collection::operator`（方法）

```cpp
const X509Certificate2& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `X509Certificate2Collection::FindBySubject`（方法）

```cpp
X509Certificate2* FindBySubject(const String& subject)
```

按主体名查找

- 参数 `subject`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2Collection::FindByThumbprint`（方法）

```cpp
X509Certificate2* FindByThumbprint(const String& thumbprint)
```

按指纹查找（大小写不敏感）

- 参数 `thumbprint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `X509Certificate2Collection::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。