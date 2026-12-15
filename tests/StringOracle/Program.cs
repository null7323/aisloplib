// ============================================================================
//  ASL String 差分测试向量生成器（C# / .NET 10）
//
//  作用：把 .NET 的 String 语义固化成一张常量表（tests/StringOracleVectors.h），
//        由 tests/ASL_Tests.cpp 逐条比对，用来抓 ASL 实现与 .NET 的行为差异。
//
//  用法（本目录）：
//      dotnet run > ../StringOracleVectors.h
//
//  生成内容全部是 ASCII（字母 / 数字 / 标点 / 空白），刻意避开区域性折叠，
//  这样比较口径是 Ordinal/Culture-invariant，不受运行环境影响。
// ============================================================================

using System;
using System.Collections.Generic;
using System.Globalization;
using System.Text;

internal static class Program
{
    private const string Alphabet = "abcABC012 -_.,;:\t\n";
    private const int StringCount = 160;
    private const int Seed = 20261106;

    private static readonly List<string> Lines = new();

    private static void Emit(int op, string input, string a, string b, int i0, int i1, string expect)
    {
        Lines.Add($"    {{ {op}, {Literal(input)}, {Literal(a)}, {Literal(b)}, {i0}, {i1}, {Literal(expect)} }},");
    }

    private static string Literal(string value)
    {
        var builder = new StringBuilder("\"");
        bool afterOctalEscape = false;
        foreach (char ch in value ?? string.Empty)
        {
            // 八进制转义后面紧跟数字会被 C/C++ 当成同一个转义（MSVC C4125），
            // 这里在必要时把字面量断开："\012" "3" 而不是 "\0123"。
            if (afterOctalEscape && ch >= '0' && ch <= '9')
            {
                builder.Append("\" \"");
            }
            afterOctalEscape = false;
            if (ch == '"' || ch == '\\')
            {
                builder.Append('\\').Append(ch);
            }
            else if (ch >= 0x20 && ch < 0x7F)
            {
                builder.Append(ch);
            }
            else
            {
                builder.Append('\\').Append(Convert.ToString(ch, 8).PadLeft(3, '0'));
                afterOctalEscape = true;
            }
        }
        return builder.Append('"').ToString();
    }

    private static string Int(int value) => value.ToString(CultureInfo.InvariantCulture);

    private static string Bool(bool value) => value ? "1" : "0";

    private static string Sign(int value) => value < 0 ? "-1" : (value > 0 ? "1" : "0");

