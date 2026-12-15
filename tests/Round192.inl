// ============================================================================
//  第 192 批：股票买卖 / 多数元素 / 加油站
//  独立 oracle：tools/round192_oracle.py。股票用指数枚举非重叠交易区间；
//  多数元素用字典计数；加油站用逐起点模拟 + 前缀亏空。
// ============================================================================

namespace
{
    /// <summary>回放股票交易向量，逐项比较五种变体。</summary>
    void ReplayStockCase(const ::ASL::Test::Round192StockCase& c)
    {
        using namespace ::ASL;
        using Algorithms::StockTrading;

        Int64 prices[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            prices[i] = c.Prices[i];
        }

        CHECK(StockTrading::MaxProfitOneTransaction(prices, c.Count) == c.One);
        CHECK(StockTrading::MaxProfitUnlimited(prices, c.Count) == c.Unlimited);
        CHECK(StockTrading::MaxProfitAtMostK(prices, c.Count, c.K) == c.AtMostK);
        CHECK(StockTrading::MaxProfitWithCooldown(prices, c.Count) == c.Cooldown);
        CHECK(StockTrading::MaxProfitWithFee(prices, c.Count, c.Fee) == c.FeeProfit);
    }

    /// <summary>回放多数元素向量：过半判定与至多两个三分元素。</summary>
    void ReplayMajorityCase(const ::ASL::Test::Round192MajorityCase& c)
    {
        using namespace ::ASL;
        using Algorithms::MajorityElement;

        Int64 data[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i)
        {
            data[i] = c.Data[i];
        }

        Int64 value = 12345;
        const bool hasMajority = MajorityElement::FindMajority(data, c.Count, value);
        CHECK(hasMajority == (c.HasMajority != 0));
        if (hasMajority)
        {
            CHECK(value == c.Majority);
        }
        else
        {
            CHECK(value == 12345);
        }

        Int64 third[2] = {12345, 12345};
        const UInt32 thirdCount = MajorityElement::FindMajorityThird(data, c.Count, third);
        CHECK(thirdCount == c.ThirdCount);
        for (UInt32 i = 0; i < thirdCount && i < 2; ++i)
        {
            CHECK(third[i] == c.ThirdValues[i]);
        }
    }

    /// <summary>回放加油站向量：可行起点与最少初始燃料。</summary>
    void ReplayGasCase(const ::ASL::Test::Round192GasCase& c)
    {
        using namespace ::ASL;
        using Algorithms::GasStation;

        Int64 gas[16] = {};
        Int64 cost[16] = {};
        for (UInt32 i = 0; i < c.Count && i < 16; ++i)
        {
            gas[i] = c.Gas[i];
            cost[i] = c.Cost[i];
        }

        CHECK(GasStation::CanCompleteCircuit(gas, cost, c.Count) == c.Start);
        CHECK(GasStation::MinimumInitialFuel(gas, cost, c.Count) == c.MinFuel);
    }

