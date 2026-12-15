// ============================================================================
//  第 125 轮：字素簇级相似度补全（Jaro / Jaro-Winkler / Dice）
//  簇 = UAX #29 用户感知字符（emoji ZWJ 组合 / NFD 组合序列 / 旗标对）。
//  期望值全部手工推导；纯 ASCII 输入与字节版逐值对拍（三层一致性回归锁），
//  多字节输入的期望值按簇结构手算（窗口、匹配数、换位数都可逐步复核）。
// ============================================================================
#include "../ASL/Text/StringSimilarity.h"

namespace Round125Detail
{
    /// <summary>家庭 emoji 的便捷复用（各测试共用同一字面量）；需先于各测试定义。</summary>
    inline StringView family()
    {
        return StringView("👨‍👩‍👧‍👦");
    }

    // ------------------------------------------------------------------
    //  LevenshteinGraphemes：与码点级的对照 + 重构回归锁
    // ------------------------------------------------------------------

    inline void TestGraphemeLevenshtein()
    {
        // 👨‍👩‍👧‍👦 = U+1F468 ZWJ U+1F469 ZWJ U+1F467 ZWJ U+1F466：
        // 7 个码点，按 UAX #29 切成 1 个簇
        const StringView family = "👨‍👩‍👧‍👦";
        const StringView person = "👦";
        const StringView twoFamilies = "👨‍👩‍👧‍👦👨‍👩‍👧‍👦";

        CHECK(Text::GraphemeClusters::Count(family.Data(), family.Length()) == 1);
        CHECK(Text::GraphemeClusters::Count(twoFamilies.Data(), twoFamilies.Length()) == 2);

        // 簇级：家庭 vs 单人是"差一个字符"；码点级要删 6 个码点
        CHECK(Text::StringSimilarity::LevenshteinGraphemes(family, person) == 1);
        CHECK(Text::StringSimilarity::LevenshteinCodepoints(family, person) == 6);
        // 两个家庭 vs 一个家庭：簇级差 1；码点级差 7
        CHECK(Text::StringSimilarity::LevenshteinGraphemes(twoFamilies, family) == 1);
        CHECK(Text::StringSimilarity::LevenshteinCodepoints(twoFamilies, family) == 7);

        // 重构回归锁（原 lambda 抽成 GraphemeElementIds 共享助手）：
        // kitten/sitting 与字节版一致，且跨串共享 id 表的语义未破坏
        CHECK(Text::StringSimilarity::LevenshteinGraphemes(StringView("kitten"),
                                                           StringView("sitting")) == 3);
        CHECK(Text::StringSimilarity::LevenshteinGraphemes(StringView("kitten"),
                                                           StringView("sitting")) ==
              Text::StringSimilarity::Levenshtein(StringView("kitten"), StringView("sitting")));
        CHECK(Text::StringSimilarity::LevenshteinGraphemes(StringView("flaw"),
                                                           StringView("lawn")) == 2);
    }

    // ------------------------------------------------------------------
    //  JaroGraphemes：簇做元素的匹配窗口语义
    // ------------------------------------------------------------------

