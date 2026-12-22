// ASL/Algorithms/PopCountTable.h
// 查表法位计数（8 位表 + 字级批量）
#ifndef ASL_ALGORITHMS_POPCOUNTTABLE_H
#define ASL_ALGORITHMS_POPCOUNTTABLE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>基于 256 项查表的置位位计数。</summary>
    /// <remarks>
    /// 表是编译期常量，查表比逐位移位更适合"输入随机、分支难预测"的场景；
    /// 批量接口按字节展开 8 次，方便编译器消除循环开销。
    /// </remarks>
    class PopCountTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PopCountTable() = delete;
        /// <summary>取单字节的置位个数。</summary>
        /// <param name="value">字节值。</param>
        /// <returns>0-8。</returns>
        [[nodiscard]] static UInt32 ByteCount(Byte value) noexcept
        {
            return Table()[value];
        }
        /// <summary>统计 64 位整数的置位个数。</summary>
        /// <param name="value">待统计数据。</param>
        /// <returns>0-64。</returns>
        [[nodiscard]] static UInt32 Count(UInt64 value) noexcept
        {
            UInt32 total = 0;
            for (int i = 0; i < 8; ++i)
            {
                total += Table()[static_cast<Byte>(value & 0xFFu)];
                value >>= 8;
            }
            return total;
        }
        /// <summary>批量统计并累加。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>全部元素的置位总数。</returns>
        [[nodiscard]] static UInt64 Sum(const UInt64* values, SizeType count)
        {
            if (values == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += Count(values[i]);
            }
            return total;
        }
        /// <summary>统计字节序列的置位总数（逐字节查表）。</summary>
        /// <param name="bytes">字节数组。</param>
        /// <param name="count">字节数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static UInt64 SumBytes(const Byte* bytes, SizeType count)
        {
            if (bytes == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += Table()[bytes[i]];
            }
            return total;
        }
    private:
        /// <summary>构造 256 项字节位计数表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const Byte* Table() noexcept
        {
            static const Byte kTable[256] = {
#define ASL_POPCOUNT_ROW(b)                                                    \
    static_cast<Byte>(((b) & 1u) + (((b) >> 1) & 1u) + (((b) >> 2) & 1u)       \
        + (((b) >> 3) & 1u) + (((b) >> 4) & 1u) + (((b) >> 5) & 1u)            \
        + (((b) >> 6) & 1u) + (((b) >> 7) & 1u)),
                ASL_POPCOUNT_ROW(0)  ASL_POPCOUNT_ROW(1)  ASL_POPCOUNT_ROW(2)  ASL_POPCOUNT_ROW(3)
                ASL_POPCOUNT_ROW(4)  ASL_POPCOUNT_ROW(5)  ASL_POPCOUNT_ROW(6)  ASL_POPCOUNT_ROW(7)
                ASL_POPCOUNT_ROW(8)  ASL_POPCOUNT_ROW(9)  ASL_POPCOUNT_ROW(10) ASL_POPCOUNT_ROW(11)
                ASL_POPCOUNT_ROW(12) ASL_POPCOUNT_ROW(13) ASL_POPCOUNT_ROW(14) ASL_POPCOUNT_ROW(15)
                ASL_POPCOUNT_ROW(16) ASL_POPCOUNT_ROW(17) ASL_POPCOUNT_ROW(18) ASL_POPCOUNT_ROW(19)
                ASL_POPCOUNT_ROW(20) ASL_POPCOUNT_ROW(21) ASL_POPCOUNT_ROW(22) ASL_POPCOUNT_ROW(23)
                ASL_POPCOUNT_ROW(24) ASL_POPCOUNT_ROW(25) ASL_POPCOUNT_ROW(26) ASL_POPCOUNT_ROW(27)
                ASL_POPCOUNT_ROW(28) ASL_POPCOUNT_ROW(29) ASL_POPCOUNT_ROW(30) ASL_POPCOUNT_ROW(31)
                ASL_POPCOUNT_ROW(32) ASL_POPCOUNT_ROW(33) ASL_POPCOUNT_ROW(34) ASL_POPCOUNT_ROW(35)
                ASL_POPCOUNT_ROW(36) ASL_POPCOUNT_ROW(37) ASL_POPCOUNT_ROW(38) ASL_POPCOUNT_ROW(39)
                ASL_POPCOUNT_ROW(40) ASL_POPCOUNT_ROW(41) ASL_POPCOUNT_ROW(42) ASL_POPCOUNT_ROW(43)
                ASL_POPCOUNT_ROW(44) ASL_POPCOUNT_ROW(45) ASL_POPCOUNT_ROW(46) ASL_POPCOUNT_ROW(47)
                ASL_POPCOUNT_ROW(48) ASL_POPCOUNT_ROW(49) ASL_POPCOUNT_ROW(50) ASL_POPCOUNT_ROW(51)
                ASL_POPCOUNT_ROW(52) ASL_POPCOUNT_ROW(53) ASL_POPCOUNT_ROW(54) ASL_POPCOUNT_ROW(55)
                ASL_POPCOUNT_ROW(56) ASL_POPCOUNT_ROW(57) ASL_POPCOUNT_ROW(58) ASL_POPCOUNT_ROW(59)
                ASL_POPCOUNT_ROW(60) ASL_POPCOUNT_ROW(61) ASL_POPCOUNT_ROW(62) ASL_POPCOUNT_ROW(63)
                ASL_POPCOUNT_ROW(64) ASL_POPCOUNT_ROW(65) ASL_POPCOUNT_ROW(66) ASL_POPCOUNT_ROW(67)
                ASL_POPCOUNT_ROW(68) ASL_POPCOUNT_ROW(69) ASL_POPCOUNT_ROW(70) ASL_POPCOUNT_ROW(71)
                ASL_POPCOUNT_ROW(72) ASL_POPCOUNT_ROW(73) ASL_POPCOUNT_ROW(74) ASL_POPCOUNT_ROW(75)
                ASL_POPCOUNT_ROW(76) ASL_POPCOUNT_ROW(77) ASL_POPCOUNT_ROW(78) ASL_POPCOUNT_ROW(79)
                ASL_POPCOUNT_ROW(80) ASL_POPCOUNT_ROW(81) ASL_POPCOUNT_ROW(82) ASL_POPCOUNT_ROW(83)
                ASL_POPCOUNT_ROW(84) ASL_POPCOUNT_ROW(85) ASL_POPCOUNT_ROW(86) ASL_POPCOUNT_ROW(87)
                ASL_POPCOUNT_ROW(88) ASL_POPCOUNT_ROW(89) ASL_POPCOUNT_ROW(90) ASL_POPCOUNT_ROW(91)
                ASL_POPCOUNT_ROW(92) ASL_POPCOUNT_ROW(93) ASL_POPCOUNT_ROW(94) ASL_POPCOUNT_ROW(95)
                ASL_POPCOUNT_ROW(96) ASL_POPCOUNT_ROW(97) ASL_POPCOUNT_ROW(98) ASL_POPCOUNT_ROW(99)
                ASL_POPCOUNT_ROW(100) ASL_POPCOUNT_ROW(101) ASL_POPCOUNT_ROW(102) ASL_POPCOUNT_ROW(103)
                ASL_POPCOUNT_ROW(104) ASL_POPCOUNT_ROW(105) ASL_POPCOUNT_ROW(106) ASL_POPCOUNT_ROW(107)
                ASL_POPCOUNT_ROW(108) ASL_POPCOUNT_ROW(109) ASL_POPCOUNT_ROW(110) ASL_POPCOUNT_ROW(111)
                ASL_POPCOUNT_ROW(112) ASL_POPCOUNT_ROW(113) ASL_POPCOUNT_ROW(114) ASL_POPCOUNT_ROW(115)
                ASL_POPCOUNT_ROW(116) ASL_POPCOUNT_ROW(117) ASL_POPCOUNT_ROW(118) ASL_POPCOUNT_ROW(119)
                ASL_POPCOUNT_ROW(120) ASL_POPCOUNT_ROW(121) ASL_POPCOUNT_ROW(122) ASL_POPCOUNT_ROW(123)
                ASL_POPCOUNT_ROW(124) ASL_POPCOUNT_ROW(125) ASL_POPCOUNT_ROW(126) ASL_POPCOUNT_ROW(127)
                ASL_POPCOUNT_ROW(128) ASL_POPCOUNT_ROW(129) ASL_POPCOUNT_ROW(130) ASL_POPCOUNT_ROW(131)
                ASL_POPCOUNT_ROW(132) ASL_POPCOUNT_ROW(133) ASL_POPCOUNT_ROW(134) ASL_POPCOUNT_ROW(135)
                ASL_POPCOUNT_ROW(136) ASL_POPCOUNT_ROW(137) ASL_POPCOUNT_ROW(138) ASL_POPCOUNT_ROW(139)
                ASL_POPCOUNT_ROW(140) ASL_POPCOUNT_ROW(141) ASL_POPCOUNT_ROW(142) ASL_POPCOUNT_ROW(143)
                ASL_POPCOUNT_ROW(144) ASL_POPCOUNT_ROW(145) ASL_POPCOUNT_ROW(146) ASL_POPCOUNT_ROW(147)
                ASL_POPCOUNT_ROW(148) ASL_POPCOUNT_ROW(149) ASL_POPCOUNT_ROW(150) ASL_POPCOUNT_ROW(151)
                ASL_POPCOUNT_ROW(152) ASL_POPCOUNT_ROW(153) ASL_POPCOUNT_ROW(154) ASL_POPCOUNT_ROW(155)
                ASL_POPCOUNT_ROW(156) ASL_POPCOUNT_ROW(157) ASL_POPCOUNT_ROW(158) ASL_POPCOUNT_ROW(159)
                ASL_POPCOUNT_ROW(160) ASL_POPCOUNT_ROW(161) ASL_POPCOUNT_ROW(162) ASL_POPCOUNT_ROW(163)
                ASL_POPCOUNT_ROW(164) ASL_POPCOUNT_ROW(165) ASL_POPCOUNT_ROW(166) ASL_POPCOUNT_ROW(167)
                ASL_POPCOUNT_ROW(168) ASL_POPCOUNT_ROW(169) ASL_POPCOUNT_ROW(170) ASL_POPCOUNT_ROW(171)
                ASL_POPCOUNT_ROW(172) ASL_POPCOUNT_ROW(173) ASL_POPCOUNT_ROW(174) ASL_POPCOUNT_ROW(175)
                ASL_POPCOUNT_ROW(176) ASL_POPCOUNT_ROW(177) ASL_POPCOUNT_ROW(178) ASL_POPCOUNT_ROW(179)
                ASL_POPCOUNT_ROW(180) ASL_POPCOUNT_ROW(181) ASL_POPCOUNT_ROW(182) ASL_POPCOUNT_ROW(183)
                ASL_POPCOUNT_ROW(184) ASL_POPCOUNT_ROW(185) ASL_POPCOUNT_ROW(186) ASL_POPCOUNT_ROW(187)
                ASL_POPCOUNT_ROW(188) ASL_POPCOUNT_ROW(189) ASL_POPCOUNT_ROW(190) ASL_POPCOUNT_ROW(191)
                ASL_POPCOUNT_ROW(192) ASL_POPCOUNT_ROW(193) ASL_POPCOUNT_ROW(194) ASL_POPCOUNT_ROW(195)
                ASL_POPCOUNT_ROW(196) ASL_POPCOUNT_ROW(197) ASL_POPCOUNT_ROW(198) ASL_POPCOUNT_ROW(199)
                ASL_POPCOUNT_ROW(200) ASL_POPCOUNT_ROW(201) ASL_POPCOUNT_ROW(202) ASL_POPCOUNT_ROW(203)
                ASL_POPCOUNT_ROW(204) ASL_POPCOUNT_ROW(205) ASL_POPCOUNT_ROW(206) ASL_POPCOUNT_ROW(207)
                ASL_POPCOUNT_ROW(208) ASL_POPCOUNT_ROW(209) ASL_POPCOUNT_ROW(210) ASL_POPCOUNT_ROW(211)
                ASL_POPCOUNT_ROW(212) ASL_POPCOUNT_ROW(213) ASL_POPCOUNT_ROW(214) ASL_POPCOUNT_ROW(215)
                ASL_POPCOUNT_ROW(216) ASL_POPCOUNT_ROW(217) ASL_POPCOUNT_ROW(218) ASL_POPCOUNT_ROW(219)
                ASL_POPCOUNT_ROW(220) ASL_POPCOUNT_ROW(221) ASL_POPCOUNT_ROW(222) ASL_POPCOUNT_ROW(223)
                ASL_POPCOUNT_ROW(224) ASL_POPCOUNT_ROW(225) ASL_POPCOUNT_ROW(226) ASL_POPCOUNT_ROW(227)
                ASL_POPCOUNT_ROW(228) ASL_POPCOUNT_ROW(229) ASL_POPCOUNT_ROW(230) ASL_POPCOUNT_ROW(231)
                ASL_POPCOUNT_ROW(232) ASL_POPCOUNT_ROW(233) ASL_POPCOUNT_ROW(234) ASL_POPCOUNT_ROW(235)
                ASL_POPCOUNT_ROW(236) ASL_POPCOUNT_ROW(237) ASL_POPCOUNT_ROW(238) ASL_POPCOUNT_ROW(239)
                ASL_POPCOUNT_ROW(240) ASL_POPCOUNT_ROW(241) ASL_POPCOUNT_ROW(242) ASL_POPCOUNT_ROW(243)
                ASL_POPCOUNT_ROW(244) ASL_POPCOUNT_ROW(245) ASL_POPCOUNT_ROW(246) ASL_POPCOUNT_ROW(247)
                ASL_POPCOUNT_ROW(248) ASL_POPCOUNT_ROW(249) ASL_POPCOUNT_ROW(250) ASL_POPCOUNT_ROW(251)
                ASL_POPCOUNT_ROW(252) ASL_POPCOUNT_ROW(253) ASL_POPCOUNT_ROW(254) ASL_POPCOUNT_ROW(255)
#undef ASL_POPCOUNT_ROW
            };
            return kTable;
        }
    };
}
#endif  // ASL_ALGORITHMS_POPCOUNTTABLE_H
