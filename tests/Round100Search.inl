// ============================================================================
//  第 100 轮：近似查找与语音编码
// ============================================================================
void TestRound100Search()
{
    using namespace ::ASL;

    // 1) 近似字符串查找
    {
        CHECK_SECTION("算法100 / 近似查找");

        String error;
        Collections::List<Algorithms::ApproximateMatch> hits;
        CHECK(Algorithms::ApproximateSearch::FindAll(String("the quick brown fox"),
                                                     String("quick"), 0, hits, error) == 1);
        CHECK(hits[0].End == 8 && hits[0].Distance == 0);

        // 换位需要两次编辑（删除 + 插入），k=1 不应命中，k=2 才命中
        CHECK(Algorithms::ApproximateSearch::FindAll(String("qucik"), String("quick"), 1, hits, error) == 0);
        CHECK(Algorithms::ApproximateSearch::FindAll(String("qucik"), String("quick"), 2, hits, error) > 0);
        CHECK(hits[0].Distance == 2);

        Algorithms::ApproximateMatch best;
        CHECK(Algorithms::ApproximateSearch::FindBest(String("helo helloo hello"),
                                                      String("hello"), 2, best, error));
        CHECK(best.Distance == 0);
        CHECK(best.End == 9);

        // 与经典 Levenshtein 逐位置对照（semi-global 语义）
        const String text = String("ababacaba");
        const String pattern = String("aba");
        CHECK(Algorithms::ApproximateSearch::FindAll(text, pattern, 1, hits, error) > 0);
        for (SizeType i = 0; i < hits.Count(); ++i)
        {
            SizeType minimum = static_cast<SizeType>(-1);
            const SizeType firstWindow = (hits[i].End + 1 > 4) ? (hits[i].End + 1 - 4) : 0;
            for (SizeType begin = firstWindow; begin <= hits[i].End; ++begin)
            {
                const SizeType distance = Text::StringSimilarity::Levenshtein(
                    text.SubView(begin, hits[i].End - begin + 1), pattern.SubView(0));
                if (distance < minimum)
                {
                    minimum = distance;
                }
            }
            CHECK(minimum == hits[i].Distance);
            CHECK(minimum <= 1);
        }

        CHECK(!Algorithms::ApproximateSearch::FindAll(String("abc"), String(), 1, hits, error));
        CHECK(!error.IsEmpty());
        CHECK(Algorithms::ApproximateSearch::FindAll(String("abc"), String("abcd"), 0, hits, error) == 0);
    }

    // 2) 语音编码
    {
        CHECK_SECTION("文本100 / Soundex 与 Metaphone");

        // Wikipedia 的经典 Soundex 参考向量
        CHECK(Text::PhoneticCodes::Soundex(String("Robert")) == String("R163"));
        CHECK(Text::PhoneticCodes::Soundex(String("Rupert")) == String("R163"));
        CHECK(Text::PhoneticCodes::Soundex(String("Rubin")) == String("R150"));
        CHECK(Text::PhoneticCodes::Soundex(String("Ashcraft")) == String("A261"));
        CHECK(Text::PhoneticCodes::Soundex(String("Tymczak")) == String("T522"));
        CHECK(Text::PhoneticCodes::Soundex(String("Pfister")) == String("P236"));
        CHECK(Text::PhoneticCodes::Soundex(String("Euler")) == String("E460"));
        CHECK(Text::PhoneticCodes::Soundex(String("Gauss")) == String("G200"));
        CHECK(Text::PhoneticCodes::Soundex(String("Hilbert")) == String("H416"));
        CHECK(Text::PhoneticCodes::Soundex(String("Knuth")) == String("K530"));
        CHECK(Text::PhoneticCodes::Soundex(String("Lloyd")) == String("L300"));
        CHECK(Text::PhoneticCodes::Soundex(String("Lukasiewicz")) == String("L222"));
        CHECK(Text::PhoneticCodes::SoundexEquals(String("Robert"), String("Rupert")));
        CHECK(!Text::PhoneticCodes::SoundexEquals(String("Robert"), String("Rubin")));

        CHECK(Text::PhoneticCodes::Metaphone(String("ship")) == String("XP"));
        CHECK(Text::PhoneticCodes::Metaphone(String("chip")) == String("XP"));
        CHECK(Text::PhoneticCodes::Metaphone(String("phone")) == String("FN"));
        CHECK(Text::PhoneticCodes::Metaphone(String("thank")) == String("0NK"));
        CHECK(Text::PhoneticCodes::Metaphone(String("knight")) == String("NT"));
        CHECK(Text::PhoneticCodes::Metaphone(String("cat")) == String("KT"));
        CHECK(Text::PhoneticCodes::Metaphone(String("city")) == String("ST"));
        CHECK(Text::PhoneticCodes::Metaphone(String("dodge")) == String("TJ"));
        CHECK(Text::PhoneticCodes::Metaphone(String("xray")) == String("KSR"));
        CHECK(Text::PhoneticCodes::MetaphoneEquals(String("ship"), String("chip")));
        CHECK(Text::PhoneticCodes::MetaphoneEquals(String("phone"), String("fone")));
        CHECK(Text::PhoneticCodes::Metaphone(String("abcd"), 2) == String("AP"));
        CHECK(Text::PhoneticCodes::Soundex(String()).IsEmpty());
        CHECK(Text::PhoneticCodes::Metaphone(String()).IsEmpty());
    }
}
