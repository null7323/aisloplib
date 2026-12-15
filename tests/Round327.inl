// ============================================================================
//  第 327 批：抽象开销优化（异构查表 / 零分配推理）
//  新增 API 的正确性验证；性能数据见 PROGRESS.md 的基准表。
// ============================================================================
#include "../ASL/MachineLearning/NeuralNetwork.h"
#include "../ASL/MachineLearning/MlDataView.h"

#include <cmath>

void TestRound327()
{
    using namespace ::ASL;
    using namespace ::ASL::MachineLearning;

    CHECK_SECTION("本体327 / Dictionary 与 HashSet 的异构查找");
    {
        Collections::Dictionary<U8String, UInt32> dictionary;
        dictionary.Insert(U8String("alpha"), 1);
        dictionary.Insert(U8String("beta"), 2);

        // 视图键：与字符串键结果一致
        const UInt32* byView = dictionary.TryGetValue(U8StringView("alpha"));
        CHECK(byView != nullptr && *byView == 1);
        const U8String alpha("alpha");
        const UInt32* byString = dictionary.TryGetValue(alpha);
        CHECK(byString != nullptr && *byString == *byView);

        // 字面量键
        const UInt32* byLiteral = dictionary.TryGetValue("beta");
        CHECK(byLiteral != nullptr && *byLiteral == 2);

        // 不存在的键
        CHECK(dictionary.TryGetValue(U8StringView("gamma")) == nullptr);
        CHECK(!dictionary.Contains(U8StringView("gamma")));
        CHECK(dictionary.Contains(U8StringView("beta")));
        CHECK(dictionary.Contains("alpha"));

        // const 对象同样支持
        const Collections::Dictionary<U8String, UInt32>& constDictionary = dictionary;
        const UInt32* constView = constDictionary.TryGetValue(U8StringView("beta"));
        CHECK(constView != nullptr && *constView == 2);

        Collections::HashSet<U8String> set;
        set.Insert(U8String("alpha"));
        CHECK(set.Contains(U8StringView("alpha")));
        CHECK(set.Contains("alpha"));
        CHECK(!set.Contains(U8StringView("omega")));
    }

    CHECK_SECTION("本体327 / NeuralNetwork 零分配推理");
    {
        MlDataView data;
        UInt32 seed = 2024u;
        for (UInt32 i = 0; i < 200; ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            const Float64 a = static_cast<Float64>(seed % 1000) / 1000.0;
            seed = seed * 1664525u + 1013904223u;
            const Float64 b = static_cast<Float64>(seed % 1000) / 1000.0;
            MlDataView::Row row;
            for (int k = 0; k < 8; ++k) { row.Add(a * (k + 1) * 0.1 + b); }
            data.Add(row, (a + b > 1.0) ? 1.0 : 0.0);
        }
        NeuralNetworkOptions options;
        options.HiddenLayers.PushBack(16);
        options.Task = NeuralTaskKind::Classification;
        options.ClassCount = 2;
        options.Epochs = 2;
        options.BatchSize = 32;
        NeuralNetworkModel model;
        model.Fit(data, MlDataView(), options);
        CHECK(model.IsFitted());

        const auto& row = data.Features(0);
        const Collections::List<Float64> reference = model.Predict(row);
        const SizeType scratchFloats = model.RequiredScratch();
        CHECK(scratchFloats > 0);

        Float64 output[16] = {};
        Float64 scratch[64] = {};
        CHECK(model.PredictInto(row, output, 16, scratch, 64));
        for (SizeType i = 0; i < reference.Count(); ++i)
        {
            CHECK(std::fabs(output[i] - reference[i]) < 1e-12);
        }

        // 容量不足 / 空指针 → false 且不写输出
        Float64 small[1] = {7.0};
        CHECK(!model.PredictInto(row, small, 1, scratch, 64));
        CHECK(small[0] == 7.0);
        CHECK(!model.PredictInto(row, nullptr, 16, scratch, 64));
        CHECK(!model.PredictInto(row, output, 16, scratch, 2));

        // PredictLabel 与 Predict 的 argmax 一致
        const Float64 label = model.PredictLabel(row);
        SizeType best = 0;
        for (SizeType i = 1; i < reference.Count(); ++i)
        {
            if (reference[i] > reference[best]) { best = i; }
        }
        CHECK(label == static_cast<Float64>(best));
    }
}
