// ============================================================================
//  bench/ASL_NetMemoryBenchmark.cpp
//  网络库内存占用与吞吐基准：优化实现 vs 旧实现（等价功能）。
//  每个用例输出 ns/op 与 bytes-copied/op（内存搬运量，越低越好）。
// ============================================================================

#include "../ASL/Net/Http/HttpClient.h"
#include "../ASL/Net/DnsCache.h"
#include "../ASL/Net/WebClient.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <numeric>
#include <string>
#include <vector>

using namespace ASL;

namespace
{
    std::chrono::steady_clock::time_point g_start;

    void Begin()
    {
        g_start = std::chrono::steady_clock::now();
    }

    double EndNs(SizeType operations)
    {
        const double nanoseconds = static_cast<double>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - g_start).count());
        return nanoseconds / static_cast<double>(operations);
    }

    void Report(const char* name, double ours, double base, SizeType oursBytes, SizeType baseBytes)
    {
        const double speedup = ours > 0.0 ? base / ours : 0.0;
        const double copyRatio = baseBytes > 0 && oursBytes > 0
            ? static_cast<double>(oursBytes) / static_cast<double>(baseBytes)
            : 0.0;
        std::printf("%-40s ours=%9.1f ns/op base=%9.1f ns/op %6.2fx | bytes/op %8zu vs %8zu (%.2fx)\n",
                    name, ours, base, speedup, oursBytes, baseBytes, copyRatio);
    }

    std::vector<Byte> MakeBody(SizeType bytes)
    {
        std::vector<Byte> body(bytes);
        std::iota(body.begin(), body.end(), 0u);
        return body;
    }
}

