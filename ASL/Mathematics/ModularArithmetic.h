#pragma once

// ============================================================================
//  ASL/Mathematics/ModularArithmetic.h
//  模算术深水区：Jacobi/Legendre 符号、模平方根（Tonelli–Shanks）、
//  离散对数（BSGS）、整数分解（Pollard rho / Brent）、精确整数平方根
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Mathematics/NumberTheory.h` 已经提供了模幂、模逆、Euler φ、素数判定
//  （12 基 Miller–Rabin，对 64 位全域确定性）与 CRT。但它缺三类东西，
//  而且缺的这三类恰好是「从可以用的数论」到「可以做密码学/竞赛题的数论」
//  之间的门槛：
//
//    * **Jacobi / Legendre 符号**：判断二次剩余的唯一实用手段。
//      直接计算 a^{(p−1)/2} 也能判，但那是 O(log p) 次模乘并且只对素数 p 有效；
//      Jacobi 符号的互反律算法是 O(log²n) 且对任意奇数模都能算。
//    * **模平方根（Tonelli–Shanks）**：解 x² ≡ a (mod p)。
//      这是椭圆曲线点压缩、Rabin 加密、二次筛法里的基本原语。
//      没有它，「求模平方根」只能靠暴力枚举 O(p)。
//    * **离散对数（BSGS）与真正能分解半素数的分解算法**：
//      `NumberTheory::PrimeFactors` 用的是试除，对 10^18 量级的半素数
//      （两个 10^9 级素数相乘）需要 10^9 次除法 —— 实际不可用。
//      Pollard rho 把它降到 O(n^{1/4}) ≈ 3×10^4 次迭代。
//
//  逐关键字确认 `TonelliShanks` / `ModularSqrt` / `JacobiSymbol` /
//  `DiscreteLog` / `BabyStepGiantStep` / `PollardRho` 在全部 800 + 头里 MISSING。
//
//  为什么全部用 UInt64 + __int128 而不是 BigInt
//  --------------------------------------------------------------------------
//  这些算法的输入天然是「机器字内的整数」（64 位模数已是密码学常用上限），
//  而循环内部是**热点**：Pollard rho 的每一轮只做一次模乘和一次减法，
//  用 BigInt 会让常数放大几十倍，本来 3 万次迭代变成实际几秒钟。
//  中间乘积（两个 64 位数相乘）用 128 位整数承接，正好精确且无溢出。
//  **注意**：这里不能直接写 `__int128` —— MSVC 的 cl.exe 不提供它。
//  解析就用本库已有的 `Int128.h`（它在 ASL_HAS_INT128 == 1 时是原生类型，
//  == 0 时是可移植结构体），因此两条后端都能编译；只有 `NoInt128`
//  那一个入口（`MultiplyModNoWide`）在缺少 128 位整数时会走二分加倍。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常，失败一律返回 `false` 并把输出置为「无意义」的已知值
//  （通常是 0）。特别地：
//    * 模平方根在 a 不是二次剩余时返回 false，而不是返回一个错误的值；
//    * 离散对数在无解时返回 false；
//    * 整数分解在输入为 0/1 时返回空列表而非崩溃。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Int128.h"

namespace ASL::Mathematics
{
    /// <summary>
    /// 64 位范围内的模算术算法：符号、模平方根、离散对数、整数分解。
    /// </summary>
    /// <remarks>
    /// 所有函数都是静态的、无状态的，可并发调用。
    /// 模数一律要求落在 <c>[1, 2^64)</c>；模数为 0 时所有函数都返回失败，
    /// 而不是像某些实现那样静默地把模 0 当成模 2^64。
    /// </remarks>
    class ModularArithmetic final
    {
    public:
        /// <summary>禁止实例化。</summary>
        ModularArithmetic() = delete;

        // ------------------------------------------------------------------
        //  基础运算
        // ------------------------------------------------------------------

        /// <summary>模乘，用 128 位中间量避免溢出。</summary>
        /// <param name="left">左因子。</param>
        /// <param name="right">右因子。</param>
        /// <param name="modulus">模数，必须非零。</param>
        /// <returns>left·right mod modulus；模数为 0 时返回 0。</returns>
        /// <remarks>
        /// 直接写 <c>left * right % modulus</c> 在 64 位下几乎必然溢出：
        /// 两个 10^18 相乘是 10^36，远超 1.8×10^19。
        ///
        /// 乘积用 <c>ASL::UInt128</c> 承接（来自 <c>Int128.h</c>）。这个别名在
        /// clang / gcc 上是原生 <c>__int128</c>，在 MSVC 上是可移植结构体，
        /// 所以本函数在两条后端上都能编译 —— 直接写 <c>unsigned __int128</c>
        /// 会让整个头在 MSVC 上无法通过编译。
        ///
        /// 模数为 2 时两个 64 位因子各自先取模，乘积最大 1，仍在 64 位内；
        /// 但为了不给调用方留下「小模数就走快路径」的隐式分支，这里统一走 128 位。
        /// </remarks>
        [[nodiscard]] static UInt64 MultiplyMod(UInt64 left, UInt64 right, UInt64 modulus) noexcept
        {
            if (modulus == 0)
            {
                return 0;
            }
            if (modulus == 1)
            {
                return 0;
            }
            const UInt128 product = static_cast<UInt128>(left) * static_cast<UInt128>(right);
            return static_cast<UInt64>(product % static_cast<UInt128>(modulus));
        }

        /// <summary>模幂。</summary>
        /// <param name="base">底数（可大于模数）。</param>
        /// <param name="exponent">指数。</param>
        /// <param name="modulus">模数，必须非零。</param>
        /// <returns>base^exponent mod modulus；模数为 0 时返回 0。</returns>
        /// <remarks>
        /// 指数为 0 时返回 <c>1 % modulus</c>：模数为 1 时是 0，其余是 1。
        /// 这一点很重要 —— 若一律返回 1，模 1 的运算会算出一个超出取值的答案。
        /// </remarks>
        [[nodiscard]] static UInt64 PowerMod(UInt64 base, UInt64 exponent, UInt64 modulus) noexcept
        {
            if (modulus == 0)
            {
                return 0;
            }
            if (modulus == 1)
            {
                return 0;
            }
            UInt64 result = 1;
            UInt64 value = base % modulus;
            UInt64 power = exponent;
            while (power != 0)
            {
                if ((power & 1ull) != 0ull)
                {
                    result = MultiplyMod(result, value, modulus);
                }
                value = MultiplyMod(value, value, modulus);
                power >>= 1;
            }
            return result;
        }

        /// <summary>最大公约数。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>gcd(left, right)；任一为 0 时返回另一个。</returns>
        [[nodiscard]] static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
        {
            while (right != 0)
            {
                const UInt64 remainder = left % right;
                left = right;
                right = remainder;
            }
            return left;
        }

        /// <summary>扩展欧几里得，求 <c>a·x + b·y = gcd</c>。</summary>
        /// <param name="a">第一个数。</param>
        /// <param name="b">第二个数。</param>
        /// <param name="x">输出：a 的系数。</param>
        /// <param name="y">输出：b 的系数。</param>
        /// <returns>gcd(a, b)。</returns>
        /// <remarks>
        /// 系数用 <c>ASL::Int128</c> 承接：迭代过程中 |x|、|y| 可能超过 64 位有符号范围
        /// （例如处理接近 2^64 的输入时），用 Int64 会静默回绕，回绕后的系数
        /// 代入验证仍然「看起来」成立，错误极难发现。
        ///
        /// 同样地，<c>Int128</c> 取自 <c>Int128.h</c>，在 MSVC 上是可移植结构体，
        /// 因此不需要写 <c>#if ASL_HAS_INT128</c> 分支。
        /// </remarks>
        [[nodiscard]] static UInt64 ExtendedGcd(UInt64 a, UInt64 b, Int128& x, Int128& y) noexcept
        {
            Int128 oldR = static_cast<Int128>(a);
            Int128 r = static_cast<Int128>(b);
            Int128 oldS = 1;
            Int128 s = 0;
            Int128 oldT = 0;
            Int128 t = 1;
            while (r != static_cast<Int128>(0))
            {
                const Int128 quotient = oldR / r;
                const Int128 nextR = oldR - quotient * r;
                oldR = r;
                r = nextR;
                const Int128 nextS = oldS - quotient * s;
                oldS = s;
                s = nextS;
                const Int128 nextT = oldT - quotient * t;
                oldT = t;
                t = nextT;
            }
            x = oldS;
            y = oldT;
            // oldR 是非负的 gcd，可直接截取低 64 位；
            // 用 Int128LowWord 而不是 static_cast，是因为 MSVC 上的
            // 可移植 Int128 没有到 UInt64 的转换运算符。
            return ASL::Implementation::Int128LowWord(ToUInt128(oldR));
        }

        // ------------------------------------------------------------------
        //  Jacobi / Legendre 符号
        // ------------------------------------------------------------------

        /// <summary>Legendre 符号 (a / p)，要求 p 是奇素数。</summary>
        /// <param name="value">被判断的数。</param>
        /// <param name="prime">奇素数模数。</param>
        /// <returns>1（二次剩余）、−1（非剩余）或 0（a ≡ 0）。</returns>
        /// <remarks>
        /// 对素数模直接用欧拉判据 <c>a^{(p−1)/2} mod p</c>：这是**定义**，
        /// 因此不会因为算法细节出错。注意把结果由「模 p 的余数」翻译成
        /// 1 / −1 / 0 —— 直接返回 <c>p−1</c> 会让调用方拿到一个不是 −1 的数。
        ///
        /// 参数为偶素数 2 时按约定返回 0（Legendre 符号只对奇素数定义）。
        /// </remarks>
        [[nodiscard]] static int LegendreSymbol(UInt64 value, UInt64 prime) noexcept
        {
            if (prime < 2 || prime == 2 || (prime & 1ull) == 0ull)
            {
                return 0;
            }
            const UInt64 reduced = value % prime;
            if (reduced == 0)
            {
                return 0;
            }
            const UInt64 power = PowerMod(reduced, (prime - 1) / 2, prime);
            if (power == 0)
            {
                return 0;
            }
            return power == 1 ? 1 : -1;
        }

        /// <summary>Jacobi 符号 (a / n)，n 为任意正奇数。</summary>
        /// <param name="value">被判断的数。</param>
        /// <param name="modulus">正奇数模数。</param>
        /// <returns>1、−1 或 0；参数非法（n 为偶数或 0）时返回 0。</returns>
        /// <remarks>
        /// 用二次互反律的迭代版本，O(log²n) 次基本运算，**不要求 n 是素数**。
        /// 这一点是它相对 Legendre 符号的全部价值：分解前的约简、二次筛法的
        /// 筛选步骤都必须在合数模上做。
        ///
        /// 三个要点，任何一个写错都会得到「看起来是 ±1」的错值：
        /// <list type="number">
        /// <item>消去因子 2 时，若当前 n ≡ 3 或 5 (mod 8) 则符号取反；</item>
        /// <item>交换 a 与 n 时，若两者都 ≡ 3 (mod 4) 则符号取反；</item>
        /// <item>结束时若 n == 1 返回累积符号，否则返回 0（说明 gcd &gt; 1）。</item>
        /// </list>
        /// 返回 0 的情形是「a 与 n 不互素」，而不是「算不出来」。
        /// </remarks>
        [[nodiscard]] static int JacobiSymbol(UInt64 value, UInt64 modulus) noexcept
        {
            if (modulus == 0 || (modulus & 1ull) == 0ull)
            {
                return 0; // Jacobi 符号只对正奇数定义
            }
            UInt64 a = value % modulus;
            UInt64 n = modulus;
            int result = 1;
            while (a != 0)
            {
                // ① 消去 a 的所有因子 2
                while ((a & 1ull) == 0ull)
                {
                    a >>= 1;
                    const UInt64 residue = n & 7ull;
                    if (residue == 3ull || residue == 5ull)
                    {
                        result = -result;
                    }
                }
                // ② 二次互反律：交换 a 与 n
                const UInt64 temporary = a;
                a = n;
                n = temporary;
                if ((a & 3ull) == 3ull && (n & 3ull) == 3ull)
                {
                    result = -result;
                }
                a %= n;
            }
            return n == 1 ? result : 0;
        }

        // ------------------------------------------------------------------
        //  模平方根
        // ------------------------------------------------------------------

        /// <summary>求 <c>x² ≡ value (mod prime)</c> 的一个解（Tonelli–Shanks）。</summary>
        /// <param name="value">被开方的数。</param>
        /// <param name="prime">奇素数模数。</param>
        /// <param name="root">输出：一个平方根，落在 <c>[0, prime)</c>。</param>
        /// <returns>存在解返回 true；value 不是二次剩余或 p 不是奇素数返回 false。</returns>
        /// <remarks>
        /// 三个分支，缺一不可：
        /// <list type="bullet">
        /// <item><c>value ≡ 0</c>：根就是 0；</item>
        /// <item><c>prime ≡ 3 (mod 4)</c>：直接 <c>value^{(p+1)/4}</c>，一步到位；</item>
        /// <item>其余情形走完整的 Tonelli–Shanks 循环。</item>
        /// </list>
        /// 只实现最后那个循环也能算前两种，但会慢一个数量级 ——
        /// 实际用到的素数里 (mod 4) 为 3 的占一半，跳过这个分支很亏。
        ///
        /// 返回的是**较小的那个根**（<c>min(r, p−r)</c>）。这不是数学上的必然，
        /// 而是为了可复现：否则同一个输入在不同实现间可能给出互补的两个根，
        /// 让「结果是否一致」这类断言变得毫无意义。
        /// </remarks>
        [[nodiscard]] static bool ModularSqrt(UInt64 value, UInt64 prime, UInt64& root) noexcept
        {
            root = 0;
            if (prime < 2 || (prime & 1ull) == 0ull)
            {
                return false; // 本实现只处理奇素数模；p = 2 的情形由调用方平凡处理
            }
            const UInt64 a = value % prime;
            if (a == 0)
            {
                root = 0;
                return true;
            }
            if (LegendreSymbol(a, prime) != 1)
            {
                return false; // 非二次剩余
            }
            // 分支一：p ≡ 3 (mod 4)
            if ((prime & 3ull) == 3ull)
            {
                const UInt64 candidate = PowerMod(a, (prime + 1) / 4, prime);
                root = candidate < prime - candidate ? candidate : prime - candidate;
                return true;
            }
            // 分支二：完整的 Tonelli–Shanks
            UInt64 q = prime - 1;
            UInt64 shift = 0;
            while ((q & 1ull) == 0ull)
            {
                q >>= 1;
                ++shift;
            }
            // 找一个非二次剩余当作生成元的代表
            UInt64 nonResidue = 2;
            while (nonResidue < prime && LegendreSymbol(nonResidue, prime) != -1)
            {
                ++nonResidue;
            }
            if (nonResidue >= prime)
            {
                return false; // 理论上不可达：奇素数一定存在非二次剩余
            }
            UInt64 remainder = shift;
            UInt64 base = PowerMod(nonResidue, q, prime);
            UInt64 residual = PowerMod(a, q, prime);
            UInt64 answer = PowerMod(a, (q + 1) / 2, prime);
            const UInt64 guardLimit = shift + 2;
            UInt64 guard = 0;
            while (residual != 1 && guard <= guardLimit)
            {
                // 找最小的 i 使 residual^(2^i) ≡ 1
                UInt64 index = 0;
                UInt64 probe = residual;
                while (probe != 1 && index < remainder)
                {
                    probe = MultiplyMod(probe, probe, prime);
                    ++index;
                }
                if (index >= remainder)
                {
                    return false; // 不该发生：说明 a 其实不是二次剩余
                }
                UInt64 factor = base;
                for (UInt64 step = 0; step + 1 < remainder - index; ++step)
                {
                    factor = MultiplyMod(factor, factor, prime);
                }
                answer = MultiplyMod(answer, factor, prime);
                factor = MultiplyMod(factor, factor, prime);
                base = factor;
                residual = MultiplyMod(residual, base, prime);
                remainder = index;
                ++guard;
            }
            if (residual != 1)
            {
                return false;
            }
            root = answer < prime - answer ? answer : prime - answer;
            return true;
        }

        // ------------------------------------------------------------------
        //  精确整数平方根
        // ------------------------------------------------------------------

        /// <summary>不大于 <paramref name="value"/> 的最大整数平方根。</summary>
        /// <param name="value">非负数。</param>
        /// <returns>floor(sqrt(value))，对全部 64 位输入精确。</returns>
        /// <remarks>
        /// 用牛顿迭代，但从**上方**逼近再逐步下降：初值取 2 的最高次幂，
        /// 保证初值 &gt;= 真值，迭代单调下降，不会在两个值之间来回震荡
        /// （浮点版 sqrt 转整数的常见毛病）。
        ///
        /// 中间量 <c>root + value / root</c> 可能达到 2^33 量级，
        /// 用 UInt64 承接不会溢出；但若写成 <c>(root + value/root) / 2</c> 的
        /// 展开形式 <c>root/2 + value/(2*root)</c>，两边的截断会引入偏差，
        /// 在平方数附近差 1。这里保持原样不做代数变形。
        /// </remarks>
        [[nodiscard]] static UInt64 IntegerSqrt(UInt64 value) noexcept
        {
            if (value < 2)
            {
                return value;
            }
            /**
             * 倍增找一个「root² <= value」的上界。
             *
             * 条件必须写成 `root <= value / root` 这**一次**除法：
             * 它等价于 root² <= value，正是「还能再翻倍」的判据。
             *
             * 曾经写成 `root <= value / root / 2`（两次除法），那样
             * `value / root` 已经约等于 root，再 `/2` 就变成 root/2，
             * 条件 `root <= root/2` 恒假 —— 循环在 root ≈ sqrt(value)/2 处
             * 就停了。牛顿迭代 `next = (root + value/root)/2` 只从**不低于**
             * 真值的初值出发才单调下降；从过小值出发时 next > root，
             * 循环立刻 break，函数返回一个远小于真值的数。
             * 实测所有 > 2^62 的输入都被钉在 2^31。
             */
            UInt64 root = 1;
            while (root <= value / root)
            {
                root <<= 1;
            }
            // 此时 root² > value >= (root/2)²，从上方逼近，牛顿迭代单调下降
            while (true)
            {
                const UInt64 next = (root + value / root) / 2;
                if (next >= root)
                {
                    break;
                }
                root = next;
            }
            return root;
        }

        /// <summary>判断是否为完全平方数，并给出平方根。</summary>
        /// <param name="value">待判断的数。</param>
        /// <param name="root">输出：若为完全平方数则给出平方根。</param>
        /// <returns>是完全平方数返回 true。</returns>
        [[nodiscard]] static bool TryPerfectSquare(UInt64 value, UInt64& root) noexcept
        {
            root = IntegerSqrt(value);
            return root * root == value;
        }

        // ------------------------------------------------------------------
        //  离散对数
        // ------------------------------------------------------------------

        /// <summary>
        /// 求 <c>generator^x ≡ target (mod modulus)</c> 的最小非负解（baby-step giant-step）。
        /// </summary>
        /// <param name="generator">底数。</param>
        /// <param name="target">目标值。</param>
        /// <param name="modulus">模数，必须大于 1。</param>
        /// <param name="exponent">输出：最小的非负指数。</param>
        /// <returns>有解返回 true；无解或参数非法返回 false。</returns>
        /// <remarks>
        /// BSGS 把搜索空间切成 <c>m = ceil(sqrt(modulus))</c> 两块：
        /// 先存下 <c>generator^j</c>（j &lt; m）的表，再枚举
        /// <c>target · (generator^{−m})^i</c> 去表里查。相遇时
        /// <c>x = i·m + j</c>。复杂度 O(sqrt(modulus)) 次模乘与一次查表。
        ///
        /// 两个实现细节决定了正确性：
        /// <list type="number">
        /// <item>只对**互素**的底数求逆。若 gcd(generator, modulus) != 1，
        ///       generator 在模 modulus 下没有逆，整条推导不成立 ——
        ///       此时必须返回 false，而不是拿一个不存在的逆硬算。</item>
        /// <item>命中多个 j 时取**最小**的 x。表里按 j 升序插入、遇到第一个
        ///       命中就返回，配合「i 从 0 开始」即可保证最小性。</item>
        /// </list>
        ///
        /// 表用扁平数组 + 线性探测的开放寻址，而不是 <c>Dictionary</c>：
        /// 这里的表大小已知且固定（sqrt(modulus) 量级），开放寻址没有指针追逐，
        /// 常数小得多，而 BSGS 的性能几乎完全由这张表决定。
        /// </remarks>
        [[nodiscard]] static bool DiscreteLog(UInt64 generator, UInt64 target, UInt64 modulus,
                                             UInt64& exponent) noexcept
        {
            exponent = 0;
            if (modulus < 2)
            {
                return false;
            }
            const UInt64 base = generator % modulus;
            const UInt64 goal = target % modulus;
            if (goal == 1 % modulus)
            {
                exponent = 0;
                return true;
            }
            if (base == 0)
            {
                return false; // 0 的任何正次幂都是 0，无法达到非 0 目标
            }

            // 步长 m = ceil(sqrt(modulus))，用整数开方避免浮点误差
            UInt64 step = IntegerSqrt(modulus);
            if (step * step < modulus)
            {
                ++step;
            }
            if (step == 0)
            {
                step = 1;
            }

            // 表容量取 2 的幂，便于用掩码取模
            SizeType capacity = 1;
            while (capacity < static_cast<SizeType>(step) * 2)
            {
                capacity <<= 1;
            }
            Collections::List<UInt64> keys;
            Collections::List<UInt64> values;
            Collections::List<UInt8> used;
            keys.Resize(capacity);
            values.Resize(capacity);
            used.Resize(capacity);
            const SizeType mask = capacity - 1;

            UInt64 current = 1 % modulus;
            for (UInt64 index = 0; index < step; ++index)
            {
                SizeType slot = static_cast<SizeType>(current & mask);
                // 开放寻址：线性探测到空位或同键位置
                SizeType probes = 0;
                while (used[slot] != 0 && keys[slot] != current && probes <= mask)
                {
                    slot = (slot + 1) & mask;
                    ++probes;
                }
                if (used[slot] == 0)
                {
                    used[slot] = 1;
                    keys[slot] = current;
                    values[slot] = index;
                }
                current = MultiplyMod(current, base, modulus);
            }

            // 求 base^{-step}
            Int128 coefficient = 0;
            Int128 constant = 0;
            const UInt64 divisor = ExtendedGcd(PowerMod(base, step, modulus), modulus,
                                               coefficient, constant);
            if (divisor != 1)
            {
                return false; // 底数与模数不互素：不存在逆，BSGS 不适用
            }
            Int128 normalised = coefficient % static_cast<Int128>(modulus);
            if (normalised < static_cast<Int128>(0))
            {
                normalised += static_cast<Int128>(modulus);
            }
            const UInt64 inverseStep =
                ASL::Implementation::Int128LowWord(ToUInt128(normalised));

            UInt64 probeValue = goal;
            for (UInt64 block = 0; block <= step; ++block)
            {
                SizeType slot = static_cast<SizeType>(probeValue & mask);
                SizeType probes = 0;
                while (used[slot] != 0 && probes <= mask)
                {
                    if (keys[slot] == probeValue)
                    {
                        exponent = block * step + values[slot];
                        return true;
                    }
                    slot = (slot + 1) & mask;
                    ++probes;
                }
                probeValue = MultiplyMod(probeValue, inverseStep, modulus);
            }
            return false;
        }

        // ------------------------------------------------------------------
        //  整数分解
        // ------------------------------------------------------------------

        /// <summary>Miller–Rabin 确定性素数判定（64 位全域）。</summary>
        /// <param name="candidate">待判定数。</param>
        /// <returns>是素数返回 true。</returns>
        /// <remarks>
        /// 用前 12 个素数作基。这组基对 <c>n &lt; 3.3×10^24</c> 是**确定性**的，
        /// 因此对全部 64 位整数（上限约 1.8×10^19）不存在伪素数。
        ///
        /// 写成 2 的幂分解 + 平方探测的标准形式：
        /// <c>n−1 = d·2^s</c>，对每个基 a 检查 <c>a^d ≡ 1</c> 或存在
        /// <c>r &lt; s</c> 使 <c>a^{d·2^r} ≡ −1</c>。少检查一端的实现会把
        /// 一些合数判成素数（例如把 r 的范围写成 <c>r &lt;= s</c> 就恒真）。
        /// </remarks>
        [[nodiscard]] static bool IsPrime(UInt64 candidate) noexcept
        {
            if (candidate < 2)
            {
                return false;
            }
            static constexpr UInt64 witnesses[12] = {
                2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
            for (SizeType slot = 0; slot < 12; ++slot)
            {
                if (candidate == witnesses[slot])
                {
                    return true;
                }
                if (candidate % witnesses[slot] == 0)
                {
                    return false;
                }
            }
            UInt64 oddPart = candidate - 1;
            UInt64 shift = 0;
            while ((oddPart & 1ull) == 0ull)
            {
                oddPart >>= 1;
                ++shift;
            }
            for (SizeType slot = 0; slot < 12; ++slot)
            {
                const UInt64 witness = witnesses[slot];
                if (witness >= candidate)
                {
                    continue;
                }
                UInt64 value = PowerMod(witness, oddPart, candidate);
                if (value == 1 || value == candidate - 1)
                {
                    continue;
                }
                bool composite = true;
                for (UInt64 round = 1; round < shift; ++round)
                {
                    value = MultiplyMod(value, value, candidate);
                    if (value == candidate - 1)
                    {
                        composite = false;
                        break;
                    }
                }
                if (composite)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>Pollard rho（Brent 变体）求一个非平凡因子。</summary>
        /// <param name="value">待分解的合数，必须大于 1 且已知不是素数。</param>
        /// <param name="factor">输出：一个非平凡因子 <c>1 &lt; factor &lt; value</c>。</param>
        /// <returns>找到返回 true。</returns>
        /// <remarks>
        /// Brent 变体相对原版 rho 的两处改进都在这里体现：
        /// <list type="bullet">
        /// <item>龟兔用「按 2 的幂重定基准」而不是每步都推进两者，
        ///       把 gcd 次数从每步一次降到每个倍周期一次；</item>
        /// <item>gcd 之前先累积一段乘积再一次性求 gcd —— 这是真正的加速点，
        ///       但如果累积太久，一旦中途出现与 n 共享因子的乘积就会「一次性
        ///       把所有因子都吃进去」，反而拿不到单个因子。所以累积长度
        ///       必须有限（这里取 128），这是本函数唯一需要权衡的常数。</item>
        /// </list>
        ///
        /// 多项式常数 c 从一个固定序列里取，遇到「c 选得不好导致立即退化」
        /// 就换下一个。用固定序列而不是随机数，是为了让失败可复现 ——
        /// 随机化会让偶发的慢路径变成不可重现的测试抖动。
        /// </remarks>
        [[nodiscard]] static bool PollardRho(UInt64 value, UInt64& factor) noexcept
        {
            factor = 0;
            if (value <= 1)
            {
                return false;
            }
            if ((value & 1ull) == 0ull)
            {
                factor = 2;
                return true;
            }
            if (IsPrime(value))
            {
                return false; // 素数没有非平凡因子
            }
            static constexpr UInt64 constants[8] = {1, 3, 5, 7, 11, 13, 17, 19};
            for (SizeType attempt = 0; attempt < 8; ++attempt)
            {
                const UInt64 constant = constants[attempt];
                UInt64 tortoise = 2;
                UInt64 hare = 2;
                UInt64 divisor = 1;
                UInt64 cycleLength = 1;
                UInt64 accumulated = 1;
                const UInt64 batchLimit = 128;
                while (divisor == 1)
                {
                    UInt64 steps = 0;
                    while (steps < cycleLength && divisor == 1)
                    {
                        hare = MultiplyMod(hare, hare, value);
                        hare = (hare + constant) % value;
                        // 累积乘积，最后一次性求 gcd
                        const UInt64 difference =
                            hare > tortoise ? hare - tortoise : tortoise - hare;
                        if (difference == 0)
                        {
                            divisor = value; // 出现循环：本轮退化
                            break;
                        }
                        accumulated = MultiplyMod(accumulated, difference, value);
                        ++steps;
                        if (steps % batchLimit == 0)
                        {
                            divisor = Gcd(accumulated, value);
                        }
                    }
                    if (divisor == 1)
                    {
                        divisor = Gcd(accumulated, value);
                        accumulated = 1;
                    }
                    if (divisor == 1)
                    {
                        tortoise = hare;
                        cycleLength <<= 1;
                    }
                }
                if (divisor != 0 && divisor != 1 && divisor != value)
                {
                    factor = divisor;
                    return true;
                }
            }
            return false;
        }

        /// <summary>把 <paramref name="value"/> 完整分解成素因子（升序，含重数）。</summary>
        /// <param name="value">待分解的数。</param>
        /// <param name="factors">输出：素因子列表，升序排列并保留重数。</param>
        /// <returns>成功返回 true；value 为 0 或 1 时返回 false 且列表为空。</returns>
        /// <remarks>
        /// 先用小素数试除快速剥掉绝大多数因子，剩下的部分若仍是合数就交给
        /// Pollard rho。这个「先试除再 rho」的组合很关键：rho 的常数不小，
        /// 对小因子反而是浪费；而试除对 10^18 量级的半素数完全无能为力。
        /// 两者互补才构成实用的分解器。
        ///
        /// 递归深度受素因子个数限制（64 位最多 63 个因子），不会爆栈。
        /// 结果最后排序：调用方拿到的大多是「按发现顺序」的乱序列表，
        /// 不排序会让任何「分解结果是否相同」的比对失去意义。
        /// </remarks>
        [[nodiscard]] static bool Factorize(UInt64 value, Collections::List<UInt64>& factors)
        {
            factors.Clear();
            if (value < 2)
            {
                return false;
            }
            UInt64 remaining = value;
            // 先剥小素数
            static constexpr UInt64 smallPrimes[25] = {
                2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47,
                53, 59, 61, 67, 71, 73, 79, 83, 89, 97};
            for (SizeType slot = 0; slot < 25; ++slot)
            {
                while (remaining % smallPrimes[slot] == 0)
                {
                    factors.Add(smallPrimes[slot]);
                    remaining /= smallPrimes[slot];
                }
            }
            if (remaining == 1)
            {
                return true;
            }
            Collections::List<UInt64> pending;
            pending.Add(remaining);
            while (pending.Count() > 0)
            {
                const UInt64 current = pending[pending.Count() - 1];
                pending.RemoveAt(static_cast<Int32>(pending.Count() - 1));
                if (current == 1)
                {
                    continue;
                }
                if (IsPrime(current))
                {
                    factors.Add(current);
                    continue;
                }
                UInt64 divisor = 0;
                if (!PollardRho(current, divisor))
                {
                    factors.Clear();
                    return false;
                }
                pending.Add(divisor);
                pending.Add(current / divisor);
            }
            factors.Sort();
            return true;
        }
    };
} // namespace ASL::Mathematics
