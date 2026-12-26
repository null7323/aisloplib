using System.Diagnostics;
using System.Globalization;
using System.Text;

// ASL 跨语言对照基准（C# / .NET 11）：镜像 ASL HotSweep/StringBench 的同类场景。
// 用法：dotnet run -c Release
static class LangBench
{
    static long g_sink;
    static int g_lenSink;

    static double BestMs(int rounds, Action body)
    {
        body();
        double best = double.MaxValue;
        var sw = new Stopwatch();
        for (int r = 0; r < rounds; ++r)
        {
            GC.Collect();
            GC.WaitForPendingFinalizers();
            sw.Restart();
            body();
            sw.Stop();
            double ms = sw.Elapsed.TotalMilliseconds;
            if (ms < best) best = ms;
        }
        return best;
    }

    static void Row(string name, double ms, long ops)
    {
        double ns = ops > 0 ? ms * 1e6 / ops : 0;
        Console.WriteLine($"{name,-42} {ms,9:F3} ms {ns,10:F1} ns/op");
    }

    static string[] MakeKeys(int count)
    {
        var keys = new string[count];
        ulong state = 0x9E3779B97F4A7C15UL;
        for (int i = 0; i < count; ++i)
        {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            keys[i] = "k" + state.ToString("x16", CultureInfo.InvariantCulture);
        }
        return keys;
    }

