#!/usr/bin/env bash
# ============================================================================
#  AISlopLibrary (ASL) 构建脚本
#
#  使用 Visual Studio 自带的 clang 工具集（clang.exe + MSVC 头文件），
#  不依赖 CMake。若需要正式构建，请优先使用 CMakeLists.txt。
#
#  用法：
#      ./build.sh              # 编译并运行测试（Release）
#      ./build.sh debug        # 编译并运行测试（-O0 -g）
#      ./build.sh only         # 只编译测试，不运行
#      ./build.sh release      # 同默认（-O2），显式别名
#      ./build.sh check        # 只做语法检查（-fsyntax-only，约 27s，最快反馈）
#      ./build.sh pch          # 生成预编译头并用它编译测试（多 TU 工程适用）
#      ./build.sh bench        # 编译并运行性能冒烟测试
#      ./build.sh hotbench     # 高频路径扫描（自带 std 基线，找热点用）
#      ./build.sh scriptbench    # 脚本 VM 多场景基准
#      ./build.sh stringbench   # String/SSO/Builder 基准
#      ./build.sh listbench     # List 前向区间构造基准
#      ./build.sh emitbench     # ILGenerator 字符串/成员去重基准
#      ./build.sh rgbench       # RenderGraphCompiler 冷暖编译基准
#      ./build.sh matrixautobench # 矩阵多尺寸基准（保留自动向量化）
#      ./build.sh sortbench    # 编译并运行排序全场景对比（Rust 形式 vs 原实现 vs std）
#      ./build.sh latest       # 用最新语言标准（clang -std=c++2c）编译并运行测试
#
#  测试筛选（改一处模块时不必等全量）：
#      ASL_TEST_ONLY=245,246 ./build.sh debug    # 只跑名字含 245 或 246 的用例
#      ASL_TEST_SKIP=Net     ./build.sh release  # 跳过名字含 Net 的用例
#      ASL_TEST_TIMING=1     ./build.sh debug    # 结束时列出最慢的 12 个小节
#  用例名就是函数名（如 TestRound245），子串匹配、逗号分隔。
#
#  SIMD 级别（默认不加 -m 开关，SSE2 基线，产物可移植）：
#      ASL_SIMD=avx2 ./build.sh release          # 加 -mavx2，激活 32 字节内核
#      ASL_SIMD=native ./build.sh release        # 按本机 CPU 最优，产物不可移植
#
#  可选模块（默认开启，用 -D 关闭）：
#      ASL_ENABLE_PLATFORM_BINDINGS=0   一次性关掉所有平台绑定模块
#      ASL_ENABLE_DRAWING=0             只关 Drawing（软件光栅化 + PNG）
#      ASL_ENABLE_MEDIA=0               只关 Media（系统提示音 / WAV 播放）
#
#  编译效率（clang 22 / MSVC STL 实测，见各分域汇总头注释）
#  --------------------------------------------------------------------------
#  瓶颈不在头文件解析：两个全量汇总头预处理 556078 行、前端约 6.9~12.3 秒，
#  而单个 37921 行测试 TU 的完整 -O2 编译约 156.7 秒，其中指令选择占绝大部分。
#  因此按收益排序：
#    1) 按需包含：只包含需要的分域头（ASL/Core/Core.h 等），前端 12.3s → 2.3s；
#    2) 拆分大型 TU 并并行编译：8 个 TU 串行 145.7s → 并行 23.3s（6.3x）；
#    3) 多 TU 工程用 PCH：并行 23.3s → 6.4s（再 3.6x，合计 22.6x）；
#    4) 日常改动用 `check`（约 27s）或 `debug`（-O0，约 25s）代替 -O2 全量。
#  注意：PCH 对**单个巨型 TU 是负收益**（本仓库测试 TU 实测 338s > 156s），
#  因为省下的前端时间抵不过 PCH 反序列化开销；PCH 只对多个中小型 TU 有效。
#  同理，C++20 Modules 在本库收益上限仅约 4.4%（它加速的正是头文件解析），
#  且宏无法导出、平台宏卫生依赖 include 顺序，故不引入（详见工作日志）。
# ============================================================================
set -euo pipefail

MODE="${1:-run}"

# ---- 定位工具链 ------------------------------------------------------------
find_clang()
{
    for root in "/c/Program Files/Microsoft Visual Studio/18" \
                "/c/Program Files/Microsoft Visual Studio/2022" \
                "/c/Program Files (x86)/Microsoft Visual Studio/2019"; do
        local candidate
        candidate="$(ls -d "$root"/*/VC/Tools/Llvm/x64/bin/clang.exe 2>/dev/null | head -n 1)"
        if [ -n "${candidate}" ]; then
            echo "${candidate}"
            return 0
        fi
    done
    command -v clang 2>/dev/null || true
}

CLANG="$(find_clang)"
if [ -z "${CLANG}" ]; then
    echo "[build] 未找到 clang，请安装 Visual Studio 的 C++ Clang 工具集" >&2
    exit 1
fi

# ---- 定位 MSVC 标准库头文件 ------------------------------------------------
find_msvc_include()
{
    for root in "/c/Program Files/Microsoft Visual Studio/18" \
                "/c/Program Files/Microsoft Visual Studio/2022" \
                "/c/Program Files (x86)/Microsoft Visual Studio/2019"; do
        local candidate
        candidate="$(ls -d "$root"/*/VC/Tools/MSVC/*/include 2>/dev/null | sort -r | head -n 1)"
        if [ -n "${candidate}" ]; then
            echo "${candidate}"
            return 0
        fi
    done
    echo ""
}

MSVC_INCLUDE="$(find_msvc_include)"
WORKDIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUTPUT="${WORKDIR}/build/ASL_Tests.exe"

mkdir -p "${WORKDIR}/build"

# ---- Windows 宏卫生静态守卫 -------------------------------------------------
# 纯文本检查，不依赖编译器。任何新增的 <windows.h> 引入点若忘了紧跟
# WindowsAnsiMapping.h，都会在这里直接失败，而不是等到跨 TU 链接时
# 才以 ODR 违规的形式暴露。
if command -v python >/dev/null 2>&1; then
    python "${WORKDIR}/tools/CheckWindowsHeaders.py" || exit 1
fi

# 语言标准：默认 C++20；latest 模式用 clang 当前支持的最新草案（c++2c = C++26）
STD_FLAG="-std=c++20"
if [ "${MODE}" = "latest" ]; then
    STD_FLAG="-std=c++2c"
fi

FLAGS=(${STD_FLAG} -Wno-character-conversion -I"${WORKDIR}")
if [ -n "${MSVC_INCLUDE}" ]; then
    FLAGS+=(-I"${MSVC_INCLUDE}")
fi

if [ "${MODE}" = "debug" ]; then
    FLAGS+=(-O0 -g)
    echo "[build] 模式：debug"
elif [ "${MODE}" = "latest" ]; then
    FLAGS+=(-O2 -DNDEBUG)
    echo "[build] 模式：latest(${STD_FLAG} -O2)"
else
    # 默认 release；release 只是显式别名（与 only/run/bench 一致走 -O2）
    FLAGS+=(-O2 -DNDEBUG)
    echo "[build] 模式：release(-O2)"
fi

# ---- SIMD 级别 -------------------------------------------------------------
# 默认**不加**任何 -m 开关：ASL_HAS_AVX2 == 0，产物跑在任何 x86-64 上（SSE2 基线，
# 该基线本身已经是向量化的，见 String.h / Encoding.h 里的 16 字节内核）。
#   ASL_SIMD=avx2    → -mavx2，编译期 __AVX2__ 成立，激活头文件里全部 32 字节内核；
#                      产物要求 CPU 支持 AVX2（Haswell 2013 起），不可在更老的机器上跑。
#   ASL_SIMD=native  → -march=native，按本机 CPU 取最优（可能含 AVX-512），不可移植。
# 之所以不做「运行时自动分派」：本库是 header-only，分派需要在每个热点函数里
# 生成两份 target 变体并加一次间接调用，短串路径（IndexOf 之类 ~1 ns）会被这次
# 调用直接吃掉收益；大缓冲区路径已经用 memchr 的运行时 SIMD 分派兜底。
case "${ASL_SIMD:-}" in
    ""|none)
        ;;
    avx2)
        FLAGS+=(-mavx2)
        echo "[build] SIMD：AVX2（产物需 AVX2 CPU）"
        ;;
    native)
        FLAGS+=(-march=native)
        echo "[build] SIMD：-march=native（产物不可移植）"
        ;;
    *)
        echo "[build] 未知 ASL_SIMD=${ASL_SIMD}（可选 avx2 / native）" >&2
        exit 1
        ;;
esac

