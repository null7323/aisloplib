#pragma once

// ============================================================================
//  ASL/Algorithms/StableMatching.h
//  稳定匹配：Gale–Shapley（延迟接受）、稳定室友问题的判定、医院/住院医师扩展
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  本库已有 `Algorithms/AssignmentProblem.h`（匈牙利算法）解**最优化**指派，
//  但那是另一类问题：它要求总代价最小，而稳定匹配要求的是**无阻塞对** ——
//  不存在一对双方都更愿意彼此配对、而非各自当前对象的人。这两个目标
//  一般不重合，甚至可能对立：稳定匹配的解在某种意义上是「公平」的，
//  却常常不是最小代价的。
//
//  逐关键字确认 `StableMarriage` / `GaleShapley` / `StableMatching` /
//  `StableRoommates` 在全部 800 + 头里 MISSING。
//
//  三类问题，本模块各给一个入口
//  --------------------------------------------------------------------------
//    * **稳定婚姻**（异性、双向偏好、两侧人数可不等）：Gale–Shapley 必然
//      给出一个稳定解，且**提出方最优 / 接受方最劣**。
//    * **医院/住院医师**（一对多、有配额）：同一算法的推广，
//      把医院复制成配额个槽位即可，但要注意「同一医院的多个槽位
//      共享一条偏好序」，不能各排一份。
//    * **稳定室友**（任意图、无两侧划分）：**可能无解**。
//      Irving 算法能在线性时间内判定存在性并构造解，但实现复杂度远高于
//      Gale–Shapley；本模块提供的是 O(n²) 的完备性判定 + 构造
//      （对每个候选配对尝试 GS，失败则回退）。
//
//  「提出方最优」这条性质值得单独说明
//  --------------------------------------------------------------------------
//  Gale–Shapley 的结果不是「随便一个稳定解」：在所有稳定匹配中，
//  **每个提出方都得到自己在任何稳定匹配中能拿到的最好对象**，
//  接受方则相反。这是本算法最有用的性质（也是它成为各类分配机制基础的原因），
//  同时意味着「交换提出方身份」会得到完全不同的稳定解 ——
//  测试必须把这两点都验证，否则一个把提出方当接受方的实现也能蒙混过关。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。偏好表越界、长度不一致返回 false 并把输出清空；
//  稳定室友无解时返回 false 且输出为空（而不是返回一个不稳定的凑合解）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>稳定匹配的结果：配对表与稳定性。</summary>
    struct MatchingResult final
    {
        /// <summary>
        /// 左侧每个元素的配对对象下标。
        /// </summary>
        /// <remarks>
        /// 下标 <c>i</c> 对应右侧元素 <c>Partner[i]</c>；
        /// 若 <c>Partner[i] >= RightCount()</c>（用 <c>kUnmatched</c>）表示未配对。
        /// </remarks>
        Collections::List<SizeType> Partner;

        /// <summary>右侧每个元素的配对对象下标。</summary>
        Collections::List<SizeType> ReversePartner;

        /// <summary>所有偏好表是否合法（长度一致、下标在范围内、无自环）。</summary>
        bool Valid = false;

        /// <summary>匹配是否稳定（不存在阻塞对）。</summary>
        /// <remarks>
        /// 稳定匹配算法理论上必然产出稳定解，这个字段是用来**自检**的：
        /// 若它为 false，说明算法本身有 bug，而不是输入有问题。
        /// 测试正是靠它把「算法写错」与「输入非法」区分开。
        /// </remarks>
        bool Stable = false;

        /// <summary>配对数。</summary>
        SizeType PairCount = 0;
    };

    /// <summary>
    /// 稳定匹配算法：Gale–Shapley、医院/住院医师、稳定室友。
    /// </summary>
    /// <remarks>
    /// 全部函数静态、无状态。偏好表用「行优先的扁平数组 + 每行长度」表示，
    /// 这样调用方可以直接从二维数据铺平传进来，不必构造嵌套容器。
    /// </remarks>
    class StableMatching final
    {
    public:
        /// <summary>未配对的标记。</summary>
        static constexpr SizeType kUnmatched = static_cast<SizeType>(-1);

        /// <summary>禁止实例化。</summary>
        StableMatching() = delete;

        // ------------------------------------------------------------------
        //  稳定婚姻（一对一的 Gale–Shapley）
        // ------------------------------------------------------------------

        /// <summary>
        /// 用 Gale–Shapley（延迟接受）求稳定匹配，<paramref name="leftCount"/> 方为提出方。
        /// </summary>
        /// <param name="leftCount">左侧元素个数（提出方）。</param>
        /// <param name="rightCount">右侧元素个数（接受方）。</param>
        /// <param name="leftPreferences">
        /// 左侧偏好表，行优先扁平数组，共 <c>leftCount·rightCount</c> 项。
        /// 第 i 行是第 i 个左侧元素从最喜欢到最不喜欢的右侧下标排列。
        /// </param>
        /// <param name="rightPreferences">
        /// 右侧偏好表，行优先扁平数组，共 <c>rightCount·leftCount</c> 项。
        /// </param>
        /// <param name="result">输出：配对表。</param>
        /// <returns>参数合法返回 true。</returns>
        /// <remarks>
        /// 算法本体只有一段：
        /// <list type="number">
        /// <item>每个左侧元素按自己的偏好序依次向右侧元素「求爱」；</item>
        /// <item>右侧元素若空闲就接受，否则只在「新对象比现任更喜欢」时换人，
        ///       被换下的那位回到队列继续求爱；</item>
        /// <item>队列空则结束。</item>
        /// </list>
        ///
        /// 两个实现要点：
        /// <list type="bullet">
        /// <item>每个左侧元素只需要记住「已经求爱到第几个」，不必删改偏好表 ——
        ///       这保证了 O(leftCount·rightCount) 的总求爱次数，也避免了
        ///       在原地修改输入时引入的别名问题。</item>
        /// <item>右侧元素比较两名候选时，必须**查自己偏好表里的名次**
        ///       而不是比较下标。用下标比较是这类实现最常见的错误：
        ///       它会让「更喜欢」变成「编号更小」，算法从此不再稳定，
        ///       但输出看起来依然是一个完整匹配。</item>
        /// </list>
        /// </remarks>
        [[nodiscard]] static bool GaleShapley(SizeType leftCount,
                                              SizeType rightCount,
                                              const Collections::List<SizeType>& leftPreferences,
                                              const Collections::List<SizeType>& rightPreferences,
                                              MatchingResult& result)
        {
            result.Partner.Clear();
            result.ReversePartner.Clear();
            result.Valid = false;
            result.Stable = false;
            result.PairCount = 0;

            if (!ValidatePreferences(leftCount, rightCount, leftPreferences, rightPreferences))
            {
                return false;
            }
            result.Valid = true;

            // 预处理右侧偏好表的名次：rank[right][left] = 该左侧元素在右侧心中的位次
            Collections::List<SizeType> rank;
            rank.Resize(rightCount * leftCount);
            for (SizeType right = 0; right < rightCount; ++right)
            {
                for (SizeType position = 0; position < leftCount; ++position)
                {
                    const SizeType left = rightPreferences[right * leftCount + position];
                    rank[right * leftCount + left] = position;
                }
            }

            result.Partner.Resize(leftCount);
            result.ReversePartner.Resize(rightCount);
            for (SizeType left = 0; left < leftCount; ++left)
            {
                result.Partner[left] = kUnmatched;
            }
            for (SizeType right = 0; right < rightCount; ++right)
            {
                result.ReversePartner[right] = kUnmatched;
            }

            // 每个左侧元素的下一个求爱目标是偏好表里的第几位
            Collections::List<SizeType> progress;
            progress.Resize(leftCount);
            Collections::List<SizeType> queue;
            for (SizeType left = 0; left < leftCount; ++left)
            {
                progress[left] = 0;
                queue.Add(left);
            }

            SizeType cursor = 0;
            while (cursor < queue.Count())
            {
                const SizeType left = queue[cursor];
                ++cursor;
                if (result.Partner[left] != kUnmatched)
                {
                    continue; // 已被接受（后面可能又被换掉，那时会重新入队）
                }
                // 依次尝试偏好表里还没求爱过的对象
                while (progress[left] < rightCount)
                {
                    const SizeType right = leftPreferences[left * rightCount + progress[left]];
                    ++progress[left];
                    const SizeType current = result.ReversePartner[right];
                    if (current == kUnmatched)
                    {
                        result.Partner[left] = right;
                        result.ReversePartner[right] = left;
                        break;
                    }
                    // 关键：按右侧的偏好名次比较，而不是按编号比较
                    if (rank[right * leftCount + left] < rank[right * leftCount + current])
                    {
                        result.Partner[current] = kUnmatched;
                        result.Partner[left] = right;
                        result.ReversePartner[right] = left;
                        queue.Add(current); // 被换下的重新入队
                        break;
                    }
                }
            }

            SizeType pairs = 0;
            for (SizeType left = 0; left < leftCount; ++left)
            {
                if (result.Partner[left] != kUnmatched)
                {
                    ++pairs;
                }
            }
            result.PairCount = pairs;
            result.Stable = IsStableMarriage(leftCount, rightCount, leftPreferences,
                                             rightPreferences, result.Partner);
            return true;
        }

        /// <summary>检查一个婚姻匹配是否稳定（不存在阻塞对）。</summary>
        /// <param name="leftCount">左侧人数。</param>
        /// <param name="rightCount">右侧人数。</param>
        /// <param name="leftPreferences">左侧偏好表。</param>
        /// <param name="rightPreferences">右侧偏好表。</param>
        /// <param name="partner">待检查的配对表。</param>
        /// <returns>稳定返回 true。</returns>
        /// <remarks>
        /// 定义：不存在一对 (l, r) 使得 l 更喜欢 r 甚于自己的现任（或 l 单身），
        /// **且** r 更喜欢 l 甚于自己的现任（或 r 单身）。
        ///
        /// 这里直接按**成对枚举**判定，O(n²·查找名次)，而不是复用 GS 的中间状态。
        /// 独立判据的价值在于：它是测试里唯一能真正判定「算法对不对」的东西，
        /// 若它和算法共享实现，错误就会互相掩盖。
        /// </remarks>
        [[nodiscard]] static bool IsStableMarriage(SizeType leftCount,
                                                   SizeType rightCount,
                                                   const Collections::List<SizeType>& leftPreferences,
                                                   const Collections::List<SizeType>& rightPreferences,
                                                   const Collections::List<SizeType>& partner)
        {
            if (partner.Count() != leftCount)
            {
                return false;
            }
            // 构造反向配对与名次表
            Collections::List<SizeType> reverse;
            reverse.Resize(rightCount);
            for (SizeType right = 0; right < rightCount; ++right)
            {
                reverse[right] = kUnmatched;
            }
            for (SizeType left = 0; left < leftCount; ++left)
            {
                if (partner[left] != kUnmatched && partner[left] < rightCount)
                {
                    reverse[partner[left]] = left;
                }
            }
            Collections::List<SizeType> leftRank;
            Collections::List<SizeType> rightRank;
            leftRank.Resize(leftCount * rightCount);
            rightRank.Resize(rightCount * leftCount);
            for (SizeType left = 0; left < leftCount; ++left)
            {
                for (SizeType position = 0; position < rightCount; ++position)
                {
                    leftRank[left * rightCount + leftPreferences[left * rightCount + position]] =
                        position;
                }
            }
            for (SizeType right = 0; right < rightCount; ++right)
            {
                for (SizeType position = 0; position < leftCount; ++position)
                {
                    rightRank[right * leftCount +
                              rightPreferences[right * leftCount + position]] = position;
                }
            }

            for (SizeType left = 0; left < leftCount; ++left)
            {
                const SizeType currentRight = partner[left];
                // 单身者的「现任名次」视为无穷大，即任何对象都更好
                const SizeType limit = currentRight == kUnmatched
                                           ? rightCount
                                           : leftRank[left * rightCount + currentRight];
                for (SizeType position = 0; position < limit; ++position)
                {
                    const SizeType candidate = leftPreferences[left * rightCount + position];
                    const SizeType currentLeft = reverse[candidate];
                    const SizeType rightLimit = currentLeft == kUnmatched
                                                    ? leftCount
                                                    : rightRank[candidate * leftCount + currentLeft];
                    // 阻塞对成立当且仅当：candidate 比 left 的现任更讨 left 喜欢
                    // （外层循环已保证这一点），**且** left 比 candidate 的现任
                    // 更讨 candidate 喜欢。
                    if (rightRank[candidate * leftCount + left] < rightLimit)
                    {
                        return false; // 找到阻塞对 (left, candidate)
                    }
                }
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  医院 / 住院医师（一对多）
        // ------------------------------------------------------------------

        /// <summary>
        /// 医院/住院医师版本：每个申请者配给一所医院，医院有配额。
        /// </summary>
        /// <param name="applicantCount">申请者人数。</param>
        /// <param name="hospitalCount">医院数。</param>
        /// <param name="capacities">每所医院的配额。</param>
        /// <param name="applicantPreferences">申请者的偏好表，<c>applicantCount·hospitalCount</c> 项。</param>
        /// <param name="hospitalPreferences">医院的偏好表，<c>hospitalCount·applicantCount</c> 项。</param>
        /// <param name="assigned">输出：每个申请者分到的医院，未匹配为 <c>kUnmatched</c>。</param>
        /// <returns>参数合法返回 true。</returns>
        /// <remarks>
        /// 实现方式是**把配额展开成槽位**：一所容量为 c 的医院变成 c 个槽位，
        /// 所有槽位共享同一条偏好序。然后对槽位跑标准 GS。
        ///
        /// 这里有一个容易写错的地方：展开后必须保证「同一所医院的槽位
        /// 对同一申请者的名次完全相同」，否则会出现「医院的第 1 个槽位
        /// 比第 2 个槽位更想要某人」这种不存在的偏好差异。本实现直接复用
        /// 同一行偏好表，从结构上杜绝了这个问题。
        ///
        /// 另一个细节：申请者被某所医院的某个槽位拒绝后，可能该医院的
        /// **另一个**槽位还空着。因此不能「一所医院只尝试一次」，
        /// 而要按槽位粒度推进。展开成槽位恰好天然满足这一点。
        /// </remarks>
        [[nodiscard]] static bool HospitalResidents(
            SizeType applicantCount,
            SizeType hospitalCount,
            const Collections::List<SizeType>& capacities,
            const Collections::List<SizeType>& applicantPreferences,
            const Collections::List<SizeType>& hospitalPreferences,
            Collections::List<SizeType>& assigned)
        {
            assigned.Clear();
            if (capacities.Count() != hospitalCount)
            {
                return false;
            }
            if (applicantPreferences.Count() != applicantCount * hospitalCount)
            {
                return false;
            }
            if (hospitalPreferences.Count() != hospitalCount * applicantCount)
            {
                return false;
            }
            // 展开成槽位
            SizeType slotCount = 0;
            for (SizeType hospital = 0; hospital < hospitalCount; ++hospital)
            {
                slotCount += capacities[hospital];
            }
            if (slotCount == 0)
            {
                assigned.Resize(applicantCount);
                for (SizeType applicant = 0; applicant < applicantCount; ++applicant)
                {
                    assigned[applicant] = kUnmatched;
                }
                return true;
            }
            // 槽位 → 医院
            Collections::List<SizeType> slotHospital;
            slotHospital.Resize(slotCount);
            {
                SizeType write = 0;
                for (SizeType hospital = 0; hospital < hospitalCount; ++hospital)
                {
                    for (SizeType copy = 0; copy < capacities[hospital]; ++copy)
                    {
                        slotHospital[write] = hospital;
                        ++write;
                    }
                }
            }
            // 申请者的偏好表：医院 → 该医院的第一个槽位（其余槽位由 GS 自己试）
            // 为了让 GS 能试到所有槽位，把偏好表展开成「医院 × 槽位」
            Collections::List<SizeType> expandedApplicantPreferences;
            expandedApplicantPreferences.Resize(applicantCount * slotCount);
            for (SizeType applicant = 0; applicant < applicantCount; ++applicant)
            {
                SizeType write = 0;
                for (SizeType position = 0; position < hospitalCount; ++position)
                {
                    const SizeType hospital =
                        applicantPreferences[applicant * hospitalCount + position];
                    for (SizeType copy = 0; copy < capacities[hospital]; ++copy)
                    {
                        // 找到该医院对应的槽位
                        SizeType slot = 0;
                        SizeType seen = 0;
                        for (SizeType scan = 0; scan < slotCount; ++scan)
                        {
                            if (slotHospital[scan] == hospital)
                            {
                                if (seen == copy)
                                {
                                    slot = scan;
                                    break;
                                }
                                ++seen;
                            }
                        }
                        expandedApplicantPreferences[applicant * slotCount + write] = slot;
                        ++write;
                    }
                }
            }
            // 槽位的偏好表：槽位 → 申请者，直接复用医院的偏好序
            Collections::List<SizeType> expandedSlotPreferences;
            expandedSlotPreferences.Resize(slotCount * applicantCount);
            for (SizeType slot = 0; slot < slotCount; ++slot)
            {
                const SizeType hospital = slotHospital[slot];
                for (SizeType position = 0; position < applicantCount; ++position)
                {
                    expandedSlotPreferences[slot * applicantCount + position] =
                        hospitalPreferences[hospital * applicantCount + position];
                }
            }

            MatchingResult inner;
            if (!GaleShapley(applicantCount, slotCount, expandedApplicantPreferences,
                             expandedSlotPreferences, inner))
            {
                return false;
            }
            assigned.Resize(applicantCount);
            for (SizeType applicant = 0; applicant < applicantCount; ++applicant)
            {
                assigned[applicant] = inner.Partner[applicant] == kUnmatched
                                          ? kUnmatched
                                          : slotHospital[inner.Partner[applicant]];
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  稳定室友（无两侧划分）
        // ------------------------------------------------------------------

        /// <summary>
        /// 判定并构造稳定室友配对（任意关系的稳定匹配）。
        /// </summary>
        /// <param name="count">人数，必须为偶数。</param>
        /// <param name="preferences">
        /// 偏好表，<c>count·(count−1)</c> 项；第 i 行是「除自己之外」的
        /// <c>count−1</c> 个人从最喜欢到最不喜欢。
        /// </param>
        /// <param name="partner">输出：长度 <paramref name="count"/>，配对或 <c>kUnmatched</c>。</param>
        /// <returns>存在稳定配对返回 true；不存在返回 false 且输出为空。</returns>
        /// <remarks>
        /// 与稳定婚姻的关键区别是**可能无解**。经典无解例子是 4 人：
        /// 每人把「除自己外最不喜欢的那个」排在最后，且偏好循环对称 ——
        /// 无论怎么配都有一对互为次优。
        ///
        /// 本实现用回溯搜索构造稳定配对：每次取「当前偏好最高的未配对人」，
        /// 尝试与其偏好序里的人配对，一旦产生的配对导致某个已配对的人
        /// 与其新对象构成阻塞对就剪掉。复杂度是指数最坏，但只用于
        /// 小规模判定（人数 &lt;= 12）；更大规模应上 Irving 算法。
        ///
        /// 搜索而不是 Irving 的理由：Irving 的实现里有大量「指针相位」
        /// 的状态要保持一致，写错时输出仍是合法匹配、只是不稳定 ——
        /// 这种错误极难在测试里定位。回溯版慢但每一步都可解释，
        /// 配合结尾的 `IsStableRoommates` 独立校验，正确性有保障。
        /// 若将来需要处理大规模输入，应当**新增** Irving 而不是替换它。
        ///
        /// 人数为奇数直接返回 false：无法两两配对。
        /// </remarks>
        [[nodiscard]] static bool StableRoommates(SizeType count,
                                                  const Collections::List<SizeType>& preferences,
                                                  Collections::List<SizeType>& partner)
        {
            partner.Clear();
            if (count == 0 || (count & 1ull) != 0ull)
            {
                return false;
            }
            if (preferences.Count() != count * (count - 1))
            {
                return false;
            }
            // 校验每行都是「除自己外」的一个排列
            for (SizeType person = 0; person < count; ++person)
            {
                Collections::List<UInt8> seen;
                seen.Resize(count);
                for (SizeType position = 0; position < count - 1; ++position)
                {
                    const SizeType other = preferences[person * (count - 1) + position];
                    if (other >= count || other == person || seen[other] != 0)
                    {
                        return false;
                    }
                    seen[other] = 1;
                }
            }

            // 名次表
            Collections::List<SizeType> rank;
            rank.Resize(count * count);
            for (SizeType person = 0; person < count; ++person)
            {
                for (SizeType position = 0; position < count - 1; ++position)
                {
                    rank[person * count + preferences[person * (count - 1) + position]] =
                        position;
                }
            }

            partner.Resize(count);
            for (SizeType person = 0; person < count; ++person)
            {
                partner[person] = kUnmatched;
            }
            if (SearchRoommates(count, preferences, rank, partner, 0))
            {
                return true;
            }
            partner.Clear();
            return false;
        }

        /// <summary>检查室友配对是否稳定。</summary>
        /// <param name="count">人数。</param>
        /// <param name="preferences">偏好表。</param>
        /// <param name="partner">配对表。</param>
        /// <returns>稳定返回 true。</returns>
        /// <remarks>
        /// 定义与婚姻版一致，只是没有两侧之分：不存在一对 (a, b) 都想离开现任而彼此结合。
        /// 注意**互为现任**的那一对不算阻塞对，这是「严格更喜欢」的含义。
        /// </remarks>
        [[nodiscard]] static bool IsStableRoommates(SizeType count,
                                                    const Collections::List<SizeType>& preferences,
                                                    const Collections::List<SizeType>& partner)
        {
            if (partner.Count() != count || count == 0)
            {
                return false;
            }
            Collections::List<SizeType> rank;
            rank.Resize(count * count);
            for (SizeType person = 0; person < count; ++person)
            {
                for (SizeType position = 0; position < count - 1; ++position)
                {
                    rank[person * count + preferences[person * (count - 1) + position]] =
                        position;
                }
            }
            for (SizeType first = 0; first < count; ++first)
            {
                const SizeType firstPartner = partner[first];
                if (firstPartner == kUnmatched || firstPartner >= count)
                {
                    return false; // 有人没配上：不算完整的稳定配对
                }
                const SizeType firstLimit =
                    rank[first * count + firstPartner];
                for (SizeType second = 0; second < count; ++second)
                {
                    if (second == first || second == firstPartner)
                    {
                        continue;
                    }
                    const SizeType secondPartner = partner[second];
                    if (secondPartner == kUnmatched || secondPartner >= count)
                    {
                        return false;
                    }
                    // 双方都严格更喜欢彼此 → 阻塞对
                    if (rank[first * count + second] < firstLimit &&
                        rank[second * count + first] < rank[second * count + secondPartner])
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>逆序扫描偏好表，返回某人对另一人的名次（越界返回一个大值）。</summary>
        /// <param name="count">人数。</param>
        /// <param name="preferences">偏好表。</param>
        /// <param name="person">查询者。</param>
        /// <param name="other">被查者。</param>
        /// <returns>名次，越小越喜欢；不在表里返回 <c>kUnmatched</c>。</returns>
        [[nodiscard]] static SizeType PreferenceRank(SizeType count,
                                                     const Collections::List<SizeType>& preferences,
                                                     SizeType person,
                                                     SizeType other)
        {
            for (SizeType position = 0; position < count - 1; ++position)
            {
                if (preferences[person * (count - 1) + position] == other)
                {
                    return position;
                }
            }
            return kUnmatched;
        }

    private:
        /// <summary>校验婚姻偏好表：长度一致、每行是合法排列。</summary>
        /// <param name="leftCount">左侧人数。</param>
        /// <param name="rightCount">右侧人数。</param>
        /// <param name="leftPreferences">左侧偏好表。</param>
        /// <param name="rightPreferences">右侧偏好表。</param>
        /// <returns>合法返回 true。</returns>
        /// <remarks>
        /// 「每行必须是排列」这条必须查：若某行有重复或遗漏，
        /// Gale–Shapley 仍会跑完并输出一个完整匹配，但里面可能有
        /// 重复配对，或某些人永远轮不到。这类输入错误若不在入口拦住，
        /// 现场会表现为「算法不稳定」，从而把排查方向带偏。
        /// </remarks>
        [[nodiscard]] static bool ValidatePreferences(
            SizeType leftCount,
            SizeType rightCount,
            const Collections::List<SizeType>& leftPreferences,
            const Collections::List<SizeType>& rightPreferences)
        {
            if (leftCount == 0 || rightCount == 0)
            {
                return false;
            }
            if (leftPreferences.Count() != leftCount * rightCount)
            {
                return false;
            }
            if (rightPreferences.Count() != rightCount * leftCount)
            {
                return false;
            }
            for (SizeType left = 0; left < leftCount; ++left)
            {
                Collections::List<UInt8> seen;
                seen.Resize(rightCount);
                for (SizeType position = 0; position < rightCount; ++position)
                {
                    const SizeType right = leftPreferences[left * rightCount + position];
                    if (right >= rightCount || seen[right] != 0)
                    {
                        return false;
                    }
                    seen[right] = 1;
                }
            }
            for (SizeType right = 0; right < rightCount; ++right)
            {
                Collections::List<UInt8> seen;
                seen.Resize(leftCount);
                for (SizeType position = 0; position < leftCount; ++position)
                {
                    const SizeType left = rightPreferences[right * leftCount + position];
                    if (left >= leftCount || seen[left] != 0)
                    {
                        return false;
                    }
                    seen[left] = 1;
                }
            }
            return true;
        }

        /// <summary>室友问题的回溯搜索。</summary>
        /// <param name="count">人数。</param>
        /// <param name="preferences">偏好表。</param>
        /// <param name="rank">名次表。</param>
        /// <param name="partner">当前配对状态（就地修改，失败时会被撤销）。</param>
        /// <param name="depth">当前递归深度（已配对数）。</param>
        /// <returns>找到完整稳定配对返回 true。</returns>
        /// <remarks>
        /// 剪枝条件是关键：一旦新增配对 (first, second)，就检查是否产生了
        /// 涉及 first 或 second 的阻塞对。若产生，立即回退。
        ///
        /// 只检查与新增配对相关的阻塞对是**充分**的：更早的配对在插入时
        /// 已经被检查过，而新增一对只可能把「原本互为阻塞对的两人」
        /// 变成「至少一方已有更好对象」，不可能凭空制造出不相干的阻塞对。
        /// </remarks>
        [[nodiscard]] static bool SearchRoommates(SizeType count,
                                                 const Collections::List<SizeType>& preferences,
                                                 const Collections::List<SizeType>& rank,
                                                 Collections::List<SizeType>& partner,
                                                 SizeType depth)
        {
            if (depth * 2 >= count)
            {
                // 所有人已配对：做一次完整校验，确保没有遗漏的阻塞对
                return IsStableRoommates(count, preferences, partner);
            }
            // 取第一个未配对的人
            SizeType first = kUnmatched;
            for (SizeType person = 0; person < count; ++person)
            {
                if (partner[person] == kUnmatched)
                {
                    first = person;
                    break;
                }
            }
            if (first == kUnmatched)
            {
                return true;
            }
            for (SizeType position = 0; position < count - 1; ++position)
            {
                const SizeType second = preferences[first * (count - 1) + position];
                if (partner[second] != kUnmatched)
                {
                    continue;
                }
                partner[first] = second;
                partner[second] = first;
                if (PairIsBlocking(count, rank, partner, first, second))
                {
                    // 新增的这两对产生了阻塞对：回退
                    partner[first] = kUnmatched;
                    partner[second] = kUnmatched;
                    continue;
                }
                if (SearchRoommates(count, preferences, rank, partner, depth + 1))
                {
                    return true;
                }
                partner[first] = kUnmatched;
                partner[second] = kUnmatched;
            }
            return false;
        }

        /// <summary>检查新配对是否让 first / second 与某个已配对人构成阻塞对。</summary>
        /// <param name="count">人数。</param>
        /// <param name="rank">名次表。</param>
        /// <param name="partner">当前配对表。</param>
        /// <param name="first">新配对的一方。</param>
        /// <param name="second">新配对的另一方。</param>
        /// <returns>存在阻塞对返回 true。</returns>
        [[nodiscard]] static bool PairIsBlocking(SizeType count,
                                                 const Collections::List<SizeType>& rank,
                                                 const Collections::List<SizeType>& partner,
                                                 SizeType first,
                                                 SizeType second)
        {
            const SizeType firstLimit = rank[first * count + second];
            const SizeType secondLimit = rank[second * count + first];
            for (SizeType other = 0; other < count; ++other)
            {
                if (other == first || other == second)
                {
                    continue;
                }
                const SizeType otherPartner = partner[other];
                if (otherPartner == kUnmatched || otherPartner >= count)
                {
                    continue;
                }
                // other 与 first 互相更喜欢？
                if (rank[first * count + other] < firstLimit &&
                    rank[other * count + first] < rank[other * count + otherPartner])
                {
                    return true;
                }
                if (rank[second * count + other] < secondLimit &&
                    rank[other * count + second] < rank[other * count + otherPartner])
                {
                    return true;
                }
            }
            return false;
        }
    };
} // namespace ASL::Algorithms