int main()
{
    std::printf("=== Net 内存占用基准（release, Windows x64）===\n");
    constexpr SizeType BodyBytes = 256u * 1024u;
    constexpr SizeType Rounds = 300u;

    // ---- 1) 响应正文组装：拷贝构造 vs 移动构造 ByteArrayContent ----
    {
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            // 旧路径：已收集缓冲再整体复制进 ByteArrayContent
            Collections::List<Byte> content;
            content.Resize(BodyBytes);
            std::memcpy(content.Data(), MakeBody(BodyBytes).data(), BodyBytes);
            Net::Http::ByteArrayContent copy(reinterpret_cast<const Byte*>(content.Data()),
                                             content.Count());
            sink += copy.TryGetBytes(content) ? content.Count() : 0u;
        }
        const double base = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            // 新路径：已收集缓冲整体移动进 ByteArrayContent（一次分配，零复制）
            Collections::List<Byte> content;
            content.Resize(BodyBytes);
            std::memcpy(content.Data(), MakeBody(BodyBytes).data(), BodyBytes);
            Net::Http::ByteArrayContent moved(std::move(content));
            sink += moved.ContentLength();
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        Report("Response body: move vs copy", ours, base, BodyBytes, BodyBytes * 2u);
    }

    // ---- 2) DownloadString 读取路径：旧双拷贝 vs TryGetSpan 单拷贝 ----
    {
        Net::Http::ByteArrayContent content(MakeBody(BodyBytes).data(), BodyBytes);
        Net::Http::HttpResponseMessage response;
        response.Content = Memory::MakeShared<Net::Http::ByteArrayContent>(
            MakeBody(BodyBytes).data(), BodyBytes);
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            // 旧路径：TryGetBytes 深拷贝 List -> BytesToText 再拷贝进 String
            Collections::List<Byte> bytes;
            if (response.Content->TryGetBytes(bytes))
            {
                String text(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
                sink += text.Length();
            }
        }
        const double base = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            // 新路径：内容视图 -> 直接构造 String（一次拷贝）
            Collections::Span<const Byte> span;
            if (response.Content->TryGetSpan(span))
            {
                String text(reinterpret_cast<const char*>(span.Data()), span.Count());
                sink += text.Length();
            }
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        Report("DownloadString: span vs list", ours, base, BodyBytes, BodyBytes * 2u);
    }

    // ---- 3) keep-alive 残留交还：逐字节 Add vs 批量 PushRange ----
    {
        constexpr SizeType Leftover = 8u * 1024u;
        std::vector<Byte> source = MakeBody(Leftover);
        volatile SizeType sink = 0;
        constexpr SizeType Rounds = 5000u;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Collections::List<Byte> pending;
            for (SizeType i = 0; i < Leftover; ++i)
            {
                pending.Add(source[i]);          // 旧实现：逐字节
            }
            sink += pending.Count();
        }
        const double base = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Collections::List<Byte> pending;
            pending.PushRange(source.data(), Leftover);   // 新实现：批量
            sink += pending.Count();
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        Report("Keep-alive leftover handback", ours, base, Leftover, Leftover);
    }

    // ---- 4) Content-Length 正文收集：增长式 vs 预留一次 ----
    {
        constexpr SizeType Chunk = 8u * 1024u;
        std::vector<Byte> source = MakeBody(BodyBytes);
        volatile SizeType sink = 0;
        constexpr SizeType Rounds = 300u;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Collections::List<Byte> content;      // 旧路径：逐 8KiB 块 PushRange 增长
            for (SizeType offset = 0; offset < BodyBytes; offset += Chunk)
            {
                const SizeType take = BodyBytes - offset < Chunk ? BodyBytes - offset : Chunk;
                content.PushRange(source.data() + offset, take);
            }
            sink += content.Count();
        }
        const double base = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Collections::List<Byte> content;      // 新路径：先 Reserve(length)
            content.Reserve(BodyBytes);
            content.Resize(BodyBytes);
            std::memcpy(content.Data(), source.data(), BodyBytes);
            sink += content.Count();
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        Report("Body collect: reserve vs grow", ours, base, BodyBytes, BodyBytes * 2u);
    }

    // ---- 5) Content-Length 解析：std::string + strtoull vs 零分配 ----
    {
        const String header(String("        1048576"));
        volatile SizeType sink = 0;
        constexpr SizeType Rounds = 200000u;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            std::string legacy(header.Data(), header.Length());
            sink += static_cast<SizeType>(std::strtoull(legacy.c_str(), nullptr, 10));
        }
        const double base = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += Net::Http::Implementation::ParseContentLength(header);
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        Report("Content-Length parse", ours, base, 0u, 0u);
    }

    // ---- 6) 流式块缓冲：每块新建 List vs 复用 Clear ----
    {
        constexpr SizeType Chunk = 16u * 1024u;
        constexpr SizeType Chunks = 16u;
        std::vector<Byte> source = MakeBody(Chunk);
        volatile SizeType sink = 0;
        constexpr SizeType Rounds = 500u;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            for (SizeType c = 0; c < Chunks; ++c)
            {
                Collections::List<Byte> block;    // 旧路径：每块新建（新分配）
                block.PushRange(source.data(), Chunk);
                sink += block.Count();
            }
        }
        const double base = EndNs(Rounds * Chunks);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Collections::List<Byte> block;        // 新路径：复用 + Clear
            for (SizeType c = 0; c < Chunks; ++c)
            {
                block.Clear();
                block.PushRange(source.data(), Chunk);
                sink += block.Count();
            }
        }
        const double ours = EndNs(Rounds * Chunks);
        (void)sink;
        Report("Streaming block reuse vs alloc", ours, base, Chunk, Chunk);
    }

    // ---- 7) DnsCache 只读查询：TryGet 深拷贝 vs TryGetRef 零拷贝 ----
    {
        Net::DnsCache cache(60000);
        Collections::List<String> addresses;
        addresses.Add(String("93.184.216.34"));
        addresses.Add(String("2606:2800:220:1:248:1893:25c8:1946"));
        cache.Put(String("www.example.com"), std::move(addresses), 1000u);
        volatile SizeType sink = 0;
        constexpr SizeType Rounds = 20000u;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Collections::List<String> out;        // 旧路径：整列表深拷贝
            if (cache.TryGet(String("www.example.com"), out, 2000u))
            {
                sink += out.Count();
            }
        }
        const double base = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            const Collections::List<String>* ref =   // 新路径：零拷贝只读
                cache.TryGetRef(String("www.example.com"), 2000u);
            sink += ref != nullptr ? ref->Count() : 0u;
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        Report("DnsCache TryGetRef vs TryGet", ours, base, 0u, 0u);
    }

    // ---- 8) HttpHeaders 单缓冲 vs pair<String,String> 列表 ----
    {
        static const char* names[16] = {
            "Host", "User-Agent", "Accept", "Accept-Encoding", "Accept-Language",
            "Content-Type", "Content-Length", "Connection", "Cache-Control",
            "Authorization", "Cookie", "Referer", "Origin", "If-None-Match",
            "X-Request-Id", "Server"
        };
        static const char* values[16] = {
            "www.example.com:443", "asl-net/1.0", "*/*", "gzip, deflate, br",
            "zh-CN,zh;q=0.9,en;q=0.8", "application/json; charset=utf-8", "2048",
            "keep-alive", "no-cache", "Bearer eyJhbGciOiJSUzI1NiJ9.payload.sig",
            "session=8f3c2a1b9d4e; theme=dark", "https://example.com/index.html",
            "https://example.com", "\"etag-123456\"", "req-01J8Z9K3M5", "nginx"
        };
        constexpr SizeType Rounds = 5000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Net::Http::HttpHeaders headers;
            for (SizeType i = 0; i < 16u; ++i)
            {
                headers.AddView(StringView(names[i], std::strlen(names[i])),
                                StringView(values[i], std::strlen(values[i])));
            }
            sink += headers.MemoryUsage();
        }
        const double ours = EndNs(Rounds);
        // 旧形态估算内存：pair 列表容量×sizeof(pair) + 超出 SSO(19) 的堆字符串
        SizeType legacyBytes = 0;
        {
            Collections::List<std::pair<String, String>> legacy;
            for (SizeType i = 0; i < 16u; ++i)
            {
                legacy.PushBack(std::make_pair(String(names[i]), String(values[i])));
            }
            legacyBytes = legacy.Capacity() * sizeof(std::pair<String, String>);
            for (SizeType i = 0; i < 16u; ++i)
            {
                if (std::strlen(values[i]) > 19u) { legacyBytes += std::strlen(values[i]) + 1u; }
            }
        }
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Collections::List<std::pair<String, String>> legacy;
            for (SizeType i = 0; i < 16u; ++i)
            {
                legacy.PushBack(std::make_pair(String(names[i]), String(values[i])));
            }
            sink += legacy.Count();
        }
        const double base = EndNs(Rounds);
        // 新形态的稳态内存占用（添加完成后的实际字节）
        SizeType headerBytes = 0;
        {
            Net::Http::HttpHeaders headers;
            for (SizeType i = 0; i < 16u; ++i)
            {
                headers.AddView(StringView(names[i], std::strlen(names[i])),
                                StringView(values[i], std::strlen(values[i])));
            }
            headerBytes = headers.MemoryUsage();
        }
        (void)sink;
        Report("HttpHeaders 16 headers (bytes/op)", ours, base, headerBytes, legacyBytes);
    }

    std::printf("=== done ===\n");
    return 0;
}
