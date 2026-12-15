// ============================================================================
//  第 97 轮：流式 ZIP 读取与 BWT 流式封装
// ============================================================================
void TestRound97Storage()
{
    using namespace ::ASL;

    // 1) ZipStreamReader：按条目逐段解压
    {
        CHECK_SECTION("压缩97 / 流式 ZIP 读取");

        std::string text;
        for (Int32 line = 0; line < 4000; ++line)
        {
            text += "stream zipped reader line ";
            text += std::to_string(line % 251);
            text += " abcdefghijklmnopqrstuvwxyz\n";
        }
        const SizeType noiseSize = 40000;
        Collections::List<Byte> noise(noiseSize);
        for (SizeType i = 0; i < noiseSize; ++i)
        {
            noise[i] = static_cast<Byte>((i * 37u + 11u) & 0xFFu);
        }

        String error;
        IO::MemoryStream archiveStream(text.size() + noiseSize + 8192);
        IO::Compression::ZipStreamWriter writer(archiveStream);
        CHECK(writer.BeginEntry(String("docs/text.txt"), true, false, error));
        bool allWritten = true;
        for (SizeType offset = 0; offset < text.size(); offset += 1009)
        {
            const SizeType step = (text.size() - offset < 1009) ? (text.size() - offset) : 1009;
            if (!writer.Write(text.data() + offset, step, error))
            {
                allWritten = false;
                break;
            }
        }
        CHECK(allWritten);
        CHECK(writer.EndEntry(error));
        CHECK(writer.BeginEntry(String("raw/noise.bin"), false, false, error));
        CHECK(writer.Write(noise.Data(), noise.Count(), error));
        CHECK(writer.EndEntry(error));
        CHECK(writer.BeginEntry(String("zip64/tiny.txt"), true, true, error));
        CHECK(writer.Write("zip64 stream reader", 19, error));
        CHECK(writer.EndEntry(error));
        CHECK(writer.Finish(error));

        const SizeType archiveSize = static_cast<SizeType>(archiveStream.Length());
        Collections::List<Byte> archiveBytes(archiveSize);
        CHECK(archiveStream.SetPosition(0));
        CHECK(archiveStream.Read(archiveBytes.Data(), archiveBytes.Count()) ==
              static_cast<Int64>(archiveSize));

        IO::MemoryStream source(archiveSize);
        CHECK(source.Write(archiveBytes.Data(), archiveBytes.Count()) == static_cast<Int64>(archiveSize));
        CHECK(source.SetPosition(0));
        IO::Compression::ZipStreamReader reader(source);
        CHECK(reader.Open(error));
        CHECK(reader.EntryCount() == 3);
        CHECK(reader.FindEntry(String("docs/text.txt")) != nullptr);
        CHECK(reader.FindEntry(String("missing.txt")) == nullptr);

        auto readEntry = [&](SizeType index, const Byte* expected, SizeType expectedSize,
                             SizeType chunk) -> bool
        {
            if (!reader.OpenEntry(index, error))
            {
                return false;
            }
            Collections::List<Byte> output;
            Byte buffer[512];
            bool allReadsOk = true;
            while (true)
            {
                const Int64 got = reader.Read(buffer, chunk, error);
                if (got < 0)
                {
                    allReadsOk = false;
                    break;
                }
                if (got == 0)
                {
                    break;
                }
                output.PushRange(buffer, static_cast<SizeType>(got));
            }
            if (!allReadsOk || !reader.CloseEntry(error))
            {
                return false;
            }
            if (output.Count() != expectedSize)
            {
                return false;
            }
            for (SizeType i = 0; i < expectedSize; ++i)
            {
                if (output[i] != expected[i])
                {
                    return false;
                }
            }
            return true;
        };

        CHECK(readEntry(0, reinterpret_cast<const Byte*>(text.data()), text.size(), 7));
        CHECK(readEntry(1, noise.Data(), noise.Count(), 503));
        CHECK(readEntry(2, reinterpret_cast<const Byte*>("zip64 stream reader"), 19, 1));

        // 未读完就关闭：直接按压缩尺寸跳过，不校验 CRC
        CHECK(reader.OpenEntry(0, error));
        Byte prefix[16];
        CHECK(reader.Read(prefix, sizeof(prefix), error) > 0);
        CHECK(reader.CloseEntry(error));
        CHECK(reader.LastEntrySkipped());

        // 翻转负载中的一字节：完全读完时 CRC 必须失败
        Collections::List<Byte> corrupted = archiveBytes;
        corrupted[60] = static_cast<Byte>(corrupted[60] ^ 0xFFu);
        IO::MemoryStream badSource(corrupted.Count());
        CHECK(badSource.Write(corrupted.Data(), corrupted.Count()) == static_cast<Int64>(corrupted.Count()));
        CHECK(badSource.SetPosition(0));
        IO::Compression::ZipStreamReader badReader(badSource);
        bool rejected = false;
        if (badReader.Open(error) && badReader.OpenEntry(0, error))
        {
            Collections::List<Byte> output;
            Byte buffer[4096];
            bool readOk = true;
            while (true)
            {
                const Int64 got = badReader.Read(buffer, sizeof(buffer), error);
                if (got < 0)
                {
                    readOk = false;
                    break;
                }
                if (got == 0)
                {
                    break;
                }
                output.PushRange(buffer, static_cast<SizeType>(got));
            }
            rejected = !readOk || !badReader.CloseEntry(error);
        }
        CHECK(rejected);

        // 目录损坏：去掉 EOCD 签名后 Open 必须失败
        Collections::List<Byte> noEocd = archiveBytes;
        noEocd[noEocd.Count() - 22] = 0;
        IO::MemoryStream noEocdSource(noEocd.Count());
        CHECK(noEocdSource.Write(noEocd.Data(), noEocd.Count()) == static_cast<Int64>(noEocd.Count()));
        CHECK(noEocdSource.SetPosition(0));
        IO::Compression::ZipStreamReader noEocdReader(noEocdSource);
        CHECK(!noEocdReader.Open(error));
    }

    // 2) BWT 流式封装
    {
        CHECK_SECTION("压缩97 / BWT 分块流");

        std::string text;
        for (Int32 line = 0; line < 20000; ++line)
        {
            text += "bwt stream block frame payload ";
            text += std::to_string(line % 401);
            text += "\n";
        }

        String error;
        Collections::List<Byte> packed;
        Compression::BwtStreamEncoder encoder(16384);
        bool allWritten = true;
        for (SizeType offset = 0; offset < text.size(); offset += 1300)
        {
            const SizeType step = (text.size() - offset < 1300) ? (text.size() - offset) : 1300;
            if (!encoder.Write(reinterpret_cast<const Byte*>(text.data()) + offset, step, packed, error))
            {
                allWritten = false;
                break;
            }
        }
        CHECK(allWritten);
        CHECK(encoder.TotalInput() == static_cast<UInt64>(text.size()));
        CHECK(!encoder.IsFinished());
        CHECK(encoder.Finish(packed, error));
        CHECK(encoder.IsFinished());
        CHECK(packed.Count() > 9);

        const SizeType settled = packed.Count();
        CHECK(encoder.Finish(packed, error));
        CHECK(packed.Count() == settled);

        Compression::BwtStreamDecoder decoder;
        Collections::List<Byte> restored;
        bool allFeedsOk = true;
        for (SizeType index = 0; index < packed.Count(); ++index)
        {
            if (!decoder.Write(packed.Data() + index, 1, restored, error))
            {
                allFeedsOk = false;
                break;
            }
        }
        CHECK(allFeedsOk);
        CHECK(decoder.Finish(restored, error));
        CHECK(decoder.IsComplete());
        CHECK(decoder.TotalOutput() == static_cast<UInt64>(text.size()));
        CHECK(restored.Count() == text.size());
        bool same = restored.Count() == text.size();
        for (SizeType i = 0; same && i < text.size(); ++i)
        {
            same = restored[i] == static_cast<Byte>(text[i]);
        }
        CHECK(same);

        // Flush 后再写仍能拼成同一条流
        Compression::BwtStreamEncoder flushed(8192);
        Collections::List<Byte> flushedPacked;
        CHECK(flushed.Write(reinterpret_cast<const Byte*>(text.data()), 10000, flushedPacked, error));
        CHECK(flushed.Flush(flushedPacked, error));
        CHECK(flushed.Write(reinterpret_cast<const Byte*>(text.data()) + 10000,
                            text.size() - 10000, flushedPacked, error));
        CHECK(flushed.Finish(flushedPacked, error));

        Compression::BwtStreamDecoder flushedDecoder;
        Collections::List<Byte> flushedBack;
        CHECK(flushedDecoder.Write(flushedPacked.Data(), flushedPacked.Count(), flushedBack, error));
        CHECK(flushedDecoder.Finish(flushedBack, error));
        CHECK(flushedBack.Count() == text.size());
        CHECK_BYTES(flushedBack.Data(), reinterpret_cast<const Byte*>(text.data()), text.size());

        // 截断、输出上限、错误魔数
        Compression::BwtStreamDecoder truncated;
        Collections::List<Byte> partial;
        CHECK(truncated.Write(packed.Data(), packed.Count() / 2, partial, error));
        CHECK(!truncated.Finish(partial, error));

        Compression::BwtStreamDecoder limited(1024);
        Collections::List<Byte> limitedOut;
        CHECK(!limited.Write(packed.Data(), packed.Count(), limitedOut, error));

        Collections::List<Byte> badMagic = packed;
        badMagic[0] = 'Y';
        Compression::BwtStreamDecoder badDecoder;
        Collections::List<Byte> ignored;
        CHECK(!badDecoder.Write(badMagic.Data(), badMagic.Count(), ignored, error));

        // 空流
        Collections::List<Byte> emptyPacked;
        Compression::BwtStreamEncoder emptyEncoder;
        CHECK(emptyEncoder.Finish(emptyPacked, error));
        CHECK(emptyPacked.Count() == 17);   // 9 字节头 + 8 字节终止帧
        Compression::BwtStreamDecoder emptyDecoder;
        Collections::List<Byte> emptyOut;
        CHECK(emptyDecoder.Write(emptyPacked.Data(), emptyPacked.Count(), emptyOut, error));
        CHECK(emptyDecoder.Finish(emptyOut, error));
        CHECK(emptyOut.IsEmpty());
    }
}

