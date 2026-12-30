// ASL Scripting 跨语言对照基准：C# (.NET 11) 同写法用例。
// 用法：dotnet run -c Release
using System.Diagnostics;

sealed class Box
{
    public long x;
}

static class ScriptLangBench
{
    static long ForSum()
    {
        long s = 0;
        for (int i = 0; i < 100000; i++) { s += i; }
        return s;
    }

    static long WhileSum()
    {
        long s = 0;
        int i = 0;
        while (i < 100000) { s += i; i = i + 1; }
        return s;
    }

    static long Fib(long n) => n < 2 ? n : Fib(n - 1) + Fib(n - 2);

    static long FibRec() => Fib(20);

    static long NestedLoop()
    {
        long s = 0;
        for (int i = 0; i < 300; i++)
        {
            for (int j = 0; j < 300; j++) { s = s + i * j; }
        }
        return s;
    }

    static long ClosureCounter()
    {
        Func<Func<int>> make = () =>
        {
            int n = 0;
            return () => { n = n + 1; return n; };
        };
        var c = make();
        long t = 0;
        for (int i = 0; i < 100000; i++) { t = c(); }
        return t;
    }

    static long SwitchDispatch()
    {
        long s = 0;
        for (int i = 0; i < 100000; i++)
        {
            switch (i % 4)
            {
                case 0: s += 1; break;
                case 1: s += 2; break;
                case 2: s += 3; break;
                default: s += 4; break;
            }
        }
        return s;
    }

    static long ArrayUpdate()
    {
        var a = new long[4];
        for (int i = 0; i < 100000; i++)
        {
            int k = i % 4;
            a[k] = a[k] + 1;
        }
        return a[0];
    }

    static long ObjectUpdate()
    {
        var o = new Box();
        for (int i = 0; i < 100000; i++) { o.x = o.x + 1; }
        return o.x;
    }

    static long StringConcat()
    {
        string s = "";
        for (int i = 0; i < 10000; i++) { s = s + "x"; }
        return s.Length;
    }

    static void Main()
    {
        var cases = new (string Name, Func<long> Run, int Repeats, long Expected)[]
        {
            ("for_sum", ForSum, 30, 4999950000L),
            ("while_sum", WhileSum, 30, 4999950000L),
            ("fib_rec", FibRec, 30, 6765L),
            ("nested_loop", NestedLoop, 30, 2011522500L),
            ("closure_counter", ClosureCounter, 15, 100000L),
            ("switch_dispatch", SwitchDispatch, 30, 250000L),
            ("array_update", ArrayUpdate, 30, 25000L),
            ("object_update", ObjectUpdate, 30, 100000L),
            ("string_concat", StringConcat, 60, 10000L),
        };
        const int rounds = 7;
        var sw = new Stopwatch();
        foreach (var item in cases)
        {
            long first = item.Run();
            if (first != item.Expected)
            {
                Console.WriteLine($"ERROR\tC#\tnative\t{item.Name}\tresult={first} expected={item.Expected}");
                continue;
            }
            double best = double.MaxValue;
            long sink = 0;
            for (int r = 0; r < rounds; r++)
            {
                sw.Restart();
                for (int k = 0; k < item.Repeats; k++) { sink += item.Run(); }
                sw.Stop();
                double ms = sw.Elapsed.TotalMilliseconds / item.Repeats;
                if (ms < best) { best = ms; }
            }
            if (sink == -1) { Console.WriteLine("unreachable"); }
            Console.WriteLine($"RESULT\tC#\tnative\t{item.Name}\t{best:F4}\t{first}");
        }
    }
}
