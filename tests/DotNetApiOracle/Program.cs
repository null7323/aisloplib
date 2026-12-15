// ============================================================================
//  ASL .NET API 差分测试向量生成器（C# / .NET 10）
//
//  作用：把 Guid 文本/字节序、Guid.ParseExact、Convert Base64/Hex、Version
//        修订号的 .NET 语义固化成常量表（tests/DotNetApiVectors.h），供
//        tests/ASL_Tests.cpp 逐条比对。
//
//  用法（本目录）：
//      dotnet run > ../DotNetApiVectors.h
// ============================================================================

using System;
using System.Collections.Generic;
using System.Globalization;
using System.Numerics;
using System.Text;
using System.IO.Hashing;

internal static class Program
{
    private static readonly List<string> Lines = new();

    private static string Literal(string value)
    {
        var builder = new StringBuilder("\"");
        bool afterOctalEscape = false;
        foreach (char ch in value ?? string.Empty)
        {
            if (afterOctalEscape && ch >= '0' && ch <= '9')
            {
                builder.Append("\" \"");
            }
            afterOctalEscape = false;
            if (ch == '"' || ch == '\\') { builder.Append('\\').Append(ch); }
            else if (ch == '\r') { builder.Append("\\r"); }
            else if (ch == '\n') { builder.Append("\\n"); }
            else if (ch == '\t') { builder.Append("\\t"); }
            else if (ch >= 0x20 && ch < 0x7F) { builder.Append(ch); }
            else
            {
                builder.Append("\\x").Append(((int)ch).ToString("x2", CultureInfo.InvariantCulture));
                afterOctalEscape = true;
            }
        }
        builder.Append('"');
        return builder.ToString();
    }

    private static string Hex(byte[] bytes)
    {
        var builder = new StringBuilder(bytes.Length * 2);
        foreach (byte b in bytes)
        {
            builder.Append(b.ToString("x2", CultureInfo.InvariantCulture));
        }
        return builder.ToString();
    }

    private static void Emit(string line) => Lines.Add(line);

