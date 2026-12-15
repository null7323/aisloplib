// ============================================================================
//  第 161 轮：rank/select 位向量 / Elias-Fano / Gamma 码 / LZSS
//  独立 oracle：tools/round161_oracle.py
//  编写期抓出的三个真 bug：
//  * GammaCoding::WriteBit 位位置按 stream.size() 推算，未新增字节时永远写 bit7，
//    覆盖前一位 → 改用显式 bitPosition；
//  * EliasFano 高位初版按每商独立一元编码（Σ(h_i+1)），应为差分编码（h_{n-1}+n）；
//  * EliasFano 解码中残留 high=0 重置，差分累积被清零 → 删除。
// ============================================================================
void TestRound161()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) rank/select
    {
        CHECK_SECTION("集合161 / 位向量 rank 与 select");
        for (const auto& c : BrCases)
        {
            Collections::RankSelectBitvector bv(c.words, static_cast<SizeType>(c.wordCount));
            CHECK(bv.BitCount() == static_cast<SizeType>(c.wordCount) * 32);
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                const Int64 got = (op.kind == 0)
                    ? static_cast<Int64>(bv.Rank1(static_cast<SizeType>(op.arg)))
                    : static_cast<Int64>(bv.Select1(static_cast<SizeType>(op.arg)));
                CHECK(got == op.expected);
            }
        }
        const UInt32 words[1] = {0x80000001u};
        Collections::RankSelectBitvector bv(words, 1);
        CHECK(bv.Ones() == 2);
        CHECK(bv.Rank1(0) == 0 && bv.Rank1(1) == 1 && bv.Rank1(32) == 2);
        CHECK(bv.Select1(0) == 0 && bv.Select1(1) == 31);
        CHECK(bv.Select1(2) == static_cast<SizeType>(-1));
    }

    // 2) Elias-Fano
    {
        CHECK_SECTION("压缩161 / Elias-Fano 单调序列");
        for (const auto& c : EfCases)
        {
            std::vector<UInt64> values;
            for (int i = 0; i < c.count; ++i) { values.push_back(c.values[i]); }
            Compression::EliasFano ef(values.data(), values.size());
            CHECK(static_cast<Int64>(ef.BitLength()) == c.bitLength);
            const auto decoded = ef.Decode();
            CHECK(decoded == values);
            UInt64 checksum = 0;
            for (const UInt64 v : decoded) { checksum += v; }
            CHECK(static_cast<Int64>(checksum) == c.checksum);
        }
    }

    // 3) Gamma 码
    {
        CHECK_SECTION("压缩161 / Elias gamma 编码");
        for (const auto& c : GammaCases)
        {
            for (int i = 0; i < c.count; ++i)
            {
                const auto stream = Compression::GammaCoding::Encode(c.values[i]);
                CHECK(static_cast<Int64>(Compression::GammaCoding::BitLength(c.values[i])) == c.totalBits[i]);
                SizeType position = 0;
                UInt64 decoded = 0;
                CHECK(Compression::GammaCoding::Decode(stream, position, decoded));
                CHECK(decoded == c.values[i]);
                CHECK(position == static_cast<SizeType>(c.totalBits[i]));
            }
        }
        CHECK(Compression::GammaCoding::BitLength(0) == 0);
        CHECK(Compression::GammaCoding::Encode(0).empty());
        const auto stream = Compression::GammaCoding::Encode(1);
        SizeType position = 0;
        UInt64 decoded = 0;
        CHECK(Compression::GammaCoding::Decode(stream, position, decoded) && decoded == 1);
    }

    // 4) LZSS
    {
        CHECK_SECTION("压缩161 / LZSS 滑动窗口压缩");
        for (const auto& c : LzCases)
        {
            std::vector<UInt8> data(c.data, c.data + c.length);
            const auto tokens = Compression::Lzss<>::Compress(data.data(), data.size());
            CHECK(static_cast<Int64>(tokens.size()) == c.tokenCount);
            const auto restored = Compression::Lzss<>::Decompress(tokens);
            CHECK(restored == data);
        }
        // 高重复串：应产生匹配 token
        const UInt8 pattern[] = {'a','b','a','b','a','b','a','b','a','b','a','b'};
        const auto tokens = Compression::Lzss<>::Compress(pattern, sizeof(pattern));
        bool hasMatch = false;
        for (const auto& token : tokens) { hasMatch = hasMatch || token.IsMatch; }
        CHECK(hasMatch);
        CHECK(Compression::Lzss<>::Decompress(tokens) == std::vector<UInt8>(pattern, pattern + sizeof(pattern)));
    }
}
