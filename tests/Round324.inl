// ============================================================================
//  第 324 批：损失函数 / WordPiece 分词 / 学习率调度（3 文件 / 12 能力）
//  oracle：tools/round324*.py
// ============================================================================
#include "../ASL/MachineLearning/LossFunctions.h"
#include "../ASL/MachineLearning/WordPieceTokenizer.h"
#include "../ASL/MachineLearning/LearningRateSchedulers.h"

#include <cmath>

void TestRound324()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::MachineLearning;

    CHECK_SECTION("本体324 / 损失函数与梯度");
    for (const auto& c : Lf324Cases)
    {
        const auto kind = static_cast<LossKind>(c.kind);
        const SizeType count = static_cast<SizeType>(c.count);
        CHECK(std::fabs(LossFunctions::Evaluate(kind, c.prediction, c.target, count,
                                                c.delta, c.eps) - c.loss) < 1e-6);
        Float64 gradient[8] = {};
        LossFunctions::Gradient(kind, c.prediction, c.target, gradient, count,
                                c.delta, c.eps);
        for (SizeType i = 0; i < count; ++i)
        {
            CHECK(std::fabs(gradient[i] - c.gradient[i]) < 1e-6);
        }
    }
    for (const auto& c : Ce324Cases)
    {
        Float64 gradient[16] = {};
        SizeType labels[4] = {static_cast<SizeType>(c.labels[0]),
                              static_cast<SizeType>(c.labels[1]), 0, 0};
        CHECK(std::fabs(LossFunctions::CrossEntropyFromLogits(
                  c.logits, labels, gradient, static_cast<SizeType>(c.samples),
                  static_cast<SizeType>(c.classes)) - c.loss) < 1e-6);
        for (int i = 0; i < c.samples * c.classes; ++i)
        {
            CHECK(std::fabs(gradient[i] - c.gradient[i]) < 1e-6);
        }
    }

    CHECK_SECTION("本体324 / WordPiece 分词对拍");
    for (const auto& c : Wp324Cases)
    {
        Collections::List<U8String> pieces;
        for (int i = 0; i < c.pieceCount; ++i) { pieces.PushBack(U8String(c.pieces[i])); }
        Collections::Dictionary<U8String, UInt32> vocabulary;
        CHECK(WordPieceTokenizer::BuildVocabulary(pieces, vocabulary));
        Collections::List<UInt32> ids;
        CHECK(WordPieceTokenizer::Encode(U8StringView(c.word), vocabulary, ids));
        CHECK(static_cast<int>(ids.Count()) == c.idCount);
        for (int i = 0; i < c.idCount; ++i) { CHECK(ids[i] == static_cast<UInt32>(c.ids[i])); }
        U8String decoded;
        CHECK(WordPieceTokenizer::Decode(ids, pieces, decoded));
    }

    CHECK_SECTION("本体324 / 学习率调度对拍");
    for (const auto& c : Lr324Cases)
    {
        CHECK(std::fabs(LearningRateSchedulers::Get(
                  static_cast<ScheduleKind>(c.kind), c.step, c.base, c.minRate,
                  c.stepSize, c.gamma, c.warmup) - c.rate) < 1e-8);
    }

    CHECK_SECTION("本体324 / 空输入与边界");
    {
        Float64 gradient[2] = {9, 9};
        CHECK(LossFunctions::Evaluate(LossKind::MeanSquaredError, nullptr, gradient, 2) == 0.0);
        LossFunctions::Gradient(LossKind::Huber, nullptr, gradient, gradient, 2);
        const Float64 prediction[2] = {1.0, 2.0};
        const Float64 target[2] = {1.0, 2.0};
        CHECK(std::fabs(LossFunctions::Evaluate(LossKind::MeanSquaredError,
                                                 prediction, target, 2)) < 1e-12);
        CHECK(std::fabs(LossFunctions::CrossEntropyFromLogits(nullptr, nullptr,
                                                                nullptr, 0, 3)) < 1e-12);
        CHECK(WordPieceTokenizer::UnknownId == 0);

        Collections::List<U8String> pieces;
        Collections::Dictionary<U8String, UInt32> vocabulary;
        CHECK(!WordPieceTokenizer::BuildVocabulary(pieces, vocabulary));
        pieces.PushBack(U8String("a"));
        CHECK(!WordPieceTokenizer::BuildVocabulary(pieces, vocabulary));  // 缺 [UNK]
        CHECK(LearningRateSchedulers::Get(ScheduleKind::Constant, 999, 0.1,
                                           0.0, 0, 0.0, 0) == 0.1);
    }
}
