#pragma once

// ============================================================================
//  ASL/Cryptography/Crc.h
//  CRC 校验族 —— 参数化 CRC-8 / CRC-16 / CRC-32 / CRC-64
//
//  为什么做成「一个参数化引擎 + 若干预设」而不是若干条专用实现
//  --------------------------------------------------------------------------
//  * CRC 的全部差异都可以用 6 个参数描述（CRC RevEng 目录的
//    width / poly / init / refin / refout / xorout 六元组），一个引擎配上
//    预设就能覆盖整族。若每条算法各写一份实现，就要各维护一份 256 项常量
//    表，手抄错一个 nibble 得到的是「看起来合理但永远对不上」的静默错误。
//  * 参数与 check 值均取自 Greg Cook 的 CRC RevEng 目录
//    （crc-catalogue：width poly init refin refout xorout check），本文件每个
//    预设的注释里都写了该条目的六元组与 check 值，便于逐条比对。
//
//  三个可选参数各自解决什么问题
//  --------------------------------------------------------------------------
//  * InitialValue（init）：寄存器预置值。历史上 CRC 是硬件移位寄存器，复位
//    值不为零；更重要的是非零初值带来「前导零不可见性」——数据前面补几个
//    0x00 不改变结果，很多帧协议靠这一点来对齐/填充。
//  * ReflectIn / ReflectOut（refin / refout）：给按 LSB-first 串行移位的
//    硬件用的等价描述。refin=true 表示每个输入字节的 8 位先反转再进移位
//    寄存器；refout=true 表示输出前把 width 位的整个寄存器反转。串行链路
//    协议（以太网、USB、iSCSI、XZ…）几乎都是两者同时为真。
//  * XorOut（xorout）：输出异或掩码。它保证「全零数据 + 全零初值」的 CRC
//    不恒为 0，从而能区分「没有校验」和「校验值恰好是 0」；CRC-32 的
//    0xFFFFFFFF 就是这一约定。
//
//  实现方式
//  --------------------------------------------------------------------------
//  * 统一走 MSB-first（正常式多项式）引擎：refin 为真时先把输入字节按位
//    反转，refout 为真时再把结果寄存器反转。这正是 Ross Williams 经典模型
//    （crcmodel 的 REFIN/REFOUT）的语义，所以任意 refin/refout 组合都能共用
//    同一张表，不必为反射版本再维护一套「反射多项式」表。
//  * 表在运行时按参数生成（256 项，按 width 掩码），不硬编码 256 项常量，
//    从根上消除手抄错误；生成代价由 Compute 的线程局部缓存和 Streaming 的
//    成员表分别分摊，常规调用不会每次都重建。
//  * header-only：所有成员函数隐式 inline，函数内 static 的线程局部缓存
//    跨 TU 唯一（ODR 保证 inline 函数内的静态局部变量只有一个实例）。
//
//  宽度限制
//  --------------------------------------------------------------------------
//  * 只支持 8 / 16 / 32 / 64。CRC 的 width 理论上可以是 3..64 的任意整数，
//    但本引擎按整字节推进（一次消费 8 位），要求 width 是 8 的倍数。其它
//    宽度抛 ArgumentOutOfRangeException，而不是静默产出一个错误结果。
//
//  与 .NET 的关系
//  --------------------------------------------------------------------------
//  * System.IO.Hashing.Crc32 / Crc64 只提供固定算法；本类是可参数化版本，
//    预设名沿用 RevEng 目录里的算法名（CRC-32/ISO-HDLC 等）。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

namespace ASL::Cryptography
{
    /// <summary>
    /// 参数化 CRC 计算器（CRC-8/16/32/64）。
    /// </summary>
    /// <remarks>
    /// 参数语义与 CRC RevEng 目录一致：poly 用正常式（MSB-first）表示，
    /// 例如 CRC-32 的 0x04C11DB7、CRC-32C 的 0x1EDC6F41，而不是它们反射后
    /// 的 0xEDB88320 / 0x82F63B78。反射由 ReflectIn / ReflectOut 表达。
    /// </remarks>
    class Crc final
    {
    private:
        /// <summary>按参数生成的 256 项查找表及其派生常量。</summary>
        /// <remarks>
        /// 定义在类的开头，因为嵌套的 Streaming 要把它作为成员类型使用；
        /// 实现细节不外露（private）。
        /// </remarks>
        struct Table final
        {
            /// <summary>表项，均已按 Mask 掩码。</summary>
            UInt64 Entries[256];

            /// <summary>width 位全 1 的掩码。</summary>
            UInt64 Mask;

