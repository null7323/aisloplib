import base64, random, sys

random.seed(4242)
messages = [b'', b'f', b'fo', b'foo', b'foob', b'fooba', b'foobar']
for n in [1, 2, 3, 4, 5, 6, 7, 15, 16, 17, 31, 32, 33, 63, 64, 65, 255, 256, 1000]:
    messages.append(bytes((i * 31 + 7) & 0xFF for i in range(n)))
for _ in range(20):
    messages.append(bytes(random.randrange(256) for _ in range(random.randint(0, 200))))

lines = [
    '// 由 Python base64 生成，请勿手工编辑',
    '#include "../ASL/Cryptography/Encoding.h"',
    '#include <cstdio>',
    'using namespace ASL;',
    'using namespace ASL::Cryptography;',
    '',
    'struct Vector {',
    '    const char* hexInput;',
    '    const char* base64;',
    '    const char* base64Url;',
    '    const char* base32;',
    '    const char* hex;',
    '};',
    '',
    'static const Vector kVectors[] = {',
]

for message in messages:
    lines.append('    { "%s", "%s", "%s", "%s", "%s" },' % (
        message.hex(),
        base64.b64encode(message).decode(),
        base64.urlsafe_b64encode(message).decode().rstrip('='),
        base64.b32encode(message).decode(),
        message.hex(),
    ))

lines.append('};')
lines.append(r'''
int main()
{
    int failures = 0;
    for (const Vector& v : kVectors)
    {
        // 先把 hexInput 还原成字节
        Collections::List<Byte> bytes;
        for (const char* p = v.hexInput; p[0] != 0; p += 2)
        {
            int hi = (p[0] >= 'a') ? (p[0] - 'a' + 10) : (p[0] - '0');
            int lo = (p[1] >= 'a') ? (p[1] - 'a' + 10) : (p[1] - '0');
            bytes.PushBack(static_cast<Byte>(hi * 16 + lo));
        }

        const String b64 = Base64::Encode(bytes.Data(), bytes.Count());
        const String b64u = Base64::Encode(bytes.Data(), bytes.Count(), true);
        const String b32 = Base32::Encode(bytes.Data(), bytes.Count());
        const String hex = Hex::Encode(bytes.Data(), bytes.Count());

        bool ok = b64 == v.base64 && b64u == v.base64Url && b32 == v.base32 && hex == v.hex;

        // 解码往返
        Collections::List<Byte> decoded;
        if (!Base64::Decode(b64.CStr(), b64.Length(), decoded) || decoded.Count() != bytes.Count())
        {
            ok = false;
        }
        else
        {
            for (Size i = 0; i < bytes.Count(); ++i)
            {
                if (decoded[i] != bytes[i]) { ok = false; break; }
            }
        }

        if (!ok)
        {
            ++failures;
            if (failures <= 8)
            {
                std::printf("MISMATCH len=%llu\n  b64 got=[%s] exp=[%s]\n  b64u got=[%s] exp=[%s]\n"
                            "  b32 got=[%s] exp=[%s]\n",
                            static_cast<unsigned long long>(bytes.Count()),
                            b64.CStr(), v.base64, b64u.CStr(), v.base64Url,
                            b32.CStr(), v.base32);
            }
        }
    }
    std::printf("encoding vectors=%d failures=%d\n",
                static_cast<int>(sizeof(kVectors) / sizeof(kVectors[0])), failures);
    return failures != 0;
}
''')

text = '\n'.join(lines)
open('build/EncodingOracleTests.cpp', 'w', encoding='utf-8').write(text)
print('vectors:', len(messages))
