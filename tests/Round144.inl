// ============================================================================
//  第 144 轮：DRAM 行缓冲模拟 / SMBIOS 结构表解析
//  独立 oracle：tools/round144_oracle.py
//  * DRAM 对 Python 独立状态机 3 组 × 30 访问（含行命中/缺失/冲突）；
//  * SMBIOS 对 Python 按规范手工拼装的字节 3 组（含无字符串结构）。
//  编写期修：StringAt 返回 vector::data() 不含 NUL，非合法 C 字符串；
//  解析时把结尾 NUL 一并存入。
// ============================================================================
void TestRound144()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) DRAM 行缓冲
    {
        CHECK_SECTION("硬件144 / DRAM 行缓冲与冲突统计");
        for (const auto& c : DramCases)
        {
            Hardware::DramSimulator dram(static_cast<SizeType>(c.bankCount),
                                         static_cast<UInt64>(c.rowSize));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = static_cast<Int32>(dram.Access(static_cast<UInt64>(op.address))); }
                else if (op.kind == 1) { got = static_cast<Int32>(dram.RowHits()); }
                else if (op.kind == 2) { got = static_cast<Int32>(dram.RowMisses()); }
                else { got = static_cast<Int32>(dram.RowConflicts()); }
                CHECK(got == op.expected);
            }
            CHECK(dram.Accesses() == dram.RowHits() + dram.RowMisses() + dram.RowConflicts());
        }

        // 手工验证：1 bank、行大小 64
        Hardware::DramSimulator dram(1, 64);
        CHECK(dram.Access(0) == Hardware::DramAccessKind::RowMiss);      // 首次打开
        CHECK(dram.Access(32) == Hardware::DramAccessKind::RowHit);      // 同行
        CHECK(dram.Access(64) == Hardware::DramAccessKind::RowConflict); // 换行
        CHECK(dram.RowHits() == 1 && dram.RowMisses() == 1 && dram.RowConflicts() == 1);
        dram.Clear();
        CHECK(dram.Accesses() == 0 && dram.Access(0) == Hardware::DramAccessKind::RowMiss);

        // 两个 bank：交错地址各自独立打开
        Hardware::DramSimulator dual(2, 64);
        CHECK(dual.Access(0) == Hardware::DramAccessKind::RowMiss);    // bank 0
        CHECK(dual.Access(64) == Hardware::DramAccessKind::RowMiss);   // bank 1（不同 bank）
        CHECK(dual.Access(0) == Hardware::DramAccessKind::RowHit);     // bank 0 仍开着
    }

    // 2) SMBIOS 解析
    {
        CHECK_SECTION("硬件144 / SMBIOS 结构表解析");
        for (const auto& c : SmbiosCases)
        {
            std::vector<Hardware::SmbiosStructure> out;
            const bool ok = Hardware::SmbiosParser::Parse(c.data, static_cast<SizeType>(c.byteCount), out);
            CHECK(ok);
            CHECK(static_cast<int>(out.size()) == c.structCount);
            for (int i = 0; i < c.structCount && i < static_cast<int>(out.size()); ++i)
            {
                CHECK(out[i].Type == c.structs[i].type);
                CHECK(out[i].Handle == static_cast<UInt16>(c.structs[i].handle));
                CHECK(static_cast<int>(out[i].Strings.size()) == c.structs[i].stringCount);
            }
        }

        // 手工验证字符串内容与边界
        std::vector<Hardware::SmbiosStructure> parsed;
        // type=0, len=6, handle=0x0000, 格式化 2 字节, 字符串 "BIOS" "Vendor"
        const UInt8 blob[] = {
            0, 6, 0x00, 0x00, 0xAA, 0xBB,
            'B', 'I', 'O', 'S', 0,
            'V', 'e', 'n', 'd', 'o', 'r', 0,
            0
        };
        CHECK(Hardware::SmbiosParser::Parse(blob, sizeof(blob), parsed));
        CHECK(parsed.size() == 1);
        CHECK(parsed[0].Type == 0 && parsed[0].Handle == 0);
        CHECK(parsed[0].FormattedLength == 2);
        CHECK(parsed[0].Strings.size() == 2);
        CHECK(Hardware::SmbiosParser::StringAt(parsed[0], 0) == std::string("BIOS"));
        CHECK(Hardware::SmbiosParser::StringAt(parsed[0], 1) == std::string("Vendor"));
        CHECK(Hardware::SmbiosParser::StringAt(parsed[0], 9) == std::string(""));

        // 边界：空输入、过短、End-of-Table
        std::vector<Hardware::SmbiosStructure> none;
        CHECK(!Hardware::SmbiosParser::Parse(nullptr, 0, none));
        CHECK(!Hardware::SmbiosParser::Parse(blob, 3, none));
        const UInt8 endTable[] = {127, 4, 0, 0};
        CHECK(!Hardware::SmbiosParser::Parse(endTable, sizeof(endTable), none));
    }
}
