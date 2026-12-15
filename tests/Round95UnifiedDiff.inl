#pragma once

#include "../ASL/Text/UnifiedDiff.h"

#include <charconv>
#include <system_error>

/// <summary>确保 UnifiedDiff 共享 Myers O(ND) 引擎并维持拥有型回应用法。</summary>
void TestRound95UnifiedDiff()
{
    using ::ASL::Collections::List;
    using ::ASL::String;
    using ::ASL::Text::DiffHunk;
    using ::ASL::Text::UnifiedDiff;

    CHECK_SECTION("Round95 / UnifiedDiff shared Myers engine");
    List<String> oldLines;
    List<String> newLines;
    for (int index = 0; index < 4096; ++index)
    {
        char number[16];
        const auto formatted = std::to_chars(number, number + sizeof(number), index);
        CHECK(formatted.ec == std::errc());
        String line("line-");
        line.Append(number, static_cast<::ASL::SizeType>(formatted.ptr - number));
        oldLines.PushBack(line);
        if (index == 1024)
        {
            newLines.PushBack(line);
            newLines.PushBack(String("inserted"));
        }
        else if (index == 3072)
        {
            // Replace a single line; Myers represents it as one delete plus one insert.
            newLines.PushBack(String("replacement"));
        }
        else
        {
            newLines.PushBack(line);
        }
    }

    const List<DiffHunk> hunks = UnifiedDiff::Create(oldLines, newLines, 2);
    CHECK(hunks.Count() == 2);
    List<String> applied;
    CHECK(UnifiedDiff::Apply(oldLines, hunks, applied));
    CHECK(applied.Count() == newLines.Count());
    bool equal = applied.Count() == newLines.Count();
    for (::ASL::SizeType index = 0; equal && index < applied.Count(); ++index)
    {
        equal = applied[index] == newLines[index];
    }
    CHECK(equal);
    const String patch = UnifiedDiff::ToText(hunks);
    CHECK(patch.IndexOf(::ASL::StringView("+inserted")) < patch.Length());
    CHECK(patch.IndexOf(::ASL::StringView("-line-3072")) < patch.Length());
    CHECK(patch.IndexOf(::ASL::StringView("+replacement")) < patch.Length());

    List<String> tieOld{String("A"), String("B"), String("A")};
    List<String> tieNew{String("B"), String("A"), String("B")};
    const List<DiffHunk> tie = UnifiedDiff::Create(tieOld, tieNew, 0);
    applied.Clear();
    CHECK(UnifiedDiff::Apply(tieOld, tie, applied));
    CHECK(applied.Count() == tieNew.Count());
    CHECK(applied[0] == tieNew[0] && applied[1] == tieNew[1] && applied[2] == tieNew[2]);
    List<String> unchanged;
    CHECK(UnifiedDiff::Create(tieOld, tieOld).IsEmpty());
    END_SECTION();
}
