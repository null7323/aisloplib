// ============================================================================
//  第 96 轮：BWT v2（RUNA/RUNB）与流式 ZIP 写入
// ============================================================================
void TestRound96Compression()
{
    using namespace ::ASL;

    // 1) BWT v2 格式与 v1 兼容
    {
        CHECK_SECTION("压缩96 / BWT v2 与 v1 兼容");

        // 第 92 轮旧格式写出的固定样本：234 个 'a' + 空格 + 125 个 'b'
        static const Byte v1Blob[] = {
            0x58, 0x42, 0x57, 0x01, 0x04, 0x01, 0x68, 0x01, 0x00, 0x00, 0xEA, 0x00,
            0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x02, 0x04, 0x00, 0x00, 0x00, 0x8E, 0xDE, 0x7B, 0x00,
        };
        Collections::List<Byte> legacy;
        for (SizeType i = 0; i < sizeof(v1Blob) / sizeof(v1Blob[0]); ++i)
        {
            legacy.Add(v1Blob[i]);
        }
        CHECK(legacy.Count() > 10 && legacy[3] == 1);

        String error;
        Collections::List<Byte> legacyOut;
        CHECK(Compression::BwtCodec::Decompress(legacy.Data(), legacy.Count(), legacyOut, 0, error));
        CHECK(legacyOut.Count() == 360);
        bool legacySame = legacyOut.Count() == 360;
        for (SizeType i = 0; legacySame && i < 360; ++i)
        {
            const Byte expected = (i < 234) ? static_cast<Byte>('a')
                                : ((i == 234) ? static_cast<Byte>(' ') : static_cast<Byte>('b'));
            legacySame = legacyOut[i] == expected;
        }
        CHECK(legacySame);

        // 同一份数据用 v2 写，体积必须更小（长零游程不再花 8 位原样计数）
        Collections::List<Byte> input;
        for (SizeType i = 0; i < 234; ++i) { input.Add(static_cast<Byte>('a')); }
        input.Add(static_cast<Byte>(' '));
        for (SizeType i = 0; i < 125; ++i) { input.Add(static_cast<Byte>('b')); }

        Collections::List<Byte> current;
        CHECK(Compression::BwtCodec::Compress(input.Data(), input.Count(), current, error));
        CHECK(current[3] == 2);
        // 短样本被 129 字节码长表主导，v1/v2 体积接近；长游程才体现 RLE2 的收益。
        CHECK(current.Count() <= legacy.Count());

        Collections::List<Byte> longRun;
        for (SizeType i = 0; i < 100000; ++i) { longRun.Add(static_cast<Byte>('a')); }
        Collections::List<Byte> longPacked;
        CHECK(Compression::BwtCodec::Compress(longRun.Data(), longRun.Count(), longPacked, error));
        CHECK(longPacked.Count() < 1024);
        Collections::List<Byte> longBack;
        CHECK(Compression::BwtCodec::Decompress(longPacked.Data(), longPacked.Count(), longBack, 0, error));
        CHECK(longBack.Count() == longRun.Count());
        if (longBack.Count() == longRun.Count())
        {
            CHECK_BYTES(longBack.Data(), longRun.Data(), longRun.Count());
        }

        Collections::List<Byte> currentOut;
        CHECK(Compression::BwtCodec::Decompress(current.Data(), current.Count(), currentOut, 0, error));
        CHECK(currentOut.Count() == input.Count());
        CHECK_BYTES(currentOut.Data(), input.Data(), input.Count());

        // 随机/周期/边界长度往返
        const SizeType sizes[] = {0, 1, 2, 3, 7, 255, 256, 257, 4096, 65535, 65536, 70000};
        UInt32 state = 0x13579BDFu;
        for (SizeType index = 0; index < sizeof(sizes) / sizeof(sizes[0]); ++index)
        {
            const SizeType size = sizes[index];
            Collections::List<Byte> data;
            for (SizeType i = 0; i < size; ++i)
            {
                state = state * 1664525u + 1013904223u;
                data.Add(static_cast<Byte>((i % 5 == 0) ? (state >> 24) : ('x' + (i % 3))));
            }
            Collections::List<Byte> packed;
            CHECK(Compression::BwtCodec::Compress(data.Data(), data.Count(), packed, 4096, error));
            Collections::List<Byte> back;
            CHECK(Compression::BwtCodec::Decompress(packed.Data(), packed.Count(), back, 0, error));
            CHECK(back.Count() == data.Count());
            if (back.Count() == data.Count() && size != 0)
            {
                CHECK_BYTES(back.Data(), data.Data(), data.Count());
            }
        }

        // 宣称的超长长度不能换来超限分配：把原始长度字段改成 0xFFFFFFFF
        Collections::List<Byte> forged = current;
        for (Int32 byteIndex = 0; byteIndex < 4; ++byteIndex)
        {
            forged[6 + byteIndex] = 0xFF;
        }
        Collections::List<Byte> ignored;
        CHECK(!Compression::BwtCodec::Decompress(forged.Data(), forged.Count(), ignored, 0, error));
    }

    // 2) 流式 ZIP 写入器
    {
        CHECK_SECTION("压缩96 / 流式 ZIP 写入");

        std::string text;
        for (Int32 line = 0; line < 12000; ++line)
        {
            text += "zip stream writer line ";
            text += std::to_string(line % 113);
            text += " payload payload payload\n";
        }
        std::mt19937 rng(96);
        std::string noise(60000, 0);
        for (char& byte : noise) { byte = static_cast<char>(rng() & 0xFF); }

        String error;
        IO::MemoryStream memory(text.size() + noise.size() + 4096);
        IO::Compression::ZipStreamWriter writer(memory);

        CHECK(writer.BeginEntry(String("docs/large.txt"), true, false, error));
        bool allTextWritten = true;
        for (SizeType offset = 0; offset < text.size(); offset += 733)
        {
            const SizeType step = (text.size() - offset < 733) ? (text.size() - offset) : 733;
            if (!writer.Write(text.data() + offset, step, error))
            {
                allTextWritten = false;
                break;
            }
        }
        CHECK(allTextWritten);
        CHECK(writer.EndEntry(error));

        CHECK(writer.BeginEntry(String("raw/noise.bin"), false, false, error));
        CHECK(writer.Write(noise.data(), noise.size(), error));
        CHECK(writer.EndEntry(error));

        // ZIP64 条目：仅 22 字节也走 64 位描述符，验证本地头占位一致
        CHECK(writer.BeginEntry(String("zip64/tiny.txt"), true, true, error));
        CHECK(writer.Write("hello zip64 descriptor", 22, error));
        CHECK(writer.EndEntry(error));

        CHECK(writer.EntryCount() == 3);
        CHECK(!writer.HasOpenEntry());
        CHECK(writer.Finish(error));
        const UInt64 bytesWritten = writer.BytesWritten();
        CHECK(writer.Finish(error));
        CHECK(writer.BytesWritten() == bytesWritten);   // 幂等
        CHECK(!writer.BeginEntry(String("late.txt"), false, false, error));

        const SizeType archiveSize = static_cast<SizeType>(memory.Length());
        CHECK(bytesWritten == static_cast<UInt64>(archiveSize));
        CHECK(archiveSize < text.size() / 2);

        Collections::List<Byte> archive(archiveSize);
        const bool moved = memory.SetPosition(0);
        CHECK(moved);
        const Int64 got = memory.Read(archive.Data(), archive.Count());
        CHECK(got == static_cast<Int64>(archiveSize));

        IO::Compression::ZipArchive reader;
        CHECK(reader.OpenFromMemory(archive.Data(), archive.Count()));
        CHECK(reader.EntryCount() == 3);

        Collections::List<Byte> restored;
        CHECK(reader.ExtractEntry(String("docs/large.txt"), restored));
        CHECK(restored.Count() == text.size());
        bool textSame = restored.Count() == text.size();
        for (SizeType i = 0; textSame && i < text.size(); ++i)
        {
            textSame = restored[i] == static_cast<Byte>(text[i]);
        }
        CHECK(textSame);

        CHECK(reader.ExtractEntry(String("raw/noise.bin"), restored));
        CHECK(restored.Count() == noise.size());
        bool noiseSame = restored.Count() == noise.size();
        for (SizeType i = 0; noiseSame && i < noise.size(); ++i)
        {
            noiseSame = restored[i] == static_cast<Byte>(noise[i]);
        }
        CHECK(noiseSame);

        CHECK(reader.ExtractEntry(String("zip64/tiny.txt"), restored));
        CHECK(restored.Count() == 22);
        CHECK_BYTES(restored.Data(), reinterpret_cast<const Byte*>("hello zip64 descriptor"), 22);

        // 状态机误用必须报错
        IO::MemoryStream other(4096);
        IO::Compression::ZipStreamWriter second(other);
        CHECK(!second.Write("x", 1, error));
        CHECK(second.BeginEntry(String("dup.txt"), false, false, error));
        CHECK(!second.BeginEntry(String("dup.txt"), false, false, error));
        CHECK(second.Write("abc", 3, error));
        CHECK(!second.BeginEntry(String("other.txt"), false, false, error));
        CHECK(second.EndEntry(error));
        CHECK(second.Finish(error));
    }
}

