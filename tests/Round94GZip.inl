#pragma once

#include "../ASL/Compression/Compression.h"

/// <summary>验证 RFC 1952 增量 gzip 解压、尾部定位和成员串接。</summary>
void TestRound94GZip()
{
    using ::ASL::Collections::List;
    using ::ASL::Compression::GZip;
    using ::ASL::Compression::GZipStreamDecoder;
    using ::ASL::String;
    using ::ASL::UInt8;
    using ::ASL::SizeType;

    CHECK_SECTION("Compression / GZipStreamDecoder 增量校验与多成员");

    String error;
    List<UInt8> first;
    List<UInt8> second;
    const char firstText[] = "member one: independently compressed payload";
    const char secondText[] = "member two ends at a separate trailer";
    CHECK(GZip::Compress(reinterpret_cast<const UInt8*>(firstText), sizeof(firstText) - 1,
                         first, error));
    CHECK(GZip::Compress(reinterpret_cast<const UInt8*>(secondText), sizeof(secondText) - 1,
                         second, error));

    List<UInt8> joined;
    joined.PushRange(first.Data(), first.Count());
    const SizeType firstBoundary = joined.Count();
    joined.PushRange(second.Data(), second.Count());
    List<UInt8> output;
    auto collect = [&output](const UInt8* data, SizeType size)
    {
        output.PushRange(data, size);
        return true;
    };

    // 一次性 Write 必须保留最终 DEFLATE 后的 8 字节校验尾，Finish 收尾成功。
    GZipStreamDecoder whole;
    CHECK(whole.Write(joined.Data(), joined.Count(), collect, error));
    CHECK(!whole.IsComplete());
    CHECK(whole.Finish(collect, error));
    CHECK(whole.IsComplete());
    CHECK(output.Count() == sizeof(firstText) + sizeof(secondText) - 2);
    bool outputMatches = output.Count() == sizeof(firstText) + sizeof(secondText) - 2;
    for (SizeType i = 0; outputMatches && i < sizeof(firstText) - 1; ++i)
    {
        outputMatches = output[i] == static_cast<UInt8>(firstText[i]);
    }
    for (SizeType i = 0; outputMatches && i < sizeof(secondText) - 1; ++i)
    {
        outputMatches = output[sizeof(firstText) - 1 + i] == static_cast<UInt8>(secondText[i]);
    }
    CHECK(outputMatches);
    CHECK(whole.TotalOutput() == output.Count());

    // 多成员 trailer 边界特测：先恰好送到首成员 trailer 尾，再逐字节送第二成员。
    output.Clear();
    GZipStreamDecoder atBoundary;
    CHECK(atBoundary.Write(joined.Data(), firstBoundary, collect, error));
    CHECK(atBoundary.BufferedInput() == 0);
    CHECK(atBoundary.Write(joined.Data() + firstBoundary, 5, collect, error));
    CHECK(atBoundary.BufferedInput() == 5);
    CHECK(atBoundary.Write(joined.Data() + firstBoundary + 5, second.Count() - 5, collect, error));
    CHECK(atBoundary.Finish(collect, error));
    CHECK(atBoundary.IsComplete());
    CHECK(output.Count() == sizeof(firstText) + sizeof(secondText) - 2);

    // 每字节切片覆盖头 / DEFLATE / CRC / ISIZE / 下一成员头跨片状态。
    output.Clear();
    GZipStreamDecoder bytewise;
    bool bytewiseAccepted = true;
    for (SizeType i = 0; i < joined.Count(); ++i)
    {
        if (!bytewise.Write(joined.Data() + i, 1, collect, error))
        {
            bytewiseAccepted = false;
            break;
        }
    }
    CHECK(bytewiseAccepted);
    CHECK(bytewise.Finish(collect, error));
    CHECK(output.Count() == sizeof(firstText) + sizeof(secondText) - 2);

    // 独立 Python gzip.compress(mtime=0) 外部向量，不能只用本库编码端自对拍。
    static constexpr UInt8 pythonGzip[] = {
        0x1F,0x8B,0x08,0x00,0x00,0x00,0x00,0x00,0x02,0x0A,0x0B,0xA8,0x2C,0xC9,0xC8,0xCF,
        0x53,0x48,0xAF,0xCA,0x2C,0x50,0xC8,0x2F,0x4A,0x4C,0xCE,0x49,0x55,0x28,0x4B,0x4D,
        0x2E,0xC9,0x2F,0x02,0x00,0xDA,0x07,0x21,0x4E,0x19,0x00,0x00,0x00
    };
    output.Clear();
    GZipStreamDecoder external;
    CHECK(external.Write(pythonGzip, sizeof(pythonGzip), collect, error));
    CHECK(external.Finish(collect, error));
    static constexpr char pythonText[] = "Python gzip oracle vector";
    CHECK(output.Count() == sizeof(pythonText) - 1);
    bool pythonMatches = output.Count() == sizeof(pythonText) - 1;
    for (SizeType i = 0; pythonMatches && i < sizeof(pythonText) - 1; ++i)
    {
        pythonMatches = output[i] == static_cast<UInt8>(pythonText[i]);
    }
    CHECK(pythonMatches);

    // 空成员严格 0 限额可过；非空成员即使已到 0 也不能膨胀出第一个字节。
    List<UInt8> emptyMember;
    CHECK(GZip::Compress(nullptr, 0, emptyMember, error));
    GZipStreamDecoder zeroLimit(0, true);
    auto discard = [](const UInt8*, SizeType) { return true; };
    CHECK(zeroLimit.Write(emptyMember.Data(), emptyMember.Count(), discard, error));
    CHECK(zeroLimit.Finish(discard, error));
    GZipStreamDecoder zeroRejectsData(0, true);
    CHECK(!zeroRejectsData.Write(first.Data(), first.Count(), discard, error));
    CHECK(error.Contains("maxOutputBytes"));
    GZipStreamDecoder exactLimit(sizeof(firstText) - 1);
    CHECK(exactLimit.Write(first.Data(), first.Count(), discard, error));
    CHECK(exactLimit.Finish(discard, error));
    List<UInt8> overLimitMembers = first;
    overLimitMembers.PushRange(second.Data(), second.Count());
    GZipStreamDecoder rejectsNextMember(sizeof(firstText) - 1);
    CHECK(!rejectsNextMember.Write(overLimitMembers.Data(), overLimitMembers.Count(), discard, error));
    CHECK(error.Contains("maxOutputBytes"));
    CHECK(!rejectsNextMember.Finish(discard, error));

    // 最终 8 字节尾截断与合法成员后的垃圾都不可被静默接受。
    GZipStreamDecoder truncated;
    CHECK(truncated.Write(first.Data(), first.Count() - 1, discard, error));
    CHECK(!truncated.Finish(discard, error));
    CHECK(error.Contains("truncated"));

    List<UInt8> trailing = first;
    trailing.PushBack(0x7F);
    GZipStreamDecoder badTail;
    CHECK(badTail.Write(trailing.Data(), trailing.Count(), discard, error));
    CHECK(!badTail.Finish(discard, error));
    CHECK(error.Contains("truncated") || error.Contains("gzip"));

    // CRC 与 ISIZE 各自独立校验，回调字节在校验前交付属于 API 明示的暂定语义。
    List<UInt8> badCrc = first;
    badCrc[badCrc.Count() - 8] ^= 0x01;
    GZipStreamDecoder crcDecoder;
    SizeType unverifiedCallbackBytes = 0;
    auto countUnverified = [&unverifiedCallbackBytes](const UInt8*, SizeType size)
    {
        unverifiedCallbackBytes += size;
        return true;
    };
    CHECK(!crcDecoder.Write(badCrc.Data(), badCrc.Count(), countUnverified, error));
    CHECK(error.Contains("CRC-32 mismatch"));
    CHECK(unverifiedCallbackBytes == sizeof(firstText) - 1);

    List<UInt8> badSize = first;
    badSize[badSize.Count() - 4] ^= 0x01;
    GZipStreamDecoder sizeDecoder;
    CHECK(!sizeDecoder.Write(badSize.Data(), badSize.Count(), discard, error));
    CHECK(error.Contains("ISIZE mismatch"));

    // 接收器取消有明确定义；状态失败后不能续解。
    GZipStreamDecoder cancelled;
    auto cancel = [](const UInt8*, SizeType) { return false; };
    CHECK(!cancelled.Write(first.Data(), first.Count(), cancel, error));
    CHECK(error.Contains("cancelled"));
    CHECK(!cancelled.Write(nullptr, 0, discard, error));

    END_SECTION();
}
