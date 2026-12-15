// ============================================================================
//  第 591 批：QrCode 编码器
//  oracle：格式信息 BCH 已知值、容量/版本选择、定位/时序/对齐/暗模块结构、
//          格式位解码（纠错级 + 掩码）、掩码范围、确定性与 ASCII 导出。
// ============================================================================
#include "../ASL/Formats/QrCode.h"

static void TestRound591()
{
    using namespace ASL;
    using namespace ASL::Formats;

    const auto makeBytes = [](Int32 count)
    {
        String text;
        for (Int32 i = 0; i < count; ++i) { text.PushBack('A'); }
        return text;
    };

    const auto encodeBytes = [&makeBytes](Int32 count, QrEccLevel ecc, QrCode& out)
    {
        const String text = makeBytes(count);
        return QrEncoder::Encode(StringView(text), ecc, out);
    };

    // 从第一份格式信息副本读回 15 位
    const auto readFormat = [](const QrCode& code)
    {
        Int32 bits = 0;
        const auto bit = [&code, &bits](Int32 index, Int32 x, Int32 y)
        {
            if (code.At(x, y)) { bits |= (1 << index); }
        };
        for (Int32 i = 0; i <= 5; ++i) { bit(i, 8, i); }
        bit(6, 8, 7);
        bit(7, 8, 8);
        bit(8, 7, 8);
        for (Int32 i = 9; i <= 14; ++i) { bit(i, 14 - i, 8); }
        return bits;
    };
    // 校验 BCH 余数为 0，并取出纠错级与掩码
    const auto checkFormat = [](Int32 bits)
    {
        Int32 value = bits ^ 0x5412;
        for (Int32 pos = 14; pos >= 10; --pos)
        {
            if ((value & (1 << pos)) != 0) { value ^= 0x537 << (pos - 10); }
        }
        return value == 0;   // 余数（低 10 位）必须为 0
    };

    CHECK_SECTION("QR591 / 格式信息与容量");
    {
        CHECK(QrEncoder::FormatBits(QrEccLevel::L, 0) == 0x77C4);
        CHECK(QrEncoder::FormatBits(QrEccLevel::M, 0) == 0x5412);
        CHECK(checkFormat(QrEncoder::FormatBits(QrEccLevel::L, 0)));
        CHECK(checkFormat(QrEncoder::FormatBits(QrEccLevel::M, 5)));
        CHECK(checkFormat(QrEncoder::FormatBits(QrEccLevel::Q, 7)));
        CHECK(checkFormat(QrEncoder::FormatBits(QrEccLevel::H, 3)));
        CHECK(QrEncoder::FormatBits(QrEccLevel::L, 0) !=
              QrEncoder::FormatBits(QrEccLevel::L, 1));

        CHECK(QrEncoder::MatrixSize(1) == 21);
        CHECK(QrEncoder::MatrixSize(2) == 25);
        CHECK(QrEncoder::MatrixSize(3) == 29);
        CHECK(QrEncoder::MatrixSize(4) == 33);
        CHECK(QrEncoder::MatrixSize(0) == 0);
        CHECK(QrEncoder::CapacityBytes(1, QrEccLevel::L) == 17);
        CHECK(QrEncoder::CapacityBytes(1, QrEccLevel::M) == 14);
        CHECK(QrEncoder::CapacityBytes(1, QrEccLevel::Q) == 11);
        CHECK(QrEncoder::CapacityBytes(1, QrEccLevel::H) == 7);
        CHECK(QrEncoder::CapacityBytes(2, QrEccLevel::L) == 32);
        CHECK(QrEncoder::CapacityBytes(3, QrEccLevel::L) == 53);
        CHECK(QrEncoder::CapacityBytes(4, QrEccLevel::L) == 78);
        CHECK(QrEncoder::CapacityBytes(4, QrEccLevel::H) == 34);
        CHECK(QrEncoder::MinVersion(17, QrEccLevel::L) == 1);
        CHECK(QrEncoder::MinVersion(18, QrEccLevel::L) == 2);
        CHECK(QrEncoder::MinVersion(32, QrEccLevel::L) == 2);
        CHECK(QrEncoder::MinVersion(33, QrEccLevel::L) == 3);
        CHECK(QrEncoder::MinVersion(53, QrEccLevel::L) == 3);
        CHECK(QrEncoder::MinVersion(54, QrEccLevel::L) == 4);
        CHECK(QrEncoder::MinVersion(78, QrEccLevel::L) == 4);
        CHECK(QrEncoder::MinVersion(79, QrEccLevel::L) == 0);
        CHECK(QrEncoder::MinVersion(7, QrEccLevel::H) == 1);
        CHECK(QrEncoder::MinVersion(8, QrEccLevel::H) == 2);
    }

    CHECK_SECTION("QR591 / 功能图案结构");
    {
        QrCode code;
        CHECK(QrEncoder::Encode(StringView("HELLO"), QrEccLevel::Q, code));
        CHECK(code.Version == 1);
        CHECK(code.Size == 21);
        CHECK(code.Ecc == QrEccLevel::Q);
        CHECK(code.Mask >= 0 && code.Mask <= 7);
        // 左上定位图案：外圈深、内圈浅、中心深；分隔符浅
        CHECK(code.At(0, 0));
        CHECK(code.At(1, 0));
        CHECK(!code.At(1, 1));
        CHECK(code.At(3, 3));
        CHECK(!code.At(7, 0));
        CHECK(!code.At(0, 7));
        // 右上 / 左下定位图案
        CHECK(code.At(20, 0));
        CHECK(code.At(0, 20));
        CHECK(code.At(14, 0));       // 右上定位图案左外圈
        CHECK(!code.At(13, 0));      // 分隔符
        // 时序图案：第 6 行/列自 8 起交替，偶数坐标深色
        CHECK(code.At(8, 6));
        CHECK(!code.At(9, 6));
        CHECK(code.At(6, 8));
        CHECK(!code.At(6, 9));
        // 暗模块（版本 1：行 13、列 8）
        CHECK(code.At(8, 13));
        // 格式信息两份副本都应能通过 BCH 校验
        CHECK(checkFormat(readFormat(code)));
        const Int32 bits = readFormat(code);
        const Int32 data = (bits ^ 0x5412) >> 10;
        CHECK((data & 7) == code.Mask);
        CHECK(((data >> 3) & 3) == 3);   // Q 级编码为 3

        QrCode version2;
        CHECK(encodeBytes(18, QrEccLevel::L, version2));
        CHECK(version2.Version == 2);
        CHECK(version2.Size == 25);
        CHECK(version2.At(18, 18));       // 对齐图案中心
        CHECK(version2.At(16, 18));       // 对齐图案外圈
        CHECK(!version2.At(17, 18));      // 内圈浅色
        CHECK(version2.At(8, 17));        // 版本 2 暗模块
        CHECK(checkFormat(readFormat(version2)));
    }

    CHECK_SECTION("QR591 / 纠错级与边界");
    {
        QrCode code;
        CHECK(encodeBytes(17, QrEccLevel::L, code));
        CHECK(code.Version == 1);
        CHECK(encodeBytes(18, QrEccLevel::L, code));
        CHECK(code.Version == 2);
        CHECK(encodeBytes(54, QrEccLevel::L, code));
        CHECK(code.Version == 4);
        CHECK(encodeBytes(78, QrEccLevel::L, code));
        CHECK(code.Version == 4);
        CHECK(!encodeBytes(79, QrEccLevel::L, code));
        CHECK(!QrEncoder::Encode(StringView(""), QrEccLevel::L, code));
        CHECK(encodeBytes(7, QrEccLevel::H, code));
        CHECK(code.Version == 1);
        CHECK(encodeBytes(8, QrEccLevel::H, code));
        CHECK(code.Version == 2);

        QrCode high;
        CHECK(encodeBytes(8, QrEccLevel::H, high));
        const Int32 data = (readFormat(high) ^ 0x5412) >> 10;
        CHECK(((data >> 3) & 3) == 2);   // H 级编码为 2
        CHECK(checkFormat(readFormat(high)));
    }

    CHECK_SECTION("QR591 / 确定性、统计与 ASCII");
    {
        QrCode first;
        QrCode second;
        CHECK(QrEncoder::Encode(StringView("https://example.com/qr"), QrEccLevel::M, first));
        CHECK(QrEncoder::Encode(StringView("https://example.com/qr"), QrEccLevel::M, second));
        CHECK(first.Size == second.Size);
        CHECK(first.Mask == second.Mask);
        CHECK(first.Modules == second.Modules);
        CHECK(first.CountDark() > 0);
        CHECK(first.CountDark() < first.Size * first.Size);
        const String art = first.ToAsciiArt();
        CHECK(art.Length() == static_cast<SizeType>(first.Size * (first.Size * 2 + 1)));
        CHECK(!first.At(-1, 0));
        CHECK(!first.At(0, first.Size));
    }
}
