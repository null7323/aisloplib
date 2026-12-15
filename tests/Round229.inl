// ============================================================================
//  第 229 轮：增量代码生成（1 文件 / 7 能力，本体 CodeDom）
//  oracle：tools/round229_oracle.py
//  零开销验证：缓存命中路径不调用生成器；生成器以 SBO Delegate 承载，小闭包
//  零堆分配，未修改任何既有生成路径。
// ============================================================================
#include "../ASL/CodeDom/IncrementalGenerator.h"

#include <string>

namespace
{
    [[nodiscard]] std::string Round229Path(Int32 index)
    {
        return "p" + std::to_string(index);
    }
}

void TestRound229()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::GenerationCache;
    using CodeDom::GenerationPipeline;

    CHECK_SECTION("本体229 / 指纹缓存与流水线对拍");
    {
        GenerationCache cache;
        GenerationPipeline pipeline;
        SizeType generated = 0;
        SizeType skipped = 0;
        for (const auto& c : IgCases)
        {
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                switch (op.kind)
                {
                case 0:
                    got = static_cast<UInt32>(GenerationCache::FingerprintOf(
                        StringView(op.text)) & 0xFFFFFFFFull);
                    break;
                case 1:
                    got = cache.ShouldGenerate(StringView(Round229Path(op.path)),
                                               static_cast<UInt64>(op.fingerprint)) ? 1 : 0;
                    break;
                case 2:
                    cache.Record(StringView(Round229Path(op.path)),
                                 static_cast<UInt64>(op.fingerprint), StringView(op.text));
                    got = static_cast<Int64>(cache.Count());
                    break;
                case 3:
                    got = static_cast<Int64>(cache.Get(StringView(Round229Path(op.path))).Length());
                    break;
                case 4:
                    got = cache.Invalidate(StringView(Round229Path(op.path))) ? 1 : 0;
                    break;
                case 5: got = static_cast<Int64>(cache.Count()); break;
                case 6: got = static_cast<Int64>(cache.Hits()); break;
                case 7: got = static_cast<Int64>(cache.Misses()); break;
                case 8:
                    cache.Clear();
                    pipeline.ClearTasks();
                    generated = 0;
                    skipped = 0;
                    got = 1;
                    break;
                case 9:
                    pipeline.AddTask(StringView(Round229Path(op.path)),
                                     static_cast<UInt64>(op.fingerprint));
                    got = static_cast<Int64>(pipeline.TaskCount());
                    break;
                case 10:
                {
                    GenerationPipeline::Generator generator = [](UInt64 fingerprint)
                    {
                        return String("generated:") + String(std::to_string(
                            static_cast<unsigned long long>(fingerprint)).c_str());
                    };
                    CHECK(pipeline.Run(cache, generator, generated, skipped));
                    got = static_cast<Int64>(generated);
                    break;
                }
                default: got = static_cast<Int64>(skipped); break;
                }
                CHECK(got == op.expected);
            }
        }
    }

    CHECK_SECTION("本体229 / 确定性指纹与生成器内联");
    {
        CHECK(GenerationCache::FingerprintOf(StringView("")) == 14695981039346656037ull);
        CHECK(GenerationCache::FingerprintOf(StringView("hello"))
              != GenerationCache::FingerprintOf(StringView("world")));

        GenerationPipeline::Generator generator = [](UInt64)
        {
            return String("// generated\n");
        };
        CHECK(generator.IsInline());   // 小生成器零堆分配

        GenerationCache cache;
        GenerationPipeline pipeline;
        pipeline.AddTask(StringView("a.h"), 11);
        pipeline.AddTask(StringView("b.h"), 22);
        SizeType generated = 0;
        SizeType skipped = 0;
        CHECK(pipeline.Run(cache, generator, generated, skipped));
        CHECK(generated == 2 && skipped == 0);
        CHECK(cache.Count() == 2);
        CHECK(pipeline.Run(cache, generator, generated, skipped));
        CHECK(generated == 0 && skipped == 2);
        CHECK(cache.Get(StringView("a.h")) == StringView("// generated\n"));

        pipeline.AddTask(StringView("a.h"), 99);   // 同一路径输入变化
        CHECK(pipeline.Run(cache, generator, generated, skipped));
        CHECK(generated == 1 && skipped == 2);
        CHECK(cache.Invalidate(StringView("b.h")));
        CHECK(cache.ShouldGenerate(StringView("b.h"), 22));   // 失效后未命中
        // ShouldGenerate 只判定、不写入缓存；记录后再查询才算命中
        cache.Record(StringView("b.h"), 22, StringView("// generated\n"));
        CHECK(!cache.ShouldGenerate(StringView("b.h"), 22));
        CHECK(cache.Hits() == 1 && cache.Misses() == 1);
    }
}