            /// <summary>width - 8：取寄存器最高字节所需的右移位数。</summary>
            UInt32 Shift;
        };

    public:
        /// <summary>CRC 算法参数（对应 CRC RevEng 目录的六元组）。</summary>
        struct Parameters final
        {
            /// <summary>寄存器宽度，仅支持 8 / 16 / 32 / 64。</summary>
            UInt8 Width;

            /// <summary>生成多项式，正常式（MSB-first），不含最高位的 x^width 项。</summary>
            /// <remarks>
            /// 正常式是「显式写了 x^16 项」的写法，例如 CRC-16/ARC 写作
            /// 0x8005 表示 x^16 + x^15 + x^2 + 1；反射式 0xA001 不作为输入。
            /// </remarks>
            UInt64 Polynomial;

            /// <summary>寄存器初值。</summary>
            UInt64 InitialValue;

            /// <summary>输出异或掩码。</summary>
            UInt64 XorOut;

            /// <summary>true 表示每个输入字节先按位反转（refin）。</summary>
            bool ReflectIn;

            /// <summary>true 表示输出前把 width 位寄存器整体反转（refout）。</summary>
            bool ReflectOut;
        };

        /// <summary>禁用实例化：全部能力都是静态函数或嵌套的 Streaming。</summary>
        Crc() = delete;

        // --------------------------------------------------------------------
        //  一步式
        // --------------------------------------------------------------------

        /// <summary>对一段连续内存计算 CRC。</summary>
        /// <param name="p">算法参数。</param>
        /// <param name="data">数据起点；length 为 0 时可为 nullptr。</param>
        /// <param name="length">数据字节数。</param>
        /// <returns>width 位有效、高位为 0 的校验值。</returns>
        /// <exception cref="Runtime::ArgumentOutOfRangeException">Width 不是 8/16/32/64。</exception>
        /// <remarks>
        /// 这里故意没有标 noexcept：Width 非法时必须抛异常把问题暴露出来。
        /// 若标了 noexcept，抛出会直接 std::terminate，调用方连参数名都看不到，
        /// 反而比明确声明「可能抛」更难排查。
        /// </remarks>
        [[nodiscard]] static UInt64 Compute(const Parameters& p, const void* data, SizeType length)
        {
            const Table& table = AcquireTable(p);
            const UInt64 initial = p.InitialValue & table.Mask;
            const UInt64 crc = UpdateBytes(table, p.ReflectIn, initial,
                                          static_cast<const Byte*>(data), length);
            return Finish(p, table, crc);
        }

        // --------------------------------------------------------------------
        //  流式
        // --------------------------------------------------------------------

        /// <summary>流式 CRC：可把任意多个分片依次喂进来。</summary>
        /// <remarks>
        /// 语义与「把所有分片拼起来再算一次」完全等价；表在构造时按参数
        /// 生成一次，之后每次 Update 只做查表，不重复付建表代价。
        /// 对象自身不持有任何共享状态，可以在线程间传递（不要并发调用）。
        /// </remarks>
        class Streaming final
        {
        public:
            /// <summary>按参数初始化寄存器并生成查找表。</summary>
            /// <param name="p">算法参数。</param>
            /// <exception cref="Runtime::ArgumentOutOfRangeException">Width 不是 8/16/32/64。</exception>
            /// <remarks>同 Compute：为了能抛异常，这里不标 noexcept。</remarks>
            explicit Streaming(const Parameters& p)
                : parameters_(p),
                  register_(0)
            {
                ValidateWidth(p.Width);
                BuildTable(p, table_);
                register_ = p.InitialValue & table_.Mask;
            }

            /// <summary>追加一段数据。</summary>
            /// <param name="data">数据起点；length 为 0 时可为 nullptr。</param>
            /// <param name="length">数据字节数。</param>
            void Update(const void* data, SizeType length) noexcept
            {
                register_ = UpdateBytes(table_, parameters_.ReflectIn, register_,
                                        static_cast<const Byte*>(data), length);
            }

            /// <summary>取得当前校验值。</summary>
            /// <returns>width 位有效、高位为 0 的校验值。</returns>
            /// <remarks>
            /// 纯函数：不改变内部寄存器，可以在任意时刻反复调用（例如边收边
            /// 比对），之后继续 Update 仍从同一状态往后推进。
            /// </remarks>
            [[nodiscard]] UInt64 Final() const noexcept
            {
                return Finish(parameters_, table_, register_);
            }

        private:
            /// <summary>按参数生成的查找表。</summary>
            Table table_;

            /// <summary>构造时传入的参数（Final 需要 ReflectOut / XorOut / Width）。</summary>
            Parameters parameters_;