SOURCE="${WORKDIR}/tests/ASL_Tests.cpp"
if [ "${MODE}" = "bench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_Benchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_Benchmark.exe"
elif [ "${MODE}" = "hotbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_HotSweepBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_HotSweepBenchmark.exe"
elif [ "${MODE}" = "sortbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_SortBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_SortBenchmark.exe"
elif [ "${MODE}" = "simdbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_SimdBenchmark.cpp"
elif [ "${MODE}" = "stringbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_StringBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_StringBenchmark.exe"
elif [ "${MODE}" = "listbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_ListBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_ListBenchmark.exe"
elif [ "${MODE}" = "emitbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_EmitBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_EmitBenchmark.exe"
elif [ "${MODE}" = "rgbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_RenderGraphBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_RenderGraphBenchmark.exe"
elif [ "${MODE}" = "scriptbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_ScriptBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_ScriptBenchmark.exe"
elif [ "${MODE}" = "bvhbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_BvhBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_BvhBenchmark.exe"
elif [ "${MODE}" = "matrixbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_MatrixBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_MatrixBenchmark.exe"
elif [ "${MODE}" = "matrixautobench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_MatrixBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_MatrixBenchmark_auto.exe"
elif [ "${MODE}" = "convbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_ConvolutionBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_ConvolutionBenchmark.exe"
elif [ "${MODE}" = "bvhpacketbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_BvhPacketBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_BvhPacketBenchmark.exe"
elif [ "${MODE}" = "sparsebench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_SparseBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_SparseBenchmark.exe"
elif [ "${MODE}" = "raybench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_RayBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_RayBenchmark.exe"
elif [ "${MODE}" = "scanbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_ScanBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_ScanBenchmark.exe"
elif [ "${MODE}" = "polybench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_PolyBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_PolyBenchmark.exe"
elif [ "${MODE}" = "cullbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_CullBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_CullBenchmark.exe"
elif [ "${MODE}" = "stencilbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_StencilBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_StencilBenchmark.exe"
elif [ "${MODE}" = "meshbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_MeshBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_MeshBenchmark.exe"
elif [ "${MODE}" = "transposebench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_TransposeBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_TransposeBenchmark.exe"
elif [ "${MODE}" = "meshbvhbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_MeshRayBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_MeshRayBenchmark.exe"
elif [ "${MODE}" = "sparsetransposebench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_SparseTransposeBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_SparseTransposeBenchmark.exe"
elif [ "${MODE}" = "topologybench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_TopologyBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_TopologyBenchmark.exe"
elif [ "${MODE}" = "infrabench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_InfraBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_InfraBenchmark.exe"
elif [ "${MODE}" = "heavybench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_HeavyBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_HeavyBenchmark.exe"
elif [ "${MODE}" = "jsonbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_JsonBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_JsonBenchmark.exe"
elif [ "${MODE}" = "facilitybench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_Round317Benchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_Round317Benchmark.exe"
elif [ "${MODE}" = "optbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_OptimizationBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_OptimizationBenchmark.exe"
elif [ "${MODE}" = "compressbench" ]; then
    SOURCE="${WORKDIR}/bench/ASL_CompressionBenchmark.cpp"
    OUTPUT="${WORKDIR}/build/ASL_CompressionBenchmark.exe"
fi

# SIMD/矩阵/卷积对比基准必须关掉编译器的自动向量化，否则标量基线会被优化成 SIMD，
# 测不出显式内核的收益。
if [ "${MODE}" = "simdbench" ] || [ "${MODE}" = "matrixbench" ] \
    || [ "${MODE}" = "convbench" ] || [ "${MODE}" = "scanbench" ] \
    || [ "${MODE}" = "polybench" ] || [ "${MODE}" = "stencilbench" ] \
    || [ "${MODE}" = "transposebench" ]; then
    FLAGS+=(-fno-vectorize -fno-slp-vectorize)
fi

echo "[build] clang : ${CLANG}"
echo "[build] msvc  : ${MSVC_INCLUDE:-<使用默认>}"

# `check`：只跑前端，跳过优化与代码生成，是改动后最快的正确性反馈。
# 实测 37921 行测试 TU：完整 -O2 156.7s → -fsyntax-only 27.0s（约 5.8x）。
if [ "${MODE}" = "check" ]; then
    echo "[build] 模式：check（-fsyntax-only，不产出可执行文件）"
    "${CLANG}" "${FLAGS[@]}" -fsyntax-only "${SOURCE}"
    echo "[build] 语法检查通过"

    # GPU 进阶头默认不被测试 TU 编译（OpenGL 需要 ASL_ENABLE_OPENGL=1）。
    # 这里逐个做 -fsyntax-only，保证它们不会"写完就没人编译过"；
    # 链接验证由 tools/ 下的探针与 vcxproj/build.sh 中的 opengl32.lib 承担。
    GPU_HEADERS=(
        "ASL/Graphics/OpenGL/Gl46.h"
        "ASL/Graphics/Direct3D11/D3D11Compute.h"
        "ASL/Graphics/Direct3D11/D3D11Advanced.h"
        "ASL/Graphics/Direct3D11/D3D11Tessellation.h"
        "ASL/Graphics/Direct3D12/D3D12Advanced.h"
        "ASL/Graphics/Direct3D12/D3D12Workloads.h"
        "ASL/Graphics/Direct3D9/D3D9Advanced.h"
        "ASL/Graphics/GraphicsAdvanced.h"
    )
    for header in "${GPU_HEADERS[@]}"; do
        "${CLANG}" "${FLAGS[@]}" -DASL_ENABLE_OPENGL=1 -fsyntax-only \
            "-x" "c++" "${WORKDIR}/${header}" > /dev/null 2>&1 || {
            echo "[build] GPU 头编译失败：${header}"
            exit 1
        }
    done
    echo "[build] GPU 进阶头语法检查通过（OpenGL 4.6 已启用）"

    # 新增的独立模块头：它们都已被 ASL.h 带入测试 TU，但"能被 ASL.h 带上"不等于
    # "能被用户单独包含"。这里逐个当头文件独立编译，防止出现依赖前序 include 的隐式耦合。
    MODULE_HEADERS=(
        "ASL/WebUi/Html.h"
        "ASL/WebUi/Controls.h"
        "ASL/WebUi/WebApp.h"
        "ASL/WebUi/WebUi.h"
        "ASL/Compression/Bwt.h"
        "ASL/Compression/Compression.h"
        "ASL/Compression/Deflate.h"
        "ASL/Compression/DeflateStream.h"
        "ASL/Compression/GZip.h"
        "ASL/Compression/HuffmanCoding.h"
        "ASL/Compression/SimpleCodecs.h"
        "ASL/Compression/Simple8b.h"
        "ASL/Compression/VarintG8iu.h"
        "ASL/Algorithms/GraphAlgorithms.h"
        "ASL/Algorithms/SequenceAlgorithms.h"
        "ASL/Text/TextLayout.h"
        "ASL/Reactive/TimeOperators.h"
        "ASL/Transactions/TransactionProtocols.h"
        "ASL/Imaging/PngCodec.h"
        "ASL/Imaging/Qoi.h"
        "ASL/Imaging/Netpbm.h"
        "ASL/Imaging/Farbfeld.h"
        "ASL/Imaging/Pcx.h"
        "ASL/Imaging/Pam.h"
        "ASL/Imaging/Sgi.h"
        "ASL/Imaging/Iff.h"
        "ASL/Imaging/Ico.h"
        "ASL/Imaging/Xwd.h"
        "ASL/Imaging/Hdr.h"
        "ASL/Imaging/Pfm.h"
        "ASL/Gui/GuiBinding.h"
        "ASL/Gui/GuiWidgets.h"
        "ASL/Gui/GuiCharts.h"
        "ASL/Gui/GuiAnimation.h"
        "ASL/Gui/GuiLayoutMore.h"
        "ASL/Gui/GuiChartsMore.h"
        "ASL/Gui/GuiChartsAdvanced.h"
        "ASL/Gui/GuiChartsExtra.h"
        "ASL/Gui/GuiTransitions.h"
        "ASL/Gui/GuiDataDisplay.h"
        "ASL/Gui/GuiTextMore.h"
        "ASL/Gui/GuiInteractiveMore.h"
        "ASL/Gui/GuiProgressMore.h"
        "ASL/Gui/GuiTables.h"
        "ASL/Gui/GuiShell.h"
        "ASL/Gui/GuiOverlays.h"
        "ASL/Gui/GuiMenusMore.h"
        "ASL/Gui/GuiSystemFont.h"
        "ASL/Gui/GuiFontFamily.h"
        "ASL/Gui/GuiDamageRegion.h"
        "ASL/Gui/GuiGeometry.h"
        "ASL/Gui/GuiShapes.h"
        "ASL/Gui/GuiItemsControl.h"
        "ASL/Gui/GuiTemplates.h"
        "ASL/Gui/GuiTriggersMore.h"
        "ASL/Gui/GuiXaml.h"
        "ASL/Gui/GuiTextEditor.h"
        "ASL/Gui/GuiDragDrop.h"
        "ASL/Gui/GuiWindowFrame.h"
        "ASL/Gui/GuiFileDialog.h"
        "ASL/Gui/GuiDatePicker.h"
        "ASL/Gui/GuiTextLayout.h"
        "ASL/Gui/GuiFontService.h"
        "ASL/Gui/GuiHardwareWindow.h"
        "ASL/Gui/GuiHardware.h"
        "ASL/Gui/GuiThemes.h"
        "ASL/Gui/GuiWinUIExtra.h"
        "ASL/Gui/GuiDocking.h"
        "ASL/OSLibrary/Windows/InputDevices.h"
        "ASL/OSLibrary/Windows/Windowing.h"
        "ASL/Gui/GuiWinUIFlip.h"
        "ASL/Gui/GuiWinUIColor.h"
        "ASL/Gui/GuiWinUILayout.h"
        "ASL/Gui/GuiWinUISwipe.h"
        "ASL/Gui/GuiWinUIToggleSplit.h"
        "ASL/Gui/GuiWinUIParallax.h"
        "ASL/Gui/GuiWinUIRefresh.h"
        "ASL/Gui/GuiWinUIPivot.h"
        "ASL/Gui/GuiWinUICarousel.h"
        "ASL/Gui/GuiWinUIAccordion.h"
        "ASL/Gui/GuiWinUICommandPalette.h"
        "ASL/Gui/GuiThemingMore.h"
        "ASL/Caching/CacheStrategies.h"
        "ASL/Linq/EnumerableMore.h"
        "ASL/Resources/ResourceBundle.h"
        "ASL/Configuration/ConfigurationBuilder.h"
        "ASL/Dynamic/DynamicDispatch.h"
        "ASL/Numerics/Statistics.h"
        "ASL/Memory/SlabPool.h"
        "ASL/Memory/BuddyAllocator.h"
        "ASL/Security/SecretSharing.h"
        "ASL/Data/QueryBuilder.h"
        "ASL/Timers/RetryPolicy.h"
        "ASL/CodeDom/CodeBuilder.h"
        "ASL/Bioinformatics/SequenceAlgorithms.h"
        "ASL/Bioinformatics/Phylogenetics.h"
        "ASL/Channels/ChannelPipeline.h"
        "ASL/IO/Compression/ZipStream.h"
        "ASL/IO/Compression/ZipStreamReader.h"
        "ASL/Compression/BwtStream.h"
        "ASL/Text/GlobMatcher.h"
        "ASL/Formats/Csv.h"
        "ASL/Formats/Ini.h"
        "ASL/Formats/EnvFile.h"
        "ASL/Text/HtmlEntities.h"
        "ASL/Media/WaveWriter.h"
        "ASL/Algorithms/ApproximateSearch.h"
        "ASL/Algorithms/ZAlgorithm.h"
        "ASL/Algorithms/Manacher.h"
        "ASL/Algorithms/Octree.h"
        "ASL/Collections/BPlusTree.h"
        "ASL/Mathematics/LagrangeInterpolation.h"
        "ASL/Memory/IntrusivePtr.h"
        "ASL/Data/SqlParser.h"
        "ASL/Data/ContentDefinedChunking.h"
        "ASL/Text/PhoneticCodes.h"
        "ASL/Mathematics/MatrixFunctions.h"
        "ASL/Mathematics/KalmanFilter.h"
        "ASL/Algorithms/AssignmentProblem.h"
        "ASL/Algorithms/SuffixAutomaton.h"
        "ASL/Algorithms/SuffixTree.h"
        "ASL/Algorithms/LevenshteinAutomaton.h"
        "ASL/SignalProcessing/SpectralAnalysis.h"
        "ASL/SignalProcessing/DigitalFilters.h"
        "ASL/Text/Normalization.h"
        "ASL/Text/PorterStemmer.h"
        "ASL/Text/Base91.h"
        "ASL/Formats/ICalendar.h"
        "ASL/Transactions/Replication.h"
        "ASL/Mathematics/Quadrature.h"
        "ASL/Algorithms/ExactCover.h"
        "ASL/Text/AhoCorasick.h"
        "ASL/Mathematics/NonlinearLeastSquares.h"
        "ASL/SignalProcessing/WaveletTransform.h"
        "ASL/Mathematics/Kriging.h"
        "ASL/Mathematics/SparseEigen.h"
        "ASL/Collections/Succinct.h"
        "ASL/SignalProcessing/PeakAnalysis.h"
        "ASL/Algorithms/SpatialIndex.h"
        "ASL/Mathematics/Triangulation.h"
        "ASL/Imaging/IsoSurface.h"
        "ASL/SignalProcessing/AdaptiveAnalysis.h"
        "ASL/Mathematics/RobustStatistics.h"
        "ASL/Mathematics/SatSolving.h"
        "ASL/Mathematics/NetworkFlow.h"
        "ASL/Mathematics/OdeSolver.h"
        "ASL/Collections/PersistentSegmentTree.h"
        "ASL/Collections/SqrtDecomposition.h"
        "ASL/Collections/LinkedHashMap.h"
        "ASL/Algorithms/CartesianTree.h"
        "ASL/Mathematics/BerlekampMassey.h"
        "ASL/Collections/PersistentUnionFind.h"
        "ASL/Collections/WaveletMatrix.h"
        "ASL/Collections/SparseTable2D.h"
        "ASL/Collections/Fenwick2D.h"
        "ASL/Text/Eertree.h"
        "ASL/Algorithms/LiChaoTree.h"
        "ASL/Algorithms/MoAlgorithm.h"
        "ASL/Algorithms/BinaryTrie.h"
        "ASL/Text/RollingHash.h"
        "ASL/Algorithms/MetricIndex.h"
        "ASL/Collections/MinMaxStack.h"
        "ASL/Collections/MinMaxQueue.h"
        "ASL/Collections/LeftistHeap.h"
        "ASL/Algorithms/ZOrderMorton.h"
        "ASL/Algorithms/HilbertCurve.h"
        "ASL/Collections/RobinHoodHash.h"
        "ASL/Algorithms/IntervalUnion.h"
        "ASL/Algorithms/DisjointSparseTable.h"
        # 第 117~128 轮补齐（此前漏出自包含检查）
        "ASL/Algorithms/FmIndex.h"
        "ASL/SignalProcessing/WaveletPacket.h"
        "ASL/Mathematics/IntegerExpansion.h"
        "ASL/Algorithms/LocalitySensitive.h"
        "ASL/Mathematics/MinHash.h"
        "ASL/Mathematics/IntegerLattice.h"
        "ASL/Algorithms/DominatorTree.h"
        "ASL/Algorithms/SubsetTransform.h"
        "ASL/Algorithms/StableMatching.h"
        "ASL/Mathematics/ModularArithmetic.h"
        "ASL/Algorithms/CombinatorialOptimization.h"
        "ASL/ReverseEngineering/BytePattern.h"
        "ASL/ReverseEngineering/PeSections.h"
        "ASL/ReverseEngineering/Arm32Decoder.h"
        "ASL/ReverseEngineering/Arm64Decoder.h"
        "ASL/ReverseEngineering/ElfSections.h"
        "ASL/ReverseEngineering/MachOSections.h"
        # 第 129 轮
        "ASL/Collections/RadixHeap.h"
        "ASL/Collections/PairingHeap.h"
        "ASL/Mathematics/CountSketch.h"
        "ASL/Mathematics/ImpartialGames.h"
        "ASL/Mathematics/MatrixProfile.h"
        "ASL/Text/Sparkline.h"
        # 第 130 轮
        "ASL/Collections/DaryHeap.h"
        "ASL/Collections/EwahBitmap.h"
        "ASL/Collections/SkewHeap.h"
        "ASL/Collections/BucketQueue.h"
        # 第 131 轮：硬件建模
        "ASL/Hardware/CacheSimulator.h"
        "ASL/Hardware/BranchPredictor.h"
        "ASL/Hardware/PageTableWalker.h"
        "ASL/Hardware/RegisterFieldCodec.h"
        "ASL/Hardware/HardwareInfo.h"
        "ASL/Hardware/DramSimulator.h"
        "ASL/Hardware/SmbiosParser.h"
        "ASL/Hardware/Hardware.h"
        # 第 136 轮
        "ASL/Hardware/MesiCoherence.h"
        # 第 139 轮
        "ASL/Collections/Concurrent/SpscRingBuffer.h"
        "ASL/Collections/Concurrent/Concurrent.h"
        # 第 142 轮
        "ASL/Globalization/Tzif.h"
        "ASL/Globalization/PosixTz.h"
        "ASL/Globalization/Bcp47.h"
        "ASL/Globalization/Globalization.h"
        # 第 132 轮附加
        "ASL/Algorithms/GrayCode.h"
        "ASL/Algorithms/ConvexHullTrick.h"
        "ASL/Collections/PersistentStack.h"
        # 第 145 轮
        "ASL/Hardware/PipelineSimulator.h"
        "ASL/Hardware/EccSimulator.h"
        "ASL/Hardware/MemoryInterleave.h"
        "ASL/Algorithms/LyndonFactorization.h"
        "ASL/Algorithms/ContinuedFraction.h"
        "ASL/Collections/BitSet2D.h"
        # 第 259-264 轮（视图/子资源/间接命令/合并模型/诊断/调度）
        "ASL/Graphics/Compute/BufferView.h"
        "ASL/Graphics/Compute/SubresourceRange.h"
        "ASL/Graphics/Compute/IndirectCommandLayout.h"
        "ASL/Graphics/Compute/MemoryCoalescingModel.h"
        "ASL/CodeDom/ShaderDiagnostic.h"
        "ASL/Graphics/Compute/QueueScheduler.h"
        # 第 253-258 轮（描述符/上传/栅栏/时间戳/结构生成/内核目录）
        "ASL/Graphics/Compute/DescriptorPool.h"
        "ASL/Graphics/Compute/UploadRing.h"
        "ASL/Graphics/Compute/FenceTracker.h"
        "ASL/Graphics/Compute/TimestampProfiler.h"
        "ASL/CodeDom/StructuredBufferGenerator.h"
        "ASL/Graphics/Compute/ComputeKernelCatalog.h"
        # 第 250-252 轮（纹理布局 / 变体表 / 屏障规划）
        "ASL/Graphics/Compute/TextureLayout.h"
        "ASL/Graphics/Compute/ShaderPermutation.h"
        "ASL/Graphics/Compute/BarrierPlanner.h"
        # 第 245-249 轮（GPU 管线与性能建模）
        "ASL/Graphics/Compute/PipelineState.h"
        "ASL/Graphics/Compute/BindGroupLayout.h"
        "ASL/Graphics/Compute/HeapSuballocator.h"
        "ASL/Graphics/Compute/FrameGraph.h"
        "ASL/Graphics/Compute/RooflineModel.h"
        # 第 241-244 轮（GPU 执行规划）
        "ASL/Graphics/Compute/ReductionPlan.h"
        "ASL/CodeDom/ParameterStructGenerator.h"
        "ASL/Graphics/Compute/KernelGraph.h"
        "ASL/Graphics/Compute/ResourceAliasing.h"
        # 第 238-240 轮（GPU 参数链路）
        "ASL/Graphics/Compute/ParameterLayout.h"
        "ASL/Graphics/Compute/ArgumentBuffer.h"
        "ASL/Graphics/Compute/DispatchPolicy.h"
        # 第 230-232 轮（GPU 计算底座）
        "ASL/Graphics/Compute/ComputeAbstractions.h"
        "ASL/Graphics/Compute/WorkloadPlanner.h"
        "ASL/CodeDom/ComputeShaderGenerator.h"
        # 第 227-229 轮（动态性/脚本/增量生成）
        "ASL/Dynamic/Variant.h"
        "ASL/Scripting/HostBindings.h"
        "ASL/CodeDom/IncrementalGenerator.h"
        # 第 224-226 轮（代码生成底座）
        "ASL/CodeDom/Lexer.h"
        "ASL/CodeDom/SourceGenerator.h"
        "ASL/CodeDom/IncludeAnalyzer.h"
        # 第 218-223 轮（通用底座）
        "ASL/Algorithms/SegmentTree.h"
        "ASL/Algorithms/SegmentTreeBeats.h"
        "Extension/Algorithms/MonotonicWindowClassics.h"
        "Extension/Algorithms/StringParseClassics.h"
        "ASL/ComponentModel/ServiceProvider.h"
        "ASL/ComponentModel/CommandStack.h"
        "ASL/Runtime/ModuleHost.h"
        # 第 213-217 轮
        "ASL/Collections/FenwickTree.h"
        "ASL/Algorithms/LinearSorts.h"
        "ASL/Collections/PriorityQueue.h"
        "Extension/Algorithms/HeapProblemClassics.h"
        "Extension/Algorithms/BacktrackingClassics.h"
        "Extension/Algorithms/UnionFindClassics.h"
        # 第 236 轮
        "ASL/Algorithms/ZobristHash.h"
        "ASL/Algorithms/BinaryLifting.h"
        "Extension/Algorithms/MatrixAndIntervalClassics.h"
        "Extension/Algorithms/StackGreedyClassics.h"
        # 第 237 轮
        "ASL/Algorithms/HeavyLightDecomposition.h"
        "Extension/Algorithms/SlidingWindowClassicsII.h"
        "Extension/Algorithms/GameTheoryClassics.h"
        # 第 265 轮
        "ASL/CodeDom/Preprocessor.h"
        # 第 266 轮
        "ASL/Numerics/SimdLite.h"
        # 第 267 轮
        "ASL/Graphics/Bvh.h"
        # 第 268 轮
        "ASL/Numerics/MatrixKernels.h"
        # 第 270 轮
        "Extension/Algorithms/GridComponentClassics.h"
        # 第 271 轮
        "ASL/CodeDom/CodeFormatter.h"
        "ASL/Numerics/Convolution.h"
        "Extension/Algorithms/IntervalSweepClassics.h"
        # 第 272 轮
        "ASL/CodeDom/ExpressionCompiler.h"
        "ASL/Numerics/SparseKernels.h"
        "ASL/Graphics/Frustum.h"
        "Extension/Algorithms/ArraySweepClassics.h"
        # 第 273 轮
        "ASL/Graphics/RayIntersection.h"
        "ASL/Numerics/PrefixScan.h"
        "ASL/Scripting/BytecodeMetrics.h"
        "Extension/Algorithms/StringGreedyClassics.h"
        # 第 274 轮
        "ASL/Numerics/Polynomial.h"
        "Extension/Algorithms/MatrixSearchClassics.h"
        # 第 208-212 轮（Extension 具体问题求解）
        "ASL/Algorithms/TrieAndKeyValue.h"
        "ASL/Algorithms/StringMatching.h"
        "Extension/Algorithms/SlidingWindowClassics.h"
        "Extension/Algorithms/GridPathClassics.h"
        "Extension/Algorithms/DynamicProgrammingClassics.h"
        # 第 203-207 轮
        "Extension/Algorithms/ArrayTwoPointer.h"
        "Extension/Algorithms/MonotonicStackClassics.h"
        "Extension/Algorithms/HashPrefixClassics.h"
        "Extension/Algorithms/BinarySearchClassics.h"
        "Extension/Algorithms/MathClassics.h"
        # 第 200-202 批
        "Extension/Algorithms/BinaryTreeClassics.h"
        "Extension/Algorithms/MatrixDpClassics.h"
        "Extension/Algorithms/StringDpClassics.h"
        # 第 195-199 轮
        "Extension/Algorithms/TopologicalSortClassics.h"
        "Extension/Algorithms/GridSearchClassics.h"
        "Extension/Algorithms/DpClassicsII.h"
        "Extension/Algorithms/GreedyIntervalClassics.h"
        "Extension/Algorithms/StackListClassics.h"
        "Extension/Algorithms/BitClassics.h"
        # 第 194 批
        "Extension/Algorithms/StringClassics.h"
        "Extension/Algorithms/RectangleClassics.h"
        "Extension/Algorithms/ConsecutiveSequence.h"
        # 第 183-185 批
        "ASL/Threading/WorkStealingPool.h"
        "ASL/Threading/FuturePromiseLite.h"
        "ASL/Threading/ChannelMpmc.h"
        "ASL/Net/RateLimiting.h"
        "ASL/Threading/ResiliencePatterns.h"
        "ASL/Threading/SequenceLock.h"
        "ASL/Security/ChecksumAlgorithms.h"
        "ASL/Graphics/ColorScience.h"
        "ASL/Graphics/Rasterization.h"
        # 第 186 批
        "Extension/Algorithms/IntervalScheduling.h"
        "Extension/Algorithms/BitonicSort.h"
        "Extension/Algorithms/MazeGenerator.h"
        "ASL/Mathematics/PartitionNumbers.h"
        # 第 187 批
        "Extension/Algorithms/KnightTour.h"
        "Extension/Algorithms/GameOfLife.h"
        "Extension/Algorithms/TicTacToeSolver.h"
        # 第 188 批
        "Extension/Algorithms/SlidingPuzzle.h"
        "Extension/Algorithms/BinPacking.h"
        "ASL/Mathematics/PermutationRank.h"
        # 第 189 批
        "ASL/Mathematics/CoinProblem.h"
        "Extension/Algorithms/ImpartialGames.h"
        "Extension/Algorithms/PolylineSimplification.h"
        # 第 190 批
        "Extension/Algorithms/WaterJug.h"
        "ASL/Mathematics/Josephus.h"
        "Extension/Algorithms/EggDropping.h"
        "Extension/Algorithms/MatrixChain.h"
        # 第 191 批
        "Extension/Algorithms/MaxSubarray.h"
        "Extension/Algorithms/JobSequencing.h"
        "Extension/Algorithms/FlowShopScheduling.h"
        "Extension/Algorithms/SubarrayClassics.h"
        "Extension/Algorithms/JumpGame.h"
        # 第 192 批
        "Extension/Algorithms/StockTrading.h"
        "Extension/Algorithms/MajorityElement.h"
        "Extension/Algorithms/GasStation.h"
        # 第 193 批
        "Extension/Algorithms/RainWater.h"
        "Extension/Algorithms/CandyDistribution.h"
        "Extension/Algorithms/TaskScheduling.h"
        # 第 178-182 批
        "ASL/Algorithms/AvlTreeOrderedSet.h"
        "ASL/Algorithms/BTreeMap.h"
        "ASL/Text/RopeText.h"
        "ASL/Text/PieceTable.h"
        "ASL/Collections/LsmMemTable.h"
        "ASL/Algorithms/FractalTreeIndex.h"
        "ASL/Text/TextProcessing.h"
        "ASL/Time/CalendarArithmetic.h"
        "ASL/Mathematics/LinearAlgebraLite.h"
        "ASL/Text/StructuredFormats.h"
        # 第 175-177 批
        "ASL/Collections/BinomialHeap.h"
        "ASL/Algorithms/RadixSortLsd.h"
        "ASL/Algorithms/TimSortLite.h"
        "ASL/Algorithms/IntroSortLite.h"
        "ASL/Algorithms/AdaptiveHeapSort.h"
        "ASL/Algorithms/TreapMap.h"
        "ASL/Text/Base32Encoding.h"
        "ASL/Text/BaseEncoding.h"
        "ASL/Text/Base85Encoding.h"
        "ASL/Text/MorseCode.h"
        "ASL/Text/TextRank.h"
        "ASL/Text/BraillePattern.h"
        "ASL/Text/CaesarCipher.h"
        "ASL/Collections/CuckooFilterLite.h"
        "ASL/Algorithms/ReservoirSampling.h"
        "ASL/Algorithms/ConsistentHashing.h"
        "ASL/Algorithms/RendezvousHashing.h"
        "ASL/Collections/LruCacheTtl.h"
        "ASL/Algorithms/MinHash.h"
        "ASL/Algorithms/HyperLogLogLite.h"
        # 第 173-174 批
        "ASL/Algorithms/TernarySearchTree.h"
        "ASL/Algorithms/DoubleArrayTrie.h"
        "ASL/Algorithms/LinearBasis.h"
        "ASL/Algorithms/TreeIsomorphism.h"
        "ASL/Algorithms/FastWalshHadamard.h"
        "ASL/Algorithms/MedianStream.h"
        "ASL/Algorithms/MinimumArborescence.h"
        "ASL/Algorithms/MaximumIndependentSet.h"
        "ASL/Algorithms/EulerianPath.h"
        "ASL/Algorithms/TravelingSalesman.h"
        "ASL/Algorithms/MinimumMeanCycle.h"
        "ASL/Algorithms/DifferenceConstraints.h"
        "ASL/Algorithms/SimplexNoise.h"
        "ASL/Algorithms/RadixTree.h"
        "ASL/Algorithms/StronglyConnectedComponents.h"
        "ASL/Algorithms/MaximalClique.h"
        "ASL/Algorithms/BipartiteMatching.h"
        "ASL/Algorithms/GlobalMinCut.h"
        "ASL/Algorithms/GomoryHuTree.h"
        "ASL/Mathematics/GoldenSectionSearch.h"
        "ASL/Mathematics/BrentMinimizer.h"
        "ASL/Mathematics/SecantMethod.h"
        "ASL/Mathematics/MullerMethod.h"
        "ASL/Mathematics/NelderMead.h"
        "ASL/Mathematics/ConjugateGradient.h"
        "ASL/Mathematics/SimplexLinearProgram.h"
        "ASL/Mathematics/GaussNewtonFit.h"
        # 第 168-172 批
        "ASL/Threading/CountDownLatch.h"
        "ASL/Threading/CyclicBarrier.h"
        "ASL/Collections/BoundedQueue.h"
        "ASL/Threading/HazardPointer.h"
        "ASL/Compression/RleEncoding.h"
        "ASL/Compression/LzwCompression.h"
        "ASL/Text/Base58.h"
        "ASL/Text/Utf16Codec.h"
        "ASL/Geometry/PolygonClipping.h"
        "ASL/Geometry/SatCollision.h"
        "ASL/Geometry/BezierCurve.h"
        "ASL/Geometry/ConvexPointContainment.h"
        "ASL/Geometry/HexGrid.h"
        "ASL/Geometry/MinimumEnclosingBall.h"
        "ASL/Text/SprintfFormat.h"
        "ASL/Time/DurationFormat.h"
        "ASL/Text/PluralRules.h"
        "ASL/Text/MustacheTemplate.h"
        "ASL/Net/CidrBlock.h"
        "ASL/Net/MacAddress.h"
        "ASL/Net/MacAddressBits.h"
        "ASL/Net/RttEstimator.h"
        "ASL/Net/CongestionControlAimd.h"
        # 第 166-167 批
        "ASL/Text/TomlLite.h"
        "ASL/Serialization/JsonPathLite.h"
        "ASL/Scripting/BrainfuckInterpreter.h"
        "ASL/Text/PrattParser.h"
        "ASL/Emulation/Wasm/Leb128.h"
        "ASL/Emulation/ProcessScheduler.h"
        "ASL/Emulation/Chip8.h"
        "ASL/Emulation/Wasm/WasmModule.h"
        "ASL/Emulation/Wasm/WasmValidator.h"
        "ASL/Emulation/Wasm/WasmInterpreter.h"
        # 第 163-165 轮
        "ASL/Emulation/Cisc/X86Decoder.h"
        "ASL/Emulation/Cisc/MicrocodeRom.h"
        "ASL/Emulation/Cisc/Eflags.h"
        "ASL/Emulation/Cisc/Scoreboard.h"
        "ASL/Emulation/Risc/MipsDecoder.h"
        "ASL/Emulation/Risc/ThumbDecoder.h"
        "ASL/Emulation/Risc/RvcDecoder.h"
        "ASL/Emulation/Risc/DependencyScheduler.h"
        "ASL/Collections/FibonacciHeap.h"
        "ASL/Collections/MinMaxHeap.h"
        "ASL/Collections/IntervalMap.h"
        "ASL/Mathematics/FixedPointDecimal.h"
        # 第 162 轮
        "ASL/Algorithms/BurrowsWheeler.h"
        "ASL/Algorithms/MoveToFront.h"
        "ASL/Compression/DeltaEncoding.h"
        "ASL/Collections/RandomAccessList.h"
        # 第 161 轮
        "ASL/Collections/RankSelectBitvector.h"
        "ASL/Compression/EliasFano.h"
        "ASL/Compression/IntegerCodecs.h"
        "ASL/Compression/GammaCoding.h"
        "ASL/Compression/Lzss.h"
        # 第 160 轮
        "ASL/Algorithms/MortonCode.h"
        "ASL/Algorithms/BallTree.h"
        "ASL/Algorithms/DinicMaxFlow.h"
        "ASL/Collections/RollbackUnionFind.h"
        # 第 159 轮
        "ASL/Algorithms/PolynomialInterpolation.h"
        "ASL/Algorithms/ChebyshevPolynomial.h"
        "ASL/Text/UriParser.h"
        "ASL/Net/WebSocketFrame.h"
        "ASL/Net/Socks5.h"
        "ASL/Net/Stun.h"
        "ASL/Net/QuicPacket.h"
        "ASL/Net/Http3Frame.h"
        "ASL/Net/QpackStatic.h"
        "ASL/Net/TurnMessage.h"
        "ASL/Net/ProxyProtocol.h"
        "ASL/Net/RedisResp.h"
        "ASL/Net/DigestAuth.h"
        "ASL/Net/ImapParser.h"
        "ASL/Net/Pop3Parser.h"
        "ASL/Net/NtpPacket.h"
        "ASL/Net/Syslog.h"
        "ASL/Net/MemcachedText.h"
        "ASL/Net/RadiusPacket.h"
        "ASL/Net/DhcpPacket.h"
        "ASL/Net/IcmpPacket.h"
        "ASL/Net/TftpPacket.h"
        "ASL/Net/SnmpMessage.h"
        "ASL/Net/RtpPacket.h"
        "ASL/Net/RtcpPacket.h"
        "ASL/Net/CoapMessage.h"
        "ASL/Net/IrcMessage.h"
        "ASL/Net/SipMessage.h"
        "ASL/Net/ModbusFrame.h"
        "ASL/Net/Icmpv6Packet.h"
        # 第 158 轮
        "ASL/Algorithms/MergeSortTree.h"
        "ASL/Algorithms/OrderStatisticTree.h"
        "ASL/Algorithms/SegmentTree2D.h"
        "ASL/Collections/PersistentTrie.h"
        "ASL/Collections/PersistentVector.h"
        # 第 146 轮
        "ASL/Hardware/TscClock.h"
        "ASL/Hardware/CpuTopology.h"
        "ASL/Hardware/VirtualI2c.h"
        "ASL/Hardware/VirtualUart.h"
        "ASL/Hardware/VirtualTimer.h"
        "ASL/Hardware/VirtualGpio.h"
        # 第 147 轮
        "ASL/Emulation/Emulation.h"
        "ASL/Emulation/RiscV/Rv32Memory.h"
        "ASL/Emulation/RiscV/Rv32Encoder.h"
        "ASL/Emulation/RiscV/Rv32Cpu.h"
        # 第 148 轮
        "ASL/Emulation/RiscV/Rv32Disassembler.h"
        "ASL/Emulation/RiscV/Rv32ElfLoader.h"
        # 第 149 轮
        "ASL/Emulation/RiscV/Rv32Assembler.h"
        "ASL/Emulation/RiscV/Rv32ElfWriter.h"
        # 第 150 轮
        "ASL/Emulation/RiscV/Rv32Host.h"
        "ASL/Emulation/RiscV/Rv32Debugger.h"
        # 第 151 轮
        "ASL/Emulation/RiscV/Rv32ExprCompiler.h"
        # 第 152 轮
        "ASL/Emulation/RiscV/Rv32MiniCompiler.h"
        # 第 153 轮
        "ASL/Emulation/RiscV/Rv32PeepholeOptimizer.h"
        # 第 154 轮
        "ASL/Emulation/RiscV/Rv32CodeBuilder.h"
        # 第 155 轮
        "ASL/Emulation/RiscV/Rv32Linker.h"
        # 第 156 轮
        "ASL/Emulation/RiscV/Rv32ControlFlow.h"
        # 第 275-278 轮（滤波/量化/SoA/批量剔除）
        "ASL/Numerics/ImageFilters.h"
        "ASL/Numerics/QuantizeKernels.h"
        "ASL/Numerics/SoaTransforms.h"
        "ASL/Graphics/FrustumBatch.h"
        # 第 279-282 轮（矩阵乘/向量距离/位压缩/归一化）
        "ASL/Numerics/MatrixMultiplyKernels.h"
        "ASL/Numerics/VectorDistanceKernels.h"
        "ASL/Numerics/BitPackKernels.h"
        "ASL/Numerics/NormalizationKernels.h"
        # 第 283-286 轮（FFT/顶点变换/插值/碰撞）
        "ASL/Numerics/FftKernels.h"
        "ASL/Graphics/VertexTransformKernels.h"
        "ASL/Numerics/InterpolationKernels.h"
        "ASL/Graphics/CollisionKernels.h"
        # 第 287-289 轮（FFT 卷积/窗函数/频谱）
        "ASL/Numerics/FftConvolution.h"
        "ASL/Numerics/WindowKernels.h"
        "ASL/Numerics/SpectrumKernels.h"
        # 第 290-295 轮（实数 FFT/音高/重采样/信号统计/DCT/直方图）
        "ASL/Numerics/RealFft.h"
        "ASL/Numerics/PitchKernels.h"
        "ASL/Numerics/ResampleKernels.h"
        "ASL/Numerics/SignalStatsKernels.h"
        "ASL/Numerics/DctKernels.h"
        "ASL/Numerics/HistogramKernels.h"
        # 第 296-300 轮（梅尔/MFCC/重叠保留/噪声/特征缩放）
        "ASL/Numerics/MelFilterBank.h"
        "ASL/Numerics/MfccKernels.h"
        "ASL/Numerics/BlockConvolution.h"
        "ASL/Numerics/NoiseKernels.h"
        "ASL/Numerics/FeatureScaler.h"
        # 第 301-305 轮（积分图/阈值/连通域/边缘/形态学）
        "ASL/Numerics/IntegralImage.h"
        "ASL/Numerics/AdaptiveThreshold.h"
        "ASL/Numerics/ConnectedComponents.h"
        "ASL/Numerics/EdgeKernels.h"
        "ASL/Numerics/MorphologyKernels.h"
        # 第 308 轮（Canny 双阈值/滞后连接）
        "ASL/Numerics/CannyKernels.h"
        # 第 311 轮（字节码压缩/三地址 IR/三维模板/三角网格）
        "ASL/Scripting/ChunkCompactor.h"
        "ASL/CodeDom/IrBuilder.h"
        "ASL/Numerics/Stencil.h"
        "ASL/Graphics/TriangleMesh.h"
        # 第 312 轮（矩阵转置/IR 校验）
        "ASL/Numerics/TransposeKernels.h"
        "ASL/CodeDom/IrVerifier.h"
        # 第 313 轮（网格拓扑）
        "ASL/Graphics/MeshTopology.h"
        # 第 315 轮（类型语言/GUI 标记/UI 运行时）
        "ASL/Scripting/TypedScript.h"
        "ASL/CodeDom/UiMarkup.h"
        "ASL/Gui/UiRuntime.h"
        # 第 317 轮（Wasm MVP/渲染图编译/符号计算）
        "ASL/Emulation/Wasm/WasmMvpInterpreter.h"
        "ASL/Graphics/Compute/RenderGraphCompiler.h"
        "ASL/Mathematics/Symbolic.h"
        # 第 319 批（rANS/LZ4 块/自适应算术编码）
        "ASL/Compression/RansCoder.h"
        "ASL/Compression/Lz4Block.h"
        "ASL/Compression/RangeCoder.h"
        "ASL/Compression/ReedSolomon.h"
        "ASL/Compression/StreamVByte.h"
        "ASL/Compression/GolombRice.h"
        # 第 320 批（动态森林/离线动态连通性/图着色）
        "ASL/Algorithms/LinkCutTree.h"
        "ASL/Algorithms/DynamicConnectivity.h"
        "ASL/Algorithms/GraphColoring.h"
        # 第 321 批（Protobuf 线格式/Bencode/Thrift 二进制协议）
        "ASL/Formats/ProtobufWire.h"
        "ASL/Formats/Bencode.h"
        "ASL/Formats/Barcode.h"
        "ASL/Formats/Markdown.h"
        "ASL/Formats/PdfWriter.h"
        "ASL/Formats/Semver.h"
        "ASL/Formats/QrCode.h"
        "ASL/Formats/TorrentFile.h"
        "ASL/Formats/MimeMultipart.h"
        "ASL/Formats/Json5.h"
        "ASL/Formats/Netrc.h"
        "ASL/Formats/RobotsTxt.h"
        "ASL/Formats/HarFile.h"
        "ASL/Formats/CueSheet.h"
        "ASL/Formats/Mbox.h"
        "ASL/Formats/YEnc.h"
        "ASL/Formats/Uuencode.h"
        "ASL/Formats/Qif.h"
        "ASL/Formats/Gedcom.h"
        "ASL/Formats/Edifact.h"
        "ASL/Formats/GeoJson.h"
        "ASL/Formats/Gpx.h"
        "ASL/Formats/Opml.h"
        "ASL/Formats/Xbel.h"
        "ASL/Formats/Jsonl.h"
        "ASL/Formats/PcapNg.h"
        "ASL/Formats/Netstring.h"
        "ASL/Formats/Vdf.h"
        "ASL/Formats/Ntriples.h"
        "ASL/Formats/Wkt.h"
        "ASL/Formats/JUnitXml.h"
        "ASL/Formats/Sarif.h"
        "ASL/Scripting/RegisterMachine.h"
        "ASL/Scripting/SchemeInterpreter.h"
        "ASL/Scripting/ForthInterpreter.h"
        "ASL/CodeDom/CSharpEmitter.h"
        "ASL/CodeDom/SqlDdlGenerator.h"
        "ASL/CodeDom/ProtoSchemaGenerator.h"
        "ASL/ReverseEngineering/StringExtractor.h"
        "ASL/Net/HttpRouter.h"
        "ASL/Net/HttpMiddleware.h"
        "ASL/Net/SseWriter.h"
        "ASL/Net/JsonRpcDispatcher.h"
        "ASL/ReverseEngineering/CoffSymbols.h"
        "ASL/ReverseEngineering/DwarfLineTable.h"
        "ASL/CodeDom/TypeScriptEmitter.h"
        "ASL/Memory/SmallBuffer.h"
        "ASL/Formats/Pls.h"
        "ASL/Formats/Xspf.h"
        "ASL/Formats/Kml.h"
        "ASL/Formats/Lrc.h"
        "ASL/Formats/Base32.h"
        "ASL/Formats/Base58.h"
        "ASL/Formats/Base85.h"
        "ASL/Formats/IntelHex.h"
        "ASL/Formats/Srec.h"
        "ASL/Formats/PlyMesh.h"
        "ASL/Formats/MtlMaterial.h"
        "ASL/Formats/Sexpr.h"
        "ASL/Formats/Hl7.h"
        "ASL/Formats/Netpbm.h"
        "ASL/Formats/Syslog.h"
        "ASL/Formats/Base91.h"
        "ASL/Compression/Lzf.h"
        "ASL/Cryptography/Pem.h"
        "ASL/Gui/GuiKanbanBoard.h"
        "ASL/Gui/GuiNotificationCenter.h"
        "ASL/Gui/GuiWizard.h"
        "ASL/Formats/AvroBinary.h"
        "ASL/Formats/VCard.h"
        "ASL/Formats/SubRip.h"
        "ASL/Formats/WebVtt.h"
        "ASL/Formats/SubStationAlpha.h"
        "ASL/Formats/Sdp.h"
        "ASL/Formats/M3u.h"
        "ASL/Formats/Pcap.h"
        "ASL/Formats/StlMesh.h"
        "ASL/Formats/ObjModel.h"
        "ASL/Formats/ElfFile.h"
        "ASL/Formats/MidiFile.h"
        "ASL/Formats/GlbFile.h"
        "ASL/Formats/Dds.h"
        "ASL/Formats/Ebml.h"
        "ASL/Formats/OggPage.h"
        "ASL/Formats/FlacMetadata.h"
        "ASL/Formats/IccProfile.h"
        "ASL/Formats/ApeTag.h"
        "ASL/Formats/MatroskaInfo.h"
        "ASL/Formats/ThriftBinary.h"
        # 第 322 批（梯度优化器/字节 BPE/token 采样）
        "ASL/MachineLearning/GradientOptimizers.h"
        "ASL/MachineLearning/BytePairEncoder.h"
        "ASL/MachineLearning/TokenSampler.h"
        # 第 323 批（NTT 多项式/K 短路/最大团）
        "ASL/Mathematics/ModularPolynomial.h"
        "ASL/Algorithms/KShortestPaths.h"
        "ASL/Algorithms/MaximumClique.h"
        # 第 324-325 批（损失函数/分词/调度 + 割点桥/费用流/重心分解）
        "ASL/MachineLearning/LossFunctions.h"
        "ASL/MachineLearning/WordPieceTokenizer.h"
        "ASL/MachineLearning/LearningRateSchedulers.h"
        "ASL/MachineLearning/Bandits.h"
        "ASL/MachineLearning/HnswIndex.h"
        "ASL/MachineLearning/GaussianMixture.h"
        "ASL/Algorithms/SearchTrees.h"
        "ASL/Algorithms/RangeStructures.h"
        "ASL/Algorithms/GraphTheory.h"
        "ASL/Algorithms/PolynomialAlgorithms.h"
        "ASL/Algorithms/AdvancedStringAlgorithms.h"
        "ASL/Algorithms/MiscAlgorithms.h"
        "ASL/Algorithms/SpaceFilling.h"
        "ASL/Algorithms/Sorting.h"
        "ASL/Algorithms/Hashing.h"
        "ASL/Algorithms/StreamingSketches.h"
        "ASL/Text/Transliteration.h"
        "ASL/Algorithms/ArticulationAndBridges.h"
        "ASL/Algorithms/MinCostMaxFlow.h"
        "ASL/Algorithms/CentroidDecomposition.h"
        # 第 326 批（求根/数论函数/反向自动微分）
        "ASL/Mathematics/NumericTypes.h"
        "ASL/Mathematics/SamplingAndSketches.h"
        "ASL/Text/TextFormatting.h"
        "ASL/Text/TextStructures.h"
        "ASL/Net/NetworkProtocols.h"
        "ASL/Net/NetworkAddressing.h"
        "ASL/Collections/AdvancedMaps.h"
        "ASL/Collections/RangeQueries.h"
        "ASL/Collections/SpecializedContainers.h"
        "ASL/Core/CoreTraits.h"
        "ASL/Numerics/ImageProcessingFilter.h"
        "ASL/Numerics/SignalTransforms.h"
        "ASL/Numerics/NumericalMethods.h"
        "ASL/Hardware/VirtualDevices.h"
        "ASL/Hardware/HardwareSimulators.h"
        "ASL/Graphics/Compute/ComputeDispatchPlans.h"
        "ASL/Graphics/Compute/ShaderResources.h"
        "ASL/Graphics/Compute/ComputeProfiling.h"
        "ASL/Collections/PersistentStructures.h"
        "ASL/Collections/HeapsAndQueues.h"
        "ASL/Collections/CompactBitStructures.h"
        "ASL/Threading/ThreadPrimitives.h"
        "ASL/Mathematics/OptimizationMethods.h"
        "ASL/Numerics/ImageKernels.h"
        "ASL/Numerics/SignalKernels.h"
        "ASL/Numerics/LinearAlgebraKernels.h"
        "ASL/Numerics/RootFinding.h"
        "ASL/Mathematics/NumberTheoryFunctions.h"
        "ASL/Numerics/ReverseAutodiff.h"
        # 第 329 批（GUI HTML 代码生成 / 脚本驱动 UI）
        "ASL/Gui/UiHtmlGenerator.h"
        "ASL/Gui/UiScriptBinding.h"
        # 第 330 批（类 Electron 应用宿主）
        "ASL/Gui/WebAppHost.h"
        # 第 331 批（VM 改造 / 本机互操作）
        "ASL/Scripting/NativeInterop.h"
        "ASL/Scripting/RegisterAllocator.h"
        # 第 157 轮
        "ASL/Emulation/RiscV/Rv32Dominance.h"
        # 第 653 批（Weka ARFF）
        "ASL/Formats/Arff.h"
        # 第 654 批（VCD 波形转储）
        "ASL/Formats/Vcd.h"
        # 第 655 批（NMEA 0183 语句）
        "ASL/Formats/Nmea.h"
        # 第 656 批（Apple ICNS 图标容器）
        "ASL/Formats/Icns.h"
        # 第 657 批（HLS M3U8 播放列表）
        "ASL/Formats/M3u8.h"
        # 第 658 批（CPIO newc 归档）
        "ASL/Formats/Cpio.h"
        # 第 659 批（Unix ar 归档）
        "ASL/Formats/ArArchive.h"
        # 第 660 批（FASTQ 测序 reads）
        "ASL/Formats/Fastq.h"
        # 第 661 批（FASTA 生物序列）
        "ASL/Formats/Fasta.h"
        # 第 662 批（BibTeX 文献库）
        "ASL/Formats/Bibtex.h"
        # 第 663 批（WARC 网络归档）
        "ASL/Formats/Warc.h"
        # 第 664 批（DNS zone 文件）
        "ASL/Formats/DnsZone.h"
        # 第 665 批（XDG Desktop Entry）
        "ASL/Formats/DesktopEntry.h"
        # 第 666 批（systemd unit 配置）
        "ASL/Formats/SystemdUnit.h"
        # 第 667 批（Nginx 配置）
        "ASL/Formats/NginxConfig.h"
        # 第 668 批（SGF 棋谱树）
        "ASL/Formats/Sgf.h"
        # 第 669 批（PGN 棋谱）
        "ASL/Formats/Pgn.h"
        # 第 670 批（EDN 数据格式）
        "ASL/Formats/Edn.h"
        # 第 671 批（OpenSSH 配置）
        "ASL/Formats/SshConfig.h"
        # 第 672 批（Git 配置）
        "ASL/Formats/GitConfig.h"
        # 第 673 批（crontab 计划任务）
        "ASL/Formats/Crontab.h"
        # 第 674 批（VMware VMX 配置）
        "ASL/Formats/Vmx.h"
        # 第 675 批（hosts 主机映射）
        "ASL/Formats/HostsFile.h"
        # 第 676 批（fstab 挂载表）
        "ASL/Formats/Fstab.h"
        # 第 677 批（Newick 系统发育树）
        "ASL/Formats/Newick.h"
        # 第 678 批（Clustal 多序列比对）
        "ASL/Formats/Clustal.h"
        # 第 679 批（VCF 变异文件）
        "ASL/Formats/Vcf.h"
        # 第 680 批（GFF3 基因组注释）
        "ASL/Formats/Gff3.h"
        # 第 681 批（resolv.conf 读写）
        "ASL/Formats/ResolvConf.h"
        # 第 682 批（NFS exports 导出表）
        "ASL/Formats/Exports.h"
        # 第 683 批（LDIF 目录交换格式）
        "ASL/Formats/Ldif.h"
        # 第 684 批（RDF Turtle）
        "ASL/Formats/Turtle.h"
        # 第 685 批（Graphviz DOT 图描述）
        "ASL/Formats/GraphvizDot.h"
        # 第 686 批（AIFF 音频容器）
        "ASL/Formats/Aiff.h"
        # 第 687 批（PDB 蛋白质坐标）
        "ASL/Formats/Pdb.h"
        # 第 688 批（FIX 协议消息）
        "ASL/Formats/FixProtocol.h"
        # 第 689 批（X12 EDI 交换文件）
        "ASL/Formats/X12Edi.h"
        # 第 690 批（EditorConfig）
        "ASL/Formats/EditorConfig.h"
        # 第 691 批（sysctl.conf 配置）
        "ASL/Formats/SysctlConf.h"
        # 第 692 批（logrotate 配置）
        "ASL/Formats/LogrotateConf.h"
        # 第 693 批（Apache HTTP 配置）
        "ASL/Formats/ApacheConfig.h"
        # 第 694 批（sudoers 配置）
        "ASL/Formats/Sudoers.h"
        # 第 695 批（sitemap.xml 站点地图）
        "ASL/Formats/SitemapXml.h"
        # 第 696 批（.gitignore 规则）
        "ASL/Formats/GitIgnore.h"
        # 第 697 批（Makefile）
        "ASL/Formats/Makefile.h"
        # 第 713 批（FITS 头卡）
        "ASL/Formats/FitsHeader.h"
        # 第 714 批（BED 基因组区间）
        "ASL/Formats/Bed.h"
        # 第 715 批（PHYLIP 顺序比对）
        "ASL/Formats/Phylip.h"
        # 第 716 批（SFZ 采样器配置）
        "ASL/Formats/Sfz.h"
        # 第 717 批（Org-mode 大纲）
        "ASL/Formats/OrgMode.h"
        # 第 718 批（TSV 表格）
        "ASL/Formats/Tsv.h"
        # 第 719 批（UBJSON 通用二进制 JSON）
        "ASL/Formats/Ubjson.h"
        # 第 720 批（Sun/NeXT AU 音频容器）
        "ASL/Formats/AuSound.h"
        # 第 721 批（Sun Raster 图像）
        "ASL/Formats/SunRaster.h"
        # 第 722 批（Khronos Texture 1 容器）
        "ASL/Formats/KtxTexture.h"
        # 第 723 批（SoundFont 2 音色库）
        "ASL/Formats/Sf2SoundFont.h"
        # 第 724 批（MQTT 3.1.1 控制报文）
        "ASL/Formats/MqttPacket.h"
        # 第 725 批（LDAP 搜索过滤器）
        "ASL/Formats/LdapFilter.h"
        # 第 726 批（RFC 5545 RRULE 重复规则）
        "ASL/Formats/Rrule.h"
        # 第 727 批（RFC 5322 电子邮件消息）
        "ASL/Formats/EmlMessage.h"
        # 第 728 批（STUN 消息）
        "ASL/Formats/StunMessage.h"
        # 第 729 批（DNS 线格式报文）
        "ASL/Formats/DnsMessage.h"
        # 第 730 批（IPv4 数据包）
        "ASL/Formats/Ipv4Packet.h"
        # 第 731 批（Windows .reg 注册表导出）
        "ASL/Formats/RegFile.h"
        # 第 732 批（QOI 无损图像编解码）
        "ASL/Formats/QoiImage.h"
        # 第 733 批（Mach-O / Fat 二进制）
        "ASL/Formats/MachOFile.h"
        # 第 734 批（Truevision TGA 图像）
        "ASL/Formats/TgaImage.h"
        # 第 735 批（GIF87a/89a 图像与 LZW）
        "ASL/Formats/GifImage.h"
        # 第 736 批（Windows BMP 图像）
        "ASL/Formats/BmpImage.h"
        # 第 737 批（RIFF / RIFX 通用块容器）
        "ASL/Formats/RiffChunk.h"
        # 第 738 批（SemVer 版本范围匹配）
        "ASL/Formats/SemverRange.h"
        # 第 739 批（RIFF WAVE 音频）
        "ASL/Formats/WavAudio.h"
        # 第 740 批（ICO / CUR 图标容器）
        "ASL/Formats/IcoFile.h"
        # 第 741 批（ZSoft PCX 图像）
        "ASL/Formats/PcxImage.h"
        # 第 742 批（BDF 位图字体）
        "ASL/Formats/BdfFont.h"
        # 第 743 批（Adobe Font Metrics 字体度量）
        "ASL/Formats/AfmMetrics.h"
        # 第 744 批（Windows PE/COFF 可执行文件头）
        "ASL/Formats/PeHeader.h"
        # 第 745 批（COFF 目标文件）
        "ASL/Formats/CoffObject.h"
        # 第 746 批（SQLite 3 数据库文件头）
        "ASL/Formats/SqliteHeader.h"
        # 第 747 批（TIFF / EXIF IFD）
        "ASL/Formats/ExifTiff.h"
        # 第 748 批（JPEG 标记段）
        "ASL/Formats/JpegSegments.h"
        # 第 749 批（PNG 块容器）
        "ASL/Formats/PngChunks.h"
        # 第 750 批（ZIP 存储归档）
        "ASL/Formats/ZipStore.h"
        # 第 751 批（ICMPv4 报文）
        "ASL/Formats/IcmpMessage.h"
        # 第 752 批（以太网帧与 MAC 地址）
        "ASL/Formats/EthernetFrame.h"
        # 第 753 批（ARP 报文）
        "ASL/Formats/ArpPacket.h"
        # 第 754 批（TFTP 报文）
        "ASL/Formats/TftpMessage.h"
        # 第 755 批（DHCPv4 报文）
        "ASL/Formats/Dhcpv4Message.h"
        # 第 756 批（Diameter 消息）
        "ASL/Formats/DiameterMessage.h"
        # 第 757 批（BGP-4 消息）
        "ASL/Formats/BgpMessage.h"
        # 第 758 批（TCP 段）
        "ASL/Formats/TcpSegment.h"
        # 第 759 批（NetFlow v5 导出包）
        "ASL/Formats/NetflowV5.h"
        # 第 760 批（SWIFT MT940 对账单）
        "ASL/Formats/Mt940.h"
        # 第 761 批（ESRI Shapefile）
        "ASL/Formats/Shapefile.h"
        # 第 762 批（OpenStreetMap XML）
        "ASL/Formats/OsmXml.h"
        # 第 763 批（SPICE 电路网表）
        "ASL/Formats/SpiceNetlist.h"
        # 第 764 批（Gerber RS-274X 光绘文件）
        "ASL/Formats/GerberLayer.h"
        # 第 765 批（Java .class 文件）
        "ASL/Formats/JavaClass.h"
        # 第 766 批（Android DEX 文件头）
        "ASL/Formats/DexHeader.h"
        # 第 767 批（FEN 棋局位置）
        "ASL/Formats/ChessFen.h"
        # 第 768 批（Tiled TMX 地图）
        "ASL/Formats/TmxMap.h"
        # 第 769 批（脚本源码行列索引）
        "ASL/Scripting/ScriptSourceMap.h"
        # 第 770 批（脚本诊断格式化）
        "ASL/Scripting/ScriptDiagnosticFormatter.h"
        # 第 771 批（脚本交互式求值会话）
        "ASL/Scripting/ScriptRepl.h"
        # 第 772 批（脚本模块编译缓存）
        "ASL/Scripting/ScriptModuleCache.h"
        # 第 773 批（脚本模板渲染）
        "ASL/Scripting/ScriptTemplate.h"
        # 第 774 批（脚本断言运行器）
        "ASL/Scripting/ScriptAssert.h"
        # 第 775 批（脚本微基准测试）
        "ASL/Scripting/ScriptBenchmark.h"
        # 第 776 批（脚本批处理运行器）
        "ASL/Scripting/ScriptBatchRunner.h"
        # 第 777 批（字节码模块差异比较）
        "ASL/Scripting/BytecodeDiff.h"
        # 第 778 批（脚本值文本格式化）
        "ASL/Scripting/ScriptValueFormatter.h"
        # 第 779 批（寄存器 VM 程序分析与窥孔优化）
        "ASL/Scripting/RegisterOptimizer.h"
        # 第 780 批（命名脚本会话）
        "ASL/Scripting/ScriptSession.h"
        # 第 781 批（动态值查询管道）
        "ASL/Dynamic/DynamicQuery.h"
        # 第 782 批（动态值结构差异与补丁）
        "ASL/Dynamic/DynamicDiff.h"
        # 第 783 批（动态值上下文模板渲染）
        "ASL/Dynamic/DynamicTemplate.h"
        # 第 784 批（Variant 与 JSON 标量互转）
        "ASL/Dynamic/VariantJson.h"
        # 第 785 批（Variant 格式化、解析、比较与哈希）
        "ASL/Dynamic/VariantFormat.h"
        # 第 786 批（动态值路径访问与标量强转）
        "ASL/Dynamic/DynamicCoercion.h"
        # 第 787 批（Go 结构体代码生成）
        "ASL/CodeDom/GoEmitter.h"
        # 第 788 批（Rust 结构体/枚举代码生成）
        "ASL/CodeDom/RustEmitter.h"
        # 第 789 批（Python dataclass 代码生成）
        "ASL/CodeDom/PythonEmitter.h"
        # 第 790 批（Java POJO 代码生成）
        "ASL/CodeDom/JavaEmitter.h"
        # 第 791 批（C 头文件代码生成）
        "ASL/CodeDom/CHeaderEmitter.h"
        # 第 792 批（JSON Schema 生成）
        "ASL/CodeDom/JsonSchemaEmitter.h"
        # 第 793 批（GraphQL SDL 代码生成）
        "ASL/CodeDom/GraphQlEmitter.h"
        # 第 794 批（OpenAPI 3.0 YAML 生成）
        "ASL/CodeDom/OpenApiEmitter.h"
        # 第 795 批（Mermaid 流程图与类图生成）
        "ASL/CodeDom/MermaidEmitter.h"
        # 第 796 批（Markdown API 文档生成）
        "ASL/CodeDom/MarkdownDocEmitter.h"
        # 第 797 批（CHIP-8 指令反汇编）
        "ASL/Emulation/Chip8Disassembler.h"
        # 第 798 批（WebAssembly 段布局解析）
        "ASL/Emulation/Wasm/WasmSectionParser.h"
        "ASL/Text/BoyerMooreSearch.h"
        "ASL/Text/Utf8Scan.h"
        "ASL/Compression/LzfFast.h"
        "ASL/Text/LineIndex.h"
        "ASL/Net/HttpHeaderScan.h"
        "ASL/Serialization/JsonScan.h"
        "ASL/Collections/GapBufferBatch.h"
        "ASL/Net/HttpQueryScan.h"
        "ASL/Text/PorterStemmerFast.h"
        "ASL/Text/CaseFoldFast.h"
        # 第 811 批（ASCII 空白裁剪查表）
        "ASL/Text/TrimFast.h"
        # 第 812 批（连续数组内省排序快速路径）
        "ASL/Collections/SortFast.h"
        # 第 813 批（ASCII 空白分词零拷贝游标）
        "ASL/Text/WhitespaceSplitFast.h"
        # 第 814 批（JSON 字符串转义查表快速路径）
        # 第 815 批（十进制/十六进制整数查表解析）
        "ASL/Text/NumberParseFast.h"
        # 第 816 批（PackBits 行程编码快速路径）
        "ASL/Compression/PackBitsFast.h"
        # 第 817 批（行尾归一化快速路径）
        "ASL/Text/LineEndingNormalizeFast.h"
        # 第 818 批（有序数组二分与指数搜索快速路径）
        "ASL/Algorithms/BinarySearchFast.h"
        # 第 819 批（RFC 4180 CSV 零拷贝扫描）
        "ASL/Data/CsvScanFast.h"
        # 第 820 批（字对齐批量位运算快速路径）
        "ASL/Collections/BitBlitFast.h"
        # 第 821 批（LEB128 varint 快速编解码）
        "ASL/Serialization/VarintFast.h"
        # 第 822 批（ASCII 字符类别位图与批量扫描）
        "ASL/Text/CharClassFast.h"
        # 第 823 批（任意字符集合裁剪快速路径）
        "ASL/Text/TrimSetFast.h"
        # 第 824 批（多分隔符零拷贝分词游标）
        "ASL/Text/SplitAnyFast.h"
        # 第 825 批（UTF-8 严格校验快速路径）
        "ASL/Text/Utf8ValidateFast.h"
        # 第 826 批（UTF-16/UTF-8 纯 ASCII 快速转换）
        "ASL/Text/Utf16AsciiFast.h"
        # 第 827 批（十六进制查表编解码）
        # 第 828 批（贪心单词换行快速路径）
        "ASL/Text/WordWrapFast.h"
        # 第 829 批（零拷贝行游标）
        "ASL/Text/LineScanFast.h"
        # 第 830 批（HTML 转义快速路径）
        "ASL/Text/EscapeHtmlFast.h"
        # 第 831 批（定宽整数字节写出快速路径）
        "ASL/Buffers/ByteWriterFast.h"
        # 第 832 批（定宽整数顺序读取快速路径）
        "ASL/Buffers/ByteReaderFast.h"
        # 第 833 批（2 的幂容量环形缓冲）
        "ASL/Collections/RingBufferFast.h"
        # 第 834 批（连续数组二叉堆快速路径）
        "ASL/Collections/BinaryHeapFast.h"
        # 第 835 批（位图置位/清零位检索快速路径）
        "ASL/Collections/BitSetIterFast.h"
        # 第 836 批（线性竞技场分配器）
        "ASL/Memory/ArenaFast.h"
        # 第 837 批（固定大小块池）
        "ASL/Memory/BlockPoolFast.h"
        # 第 838 批（UInt64→UInt32 开放寻址哈希索引）
        "ASL/Collections/HashIndexFast.h"
        # 第 839 批（前缀和快速路径）
        "ASL/Algorithms/PrefixSumFast.h"
        # 第 840 批（定长滑动窗口统计）
        "ASL/Algorithms/SlidingWindowFast.h"
        # 第 841 批（有序数组去重与集合运算）
        "ASL/Algorithms/SortedSetOpsFast.h"
        # 第 842 批（三路划分与快速选择）
        "ASL/Algorithms/PartitionFast.h"
        # 第 843 批（编辑距离与阈值带查询）
        "ASL/Algorithms/EditDistanceFast.h"
        # 第 844 批（位并行 LCS 长度）
        "ASL/Algorithms/LcsFast.h"
        # 第 845 批（字节直方图快速路径）
        "ASL/Algorithms/HistogramFast.h"
        # 第 846 批（Top-K 堆筛选快速路径）
        "ASL/Algorithms/TopKFast.h"
        # 第 847 批（LZSS 滑动窗口压缩）
        "ASL/Compression/LzssFast.h"
        # 第 848 批（增量 ZigZag varint 序列）
        "ASL/Compression/DeltaVarintFast.h"
        # 第 849 批（LSB 优先位流读写器）
        "ASL/Compression/BitStreamFast.h"
        # 第 850 批（字节 Move-To-Front 变换）
        "ASL/Compression/MtfFast.h"
        # 第 851 批（Adler-32 展开快速路径）
        "ASL/Compression/Adler32Fast.h"
        # 第 852 批（CRC-32/CRC-32C 切片四字节表快速路径）
        "ASL/Cryptography/Crc32Fast.h"
        # 第 853 批（CRC-64/XZ 切片八字节表快速路径）
        "ASL/Cryptography/Crc64Fast.h"
        # 第 854 批（常数时间字节工具）
        # 第 855 批（URL 百分号编解码快速路径）
        "ASL/Net/UrlCodecFast.h"
        # 第 856 批（Cookie 请求头零拷贝解析）
        "ASL/Net/CookieParseFast.h"
        # 第 857 批（IPv4 严格解析与格式化）
        "ASL/Net/Ipv4ParseFast.h"
        # 第 858 批（RFC 4180 CSV 字段转义快速路径）
        "ASL/Data/CsvEscapeFast.h"
        # 第 859 批（整数千分位分组快速路径）
        "ASL/Data/DecimalFormatFast.h"
        # 第 860 批（代码标识符快速转换与净化）
        "ASL/CodeDom/CodeIdentifierFast.h"
        # 第 861 批（缩进感知代码写出器）
        "ASL/CodeDom/IndentWriterFast.h"
        # 第 862 批（预编译动态值路径）
        "ASL/Dynamic/DynamicPathFast.h"
        # 第 863 批（JSON 数字严格解析与整数格式化）
        "ASL/Serialization/JsonNumberFast.h"
        # 第 864 批（十六进制转储快速路径）
        "ASL/Serialization/HexDumpFast.h"
        # 第 865 批（文本与数字填充快速路径）
        "ASL/Text/PaddingFast.h"
        # 第 866 批（轻量词法扫描游标）
        "ASL/Text/TokenScanFast.h"
        # 第 867 批（INI 配置快速扫描）
        "ASL/Configuration/IniScanFast.h"
        # 第 868 批（奇数位素数筛）
        "ASL/Algorithms/SieveFast.h"
        # 第 869 批（跨字位域提取与写入）
        "ASL/Collections/BitFieldFast.h"
        # 第 870 批（数值列统计快速路径）
        "ASL/Data/TableColumnFast.h"
        # 第 871 批（半开区间归并快速路径）
        "ASL/Collections/IntervalMergeFast.h"
        # 第 872 批（Rice 编码快速路径）
        "ASL/Compression/GolombRiceFast.h"
        # 第 873 批（ASCII 字节频率统计快速路径）
        "ASL/Text/CharFrequencyFast.h"
        # 第 874 批（前后缀判定与公共首尾快速路径）
        "ASL/Text/AffixFast.h"
        # 第 875 批（XML 转义与实体还原快速路径）
        "ASL/Text/XmlEscapeFast.h"
        # 第 876 批（UTF-8 码位定位与按码位切片）
        "ASL/Text/Utf8PositionFast.h"
        # 第 877 批（shell 通配符匹配快速路径）
        "ASL/Text/GlobMatchFast.h"
        # 第 878 批（ASCII 大小写变换快速路径）
        "ASL/Text/AsciiTransformFast.h"
        # 第 879 批（文本词行与出现次数度量）
        "ASL/Text/WordMetricsFast.h"
        # 第 880 批（子串批量替换与删除快速路径）
        "ASL/Text/ReplaceAllFast.h"
        # 第 881 批（Unicode BOM 识别与剥离）
        "ASL/Text/BomFast.h"
        # 第 882 批（字符串视图连接快速路径）
        "ASL/Text/JoinFast.h"
        # 第 883 批（字节模式查找与批量变换快速路径）
        "ASL/Buffers/BytePatternFast.h"
        # 第 884 批（字节缓冲差异与重叠长度快速路径）
        "ASL/Buffers/BufferDiffFast.h"
        # 第 885 批（字节序翻转快速路径）
        "ASL/Buffers/ByteSwapFast.h"
        # 第 886 批（周期缓冲填充与最小周期计算）
        "ASL/Buffers/BufferRepeatFast.h"
        # 第 887 批（定点位向量 Rank/Select 快速路径）
        "ASL/Collections/StaticBitVectorFast.h"
        # 第 888 批（Fenwick 顺序统计快速路径）
        "ASL/Collections/OrderStatisticFast.h"
        # 第 889 批（位向量区间操作与置位扫描）
        "ASL/Collections/BitSetScanFast.h"
        # 第 890 批（有序数组二分定位与原地增删）
        "ASL/Collections/SortedArrayOpsFast.h"
        # 第 891 批（固定容量有序样本中位数跟踪）
        "ASL/Collections/MedianTrackerFast.h"
        # 第 892 批（游程编码与解码快速路径）
        "ASL/Compression/RunLengthFast.h"
        # 第 893 批（单调与旋转序列定位快速路径）
        "ASL/Algorithms/MonotonicSearchFast.h"
        # 第 894 批（最大最小连续子段和快速路径）
        "ASL/Algorithms/KadaneFast.h"
        # 第 895 批（多数元素投票与确认快速路径）
        "ASL/Algorithms/MajorityFast.h"
        # 第 896 批（变位词判定与滑动窗口计数）
        "ASL/Algorithms/AnagramFast.h"
        # 第 897 批（数组原地旋转快速路径）
        "ASL/Algorithms/RotateFast.h"
        # 第 898 批（有序数组双指针配对求和）
        "ASL/Algorithms/PairSumFast.h"
        # 第 899 批（小整数键稳定计数排序）
        "ASL/Algorithms/CountingSortFast.h"
        # 第 900 批（归并逆序对计数快速路径）
        "ASL/Algorithms/InversionCountFast.h"
        # 第 901 批（矩阵转置旋转与翻转）
        "ASL/Algorithms/TransposeFast.h"
        # 第 902 批（字典序排列推进快速路径）
        "ASL/Algorithms/NextPermutationFast.h"
        # 第 903 批（ZigZag 映射与差分编码）
        "ASL/Compression/ZigZagFast.h"
        # 第 904 批（定宽位打包与解包快速路径）
        "ASL/Compression/BitPackingWidthFast.h"
        # 第 905 批（频率表归一化快速路径）
        "ASL/Compression/FrequencyNormalizeFast.h"
        # 第 906 批（CRC-16/CCITT-FALSE 查表路径）
        "ASL/Cryptography/Crc16Fast.h"
        # 第 907 批（CRC-8/SMBUS 查表路径）
        "ASL/Cryptography/Crc8Fast.h"
        # 第 908 批（FNV-1a 32/64 位哈希快速路径）
        "ASL/Cryptography/FnvHashFast.h"
        # 第 909 批（IPv6 文本解析与前缀比较）
        "ASL/Net/Ipv6TextFast.h"
        # 第 910 批（查询串解析与百分号解码）
        "ASL/Net/QueryStringFast.h"
        # 第 911 批（HTTP 状态码分类与解析）
        "ASL/Net/HttpStatusFast.h"
        # 第 912 批（表格行索引稳定排序与排名）
        "ASL/Data/TableSortFast.h"
        # 第 913 批（定点十进制解析格式化与缩放）
        "ASL/Data/ScaledDecimalFast.h"
        # 第 914 批（布尔文本解析与格式化）
        "ASL/Data/BoolParseFast.h"
        # 第 915 批（C/C++ 注释剥离与计数）
        "ASL/CodeDom/CommentStripFast.h"
        # 第 916 批（源码行起始表与行列定位）
        "ASL/CodeDom/SourceLineTableFast.h"
        # 第 917 批（严格 JSON 语法校验）
        "ASL/Serialization/JsonValidateFast.h"
        # 第 918 批（JSON Pointer 转义与分段）
        "ASL/Serialization/JsonPointerFast.h"
        # 第 919 批（LEB128 变长整数编解码）
        "ASL/Serialization/Leb128Fast.h"
        # 第 920 批（环境变量占位符展开）
        "ASL/Configuration/EnvExpandFast.h"
        # 第 921 批（魔数文件类型识别）
        "ASL/Formats/FileSignatureFast.h"
        # 第 922 批（词法路径规范化与组成提取）
        "ASL/IO/PathNormalizeFast.h"
        # 第 923 批（字节码宽度表遍历快速路径）
        "ASL/Scripting/BytecodeWalkFast.h"
        # 第 924 批（固定容量调用栈帧）
        "ASL/Scripting/StackFrameFast.h"
        # 第 925 批（虚拟机寄存器槽与脏位图）
        "ASL/Scripting/RegisterSlotFast.h"
        # 第 926 批（前向跳转回填表快速路径）
        "ASL/Scripting/JumpPatchFast.h"
        # 第 927 批（虚拟机操作数字压缩与流）
        "ASL/Scripting/ScriptOperandFast.h"
        # 第 928 批（脚本名称字符串驻留）
        "ASL/Scripting/StringInternFast.h"
        # 第 929 批（字节码栈深度静态校验）
        "ASL/Scripting/BytecodeVerifyFast.h"
        # 第 930 批（事件循环就绪队列）
        "ASL/Scripting/ReadyQueueFast.h"
        # 第 931 批（调试行号映射表）
        "ASL/Scripting/DebugLineMapFast.h"
        # 第 932 批（指令起点偏移表）
        "ASL/Scripting/InstructionOffsetFast.h"
        # 第 933 批（动态对象键表快速路径）
        "ASL/Dynamic/VariantKeyFast.h"
        # 第 934 批（动态数值饱和转换与溢出检查）
        "ASL/Dynamic/NumericCoerceFast.h"
        # 第 935 批（有序键值表交并差归并）
        "ASL/Dynamic/VariantMergeFast.h"
        # 第 936 批（动态标量哈希混合）
        "ASL/Dynamic/VariantHashFast.h"
        # 第 937 批（动态标量三路比较）
        "ASL/Dynamic/VariantCompareFast.h"
        # 第 938 批（定长缓冲代码输出器）
        "ASL/CodeDom/EmitterBufferFast.h"
        # 第 939 批（生成代码空白行整理）
        "ASL/CodeDom/BlankLineFast.h"
        # 第 940 批（泛型类型名格式与元数解析）
        "ASL/CodeDom/TypeRefFormatFast.h"
        # 第 941 批（点分命名空间词法工具）
        "ASL/CodeDom/CodeNamespaceFast.h"
        # 第 942 批（多语言标识符转义）
        "ASL/CodeDom/EscapeIdentifierFast.h"
        # 第 943 批（缩进作用域栈）
        "ASL/CodeDom/IndentStackFast.h"
        # 第 944 批（代码片段精确预留拼接）
        "ASL/CodeDom/CodeBuilderFast.h"
        # 第 945 批（编译器诊断格式化与解析）
        "ASL/CodeDom/DiagnosticFormatFast.h"
        # 第 946 批（表达式括号平衡与深度）
        "ASL/CodeDom/ExpressionDepthFast.h"
        # 第 947 批（增量生成文件指纹表）
        "ASL/CodeDom/GeneratedFileMapFast.h"
        # 第 948 批（#region/#endregion 指令扫描）
        "ASL/CodeDom/CodeRegionFast.h"
        # 第 949 批（Snowflake 风格 ID 打包与拆解）
        "ASL/Runtime/IdDecodeFast.h"
        # 第 950 批（GUID 文本解析与格式化）
        "ASL/Runtime/GuidTextFast.h"
        # 第 951 批（SPSC 无锁环形队列）
        "ASL/Runtime/LockFreeRingFast.h"
        # 第 952 批（字节量可读格式互转）
        "ASL/IO/ByteSizeFormatFast.h"
        # 第 953 批（路径树词法层级与祖先关系）
        "ASL/IO/PathTreeFast.h"
        # 第 954 批（HTTP 头名大小写不敏感表）
        "ASL/Net/HeaderTableFast.h"
        # 第 955 批（HTTP 状态行解析与生成）
        "ASL/Net/StatusLineFast.h"
        # 第 956 批（HTTP chunked 分块帧编解码）
        "ASL/Net/ChunkedFrameFast.h"
        # 第 957 批（URL 安全无填充 Base64）
        "ASL/Net/Base64UrlFast.h"
        # 第 958 批（二维整数凸包快速路径）
        "ASL/Algorithms/ConvexHullFast.h"
        # 第 959 批（k 路有序数组归并）
        "ASL/Algorithms/MergeKFast.h"
        # 第 960 批（双调序列二分搜索）
        "ASL/Algorithms/BitonicSearchFast.h"
        # 第 961 批（原地堆排序快速路径）
        "ASL/Algorithms/HeapSortFast.h"
        # 第 962 批（整数矩阵乘法基础运算）
        "ASL/Algorithms/MatrixMultiplyFast.h"
        # 第 963 批（两有序数组中位数与第 k 小）
        "ASL/Algorithms/MedianOfTwoSortedFast.h"
        # 第 964 批（子序列判定计数与 LIS）
        "ASL/Algorithms/SubsequenceFast.h"
        # 第 965 批（整数键 LRU 索引）
        "ASL/Collections/LruIndexFast.h"
        # 第 966 批（定时器截止时刻小顶堆）
        "ASL/Collections/DeadlineQueueFast.h"
        # 第 967 批（行级 LCS 差异快速路径）
        "ASL/Text/LineDiffFast.h"
        # 第 968 批（规范 Huffman 码表构建）
        "ASL/Compression/HuffmanTableFast.h"
        # 第 969 批（长度前缀二进制记录）
        "ASL/Serialization/BinaryRecordFast.h"
        # 第 970 批（滑动窗口吞吐统计）
        "ASL/Diagnostics/ThroughputStatsFast.h"
        # 第 971 批（ANSI 转义序列剥离）
        "ASL/Text/AnsiStripFast.h"
        # 第 972 批（分层配置有序合并）
        "ASL/Configuration/SettingMergeFast.h"
        # 第 973 批（定长块空闲链表分配器）
        "ASL/Memory/FreeListFast.h"
        # 第 974 批（Base36 大整数编码）
        "ASL/Text/Base36Fast.h"
        # 第 975 批（host:port 文本解析与格式化）
        "ASL/Net/HostPortFast.h"
        # 第 976 批（指数滑动平均计量器）
        "ASL/Diagnostics/EmaMeterFast.h"
        # 第 977 批（端口范围列表校验与判定）
        "ASL/Net/PortRangeFast.h"
        # 第 978 批（头文件保护宏生成与识别）
        "ASL/CodeDom/IncludeGuardFast.h"
        # 第 979 批（UTF-8 安全截断与码点计数）
        "ASL/Text/Utf8TruncateFast.h"
        # 第 980 批（电子表格单元格地址解析格式化）
        "ASL/Data/CellAddressFast.h"
        # 第 981 批（最长连续游程统计）
        "ASL/Algorithms/LongestRunFast.h"
        # 第 982 批（单调栈下一个更大/更小元素）
        "ASL/Algorithms/NextGreaterFast.h"
        # 第 983 批（POSIX shell 参数引用）
        "ASL/Text/ShellQuoteFast.h"
        # 第 984 批（KMP 前缀函数与匹配）
        "ASL/Algorithms/PrefixFunctionFast.h"
        # 第 985 批（Z 函数与线性搜索）
        "ASL/Algorithms/ZFunctionFast.h"
        # 第 986 批（文件名净化与保留名规避）
        "ASL/IO/FileNameSanitizeFast.h"
        # 第 987 批（点分版本解析与比较）
        "ASL/Runtime/DottedVersionFast.h"
        # 第 988 批（定宽字段解析与格式化）
        "ASL/Data/FixedWidthFast.h"
        # 第 989 批（空白折叠与词数统计）
        "ASL/Text/SqueezeSpacesFast.h"
        # 第 990 批（C/C++ 关键字识别）
        "ASL/CodeDom/KeywordFast.h"
        # 第 991 批（媒体类型与参数解析）
        "ASL/Net/MediaTypeFast.h"
        # 第 992 批（位反转与字节序列位反转）
        "ASL/Algorithms/BitReverseFast.h"
        # 第 993 批（HTML 标签剥离）
        "ASL/Text/HtmlTagStripFast.h"
        # 第 994 批（字符集名称规范化）
        "ASL/Text/CharsetNameFast.h"
        # 第 995 批（HTTP Basic 认证头编解码）
        "ASL/Net/BasicAuthFast.h"
        # 第 996 批（切片说明解析与归一化）
        "ASL/Data/SliceSpecFast.h"
        # 第 997 批（URL 路径合并与点段消除）
        "ASL/Net/UrlPathJoinFast.h"
    )
    for header in "${MODULE_HEADERS[@]}"; do
        "${CLANG}" "${FLAGS[@]}" -fsyntax-only \
            "-x" "c++" "${WORKDIR}/${header}" > /dev/null 2>&1 || {
            echo "[build] 模块头无法单独编译：${header}"
            exit 1
        }
    done
    echo "[build] 新增模块头自包含检查通过（${#MODULE_HEADERS[@]} 个）"

    # XML 文档闸口：良构性 + 不允许回退到 XmlDoc.py 生成的模板注释。
    # python 不可用时跳过（不影响 C++ 编译验证这一主职责）。
    if command -v python >/dev/null 2>&1; then
        python "${WORKDIR}/tools/XmlDoc.py" check
        python "${WORKDIR}/tools/XmlDocQuality.py" check --max 0
        # API 文档覆盖率闸口：公共符号必须全部带 XML 注释（当前 100%）。
        python "${WORKDIR}/tools/ApiDocGen.py" --check --max-undocumented=0
    else
        echo "[build] 未找到 python，跳过 XML 文档检查"
    fi
    exit 0
fi

# `pch`：生成预编译头并用它编译，用于验证 PCH 链路与多 TU 工程的用法。
# 注意 PCH 只对多个中小型 TU 有效；对单个巨型 TU 是负收益（见文件头注释）。
if [ "${MODE}" = "pch" ]; then
    PCH_HEADER="${WORKDIR}/build/ASL_Pch.h"
    PCH_FILE="${WORKDIR}/build/ASL_Pch.pch"
    cat > "${PCH_HEADER}" <<'PCH'
#pragma once
#include "ASL/ASL.h"
#include "Extension/Extension.h"
PCH
    echo "[build] 生成预编译头 ..."
    "${CLANG}" "${FLAGS[@]}" -x c++-header "${PCH_HEADER}" -o "${PCH_FILE}"
    echo "[build] 用 PCH 编译 ..."
    "${CLANG}" "${FLAGS[@]}" -include-pch "${PCH_FILE}" --rtlib=compiler-rt \
        -o "${OUTPUT}" "${SOURCE}" -Wl,/STACK:16777216 \
        -lws2_32 -lpsapi -liphlpapi -lwinmm -ladvapi32 -luser32 -lshell32 -lole32 -luuid -luserenv -lversion -lcrypt32 \
        -ld3d11 -ld3d12 -ld3d9 -ldxgi -ld3dcompiler -lgdi32 -lopengl32
    echo "[build] 编译完成：${OUTPUT}"
    echo "[build] 运行 ..."
    (cd "${WORKDIR}" && "${OUTPUT}")
    exit 0
fi

# --rtlib=compiler-rt：原生后端下 `__int128` 的 / 和 % 会被编译成对 __udivti3 的
# 调用（x86-64 没有 128 位除法指令）。Windows 上 clang 默认不自动链 builtins，
# 少了这个参数就是 "undefined symbol: __udivti3"。
# 增量：源码与依赖头都没变、且编译参数一致时跳过编译直接运行。
# 把 clang -MMD 依赖文件解析成路径列表：反斜杠转义空格/反斜杠，行尾反斜杠是续行。
deps_of()
{
    local file="$1"
    command -v cygpath >/dev/null 2>&1 && file="$(cygpath -w "${file}")"
    python - "${file}" <<'PY'
import re, sys, pathlib
text = pathlib.Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace")
text = text.replace("\\\r\n", " ").replace("\\\n", " ")
out = []
for token in re.split(r"(?<!\\)\s+", text):
    path = token.replace("\\ ", " ").replace("\\\\", "\\").rstrip("\r\n \t")
    if not path or path.endswith(":"):
        continue
    # 统一转成 Git Bash 形式：D:\a\b -> /d/a/b，便于 shell 做存在性与时间比较。
    match = re.match(r"^([A-Za-z]):[\\/](.*)$", path)
    if match:
        path = "/" + match.group(1).lower() + "/" + match.group(2).replace("\\", "/")
    out.append(path)
# 一次性写出：Windows 文本模式会把 \n 变成 \r\n，行尾 CR 会让 [ -f ] 全部失败。
sys.stdout.buffer.write(b"\n".join(p.encode("utf-8") for p in out) + b"\n")
PY
}

# 依据 clang -MMD 生成的依赖文件，避免手写头文件清单造成漏判。
# 依赖时间比较：clang 在 PCH 模式下可能只写裸文件名，逐目录尝试。
dep_newer()
{
    local dep="$1" target="$2" candidate
    for candidate in "$dep" "${WORKDIR}/$dep" "${WORKDIR}/tests/$dep" \
                     "${WORKDIR}/ASL/$dep" "${WORKDIR}/ASL/Gui/$dep"; do
        if [ -f "$candidate" ] && [ "$candidate" -nt "$target" ]; then
            return 0
        fi
    done
    return 1
}

DEP="${OUTPUT}.d"
STAMP="${OUTPUT}.stamp"
FLAGS_TEXT="${MODE}|${FLAGS[*]}"
needs_rebuild=1
if [ -f "${OUTPUT}" ] && [ -f "${DEP}" ] && [ -f "${STAMP}" ] &&
   [ "$(cat "${STAMP}")" = "${FLAGS_TEXT}" ] && [ "${ASL_FORCE_BUILD:-0}" != "1" ]; then
    needs_rebuild=0
    while IFS= read -r dep; do
        if [ -z "${dep}" ]; then continue; fi
        case "${dep}" in *:) continue ;; esac
        if [ ! -f "${dep}" ]; then continue; fi
        if dep_newer "${dep}" "${OUTPUT}"; then needs_rebuild=1; break; fi
    done < <(deps_of "${DEP}")
fi

# 测试 TU 的预编译头：600+ 头文件只解析一次，改测试正文时从分钟级降到几十秒。
PCH_NAME="ASL_Tests.pch"
[ "${MODE}" = "debug" ] && PCH_NAME="ASL_Tests.debug.pch"
PCH="${WORKDIR}/build/${PCH_NAME}"
PCH_HEADER="${WORKDIR}/tests/ASL_TestsPch.h"
PCH_DEP="${PCH}.d"
PCH_STAMP="${PCH}.stamp"
USE_PCH=0
if [ "${SOURCE}" = "${WORKDIR}/tests/ASL_Tests.cpp" ] && [ -f "${PCH_HEADER}" ]; then
    pch_fresh=1
    if [ ! -f "${PCH}" ] || [ ! -f "${PCH_DEP}" ] || [ ! -f "${PCH_STAMP}" ] ||
       [ "$(cat "${PCH_STAMP}")" != "${FLAGS_TEXT}" ]; then
        pch_fresh=0
    else
        while IFS= read -r dep; do
            if [ -z "${dep}" ]; then continue; fi
            case "${dep}" in *:) continue ;; esac
            if [ ! -f "${dep}" ]; then continue; fi
            if dep_newer "${dep}" "${PCH}"; then pch_fresh=0; break; fi
        done < <(deps_of "${PCH_DEP}")
    fi
    if [ "${pch_fresh}" = "0" ]; then
        echo "[build] 构建预编译头（${MODE}）"
        "${CLANG}" "${FLAGS[@]}" -x c++-header -MMD -MF "${PCH_DEP}" "${PCH_HEADER}" -o "${PCH}"
        printf '%s' "${FLAGS_TEXT}" > "${PCH_STAMP}"
    fi
    USE_PCH=1
    if [ "${pch_fresh}" = "0" ]; then needs_rebuild=1; fi
fi

if [ "${needs_rebuild}" = "1" ]; then
    PCH_FLAGS=()
    [ "${USE_PCH}" = "1" ] && PCH_FLAGS+=(-include-pch "${PCH}")
    "${CLANG}" "${FLAGS[@]}" "${PCH_FLAGS[@]}" --rtlib=compiler-rt -MMD -MF "${DEP}" -o "${OUTPUT}" "${SOURCE}" \
        -Wl,/STACK:16777216 \
        -lws2_32 -lpsapi -liphlpapi -lwinmm -ladvapi32 -luser32 -lshell32 -lole32 -luuid -luserenv -lversion -lcrypt32 \
        -ld3d11 -ld3d12 -ld3d9 -ldxgi -ld3dcompiler -lgdi32 -lopengl32
    printf '%s' "${FLAGS_TEXT}" > "${STAMP}"
    echo "[build] 编译完成：${OUTPUT}"
else
    echo "[build] 未改动，跳过编译：${OUTPUT}"
fi

if [ "${MODE}" != "only" ]; then
    echo "[build] 运行 ..."
    # 测试资源使用 tests/assets/... 相对路径；无论脚本从哪里启动，
    # 都固定在项目根目录运行，避免 Reflection/PE 等资源测试误报失败。
    (cd "${WORKDIR}" && "${OUTPUT}")
fi