    private static void Main()
    {
        Emit("// 由 tests/DotNetApiOracle/Program.cs 生成，请勿手改。");
        Emit("// 真值来源：.NET 10 SDK。");
        Emit("#pragma once");
        Emit("");
        Emit("namespace ASL::Test");
        Emit("{");

        // ------------------------------------------------------------------
        //  Guid：五种文本格式 + 两种字节序
        // ------------------------------------------------------------------
        Emit("    struct GuidOracleCase");
        Emit("    {");
        Emit("        const char* d;");
        Emit("        const char* n;");
        Emit("        const char* b;");
        Emit("        const char* p;");
        Emit("        const char* x;");
        Emit("        const char* bytes;");
        Emit("        const char* bytesBigEndian;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr GuidOracleCase GuidOracleCases[] = {");

        var guidSeeds = new[]
        {
            "00000000-0000-0000-0000-000000000000",
            "00112233-4455-6677-8899-aabbccddeeff",
            "ffeeddcc-bbaa-9988-7766-554433221100",
            "a3f2c1b0-9d8e-4f7a-b6c5-1234567890ab",
            "01020304-0506-0708-090a-0b0c0d0e0f10",
        };
        foreach (string seed in guidSeeds)
        {
            var g = Guid.Parse(seed);
            Emit($"    {{ {Literal(g.ToString("D"))}, {Literal(g.ToString("N"))}, " +
                 $"{Literal(g.ToString("B"))}, {Literal(g.ToString("P"))}, " +
                 $"{Literal(g.ToString("X"))}, {Literal(Hex(g.ToByteArray()))}, " +
                 $"{Literal(Hex(g.ToByteArray(true)))} }},");
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  Guid.TryParseExact / Parse / TryParse 的边界语义
        // ------------------------------------------------------------------
        Emit("    struct GuidParseOracleCase");
        Emit("    {");
        Emit("        const char* text;");
        Emit("        const char* format;");   // "" 表示 TryParse（非精确）
        Emit("        int valid;");
        Emit("        const char* resultN;");  // 成功时的 N 格式文本
        Emit("    };");
        Emit("");
        Emit("    inline constexpr GuidParseOracleCase GuidParseOracleCases[] = {");

        var parseCases = new List<(string text, string format)>();
        const string sample = "00112233-4455-6677-8899-aabbccddeeff";
        const string sampleN = "00112233445566778899aabbccddeeff";
        var sampleGuid = Guid.Parse(sample);

        foreach (string fmt in new[] { "D", "N", "B", "P", "X", "d", "n", "b", "p", "x", "Z", "" })
        {
            // "Z" 是非法格式；只为它准备一段普通文本，用来验证 TryParseExact 拒绝它。
            string textFormat = (fmt == "Z" || fmt.Length == 0) ? "D" : fmt;
            string text = sampleGuid.ToString(textFormat);
            parseCases.Add((text, fmt));
        }
        // 精确格式：错配、空白、首尾多余字符
        parseCases.Add((sample, "N"));
        parseCases.Add((sampleN, "D"));
        parseCases.Add(("{" + sample + "}", "D"));
        parseCases.Add(("(" + sample + ")", "B"));
        parseCases.Add((" " + sample + " ", "D"));
        parseCases.Add((sample + " ", "D"));
        parseCases.Add((sampleN + "0", "N"));
        parseCases.Add((sampleN.Substring(0, 31), "N"));
        parseCases.Add((sample.Replace("-", ""), "N"));
        parseCases.Add((sample.Replace("-", ""), ""));
        parseCases.Add((sample, ""));
        parseCases.Add(("{" + sample + "}", ""));
        parseCases.Add(("(" + sample + ")", ""));
        parseCases.Add(("  " + sample + "\t", ""));
        parseCases.Add(("", ""));
        parseCases.Add(("00112233445566778899aabbccddeegg", ""));
        parseCases.Add(("0x00112233,0x4455,0x6677", ""));

        foreach (var (text, fmt) in parseCases)
        {
            bool valid;
            Guid result = Guid.Empty;
            if (fmt.Length == 0) { valid = Guid.TryParse(text, out result); }
            else { valid = Guid.TryParseExact(text, fmt, out result); }
            Emit($"    {{ {Literal(text)}, {Literal(fmt)}, {(valid ? 1 : 0)}, " +
                 $"{Literal(valid ? result.ToString("N") : "")} }},");
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  Convert：ToBase64String / InsertLineBreaks / Hex
        // ------------------------------------------------------------------
        Emit("    struct ConvertOracleCase");
        Emit("    {");
        Emit("        const char* bytesHex;");
        Emit("        const char* base64;");
        Emit("        const char* base64Lines;");
        Emit("        const char* hexUpper;");
        Emit("        const char* hexLower;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr ConvertOracleCase ConvertOracleCases[] = {");

        var random = new Random(20261106);
        foreach (int length in new[] { 0, 1, 2, 3, 4, 5, 16, 54, 57, 58, 59, 76, 100, 137, 200, 257 })
        {
            var bytes = new byte[length];
            random.NextBytes(bytes);
            Emit($"    {{ {Literal(Hex(bytes))}, " +
                 $"{Literal(Convert.ToBase64String(bytes))}, " +
                 $"{Literal(Convert.ToBase64String(bytes, Base64FormattingOptions.InsertLineBreaks))}, " +
                 $"{Literal(Convert.ToHexString(bytes))}, " +
                 $"{Literal(Convert.ToHexStringLower(bytes))} }},");
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  Convert.FromBase64String / FromHexString 的严格性
        // ------------------------------------------------------------------
        Emit("    struct ConvertDecodeOracleCase");
        Emit("    {");
        Emit("        const char* text;");
        Emit("        int kind;");       // 0 = Base64, 1 = Hex
        Emit("        int valid;");
        Emit("        const char* bytesHex;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr ConvertDecodeOracleCase ConvertDecodeOracleCases[] = {");

        var b64Cases = new[]
        {
            "", "TQ==", "TWE=", "TWFu", "TWFuIA==", "TQ==\r\n", " TWFu \n ",
            "TQ=", "TQ", "TQ===", "TQ=A", "@@@@", "TWFu=", "TWFu===",
            "TQ== ", "TQ==\t", "TWE", "////", "++++", "TWFuTWFu", "A===",
            "TWFu!", "TQ==x", " aGVsbG8= ", "TWFu\r\nTQ==",
        };
        foreach (string text in b64Cases)
        {
            string result;
            bool valid;
            try { result = Hex(Convert.FromBase64String(text)); valid = true; }
            catch (FormatException) { result = ""; valid = false; }
            Emit($"    {{ {Literal(text)}, 0, {(valid ? 1 : 0)}, {Literal(result)} }},");
        }

        var hexCases = new[]
        {
            "", "00", "00ff1A", "ABCDEF", "0a0b0c", "0123456789abcdef",
            "0", "000", "gg", "0x12", " 00FF", "00 FF", "00ff\n", "ffGG",
            "FFFFFFFF", "abc", "0g", "++", "00:11",
        };
        foreach (string text in hexCases)
        {
            string result;
            bool valid;
            try { result = Hex(Convert.FromHexString(text)); valid = true; }
            catch (FormatException) { result = ""; valid = false; }
            Emit($"    {{ {Literal(text)}, 1, {(valid ? 1 : 0)}, {Literal(result)} }},");
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  Version.MajorRevision / MinorRevision / ToString
        // ------------------------------------------------------------------
        Emit("    struct VersionOracleCase");
        Emit("    {");
        Emit("        const char* text;");
        Emit("        int major;");
        Emit("        int minor;");
        Emit("        int build;");
        Emit("        int revision;");
        Emit("        int majorRevision;");
        Emit("        int minorRevision;");
        Emit("        const char* toString;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr VersionOracleCase VersionOracleCases[] = {");

        var versionTexts = new[]
        {
            "1.2", "1.2.3", "1.2.3.4", "0.0.0.0", "65535.0.0.65535",
            "1.0.0.65536", "2.3.4.131071", "5.6.7.2147483647", "10.20.30.32768",
            "7.8.9.196608", "1.2.3.65535", "1.2.3.32768",
        };
        foreach (string text in versionTexts)
        {
            var v = Version.Parse(text);
            Emit($"    {{ {Literal(text)}, {v.Major}, {v.Minor}, {v.Build}, {v.Revision}, " +
                 $"{(int)v.MajorRevision}, {(int)v.MinorRevision}, {Literal(v.ToString())} }},");
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  BitOperations：位宽相关真值（BitLength / ResetLowestSetBit 是
        //  C++20 <bit> / Boost.Core 语义，.NET 10 尚无同名 API，这里由 C# 直接
        //  按同一公式给出期望值，保证 C++ 实现不会写反边界）。
        // ------------------------------------------------------------------
        Emit("    struct BitOpsOracleCase");
        Emit("    {");
        Emit("        unsigned long long value;");
        Emit("        int popCount;");
        Emit("        int log2;");
        Emit("        int leadingZeroCount;");
        Emit("        int bitLength;");
        Emit("        unsigned long long resetLowestSetBit;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr BitOpsOracleCase BitOpsOracleCases[] = {");
        ulong[] bitValues =
        {
            0UL, 1UL, 2UL, 3UL, 7UL, 8UL, 255UL, 256UL,
            0x1000UL, 0x80000000UL, 0xFFFFFFFFUL,
            0x123456789ABCDEF0UL, 0x8000000000000000UL, ulong.MaxValue
        };
        foreach (ulong v in bitValues)
        {
            int bitLength = v == 0 ? 0 : 64 - BitOperations.LeadingZeroCount(v);
            ulong reset = v == 0 ? 0UL : v & (v - 1);
            Emit($"    {{ {v}ULL, {BitOperations.PopCount(v)}, {BitOperations.Log2(v)}, " +
                 $"{BitOperations.LeadingZeroCount(v)}, {bitLength}, {reset}ULL }},");
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  BitOperations.Crc32C（.NET 9/10 新增，四种宽度；初值不取反）
        // ------------------------------------------------------------------
        Emit("    struct Crc32COracleCase");
        Emit("    {");
        Emit("        unsigned int crc;");
        Emit("        unsigned long long data;");
        Emit("        int width;");          // 1 / 2 / 4 / 8 字节
        Emit("        unsigned int result;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr Crc32COracleCase Crc32COracleCases[] = {");
        uint[] crcs = { 0u, 0xFFFFFFFFu, 123456789u, 0xDEADBEEFu };
        ulong[] crcData = { 0UL, 1UL, 0x0102030405060708UL, 0xFFFFFFFFFFFFFFFFUL };
        foreach (uint crc in crcs)
        {
            foreach (ulong data in crcData)
            {
                Emit($"    {{ {crc}U, {data}ULL, 8, {BitOperations.Crc32C(crc, data)}U }},");
                uint narrow = (uint)data;
                Emit($"    {{ {crc}U, {narrow}ULL, 4, {BitOperations.Crc32C(crc, narrow)}U }},");
                ushort shortData = (ushort)data;
                Emit($"    {{ {crc}U, {shortData}ULL, 2, {BitOperations.Crc32C(crc, shortData)}U }},");
                byte byteData = (byte)data;
                Emit($"    {{ {crc}U, {byteData}ULL, 1, {BitOperations.Crc32C(crc, byteData)}U }},");
            }
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  Guid.GetHashCode（.NET 由 4 个 32 位字异或得到，非随机盐）
        // ------------------------------------------------------------------
        Emit("    struct GuidHashOracleCase");
        Emit("    {");
        Emit("        const char* text;");
        Emit("        int hash;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr GuidHashOracleCase GuidHashOracleCases[] = {");
        foreach (string seed in guidSeeds)
        {
            var g = Guid.Parse(seed);
            Emit($"    {{ {Literal(seed)}, {g.GetHashCode()} }},");
        }
        Emit("    };");
        Emit("");

        // ------------------------------------------------------------------
        //  DateOnly / TimeOnly 格式串（固定 InvariantCulture）
        // ------------------------------------------------------------------
        Emit("    struct DateFormatOracleCase");
        Emit("    {");
        Emit("        int year;");
        Emit("        int month;");
        Emit("        int day;");
        Emit("        const char* format;");
        Emit("        const char* expected;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr DateFormatOracleCase DateFormatOracleCases[] = {");
        string[] dateFormats =
        {
            "d", "D", "M", "m", "Y", "y", "O", "o",
            "yyyy-MM-dd", "MM/dd/yyyy", "dddd, MMMM d, yyyy",
            "yyyy/MM/dd", "dd MMM yyyy", "yy", "MMMM", "ddd",
            "yyyyMMdd", "d MMM", "yyyy", "MM-dd", "", "%M", "%d", "%y", "%yyyy"
        };
        (int y, int mo, int d)[] dates =
        {
            (2026, 11, 6), (2000, 1, 1), (1999, 12, 31), (1, 1, 1), (2024, 2, 29)
        };
        foreach (var date in dates)
        {
            var value = new DateOnly(date.y, date.mo, date.d);
            foreach (string fmt in dateFormats)
            {
                Emit($"    {{ {date.y}, {date.mo}, {date.d}, {Literal(fmt)}, " +
                     $"{Literal(value.ToString(fmt, CultureInfo.InvariantCulture))} }},");
            }
        }
        Emit("    };");
        Emit("");

        Emit("    struct TimeFormatOracleCase");
        Emit("    {");
        Emit("        int hour;");
        Emit("        int minute;");
        Emit("        int second;");
        Emit("        int millisecond;");
        Emit("        const char* format;");
        Emit("        const char* expected;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr TimeFormatOracleCase TimeFormatOracleCases[] = {");
        string[] timeFormats =
        {
            "t", "T", "O", "o", "HH:mm", "HH:mm:ss", "HH:mm:ss.fffffff",
            "hh:mm tt", "h:m:s tt", "HH:mm:ss.FFF", "fffffff", "fff",
            "ss", "HH:mm:ss.FF", "h:mm:ss tt", "", "%H", "%m", "%s", "%HH"
        };
        (int h, int mi, int s, int ms)[] times =
        {
            (13, 4, 5, 678), (0, 0, 0, 0), (23, 59, 59, 999), (9, 30, 0, 0), (12, 0, 0, 1)
        };
        foreach (var t in times)
        {
            var value = new TimeOnly(t.h, t.mi, t.s, t.ms);
            foreach (string fmt in timeFormats)
            {
                Emit($"    {{ {t.h}, {t.mi}, {t.s}, {t.ms}, {Literal(fmt)}, " +
                     $"{Literal(value.ToString(fmt, CultureInfo.InvariantCulture))} }},");
            }
        }
        Emit("    };");

        // ---- System.IO.Hashing：XXH3 / XXH3-128 真值 ------------------------
        static byte[] MakeXxData(int length, int variant)
        {
            var result = new byte[length];
            for (int i = 0; i < length; i++)
            {
                result[i] = variant switch
                {
                    0 => (byte)(i * 37 + 11),
                    1 => (byte)((i * 73 + 29) ^ (i >> 3)),
                    _ => (byte)(i ^ 0x5A)
                };
            }
            return result;
        }

        static string XxHex64(ulong value) => value.ToString("x16", CultureInfo.InvariantCulture);
        static string XxHex128(UInt128 value) => XxHex64((ulong)(value >> 64)) + XxHex64((ulong)value);

        void EmitXxCase(int length, int variant, long seed)
        {
            byte[] data = MakeXxData(length, variant);
            ulong h64 = XxHash3.HashToUInt64(data, seed);
            UInt128 h128 = XxHash128.HashToUInt128(data, seed);
            Emit($"    {{ {length}, {variant}, {seed}LL, \"{XxHex64(h64)}\", \"{XxHex128(h128)}\" }},");
        }

        void EmitXxStreamCase(int length, int chunk, long seed)
        {
            byte[] data = MakeXxData(length, 0);
            var hash64 = new XxHash3(seed);
            var hash128 = new XxHash128(seed);
            for (int offset = 0; offset < length; offset += chunk)
            {
                int take = Math.Min(chunk, length - offset);
                var span = new ReadOnlySpan<byte>(data, offset, take);
                hash64.Append(span);
                hash128.Append(span);
            }
            Emit($"    {{ {length}, {chunk}, {seed}LL, \"{XxHex64(hash64.GetCurrentHashAsUInt64())}\", " +
                 $"\"{XxHex128(hash128.GetCurrentHashAsUInt128())}\" }},");
        }

        Emit("    struct XxHashOracleCase");
        Emit("    {");
        Emit("        int length;");
        Emit("        int variant;");
        Emit("        Int64 seed;");
        Emit("        const char* hash64;");
        Emit("        const char* hash128;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr XxHashOracleCase XxHashOracleCases[] = {");
        for (int length = 0; length <= 256; length++)
        {
            EmitXxCase(length, 0, 0);
        }
        int[] boundaries =
        {
            0, 1, 2, 3, 4, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65,
            95, 96, 97, 127, 128, 129, 143, 144, 159, 160, 191, 192, 223,
            224, 239, 240, 241, 255, 256, 257, 319, 320, 511, 512, 513,
            1023, 1024, 1025, 1087, 1088, 2047, 2048, 2049, 4096, 8192
        };
        long[] seeds = { 0L, 1L, -1L, 0x0123456789ABCDEFL };
        foreach (int length in boundaries)
        {
            foreach (long seed in seeds)
            {
                EmitXxCase(length, 1, seed);
            }
        }
        Emit("    };");
        Emit("");

        Emit("    struct XxHashStreamOracleCase");
        Emit("    {");
        Emit("        int length;");
        Emit("        int chunk;");
        Emit("        Int64 seed;");
        Emit("        const char* hash64;");
        Emit("        const char* hash128;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr XxHashStreamOracleCase XxHashStreamOracleCases[] = {");
        int[] chunks = { 1, 2, 3, 7, 16, 31, 63, 64, 65, 127, 128, 255, 256, 257, 1024, 4096 };
        int[] streamLengths = { 0, 1, 17, 129, 240, 241, 256, 257, 1024, 1025, 2048, 3000 };
        foreach (int chunk in chunks)
        {
            foreach (int length in streamLengths)
            {
                EmitXxStreamCase(length, chunk, 0);
            }
        }
        foreach (int length in streamLengths)
        {
            EmitXxStreamCase(length, 37, 42);
        }
        Emit("    };");
        Emit("");


        // ---- System.Text.Encoding：元信息与编解码真值 ------------------------
        // Literal() 面向单字节文本；这里按 UTF-8 字节逐个转义，避免 C++ 把
        // "\\x4e2d" 误解析成一个超范围字符。
        static string Utf8Literal(string value)
        {
            byte[] bytes = Encoding.UTF8.GetBytes(value ?? string.Empty);
            var parts = new List<string>();
            foreach (byte by in bytes)
            {
                parts.Add("\\x" + by.ToString("x2", CultureInfo.InvariantCulture));
            }
            return "\"" + string.Join("\" \"", parts) + "\"";
        }

        (string Name, Encoding Value)[] encodingCases =
        {
            ("utf8", new UTF8Encoding(false)),
            ("utf8bom", Encoding.UTF8),
            ("utf16", Encoding.Unicode),
            ("utf16be", Encoding.BigEndianUnicode),
            ("utf32", Encoding.UTF32),
            ("utf32be", new UTF32Encoding(bigEndian: true, byteOrderMark: true)),
            ("ascii", Encoding.ASCII),
            ("latin1", Encoding.Latin1)
        };

        Emit("    struct EncodingOracleCase");
        Emit("    {");
        Emit("        const char* kind;");
        Emit("        int codePage;");
        Emit("        const char* webName;");
        Emit("        const char* encodingName;");
        Emit("        const char* preamble;");
        Emit("        int isSingleByte;");
        Emit("        int maxByteCount1;");
        Emit("        int maxByteCount10;");
        Emit("        int maxCharCount4;");
        Emit("        int maxCharCount8;");
        Emit("        int maxCharCount10;");
        Emit("        int maxCharCount11;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr EncodingOracleCase EncodingOracleCases[] = {");
        foreach (var item in encodingCases)
        {
            Encoding encoding = item.Value;
            string preamble = Convert.ToHexString(encoding.GetPreamble()).ToLowerInvariant();
            Emit($"    {{ {Literal(item.Name)}, {encoding.CodePage}, {Literal(encoding.WebName)}, " +
                 $"{Literal(encoding.EncodingName)}, {Literal(preamble)}, " +
                 $"{(encoding.IsSingleByte ? 1 : 0)}, {encoding.GetMaxByteCount(1)}, " +
                 $"{encoding.GetMaxByteCount(10)}, {encoding.GetMaxCharCount(4)}, " +
                 $"{encoding.GetMaxCharCount(8)}, {encoding.GetMaxCharCount(10)}, " +
                 $"{encoding.GetMaxCharCount(11)} }},");
        }
        Emit("    };");
        Emit("");

        Emit("    struct EncodingTextOracleCase");
        Emit("    {");
        Emit("        const char* kind;");
        Emit("        const char* text;");
        Emit("        const char* bytes;");
        Emit("        int byteCount;");
        Emit("        int charCount;");
        Emit("        const char* decoded;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr EncodingTextOracleCase EncodingTextOracleCases[] = {");
        string[] encodingTexts = { "", "ABC", "caf\u00e9", "\u4e2d\u6587", "a\u20ac\U0001F600z" };
        foreach (var item in encodingCases)
        {
            foreach (string text in encodingTexts)
            {
                byte[] encoded = item.Value.GetBytes(text);
                string hex = Convert.ToHexString(encoded).ToLowerInvariant();
                Emit($"    {{ {Literal(item.Name)}, {Utf8Literal(text)}, {Literal(hex)}, " +
                     $"{item.Value.GetByteCount(text)}, {item.Value.GetCharCount(encoded)}, " +
                     $"{Utf8Literal(item.Value.GetString(encoded))} }},");
            }
        }
        Emit("    };");
        Emit("");

        // ---- 解码方向：非法字节的替换回退语义 ------------------------------
        byte[][] decodeProbes =
        {
            new byte[] { 0x41, 0x80, 0xC3, 0xFF, 0x42 },
            new byte[] { 0x00, 0x7F, 0x80, 0xFF },
            new byte[] { 0xC3 },
            new byte[] { 0xE4, 0xB8 }
        };

        Emit("    struct EncodingDecodeOracleCase");
        Emit("    {");
        Emit("        const char* kind;");
        Emit("        const char* bytes;");
        Emit("        const char* decoded;");
        Emit("    };");
        Emit("");
        Emit("    inline constexpr EncodingDecodeOracleCase EncodingDecodeOracleCases[] = {");
        foreach (var item in encodingCases)
        {
            // 只对单字节编码取解码真值：UTF-8 在本库里是"按字节保真"的，
            // 与 .NET 的 U+FFFD 替换回退不同；UTF-16/32 遇到奇数长度会抛异常。
            if (item.Name != "ascii" && item.Name != "latin1")
            {
                continue;
            }
            foreach (byte[] probe in decodeProbes)
            {
                string hex = Convert.ToHexString(probe).ToLowerInvariant();
                // 用 UTF-8 字节的十六进制而不是字符串字面量：解码结果可能含 NUL，
                // 字面量在 C++ 侧会被 strlen 截断。
                string decodedHex = Convert.ToHexString(
                    Encoding.UTF8.GetBytes(item.Value.GetString(probe))).ToLowerInvariant();
                Emit($"    {{ {Literal(item.Name)}, {Literal(hex)}, {Literal(decodedHex)} }},");
            }
        }
        Emit("    };");
        Emit("");

        Emit("}  // namespace ASL::Test");

        Console.OutputEncoding = Encoding.UTF8;
        foreach (string line in Lines)
        {
            Console.WriteLine(line);
        }
    }
}
