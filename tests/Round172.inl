// ============================================================================
//  第 172 批：网络（CIDR / MAC / RTT 估计 / AIMD 拥塞控制）
//  oracle：tools/round172_oracle.py
// ============================================================================
void TestRound172()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    {
        CHECK_SECTION("网络172 / CIDR 网段");
        for (const auto& c : CidrVCases)
        {
            Net::CidrBlock block;
            CHECK(block.Parse(StringView(c.text)));
            CHECK(block.Network() == c.network);
            CHECK(static_cast<int>(block.Prefix()) == c.prefix);
            CHECK(block.Broadcast() == c.broadcast);
            CHECK(block.HostCount() == c.hostCount);
        }
        Net::CidrBlock lan;
        CHECK(lan.Parse(StringView("192.168.1.0/24")));
        CHECK(lan.Contains(0xC0A80105u));    // 192.168.1.5
        CHECK(!lan.Contains(0xC0A80205u));   // 192.168.2.5
        Net::CidrBlock bad;
        CHECK(!bad.Parse(StringView("not-a-cidr")));
    }
    {
        CHECK_SECTION("网络172 / MAC 地址");
        for (const auto& c : MacVCases)
        {
            Net::MacAddressBits mac(c.bytes);
            CHECK(mac.ToColonString() == StringView(c.colon));
            CHECK(mac.ToDashString() == StringView(c.dash));
            CHECK(mac.ToUInt64() == c.numeric);
            CHECK((mac.IsMulticast() ? 1 : 0) == c.isMulticast);
            CHECK((mac.IsLocallyAdministered() ? 1 : 0) == c.isLocal);
            Net::MacAddressBits parsed;
            CHECK(parsed.Parse(StringView(c.colon)));
            CHECK(parsed.ToUInt64() == c.numeric);
        }
        Net::MacAddressBits invalid;
        CHECK(!invalid.Parse(StringView("zz:zz")));
    }
    {
        CHECK_SECTION("网络172 / RTT 估计");
        for (const auto& c : RttvCases)
        {
            Net::RttEstimator estimator;
            CHECK(!estimator.HasSample());
            for (int i = 0; i < c.opCount; ++i)
            {
                estimator.AddSample(c.ops[i].sample);
                CHECK(estimator.Srtt() == c.ops[i].expectedSrtt);
                CHECK(estimator.Rttvar() == c.ops[i].expectedRttvar);
            }
        }
        Net::RttEstimator estimator;
        estimator.AddSample(100);
        CHECK(estimator.Srtt() == 100 && estimator.Rttvar() == 50);
        CHECK(estimator.RetransmissionTimeout() == 300);
    }
    {
        CHECK_SECTION("网络172 / AIMD 拥塞控制");
        for (const auto& c : AimdSCases)
        {
            Net::CongestionControlAimd controller(c.initialCwnd, c.ssthresh);
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                if (op.kind == 0) { got = controller.OnAck(); }
                else if (op.kind == 1) { got = controller.OnLoss(); }
                else { got = controller.CongestionWindow(); }
                CHECK(got == op.expectedCwnd);
            }
        }
        Net::CongestionControlAimd controller(1, 8);
        CHECK(controller.InSlowStart());
        for (int i = 0; i < 3; ++i) { controller.OnAck(); }
        CHECK(controller.CongestionWindow() == 8);
        controller.OnAck();
        CHECK(controller.CongestionWindow() == 9 && !controller.InSlowStart());
        controller.OnLoss();
        CHECK(controller.CongestionWindow() == 1 && controller.SlowStartThreshold() == 4);
    }
}
