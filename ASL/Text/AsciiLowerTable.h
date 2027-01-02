// ASL/Text/AsciiLowerTable.h
// 查表法 ASCII 小写转换
#ifndef ASL_TEXT_LOWER_TABLE_H
#define ASL_TEXT_LOWER_TABLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 小写转换（256 项查表）。</summary>
    /// <remarks>
    /// 查表避免逐字符比较 'A'..'Z' 的分支；对随机大小写混合的文本，
    /// 分支预测失败率明显下降。
    /// </remarks>
    class AsciiLowerTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiLowerTable() = delete;
        /// <summary>单字符小写映射（非 ASCII 字符原样返回）。</summary>
        /// <param name="ch">输入字节。</param>
        /// <returns>映射后的字节。</returns>
        [[nodiscard]] static char Map(char ch) noexcept
        {
            return static_cast<char>(Table()[static_cast<Byte>(ch)]);
        }
        /// <summary>返回小写副本。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>小写字符串。</returns>
        [[nodiscard]] static String Lower(StringView text)
        {
            String result;
            result.ResizeUninitialized(text.Length());
            const char* source = text.Data();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                result[i] = Map(source[i]);
            }
            return result;
        }
        /// <summary>原地转换，返回实际转换的字符数。</summary>
        /// <param name="data">字符缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>被改写的字符数。</returns>
        static SizeType LowerInPlace(char* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char mapped = Map(data[i]);
                if (mapped != data[i]) { ++changed; }
                data[i] = mapped;
            }
            return changed;
        }
    private:
        /// <summary>取映射表。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const Byte* Table() noexcept
        {
            static const Byte kTable[256] = {
#define ASL_LOWER_ROW(b) static_cast<Byte>(((b) >= 'A' && (b) <= 'Z') ? ((b) + 32) : (b)),
                ASL_LOWER_ROW(0)   ASL_LOWER_ROW(1)   ASL_LOWER_ROW(2)   ASL_LOWER_ROW(3)
                ASL_LOWER_ROW(4)   ASL_LOWER_ROW(5)   ASL_LOWER_ROW(6)   ASL_LOWER_ROW(7)
                ASL_LOWER_ROW(8)   ASL_LOWER_ROW(9)   ASL_LOWER_ROW(10)  ASL_LOWER_ROW(11)
                ASL_LOWER_ROW(12)  ASL_LOWER_ROW(13)  ASL_LOWER_ROW(14)  ASL_LOWER_ROW(15)
                ASL_LOWER_ROW(16)  ASL_LOWER_ROW(17)  ASL_LOWER_ROW(18)  ASL_LOWER_ROW(19)
                ASL_LOWER_ROW(20)  ASL_LOWER_ROW(21)  ASL_LOWER_ROW(22)  ASL_LOWER_ROW(23)
                ASL_LOWER_ROW(24)  ASL_LOWER_ROW(25)  ASL_LOWER_ROW(26)  ASL_LOWER_ROW(27)
                ASL_LOWER_ROW(28)  ASL_LOWER_ROW(29)  ASL_LOWER_ROW(30)  ASL_LOWER_ROW(31)
                ASL_LOWER_ROW(32)  ASL_LOWER_ROW(33)  ASL_LOWER_ROW(34)  ASL_LOWER_ROW(35)
                ASL_LOWER_ROW(36)  ASL_LOWER_ROW(37)  ASL_LOWER_ROW(38)  ASL_LOWER_ROW(39)
                ASL_LOWER_ROW(40)  ASL_LOWER_ROW(41)  ASL_LOWER_ROW(42)  ASL_LOWER_ROW(43)
                ASL_LOWER_ROW(44)  ASL_LOWER_ROW(45)  ASL_LOWER_ROW(46)  ASL_LOWER_ROW(47)
                ASL_LOWER_ROW(48)  ASL_LOWER_ROW(49)  ASL_LOWER_ROW(50)  ASL_LOWER_ROW(51)
                ASL_LOWER_ROW(52)  ASL_LOWER_ROW(53)  ASL_LOWER_ROW(54)  ASL_LOWER_ROW(55)
                ASL_LOWER_ROW(56)  ASL_LOWER_ROW(57)  ASL_LOWER_ROW(58)  ASL_LOWER_ROW(59)
                ASL_LOWER_ROW(60)  ASL_LOWER_ROW(61)  ASL_LOWER_ROW(62)  ASL_LOWER_ROW(63)
                ASL_LOWER_ROW(64)  ASL_LOWER_ROW(65)  ASL_LOWER_ROW(66)  ASL_LOWER_ROW(67)
                ASL_LOWER_ROW(68)  ASL_LOWER_ROW(69)  ASL_LOWER_ROW(70)  ASL_LOWER_ROW(71)
                ASL_LOWER_ROW(72)  ASL_LOWER_ROW(73)  ASL_LOWER_ROW(74)  ASL_LOWER_ROW(75)
                ASL_LOWER_ROW(76)  ASL_LOWER_ROW(77)  ASL_LOWER_ROW(78)  ASL_LOWER_ROW(79)
                ASL_LOWER_ROW(80)  ASL_LOWER_ROW(81)  ASL_LOWER_ROW(82)  ASL_LOWER_ROW(83)
                ASL_LOWER_ROW(84)  ASL_LOWER_ROW(85)  ASL_LOWER_ROW(86)  ASL_LOWER_ROW(87)
                ASL_LOWER_ROW(88)  ASL_LOWER_ROW(89)  ASL_LOWER_ROW(90)  ASL_LOWER_ROW(91)
                ASL_LOWER_ROW(92)  ASL_LOWER_ROW(93)  ASL_LOWER_ROW(94)  ASL_LOWER_ROW(95)
                ASL_LOWER_ROW(96)  ASL_LOWER_ROW(97)  ASL_LOWER_ROW(98)  ASL_LOWER_ROW(99)
                ASL_LOWER_ROW(100) ASL_LOWER_ROW(101) ASL_LOWER_ROW(102) ASL_LOWER_ROW(103)
                ASL_LOWER_ROW(104) ASL_LOWER_ROW(105) ASL_LOWER_ROW(106) ASL_LOWER_ROW(107)
                ASL_LOWER_ROW(108) ASL_LOWER_ROW(109) ASL_LOWER_ROW(110) ASL_LOWER_ROW(111)
                ASL_LOWER_ROW(112) ASL_LOWER_ROW(113) ASL_LOWER_ROW(114) ASL_LOWER_ROW(115)
                ASL_LOWER_ROW(116) ASL_LOWER_ROW(117) ASL_LOWER_ROW(118) ASL_LOWER_ROW(119)
                ASL_LOWER_ROW(120) ASL_LOWER_ROW(121) ASL_LOWER_ROW(122) ASL_LOWER_ROW(123)
                ASL_LOWER_ROW(124) ASL_LOWER_ROW(125) ASL_LOWER_ROW(126) ASL_LOWER_ROW(127)
                ASL_LOWER_ROW(128) ASL_LOWER_ROW(129) ASL_LOWER_ROW(130) ASL_LOWER_ROW(131)
                ASL_LOWER_ROW(132) ASL_LOWER_ROW(133) ASL_LOWER_ROW(134) ASL_LOWER_ROW(135)
                ASL_LOWER_ROW(136) ASL_LOWER_ROW(137) ASL_LOWER_ROW(138) ASL_LOWER_ROW(139)
                ASL_LOWER_ROW(140) ASL_LOWER_ROW(141) ASL_LOWER_ROW(142) ASL_LOWER_ROW(143)
                ASL_LOWER_ROW(144) ASL_LOWER_ROW(145) ASL_LOWER_ROW(146) ASL_LOWER_ROW(147)
                ASL_LOWER_ROW(148) ASL_LOWER_ROW(149) ASL_LOWER_ROW(150) ASL_LOWER_ROW(151)
                ASL_LOWER_ROW(152) ASL_LOWER_ROW(153) ASL_LOWER_ROW(154) ASL_LOWER_ROW(155)
                ASL_LOWER_ROW(156) ASL_LOWER_ROW(157) ASL_LOWER_ROW(158) ASL_LOWER_ROW(159)
                ASL_LOWER_ROW(160) ASL_LOWER_ROW(161) ASL_LOWER_ROW(162) ASL_LOWER_ROW(163)
                ASL_LOWER_ROW(164) ASL_LOWER_ROW(165) ASL_LOWER_ROW(166) ASL_LOWER_ROW(167)
                ASL_LOWER_ROW(168) ASL_LOWER_ROW(169) ASL_LOWER_ROW(170) ASL_LOWER_ROW(171)
                ASL_LOWER_ROW(172) ASL_LOWER_ROW(173) ASL_LOWER_ROW(174) ASL_LOWER_ROW(175)
                ASL_LOWER_ROW(176) ASL_LOWER_ROW(177) ASL_LOWER_ROW(178) ASL_LOWER_ROW(179)
                ASL_LOWER_ROW(180) ASL_LOWER_ROW(181) ASL_LOWER_ROW(182) ASL_LOWER_ROW(183)
                ASL_LOWER_ROW(184) ASL_LOWER_ROW(185) ASL_LOWER_ROW(186) ASL_LOWER_ROW(187)
                ASL_LOWER_ROW(188) ASL_LOWER_ROW(189) ASL_LOWER_ROW(190) ASL_LOWER_ROW(191)
                ASL_LOWER_ROW(192) ASL_LOWER_ROW(193) ASL_LOWER_ROW(194) ASL_LOWER_ROW(195)
                ASL_LOWER_ROW(196) ASL_LOWER_ROW(197) ASL_LOWER_ROW(198) ASL_LOWER_ROW(199)
                ASL_LOWER_ROW(200) ASL_LOWER_ROW(201) ASL_LOWER_ROW(202) ASL_LOWER_ROW(203)
                ASL_LOWER_ROW(204) ASL_LOWER_ROW(205) ASL_LOWER_ROW(206) ASL_LOWER_ROW(207)
                ASL_LOWER_ROW(208) ASL_LOWER_ROW(209) ASL_LOWER_ROW(210) ASL_LOWER_ROW(211)
                ASL_LOWER_ROW(212) ASL_LOWER_ROW(213) ASL_LOWER_ROW(214) ASL_LOWER_ROW(215)
                ASL_LOWER_ROW(216) ASL_LOWER_ROW(217) ASL_LOWER_ROW(218) ASL_LOWER_ROW(219)
                ASL_LOWER_ROW(220) ASL_LOWER_ROW(221) ASL_LOWER_ROW(222) ASL_LOWER_ROW(223)
                ASL_LOWER_ROW(224) ASL_LOWER_ROW(225) ASL_LOWER_ROW(226) ASL_LOWER_ROW(227)
                ASL_LOWER_ROW(228) ASL_LOWER_ROW(229) ASL_LOWER_ROW(230) ASL_LOWER_ROW(231)
                ASL_LOWER_ROW(232) ASL_LOWER_ROW(233) ASL_LOWER_ROW(234) ASL_LOWER_ROW(235)
                ASL_LOWER_ROW(236) ASL_LOWER_ROW(237) ASL_LOWER_ROW(238) ASL_LOWER_ROW(239)
                ASL_LOWER_ROW(240) ASL_LOWER_ROW(241) ASL_LOWER_ROW(242) ASL_LOWER_ROW(243)
                ASL_LOWER_ROW(244) ASL_LOWER_ROW(245) ASL_LOWER_ROW(246) ASL_LOWER_ROW(247)
                ASL_LOWER_ROW(248) ASL_LOWER_ROW(249) ASL_LOWER_ROW(250) ASL_LOWER_ROW(251)
                ASL_LOWER_ROW(252) ASL_LOWER_ROW(253) ASL_LOWER_ROW(254) ASL_LOWER_ROW(255)
#undef ASL_LOWER_ROW
            };
            return kTable;
        }
    };
}
#endif  // ASL_TEXT_LOWER_TABLE_H
