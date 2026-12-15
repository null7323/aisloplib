// ============================================================================
//  第 571 批：序列算法（最大子段和 / 编辑脚本 / 最短公共超序列 /
//  最长回文子序列 / 最长双调子序列 / 最小覆盖窗口）
// ============================================================================
#include "../ASL/Algorithms/SequenceAlgorithms.h"

static void TestRound571()
{
    using namespace ASL;
    using namespace ASL::Algorithms;

    CHECK_SECTION("本体571 / 最大子段和");
    {
        const Int32 values[] = {-2, 1, -3, 4, -1, 2, 1, -5, 4};
        const MaximumSubarrayResult result =
            SequenceAlgorithms::MaximumSubarray(values, 9);
        CHECK(result.Found);
        CHECK(result.Sum == 6);
        CHECK(result.Start == 3);
        CHECK(result.End == 6);

        const Int32 negatives[] = {-5, -2, -9};
        const MaximumSubarrayResult single =
            SequenceAlgorithms::MaximumSubarray(negatives, 3);
        CHECK(single.Found);
        CHECK(single.Sum == -2);
        CHECK(single.Start == 1 && single.End == 1);

        const MaximumSubarrayResult empty =
            SequenceAlgorithms::MaximumSubarray(static_cast<const Int32*>(nullptr), 0);
        CHECK(!empty.Found);
        CHECK(empty.Sum == 0);

        Collections::List<Int32> list;
        list.PushBack(3);
        list.PushBack(-1);
        list.PushBack(2);
        const MaximumSubarrayResult listResult =
            SequenceAlgorithms::MaximumSubarray(list);
        CHECK(listResult.Found && listResult.Sum == 4);
        CHECK(listResult.Start == 0 && listResult.End == 2);
    }

    CHECK_SECTION("本体571 / 编辑脚本");
    {
        const Collections::List<EditStep> simple =
            SequenceAlgorithms::Diff(StringView("ABC"), StringView("AC"));
        CHECK(simple.Count() == 3);
        if (simple.Count() == 3)
        {
            CHECK(simple[0].Operation == EditStep::Kind::Keep);
            CHECK(simple[1].Operation == EditStep::Kind::Delete);
            CHECK(simple[1].Value == 'B');
            CHECK(simple[2].Operation == EditStep::Kind::Keep);
        }

        const Collections::List<EditStep> inserts =
            SequenceAlgorithms::Diff(StringView(), StringView("AB"));
        CHECK(inserts.Count() == 2);
        if (inserts.Count() == 2)
        {
            CHECK(inserts[0].Operation == EditStep::Kind::Insert);
            CHECK(inserts[1].Value == 'B');
        }

        const Collections::List<EditStep> deletes =
            SequenceAlgorithms::Diff(StringView("XY"), StringView());
        CHECK(deletes.Count() == 2);
        if (deletes.Count() == 2)
        {
            CHECK(deletes[0].Operation == EditStep::Kind::Delete);
            CHECK(deletes[1].Value == 'Y');
        }

        const StringView left("kitten");
        const StringView right("sitting");
        const Collections::List<EditStep> steps =
            SequenceAlgorithms::Diff(left, right);
        String rebuilt;
        SizeType leftIndex = 0;
        for (SizeType index = 0; index < steps.Count(); ++index)
        {
            const EditStep& step = steps[index];
            if (step.Operation == EditStep::Kind::Keep)
            {
                CHECK(step.Value == left[leftIndex]);
                rebuilt.PushBack(step.Value);
                ++leftIndex;
            }
            else if (step.Operation == EditStep::Kind::Delete)
            {
                ++leftIndex;
            }
            else
            {
                rebuilt.PushBack(step.Value);
            }
        }
        CHECK(leftIndex == left.Length());
        CHECK(rebuilt == String(right));
    }

    CHECK_SECTION("本体571 / 最短公共超序列");
    {
        const String scs = SequenceAlgorithms::ShortestCommonSupersequence(
            StringView("AGGTAB"), StringView("GXTXAYB"));
        CHECK(scs.Length() == 9);
        CHECK(scs == String("AGGXTXAYB"));
        CHECK(SequenceAlgorithms::ShortestCommonSupersequence(
                  StringView(), StringView("ABC")) == String("ABC"));
        CHECK(SequenceAlgorithms::ShortestCommonSupersequence(
                  StringView("ABC"), StringView()) == String("ABC"));
        CHECK(SequenceAlgorithms::ShortestCommonSupersequence(
                  StringView("A"), StringView("A")) == String("A"));
    }

    CHECK_SECTION("本体571 / 最长回文子序列");
    {
        CHECK(SequenceAlgorithms::LongestPalindromicSubsequenceLength(
                  StringView("bbbab")) == 4);
        CHECK(SequenceAlgorithms::LongestPalindromicSubsequenceLength(
                  StringView("cbbd")) == 2);
        CHECK(SequenceAlgorithms::LongestPalindromicSubsequenceLength(
                  StringView()) == 0);
        const String first = SequenceAlgorithms::LongestPalindromicSubsequence(
            StringView("bbbab"));
        CHECK(first.Length() == 4);
        CHECK(first.Reverse() == first);
        const String second = SequenceAlgorithms::LongestPalindromicSubsequence(
            StringView("cbbd"));
        CHECK(second.Length() == 2);
        CHECK(second.Reverse() == second);
        CHECK(SequenceAlgorithms::LongestPalindromicSubsequence(
                  StringView()).IsEmpty());
    }

    CHECK_SECTION("本体571 / 最长双调子序列");
    {
        const Int32 values[] = {1, 11, 2, 10, 4, 5, 2, 1};
        CHECK(SequenceAlgorithms::LongestBitonicSubsequenceLength(values, 8) == 6);
        const Int32 increasing[] = {1, 2, 3, 4};
        CHECK(SequenceAlgorithms::LongestBitonicSubsequenceLength(increasing, 4) == 4);
        const Int32 decreasing[] = {4, 3, 2, 1};
        CHECK(SequenceAlgorithms::LongestBitonicSubsequenceLength(decreasing, 4) == 4);
        CHECK(SequenceAlgorithms::LongestBitonicSubsequenceLength(
                  static_cast<const Int32*>(nullptr), 0) == 0);
        Collections::List<Int32> list;
        list.PushBack(1);
        list.PushBack(3);
        list.PushBack(2);
        CHECK(SequenceAlgorithms::LongestBitonicSubsequenceLength(list) == 3);
    }

    CHECK_SECTION("本体571 / 最小覆盖窗口");
    {
        const WindowResult result = SequenceAlgorithms::MinimumWindowSubstring(
            StringView("ADOBECODEBANC"), StringView("ABC"));
        CHECK(result.Found);
        CHECK(result.Start == 9);
        CHECK(result.Length == 4);

        const WindowResult repeated = SequenceAlgorithms::MinimumWindowSubstring(
            StringView("aa"), StringView("aa"));
        CHECK(repeated.Found);
        CHECK(repeated.Start == 0 && repeated.Length == 2);

        const WindowResult missing = SequenceAlgorithms::MinimumWindowSubstring(
            StringView("a"), StringView("aa"));
        CHECK(!missing.Found);

        const WindowResult emptyRequired =
            SequenceAlgorithms::MinimumWindowSubstring(StringView("abc"), StringView());
        CHECK(emptyRequired.Found);
        CHECK(emptyRequired.Length == 0);

        const WindowResult emptySource =
            SequenceAlgorithms::MinimumWindowSubstring(StringView(), StringView("a"));
        CHECK(!emptySource.Found);
    }
}
