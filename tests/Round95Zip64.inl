#pragma once

#include "../ASL/IO/Compression/Zip.h"

/// <summary>验证 ZIP64 locator/EOCD/extra 与严格截断拒绝。</summary>
void TestRound95Zip64()
{
    using ::ASL::Collections::List;
    using ::ASL::IO::Compression::ZipArchive;
    using ::ASL::IO::Compression::ZipArchiveMode;
    using ::ASL::IO::Compression::ZipArchiveEntry;
    using ::ASL::Byte;
    using ::ASL::UInt16;
    using ::ASL::UInt32;
    using ::ASL::UInt64;

    auto Read16 = [](const List<Byte>& b, ::ASL::SizeType p) -> UInt16
    { return static_cast<UInt16>(b[p] | (static_cast<UInt16>(b[p + 1]) << 8)); };
    auto Read32 = [&Read16](const List<Byte>& b, ::ASL::SizeType p) -> UInt32
    { return static_cast<UInt32>(Read16(b, p)) | (static_cast<UInt32>(Read16(b, p + 2)) << 16); };

    CHECK_SECTION("IO / Compression / ZIP64");
    auto u16 = [](List<Byte>& b, UInt16 v) { b.PushBack(static_cast<Byte>(v)); b.PushBack(static_cast<Byte>(v >> 8)); };
    auto u32 = [&u16](List<Byte>& b, UInt32 v) { u16(b, static_cast<UInt16>(v)); u16(b, static_cast<UInt16>(v >> 16)); };
    auto u64 = [&u32](List<Byte>& b, UInt64 v) { u32(b, static_cast<UInt32>(v)); u32(b, static_cast<UInt32>(v >> 32)); };
    auto fixture = [&](bool dataDescriptor = false, bool localZip64 = false)
    {
        List<Byte> b;
        // Empty stored local entry named "x"; optionally exercise ZIP64 placeholders + descriptor.
        const UInt16 localFlags = dataDescriptor ? 8u : 0u;
        u32(b, 0x04034B50); u16(b, localZip64 ? 45 : 20); u16(b, localFlags); u16(b, 0); u16(b, 0); u16(b, 0);
        u32(b, dataDescriptor ? 0u : 0u);
        u32(b, dataDescriptor ? 0u : (localZip64 ? 0xFFFFFFFFu : 0u));
        u32(b, dataDescriptor ? 0u : (localZip64 ? 0xFFFFFFFFu : 0u));
        u16(b, 1); u16(b, localZip64 ? 20 : 0); b.PushBack('x');
        if (localZip64)
        {
            u16(b, 1); u16(b, 16); u64(b, 0); u64(b, 0);
        }
        if (dataDescriptor)
        {
            u32(b, 0x08074B50); u32(b, 0); u64(b, 0); u64(b, 0);
        }
        const UInt64 centralOffset = b.Count();
        // Central directory deliberately uses legacy sentinels, with 64-bit size values in 0x0001.
        u32(b, 0x02014B50); u16(b, 45); u16(b, 45); u16(b, localFlags); u16(b, 0); u16(b, 0); u16(b, 0);
        u32(b, 0); u32(b, 0xFFFFFFFFu); u32(b, 0xFFFFFFFFu); u16(b, 1); u16(b, 20);
        u16(b, 0); u16(b, 0); u16(b, 0); u32(b, 0); u32(b, 0); b.PushBack('x');
        u16(b, 1); u16(b, 16); u64(b, 0); u64(b, 0);
        const UInt64 centralSize = b.Count() - centralOffset;
        const UInt64 zip64Offset = b.Count();
        u32(b, 0x06064B50); u64(b, 44); u16(b, 45); u16(b, 45); u32(b, 0); u32(b, 0);
        u64(b, 1); u64(b, 1); u64(b, centralSize); u64(b, centralOffset);
        u32(b, 0x07064B50); u32(b, 0); u64(b, zip64Offset); u32(b, 1);
        u32(b, 0x06054B50); u16(b, 0); u16(b, 0); u16(b, 0xFFFF); u16(b, 0xFFFF);
        u32(b, 0xFFFFFFFFu); u32(b, 0xFFFFFFFFu); u16(b, 0);
        return b;
    };

    List<Byte> bytes = fixture();
    ZipArchive archive;
    CHECK(archive.OpenFromMemory(bytes.Data(), bytes.Count()));
    CHECK(Read32(bytes, 0) == 0x04034B50u);
    CHECK(archive.EntryCount() == 1);
    CHECK(archive.EntryAt(0).FullName == ::ASL::String("x"));
    CHECK(archive.EntryAt(0).Length == 0 && archive.EntryAt(0).CompressedLength == 0);
    List<Byte> empty;
    CHECK(archive.ExtractEntry(::ASL::String("x"), empty));
    CHECK(empty.IsEmpty());

    // Bit 3 makes the trailing data descriptor authoritative. A local ZIP64 extra may
    // still contain 64-bit placeholder sizes and must be consumed before the descriptor.
    for (bool localZip64 : {false, true})
    {
        List<Byte> descriptorBytes = fixture(true, localZip64);
        ZipArchive descriptorArchive;
        CHECK(descriptorArchive.OpenFromMemory(descriptorBytes.Data(), descriptorBytes.Count()));
        CHECK(descriptorArchive.EntryCount() == 1);
        List<Byte> descriptorOutput;
        CHECK(descriptorArchive.ExtractEntry(::ASL::String("x"), descriptorOutput));
        CHECK(descriptorOutput.IsEmpty());
    }

    // With bit 3 set, only the sentinel'd uncompressed placeholder appears in ZIP64 extra.
    List<Byte> partialPlaceholder;
    u32(partialPlaceholder, 0x04034B50); u16(partialPlaceholder, 45); u16(partialPlaceholder, 8);
    u16(partialPlaceholder, 0); u16(partialPlaceholder, 0); u16(partialPlaceholder, 0);
    u32(partialPlaceholder, 0); u32(partialPlaceholder, 0); u32(partialPlaceholder, 0xFFFFFFFFu);
    u16(partialPlaceholder, 1); u16(partialPlaceholder, 12); partialPlaceholder.PushBack('x');
    u16(partialPlaceholder, 1); u16(partialPlaceholder, 8); u64(partialPlaceholder, 0);
    u32(partialPlaceholder, 0x08074B50); u32(partialPlaceholder, 0); u64(partialPlaceholder, 0); u64(partialPlaceholder, 0);
    const UInt64 partialCentralOffset = partialPlaceholder.Count();
    u32(partialPlaceholder, 0x02014B50); u16(partialPlaceholder, 45); u16(partialPlaceholder, 45);
    u16(partialPlaceholder, 8); u16(partialPlaceholder, 0); u16(partialPlaceholder, 0); u16(partialPlaceholder, 0);
    u32(partialPlaceholder, 0); u32(partialPlaceholder, 0); u32(partialPlaceholder, 0xFFFFFFFFu);
    u16(partialPlaceholder, 1); u16(partialPlaceholder, 20); u16(partialPlaceholder, 0); u16(partialPlaceholder, 0);
    u16(partialPlaceholder, 0); u32(partialPlaceholder, 0); u32(partialPlaceholder, 0); partialPlaceholder.PushBack('x');
    u16(partialPlaceholder, 1); u16(partialPlaceholder, 16); u64(partialPlaceholder, 0); u64(partialPlaceholder, 0);
    const UInt64 partialCentralSize = partialPlaceholder.Count() - partialCentralOffset;
    const UInt64 partialZip64Offset = partialPlaceholder.Count();
    u32(partialPlaceholder, 0x06064B50); u64(partialPlaceholder, 44); u16(partialPlaceholder, 45); u16(partialPlaceholder, 45);
    u32(partialPlaceholder, 0); u32(partialPlaceholder, 0); u64(partialPlaceholder, 1); u64(partialPlaceholder, 1);
    u64(partialPlaceholder, partialCentralSize); u64(partialPlaceholder, partialCentralOffset);
    u32(partialPlaceholder, 0x07064B50); u32(partialPlaceholder, 0); u64(partialPlaceholder, partialZip64Offset); u32(partialPlaceholder, 1);
    u32(partialPlaceholder, 0x06054B50); u16(partialPlaceholder, 0); u16(partialPlaceholder, 0);
    u16(partialPlaceholder, 0xFFFF); u16(partialPlaceholder, 0xFFFF); u32(partialPlaceholder, 0xFFFFFFFFu);
    u32(partialPlaceholder, 0xFFFFFFFFu); u16(partialPlaceholder, 0);
    ZipArchive partialPlaceholderArchive;
    CHECK(partialPlaceholderArchive.OpenFromMemory(partialPlaceholder.Data(), partialPlaceholder.Count()));
    List<Byte> partialPlaceholderOutput;
    CHECK(partialPlaceholderArchive.ExtractEntry(::ASL::String("x"), partialPlaceholderOutput));
    CHECK(partialPlaceholderOutput.IsEmpty());

    // All record lengths are bounded: dropping each possible trailer byte invalidates this fixture.
    bool rejectedTruncations = true;
    for (::ASL::SizeType n = bytes.Count() - 1; n >= bytes.Count() - 21; --n)
    {
        ZipArchive truncated;
        if (truncated.OpenFromMemory(bytes.Data(), n)) { rejectedTruncations = false; break; }
    }
    CHECK(rejectedTruncations);

    // The ordinary writer keeps legacy ZIP output for small archives and remains self-readable.
    ZipArchive writer;
    CHECK(writer.Open(::ASL::String(), ZipArchiveMode::Create));
    CHECK(writer.AddEntry(::ASL::String("small.txt"), reinterpret_cast<const Byte*>("zip"), 3, false));
    List<Byte> ordinary = writer.ToBytes();
    ZipArchive roundTrip;
    CHECK(roundTrip.OpenFromMemory(ordinary.Data(), ordinary.Count()));
    List<Byte> payload;
    CHECK(roundTrip.ExtractEntry(::ASL::String("small.txt"), payload));
    CHECK(payload.Count() == 3 && payload[0] == 'z' && payload[1] == 'i' && payload[2] == 'p');
    END_SECTION();
}
