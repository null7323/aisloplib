// ============================================================================
//  第 322 批：梯度优化器 / 字节级 BPE / LLM token 采样
//  优化器用二次函数收敛性验证，BPE 用可预测合并对验证，采样用种子复现验证。
// ============================================================================
#include "../ASL/MachineLearning/GradientOptimizers.h"
#include "../ASL/MachineLearning/BytePairEncoder.h"
#include "../ASL/MachineLearning/TokenSampler.h"

#include <cmath>
#include <vector>

void TestRound322()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::MachineLearning;

    CHECK_SECTION("ML322 / 梯度优化器");
    {
        // SGD 在 f(x)=0.5(x-3)^2 上收敛到 3。
        {
            Float64 parameter = 0.0;
            GradientOptimizerOptions options;
            options.LearningRate = 0.1;
            GradientOptimizer optimizer(1, GradientOptimizerKind::Sgd, options);
            for (int step = 0; step < 100; ++step)
            {
                const Float64 gradient = parameter - 3.0;
                optimizer.Step(&parameter, &gradient);
            }
            CHECK(std::fabs(parameter - 3.0) < 1.0e-3);
            CHECK(optimizer.StepCount() == 100u);
        }
        // Momentum 与 Adam 收敛。
        for (GradientOptimizerKind kind : {GradientOptimizerKind::Momentum,
                                           GradientOptimizerKind::Adam,
                                           GradientOptimizerKind::AdamW})
        {
            Float64 parameter = 0.0;
            GradientOptimizerOptions options;
            options.LearningRate = 0.05;
            options.WeightDecay = 0.0;
            GradientOptimizer optimizer(1, kind, options);
            for (int step = 0; step < 500; ++step)
            {
                const Float64 gradient = parameter - 3.0;
                optimizer.Step(&parameter, &gradient);
            }
            CHECK(std::fabs(parameter - 3.0) < 1.0e-2);
        }
        // AdamW 的权重衰减在零梯度时仍然收缩参数。
        {
            Float64 parameter = 1.0;
            GradientOptimizerOptions options;
            options.LearningRate = 0.1;
            options.WeightDecay = 0.5;
            GradientOptimizer optimizer(1, GradientOptimizerKind::AdamW, options);
            const Float64 zeroGradient = 0.0;
            for (int step = 0; step < 10; ++step)
            {
                optimizer.Step(&parameter, &zeroGradient);
            }
            CHECK(parameter < 1.0);
        }
        // 全局范数裁剪。
        {
            Float64 parameter = 0.0;
            GradientOptimizerOptions options;
            options.LearningRate = 0.1;
            options.ClipNorm = 1.0;
            GradientOptimizer optimizer(1, GradientOptimizerKind::Sgd, options);
            const Float64 gradient = 100.0;
            optimizer.Step(&parameter, &gradient);
            CHECK(std::fabs(parameter + 0.1) < 1.0e-9);
        }
        // 长度不匹配/空指针安全返回。
        {
            GradientOptimizer optimizer(3);
            Float64 value = 0.0;
            optimizer.Step(&value, nullptr);
            CHECK(optimizer.StepCount() == 0u);
        }
    }

    CHECK_SECTION("ML322 / 字节级 BPE");
    {
        const std::vector<std::vector<UInt32>> corpus = {
            {'a', 'b'}, {'a', 'b'}, {'a', 'b'}};
        const BytePairEncoder encoder = BytePairEncoder::Train(corpus, 1);
        CHECK(encoder.MergeCount() == 1u);
        CHECK(encoder.VocabularySize() == 257u);
        const std::vector<UInt32> encoded = encoder.Encode(StringView("ab"));
        CHECK(encoded.size() == 1u && encoded[0] == 256u);
        CHECK(encoder.Decode(encoded) == StringView("ab"));

        // 两轮合并：ab -> 256，256256 -> 257。
        const std::vector<std::vector<UInt32>> repeated = {
            {'a', 'b', 'a', 'b'}, {'a', 'b', 'a', 'b'}};
        const BytePairEncoder twice = BytePairEncoder::Train(repeated, 2);
        CHECK(twice.MergeCount() == 2u);
        const std::vector<UInt32> four = twice.Encode(StringView("abab"));
        CHECK(four.size() == 1u && four[0] == 257u);
        CHECK(twice.Decode(four) == StringView("abab"));

        // 0 合并 = 恒等编码。
        const BytePairEncoder identity = BytePairEncoder::Train(corpus, 0);
        const std::vector<UInt32> untouched = identity.Encode(StringView("abc"));
        CHECK(untouched.size() == 3u);
        CHECK(untouched[0] == static_cast<UInt32>('a'));
        CHECK(identity.Decode(untouched) == StringView("abc"));

        // 空语料、空输入、未知 ID。
        const BytePairEncoder empty = BytePairEncoder::Train({}, 4);
        CHECK(empty.MergeCount() == 0u);
        CHECK(empty.Encode(StringView("")).empty());
        const std::vector<UInt32> unknown = {999};
        CHECK(empty.Decode(unknown).IsEmpty());

        // 频数相同的 tie：ab 与 ba 各一次，按字典序选 ab。
        const std::vector<std::vector<UInt32>> tie = {{'a', 'b'}, {'b', 'a'}};
        const BytePairEncoder tieEncoder = BytePairEncoder::Train(tie, 1);
        const std::vector<UInt32> mergedAb = tieEncoder.Encode(StringView("ab"));
        const std::vector<UInt32> mergedBa = tieEncoder.Encode(StringView("ba"));
        CHECK(mergedAb.size() == 1u && mergedAb[0] == 256u);
        CHECK(mergedBa.size() == 2u);

        // UTF-8 字节往返（中文 3 字节）。
        const String text("中文");
        const std::vector<UInt32> textTokens = twice.Encode(text);
        CHECK(twice.Decode(textTokens) == text);
    }

    CHECK_SECTION("ML322 / token 采样");
    {
        const Float64 logits[] = {1.0, 3.0, 2.0};
        TokenSampler sampler(42);
        TokenSamplingOptions greedy;
        greedy.Temperature = 0.0;
        CHECK(sampler.Sample(logits, 3, greedy) == 1u);

        TokenSamplingOptions topOne;
        topOne.TopK = 1;
        bool alwaysBest = true;
        for (int i = 0; i < 100; ++i)
        {
            if (sampler.Sample(logits, 3, topOne) != 1u) { alwaysBest = false; }
        }
        CHECK(alwaysBest);

        TokenSamplingOptions nucleus;
        nucleus.TopP = 0.5;
        const Float64 sharp[] = {10.0, 0.0};
        bool alwaysSharp = true;
        for (int i = 0; i < 100; ++i)
        {
            if (sampler.Sample(sharp, 2, nucleus) != 0u) { alwaysSharp = false; }
        }
        CHECK(alwaysSharp);

        // 相同种子复现。
        TokenSampler first(123);
        TokenSampler second(123);
        TokenSamplingOptions randomOptions;
        bool reproducible = true;
        for (int i = 0; i < 100; ++i)
        {
            if (first.Sample(logits, 3, randomOptions)
                != second.Sample(logits, 3, randomOptions))
            {
                reproducible = false;
            }
        }
        CHECK(reproducible);

        // top-k=2 不得采到最低 logit 的下标 0。
        TokenSamplingOptions topTwo;
        topTwo.TopK = 2;
        bool withinTopK = true;
        for (int i = 0; i < 300; ++i)
        {
            const UInt32 token = sampler.Sample(logits, 3, topTwo);
            if (token == 0u) { withinTopK = false; }
        }
        CHECK(withinTopK);

        CHECK(sampler.Sample(nullptr, 0, randomOptions) == 0u);
        const Float64 only = 5.0;
        CHECK(sampler.Sample(&only, 1, randomOptions) == 0u);
    }
}