            /// <summary>当前寄存器值，始终已按 width 掩码。</summary>
            UInt64 register_;
        };

        // --------------------------------------------------------------------
        //  常用预设
        //
        //  每条都注明 CRC RevEng 目录的六元组与 check 值（对 ASCII "123456789"
        //  的计算结果），check 值是这些预设的唯一验收依据。
        // --------------------------------------------------------------------

        /// <summary>CRC-32/ISO-HDLC：以太网 FCS、ZIP、gzip、PNG。</summary>
        /// <returns>width=32 poly=0x04C11DB7 init=0xFFFFFFFF refin=true refout=true xorout=0xFFFFFFFF check=0xCBF43926。</returns>
        [[nodiscard]] static Parameters Crc32IsoHdlc() noexcept
        {
            return Parameters{32, 0x04C11DB7ull, 0xFFFFFFFFull, 0xFFFFFFFFull, true, true};
        }

        /// <summary>CRC-32C（Castagnoli）：iSCSI、ext4、Btrfs、SSE4.2 crc32 指令。</summary>
        /// <returns>width=32 poly=0x1EDC6F41 init=0xFFFFFFFF refin=true refout=true xorout=0xFFFFFFFF check=0xE3069283。</returns>
        [[nodiscard]] static Parameters Crc32c() noexcept
        {
            return Parameters{32, 0x1EDC6F41ull, 0xFFFFFFFFull, 0xFFFFFFFFull, true, true};
        }

        /// <summary>CRC-16/ARC（IBM）：老式磁盘控制器与大量工控协议。</summary>
        /// <returns>width=16 poly=0x8005 init=0x0000 refin=true refout=true xorout=0x0000 check=0xBB3D。</returns>
        [[nodiscard]] static Parameters Crc16Arc() noexcept
        {
            return Parameters{16, 0x8005ull, 0x0000ull, 0x0000ull, true, true};
        }

        /// <summary>CRC-16/CCITT-FALSE：X.25/HDLC 的常见「非反射」变体。</summary>
        /// <returns>width=16 poly=0x1021 init=0xFFFF refin=false refout=false xorout=0x0000 check=0x29B1。</returns>
        [[nodiscard]] static Parameters Crc16CcittFalse() noexcept
        {
            return Parameters{16, 0x1021ull, 0xFFFFull, 0x0000ull, false, false};
        }

        /// <summary>CRC-64/XZ：xz 容器与 7-Zip 使用的 CRC-64（ECMA-182 多项式）。</summary>
        /// <returns>width=64 poly=0x42F0E1EBA9EA3693 init=0xFFFFFFFFFFFFFFFF refin=true refout=true xorout=0xFFFFFFFFFFFFFFFF check=0x995DC9BBDF1939FA。</returns>
        [[nodiscard]] static Parameters Crc64Xz() noexcept
        {
            return Parameters{64, 0x42F0E1EBA9EA3693ull, 0xFFFFFFFFFFFFFFFFull,
                              0xFFFFFFFFFFFFFFFFull, true, true};
        }

        /// <summary>CRC-8：poly 0x07，SMBus PEC / 1-Wire / MIFARE 等使用（与 CRC-8/ATM 同参数）。</summary>
        /// <returns>width=8 poly=0x07 init=0x00 refin=false refout=false xorout=0x00 check=0xF4。</returns>
        [[nodiscard]] static Parameters Crc8() noexcept
        {
            return Parameters{8, 0x07ull, 0x00ull, 0x00ull, false, false};
        }

    private:
        /// <summary>width 对应的低位掩码。</summary>
        /// <param name="width">寄存器宽度。</param>
        /// <returns>低 width 位全 1。</returns>
        [[nodiscard]] static UInt64 MaskForWidth(UInt8 width) noexcept
        {
            if (width >= 64)
            {
                // 避免 1 << 64 的未定义行为；64 位宽就是全 1。
                return ~static_cast<UInt64>(0);
            }
            return (static_cast<UInt64>(1) << width) - 1ull;
        }

        /// <summary>校验宽度并抛异常。</summary>
        /// <param name="width">待校验的宽度。</param>
        /// <exception cref="Runtime::ArgumentOutOfRangeException">不是 8/16/32/64。</exception>
        static void ValidateWidth(UInt8 width)
        {
            if (width != 8 && width != 16 && width != 32 && width != 64)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("Width");
            }
        }