    static void Main()
    {
        const int Count = 200000;
        var keys = MakeKeys(Count);
        var ints = new long[Count];
        var doubles = new double[Count];
        for (int i = 0; i < Count; ++i)
        {
            ints[i] = (long)i * 104729 - 9000000000L;
            doubles[i] = (i % 10000) * 0.375 + 0.125;
        }

        // 1) StringBuilder 1000 appends x200
        {
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int r = 0; r < 200; ++r)
                {
                    var sb = new StringBuilder();
                    for (int i = 0; i < 1000; ++i) sb.Append("chunk_of_text_");
                    total += sb.ToString().Length;
                }
                g_lenSink += (int)total;
            });
            Row("StringBuilder 1000 appends x200", ms, 200);
        }

        // 2) StringBuilder 12 fields x100k
        {
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int r = 0; r < 100000; ++r)
                {
                    var sb = new StringBuilder();
                    for (int i = 0; i < 12; ++i)
                    {
                        sb.Append("item").Append(i).Append(',');
                    }
                    total += sb.Length;
                }
                g_lenSink += (int)total;
            });
            Row("StringBuilder 12 fields x100k", ms, 100000);
        }

        // 3) StringBuilder 4-char chunks x1M (micro append)
        {
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int r = 0; r < 1000; ++r)
                {
                    var sb = new StringBuilder();
                    for (int i = 0; i < 1000; ++i) sb.Append("abcd");
                    total += sb.Length;
                }
                g_lenSink += (int)total;
            });
            Row("StringBuilder 1000x abcd x1000", ms, 1000);
        }

        // 4) long.ToString 200k
        {
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < Count; ++i) total += ints[i].ToString(CultureInfo.InvariantCulture).Length;
                g_lenSink += (int)total;
            });
            Row("Int64.ToString 200k", ms, Count);
        }

        // 5) double.ToString G15 200k
        {
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < Count; ++i)
                    total += doubles[i].ToString("G15", CultureInfo.InvariantCulture).Length;
                g_lenSink += (int)total;
            });
            Row("Double.ToString G15 200k", ms, Count);
        }

        // 6) Split(',') 64 fields x50k
        {
            string line = string.Join(",", Enumerable.Repeat("field_value_0123456789", 64));
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < 50000; ++i) total += line.Split(',').Length;
                g_lenSink += (int)total;
            });
            Row("Split(',') 64 fields x50k", ms, 50000);
        }

        // 7) Dictionary<string,int> insert 200k
        {
            double ms = BestMs(5, () =>
            {
                var d = new Dictionary<string, int>(Count);
                for (int i = 0; i < Count; ++i) d[keys[i]] = i;
                g_lenSink += d.Count;
            });
            Row("Dictionary<string,int> insert 200k", ms, Count);
        }

        // 8) Dictionary<string,int> lookup 200k
        {
            var d = new Dictionary<string, int>(Count);
            for (int i = 0; i < Count; ++i) d[keys[i]] = i;
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < Count; ++i) total += d[keys[i]];
                g_sink += total;
            });
            Row("Dictionary<string,int> lookup 200k", ms, Count);
        }

        // 9) Dictionary<int,int> insert 200k
        {
            double ms = BestMs(5, () =>
            {
                var d = new Dictionary<int, int>(Count);
                for (int i = 0; i < Count; ++i) d[i] = i;
                g_lenSink += d.Count;
            });
            Row("Dictionary<int,int> insert 200k", ms, Count);
        }

        // 10) Dictionary<int,int> lookup 200k
        {
            var d = new Dictionary<int, int>(Count);
            for (int i = 0; i < Count; ++i) d[i] = i;
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < Count; ++i) total += d[i];
                g_sink += total;
            });
            Row("Dictionary<int,int> lookup 200k", ms, Count);
        }

        // 11) string concat 200k
        {
            string prefix = keys[0];
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < Count; ++i) total += string.Concat(prefix, "_suffix_value").Length;
                g_lenSink += (int)total;
            });
            Row("String concat 200k", ms, Count);
        }

        // 12) Substring(4,8) 200k
        {
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < Count; ++i) total += keys[i].Substring(4, 8).Length;
                g_lenSink += (int)total;
            });
            Row("Substring(4,8) 200k", ms, Count);
        }

        // 13) ToUpperInvariant 1MB
        {
            var sb = new StringBuilder();
            for (int i = 0; i < 25000; ++i) sb.Append("The Quick Brown Fox Jumps Over 1234567890. ");
            string text = sb.ToString();
            double ms = BestMs(5, () =>
            {
                string upper = text.ToUpperInvariant();
                g_lenSink += upper.Length;
            });
            Row("ToUpperInvariant 1MB", ms, 1);
        }

        // 14) IndexOf('7') on 64 cached 17-char keys x5000
        {
            string[] small = keys.Take(64).ToArray();
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int r = 0; r < 5000; ++r)
                    for (int i = 0; i < 64; ++i) total += small[i].IndexOf('7');
                g_sink += total;
            });
            Row("IndexOf(char) 320k", ms, 320000);
        }

        // 15) Join 64 parts x1000
        {
            string[] parts = Enumerable.Repeat("part", 64).ToArray();
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < 1000; ++i) total += string.Join(",", parts).Length;
                g_lenSink += (int)total;
            });
            Row("String.Join 64 parts x1000", ms, 1000);
        }

        // 16) int.Parse 200k / double.Parse 200k
        {
            string[] texts = new string[Count];
            string[] dtexts = new string[Count];
            for (int i = 0; i < Count; ++i)
            {
                texts[i] = ints[i].ToString(CultureInfo.InvariantCulture);
                dtexts[i] = doubles[i].ToString("G15", CultureInfo.InvariantCulture);
            }
            double ms = BestMs(5, () =>
            {
                long total = 0;
                for (int i = 0; i < Count; ++i) total += long.Parse(texts[i], CultureInfo.InvariantCulture);
                g_sink += total;
            });
            Row("Int64.Parse 200k", ms, Count);
            double msd = BestMs(5, () =>
            {
                double total = 0;
                for (int i = 0; i < Count; ++i) total += double.Parse(dtexts[i], CultureInfo.InvariantCulture);
                g_sink += (long)total;
            });
            Row("Double.Parse 200k", msd, Count);
        }

        Console.WriteLine($"sink={g_sink + g_lenSink}");
    }
}