    inline void TestGraphemeJaro()
    {
        const StringView family = "👨‍👩‍👧‍👦";
        const StringView man = "👨";
        const StringView twoFamilies = "👨‍👩‍👧‍👦👨‍👩‍👧‍👦";

        // 完全相同 → 1；完全不同（1 簇 vs 1 簇，无公共簇）→ 0
        CHECK(std::abs(Text::StringSimilarity::JaroGraphemes(family, family) - 1.0) < 1e-12);
        CHECK(Text::StringSimilarity::JaroGraphemes(family, man) == 0.0);

        // 2 簇 vs 1 簇：窗口 = max(2,1)/2 - 1 = 0，仅位置 0 匹配 →
        // (1/2 + 1/1 + 1/1)/3 = 5/6
        CHECK(std::abs(Text::StringSimilarity::JaroGraphemes(twoFamilies, family) -
                       5.0 / 6.0) < 1e-12);

        // 空串语义与码点版一致：两串都空 → 1；仅一侧空 → 0
        CHECK(std::abs(Text::StringSimilarity::JaroGraphemes(StringView(""), StringView("")) -
                       1.0) < 1e-12);
        CHECK(Text::StringSimilarity::JaroGraphemes(StringView(""), family) == 0.0);

        // ASCII 三层一致性（回归锁）：簇数 == 码点数 == 字节数
        CHECK(std::abs(Text::StringSimilarity::JaroGraphemes(StringView("DIXON"),
                                                             StringView("DICKSONX")) -
                       Text::StringSimilarity::Jaro(StringView("DIXON"),
                                                    StringView("DICKSONX"))) < 1e-12);
        CHECK(std::abs(Text::StringSimilarity::JaroGraphemes(StringView("DIXON"),
                                                             StringView("DICKSONX")) -
                       0.7666666666666667) < 1e-12);
        CHECK(std::abs(Text::StringSimilarity::JaroGraphemes(StringView("MARTHA"),
                                                             StringView("MARHTA")) -
                       0.9444444444444444) < 1e-12);
    }

    // ------------------------------------------------------------------
    //  JaroWinklerGraphemes：前缀奖励按簇计数
    // ------------------------------------------------------------------

    inline void TestGraphemeWinkler()
    {
        // A = [👨‍👩‍👧‍👦, a, b]，B = [👨‍👩‍👧‍👦, a, c]：
        // 窗口 0 → 匹配 2、换位 0 → Jaro = (2/3 + 2/3 + 1)/3 = 7/9 > 0.7；
        // 共同簇前缀 = 2 → 加成 = 7/9 + 2·0.1·(2/9) = 37/45
        const StringView endsB = "👨‍👩‍👧‍👦ab";
        const StringView endsC = "👨‍👩‍👧‍👦ac";
        CHECK(std::abs(Text::StringSimilarity::JaroWinklerGraphemes(endsB, endsC) -
                       37.0 / 45.0) < 1e-12);

        // ASCII 三层一致性（回归锁）：Winkler 门槛/上限/系数同字节版
        CHECK(std::abs(Text::StringSimilarity::JaroWinklerGraphemes(StringView("DIXON"),
                                                                    StringView("DICKSONX")) -
                       Text::StringSimilarity::JaroWinkler(StringView("DIXON"),
                                                           StringView("DICKSONX"))) < 1e-12);
        CHECK(std::abs(Text::StringSimilarity::JaroWinklerGraphemes(StringView("DIXON"),
                                                                    StringView("DICKSONX")) -
                       0.8133333333333334) < 1e-12);
        CHECK(std::abs(Text::StringSimilarity::JaroWinklerGraphemes(StringView("MARTHA"),
                                                                    StringView("MARHTA")) -
                       0.9611111111111111) < 1e-12);
    }

    // ------------------------------------------------------------------
    //  DiceCoefficientGraphemes：gram 按簇切，ZWJ 组合不从中间拆开
    // ------------------------------------------------------------------