        /// <summary>按参数生成查找表（表项 i 表示「先吃 i 这个字节、后续补 8 个 0」的余数）。</summary>
        /// <param name="p">算法参数；调用前 Width 必须已校验。</param>
        /// <param name="table">输出表。</param>
        /// <remarks>
        /// 这里用正常式多项式做 MSB-first 移位：每轮看寄存器最高位，置位就
        /// 左移后异或多项式，否则只左移；每次都与掩码，保证结果不超过 width。
        /// 索引 i 先左移到寄存器顶部（i &lt;&lt; (width - 8)），正是「该字节占据
        /// 寄存器高 8 位」的含义。
        /// </remarks>
        static void BuildTable(const Parameters& p, Table& table) noexcept
        {
            table.Mask = MaskForWidth(p.Width);
            table.Shift = static_cast<UInt32>(p.Width) - 8u;

            const UInt64 polynomial = p.Polynomial & table.Mask;
            const UInt64 topBit = static_cast<UInt64>(1) << (static_cast<UInt32>(p.Width) - 1u);

            for (UInt32 index = 0; index < 256u; ++index)
            {
                UInt64 value = static_cast<UInt64>(index) << table.Shift;
                for (UInt32 bit = 0; bit < 8u; ++bit)
                {
                    if ((value & topBit) != 0)
                    {
                        value = ((value << 1) ^ polynomial) & table.Mask;
                    }
                    else
                    {
                        value = (value << 1) & table.Mask;
                    }
                }
                table.Entries[index] = value;
            }
        }

        /// <summary>按字节推进寄存器。</summary>
        /// <param name="table">查找表。</param>
        /// <param name="reflectIn">是否先反转输入字节。</param>
        /// <param name="crc">当前寄存器值。</param>
        /// <param name="bytes">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>更新后的寄存器值（已掩码）。</returns>
        [[nodiscard]] static UInt64 UpdateBytes(const Table& table, bool reflectIn, UInt64 crc,
                                                const Byte* bytes, SizeType length) noexcept
        {
            if (bytes == nullptr || length == 0)
            {
                return crc;
            }
            for (SizeType position = 0; position < length; ++position)
            {
                // refin：把字节的位序翻过来再进 MSB-first 引擎，等价于硬件
                // 按 LSB-first 移位；这样无论反射与否都只需要一张表。
                const Byte input = reflectIn ? ReverseByte(bytes[position]) : bytes[position];
                const UInt32 slot = static_cast<UInt32>(((crc >> table.Shift) ^ input) & 0xFFu);
                crc = ((crc << 8) & table.Mask) ^ table.Entries[slot];
            }
            return crc;
        }

        /// <summary>输出变换：按 refout 反转，再异或 xorout 并掩码。</summary>
        /// <param name="p">算法参数。</param>
        /// <param name="table">查找表（提供掩码）。</param>
        /// <param name="crc">寄存器值。</param>
        /// <returns>最终校验值。</returns>
        [[nodiscard]] static UInt64 Finish(const Parameters& p, const Table& table, UInt64 crc) noexcept
        {
            UInt64 value = crc;
            if (p.ReflectOut)
            {
                value = ReverseBits(value, p.Width);
            }
            return (value ^ p.XorOut) & table.Mask;
        }

        /// <summary>按 width 取局部缓存里的表；参数变化时重建。</summary>
        /// <param name="p">算法参数。</param>
        /// <returns>表引用（线程局部，生命周期随线程）。</returns>
        /// <remarks>
        /// 用 thread_local 而不是带锁的全局缓存：CRC 常在收发热路径上，
        /// 每次调用抢一次互斥量会毁掉吞吐；而「同一线程反复用同一套参数」
        /// 正是绝大多数用法，缓存命中时只剩一次 6 字段比较。
        /// 表随线程销毁，不存在跨线程悬垂引用的问题。
        /// </remarks>
        [[nodiscard]] static const Table& AcquireTable(const Parameters& p)
        {
            ValidateWidth(p.Width);

            thread_local Table cachedTable{};
            thread_local Parameters cachedParameters{};
            thread_local bool cached = false;

            if (!cached || !SameParameters(cachedParameters, p))
            {
                BuildTable(p, cachedTable);
                cachedParameters = p;
                cached = true;
            }
            return cachedTable;
        }

        /// <summary>比较两组参数是否完全一致（缓存键比较）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>六个字段全等时 true。</returns>
        [[nodiscard]] static bool SameParameters(const Parameters& left, const Parameters& right) noexcept
        {
            return left.Width == right.Width &&
                   left.Polynomial == right.Polynomial &&
                   left.InitialValue == right.InitialValue &&
                   left.XorOut == right.XorOut &&
                   left.ReflectIn == right.ReflectIn &&
                   left.ReflectOut == right.ReflectOut;
        }

