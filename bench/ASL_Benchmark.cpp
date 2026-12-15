// ============================================================================
//  bench/ASL_Benchmark.cpp
//  性能冒烟测试：确认容器 / 算法 / 大数 / 哈希 / 对称加密的实现
//  没有退化成数量级错误（例如隐式 O(n²)、每次操作都重新分配等）。
//
//  它不是严谨的基准测试框架，只给出量级参考，便于回归时快速对比。
// ============================================================================

#include "../ASL/ASL.h"

#include <chrono>
#include <cmath>
#include <cstdio>

using namespace ASL;
using namespace ASL::Collections;
using namespace ASL::Mathematics;
using namespace ASL::Serialization;

namespace
{
    using Clock = std::chrono::steady_clock;

    double ElapsedMilliseconds(Clock::time_point start, Clock::time_point end)
    {
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    void Report(const char* name, double milliseconds, const char* unit, double throughput)
    {
        std::printf("  %-34s %9.2f ms   %10.2f %s\n", name, milliseconds, throughput, unit);
    }

    void BenchContainers()
    {
        std::printf("[containers]\n");

        constexpr int elementCount = 5000000;
        {
            List<int> vector;
            Clock::time_point start = Clock::now();
            for (int i = 0; i < elementCount; ++i)
            {
                vector.PushBack(i);
            }
            Clock::time_point end = Clock::now();
            double milliseconds = ElapsedMilliseconds(start, end);
            Report("List::PushBack (5M int)", milliseconds, "Mops/s",
                   elementCount / milliseconds / 1000.0);
        }

        {
            Dictionary<int, int> map;
            Clock::time_point start = Clock::now();
            for (int i = 0; i < 1000000; ++i)
            {
                map[i] = i * 2;
            }
            Clock::time_point insertEnd = Clock::now();
            long long checksum = 0;
            for (int i = 0; i < 1000000; ++i)
            {
                checksum += map[i];
            }
            Clock::time_point lookupEnd = Clock::now();
            Report("Dictionary insert (1M)", ElapsedMilliseconds(start, insertEnd), "Mops/s",
                   1000.0 / ElapsedMilliseconds(start, insertEnd));
            Report("Dictionary lookup (1M)", ElapsedMilliseconds(insertEnd, lookupEnd), "Mops/s",
                   1000.0 / ElapsedMilliseconds(insertEnd, lookupEnd));
            if (checksum == 42)
            {
                std::printf("  (unreachable checksum %lld)\n", checksum);
            }
        }

        {
            SortedDictionary<int, int> map;
            Clock::time_point start = Clock::now();
            for (int i = 0; i < 200000; ++i)
            {
                map[i] = i;
            }
            Clock::time_point end = Clock::now();
            Report("SortedDictionary (红黑树) insert (200K)", ElapsedMilliseconds(start, end), "Mops/s",
                   200.0 / ElapsedMilliseconds(start, end));
        }

        {
            List<int> data;
            data.Reserve(1000000);
            UInt32 state = 12345;
            for (int i = 0; i < 1000000; ++i)
            {
                state = state * 1664525u + 1013904223u;
                data.PushBack(static_cast<int>(state));
            }
            Clock::time_point start = Clock::now();
            Algorithms::Sorting::Sort(data.Begin(), data.End());
            Clock::time_point end = Clock::now();
            // 1M 个元素 / 毫秒数 = 每毫秒百万个元素
            Report("Sort 快排 (1M int)", ElapsedMilliseconds(start, end), "M/s",
                   1000.0 / ElapsedMilliseconds(start, end));
        }
    }

    void BenchAllocators()
    {
        std::printf("[memory]\n");

        Memory::PoolAllocator<UInt64, 65536> pool;
        Clock::time_point start = Clock::now();
        UInt64* blocks[65536];
        for (int i = 0; i < 65536; ++i)
        {
            blocks[i] = static_cast<UInt64*>(pool.Allocate(1));
        }
        for (int i = 0; i < 65536; ++i)
        {
            pool.Deallocate(blocks[i], 1);
        }
        Clock::time_point end = Clock::now();
        Report("PoolAllocator 65536 次分配+释放", ElapsedMilliseconds(start, end), "Mops/s",
               65.536 / ElapsedMilliseconds(start, end));
    }

    void BenchMathematics()
    {
        std::printf("[mathematics]\n");

        BigInt a("12345678901234567890123456789012345678901234567890123456789012345678901234567890");
        BigInt power = BigInt::Power(BigInt(a), 64);        // ~2600 位
        BigInt other = BigInt::Power(BigInt(a), 63);

        Clock::time_point start = Clock::now();
        BigInt product;
        for (int i = 0; i < 200; ++i)
        {
            product = power * other;
        }
        Clock::time_point end = Clock::now();
        Report("BigInt 乘法 (2600×2500 位) ×200", ElapsedMilliseconds(start, end), "Mops/s",
               0.2 / ElapsedMilliseconds(start, end));

        start = Clock::now();
        BigInt quotient;
        BigInt remainder;
        for (int i = 0; i < 200; ++i)
        {
            BigInt::DivRem(product, other, quotient, remainder);
        }
        end = Clock::now();
        Report("BigInt 除法 (5000 / 2500 位) ×200", ElapsedMilliseconds(start, end), "Mops/s",
               0.2 / ElapsedMilliseconds(start, end));

        BigInt factorial(1);
        start = Clock::now();
        for (int i = 2; i <= 2000; ++i)
        {
            factorial = factorial * BigInt(i);
        }
        end = Clock::now();
        String text = factorial.ToString();
        Report("2000! 连乘 + 十进制输出", ElapsedMilliseconds(start, end), "kdigits",
               text.Length() / 1000.0);
    }

    void BenchCryptography()
    {
        std::printf("[cryptography]\n");

        constexpr SizeType bufferSize = 8 * 1024 * 1024;
        Collections::List<Byte> buffer;
        buffer.Resize(bufferSize);
        Cryptography::SystemRandom::FillBytes(buffer.Data(), bufferSize);

        Clock::time_point start = Clock::now();
        Collections::List<Byte> digest = Cryptography::Sha256::Compute(buffer.Data(), bufferSize);
        Clock::time_point end = Clock::now();
        Report("SHA-256 (8 MiB)", ElapsedMilliseconds(start, end), "MB/s",
               (bufferSize / (1024.0 * 1024.0)) / (ElapsedMilliseconds(start, end) / 1000.0));

        Byte key[16] = { 0 };
        Byte iv[16] = { 0 };
        Cryptography::Aes aes(key, 16);
        start = Clock::now();
        Collections::List<Byte> cipher = aes.EncryptCbc(buffer.Data(), bufferSize, iv);
        end = Clock::now();
        Report("AES-128-CBC 加密 (8 MiB)", ElapsedMilliseconds(start, end), "MB/s",
               (bufferSize / (1024.0 * 1024.0)) / (ElapsedMilliseconds(start, end) / 1000.0));

        start = Clock::now();
        Collections::List<Byte> plain = aes.DecryptCbc(cipher.Data(), cipher.Count(), iv);
        end = Clock::now();
        Report("AES-128-CBC 解密 (8 MiB)", ElapsedMilliseconds(start, end), "MB/s",
               (bufferSize / (1024.0 * 1024.0)) / (ElapsedMilliseconds(start, end) / 1000.0));

        if (digest.Count() == 0 || plain.Count() == 0)
        {
            std::printf("  (结果为空，可能编译期禁用了相关实现)\n");
        }
    }
    void BenchSerialization()
    {
        std::printf("[serialization]\n");

        // 构造一个含 1000 个元素的 JSON 数组，测解析与写出
        JsonValue root = JsonValue::MakeArray();
        for (int i = 0; i < 1000; ++i)
        {
            JsonValue item = JsonValue::MakeObject();
            item.Set("id", JsonValue(static_cast<Int64>(i)));
            item.Set("name", JsonValue("item"));
            item.Set("value", JsonValue(0.5));
            root.Add(item);
        }
        String text = root.ToText(false);

        Clock::time_point start = Clock::now();
        JsonValue parsed;
        for (int i = 0; i < 200; ++i)
        {
            (void)JsonValue::TryParse(text, parsed);
        }
        Clock::time_point end = Clock::now();
        Report("JSON 解析 (1000 对象 ×200)", ElapsedMilliseconds(start, end), "MB/s",
               (text.Length() * 200.0 / (1024.0 * 1024.0)) / (ElapsedMilliseconds(start, end) / 1000.0));

        start = Clock::now();
        for (int i = 0; i < 200; ++i)
        {
            String written = parsed.ToText(false);
            if (written.IsEmpty())
            {
                std::printf("  (空输出)\n");
            }
        }
        end = Clock::now();
        Report("JSON 写出 (1000 对象 ×200)", ElapsedMilliseconds(start, end), "MB/s",
               (text.Length() * 200.0 / (1024.0 * 1024.0)) / (ElapsedMilliseconds(start, end) / 1000.0));
    }

    void BenchTextAndLogging()
    {
        std::printf("[text / logging]\n");

        // 正则：常见抽取任务
        ASL::Text::Regex pair(String("(\\w+)=(\\d+)"));
        ASL::String sample = String("a=1 bb=22 ccc=333 dddd=4444 eeeee=55555 ffffff=666666");
        Clock::time_point start = Clock::now();
        SizeType total = 0;
        for (int i = 0; i < 20000; ++i)
        {
            total += pair.Matches(sample).Count();
        }
        Clock::time_point end = Clock::now();
        Report("Regex Matches (6 组) ×20K", ElapsedMilliseconds(start, end), "Kops/s",
               20000.0 / ElapsedMilliseconds(start, end));

        // 正则：锚定校验（邮箱）
        ASL::Text::Regex email(String("^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$"));
        ASL::String address = String("user.name+tag@sub.example.co.uk");
        start = Clock::now();
        for (int i = 0; i < 50000; ++i)
        {
            if (!email.IsMatch(address))
            {
                break;
            }
        }
        end = Clock::now();
        Report("Regex IsMatch 邮箱 ×50K", ElapsedMilliseconds(start, end), "Kops/s",
               50000.0 / ElapsedMilliseconds(start, end));

        // 日志：异步 sink 的入队开销
        ASL::Diagnostics::Logging::ConsoleLogSink console(false);
        ASL::Diagnostics::Logging::AsyncLogSink async(console);
        ASL::Diagnostics::Logging::LoggerFactory factory;
        factory.AddSink(async).SetMinimumLevel(ASL::Diagnostics::Logging::LogLevel::Warning);
        ASL::Diagnostics::Logging::Logger logger = factory.CreateLogger(String("bench"));

        start = Clock::now();
        for (int i = 0; i < 20000; ++i)
        {
            logger.Debug(String("filtered out"));
        }
        end = Clock::now();
        Report("Logger 过滤掉 20K 条", ElapsedMilliseconds(start, end), "Mops/s",
               20000.0 / ElapsedMilliseconds(start, end) / 1000.0);

        async.Stop();
        (void)total;
    }

    void BenchThreading()
    {
        std::printf("[threading]\n");

        Threading::ConcurrentQueue<int> queue;
        constexpr int itemCount = 200000;

        Clock::time_point start = Clock::now();
        Threading::Thread producer([&]()
        {
            for (int i = 0; i < itemCount; ++i)
            {
                queue.Enqueue(i);
            }
            queue.Close();
        });
        producer.Start();

        long long total = 0;
        int value = 0;
        while (queue.Dequeue(value))
        {
            total += value;
        }
        producer.Join();
        Clock::time_point end = Clock::now();
        Report("ConcurrentQueue 生产+消费 (200K)", ElapsedMilliseconds(start, end), "Mops/s",
               itemCount / ElapsedMilliseconds(start, end) / 1000.0);

        if (total == 1)
        {
            std::printf("  (unreachable)\n");
        }

        // 线程池调度开销
        Threading::ThreadPool pool(Threading::Thread::HardwareConcurrency());
        constexpr int taskCount = 20000;
        start = Clock::now();
        for (int i = 0; i < taskCount; ++i)
        {
            pool.Post([]() {});
        }
        pool.WaitIdle();
        end = Clock::now();
        Report("ThreadPool 空任务调度 (20K)", ElapsedMilliseconds(start, end), "Kops/s",
               taskCount / ElapsedMilliseconds(start, end));

        // ParallelFor：用计算密集的 sqrt 才能看出并行收益
        constexpr SizeType elementCount = 1000000;
        Collections::List<double> data;
        data.Resize(elementCount);

        // 每个元素做 64 次 sqrt，让单元素工作量足够大，
        // 否则线程创建开销会把并行收益吃掉（这也是 ParallelFor 的适用边界）
        auto heavyWork = [](SizeType index) -> double
        {
            double value = static_cast<double>(index) + 1.0;
            for (int round = 0; round < 64; ++round)
            {
                value = std::sqrt(value + 1.0);
            }
            return value;
        };

        start = Clock::now();
        for (SizeType i = 0; i < elementCount; ++i)
        {
            data[i] = heavyWork(i);
        }
        end = Clock::now();
        double serialMilliseconds = ElapsedMilliseconds(start, end);

        start = Clock::now();
        Threading::Parallel::For(elementCount, [&](SizeType i)
        {
            data[i] = heavyWork(i);
        });
        end = Clock::now();
        double parallelMilliseconds = ElapsedMilliseconds(start, end);
        std::printf("  %-34s %9.2f ms   串行 %8.2f ms\n", "ParallelFor 1M×64 sqrt",
                    parallelMilliseconds, serialMilliseconds);
        Report("ParallelFor 1M×64 sqrt 加速比", parallelMilliseconds, "x",
               serialMilliseconds / (parallelMilliseconds > 0.01 ? parallelMilliseconds : 0.01));

        pool.Stop(true);
    }
}  // namespace

int main()
{
    std::printf("ASL benchmark\n");
    std::printf("CPU: %s\n", ASL::CpuFeatures::BrandName());
    std::printf("AES-NI=%d SHA-NI=%d AVX2=%d\n",
                (int)ASL::CpuFeatures::HasAesNi(), (int)ASL::CpuFeatures::HasShaExtensions(),
                (int)ASL::CpuFeatures::HasAvx2());
    std::printf("============================================================\n");

    BenchContainers();
    BenchAllocators();
    BenchMathematics();
    BenchCryptography();
    BenchSerialization();
    BenchTextAndLogging();
    BenchThreading();

    std::printf("============================================================\n");
    return 0;
}