    inline void TestGraphemeDice()
    {
        // "你好世界"(4 簇) vs "你好"(2 簇)，二元 gram：
        // gramsA = {你好, 好世, 世界}(3)、gramsB = {你好}(1)、交集 1 → 2·1/4 = 0.5
        CHECK(std::abs(Text::StringSimilarity::DiceCoefficientGraphemes(StringView("你好世界"),
                                                                        StringView("你好")) -
                       0.5) < 1e-12);

        // ZWJ 组合不可拆：[👨‍👩‍👧‍👦,a,b] 的 gram = {👨‍👩‍👧‍👦|a, a|b}，
        // [👨‍👩‍👧‍👦,b] 的 gram = {👨‍👩‍👧‍👦|b} → 无交集 → 0
        const StringView withAb = "👨‍👩‍👧‍👦ab";
        const StringView withB = "👨‍👩‍👧‍👦b";
        CHECK(Text::StringSimilarity::DiceCoefficientGraphemes(withAb, withB) == 0.0);

        // ASCII 三层一致性（回归锁）
        CHECK(std::abs(Text::StringSimilarity::DiceCoefficientGraphemes(StringView("abcdef"),
                                                                        StringView("abcxyz")) -
                       0.4) < 1e-12);
        CHECK(std::abs(Text::StringSimilarity::DiceCoefficientGraphemes(StringView("abcdef"),
                                                                        StringView("abcxyz")) -
                       Text::StringSimilarity::DiceCoefficient(StringView("abcdef"),
                                                               StringView("abcxyz"))) < 1e-12);
        CHECK(std::abs(Text::StringSimilarity::DiceCoefficientGraphemes(StringView("night"),
                                                                        StringView("nacht")) -
                       0.25) < 1e-12);

        // 退化：任一侧长度 < gramSize → 无 gram 可比，退化为"是否完全相同"
        CHECK(Text::StringSimilarity::DiceCoefficientGraphemes(StringView("a"),
                                                               StringView("a")) == 1.0);
        CHECK(Text::StringSimilarity::DiceCoefficientGraphemes(StringView("a"),
                                                               StringView("b")) == 0.0);
        CHECK(Text::StringSimilarity::DiceCoefficientGraphemes(family(), family(), 2) == 1.0);

        // gramSize=0 → 抛参数异常（与码点版同一约定）
        bool threw = false;
        try
        {
            (void)Text::StringSimilarity::DiceCoefficientGraphemes(StringView("a"),
                                                                   StringView("b"), 0);
        }
        catch (const std::exception&)
        {
            threw = true;
        }
        CHECK(threw);
    }

    // ------------------------------------------------------------------
    //  NFC/NFD：簇级下 é 与 e+◌́ 是**不同**簇（库不做归一化）
    // ------------------------------------------------------------------

    inline void TestGraphemeNfd()
    {
        // "café"（NFC）= c,a,f,é 四簇；"cafe\xCC\x81"（NFD）= c,a,f,(e+◌́) 四簇。
        // 前 3 簇相同、第 4 簇不同（码点序列不同）→ Jaro = (3/4+3/4+3/3)/3 = 5/6；
        // 一元 gram Dice = 2·3/8 = 0.75。需要"视为相同"的语义请先做 Unicode
        // 归一化（本库不提供，见 Text 门类说明）。
        const StringView nfc = "café";
        const StringView nfd = "cafe\xCC\x81";
        CHECK(Text::GraphemeClusters::Count(nfc.Data(), nfc.Length()) == 4);
        CHECK(Text::GraphemeClusters::Count(nfd.Data(), nfd.Length()) == 4);
        CHECK(std::abs(Text::StringSimilarity::JaroGraphemes(nfc, nfd) - 5.0 / 6.0) < 1e-12);
        CHECK(std::abs(Text::StringSimilarity::DiceCoefficientGraphemes(nfc, nfd, 1) -
                       0.75) < 1e-12);
        // Levenshtein 簇级 = 1（第 62 轮已断言，这里作为新入口的回归锁）
        CHECK(Text::StringSimilarity::LevenshteinGraphemes(nfc, nfd) == 1);
        // 对照：码点级距离是 2（é 替换成 e 再插入 U+0301，两次编辑）；
        // 簇级为 1 才体现 UAX #29 把 e+◌́ 视作一个用户感知字符的价值。
        CHECK(Text::StringSimilarity::LevenshteinCodepoints(nfc, nfd) == 2);
    }

}

/// <summary>
/// 第 125 轮测试入口：字素簇级 Jaro / Jaro-Winkler / Dice 变体，
/// 与既有 LevenshteinGraphemes（第 62 轮）凑齐四件套。
/// </summary>
inline void TestRound125()
{
    Round125Detail::TestGraphemeLevenshtein();
    Round125Detail::TestGraphemeJaro();
    Round125Detail::TestGraphemeWinkler();
    Round125Detail::TestGraphemeDice();
    Round125Detail::TestGraphemeNfd();
}
