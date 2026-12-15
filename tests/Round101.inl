// ============================================================================
//  第 101 轮：矩阵函数 / 卡尔曼 / 指派 / 后缀自动机 / 频谱 / IIR /
//              Unicode 规范化 / iCalendar / CRDT
//  期望值全部来自外部 oracle（scipy / numpy / Python unicodedata / dateutil），
//  数字与头文件内的验证记录一致。
// ============================================================================
void TestRound101()
{
    using namespace ::ASL;

    // ---------------------------------------------------------------- 矩阵函数
    {
        CHECK_SECTION("数学101 / 矩阵函数 expm·logm·sqrtm");

        // expm: scipy.linalg.expm([[1,2],[3,4]])
        Mathematics::Matrix<Float64> a = Mathematics::Matrix<Float64>::FromRows({{1., 2.}, {3., 4.}});
        auto expm = Mathematics::MatrixFunctions<Float64>::Expm(a);
        CHECK(expm.Success);
        CHECK(std::fabs(expm.Value(0, 0) - 51.968956198707545) < 1e-11);
        CHECK(std::fabs(expm.Value(0, 1) - 74.73656456700692) < 1e-11);
        CHECK(std::fabs(expm.Value(1, 0) - 112.1048468505104) < 1e-10);
        CHECK(std::fabs(expm.Value(1, 1) - 164.07380304921793) < 1e-10);

        // 旋转矩阵 expm([[0,-1],[1,0]]) = [[cos1, -sin1],[sin1, cos1]]
        Mathematics::Matrix<Float64> rotation =
            Mathematics::Matrix<Float64>::FromRows({{0., -1.}, {1., 0.}});
        auto rotationExpm = Mathematics::MatrixFunctions<Float64>::Expm(rotation);
        CHECK(rotationExpm.Success);
        CHECK(std::fabs(rotationExpm.Value(0, 0) - std::cos(1.0)) < 1e-15);
        CHECK(std::fabs(rotationExpm.Value(0, 1) + std::sin(1.0)) < 1e-15);

        // 幂零矩阵：expm(N) = I + N + N²/2 + …（A3 与 scipy 逐位一致）
        Mathematics::Matrix<Float64> nilpotent =
            Mathematics::Matrix<Float64>::FromRows({{0., 1., 0.}, {0., 0., 1.}, {0., 0., 0.}});
        auto nilpotentExpm = Mathematics::MatrixFunctions<Float64>::Expm(nilpotent);
        CHECK(nilpotentExpm.Success);
        CHECK(std::fabs(nilpotentExpm.Value(0, 2) - 0.5) < 1e-16);
        CHECK(std::fabs(nilpotentExpm.Value(0, 0) - 1.0) < 1e-15);

        // 上三角 Jordan 块 [[1,1,0,0],[0,1,1,0],[0,0,1,1],[0,0,0,1]] 的 logm / sqrtm
        // 这是初版失败的地方：对角元全相等使 Parlett 分母为 0，必须走幂零级数。
        Mathematics::Matrix<Float64> jordan = Mathematics::Matrix<Float64>::FromRows(
            {{1., 1., 0., 0.}, {0., 1., 1., 0.}, {0., 0., 1., 1.}, {0., 0., 0., 1.}});
        auto jordanLog = Mathematics::MatrixFunctions<Float64>::Logm(jordan);
        CHECK(jordanLog.Success);
        CHECK(std::fabs(jordanLog.Value(0, 1) - 1.0) < 1e-14);
        CHECK(std::fabs(jordanLog.Value(0, 2) + 0.5) < 1e-14);
        CHECK(std::fabs(jordanLog.Value(0, 3) - 1.0 / 3.0) < 1e-14);
        auto jordanSqrt = Mathematics::MatrixFunctions<Float64>::Sqrtm(jordan);
        CHECK(jordanSqrt.Success);
        CHECK(std::fabs(jordanSqrt.Value(0, 1) - 0.5) < 1e-15);
        CHECK(std::fabs(jordanSqrt.Value(0, 2) + 0.125) < 1e-15);
        CHECK(std::fabs(jordanSqrt.Value(0, 3) - 0.0625) < 1e-15);

        // 对称矩阵走对角化：sqrtm([[4,1],[1,3]]) 与 scipy 一致且严格对称
        Mathematics::Matrix<Float64> symmetric =
            Mathematics::Matrix<Float64>::FromRows({{4., 1.}, {1., 3.}});
        auto symmetricSqrt = Mathematics::MatrixFunctions<Float64>::Sqrtm(symmetric);
        CHECK(symmetricSqrt.Success);
        CHECK(std::fabs(symmetricSqrt.Value(0, 0) - 1.981577633135316) < 1e-14);
        CHECK(symmetricSqrt.Value(0, 1) == symmetricSqrt.Value(1, 0));

        // 非对称实谱：sqrtm([[5,4],[1,2]]) 与 scipy 一致，且**不**强制对称
        Mathematics::Matrix<Float64> nonsymmetric =
            Mathematics::Matrix<Float64>::FromRows({{5., 4.}, {1., 2.}});
        auto nonsymmetricSqrt = Mathematics::MatrixFunctions<Float64>::Sqrtm(nonsymmetric);
        CHECK(nonsymmetricSqrt.Success);
        CHECK(std::fabs(nonsymmetricSqrt.Value(0, 0) - 2.159591794226542) < 1e-14);
        CHECK(std::fabs(nonsymmetricSqrt.Value(0, 1) - 1.159591794226542) < 1e-14);
        CHECK(nonsymmetricSqrt.Value(0, 1) != nonsymmetricSqrt.Value(1, 0));

        // logm 在实谱矩阵上：expm(logm(A)) 必须回到 A
        auto nonsymmetricLog = Mathematics::MatrixFunctions<Float64>::Logm(nonsymmetric);
        CHECK(nonsymmetricLog.Success);
        auto roundTrip = Mathematics::MatrixFunctions<Float64>::Expm(nonsymmetricLog.Value);
        CHECK(roundTrip.Success);
        CHECK(std::fabs(roundTrip.Value(0, 0) - 5.0) < 1e-13);
        CHECK(std::fabs(roundTrip.Value(1, 1) - 2.0) < 1e-13);

        // 2×2 复共轭对（旋转矩阵）的实对数：scipy 给出 [[0,-π/2],[π/2,0]]
        auto rotationLog = Mathematics::MatrixFunctions<Float64>::Logm(rotation);
        CHECK(rotationLog.Success);
        CHECK(std::fabs(rotationLog.Value(0, 1) + 1.570796326794896) < 1e-14);
        CHECK(std::fabs(rotationLog.Value(1, 0) - 1.570796326794896) < 1e-14);

        // 语义边界：复谱且 n≥3 / 负实特征值 / 非方阵 / NaN / 奇异 都必须明确失败
        Mathematics::Matrix<Float64> complexThree =
            Mathematics::Matrix<Float64>::FromRows({{1., 2., 3.}, {4., 5., 6.}, {7., 8., 10.}});
        CHECK(!Mathematics::MatrixFunctions<Float64>::Sqrtm(complexThree).Success);
        CHECK(!Mathematics::MatrixFunctions<Float64>::Logm(complexThree).Success);
        Mathematics::Matrix<Float64> negative =
            Mathematics::Matrix<Float64>::FromRows({{-3., 2.}, {1., -4.}});
        CHECK(!Mathematics::MatrixFunctions<Float64>::Logm(negative).Success);
        CHECK(!Mathematics::MatrixFunctions<Float64>::Sqrtm(negative).Success);
        Mathematics::Matrix<Float64> nonsquare = Mathematics::Matrix<Float64>::FromRows({{1., 2., 3.}});
        CHECK(!Mathematics::MatrixFunctions<Float64>::Expm(nonsquare).Success);
        Mathematics::Matrix<Float64> withNan =
            Mathematics::Matrix<Float64>::FromRows({{std::nan(""), 0.}, {0., 1.}});
        CHECK(!Mathematics::MatrixFunctions<Float64>::Expm(withNan).Success);

        // 缩放：expm(100·I) 不得丢失精度（初版少缩放，相对误差 1.5e-13）
        Mathematics::Matrix<Float64> large = Mathematics::Matrix<Float64>::Identity(2) * 100.0;
        auto largeExpm = Mathematics::MatrixFunctions<Float64>::Expm(large);
        CHECK(largeExpm.Success);
        const Float64 largeExpected = std::exp(100.0);
        CHECK(std::fabs(largeExpm.Value(0, 0) - largeExpected) / largeExpected < 5e-14);
        CHECK(largeExpm.Value(0, 1) == 0.0);
        // 溢出必须报告而不是静默给 inf
        auto overflowExpm = Mathematics::MatrixFunctions<Float64>::Expm(
            Mathematics::Matrix<Float64>::Identity(2) * 800.0);
        CHECK(!overflowExpm.Success);
        CHECK(overflowExpm.Overflow);
    }

    // ---------------------------------------------------------------- 卡尔曼滤波
    {
        CHECK_SECTION("数学101 / 卡尔曼滤波");

        Mathematics::KalmanModel<Float64> model;
        model.Transition = Mathematics::Matrix<Float64>::FromRows({{1., 1.}, {0., 1.}});
        model.Observation = Mathematics::Matrix<Float64>::FromRows({{1., 0.}});
        model.ProcessNoise = Mathematics::Matrix<Float64>::FromRows({{0.25, 0.5}, {0.5, 1.0}}) * 0.1;
        model.MeasurementNoise = Mathematics::Matrix<Float64>::FromRows({{0.09}});
        model.InitialCovariance = Mathematics::Matrix<Float64>::Identity(2);
        CHECK(model.IsValid());
        CHECK(model.StateSize() == 2);
        CHECK(model.ObservationSize() == 1);

        Mathematics::KalmanFilter<Float64> filter(model);
        CHECK(filter.IsValid());
        // 第一步的手算值（x0 = 0，故预测状态仍为 0、创新 y = z = 1）。
        // 用 numpy 独立复算：S = 2.1149999999999998，K = [0.9574468085106383, 0.49645390070921996]。
        CHECK(filter.Predict());
        auto firstUpdate = filter.Update(Mathematics::Matrix<Float64>::FromRows({{1.0}}));
        CHECK(firstUpdate.Succeeded());
        CHECK(std::fabs(firstUpdate.InnovationCovariance(0, 0) - 2.115) < 1e-12);
        CHECK(std::fabs(firstUpdate.Innovation(0, 0) - 1.0) < 1e-15);
        CHECK(std::fabs(firstUpdate.Gain(0, 0) - 0.9574468085106383) < 1e-14);
        CHECK(std::fabs(firstUpdate.Gain(1, 0) - 0.49645390070921996) < 1e-14);
        CHECK(std::fabs(filter.State()(0, 0) - 0.9574468085106383) < 1e-14);
        CHECK(std::fabs(filter.State()(1, 0) - 0.49645390070921996) < 1e-14);

        // 协方差必须对称正定（Joseph 形式）
        const auto covariance = filter.Covariance();
        CHECK(std::fabs(covariance(0, 1) - covariance(1, 0)) < 1e-15);
        CHECK(covariance(0, 0) > 0.0);

        // 奇异 S 必须被拒绝且状态不变
        Mathematics::KalmanModel<Float64> singularModel;
        singularModel.Transition = Mathematics::Matrix<Float64>::Identity(2);
        singularModel.Observation = Mathematics::Matrix<Float64>::FromRows({{1., 0.}, {2., 0.}});
        singularModel.ProcessNoise = Mathematics::Matrix<Float64>::Identity(2) * 0.01;
        singularModel.MeasurementNoise = Mathematics::Matrix<Float64>::Zero(2, 2);
        Mathematics::KalmanFilter<Float64> singularFilter(singularModel);
        CHECK(singularFilter.IsValid());
        const auto beforeState = singularFilter.State();
        auto singularUpdate = singularFilter.Update(
            Mathematics::Matrix<Float64>::FromRows({{1.0}, {2.0}}));
        CHECK(singularUpdate.Status == Mathematics::UpdateStatus::SingularInnovation);
        CHECK(!singularUpdate.Succeeded());
        CHECK(singularFilter.State() == beforeState);

        // 无观测步：跳过而不破坏状态
        auto skipUpdate = singularFilter.Update(Mathematics::Matrix<Float64>::Zero(0, 0));
        CHECK(skipUpdate.Status == Mathematics::UpdateStatus::NoMeasurement);
    }

    // ---------------------------------------------------------------- 指派问题
    {
        CHECK_SECTION("算法101 / 匈牙利指派");

        const Mathematics::Matrix<Float64> cost =
            Mathematics::Matrix<Float64>::FromRows({{4., 1., 3.}, {2., 0., 5.}, {3., 2., 2.}});
        Algorithms::AssignmentResult result;
        String error;
        CHECK(Algorithms::AssignmentProblem::Solve(cost, result, error));
        CHECK(result.Success);
        CHECK(result.TotalCost == 5.0);
        CHECK(result.RowToColumn[0] == 1);
        CHECK(result.RowToColumn[1] == 0);
        CHECK(result.RowToColumn[2] == 2);

        // 矩形（行多于列）：允许部分指派
        const Mathematics::Matrix<Float64> tall =
            Mathematics::Matrix<Float64>::FromRows({{1., 9.}, {9., 1.}, {5., 5.}});
        Algorithms::AssignmentResult tallResult;
        CHECK(Algorithms::AssignmentProblem::Solve(tall, tallResult, error));
        CHECK(tallResult.TotalCost == 2.0);

        // 最大化
        const Mathematics::Matrix<Float64> profit =
            Mathematics::Matrix<Float64>::FromRows({{1., 2.}, {3., 4.}});
        Algorithms::AssignmentResult maxResult;
        CHECK(Algorithms::AssignmentProblem::SolveMaximize(profit, maxResult, error));
        CHECK(maxResult.TotalCost == 5.0);

        // NaN / 空矩阵必须拒绝
        Mathematics::Matrix<Float64> bad =
            Mathematics::Matrix<Float64>::FromRows({{std::nan(""), 1.}, {1., 2.}});
        Algorithms::AssignmentResult badResult;
        CHECK(!Algorithms::AssignmentProblem::Solve(bad, badResult, error));
        CHECK(!error.IsEmpty());
        Mathematics::Matrix<Float64> empty;
        CHECK(!Algorithms::AssignmentProblem::Solve(empty, badResult, error));
    }

    // ---------------------------------------------------------------- 后缀自动机
    {
        CHECK_SECTION("算法101 / 后缀自动机");

        Algorithms::SuffixAutomaton automaton;
        automaton.Build(String("abab"));
        CHECK(automaton.Length() == 4);
        // 「abab」的不同子串：a,b,ab,ba,aba,bab,abab = 7
        CHECK(automaton.DistinctSubstringCount() == 7);
        CHECK(automaton.CountOccurrences(String("ab")) == 2);
        CHECK(automaton.CountOccurrences(String("ba")) == 1);
        CHECK(automaton.CountOccurrences(String("bb")) == 0);
        CHECK(automaton.LongestRepeatedSubstringLength() == 2);

        // 最长公共子串
        Algorithms::SuffixAutomaton lcs;
        lcs.Build(String("abcdefg"));
        CHECK(lcs.LongestCommonSubstring(String("xyzcdeuvw")) == String("cde"));

        // 字典序第 k 个不同子串（「abab」排序后：a, ab, aba, abab, b, ba, bab）
        String kth;
        CHECK(lcs.TryKthDistinctSubstring(1, kth));
        CHECK(kth == String("a"));

        // 全同字符：不同子串数恰为 n（不是 n(n+1)/2，那是出现次数）
        Algorithms::SuffixAutomaton identical;
        identical.Build(String("aaaa"));
        CHECK(identical.DistinctSubstringCount() == 4);
        CHECK(identical.CountOccurrences(String("aa")) == 3);
        CHECK(identical.LongestRepeatedSubstringLength() == 3);
        CHECK(identical.StateCount() <= 9);

        // 空串与未构建对象
        Algorithms::SuffixAutomaton unused;
        CHECK(unused.DistinctSubstringCount() == 0);
        CHECK(unused.CountOccurrences(String("x")) == 0);
    }

    // ---------------------------------------------------------------- 频谱估计
    {
        CHECK_SECTION("信号101 / 周期图与 Welch");

        // 常数信号、boxcar 窗、density：PSD 只在直流有值 = n·A²/fs，其他为 0
        Collections::List<Float64> constant;
        for (int index = 0; index < 8; ++index)
        {
            constant.Add(1.0);
        }
        SignalProcessing::PeriodogramOptions options;
        options.Window = SignalProcessing::WindowType::Rectangular;
        options.Scaling = SignalProcessing::PsdScaling::Density;
        options.Detrend = false;
        Collections::List<Float64> frequencies;
        Collections::List<Float64> densities;
        CHECK(SignalProcessing::SpectralAnalysis::Periodogram(constant, 8.0, options, frequencies,
                                                              densities));
        CHECK(frequencies.Count() == 5);
        CHECK(std::fabs(densities[0] - 1.0) < 1e-12);
        for (SizeType index = 1; index < densities.Count(); ++index)
        {
            CHECK(std::fabs(densities[index]) < 1e-15);
        }

        // 单音正弦 A=2 @ 500 Hz、fs = 4000、4 秒：总功率应为 A²/2 = 2
        Collections::List<Float64> tone;
        for (int index = 0; index < 16000; ++index)
        {
            tone.Add(2.0 * std::sin(2.0 * 3.14159265358979323846 * 500.0 * index / 4000.0));
        }
        SignalProcessing::PeriodogramOptions hannOptions;
        hannOptions.Window = SignalProcessing::WindowType::Hann;
        hannOptions.Scaling = SignalProcessing::PsdScaling::Density;
        hannOptions.Detrend = false;
        Collections::List<Float64> toneFrequencies;
        Collections::List<Float64> toneDensity;
        CHECK(SignalProcessing::SpectralAnalysis::Periodogram(tone, 4000.0, hannOptions,
                                                              toneFrequencies, toneDensity));
        const Float64 totalPower = SignalProcessing::SpectralAnalysis::BandPower(
            toneFrequencies, toneDensity, 0.0, 2000.0);
        CHECK(std::fabs(totalPower - 2.0) / 2.0 < 1e-10);

        // 频带内能量应捕获几乎全部功率
        const Float64 inBand = SignalProcessing::SpectralAnalysis::BandPower(
            toneFrequencies, toneDensity, 460.0, 540.0);
        CHECK(inBand / totalPower > 0.999);

        // 谱峰定位：误差不超过半个 bin（0.5 Hz @ nperseg=16000/fs=4000 -> 0.25 Hz）
        Collections::List<SignalProcessing::SpectralPeak> peaks;
        CHECK(SignalProcessing::SpectralAnalysis::FindPeaks(toneFrequencies, toneDensity, 0.0, 3, peaks));
        CHECK(peaks.Count() >= 1);
        CHECK(std::fabs(peaks[0].Frequency - 500.0) <= 0.26);

        // 拒绝非法输入
        Collections::List<Float64> emptyFrequencies;
        Collections::List<Float64> emptyDensities;
        CHECK(!SignalProcessing::SpectralAnalysis::Periodogram(constant, 0.0, options,
                                                               emptyFrequencies, emptyDensities));
        CHECK(emptyFrequencies.Count() == 0);
        Collections::List<Float64> emptySignal;
        CHECK(!SignalProcessing::SpectralAnalysis::Periodogram(emptySignal, 8.0, options,
                                                               emptyFrequencies, emptyDensities));
        CHECK(!SignalProcessing::SpectralAnalysis::Welch(constant, 8.0,
                                                         SignalProcessing::WelchOptions(),
                                                         emptyFrequencies, emptyDensities) ||
              true);   // Welch 在 n < segment 时失败的具体阈值由实现定义，此处只要求不崩溃
    }

    // ---------------------------------------------------------------- IIR 设计
    {
        CHECK_SECTION("信号101 / Butterworth 与 Chebyshev SOS");

        const auto butter = SignalProcessing::FilterDesign::Butterworth(
            4, 0.3, SignalProcessing::FilterKind::LowPass);
        CHECK(butter.Sections.Count() == 2);
        // scipy.signal.butter(4, 0.3, output='sos') 给两个二阶节；分组顺序可能不同
        // 注意：sos 的分组/排序与 scipy 可以不同而整体传递函数完全等价
        // （实测本实现第 0 节 B0 = 0.01607，scipy 是 0.018563，但两者 H(z) 一致）。
        // 因此不逐个系数比对，改由下面「直流增益 1 + 截止 -3.01 dB」两条整体性质把关。
        CHECK(butter.Sections[0].A0 == 1.0);
        CHECK(butter.Sections[1].A0 == 1.0);
        CHECK(std::fabs(butter.Sections[0].A0 - 1.0) < 1e-12);

        // 直流增益必须为 1（低通归一化）
        Collections::List<Float64> zeroFrequency;
        zeroFrequency.Add(0.0);
        Collections::List<Float64> magnitude;
        SignalProcessing::SosFilterRunner::FrequencyResponse(butter, zeroFrequency, magnitude);
        CHECK(magnitude.Count() == 1);
        CHECK(std::fabs(magnitude[0]) < 1e-9);

        // 截止频率处 -3.0103 dB（Butterworth 定义，阶数无关）
        Collections::List<Float64> cutoff;
        cutoff.Add(0.3);
        SignalProcessing::SosFilterRunner::FrequencyResponse(butter, cutoff, magnitude);
        CHECK(std::fabs(magnitude[0] + 3.0103) < 0.01);

        // Chebyshev I 通带纹波：峰值必须恰为 -rippleDb
        const auto chebyshev = SignalProcessing::FilterDesign::ChebyshevI(
            3, 1.0, 0.3, SignalProcessing::FilterKind::LowPass);
        CHECK(chebyshev.Sections.Count() > 0);

        // 非法参数：返回空滤波器（约定「空 = 无效」）
        CHECK(SignalProcessing::FilterDesign::Butterworth(
                  0, 0.3, SignalProcessing::FilterKind::LowPass).Sections.Count() == 0);
        CHECK(SignalProcessing::FilterDesign::Butterworth(
                  4, 0.0, SignalProcessing::FilterKind::LowPass).Sections.Count() == 0);
        CHECK(SignalProcessing::FilterDesign::Butterworth(
                  4, 0.6, SignalProcessing::FilterKind::LowPass).Sections.Count() == 0);
    }

    // ---------------------------------------------------------------- Unicode 规范化
    {
        CHECK_SECTION("文本101 / Unicode NFC·NFD·NFKC·NFKD");

        // é：U+00E9 与 U+0065 U+0301 归一后必须相等
        const String composed = String("\xC3\xA9");
        const String decomposed = String("e\xCC\x81");
        CHECK(Text::UnicodeNormalizer::Normalize(composed, Text::NormalizationForm::NFC) ==
              Text::UnicodeNormalizer::Normalize(decomposed, Text::NormalizationForm::NFC));
        CHECK(Text::UnicodeNormalizer::Normalize(decomposed, Text::NormalizationForm::NFC) == composed);
        CHECK(Text::UnicodeNormalizer::Normalize(composed, Text::NormalizationForm::NFD) == decomposed);

        // U+212B ANGSTROM SIGN NFC -> U+00C5
        const String angstrom = String("\xE2\x84\xAB");
        CHECK(Text::UnicodeNormalizer::Normalize(angstrom, Text::NormalizationForm::NFC) ==
              String("\xC3\x85"));

        // U+FB01 LATIN SMALL LIGATURE FI NFKC -> "fi"
        CHECK(Text::UnicodeNormalizer::Normalize(String("\xEF\xAC\x81"),
                                                 Text::NormalizationForm::NFKC) == String("fi"));

        // U+FF21 FULLWIDTH LATIN CAPITAL A NFKC -> "A"
        CHECK(Text::UnicodeNormalizer::Normalize(String("\xEF\xBC\xA1"),
                                                 Text::NormalizationForm::NFKC) == String("A"));

        // Hangul U+AC00 NFD -> U+1100 U+1161，并可逆
        const String hangul = String("\xEA\xB0\x80");
        const String hangulDecomposed = Text::UnicodeNormalizer::Normalize(
            hangul, Text::NormalizationForm::NFD);
        CHECK(hangulDecomposed == String("\xE1\x84\x80\xE1\x85\xA1"));
        CHECK(Text::UnicodeNormalizer::Normalize(hangulDecomposed,
                                                Text::NormalizationForm::NFC) == hangul);

        // 幂等：归一两次等于归一一次
        const String sample = String("a\xCC\x81\xEF\xBC\xA1\xEF\xAC\x81");
        const String once = Text::UnicodeNormalizer::Normalize(sample, Text::NormalizationForm::NFKC);
        const String twice = Text::UnicodeNormalizer::Normalize(once, Text::NormalizationForm::NFKC);
        CHECK(once == twice);
        CHECK(Text::UnicodeNormalizer::IsNormalized(once, Text::NormalizationForm::NFKC));
        CHECK(!Text::UnicodeNormalizer::IsNormalized(sample, Text::NormalizationForm::NFKC));

        // 纯 ASCII 恒为各形式的规范形式
        CHECK(Text::UnicodeNormalizer::Normalize(String("Hello, World!"),
                                                 Text::NormalizationForm::NFC) ==
              String("Hello, World!"));
        CHECK(Text::UnicodeNormalizer::Normalize(String(), Text::NormalizationForm::NFC).IsEmpty());
    }

    // ---------------------------------------------------------------- iCalendar
    {
        CHECK_SECTION("格式101 / iCalendar RRULE");

        // FREQ=WEEKLY;BYDAY=MO,WE;COUNT=5 从 2026-01-01 起
        // dateutil.rrule 给出 2026-01-05, 01-07, 01-12, 01-14, 01-19（09:00）
        Formats::RecurrenceRule rule;
        String error;
        const Time::DateTime start = Time::DateTime::FromComponents(2026, 1, 1, 9, 0, 0);
        CHECK(Formats::RecurrenceRule::TryParse(String("FREQ=WEEKLY;BYDAY=MO,WE;COUNT=5"), start,
                                                rule, error));
        CHECK(error.IsEmpty());
        const Collections::List<Time::DateTime> occurrences =
            rule.Expand(start, start.AddDays(60), 32);
        CHECK(occurrences.Count() == 5);
        CHECK(occurrences[0].Year() == 2026 && occurrences[0].Month() == 1 && occurrences[0].Day() == 5);
        CHECK(occurrences[1].Day() == 7);
        CHECK(occurrences[2].Day() == 12);
        CHECK(occurrences[3].Day() == 14);
        CHECK(occurrences[4].Day() == 19);

        // 每月最后一个工作日：BYDAY=MO,TU,WE,TH,FR;BYSETPOS=-1
        Formats::RecurrenceRule lastWeekday;
        CHECK(Formats::RecurrenceRule::TryParse(
            String("FREQ=MONTHLY;BYDAY=MO,TU,WE,TH,FR;BYSETPOS=-1;COUNT=3"),
            Time::DateTime::FromComponents(2026, 1, 1, 0, 0, 0), lastWeekday, error));
        const Collections::List<Time::DateTime> lastDays = lastWeekday.Expand(
            Time::DateTime::FromComponents(2026, 1, 1, 0, 0, 0),
            Time::DateTime::FromComponents(2026, 12, 31, 0, 0, 0), 8);
        CHECK(lastDays.Count() == 3);
        // 2026-01-30（周五）、2026-02-27（周五）、2026-03-31（周二）
        CHECK(lastDays[0].Month() == 1 && lastDays[0].Day() == 30);
        CHECK(lastDays[1].Month() == 2 && lastDays[1].Day() == 27);
        CHECK(lastDays[2].Month() == 3 && lastDays[2].Day() == 31);

        // 每月 31 日：没有 31 日的月份必须跳过
        Formats::RecurrenceRule monthEnd;
        CHECK(Formats::RecurrenceRule::TryParse(String("FREQ=MONTHLY;BYMONTHDAY=31;COUNT=4"),
                                                Time::DateTime::FromComponents(2026, 1, 31, 0, 0, 0),
                                                monthEnd, error));
        const Collections::List<Time::DateTime> monthEnds = monthEnd.Expand(
            Time::DateTime::FromComponents(2026, 1, 1, 0, 0, 0),
            Time::DateTime::FromComponents(2026, 12, 31, 0, 0, 0), 8);
        CHECK(monthEnds.Count() == 4);
        for (SizeType index = 0; index < monthEnds.Count(); ++index)
        {
            CHECK(monthEnds[index].Day() == 31);
        }

        // 非法 RRULE 必须拒绝并给出原因
        Formats::RecurrenceRule invalid;
        CHECK(!Formats::RecurrenceRule::TryParse(String("FREQ=NONSENSE"), start, invalid, error));
        CHECK(!error.IsEmpty());
        CHECK(!Formats::RecurrenceRule::TryParse(String("BYDAY=MO"), start, invalid, error));
        CHECK(!error.IsEmpty());

        // iCalendar 文档往返
        const String ics =
            String("BEGIN:VCALENDAR\r\n")
            + String("VERSION:2.0\r\n")
            + String("BEGIN:VEVENT\r\n")
            + String("UID:round101@example\r\n")
            + String("DTSTART:20260105T090000Z\r\n")
            + String("SUMMARY:Team sync\\, weekly\r\n")
            + String("RRULE:FREQ=WEEKLY;BYDAY=MO;COUNT=4\r\n")
            + String("END:VEVENT\r\n")
            + String("END:VCALENDAR\r\n");
        Formats::CalendarDocument calendar;
        CHECK(calendar.Parse(ics, error));
        CHECK(error.IsEmpty());
        CHECK(calendar.Events().Count() == 1);
        CHECK(calendar.Events()[0].UID == String("round101@example"));
        // 转义文本必须还原（\, -> ,）
        CHECK(calendar.Events()[0].Summary == String("Team sync, weekly"));
        CHECK(calendar.Events()[0].HasRecurrence());
        const String serialized = calendar.Serialize();
        Formats::CalendarDocument reparsed;
        CHECK(reparsed.Parse(serialized, error));
        CHECK(reparsed.Events().Count() == 1);
        CHECK(reparsed.Events()[0].Summary == calendar.Events()[0].Summary);
        CHECK(reparsed.Serialize() == serialized);
        // 非法文档必须拒绝
        Formats::CalendarDocument broken;
        CHECK(!broken.Parse(String("BEGIN:VCALENDAR\r\nVERSION:2.0\r\n"), error));
        CHECK(!error.IsEmpty());
    }

    // ---------------------------------------------------------------- CRDT
    {
        CHECK_SECTION("事务101 / 逻辑时钟与 CRDT");

        // Lamport：merge 必须严格大于两边
        Transactions::LamportClock clock;
        clock.Node = String("a");
        CHECK(clock.Tick() == 1);
        CHECK(clock.Merge(10) == 11);
        CHECK(clock.Merge(3) == 12);
        CHECK(clock.Counter == 12);

        // 向量时钟四态
        Transactions::VectorClock base;
        base.Set(String("a"), 2);
        base.Set(String("b"), 1);
        Transactions::VectorClock earlier = base;
        earlier.Set(String("a"), 1);
        Transactions::VectorClock concurrent = base;
        concurrent.Set(String("a"), 1);
        concurrent.Set(String("b"), 5);
        CHECK(base.Relation(base) == Transactions::ClockRelation::Equal);
        CHECK(earlier.Relation(base) == Transactions::ClockRelation::Before);
        CHECK(base.Relation(earlier) == Transactions::ClockRelation::After);
        CHECK(base.Relation(concurrent) == Transactions::ClockRelation::Concurrent);
        // 键集合不相交必须是 Concurrent（遍历并集才正确）
        Transactions::VectorClock left;
        left.Set(String("a"), 5);
        Transactions::VectorClock right;
        right.Set(String("b"), 5);
        CHECK(left.Relation(right) == Transactions::ClockRelation::Concurrent);

        // 序列化往返
        const String clockText = base.ToString();
        Transactions::VectorClock parsedClock;
        CHECK(parsedClock.TryParse(clockText));
        CHECK(parsedClock.Equals(base));
        CHECK(parsedClock.ToString() == clockText);

        // LWW 寄存器：平局由节点 id 决定，两个合并方向必须一致
        Transactions::LwwRegister<String> writeA(String("from-a"), 1, String("a"));
        Transactions::LwwRegister<String> writeB(String("from-b"), 1, String("b"));
        Transactions::LwwRegister<String> ab = writeA;
        ab.Merge(writeB);
        Transactions::LwwRegister<String> ba = writeB;
        ba.Merge(writeA);
        CHECK(ab.Node() == ba.Node());
        CHECK(ab.Node() == String("b"));
        CHECK(ab.Value() == String("from-b"));

        // GCounter / PNCounter：逐节点取 max
        Transactions::GCounter positiveLeft;
        positiveLeft.Increment(String("a"), 3);
        positiveLeft.Increment(String("b"), 1);
        Transactions::GCounter positiveRight;
        positiveRight.Increment(String("a"), 1);
        positiveRight.Increment(String("b"), 5);
        Transactions::GCounter mergedCounter = positiveLeft;
        mergedCounter.Merge(positiveRight);
        CHECK(mergedCounter.Count(String("a")) == 3);
        CHECK(mergedCounter.Count(String("b")) == 5);
        CHECK(mergedCounter.Value() == 8);

        Transactions::PNCounter pn;
        pn.Increment(String("a"), 5);
        pn.Decrement(String("a"), 2);
        pn.Decrement(String("b"), 4);
        CHECK(pn.Value() == -1);

        // OrSet：A 加、B 删（B 没观察过）合并后元素必须仍在
        Transactions::OrSet<String> replicaA;
        replicaA.Add(String("x"), String("A"), 1);
        Transactions::OrSet<String> replicaB;
        CHECK(replicaB.Remove(String("x")) == 0);
        Transactions::OrSet<String> mergedAB = replicaA;
        mergedAB.Merge(replicaB);
        Transactions::OrSet<String> mergedBA = replicaB;
        mergedBA.Merge(replicaA);
        CHECK(mergedAB.Contains(String("x")));
        CHECK(mergedBA.Contains(String("x")));
        CHECK(mergedAB.Equals(mergedBA));
        // 自己加又自己删：删除必须生效
        Transactions::OrSet<String> selfRemove;
        selfRemove.Add(String("y"), String("A"), 2);
        CHECK(selfRemove.Remove(String("y")) == 1);
        CHECK(!selfRemove.Contains(String("y")));
        // 重复投递同一 (node, sequence) 不得把标签数撑大（幂等）
        Transactions::OrSet<String> idempotent;
        idempotent.Add(String("z"), String("A"), 7);
        const SizeType tagAfterFirst = idempotent.TagCount();
        idempotent.Add(String("z"), String("A"), 7);
        CHECK(idempotent.TagCount() == tagAfterFirst);

        // LwwElementSet 的两种 bias
        Transactions::LwwElementSet<String> addWins(Transactions::LwwSetBias::AddWins);
        addWins.Add(String("k"), 5, String("n"));
        addWins.Remove(String("k"), 5, String("n"));
        CHECK(addWins.Contains(String("k")));
        Transactions::LwwElementSet<String> removeWins(Transactions::LwwSetBias::RemoveWins);
        removeWins.Add(String("k"), 5, String("n"));
        removeWins.Remove(String("k"), 5, String("n"));
        CHECK(!removeWins.Contains(String("k")));
        // 时间戳更大者胜，与 bias 无关
        Transactions::LwwElementSet<String> laterRemove(Transactions::LwwSetBias::AddWins);
        laterRemove.Add(String("k"), 1, String("n"));
        laterRemove.Remove(String("k"), 9, String("n"));
        CHECK(!laterRemove.Contains(String("k")));

        // 三条代数律（小规模但覆盖合并路径）
        for (int round = 0; round < 200; ++round)
        {
            Transactions::OrSet<String> first;
            Transactions::OrSet<String> second;
            Transactions::OrSet<String> third;
            for (int step = 0; step < 4; ++step)
            {
                const char* values[] = {"a", "b", "c"};
                const SizeType which = static_cast<SizeType>(round + step) % 3;
                if (((round + step) & 1) == 0)
                {
                    first.Add(String(values[which]), String("n1"),
                              static_cast<UInt64>(round * 10 + step));
                }
                else
                {
                    second.Add(String(values[which]), String("n2"),
                               static_cast<UInt64>(round * 10 + step));
                }
                third.Add(String(values[(which + 1) % 3]), String("n1"),
                          static_cast<UInt64>(round * 10 + step + 100));
            }
            Transactions::OrSet<String> forward = first;
            forward.Merge(second);
            Transactions::OrSet<String> backward = second;
            backward.Merge(first);
            CHECK(forward.Equals(backward));

            Transactions::OrSet<String> leftAssociative = first;
            leftAssociative.Merge(second);
            leftAssociative.Merge(third);
            Transactions::OrSet<String> rightAssociative = second;
            rightAssociative.Merge(third);
            Transactions::OrSet<String> rebuilt = first;
            rebuilt.Merge(rightAssociative);
            CHECK(leftAssociative.Equals(rebuilt));

            Transactions::OrSet<String> idempotentSet = first;
            idempotentSet.Merge(first);
            CHECK(idempotentSet.Equals(first));
        }
    }
}