    private static void Main()
    {
        var random = new Random(Seed);
        var texts = new List<string> { string.Empty, "a", " ", "abc", "  padded  ", "a,b,,c", "ABC", "aAaA" };

        while (texts.Count < StringCount)
        {
            int length = random.Next(0, 24);
            var builder = new StringBuilder(length);
            for (int i = 0; i < length; ++i)
            {
                builder.Append(Alphabet[random.Next(Alphabet.Length)]);
            }
            texts.Add(builder.ToString());
        }

        foreach (string text in texts)
        {
            int length = text.Length;

            // Substring 两种形态（只喂合法范围：ASL 对越界是"截断"而 .NET 抛异常，
            // 属于有意的语义差异，单独用用例覆盖）
            int start = random.Next(0, length + 1);
            Emit(0, text, "", "", start, 0, text.Substring(start));
            int start2 = random.Next(0, length + 1);
            int count = random.Next(0, length - start2 + 1);
            Emit(1, text, "", "", start2, count, text.Substring(start2, count));

            // 单字符查找
            char probe = Alphabet[random.Next(Alphabet.Length)];
            Emit(2, text, probe.ToString(), "", 0, 0, Int(text.IndexOf(probe)));
            Emit(3, text, probe.ToString(), "", 0, 0, Int(text.LastIndexOf(probe)));
            if (length == 0)
            {
                Emit(22, text, probe.ToString(), "", 0, 0, "-1");
                Emit(23, text, probe.ToString(), "", 0, 0, "-1");
            }
            else
            {
                int from = random.Next(0, length + 1);
                // .NET 的 LastIndexOf(char, int) 要求 startIndex < Length，IndexOf 允许 == Length
                int lastFrom = Math.Min(from, length - 1);
                Emit(22, text, probe.ToString(), "", from, 0, Int(text.IndexOf(probe, from)));
                Emit(23, text, probe.ToString(), "", lastFrom, 0, Int(text.LastIndexOf(probe, lastFrom)));
            }

            // 子串查找
            string needle;
            if (length == 0)
            {
                needle = "a";
            }
            else
            {
                int needleStart = random.Next(0, length);
                int needleLength = random.Next(1, Math.Min(4, length - needleStart) + 1);
                needle = text.Substring(needleStart, needleLength);
            }
            Emit(4, text, needle, "", 0, 0, Int(text.IndexOf(needle, StringComparison.Ordinal)));
            Emit(5, text, needle, "", 0, 0, Int(text.LastIndexOf(needle, StringComparison.Ordinal)));
            Emit(6, text, needle, "", 0, 0, Bool(text.Contains(needle, StringComparison.Ordinal)));
            Emit(7, text, needle, "", 0, 0, Bool(text.StartsWith(needle, StringComparison.Ordinal)));
            Emit(8, text, needle, "", 0, 0, Bool(text.EndsWith(needle, StringComparison.Ordinal)));
            int from2 = random.Next(0, length + 1);
            Emit(24, text, needle, "", from2, 0, Int(text.IndexOf(needle, from2, StringComparison.Ordinal)));

            // 空串针：.NET 的约定是 IndexOf("")=0、LastIndexOf("")=Length
            Emit(4, text, "", "", 0, 0, Int(text.IndexOf("", StringComparison.Ordinal)));
            Emit(5, text, "", "", 0, 0, Int(text.LastIndexOf("", StringComparison.Ordinal)));

            // 替换
            char fromChar = Alphabet[random.Next(Alphabet.Length)];
            char toChar = Alphabet[random.Next(Alphabet.Length)];
            Emit(9, text, fromChar.ToString(), toChar.ToString(), 0, 0, text.Replace(fromChar, toChar));
            string oldValue = length == 0 ? "a" : text.Substring(random.Next(0, length), 1);
            string newValue = random.Next(2) == 0 ? "" : Alphabet[random.Next(Alphabet.Length)].ToString() + "!";
            Emit(10, text, oldValue, newValue, 0, 0, text.Replace(oldValue, newValue, StringComparison.Ordinal));

            // 修剪
            Emit(11, text, "", "", 0, 0, text.Trim());
            Emit(12, text, "", "", 0, 0, text.TrimStart());
            Emit(13, text, "", "", 0, 0, text.TrimEnd());

            // 分割
            char separator = Alphabet[random.Next(Alphabet.Length)];
            Emit(14, text, separator.ToString(), "", 0, 0, string.Join("|", text.Split(separator)));

            // 补齐
            int padWidth = length + random.Next(0, 4);
            Emit(15, text, "", "", padWidth, 0, text.PadLeft(padWidth));
            int padWidth2 = length + random.Next(0, 4);
            Emit(16, text, "", "", padWidth2, 0, text.PadRight(padWidth2));

            // 序数比较
            string other = texts[random.Next(texts.Count)];
            Emit(17, text, other, "", 0, 0, Sign(string.CompareOrdinal(text, other)));

            // 插入 / 删除
            int insertAt = random.Next(0, length + 1);
            string inserted = Alphabet[random.Next(Alphabet.Length)].ToString();
            Emit(18, text, inserted, "", insertAt, 0, text.Insert(insertAt, inserted));
            int removeAt = random.Next(0, length + 1);
            int removeCount = random.Next(0, length - removeAt + 1);
            Emit(19, text, "", "", removeAt, removeCount, text.Remove(removeAt, removeCount));

            // 大小写（纯 ASCII，Ordinal 折叠）
            Emit(20, text, "", "", 0, 0, text.ToUpperInvariant());
            Emit(21, text, "", "", 0, 0, text.ToLowerInvariant());

            // 候选集查找
            var anySet = new StringBuilder();
            for (int i = 0, n = random.Next(1, 4); i < n; ++i)
            {
                anySet.Append(Alphabet[random.Next(Alphabet.Length)]);
            }
            Emit(26, text, anySet.ToString(), "", 0, 0, Int(text.IndexOfAny(anySet.ToString().ToCharArray())));
            Emit(27, text, anySet.ToString(), "", 0, 0, Int(text.LastIndexOfAny(anySet.ToString().ToCharArray())));

            // 去掉空项的分割
            Emit(28, text, separator.ToString(), "", 0, 0,
                 string.Join("|", text.Split(separator, StringSplitOptions.RemoveEmptyEntries)));

            // 修剪指定字符
            char trimChar = Alphabet[random.Next(Alphabet.Length)];
            Emit(29, text, trimChar.ToString(), "", 0, 0, text.TrimStart(trimChar));
            Emit(30, text, trimChar.ToString(), "", 0, 0, text.TrimEnd(trimChar));
            Emit(31, text, trimChar.ToString(), "", 0, 0, text.Trim(trimChar));

            // 替换串里包含被替换串（容易写出死循环）
            Emit(32, text, oldValue, oldValue + "!", 0, 0,
                 text.Replace(oldValue, oldValue + "!", StringComparison.Ordinal));

            // 反向查找子串（带起点）
            int lastFrom2 = length == 0 ? 0 : random.Next(0, length);
            Emit(34, text, needle, "", lastFrom2, 0,
                 Int(text.LastIndexOf(needle, lastFrom2, StringComparison.Ordinal)));

            // 与自身比较必须为 0
            Emit(17, text, text, "", 0, 0, "0");
        }

        Console.WriteLine("// 由 tests/StringOracle/Program.cs 生成，请勿手改。");
        Console.WriteLine("// 真值来源：.NET 10 SDK（Ordinal / InvariantCulture）。");
        Console.WriteLine("#pragma once");
        Console.WriteLine();
        Console.WriteLine("namespace ASL::Test");
        Console.WriteLine("{");
        Console.WriteLine("    struct StringOracleCase");
        Console.WriteLine("    {");
        Console.WriteLine("        unsigned op;");
        Console.WriteLine("        const char* input;");
        Console.WriteLine("        const char* first;");
        Console.WriteLine("        const char* second;");
        Console.WriteLine("        int index0;");
        Console.WriteLine("        int index1;");
        Console.WriteLine("        const char* expect;");
        Console.WriteLine("    };");
        Console.WriteLine();
        Console.WriteLine($"    inline constexpr StringOracleCase StringOracleCases[] = {{");
        foreach (string line in Lines)
        {
            Console.WriteLine(line);
        }
        Console.WriteLine("    };");
        Console.WriteLine($"    inline constexpr unsigned StringOracleCaseCount = {Lines.Count};");
        Console.WriteLine("}");
    }
}