        /// <summary>反转一个字节的 8 个位（refin 用）。</summary>
        /// <param name="value">输入字节。</param>
        /// <returns>位序翻转后的字节。</returns>
        [[nodiscard]] static Byte ReverseByte(Byte value) noexcept
        {
            // 三次「交换相邻位组」即可完成 8 位反转，比 8 次循环更快且无分支。
            UInt32 bits = value;
            bits = ((bits & 0xF0u) >> 4) | ((bits & 0x0Fu) << 4);
            bits = ((bits & 0xCCu) >> 2) | ((bits & 0x33u) << 2);
            bits = ((bits & 0xAAu) >> 1) | ((bits & 0x55u) << 1);
            return static_cast<Byte>(bits);
        }

        /// <summary>反转 64 位字中的全部位（refout 的底层操作）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位序完全翻转的 64 位值。</returns>
        [[nodiscard]] static UInt64 Reverse64(UInt64 value) noexcept
        {
            value = ((value & 0x5555555555555555ull) << 1) | ((value >> 1) & 0x5555555555555555ull);
            value = ((value & 0x3333333333333333ull) << 2) | ((value >> 2) & 0x3333333333333333ull);
            value = ((value & 0x0F0F0F0F0F0F0F0Full) << 4) | ((value >> 4) & 0x0F0F0F0F0F0F0F0Full);
            value = ((value & 0x00FF00FF00FF00FFull) << 8) | ((value >> 8) & 0x00FF00FF00FF00FFull);
            value = ((value & 0x0000FFFF0000FFFFull) << 16) | ((value >> 16) & 0x0000FFFF0000FFFFull);
            return (value << 32) | (value >> 32);
        }

        /// <summary>反转低 width 位（refout 用）。</summary>
        /// <param name="value">寄存器值，只用低 width 位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>低 width 位翻转后的值，高位为 0。</returns>
        /// <remarks>
        /// 先把整个 64 位字反转，再右移 (64 - width)：原来的低 width 位被
        /// 翻到了高 width 位，右移后正好落回低位，且高位被移出清零。
        /// </remarks>
        [[nodiscard]] static UInt64 ReverseBits(UInt64 value, UInt8 width) noexcept
        {
            const UInt64 reversed = Reverse64(value);
            return width >= 64 ? reversed : (reversed >> (64u - width));
        }

        public:
        /// <summary>查表取 4 位值的十六进制小写字符。</summary>
        /// <param name="value">低 4 位有效的值。</param>
        /// <returns>对应十六进制字符。</returns>
        [[nodiscard]] static char LoHexDigit(UInt8 value) noexcept
        {
            static constexpr char kDigits[] = "0123456789abcdef"; return kDigits[value & 0x0Fu];
        }

        /// <summary>十六进制字符转 4 位值；非法字符返回 255。</summary>
        /// <param name="value">十六进制字符。</param>
        /// <returns>0 到 15 的值或 255。</returns>
        [[nodiscard]] static UInt8 FromHexDigit(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return static_cast<UInt8>(value - '0'); }
            if (value >= 'a' && value <= 'f') { return static_cast<UInt8>(value - 'a' + 10); }
            if (value >= 'A' && value <= 'F') { return static_cast<UInt8>(value - 'A' + 10); }
            return 255u;
        }

        /// <summary>分支友好的十进制位数计算（按 10 的幂二分）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <returns>十进制位数，0 返回 1。</returns>
        [[nodiscard]] static SizeType DecimalDigits(UInt64 value) noexcept
        {
            if (value < 10ull) { return 1; }
            SizeType digits = 1;
            UInt64 threshold = 10ull;
            while (value >= threshold && threshold <= 10000000000000000000ull / 10ull)
            {
                ++digits;
                threshold *= 10ull;
            }
            return digits;
        }

        /// <summary>把无符号整数写成十进制字节序列（不写结尾空字符）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">缓冲区容量。</param>
        /// <returns>实际写入字符数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            const SizeType digits = DecimalDigits(value);
            if (digits > capacity) { return 0; }
            for (SizeType i = digits; i > 0; --i)
            {
                output[i - 1] = static_cast<char>('0' + value % 10ull);
                value /= 10ull;
            }
            return digits;
        }

        /// <summary>解析十进制数字前缀，遇到非数字停止。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费的字符数。</returns>
        [[nodiscard]] static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
        {
            value = 0;
            if (text == nullptr) { return 0; }
            SizeType index = 0;
            for (; index < length; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { break; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { break; }
                value = value * 10ull + digit;
            }
            return index;
        }

    };
}  // namespace ASL::Cryptography
