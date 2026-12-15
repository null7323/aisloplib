// ============================================================================
//  第 94 轮：主 PNG 解码器 Adam7 与可选 gAMA 校正
// ============================================================================
void TestRound94Png()
{
    using ::ASL::Collections::List;
    using ::ASL::Imaging::PngDecodeOptions;
    using ::ASL::Imaging::PngDecoder;
    using ::ASL::Imaging::PngInfo;
    using ::ASL::String;
    using ::ASL::UInt8;

    auto MakePngFromHex = [](const char* hex)
    {
        auto HexNibble = [](char value) -> UInt8
        {
            if (value >= '0' && value <= '9') { return static_cast<UInt8>(value - '0'); }
            if (value >= 'a' && value <= 'f') { return static_cast<UInt8>(value - 'a' + 10); }
            return static_cast<UInt8>(value - 'A' + 10);
        };
        List<UInt8> bytes;
        for (::ASL::SizeType i = 0; hex[i] != '\0' && hex[i + 1] != '\0'; i += 2)
        {
            bytes.PushBack(static_cast<UInt8>((HexNibble(hex[i]) << 4) | HexNibble(hex[i + 1])));
        }
        return bytes;
    };

    CHECK_SECTION("Imaging / PNG Adam7 RGBA8 七遍解码");
    {
        // 由 Node zlib + CRC-32/ISO-HDLC 构造的合法 PNG；pass 样本按 5x5 颜色模型手排。
        static constexpr char pngHex[] =
            "89504e470d0a1a0a0000000d4948445200000005000000050806000001fa681673"
            "0000007a49444154789c016f0090ff00000003c8007c3447cc001cbc4fcc98f093d"
            "0003e1a25ca005ad671ce000e5e29ca4c784bcc8a926dce001f0d14c95d2736cb"
            "002d6b3acb6b855ccd003bc960cd79e382cf00072f16c9263c27ca454938cb6456"
            "49cc83635acd00158d3ccb349a4dcc53a75ecd72b46fce91c180cf56f42e644714"
            "38af0000000049454e44ae426082";
        List<UInt8> png = MakePngFromHex(pngHex);
        const UInt8 expected[5 * 5 * 4] = {
                0,   0,   3, 200,  31,  13,  20, 201,  62,  26,  37, 202,  93,  39,  54, 203, 124,  52,  71, 204,
              7,  47,  22, 201,  38,  60,  39, 202,  69,  73,  56, 203, 100,  86,  73, 204, 131,  99,  90, 205,
             14,  94,  41, 202,  45, 107,  58, 203,  76, 120,  75, 204, 107, 133,  92, 205, 138, 146, 109, 206,
             21, 141,  60, 203,  52, 154,  77, 204,  83, 167,  94, 205, 114, 180, 111, 206, 145, 193, 128, 207,
             28, 188,  79, 204,  59, 201,  96, 205,  90, 214, 113, 206, 121, 227, 130, 207, 152, 240, 147, 208
        };
        PngInfo info;
        List<UInt8> rgba;
        String error;
        CHECK(PngDecoder::Decode(png.Data(), png.Count(), info, rgba, error));
        CHECK(info.Interlaced && info.Width == 5 && info.Height == 5);
        CHECK(rgba.Count() == sizeof(expected));
        bool matches = rgba.Count() == sizeof(expected);
        for (::ASL::SizeType i = 0; matches && i < rgba.Count(); ++i)
        {
            matches = rgba[i] == expected[i];
        }
        CHECK(matches);

        // 1x1 仅第 1 pass 含像素，其余六个空 pass 不应消费扫描线或误写像素。
        static constexpr char onePixelHex[] =
            "89504e470d0a1a0a0000000d4948445200000001000000010806000000"
            "1f15c4890000000d49444154789c6368686870000004c501c12570d231"
            "0000000049454e44ae426082";
        List<UInt8> tiny = MakePngFromHex(onePixelHex);
        CHECK(PngDecoder::Decode(tiny.Data(), tiny.Count(), info, rgba, error));
        CHECK(!info.Interlaced && rgba.Count() == 4);
        tiny[28] = 1;
        const ::ASL::UInt32 ihdrCrc = ::ASL::Compression::Checksums::Crc32(tiny.Data() + 12, 17);
        tiny[29] = static_cast<UInt8>(ihdrCrc >> 24);
        tiny[30] = static_cast<UInt8>(ihdrCrc >> 16);
        tiny[31] = static_cast<UInt8>(ihdrCrc >> 8);
        tiny[32] = static_cast<UInt8>(ihdrCrc);
        CHECK(PngDecoder::Decode(tiny.Data(), tiny.Count(), info, rgba, error));
        CHECK(info.Interlaced && rgba.Count() == 4);
        CHECK(rgba[0] == 128 && rgba[1] == 128 && rgba[2] == 128 && rgba[3] == 64);

        tiny[30] ^= 1u;
        CHECK(!PngDecoder::Decode(tiny.Data(), tiny.Count(), info, rgba, error));
        CHECK(rgba.IsEmpty());
    }
    END_SECTION();

    CHECK_SECTION("Imaging / PNG Adam7 调色板与透明度");
    {
        // 手算 2-bit 索引 pass + PLTE/tRNS：覆盖紧密位打包、空 pass 与 alpha 查表。
        static constexpr char pngHex[] =
            "89504e470d0a1a0a0000000d4948445200000005000000030203000001515f1dfd"
            "0000000c504c5445ff000000ff000000ffffff00d6028f7b"
            "0000000474524e53ff8040007cda34ee"
            "0000001549444154789c6360008206060586028602868d0d000c5102b2b1fd13be"
            "0000000049454e44ae426082";
        List<UInt8> png = MakePngFromHex(pngHex);
        const UInt8 indices[15] = { 0, 1, 2, 3, 0, 2, 3, 0, 1, 2, 0, 1, 2, 3, 0 };
        const UInt8 palette[4][4] = {
            { 255, 0, 0, 255 }, { 0, 255, 0, 128 }, { 0, 0, 255, 64 }, { 255, 255, 0, 0 }
        };
        PngInfo info;
        List<UInt8> rgba;
        String error;
        CHECK(PngDecoder::Decode(png.Data(), png.Count(), info, rgba, error));
        CHECK(info.Interlaced && info.BitDepth == 2 && info.ColorType == ::ASL::Imaging::PngColorType::Palette);
        bool matches = rgba.Count() == 15u * 4u;
        for (::ASL::SizeType i = 0; matches && i < 15; ++i)
        {
            for (::ASL::SizeType channel = 0; channel < 4; ++channel)
            {
                if (rgba[i * 4u + channel] != palette[indices[i]][channel]) { matches = false; }
            }
        }
        CHECK(matches);
    }
    END_SECTION();

    CHECK_SECTION("Imaging / PNG gAMA 默认兼容与显式校正");
    {
        // gAMA=1.0: default retains bytes; target output gamma 0.45455 uses exponent outputGamma/fileGamma.
        static constexpr char pngHex[] =
            "89504e470d0a1a0a0000000d4948445200000001000000010806000000"
            "1f15c4890000000467414d41000186a031e8965f"
            "0000000d49444154789c6368705070000003450121b8a8bbd1"
            "0000000049454e44ae426082";
        List<UInt8> png = MakePngFromHex(pngHex);
        PngInfo info;
        List<UInt8> rgba;
        String error;
        CHECK(PngDecoder::Decode(png.Data(), png.Count(), info, rgba, error));
        CHECK(rgba.Count() == 4 && rgba[0] == 128 && rgba[1] == 64 && rgba[2] == 32 && rgba[3] == 64);
        PngDecodeOptions options;
        options.ApplyGammaCorrection = true;
        CHECK(PngDecoder::Decode(png.Data(), png.Count(), info, rgba, error, options));
        CHECK(rgba.Count() == 4 && rgba[0] == 186 && rgba[1] == 136 && rgba[2] == 99 && rgba[3] == 64);

        static constexpr char profileHex[] =
            "89504e470d0a1a0a0000000d49484452000000010000000108060000001f15c489"
            "000000017352474200aece1ce90000000467414d41000186a031e8965f"
            "0000000d49444154789c6368705070000003450121b8a8bbd10000000049454e44ae426082";
        List<UInt8> profilePng = MakePngFromHex(profileHex);
        CHECK(PngDecoder::Decode(profilePng.Data(), profilePng.Count(), info, rgba, error, options));
        CHECK(rgba.Count() == 4 && rgba[0] == 128 && rgba[1] == 64 && rgba[2] == 32 && rgba[3] == 64);

        png[44] = 0;
        CHECK(!PngDecoder::Decode(png.Data(), png.Count(), info, rgba, error, options));
        CHECK(rgba.IsEmpty());
    }
    END_SECTION();
}