    /// <summary>三个模块的边界语义。</summary>
    void TestBatch192Edges()
    {
        using namespace ::ASL;
        using Algorithms::GasStation;
        using Algorithms::MajorityElement;
        using Algorithms::StockTrading;

        CHECK_SECTION("算法192 / 股票边界");

        CHECK(StockTrading::MaxProfitOneTransaction(nullptr, 5) == 0);
        CHECK(StockTrading::MaxProfitUnlimited(nullptr, 5) == 0);
        CHECK(StockTrading::MaxProfitAtMostK(nullptr, 5, 2) == 0);
        CHECK(StockTrading::MaxProfitWithCooldown(nullptr, 5) == 0);
        CHECK(StockTrading::MaxProfitWithFee(nullptr, 5, 2) == 0);

        const Int64 single[1] = {9};
        CHECK(StockTrading::MaxProfitOneTransaction(single, 1) == 0);
        CHECK(StockTrading::MaxProfitUnlimited(single, 1) == 0);
        CHECK(StockTrading::MaxProfitAtMostK(single, 1, 1) == 0);
        CHECK(StockTrading::MaxProfitWithCooldown(single, 1) == 0);
        CHECK(StockTrading::MaxProfitWithFee(single, 1, 3) == 0);

        const Int64 flat[2] = {4, 4};
        CHECK(StockTrading::MaxProfitOneTransaction(flat, 2) == 0);
        CHECK(StockTrading::MaxProfitAtMostK(flat, 2, 0) == 0);
        CHECK(StockTrading::MaxProfitWithFee(flat, 2, 5) == 0);

        const Int64 climb[4] = {1, 2, 3, 4};
        CHECK(StockTrading::MaxProfitUnlimited(climb, 4) == 3);
        CHECK(StockTrading::MaxProfitWithCooldown(climb, 4) == 3);
        CHECK(StockTrading::MaxProfitWithFee(climb, 4, 10) == 0);
        CHECK(StockTrading::MaxProfitAtMostK(climb, 4, 2) == 3);
        CHECK(StockTrading::MaxProfitAtMostK(climb, 4, 1) == 3);
        CHECK(StockTrading::MaxProfitAtMostK(climb, 4, 0) == 0);

        const Int64 dip[4] = {1, 5, 1, 5};
        CHECK(StockTrading::MaxProfitAtMostK(dip, 4, 2) == 8);
        CHECK(StockTrading::MaxProfitWithFee(dip, 4, 4) == 0);
        CHECK(StockTrading::MaxProfitWithFee(dip, 4, 3) == 2);

        CHECK_SECTION("算法192 / 多数元素边界");

        Int64 untouched = -7;
        CHECK(!MajorityElement::FindMajority(nullptr, 0, untouched));
        CHECK(!MajorityElement::FindMajority(nullptr, 4, untouched));
        CHECK(untouched == -7);
        CHECK(MajorityElement::CountOccurrences(nullptr, 4, 1) == 0);

        Int64 two[2] = {1, 2};
        CHECK(MajorityElement::CountOccurrences(two, 2, 2) == 1);
        CHECK(MajorityElement::FindMajorityThird(nullptr, 2, two) == 0);

        Int64 third[2] = {0, 0};
        CHECK(MajorityElement::FindMajorityThird(two, 2, nullptr) == 0);
        CHECK(MajorityElement::FindMajorityThird(two, 0, third) == 0);
        // 两个元素且 n == 2：阈值是 0，两个值都「严格超过三分之一」。
        CHECK(MajorityElement::FindMajorityThird(two, 2, third) == 2);
        CHECK(third[0] == 1 && third[1] == 2);

        const Int64 same3[3] = {7, 7, 7};
        CHECK(MajorityElement::FindMajority(same3, 3, untouched));
        CHECK(untouched == 7);
        CHECK(MajorityElement::FindMajorityThird(same3, 3, third) == 1);
        CHECK(third[0] == 7);

        const Int64 distinct3[3] = {1, 2, 3};
        CHECK(!MajorityElement::FindMajority(distinct3, 3, untouched));
        CHECK(MajorityElement::FindMajorityThird(distinct3, 3, third) == 0);

        const Int64 pair[6] = {4, 4, 5, 5, 6, 6};
        CHECK(!MajorityElement::FindMajority(pair, 6, untouched));
        CHECK(MajorityElement::FindMajorityThird(pair, 6, third) == 0);

        CHECK_SECTION("算法192 / 加油站边界");

        CHECK(GasStation::Unreachable == ~static_cast<SizeType>(0));
        CHECK(GasStation::CanCompleteCircuit(nullptr, nullptr, 0) == GasStation::Unreachable);
        CHECK(GasStation::CanCompleteCircuit(nullptr, nullptr, 3) == GasStation::Unreachable);

        const Int64 tinyGas[2] = {1, 2};
        const Int64 tinyCost[2] = {2, 3};
        CHECK(GasStation::CanCompleteCircuit(tinyGas, nullptr, 2) == GasStation::Unreachable);
        CHECK(GasStation::CanCompleteCircuit(nullptr, tinyCost, 2) == GasStation::Unreachable);

        CHECK(GasStation::MinimumInitialFuel(nullptr, nullptr, 0) == 0);
        CHECK(GasStation::MinimumInitialFuel(nullptr, tinyCost, 2) == GasStation::InvalidFuel);
        CHECK(GasStation::MinimumInitialFuel(tinyGas, nullptr, 2) == GasStation::InvalidFuel);

        const Int64 oneGas[1] = {5};
        const Int64 oneCost[1] = {3};
        CHECK(GasStation::CanCompleteCircuit(oneGas, oneCost, 1) == 0);
        CHECK(GasStation::MinimumInitialFuel(oneGas, oneCost, 1) == 0);

        const Int64 shortGas[1] = {2};
        const Int64 shortCost[1] = {4};
        CHECK(GasStation::CanCompleteCircuit(shortGas, shortCost, 1) == GasStation::Unreachable);
        CHECK(GasStation::MinimumInitialFuel(shortGas, shortCost, 1) == 2);

        const Int64 flatGas[3] = {2, 2, 2};
        CHECK(GasStation::CanCompleteCircuit(flatGas, flatGas, 3) == 0);
        CHECK(GasStation::MinimumInitialFuel(flatGas, flatGas, 3) == 0);

        const Int64 deepGas[3] = {0, 10, 0};
        const Int64 deepCost[3] = {5, 3, 0};
        CHECK(GasStation::MinimumInitialFuel(deepGas, deepCost, 3) == 5);
    }

    /// <summary>第 192 批入口。</summary>
    void TestRound192()
    {
        CHECK_SECTION("算法192 / 股票向量");
        for (const ::ASL::Test::Round192StockCase& c : ::ASL::Test::Round192StockCases)
        {
            ReplayStockCase(c);
        }

        CHECK_SECTION("算法192 / 多数元素向量");
        for (const ::ASL::Test::Round192MajorityCase& c :
             ::ASL::Test::Round192MajorityCases)
        {
            ReplayMajorityCase(c);
        }

        CHECK_SECTION("算法192 / 加油站向量");
        for (const ::ASL::Test::Round192GasCase& c : ::ASL::Test::Round192GasCases)
        {
            ReplayGasCase(c);
        }

        TestBatch192Edges();
    }
}  // namespace
