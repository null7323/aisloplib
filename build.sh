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
        "ASL/Algorithms/Algorithms.h"
        "ASL/Buffers/Buffers.h"
        "ASL/CodeDom/CodeDom.h"
        "ASL/Collections/Collections.h"
        "ASL/Configuration/Configuration.h"
        "ASL/Cryptography/Cryptography.h"
        "ASL/Data/Data.h"
        "ASL/Diagnostics/Diagnostics.h"
        "ASL/Dynamic/Dynamic.h"
        "ASL/Formats/Formats.h"
        "ASL/IO/IO.h"
        "ASL/Memory/Memory.h"
        "ASL/Net/Net.h"
        "ASL/Runtime/Runtime.h"
        "ASL/Scripting/Scripting.h"
        "ASL/Serialization/Serialization.h"
        "ASL/Text/Text.h"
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
        "ASL/Text/LineIndex.h"
        "ASL/Net/HttpHeaderScan.h"
        "ASL/Serialization/JsonScan.h"
        "ASL/Collections/GapBufferBatch.h"
        "ASL/Net/HttpQueryScan.h"
        # 第 811 批（ASCII 空白裁剪查表）
        # 第 812 批（连续数组内省排序快速路径）
        # 第 813 批（ASCII 空白分词零拷贝游标）
        # 第 814 批（JSON 字符串转义查表快速路径）
        # 第 815 批（十进制/十六进制整数查表解析）
        # 第 816 批（PackBits 行程编码快速路径）
        # 第 817 批（行尾归一化快速路径）
        # 第 818 批（有序数组二分与指数搜索快速路径）
        # 第 819 批（RFC 4180 CSV 零拷贝扫描）
        # 第 820 批（字对齐批量位运算快速路径）
        # 第 821 批（LEB128 varint 快速编解码）
        # 第 822 批（ASCII 字符类别位图与批量扫描）
        # 第 823 批（任意字符集合裁剪快速路径）
        # 第 824 批（多分隔符零拷贝分词游标）
        # 第 825 批（UTF-8 严格校验快速路径）
        # 第 826 批（UTF-16/UTF-8 纯 ASCII 快速转换）
        # 第 827 批（十六进制查表编解码）
        # 第 828 批（贪心单词换行快速路径）
        # 第 829 批（零拷贝行游标）
        # 第 830 批（HTML 转义快速路径）
        # 第 831 批（定宽整数字节写出快速路径）
        # 第 832 批（定宽整数顺序读取快速路径）
        # 第 833 批（2 的幂容量环形缓冲）
        # 第 834 批（连续数组二叉堆快速路径）
        # 第 835 批（位图置位/清零位检索快速路径）
        # 第 836 批（线性竞技场分配器）
        # 第 837 批（固定大小块池）
        # 第 838 批（UInt64→UInt32 开放寻址哈希索引）
        # 第 839 批（前缀和快速路径）
        # 第 840 批（定长滑动窗口统计）
        # 第 841 批（有序数组去重与集合运算）
        # 第 842 批（三路划分与快速选择）
        # 第 843 批（编辑距离与阈值带查询）
        # 第 844 批（位并行 LCS 长度）
        # 第 845 批（字节直方图快速路径）
        # 第 846 批（Top-K 堆筛选快速路径）
        # 第 847 批（LZSS 滑动窗口压缩）
        # 第 848 批（增量 ZigZag varint 序列）
        # 第 849 批（LSB 优先位流读写器）
        # 第 850 批（字节 Move-To-Front 变换）
        # 第 851 批（Adler-32 展开快速路径）
        # 第 852 批（CRC-32/CRC-32C 切片四字节表快速路径）
        # 第 853 批（CRC-64/XZ 切片八字节表快速路径）
        # 第 854 批（常数时间字节工具）
        # 第 855 批（URL 百分号编解码快速路径）
        # 第 856 批（Cookie 请求头零拷贝解析）
        # 第 857 批（IPv4 严格解析与格式化）
        # 第 858 批（RFC 4180 CSV 字段转义快速路径）
        # 第 859 批（整数千分位分组快速路径）
        # 第 860 批（代码标识符快速转换与净化）
        # 第 861 批（缩进感知代码写出器）
        # 第 862 批（预编译动态值路径）
        # 第 863 批（JSON 数字严格解析与整数格式化）
        # 第 864 批（十六进制转储快速路径）
        # 第 865 批（文本与数字填充快速路径）
        # 第 866 批（轻量词法扫描游标）
        # 第 867 批（INI 配置快速扫描）
        # 第 868 批（奇数位素数筛）
        # 第 869 批（跨字位域提取与写入）
        # 第 870 批（数值列统计快速路径）
        # 第 871 批（半开区间归并快速路径）
        # 第 872 批（Rice 编码快速路径）
        # 第 873 批（ASCII 字节频率统计快速路径）
        # 第 874 批（前后缀判定与公共首尾快速路径）
        # 第 875 批（XML 转义与实体还原快速路径）
        # 第 876 批（UTF-8 码位定位与按码位切片）
        # 第 877 批（shell 通配符匹配快速路径）
        # 第 878 批（ASCII 大小写变换快速路径）
        # 第 879 批（文本词行与出现次数度量）
        # 第 880 批（子串批量替换与删除快速路径）
        # 第 881 批（Unicode BOM 识别与剥离）
        # 第 882 批（字符串视图连接快速路径）
        # 第 883 批（字节模式查找与批量变换快速路径）
        # 第 884 批（字节缓冲差异与重叠长度快速路径）
        # 第 885 批（字节序翻转快速路径）
        # 第 886 批（周期缓冲填充与最小周期计算）
        # 第 887 批（定点位向量 Rank/Select 快速路径）
        # 第 888 批（Fenwick 顺序统计快速路径）
        # 第 889 批（位向量区间操作与置位扫描）
        # 第 890 批（有序数组二分定位与原地增删）
        # 第 891 批（固定容量有序样本中位数跟踪）
        # 第 892 批（游程编码与解码快速路径）
        # 第 893 批（单调与旋转序列定位快速路径）
        # 第 894 批（最大最小连续子段和快速路径）
        # 第 895 批（多数元素投票与确认快速路径）
        # 第 896 批（变位词判定与滑动窗口计数）
        # 第 897 批（数组原地旋转快速路径）
        # 第 898 批（有序数组双指针配对求和）
        # 第 899 批（小整数键稳定计数排序）
        # 第 900 批（归并逆序对计数快速路径）
        # 第 901 批（矩阵转置旋转与翻转）
        # 第 902 批（字典序排列推进快速路径）
        # 第 903 批（ZigZag 映射与差分编码）
        # 第 904 批（定宽位打包与解包快速路径）
        # 第 905 批（频率表归一化快速路径）
        # 第 906 批（CRC-16/CCITT-FALSE 查表路径）
        # 第 907 批（CRC-8/SMBUS 查表路径）
        # 第 908 批（FNV-1a 32/64 位哈希快速路径）
        # 第 909 批（IPv6 文本解析与前缀比较）
        # 第 910 批（查询串解析与百分号解码）
        # 第 911 批（HTTP 状态码分类与解析）
        # 第 912 批（表格行索引稳定排序与排名）
        # 第 913 批（定点十进制解析格式化与缩放）
        # 第 914 批（布尔文本解析与格式化）
        # 第 915 批（C/C++ 注释剥离与计数）
        # 第 916 批（源码行起始表与行列定位）
        # 第 917 批（严格 JSON 语法校验）
        # 第 918 批（JSON Pointer 转义与分段）
        # 第 919 批（LEB128 变长整数编解码）
        # 第 920 批（环境变量占位符展开）
        # 第 921 批（魔数文件类型识别）
        # 第 922 批（词法路径规范化与组成提取）
        # 第 923 批（字节码宽度表遍历快速路径）
        # 第 924 批（固定容量调用栈帧）
        # 第 925 批（虚拟机寄存器槽与脏位图）
        # 第 926 批（前向跳转回填表快速路径）
        # 第 927 批（虚拟机操作数字压缩与流）
        # 第 928 批（脚本名称字符串驻留）
        # 第 929 批（字节码栈深度静态校验）
        # 第 930 批（事件循环就绪队列）
        # 第 931 批（调试行号映射表）
        # 第 932 批（指令起点偏移表）
        # 第 933 批（动态对象键表快速路径）
        # 第 934 批（动态数值饱和转换与溢出检查）
        # 第 935 批（有序键值表交并差归并）
        # 第 936 批（动态标量哈希混合）
        # 第 937 批（动态标量三路比较）
        # 第 938 批（定长缓冲代码输出器）
        # 第 939 批（生成代码空白行整理）
        # 第 940 批（泛型类型名格式与元数解析）
        # 第 941 批（点分命名空间词法工具）
        # 第 942 批（多语言标识符转义）
        # 第 943 批（缩进作用域栈）
        # 第 944 批（代码片段精确预留拼接）
        # 第 945 批（编译器诊断格式化与解析）
        # 第 946 批（表达式括号平衡与深度）
        # 第 947 批（增量生成文件指纹表）
        # 第 948 批（#region/#endregion 指令扫描）
        # 第 949 批（Snowflake 风格 ID 打包与拆解）
        # 第 950 批（GUID 文本解析与格式化）
        # 第 951 批（SPSC 无锁环形队列）
        # 第 952 批（字节量可读格式互转）
        # 第 953 批（路径树词法层级与祖先关系）
        # 第 954 批（HTTP 头名大小写不敏感表）
        # 第 955 批（HTTP 状态行解析与生成）
        # 第 956 批（HTTP chunked 分块帧编解码）
        # 第 957 批（URL 安全无填充 Base64）
        # 第 958 批（二维整数凸包快速路径）
        # 第 959 批（k 路有序数组归并）
        # 第 960 批（双调序列二分搜索）
        # 第 961 批（原地堆排序快速路径）
        # 第 962 批（整数矩阵乘法基础运算）
        # 第 963 批（两有序数组中位数与第 k 小）
        # 第 964 批（子序列判定计数与 LIS）
        # 第 965 批（整数键 LRU 索引）
        # 第 966 批（定时器截止时刻小顶堆）
        # 第 967 批（行级 LCS 差异快速路径）
        # 第 968 批（规范 Huffman 码表构建）
        # 第 969 批（长度前缀二进制记录）
        # 第 970 批（滑动窗口吞吐统计）
        # 第 971 批（ANSI 转义序列剥离）
        # 第 972 批（分层配置有序合并）
        # 第 973 批（定长块空闲链表分配器）
        # 第 974 批（Base36 大整数编码）
        # 第 975 批（host:port 文本解析与格式化）
        # 第 976 批（指数滑动平均计量器）
        # 第 977 批（端口范围列表校验与判定）
        # 第 978 批（头文件保护宏生成与识别）
        # 第 979 批（UTF-8 安全截断与码点计数）
        # 第 980 批（电子表格单元格地址解析格式化）
        # 第 981 批（最长连续游程统计）
        # 第 982 批（单调栈下一个更大/更小元素）
        # 第 983 批（POSIX shell 参数引用）
        # 第 984 批（KMP 前缀函数与匹配）
        # 第 985 批（Z 函数与线性搜索）
        # 第 986 批（文件名净化与保留名规避）
        # 第 987 批（点分版本解析与比较）
        # 第 988 批（定宽字段解析与格式化）
        # 第 989 批（空白折叠与词数统计）
        # 第 990 批（C/C++ 关键字识别）
        # 第 991 批（媒体类型与参数解析）
        # 第 992 批（位反转与字节序列位反转）
        # 第 993 批（HTML 标签剥离）
        # 第 994 批（字符集名称规范化）
        # 第 995 批（HTTP Basic 认证头编解码）
        # 第 996 批（切片说明解析与归一化）
        # 第 997 批（URL 路径合并与点段消除）
        # 第 998 批（英文序数词格式化）
        "ASL/Text/OrdinalFormat.h"
        # 第 999 批（十六进制颜色解析格式化）
        "ASL/Text/HexColor.h"
        # 第 1000 批（成对引号括号剥离）
        "ASL/Text/TrimQuotes.h"
        # 第 1001 批（句首大写转换）
        "ASL/Text/SentenceCase.h"
        # 第 1002 批（词频统计与 Top-K）
        "ASL/Text/WordFrequency.h"
        # 第 1003 批（最大连续子数组乘积）
        "ASL/Algorithms/MaxProductSubarray.h"
        # 第 1004 批（三数之和小干阈值计数）
        "ASL/Algorithms/ThreeSumCount.h"
        # 第 1005 批（差分数组区间加）
        "ASL/Algorithms/DifferenceArray.h"
        # 第 1006 批（子集和位图 DP）
        "ASL/Algorithms/SubsetSumBits.h"
        # 第 1007 批（模乘与模幂）
        "ASL/Algorithms/ModularExponent.h"
        # 第 1008 批（HTTP 方法表）
        "ASL/Net/HttpMethodTable.h"
        # 第 1009 批（主机名通配匹配）
        "ASL/Net/HostnameMatch.h"
        # 第 1010 批（查询串构造器）
        "ASL/Net/QueryStringBuilder.h"
        # 第 1011 批（ETag 解析格式化与比较）
        "ASL/Net/HttpETag.h"
        # 第 1012 批（Accept-Language 协商）
        "ASL/Net/HttpLanguage.h"
        # 第 1013 批（Base62 大整数编码）
        "ASL/Serialization/Base62.h"
        # 第 1014 批（JSON 字符串反转义）
        "ASL/Serialization/JsonUnescape.h"
        # 第 1015 批（Base64 折行编解码）
        "ASL/Serialization/Base64LineWrap.h"
        # 第 1016 批（位标志名称编解码）
        "ASL/Serialization/BitFlagText.h"
        # 第 1017 批（百分位与中位数统计）
        "ASL/Data/RankStats.h"
        # 第 1018 批（文本脱敏掩码）
        "ASL/Data/MaskText.h"
        # 第 1019 批（分页窗口计算）
        "ASL/Data/RowWindow.h"
        # 第 1020 批（整数列统计摘要）
        "ASL/Data/ColumnStats.h"
        # 第 1021 批（定容整数索引池）
        "ASL/Collections/FreeIndexPool.h"
        # 第 1022 批（环形滑动均值）
        "ASL/Collections/RingAverage.h"
        # 第 1023 批（有序整数集合）
        "ASL/Collections/SmallOrderedSet.h"
        # 第 1024 批（平方根分块区间和）
        "ASL/Collections/BlockRangeSum.h"
        # 第 1025 批（分块行累加器）
        "ASL/IO/LineAccumulator.h"
        # 第 1026 批（路径公共根提取）
        "ASL/IO/PathCommonRoot.h"
        # 第 1027 批（行尾风格检测）
        "ASL/IO/LineEndingStyle.h"
        # 第 1028 批（时长可读格式化）
        "ASL/Runtime/TimeSpanText.h"
        # 第 1029 批（指数退避延迟）
        "ASL/Runtime/Backoff.h"
        # 第 1030 批（日志级别解析与判断）
        "ASL/Diagnostics/LogSeverity.h"
        # 第 1031 批（状态计数汇总）
        "ASL/Diagnostics/StatusSummary.h"
        # 第 1032 批（Crockford Base32）
        "ASL/Cryptography/Base32Crockford.h"
        # 第 1033 批（SDBM 哈希）
        "ASL/Cryptography/SdbmHash.h"
        # 第 1034 批（文档注释折行）
        "ASL/CodeDom/DocCommentWrap.h"
        # 第 1035 批（字符串字面量转义）
        "ASL/CodeDom/StringLiteral.h"
        # 第 1036 批（调试断点行集合）
        "ASL/Scripting/BreakpointSet.h"
        # 第 1037 批（键值行解析与格式化）
        "ASL/Formats/KvLine.h"
        # 第 1038 批（标题大小写转换）
        "ASL/Text/TitleCase.h"
        # 第 1039 批（首字母缩写提取）
        "ASL/Text/AcronymFormat.h"
        # 第 1040 批（词序反转）
        "ASL/Text/ReverseWords.h"
        # 第 1041 批（括号配对检查）
        "ASL/Text/BracketBalance.h"
        # 第 1042 批（ROT13 变换）
        "ASL/Text/CaesarRot13.h"
        # 第 1043 批（唯一奇数次元素）
        "ASL/Algorithms/SingleNumber.h"
        # 第 1044 批（缺失整数查找）
        "ASL/Algorithms/AbsentValue.h"
        # 第 1045 批（重复值检测）
        "ASL/Algorithms/DuplicateDetect.h"
        # 第 1046 批（单次交易最大利润）
        "ASL/Algorithms/StockProfit.h"
        # 第 1047 批（局部峰值定位）
        "ASL/Algorithms/PeakElement.h"
        # 第 1048 批（URL 主机提取）
        "ASL/Net/UrlHostExtract.h"
        # 第 1049 批（Cache-Control 解析）
        "ASL/Net/HttpCacheControl.h"
        # 第 1050 批（Bearer 头部工具）
        "ASL/Net/HttpBearer.h"
        # 第 1051 批（X-Forwarded-For 提取）
        "ASL/Net/HttpForwardedFor.h"
        # 第 1052 批（主机名标签校验）
        "ASL/Net/HostLabelValidate.h"
        # 第 1053 批（Int32 数组小端编解码）
        "ASL/Serialization/IntArrayCodec.h"
        # 第 1054 批（十六进制整数文本）
        "ASL/Serialization/HexInt.h"
        # 第 1055 批（UTF-8 码点写入）
        "ASL/Serialization/Utf8CodePointWriter.h"
        # 第 1056 批（引号字符串列表）
        "ASL/Serialization/QuotedStringList.h"
        # 第 1057 批（表格转置）
        "ASL/Data/TableTranspose.h"
        # 第 1058 批（行掩码筛选）
        "ASL/Data/MaskRows.h"
        # 第 1059 批（数据集切分）
        "ASL/Data/DatasetSplit.h"
        # 第 1060 批（表格行去重）
        "ASL/Data/TableDedup.h"
        # 第 1061 批（整数范围压缩）
        "ASL/Collections/RangeCompressor.h"
        # 第 1062 批（固定范围桶计数）
        "ASL/Collections/BucketCounter.h"
        # 第 1063 批（定容整数栈）
        "ASL/Collections/BoundedStack.h"
        # 第 1064 批（整数键值索引）
        "ASL/Collections/IntValueIndex.h"
        # 第 1065 批（路径分段）
        "ASL/IO/PathSegments.h"
        # 第 1066 批（小写扩展名提取）
        "ASL/IO/FileExtensionLower.h"
        # 第 1067 批（行前缀添加）
        "ASL/IO/LinePrefix.h"
        # 第 1068 批（字节序名称工具）
        "ASL/Runtime/ByteOrderText.h"
        # 第 1069 批（哈希种子组合）
        "ASL/Runtime/StringHashCombine.h"
        # 第 1070 批（计数快照增量）
        "ASL/Diagnostics/CounterSnapshot.h"
        # 第 1071 批（标签过滤）
        "ASL/Diagnostics/TagFilter.h"
        # 第 1072 批（DJB2 哈希）
        "ASL/Cryptography/Djb2Hash.h"
        # 第 1073 批（Jenkins one-at-a-time 哈希）
        "ASL/Cryptography/JenkinsOneAtATime.h"
        # 第 1074 批（#line 指令格式化）
        "ASL/CodeDom/LineNumberDirective.h"
        # 第 1075 批（文件头注释格式化）
        "ASL/CodeDom/CommentHeaderFormat.h"
        # 第 1076 批（执行步数预算）
        "ASL/Scripting/ExecutionBudget.h"
        # 第 1077 批（CSV 分隔符检测）
        "ASL/Formats/CsvDelimiterDetect.h"
        # 第 1078 批（ASCII 大小写折叠）
        "ASL/Text/AsciiCaseFold.h"
        # 第 1079 批（多行文本块缩进）
        "ASL/Text/IndentBlock.h"
        # 第 1080 批（字节偏移到行列定位）
        "ASL/Text/LineColumnMap.h"
        # 第 1081 批（ASCII 标点剔除）
        "ASL/Text/PunctuationStrip.h"
        # 第 1082 批（游程长度编码）
        "ASL/Text/RunLengthEncode.h"
        # 第 1083 批（引号感知首次分割）
        "ASL/Text/QuoteAwareSplit.h"
        # 第 1084 批（下划线命名转驼峰命名）
        "ASL/Text/SnakeToCamel.h"
        # 第 1085 批（子序列匹配）
        "ASL/Text/SubsequenceMatch.h"
        # 第 1086 批（区间右旋）
        "ASL/Algorithms/RotateRight.h"
        # 第 1087 批（有序区间归并）
        "ASL/Algorithms/MergeSorted.h"
        # 第 1088 批（第 K 小元素）
        "ASL/Algorithms/KthSmallest.h"
        # 第 1089 批（最长连续等值段）
        "ASL/Algorithms/LongestRun.h"
        # 第 1090 批（等势组合位掩码递增）
        "ASL/Algorithms/CombinationNext.h"
        # 第 1091 批（前缀异或）
        "ASL/Algorithms/PrefixXor.h"
        # 第 1092 批（回文子串计数）
        "ASL/Algorithms/PalindromeCount.h"
        # 第 1093 批（位图空闲槽分配）
        "ASL/Collections/FreeSlotBitset.h"
        # 第 1094 批（轮询游标）
        "ASL/Collections/RoundRobinSelector.h"
        # 第 1095 批（滑动窗口最小值）
        "ASL/Collections/SlidingWindowMin.h"
        # 第 1096 批（相邻区间归并）
        "ASL/Collections/MergeAdjacentRanges.h"
        # 第 1097 批（优先级桶计数队列）
        "ASL/Collections/PriorityBucketQueue.h"
        # 第 1098 批（二维下标扁平化）
        "ASL/Collections/FlattenIndex.h"
        # 第 1099 批（Content-Type 头解析）
        "ASL/Net/ContentTypeParse.h"
        # 第 1100 批（URL 默认端口归一化）
        "ASL/Net/UrlPortNormalize.h"
        # 第 1101 批（IPv4 CIDR 匹配）
        "ASL/Net/Ipv4CidrMatch.h"
        # 第 1102 批（HTTP 请求行解析）
        "ASL/Net/HttpRequestLine.h"
        # 第 1103 批（Cookie 首对解析）
        "ASL/Net/CookieParse.h"
        # 第 1104 批（HTTP 状态码类别）
        "ASL/Net/HttpStatusClass.h"
        # 第 1105 批（ZigZag 有符号变长编码映射）
        "ASL/Serialization/ZigZagCodec.h"
        # 第 1106 批（单行十六进制转储）
        "ASL/Serialization/HexDumpLine.h"
        # 第 1107 批（单字节长度 TLV 编解码）
        "ASL/Serialization/TlvEncode.h"
        # 第 1108 批（CSV 字段转义）
        "ASL/Serialization/CsvFieldEscape.h"
        # 第 1109 批（无符号 LEB128 解码）
        "ASL/Serialization/VarintDecode.h"
        # 第 1110 批（定界行指定列提取）
        "ASL/Data/ColumnFilter.h"
        # 第 1111 批（等宽直方图分桶）
        "ASL/Data/HistogramBins.h"
        # 第 1112 批（众数统计）
        "ASL/Data/MostFrequent.h"
        # 第 1113 批（行掩码筛选）
        "ASL/Data/RowMaskApply.h"
        # 第 1114 批（表格最大列数检测）
        "ASL/Data/TableColumnCount.h"
        # 第 1115 批（路径层级深度）
        "ASL/IO/PathDepth.h"
        # 第 1116 批（父路径提取）
        "ASL/IO/ParentSegment.h"
        # 第 1117 批（换行风格归一化）
        "ASL/IO/LineEndingNormalize.h"
        # 第 1118 批（文件名主干提取）
        "ASL/IO/FileNameStem.h"
        # 第 1119 批（字节对齐向上取整）
        "ASL/IO/ByteSizeAlign.h"
        # 第 1120 批（令牌桶限流）
        "ASL/Runtime/TokenBucket.h"
        # 第 1121 批（单调序列 ID）
        "ASL/Runtime/SequenceId.h"
        # 第 1122 批（指数退避延时）
        "ASL/Runtime/BackoffDelay.h"
        # 第 1123 批（十六进制时间戳格式化）
        "ASL/Runtime/HexTimestamp.h"
        # 第 1124 批（周期日志采样）
        "ASL/Diagnostics/LogSampler.h"
        # 第 1125 批（无符号样本概要统计）
        "ASL/Diagnostics/MetricSummary.h"
        # 第 1126 批（链路追踪 ID 格式化）
        "ASL/Diagnostics/TraceIdFormat.h"
        # 第 1127 批（日志级别阈值判定）
        "ASL/Diagnostics/SeverityThreshold.h"
        # 第 1128 批（FNV-1a 32 位哈希）
        "ASL/Cryptography/Fnv1a32.h"
        # 第 1129 批（CRC-8/SMBus 校验）
        "ASL/Cryptography/Crc8.h"
        # 第 1130 批（32 位字异或折叠校验）
        "ASL/Cryptography/XorFold32.h"
        # 第 1131 批（循环密钥异或掩码）
        "ASL/Cryptography/XorMaskApply.h"
        # 第 1132 批（using 指令排序）
        "ASL/CodeDom/UsingDirectiveSort.h"
        # 第 1133 批（命名空间大括号深度）
        "ASL/CodeDom/NamespaceDepth.h"
        # 第 1134 批（C# 逐字字符串转义）
        "ASL/CodeDom/VerbatimStringEscape.h"
        # 第 1135 批（INI 节头解析）
        "ASL/Formats/IniSectionParse.h"
        # 第 1136 批（键值对行解析）
        "ASL/Formats/KeyEqualsValue.h"
        # 第 1137 批（脚本常量池去重注册）
        "ASL/Scripting/ScriptConstantPool.h"
        # 第 1138 批（ASCII 单词计数）
        "ASL/Text/AsciiWordCount.h"
        # 第 1139 批（连续空白折叠）
        "ASL/Text/CollapseWhitespace.h"
        # 第 1140 批（行顺序反转）
        "ASL/Text/LineReverse.h"
        # 第 1141 批（中间省略截断）
        "ASL/Text/EllipsisMiddle.h"
        # 第 1142 批（kebab-case 命名转换）
        "ASL/Text/KebabCase.h"
        # 第 1143 批（ASCII 大小写互换）
        "ASL/Text/SwapCase.h"
        # 第 1144 批（忽略大小写子串包含）
        "ASL/Text/ContainsIgnoreCase.h"
        # 第 1145 批（有序数组插入位置）
        "ASL/Algorithms/SortedInsertPosition.h"
        # 第 1146 批（最大子数组和）
        "ASL/Algorithms/MaxSubarraySum.h"
        # 第 1147 批（一次遍历极值）
        "ASL/Algorithms/MinMaxPair.h"
        # 第 1148 批（定长滑动窗口均值）
        "ASL/Algorithms/MovingAverage.h"
        # 第 1149 批（有序数组原地去重）
        "ASL/Algorithms/UniqueInPlace.h"
        # 第 1150 批（下一个字典序排列）
        "ASL/Algorithms/NextPermutation.h"
        # 第 1151 批（位图置位计数）
        "ASL/Collections/BitsetCount.h"
        # 第 1152 批（字节数组循环移位）
        "ASL/Collections/RingShiftBytes.h"
        # 第 1153 批（定长窗口区间划分）
        "ASL/Collections/WindowRanges.h"
        # 第 1154 批（连续递增分组计数）
        "ASL/Collections/ConsecutiveGroups.h"
        # 第 1155 批（偶奇稳定分区）
        "ASL/Collections/PartitionIndex.h"
        # 第 1156 批（字节频次直方图）
        "ASL/Collections/ByteHistogram.h"
        # 第 1157 批（查询串键存在检测）
        "ASL/Net/UrlQueryHasKey.h"
        # 第 1158 批（HTTP 版本解析）
        "ASL/Net/HttpVersionParse.h"
        # 第 1159 批（IPv6 方括号剥离）
        "ASL/Net/Ipv6BracketStrip.h"
        # 第 1160 批（主机端口拆分）
        "ASL/Net/HostPortSplit.h"
        # 第 1161 批（CSV 单行引号感知分割）
        "ASL/Serialization/CsvLineSplit.h"
        # 第 1162 批（16 位大端字节读写）
        "ASL/Serialization/UInt16BigEndian.h"
        # 第 1163 批（布尔文本解析）
        "ASL/Serialization/BoolTextParse.h"
        # 第 1164 批（16 位长度前缀字符串编解码）
        "ASL/Serialization/LengthPrefixedString.h"
        # 第 1165 批（矩阵行和）
        "ASL/Data/RowSum.h"
        # 第 1166 批（矩阵列均值）
        "ASL/Data/ColumnMean.h"
        # 第 1167 批（确定性 Fisher-Yates 洗牌）
        "ASL/Data/DeterministicShuffle.h"
        # 第 1168 批（路径扩展名提取）
        "ASL/IO/PathExtension.h"
        # 第 1169 批（去除末尾路径分隔符）
        "ASL/IO/StripTrailingSlash.h"
        # 第 1170 批（扩展名大小写不敏感匹配）
        "ASL/IO/FileExtIs.h"
        # 第 1171 批（绝对路径判定）
        "ASL/IO/PathIsAbsoluteLite.h"
        # 第 1172 批（点分版本号比较）
        "ASL/Runtime/VersionCompareLite.h"
        # 第 1173 批（毫秒时长文本格式化）
        "ASL/Runtime/FormatMillis.h"
        # 第 1174 批（闰年与月份天数）
        "ASL/Runtime/LeapYearCheck.h"
        # 第 1175 批（日志级别名称）
        "ASL/Diagnostics/LogLevelName.h"
        # 第 1176 批（有序样本百分位排名）
        "ASL/Diagnostics/PercentileRank.h"
        # 第 1177 批（计数速率换算）
        "ASL/Diagnostics/RateFromCounts.h"
        # 第 1178 批（Luhn 校验位验证）
        "ASL/Cryptography/LuhnCheck.h"
        # 第 1179 批（十六进制半字节解码）
        "ASL/Cryptography/HexNibbleDecode.h"
        # 第 1180 批（32 位雪崩混合函数）
        "ASL/Cryptography/Mix32.h"
        # 第 1181 批（CRC-16/CCITT-FALSE 校验）
        "ASL/Cryptography/Crc16.h"
        # 第 1182 批（源码花括号平衡校验）
        "ASL/CodeDom/BraceBalanceCheck.h"
        # 第 1183 批（C 标识符合法性校验）
        "ASL/CodeDom/IdentifierValidate.h"
        # 第 1184 批（.env 键值行解析）
        "ASL/Formats/EnvLineParse.h"
        # 第 1185 批（hosts 映射行解析）
        "ASL/Formats/HostsLineParse.h"
        # 第 1186 批（寄存器名格式化与解析）
        "ASL/Scripting/RegisterNameFormat.h"
        # 第 1187 批（整数字面量解析）
        "ASL/Scripting/IntLiteralParse.h"
        # 第 1202 批（前后缀剥离）
        "ASL/Text/StripAffix.h"
        # 第 1203 批（交替大小写转换）
        "ASL/Text/AlternatingCase.h"
        # 第 1204 批（左侧填充到指定宽度）
        "ASL/Text/PadLeft.h"
        # 第 1205 批（指定字符出现次数统计）
        "ASL/Text/CountChar.h"
        # 第 1206 批（反斜杠双写转义）
        "ASL/Text/EscapeBackslash.h"
        # 第 1207 批（最大公约数与最小公倍数）
        "ASL/Algorithms/GcdLcm.h"
        # 第 1208 批（整数幂与溢出检测）
        "ASL/Algorithms/IntPower.h"
        # 第 1209 批（前缀和构建与区间求和）
        "ASL/Algorithms/RangeSum.h"
        # 第 1210 批（试除法素性判定）
        "ASL/Algorithms/IsPrime.h"
        # 第 1211 批（位图区间置位/清零/计数）
        "ASL/Collections/BitsetRangeOps.h"
        # 第 1212 批（环形下标推进）
        "ASL/Collections/RingIndex.h"
        # 第 1213 批（二叉堆下沉与建堆）
        "ASL/Collections/BinaryHeapOps.h"
        # 第 1214 批（HTTP 头字段拆分）
        "ASL/Net/HttpFieldSplit.h"
        # 第 1215 批（URL 百分号解码）
        "ASL/Net/UrlPercentDecode.h"
        # 第 1216 批（32 位大端读写）
        "ASL/Serialization/UInt32BigEndian.h"
        # 第 1217 批（十六进制文本解码为字节）
        "ASL/Serialization/HexDecodeBytes.h"
        # 第 1218 批（矩阵行均值）
        "ASL/Data/RowMean.h"
        # 第 1219 批（矩阵列极值）
        "ASL/Data/ColumnMinMax.h"
        # 第 1220 批（路径分隔符归一化）
        "ASL/IO/PathNormalizeSlashes.h"
        # 第 1221 批（路径末段文件名提取）
        "ASL/IO/FileNameOnly.h"
        # 第 1222 批（时长文本解析为毫秒）
        "ASL/Runtime/DurationParseLite.h"
        # 第 1223 批（字节序翻转工具）
        "ASL/Runtime/ByteSwapLite.h"
        # 第 1224 批（日志级别名称解析）
        "ASL/Diagnostics/LogLevelParse.h"
        # 第 1225 批（计数器样本增量计算）
        "ASL/Diagnostics/MetricDelta.h"
        # 第 1226 批（整数位循环旋转）
        "ASL/Cryptography/RotateBits.h"
        # 第 1227 批（奇偶校验位计算）
        "ASL/Cryptography/ParityCheck.h"
        # 第 1228 批（剥离行尾注释）
        "ASL/CodeDom/StripLineComment.h"
        # 第 1229 批（驼峰转 snake_case）
        "ASL/CodeDom/CamelToSnake.h"
        # 第 1230 批（CSV 记录数统计）
        "ASL/Formats/CsvRecordCount.h"
        # 第 1231 批（SemVer 版本号递增）
        "ASL/Formats/SemverBump.h"
        # 第 1232 批（整数平方根）
        "ASL/Algorithms/IsqrtLite.h"
        # 第 1233 批（查表法位计数）
        "ASL/Algorithms/PopCountTable.h"
        # 第 1234 批（前导零与尾随零计数）
        "ASL/Algorithms/ClzCtzFast.h"
        # 第 1235 批（整数二进制对数）
        "ASL/Algorithms/Log2FloorFast.h"
        # 第 1236 批（批量整除取余）
        "ASL/Algorithms/DivModBatch.h"
        # 第 1237 批（小范围整数众数统计）
        "ASL/Algorithms/ModeCountFast.h"
        # 第 1238 批（分块矩阵转置）
        "ASL/Algorithms/MatrixTransposeBlocked.h"
        # 第 1239 批（快速倍增斐波那契）
        "ASL/Algorithms/FibonacciFast.h"
        # 第 1240 批（迭代扩展欧几里得求模逆）
        "ASL/Algorithms/ModInverseFast.h"
        # 第 1241 批（6k±1 轮式素数筛）
        "ASL/Algorithms/SieveWheelFast.h"
        # 第 1242 批（查表法 ASCII 小写转换）
        "ASL/Text/AsciiLowerTable.h"
        # 第 1243 批（空白掩码扫描）
        "ASL/Text/WhitespaceMaskScan.h"
        # 第 1244 批（查表法十六进制编码）
        "ASL/Text/HexEncodeTable.h"
        # 第 1245 批（两位十进制查表格式化）
        "ASL/Text/DecimalPairTable.h"
        # 第 1246 批（就地折叠连续空白）
        "ASL/Text/SpaceCollapseScan.h"
        # 第 1247 批（零拷贝分隔符切分）
        "ASL/Text/DelimiterScan.h"
        # 第 1248 批（换行风格与行数统计）
        "ASL/Text/NewlineCountScan.h"
        # 第 1249 批（小尺寸复制分派）
        "ASL/Buffers/CopySmallFast.h"
        # 第 1250 批（周期模式填充）
        "ASL/Buffers/FillPatternFast.h"
        # 第 1251 批（字节比较）
        "ASL/Buffers/CompareBytesFast.h"
        # 第 1252 批（多区间批量清零）
        "ASL/Buffers/ZeroRegionsFast.h"
        # 第 1253 批（字级批量位计数）
        "ASL/Collections/BitCountWordsFast.h"
        # 第 1254 批（字跳过式置位查找）
        "ASL/Collections/NextSetBitFast.h"
        # 第 1255 批（堆的挖洞式调整）
        "ASL/Collections/SiftHoleFast.h"
        # 第 1256 批（二分查找边界）
        "ASL/Collections/BinarySearchBounds.h"
        # 第 1257 批（二分定位插入排序）
        "ASL/Collections/InsertionSortLite.h"
        # 第 1258 批（小容量线性探测映射）
        "ASL/Collections/SmallMapLinear.h"
        # 第 1259 批（字宽 XOR 缓冲）
        "ASL/Cryptography/XorBytesFast.h"
        # 第 1260 批（CRC-32 拼接）
        "ASL/Cryptography/Crc32Combine.h"
        # 第 1261 批（常量时间比较）
        "ASL/Cryptography/CtCompareBytes.h"
        # 第 1262 批（常见 HTTP 头名识别）
        "ASL/Net/HeaderNameLookup.h"
        # 第 1263 批（HTTP 方法分类）
        "ASL/Net/HttpMethodClassify.h"
        # 第 1264 批（URL 方案与主机扫描）
        "ASL/Net/UrlSchemeScan.h"
        # 第 1265 批（UTF-8 序列长度判定）
        "ASL/Serialization/Utf8SequenceLength.h"
        # 第 1266 批（varint 编码长度查表）
        "ASL/Serialization/VarintSizeTable.h"
        # 第 1267 批（路径段扫描）
        "ASL/IO/PathSegmentScan.h"
        # 第 1268 批（扩展名分类）
        "ASL/IO/ExtensionLookup.h"
        # 第 1269 批（补偿求和）
        "ASL/Mathematics/KahanSum.h"
        # 第 1270 批（4 路展开点积）
        "ASL/Mathematics/DotProductFast.h"
        # 第 1271 批（行主序矩阵乘向量）
        "ASL/Mathematics/MatVecRowFast.h"
        # 第 1272 批（快速平方根）
        "ASL/Mathematics/SqrtApproxFast.h"
        # 第 1273 批（正弦/余弦查表）
        "ASL/Mathematics/SinCosTableLookup.h"
        # 第 1274 批（指数近似）
        "ASL/Mathematics/ExpApproxFast.h"
        # 第 1275 批（直方图分桶）
        "ASL/Diagnostics/HistogramBucketIndex.h"
        # 第 1276 批（指数加权移动平均）
        "ASL/Diagnostics/EwmaFast.h"
        # 第 1277 批（时钟节拍换算）
        "ASL/Runtime/ClockTickConvert.h"
        # 第 1278 批（字节序探测）
        "ASL/Runtime/ByteOrderDetect.h"
        # 第 1279 批（批量 varint 编解码）
        "ASL/Compression/VarintBulkEncode.h"
        # 第 1280 批（模前缀积）
        "ASL/Algorithms/PrefixProductMod.h"
        # 第 1281 批（数组旋转）
        "ASL/Algorithms/RotateArrayFast.h"
        # 第 1332 批（整数平方根与余数）
        "ASL/Algorithms/SqrtRemFast.h"
        # 第 1333 批（尾部连续 1 位）
        "ASL/Algorithms/TrailingOnesScan.h"
        # 第 1334 批（查表法位反转）
        "ASL/Algorithms/BitReverseTable.h"
        # 第 1335 批（宽中间量乘除）
        "ASL/Algorithms/MulDivWide.h"
        # 第 1336 批（饱和算术）
        "ASL/Algorithms/SaturatingMath.h"
        # 第 1337 批（稀疏表区间最值）
        "ASL/Algorithms/RangeMinQueryLite.h"
        # 第 1338 批（前缀/后缀极值）
        "ASL/Algorithms/PrefixMaxScan.h"
        # 第 1339 批（稳定二分区）
        "ASL/Algorithms/TwoPassPartition.h"
        # 第 1340 批（第 k 小元素）
        "ASL/Algorithms/NthElementLite.h"
        # 第 1341 批（游程计数）
        "ASL/Algorithms/RunLengthCountFast.h"
        # 第 1342 批（ASCII 数字解析）
        "ASL/Text/AsciiDigitTable.h"
        # 第 1343 批（字节频次直方图）
        "ASL/Text/CharFrequencyScan.h"
        # 第 1344 批（ASCII 单词边界）
        "ASL/Text/WordBoundaryScan.h"
        # 第 1345 批（行首偏移扫描）
        "ASL/Text/LineStartsScan.h"
        # 第 1346 批（引号与转义扫描）
        "ASL/Text/QuoteScanFast.h"
        # 第 1347 批（公共前缀）
        "ASL/Text/CommonPrefixScan.h"
        # 第 1348 批（公共后缀）
        "ASL/Text/SuffixMatchScan.h"
        # 第 1349 批（批量字节序交换）
        "ASL/Buffers/ByteSwapBlocks.h"
        # 第 1350 批（位展开为字节）
        "ASL/Buffers/ExpandBitsFast.h"
        # 第 1351 批（位打包）
        "ASL/Buffers/PackBitsFast.h"
        # 第 1352 批（字节块循环移位）
        "ASL/Buffers/MemRotateBlocks.h"
        # 第 1353 批（位图集合运算）
        "ASL/Collections/BitSetUnionFast.h"
        # 第 1354 批（位图秩/选择）
        "ASL/Collections/RankIndexFast.h"
        # 第 1355 批（堆替换根）
        "ASL/Collections/HeapPushPopFast.h"
        # 第 1356 批（相邻去重）
        "ASL/Collections/DedupAdjacentFast.h"
        # 第 1357 批（差分数组区间累加）
        "ASL/Collections/RangeAccumulateFast.h"
        # 第 1358 批（环形缓冲跨度）
        "ASL/Collections/CircularShiftLite.h"
        # 第 1359 批（FNV-1a 64 位哈希）
        "ASL/Cryptography/Fnv1a64Fast.h"
        # 第 1360 批（64 位雪崩混合）
        "ASL/Cryptography/Mix64.h"
        # 第 1361 批（CRC-16/CCITT-FALSE）
        "ASL/Cryptography/Crc16CcittFast.h"
        # 第 1362 批（CRC-8 查表）
        "ASL/Cryptography/Crc8TableFast.h"
        # 第 1363 批（HTTP 日期解析）
        "ASL/Net/HttpDateParseFast.h"
        # 第 1364 批（查询串键值定位）
        "ASL/Net/QueryKeyScan.h"
        # 第 1365 批（Host 头拆分）
        "ASL/Net/HostHeaderScan.h"
        # 第 1366 批（状态行拆分）
        "ASL/Net/StatusLineSplit.h"
        # 第 1367 批（zigzag varint）
        "ASL/Serialization/VarintZigZagFast.h"
        # 第 1368 批（十六进制解析）
        "ASL/Serialization/HexParseFast.h"
        # 第 1369 批（UTF-8 编解码）
        "ASL/Serialization/Utf8EncodeTable.h"
        # 第 1370 批（Base64 字符判定）
        "ASL/Serialization/Base64DecodeTable.h"
        # 第 1371 批（路径比较）
        "ASL/IO/PathCompareFast.h"
        # 第 1372 批（文件名哈希）
        "ASL/IO/FileNameHashFast.h"
        # 第 1373 批（Horner 多项式）
        "ASL/Mathematics/PolyEvalFast.h"
        # 第 1374 批（矩阵行/列极值）
        "ASL/Mathematics/MatrixRowMaxFast.h"
        # 第 1375 批（向量归一化）
        "ASL/Mathematics/NormalizeVectorFast.h"
        # 第 1376 批（批量夹紧）
        "ASL/Mathematics/ClampArrayFast.h"
        # 第 1377 批（等间隔抽样）
        "ASL/Diagnostics/SampleDownFast.h"
        # 第 1378 批（有序样本分位）
        "ASL/Diagnostics/PercentileFromSorted.h"
        # 第 1379 批（整数 ID 哈希）
        "ASL/Runtime/IdHashFast.h"
        # 第 1380 批（差值 zigzag 批量）
        "ASL/Compression/DeltaZigZagBulk.h"
        # 第 1381 批（滑动窗口最大值）
        "ASL/Algorithms/SlidingMaxDeque.h"
        # 第 1382 批（JSON Feed）
        "ASL/Formats/JsonFeed.h"
        # 第 1383 批（DASH MPD）
        "ASL/Formats/DashManifest.h"
        # 第 1384 批（go.mod）
        "ASL/Formats/GoModFile.h"
        # 第 1385 批（Gradle 依赖）
        "ASL/Formats/GradleDependencies.h"
        # 第 1386 批（Bazel BUILD）
        "ASL/Formats/BazelBuildFile.h"
        # 第 1387 批（ninja 构建）
        "ASL/Formats/NinjaBuildFile.h"
        # 第 1388 批（meson.build）
        "ASL/Formats/MesonBuildFile.h"
        # 第 1389 批（.htaccess）
        "ASL/Formats/HtaccessRules.h"
        # 第 1390 批（security.txt）
        "ASL/Formats/SecurityTxt.h"
        # 第 1391 批（SPF 记录）
        "ASL/Formats/SpfRecord.h"
        # 第 1392 批（DMARC 记录）
        "ASL/Formats/DmarcRecord.h"
        # 第 1393 批（tel URI）
        "ASL/Formats/TelUri.h"
        # 第 1394 批（geo URI）
        "ASL/Formats/GeoUri.h"
        # 第 1395 批（magnet 链接）
        "ASL/Formats/MagnetLink.h"
        # 第 1396 批（data URI）
        "ASL/Formats/DataUri.h"
        # 第 1397 批（JWT 声明）
        "ASL/Formats/JwtClaims.h"
        # 第 1398 批（front matter）
        "ASL/Formats/YamlFrontMatter.h"
        # 第 1399 批（LaTeX 命令）
        "ASL/Formats/LatexCommand.h"
        # 第 1400 批（SQL 迁移文件名）
        "ASL/Formats/SqlMigrationName.h"
        # 第 1401 批（Keep a Changelog）
        "ASL/Formats/KeepChangelog.h"
        # 第 1402 批（约定式提交）
        "ASL/Formats/ConventionalCommit.h"
        # 第 1403 批（cron 表达式）
        "ASL/Formats/CronNextRun.h"
        # 第 1404 批（ISO 8601 持续期）
        "ASL/Formats/Iso8601Period.h"
        # 第 1405 批（RFC 3339 时间）
        "ASL/Formats/Rfc3339Time.h"
        # 第 1406 批（SMPTE 时间码）
        "ASL/Formats/SmpteTimecode.h"
        # 第 1407 批（MIDI 速度事件）
        "ASL/Formats/MidiTempo.h"
        # 第 1408 批（SBV 字幕）
        "ASL/Formats/SbvSubtitles.h"
        # 第 1409 批（APNG 块）
        "ASL/Formats/ApngChunks.h"
        # 第 1410 批（AV1 OBU）
        "ASL/Formats/Av1Sequence.h"
        # 第 1411 批（VP9 帧头）
        "ASL/Formats/Vp9Frame.h"
        # 第 1412 批（H.264 NAL）
        "ASL/Formats/H264Nal.h"
        # 第 1413 批（EBML vint）
        "ASL/Formats/MatroskaVint.h"
        # 第 1414 批（IFF 块）
        "ASL/Formats/IffChunk.h"
        # 第 1415 批（CAF 头）
        "ASL/Formats/CafChunk.h"
        # 第 1416 批（Ogg Vorbis）
        "ASL/Formats/OggVorbis.h"
        # 第 1417 批（FLAC 帧头）
        "ASL/Formats/FlacFrame.h"
        # 第 1418 批（OpenSSH 公钥）
        "ASL/Formats/SshPublicKey.h"
        # 第 1419 批（PGP armor）
        "ASL/Formats/PgpArmor.h"
        # 第 1420 批（OID 表）
        "ASL/Formats/OidRegistry.h"
        # 第 1421 批（CSV 列类型）
        "ASL/Formats/CsvColumnType.h"
        # 第 1422 批（Markdown 表格）
        "ASL/Formats/MarkdownTable.h"
        # 第 1423 批（Markdown 任务列表）
        "ASL/Formats/MarkdownTaskList.h"
        # 第 1424 批（Markdown 标题树）
        "ASL/Formats/MarkdownHeadingTree.h"
        # 第 1425 批（Markdown 引用链接）
        "ASL/Formats/MarkdownLinkRef.h"
        # 第 1426 批（Markdown 围栏代码）
        "ASL/Formats/MarkdownCodeFence.h"
        # 第 1427 批（Markdown 脚注）
        "ASL/Formats/MarkdownFootnote.h"
        # 第 1428 批（Markdown 引用块）
        "ASL/Formats/MarkdownBlockQuote.h"
        # 第 1429 批（Web App Manifest）
        "ASL/Formats/WebAppManifest.h"
        # 第 1430 批（nuspec 清单）
        "ASL/Formats/NuspecManifest.h"
        # 第 1431 批（CBOR 诊断记法）
        "ASL/Formats/CborDiagnostic.h"
        # 第 1432 批（四路展开求和）
        "ASL/Algorithms/SumUInt64Fast.h"
        # 第 1433 批（成对扫描极值）
        "ASL/Algorithms/MinMaxPairScan.h"
        # 第 1434 批（无分支条件计数）
        "ASL/Algorithms/CountLessThanFast.h"
        # 第 1435 批（无分支二分下界）
        "ASL/Algorithms/LowerBoundBranchless.h"
        # 第 1436 批（无分支二分上界）
        "ASL/Algorithms/UpperBoundBranchless.h"
        # 第 1437 批（三路二分查找）
        "ASL/Algorithms/BinarySearchFast.h"
        # 第 1438 批（允许重叠块拷贝）
        "ASL/Algorithms/CopyOverlapFast.h"
        # 第 1439 批（字典序块比较）
        "ASL/Algorithms/CompareBlocksFast.h"
        # 第 1440 批（定长块混合哈希）
        "ASL/Algorithms/HashBlocksFast.h"
        # 第 1441 批（按块异或折叠）
        "ASL/Algorithms/XorBlocksFast.h"
        # 第 1442 批（逐块加减饱和）
        "ASL/Algorithms/AddBlocksFast.h"
        # 第 1443 批（乘加与缩放）
        "ASL/Algorithms/MulAddBlocksFast.h"
        # 第 1444 批（平方和与内积）
        "ASL/Algorithms/SumSquaresFast.h"
        # 第 1445 批（一趟扫描方差）
        "ASL/Algorithms/VarianceOnePassFast.h"
        # 第 1446 批（互相关与最佳滞后）
        "ASL/Algorithms/CrossCorrelationFast.h"
        # 第 1447 批（滑动窗口和）
        "ASL/Algorithms/MovingSumFast.h"
        # 第 1448 批（整数滑动平均）
        "ASL/Algorithms/MovingAverageFixed.h"
        # 第 1449 批（异或前缀和）
        "ASL/Algorithms/PrefixXorScan.h"
        # 第 1450 批（后缀和与后缀极值）
        "ASL/Algorithms/SuffixSumScan.h"
        # 第 1451 批（最小值下标）
        "ASL/Algorithms/ArgMinScan.h"
        # 第 1452 批（最大值下标）
        "ASL/Algorithms/ArgMaxScan.h"
        # 第 1453 批（前K大有界收集）
        "ASL/Algorithms/TopKSelect.h"
        # 第 1454 批（中位数的中位数选主元）
        "ASL/Algorithms/MedianOfMediansLite.h"
        # 第 1455 批（三路划分快速选择）
        "ASL/Algorithms/QuickSelectLite.h"
        # 第 1456 批（小数组插入排序）
        "ASL/Algorithms/InsertionSortSmall.h"
        # 第 1457 批（希尔排序增量）
        "ASL/Algorithms/ShellSortGaps.h"
        # 第 1458 批（梳排序）
        "ASL/Algorithms/CombSortLite.h"
        # 第 1459 批（二分插入排序）
        "ASL/Algorithms/BinaryInsertionSort.h"
        # 第 1460 批（原地归并有序段）
        "ASL/Algorithms/MergeSortedInPlace.h"
        # 第 1461 批（字节计数排序）
        "ASL/Algorithms/CountingSortBytes.h"
        # 第 1462 批（基256基数排序）
        "ASL/Algorithms/RadixSortU32Lite.h"
        # 第 1463 批（分桶直方图）
        "ASL/Algorithms/BucketHistogram.h"
        # 第 1464 批（稳定划分）
        "ASL/Algorithms/StablePartitionLite.h"
        # 第 1465 批（三路就地划分）
        "ASL/Algorithms/ThreeWayPartition.h"
        # 第 1466 批（三值数组分组）
        "ASL/Algorithms/DutchFlagSort.h"
        # 第 1467 批（大顶堆建堆与出入堆）
        "ASL/Algorithms/HeapifyFast.h"
        # 第 1468 批（区间内堆下沉）
        "ASL/Algorithms/SiftDownRange.h"
        # 第 1469 批（定长堆选第K小）
        "ASL/Algorithms/KthSmallestHeap.h"
        # 第 1470 批（原地翻转单词）
        "ASL/Text/ReverseWordsFast.h"
        # 第 1471 批（空白裁剪边界）
        "ASL/Text/TrimWhitespaceFast.h"
        # 第 1472 批（制表符展开）
        "ASL/Text/TabExpandFast.h"
        # 第 1473 批（转义需求统计）
        "ASL/Text/EscapeCountFast.h"
        # 第 1474 批（UTF-8合法性校验）
        "ASL/Text/Utf8ValidateFast.h"
        # 第 1475 批（UTF-8码点计数）
        "ASL/Text/Utf8LengthFast.h"
        # 第 1476 批（批量最大公约数）
        "ASL/Algorithms/GcdBulkFast.h"
        # 第 1477 批（稀疏数组下标收集）
        "ASL/Algorithms/SparseIndexOfFast.h"
        # 第 1478 批（浮点ULP距离）
        "ASL/Algorithms/FloatUlpCompare.h"
        # 第 1479 批（括号深度与配对）
        "ASL/Text/BracketDepthScan.h"
        # 第 1480 批（缩进宽度分析）
        "ASL/Text/IndentProfileScan.h"
        # 第 1481 批（忽略大小写文本哈希）
        "ASL/Text/CaseFoldHashFast.h"
        # 第 1482 批（极简CSS规则扫描）
        "ASL/Formats/CssStylesheetMini.h"
        # 第 1483 批（iCalendar重复规则）
        "ASL/Formats/IcalendarRrule.h"
        # 第 1484 批（vCard联系卡片）
        "ASL/Formats/VcardContact.h"
        # 第 1485 批（ASS字幕）
        "ASL/Formats/AssSubtitles.h"
        # 第 1486 批（WebVTT字幕）
        "ASL/Formats/WebvttSubtitles.h"
        # 第 1487 批（M3U播放列表）
        "ASL/Formats/PlaylistM3u.h"
        # 第 1488 批（PLS播放列表）
        "ASL/Formats/PlsPlaylist.h"
        # 第 1489 批（ASX播放列表）
        "ASL/Formats/AsxPlaylist.h"
        # 第 1490 批（RSS与Atom订阅源）
        "ASL/Formats/RssAtomFeed.h"
        # 第 1491 批（OPML大纲）
        "ASL/Formats/OpmlOutline.h"
        # 第 1492 批（humans.txt）
        "ASL/Formats/HumansTxt.h"
        # 第 1493 批（ads.txt记录）
        "ASL/Formats/AdsTxt.h"
        # 第 1494 批（Netscape cookie文件）
        "ASL/Formats/NetscapeCookies.h"
        # 第 1495 批（WARC记录头）
        "ASL/Formats/WarcRecord.h"
        # 第 1496 批（HAR归档）
        "ASL/Formats/HarArchive.h"
        # 第 1497 批（HLS媒体播放列表）
        "ASL/Formats/HlsPlaylist.h"
        # 第 1498 批（Open Graph元标签）
        "ASL/Formats/OpenGraphTags.h"
        # 第 1499 批（ID3v2标签头）
        "ASL/Formats/Id3v2Tag.h"
        # 第 1500 批（Vorbis注释块）
        "ASL/Formats/VorbisComment.h"
        # 第 1501 批（glTF资产摘要）
        "ASL/Formats/GltfJson.h"
        # 第 1502 批（COLLADA场景）
        "ASL/Formats/ColladaXml.h"
        # 第 1503 批（X3D场景）
        "ASL/Formats/X3dScene.h"
        # 第 1504 批（pcap文件头）
        "ASL/Formats/PcapGlobalHeader.h"
        # 第 1505 批（pcapng块）
        "ASL/Formats/PcapngBlock.h"
        # 第 1506 批（ELF文件头）
        "ASL/Formats/ElfHeader.h"
        # 第 1507 批（Mach-O文件头）
        "ASL/Formats/MachOHeader.h"
        # 第 1508 批（tar文件头）
        "ASL/Formats/TarHeader.h"
        # 第 1509 批（cpio条目）
        "ASL/Formats/CpioArchive.h"
        # 第 1510 批（ZIP扩展字段）
        "ASL/Formats/Zip64Extra.h"
        # 第 1511 批（gzip成员头）
        "ASL/Formats/GzipHeader.h"
        # 第 1512 批（xz流头与尾）
        "ASL/Formats/XzHeader.h"
        # 第 1513 批（Zstandard帧头）
        "ASL/Formats/ZstdFrameHeader.h"
        # 第 1514 批（LZ4帧头）
        "ASL/Formats/Lz4FrameHeader.h"
        # 第 1515 批（Brotli流识别）
        "ASL/Formats/BrotliStreamHeader.h"
        # 第 1516 批（ISOBMFF盒）
        "ASL/Formats/IsoBmffBox.h"
        # 第 1517 批（RIFF块）
        "ASL/Formats/WavRiffChunk.h"
        # 第 1518 批（AIFF块）
        "ASL/Formats/AiffChunk.h"
        # 第 1519 批（au音频头）
        "ASL/Formats/AuHeader.h"
        # 第 1520 批（SMF头与音轨）
        "ASL/Formats/MidiFileHeader.h"
        # 第 1521 批（MOD模块头）
        "ASL/Formats/ModTrackerHeader.h"
        # 第 1522 批（FLAC元数据块）
        "ASL/Formats/FlacMetadataBlock.h"
        # 第 1523 批（DICOM头与元素）
        "ASL/Formats/DicomHeader.h"
        # 第 1524 批（PNM文件头）
        "ASL/Formats/PnmHeader.h"
        # 第 1525 批（BMP文件头）
        "ASL/Formats/BmpHeader.h"
        # 第 1526 批（TGA文件头）
        "ASL/Formats/TgaHeader.h"
        # 第 1527 批（ICO目录）
        "ASL/Formats/IcoHeader.h"
        # 第 1528 批（WebP容器块）
        "ASL/Formats/WebpChunk.h"
        # 第 1529 批（JPEG段）
        "ASL/Formats/JpegSegment.h"
        # 第 1530 批（GIF文件头）
        "ASL/Formats/GifHeader.h"
        # 第 1531 批（properties属性文件）
        "ASL/Formats/PropertiesFile.h"
        # 第 1532 批（单峰序列三分搜索）
        "ASL/Algorithms/TernarySearchLite.h"
        # 第 1533 批（插值查找）
        "ASL/Algorithms/InterpolationSearchLite.h"
        # 第 1534 批（指数查找）
        "ASL/Algorithms/ExponentialSearchFast.h"
        # 第 1535 批（斐波那契查找）
        "ASL/Algorithms/FibonacciSearchLite.h"
        # 第 1536 批（跳跃查找）
        "ASL/Algorithms/JumpSearchLite.h"
        # 第 1537 批（哨兵线性查找）
        "ASL/Algorithms/SentinelLinearSearch.h"
        # 第 1538 批（并查集）
        "ASL/Algorithms/UnionFindFast.h"
        # 第 1539 批（树状数组）
        "ASL/Algorithms/FenwickTreeLite.h"
        # 第 1540 批（区间最小值线段树）
        "ASL/Algorithms/SegmentTreeLite.h"
        # 第 1541 批（单调队列滑动最值）
        "ASL/Algorithms/MinQueueFast.h"
        # 第 1542 批（WavPack块头）
        "ASL/Formats/WavPackHeader.h"
        # 第 1543 批（Monkey音频头）
        "ASL/Formats/MonkeyAudioHeader.h"
        # 第 1544 批（S3M模块头）
        "ASL/Formats/S3mModule.h"
        # 第 1545 批（XM模块头）
        "ASL/Formats/XmModule.h"
        # 第 1546 批（JSON-LD条目）
        "ASL/Formats/JsonLdItem.h"
        # 第 1547 批（微数据条目）
        "ASL/Formats/MicrodataItem.h"
        # 第 1548 批（SubRip时间轴）
        "ASL/Formats/SrtTimes.h"
        # 第 1549 批（YAML扁平扫描）
        "ASL/Formats/YamlDump.h"
        # 第 1550 批（TOML表与键值）
        "ASL/Formats/TomlTable.h"
        # 第 1551 批（ID3v1尾部标签）
        "ASL/Formats/Id3v1Tag.h"
        # 第 1552 批（批量绝对值）
        "ASL/Algorithms/AbsArrayFast.h"
        # 第 1553 批（批量取负）
        "ASL/Algorithms/NegateArrayFast.h"
        # 第 1554 批（符号掩码）
        "ASL/Algorithms/SignMaskBuild.h"
        # 第 1555 批（符号变化计数）
        "ASL/Algorithms/CountSignChanges.h"
        # 第 1556 批（符号位打包）
        "ASL/Algorithms/CompressSignsFast.h"
        # 第 1557 批（半字节打包）
        "ASL/Algorithms/NibblePackFast.h"
        # 第 1558 批（半字节解包）
        "ASL/Algorithms/NibbleUnpackFast.h"
        # 第 1559 批（位交错）
        "ASL/Algorithms/BitInterleaveFast.h"
        # 第 1560 批（位解交错）
        "ASL/Algorithms/BitDeinterleaveFast.h"
        # 第 1561 批（Morton编码）
        "ASL/Algorithms/MortonEncodeFast.h"
        # 第 1562 批（Morton解码）
        "ASL/Algorithms/MortonDecodeFast.h"
        # 第 1563 批（格雷码编码）
        "ASL/Algorithms/GrayEncodeFast.h"
        # 第 1564 批（格雷码解码）
        "ASL/Algorithms/GrayDecodeFast.h"
        # 第 1565 批（批量循环移位）
        "ASL/Algorithms/BitRotateBlocks.h"
        # 第 1566 批（奇偶位折叠）
        "ASL/Algorithms/ParityFoldFast.h"
        # 第 1567 批（xorshift随机数）
        "ASL/Algorithms/XorShiftFast.h"
        # 第 1568 批（PCG32随机数）
        "ASL/Algorithms/PcgNextFast.h"
        # 第 1569 批（xoshiro128随机数）
        "ASL/Algorithms/XoshiroNextFast.h"
        # 第 1570 批（Murmur3终结混合）
        "ASL/Algorithms/Murmur3MixFast.h"
        # 第 1571 批（SipHash轮函数）
        "ASL/Algorithms/SipRoundFast.h"
        # 第 1572 批（滚动哈希）
        "ASL/Algorithms/RollingHashFast.h"
        # 第 1573 批（Zobrist哈希）
        "ASL/Algorithms/ZobristHashFast.h"
        # 第 1574 批（平方差之和）
        "ASL/Algorithms/SumOfSquaresDiff.h"
        # 第 1575 批（绝对差均值）
        "ASL/Algorithms/MeanAbsoluteDiff.h"
        # 第 1576 批（均方根）
        "ASL/Algorithms/RmsFast.h"
        # 第 1577 批（峰值检测）
        "ASL/Algorithms/PeakDetectFast.h"
        # 第 1578 批（过零计数）
        "ASL/Algorithms/ZeroCrossingCount.h"
        # 第 1579 批（包络跟随）
        "ASL/Algorithms/EnvelopeFollowFast.h"
        # 第 1580 批（量化取整）
        "ASL/Algorithms/QuantizeFast.h"
        # 第 1581 批（线性转分贝）
        "ASL/Algorithms/LinearToDbFast.h"
        # 第 1582 批（立体声混音）
        "ASL/Algorithms/StereoMixFast.h"
        # 第 1583 批（淡入淡出增益）
        "ASL/Algorithms/FadeGainFast.h"
        # 第 1584 批（矩阵迹）
        "ASL/Algorithms/MatrixTraceFast.h"
        # 第 1585 批（矩阵加法）
        "ASL/Algorithms/MatrixAddFast.h"
        # 第 1586 批（矩阵数乘）
        "ASL/Algorithms/MatrixScaleFast.h"
        # 第 1587 批（矩阵行和）
        "ASL/Algorithms/MatrixRowSumFast.h"
        # 第 1588 批（矩阵列和）
        "ASL/Algorithms/MatrixColSumFast.h"
        # 第 1589 批（矩阵范数）
        "ASL/Algorithms/MatrixNormFast.h"
        # 第 1590 批（方阵原地转置）
        "ASL/Algorithms/MatrixTransposeInPlace.h"
        # 第 1591 批（平方距离）
        "ASL/Algorithms/DistanceSqFast.h"
        # 第 1592 批（包围盒扫描）
        "ASL/Algorithms/BoundingBoxScan.h"
        # 第 1593 批（三角形面积）
        "ASL/Algorithms/TriangleAreaFast.h"
        # 第 1594 批（点到直线距离）
        "ASL/Algorithms/PerpendicularDistance.h"
        # 第 1595 批（贝塞尔求值）
        "ASL/Algorithms/BezierEvalFast.h"
        # 第 1596 批（批量线性插值）
        "ASL/Algorithms/LerpBlocks.h"
        # 第 1597 批（批量平滑阶跃）
        "ASL/Algorithms/SmoothstepBlocks.h"
        # 第 1598 批（缓动函数）
        "ASL/Algorithms/EaseInOutFast.h"
        # 第 1599 批（词数统计）
        "ASL/Text/WordCountFast.h"
        # 第 1600 批（句子切分）
        "ASL/Text/SentenceSplitFast.h"
        # 第 1601 批（十六进制转储）
        "ASL/Text/HexDumpTextFast.h"
        # 第 1602 批（MPEG音频帧头）
        "ASL/Formats/MpegAudioFrame.h"
        # 第 1603 批（Ogg Opus头）
        "ASL/Formats/OpusHead.h"
        # 第 1604 批（Speex头）
        "ASL/Formats/SpeexHeader.h"
        # 第 1605 批（AMR头）
        "ASL/Formats/AmrHeader.h"
        # 第 1606 批（VOC头）
        "ASL/Formats/VocHeader.h"
        # 第 1607 批（SGI图像头）
        "ASL/Formats/SgiImage.h"
        # 第 1608 批（XBM图像）
        "ASL/Formats/XbmImage.h"
        # 第 1609 批（Radiance HDR头）
        "ASL/Formats/RadianceHdr.h"
        # 第 1610 批（farbfeld图像头）
        "ASL/Formats/FarbfeldImage.h"
        # 第 1611 批（DPX头）
        "ASL/Formats/DpxHeader.h"
        # 第 1612 批（OpenEXR头）
        "ASL/Formats/OpenExrHeader.h"
        # 第 1613 批（JBIG2文件头）
        "ASL/Formats/Jbig2Header.h"
        # 第 1614 批（JPEG2000码流头）
        "ASL/Formats/Jp2Codestream.h"
        # 第 1615 批（AVI RIFF头）
        "ASL/Formats/AviHeader.h"
        # 第 1616 批（Ogg页头）
        "ASL/Formats/OgvPage.h"
        # 第 1617 批（TTML字幕）
        "ASL/Formats/TtmlSubtitles.h"
        # 第 1618 批（MusicXML乐谱）
        "ASL/Formats/MusicXmlScore.h"
        # 第 1619 批（ABC记谱）
        "ASL/Formats/AbcNotation.h"
        # 第 1620 批（ChordPro谱）
        "ASL/Formats/ChordProFile.h"
        # 第 1621 批（TCX训练数据）
        "ASL/Formats/TcxActivity.h"
        # 第 1622 批（FIT文件头）
        "ASL/Formats/FitFile.h"
        # 第 1623 批（MARC21记录）
        "ASL/Formats/MarcRecord.h"
        # 第 1624 批（MODS元数据）
        "ASL/Formats/ModsXml.h"
        # 第 1625 批（都柏林核心元数据）
        "ASL/Formats/DublinCoreXml.h"
        # 第 1626 批（RIS引文）
        "ASL/Formats/RisCitation.h"
        # 第 1627 批（EndNote引文）
        "ASL/Formats/EndNoteEnw.h"
        # 第 1628 批（CSL-JSON引文）
        "ASL/Formats/CslJson.h"
        # 第 1629 批（ComicInfo元数据）
        "ASL/Formats/ComicInfoXml.h"
        # 第 1630 批（multipart表单体）
        "ASL/Formats/MultipartFormData.h"
        # 第 1631 批（RFC2047编码词）
        "ASL/Formats/MimeEncodedWord.h"
        # 第 1632 批（Set-Cookie头）
        "ASL/Formats/SetCookieHeader.h"
        # 第 1633 批（WWW-Authenticate头）
        "ASL/Formats/WwwAuthenticateHeader.h"
        # 第 1634 批（Link头）
        "ASL/Formats/LinkHeader.h"
        # 第 1635 批（Accept头）
        "ASL/Formats/AcceptHeader.h"
        # 第 1636 批（User-Agent解析）
        "ASL/Formats/UserAgentParse.h"
        # 第 1637 批（CIDR网段）
        "ASL/Formats/CidrRange.h"
        # 第 1638 批（NanoID生成）
        "ASL/Formats/NanoidGen.h"
        # 第 1639 批（ULID生成）
        "ASL/Formats/UlidGen.h"
        # 第 1640 批（KSUID解析）
        "ASL/Formats/KsuidParse.h"
        # 第 1641 批（Bech32地址）
        "ASL/Formats/Bech32Address.h"
        # 第 1642 批（以太坊地址）
        "ASL/Formats/EthereumAddress.h"
        # 第 1643 批（Tor洋葱地址）
        "ASL/Formats/TorOnionAddress.h"
        # 第 1644 批（ed2k链接）
        "ASL/Formats/Ed2kLink.h"
        # 第 1645 批（Gopher URL）
        "ASL/Formats/GopherUrl.h"
        # 第 1646 批（XMPP JID）
        "ASL/Formats/XmppJid.h"
        # 第 1647 批（LDAP DN）
        "ASL/Formats/LdapDn.h"
        # 第 1648 批（SPDX许可证）
        "ASL/Formats/SpdxLicense.h"
        # 第 1649 批（CycloneDX清单）
        "ASL/Formats/CycloneDxJson.h"
        # 第 1650 批（PURL包地址）
        "ASL/Formats/PurlSpec.h"
        # 第 1651 批（CPE名称）
        "ASL/Formats/CpeName.h"
        # 第 1652 批（汉明距离）
        "ASL/Algorithms/HammingDistanceFast.h"
        # 第 1653 批（位反转）
        "ASL/Algorithms/ReverseBitsFast.h"
        # 第 1654 批（批量字节序翻转）
        "ASL/Algorithms/SwapEndianBlocks.h"
        # 第 1655 批（位扩散）
        "ASL/Algorithms/BitSpreadFast.h"
        # 第 1656 批（位收集）
        "ASL/Algorithms/BitGatherFast.h"
        # 第 1657 批（2的幂取整）
        "ASL/Algorithms/NextPowerOfTwoFast.h"
        # 第 1658 批（向上对齐）
        "ASL/Algorithms/AlignUpFast.h"
        # 第 1659 批（向下对齐）
        "ASL/Algorithms/AlignDownFast.h"
        # 第 1660 批（2的幂取模）
        "ASL/Algorithms/ModPow2Fast.h"
        # 第 1661 批（定点乘右移）
        "ASL/Algorithms/MulShiftFast.h"
        # 第 1662 批（定点乘法）
        "ASL/Algorithms/FixedPointMulFast.h"
        # 第 1663 批（BCD编码）
        "ASL/Algorithms/BcdEncodeFast.h"
        # 第 1664 批（BCD解码）
        "ASL/Algorithms/BcdDecodeFast.h"
        # 第 1665 批（Fletcher16校验）
        "ASL/Algorithms/Fletcher16Fast.h"
        # 第 1666 批（Fletcher32校验）
        "ASL/Algorithms/Fletcher32Fast.h"
        # 第 1667 批（Adler32组合）
        "ASL/Algorithms/Adler32CombineFast.h"
        # 第 1668 批（异或校验）
        "ASL/Algorithms/XorChecksumFast.h"
        # 第 1669 批（半字节交换）
        "ASL/Algorithms/SwapNibblesFast.h"
        # 第 1670 批（位平面抽取）
        "ASL/Algorithms/BitPlaneExtract.h"
        # 第 1671 批（位平面写入）
        "ASL/Algorithms/BitPlaneInsert.h"
        # 第 1672 批（RGB565转888）
        "ASL/Algorithms/Rgb565ToRgb888.h"
        # 第 1673 批（RGB888转565）
        "ASL/Algorithms/Rgb888ToRgb565.h"
        # 第 1674 批（预乘Alpha）
        "ASL/Algorithms/RgbaPremultiplyFast.h"
        # 第 1675 批（Alpha混合）
        "ASL/Algorithms/AlphaBlendFast.h"
        # 第 1676 批（YUV转RGB）
        "ASL/Algorithms/YuvToRgbFast.h"
        # 第 1677 批（RGB转YUV）
        "ASL/Algorithms/RgbToYuvFast.h"
        # 第 1678 批（亮度计算）
        "ASL/Algorithms/LumaFast.h"
        # 第 1679 批（对比度拉伸）
        "ASL/Algorithms/ContrastStretch.h"
        # 第 1680 批（阈值二值化）
        "ASL/Algorithms/ThresholdFast.h"
        # 第 1681 批（直方图累积分布）
        "ASL/Algorithms/HistogramCdfFast.h"
        # 第 1682 批（行盒式模糊）
        "ASL/Algorithms/BoxBlurRowFast.h"
        # 第 1683 批（Sobel梯度）
        "ASL/Algorithms/SobelMagnitudeFast.h"
        # 第 1684 批（双线性采样）
        "ASL/Algorithms/BilinearSampleFast.h"
        # 第 1685 批（最近邻采样）
        "ASL/Algorithms/NearestSampleFast.h"
        # 第 1686 批（环绕索引）
        "ASL/Algorithms/WrapIndexFast.h"
        # 第 1687 批（钳位索引）
        "ASL/Algorithms/ClampIndexFast.h"
        # 第 1688 批（镜像索引）
        "ASL/Algorithms/ReflectIndexFast.h"
        # 第 1689 批（汉明窗）
        "ASL/Algorithms/WindowHammingFast.h"
        # 第 1690 批（汉宁窗）
        "ASL/Algorithms/WindowHannFast.h"
        # 第 1691 批（Goertzel单频检测）
        "ASL/Algorithms/GoertzelFast.h"
        # 第 1692 批（小点数DFT）
        "ASL/Algorithms/DftMagFast.h"
        # 第 1693 批（线性重采样）
        "ASL/Algorithms/ResampleLinearFast.h"
        # 第 1694 批（均值降采样）
        "ASL/Algorithms/DownsampleAverageFast.h"
        # 第 1695 批（线性升采样）
        "ASL/Algorithms/UpsampleLinearFast.h"
        # 第 1696 批（多声道混单）
        "ASL/Algorithms/MixdownMonoFast.h"
        # 第 1697 批（声道交织）
        "ASL/Algorithms/InterleaveChannelsFast.h"
        # 第 1698 批（声道解交织）
        "ASL/Algorithms/DeinterleaveChannelsFast.h"
        # 第 1699 批（软限幅）
        "ASL/Algorithms/SoftClipFast.h"
        # 第 1700 批（抖动）
        "ASL/Algorithms/DitherFast.h"
        # 第 1701 批（分贝转线性）
        "ASL/Algorithms/DbToLinearFast.h"
        # 第 1702 批（SWIFT MT103）
        "ASL/Formats/SwiftMt103.h"
        # 第 1703 批（ISO 20022头）
        "ASL/Formats/Iso20022Header.h"
        # 第 1704 批（ISIN代码）
        "ASL/Formats/IsinCode.h"
        # 第 1705 批（CUSIP代码）
        "ASL/Formats/CusipCode.h"
        # 第 1706 批（SEDOL代码）
        "ASL/Formats/SedolCode.h"
        # 第 1707 批（LEI代码）
        "ASL/Formats/LeiCode.h"
        # 第 1708 批（MIC代码）
        "ASL/Formats/MicCode.h"
        # 第 1709 批（FIGI代码）
        "ASL/Formats/FigiCode.h"
        # 第 1710 批（BIC代码）
        "ASL/Formats/BicCode.h"
        # 第 1711 批（ICD-10编码）
        "ASL/Formats/Icd10Code.h"
        # 第 1712 批（LOINC编码）
        "ASL/Formats/LoincCode.h"
        # 第 1713 批（Geohash编码）
        "ASL/Formats/GeohashCode.h"
        # 第 1714 批（Plus Code）
        "ASL/Formats/OpenLocationCode.h"
        # 第 1715 批（WKT几何）
        "ASL/Formats/WktGeometry.h"
        # 第 1716 批（Shapefile头）
        "ASL/Formats/ShapefileHeader.h"
        # 第 1717 批（GeoTIFF标签）
        "ASL/Formats/GeoTiffTag.h"
        # 第 1718 批（ESRI投影文本）
        "ASL/Formats/EsriPrjText.h"
        # 第 1719 批（WOFF2头）
        "ASL/Formats/Woff2Header.h"
        # 第 1720 批（OpenType表目录）
        "ASL/Formats/OpenTypeTable.h"
        # 第 1721 批（ARJ头）
        "ASL/Formats/ArjHeader.h"
        # 第 1722 批（BGP路径属性）
        "ASL/Formats/BgpAttributePath.h"
        # 第 1723 批（OSPF头）
        "ASL/Formats/OspfHeader.h"
        # 第 1724 批（VRRP头）
        "ASL/Formats/VrrpHeader.h"
        # 第 1725 批（ICMPv6头）
        "ASL/Formats/Icmpv6Header.h"
        # 第 1726 批（PTP时间戳）
        "ASL/Formats/PtpTimestamp.h"
        # 第 1727 批（RADIUS属性）
        "ASL/Formats/RadiusAttributeValue.h"
        # 第 1728 批（MySQL协议包）
        "ASL/Formats/MysqlPacket.h"
        # 第 1729 批（PostgreSQL启动包）
        "ASL/Formats/PostgresStartup.h"
        # 第 1730 批（memcached帧）
        "ASL/Formats/MemcachedFrame.h"
        # 第 1731 批（OCI镜像清单）
        "ASL/Formats/OciManifest.h"
        # 第 1732 批（Docker清单列表）
        "ASL/Formats/DockerManifestList.h"
        # 第 1733 批（MQTT主题匹配）
        "ASL/Formats/MqttTopicMatch.h"
        # 第 1734 批（AMQP协议头）
        "ASL/Formats/AmqpProtocolHeader.h"
        # 第 1735 批（STOMP帧）
        "ASL/Formats/StompFrame.h"
        # 第 1736 批（QUIC变长整数）
        "ASL/Formats/QuicVarintCodec.h"
        # 第 1737 批（FITS卡片）
        "ASL/Formats/FitsCardImage.h"
        # 第 1738 批（NetCDF头）
        "ASL/Formats/NetcdfHeader.h"
        # 第 1739 批（HDF5签名）
        "ASL/Formats/Hdf5Signature.h"
        # 第 1740 批（PDB头）
        "ASL/Formats/PdbHeader.h"
        # 第 1741 批（mmCIF头）
        "ASL/Formats/CifHeader.h"
        # 第 1742 批（GFF3记录）
        "ASL/Formats/Gff3Record.h"
        # 第 1743 批（EPUB NCX目录）
        "ASL/Formats/NcxToc.h"
        # 第 1744 批（SAM头）
        "ASL/Formats/SamHeader.h"
        # 第 1745 批（Newick树）
        "ASL/Formats/NewickTree.h"
        # 第 1746 批（IIIF清单）
        "ASL/Formats/IiifManifest.h"
        # 第 1747 批（HTML meta标签）
        "ASL/Formats/HtmlMetaTags.h"
        # 第 1748 批（sitemap.xml）
        "ASL/Formats/SitemapUrlSet.h"
        # 第 1749 批（JSON Feed）
        "ASL/Formats/JsonFeedDoc.h"
        # 第 1750 批（SVG viewBox）
        "ASL/Formats/SvgViewBox.h"
        # 第 1751 批（CPE匹配）
        "ASL/Formats/CpeMatch.h"
        # 第 1752 批（极值下标）
        "ASL/Algorithms/ArgMinMaxFast.h"
        # 第 1753 批（绝对值极值）
        "ASL/Algorithms/MinMaxAbsFast.h"
        # 第 1754 批（区间重叠）
        "ASL/Algorithms/RangeOverlapFast.h"
        # 第 1755 批（就地区间合并）
        "ASL/Algorithms/IntervalMergeInPlace.h"
        # 第 1756 批（有序去重）
        "ASL/Algorithms/SortedDedupFast.h"
        # 第 1757 批（掩码稳定压缩）
        "ASL/Algorithms/StableCompactFast.h"
        # 第 1758 批（索引收集）
        "ASL/Algorithms/GatherIndicesFast.h"
        # 第 1759 批（索引散播）
        "ASL/Algorithms/ScatterIndicesFast.h"
        # 第 1760 批（批量块反转）
        "ASL/Algorithms/ReverseBlocksFast.h"
        # 第 1761 批（块交换旋转）
        "ASL/Algorithms/BlockSwapFast.h"
        # 第 1762 批（模式填充）
        "ASL/Algorithms/PatternFillFast.h"
        # 第 1763 批（块重复展开）
        "ASL/Algorithms/RepeatBlockFast.h"
        # 第 1764 批（跨步拷贝）
        "ASL/Algorithms/CopyStridedFast.h"
        # 第 1765 批（两路交织）
        "ASL/Algorithms/Interleave2Fast.h"
        # 第 1766 批（两路解交织）
        "ASL/Algorithms/Deinterleave2Fast.h"
        # 第 1767 批（就地前缀和）
        "ASL/Algorithms/PrefixSumInPlace.h"
        # 第 1768 批（就地后缀最大）
        "ASL/Algorithms/SuffixMaxInPlace.h"
        # 第 1769 批（就地前缀最小）
        "ASL/Algorithms/PrefixMinInPlace.h"
        # 第 1770 批（运行最大值）
        "ASL/Algorithms/RunningMaxScan.h"
        # 第 1771 批（滑窗和）
        "ASL/Algorithms/WindowSumFast.h"
        # 第 1772 批（滑窗方差）
        "ASL/Algorithms/WindowVarianceFast.h"
        # 第 1773 批（指数移动平均）
        "ASL/Algorithms/EmaFast.h"
        # 第 1774 批（三数中值）
        "ASL/Algorithms/Median3Fast.h"
        # 第 1775 批（五数中值）
        "ASL/Algorithms/Median5Fast.h"
        # 第 1776 批（部分排序）
        "ASL/Algorithms/PartialSortFast.h"
        # 第 1777 批（区间插入排序）
        "ASL/Algorithms/InsertionSortRange.h"
        # 第 1778 批（堆上浮）
        "ASL/Algorithms/SiftUpFast.h"
        # 第 1779 批（堆下沉）
        "ASL/Algorithms/SiftDownArrayFast.h"
        # 第 1780 批（线性建堆）
        "ASL/Algorithms/BuildHeapFast.h"
        # 第 1781 批（合并到独立缓冲）
        "ASL/Algorithms/MergeIntoBuffer.h"
        # 第 1782 批（末个相等二分）
        "ASL/Algorithms/BinarySearchLastFast.h"
        # 第 1783 批（下界扩展）
        "ASL/Algorithms/LowerBoundExFast.h"
        # 第 1784 批（上界扩展）
        "ASL/Algorithms/UpperBoundExFast.h"
        # 第 1785 批（等值区间）
        "ASL/Algorithms/EqualRangeFast.h"
        # 第 1786 批（区间计数）
        "ASL/Algorithms/CountInRangeFast.h"
        # 第 1787 批（区间加）
        "ASL/Algorithms/RangeAddFast.h"
        # 第 1788 批（就地差分）
        "ASL/Algorithms/DifferenceInPlace.h"
        # 第 1789 批（累积乘积）
        "ASL/Algorithms/CumProdFast.h"
        # 第 1790 批（分块点积）
        "ASL/Algorithms/DotProductBlocks.h"
        # 第 1791 批（L1范数）
        "ASL/Algorithms/NormL1Fast.h"
        # 第 1792 批（L2范数）
        "ASL/Algorithms/NormL2Fast.h"
        # 第 1793 批（余弦相似度）
        "ASL/Algorithms/CosineSimilarityFast.h"
        # 第 1794 批（位集Jaccard）
        "ASL/Algorithms/JaccardBitsFast.h"
        # 第 1795 批（位集汉明距离）
        "ASL/Algorithms/HammingSetFast.h"
        # 第 1796 批（分位数位置）
        "ASL/Algorithms/QuantileRankFast.h"
        # 第 1797 批（加权和）
        "ASL/Algorithms/WeightedSumFast.h"
        # 第 1798 批（仿射变换）
        "ASL/Algorithms/AffineBlocks.h"
        # 第 1799 批（批量钳位）
        "ASL/Algorithms/ClampBlocksFast.h"
        # 第 1800 批（按符号复制）
        "ASL/Algorithms/SignCopyFast.h"
        # 第 1801 批（批量绝对差）
        "ASL/Algorithms/AbsDiffBlocksFast.h"
        # 第 1802 批（PGN着法文本）
        "ASL/Formats/PgnMoveText.h"
        # 第 1803 批（FEN棋局）
        "ASL/Formats/FenPosition.h"
        # 第 1804 批（SAN着法解析）
        "ASL/Formats/SanMoveParse.h"
        # 第 1805 批（VCF头）
        "ASL/Formats/VcfHeader.h"
        # 第 1806 批（Stockholm比对）
        "ASL/Formats/StockholmAlignment.h"
        # 第 1807 批（PHYLIP距离矩阵）
        "ASL/Formats/PhylipDistance.h"
        # 第 1808 批（Clustal比对）
        "ASL/Formats/ClustalAlignment.h"
        # 第 1809 批（NCBI分类谱系）
        "ASL/Formats/NcbiTaxonLineage.h"
        # 第 1810 批（go.sum）
        "ASL/Formats/GoSumFile.h"
        # 第 1811 批（Cargo.lock）
        "ASL/Formats/CargoLockFile.h"
        # 第 1812 批（Gemfile.lock）
        "ASL/Formats/GemfileLock.h"
        # 第 1813 批（package-lock.json）
        "ASL/Formats/PackageLockJson.h"
        # 第 1814 批（Pipfile.lock）
        "ASL/Formats/PipfileLock.h"
        # 第 1815 批（composer.lock）
        "ASL/Formats/ComposerLock.h"
        # 第 1816 批（pnpm-lock.yaml）
        "ASL/Formats/PnpmLockYaml.h"
        # 第 1817 批（.ninja_log）
        "ASL/Formats/NinjaLogEntry.h"
        # 第 1818 批（Makefile目标）
        "ASL/Formats/MakefileTarget.h"
        # 第 1819 批（meson选项）
        "ASL/Formats/MesonBuildOption.h"
        # 第 1820 批（Bazel WORKSPACE）
        "ASL/Formats/BazelWorkspace.h"
        # 第 1821 批（RTF头）
        "ASL/Formats/RtfHeader.h"
        # 第 1822 批（DjVu头）
        "ASL/Formats/DjvuHeader.h"
        # 第 1823 批（CHM头）
        "ASL/Formats/ChmHeader.h"
        # 第 1824 批（PSD头）
        "ASL/Formats/PsdHeader.h"
        # 第 1825 批（XCF头）
        "ASL/Formats/XcfHeader.h"
        # 第 1826 批（DDS头）
        "ASL/Formats/DdsHeader.h"
        # 第 1827 批（KTX2头）
        "ASL/Formats/Ktx2Header.h"
        # 第 1828 批（PKM头）
        "ASL/Formats/PkmHeader.h"
        # 第 1829 批（ASTC头）
        "ASL/Formats/AstcHeader.h"
        # 第 1830 批（HEIF box头）
        "ASL/Formats/HeifBoxHeader.h"
        # 第 1831 批（AVIF av1C）
        "ASL/Formats/AvifConfig.h"
        # 第 1832 批（JPEG XL头）
        "ASL/Formats/JxlHeader.h"
        # 第 1833 批（CAF信息块）
        "ASL/Formats/CafInfoChunk.h"
        # 第 1834 批（AIFF头）
        "ASL/Formats/AiffHeader.h"
        # 第 1835 批（AU采样格式）
        "ASL/Formats/AuSampleFormat.h"
        # 第 1836 批（IT模块头）
        "ASL/Formats/ItModule.h"
        # 第 1837 批（Matroska EBML）
        "ASL/Formats/MatroskaEbml.h"
        # 第 1838 批（PEM标签）
        "ASL/Formats/PemLabelParse.h"
        # 第 1839 批（OpenSSH公钥）
        "ASL/Formats/OpenSshKey.h"
        # 第 1840 批（PGP armor主体）
        "ASL/Formats/PgpArmorBody.h"
        # 第 1841 批（JWK字段）
        "ASL/Formats/JwkKey.h"
        # 第 1842 批（LDIF变更记录）
        "ASL/Formats/LdifChangeRecord.h"
        # 第 1843 批（iCalendar属性）
        "ASL/Formats/IcalProperty.h"
        # 第 1844 批（Hashids解码）
        "ASL/Formats/HashidsDecode.h"
        # 第 1845 批（Sqids编解码）
        "ASL/Formats/SqidsCodec.h"
        # 第 1846 批（比特币地址）
        "ASL/Formats/BitcoinAddressCodec.h"
        # 第 1847 批（Monero地址）
        "ASL/Formats/MoneroAddressCodec.h"
        # 第 1848 批（Stellar地址）
        "ASL/Formats/StellarAddressCodec.h"
        # 第 1849 批（UUIDv7提取）
        "ASL/Formats/UuidV7Extract.h"
        # 第 1850 批（Timeflake解析）
        "ASL/Formats/TimeflakeParse.h"
        # 第 1851 批（ShortUUID解析）
        "ASL/Formats/ShortUuidParse.h"
        # 第 1282 批（GenBank 平文件）
        "ASL/Formats/GenBankFlat.h"
        # 第 1283 批（UniProt 平文件）
        "ASL/Formats/SwissProtFlat.h"
        # 第 1284 批（Atom 1.0 订阅源）
        "ASL/Formats/AtomFeed.h"
        # 第 1285 批（RSS 2.0 订阅源）
        "ASL/Formats/Rss20Feed.h"
        # 第 1286 批（EPUB 包文档）
        "ASL/Formats/EpubOpf.h"
        # 第 1287 批（SVG path 解析）
        "ASL/Formats/SvgPathData.h"
        # 第 1288 批（DXF ASCII 实体）
        "ASL/Formats/DxfLite.h"
        # 第 1289 批（G-code 行解析）
        "ASL/Formats/Gcode.h"
        # 第 1290 批（protobuf 文本格式）
        "ASL/Formats/ProtoTextFormat.h"
        # 第 1291 批（RPM 头部）
        "ASL/Formats/RpmHeader.h"
        # 第 1292 批（Windows 快捷方式）
        "ASL/Formats/LnkShortcut.h"
        # 第 1293 批（AMQP 帧）
        "ASL/Formats/AmqpFrame.h"
        # 第 1294 批（DICOM 数据元素）
        "ASL/Formats/DicomTag.h"
        # 第 1295 批（JAR 清单）
        "ASL/Formats/ManifestJar.h"
        # 第 1296 批（CMakeLists 命令）
        "ASL/Formats/CmakeLists.h"
        # 第 1297 批（pkg-config 文件）
        "ASL/Formats/PkgConfigFile.h"
        # 第 1298 批（HCL 属性与块头）
        "ASL/Formats/HclLite.h"
        # 第 1299 批（Dockerfile 指令）
        "ASL/Formats/DockerfileInstr.h"
        # 第 1300 批（.gitattributes 规则）
        "ASL/Formats/GitAttributes.h"
        # 第 1301 批（known_hosts 行）
        "ASL/Formats/KnownHosts.h"
        # 第 1302 批（package.json）
        "ASL/Formats/NpmPackageJson.h"
        # 第 1303 批（Maven POM）
        "ASL/Formats/MavenPom.h"
        # 第 1304 批（解决方案文件）
        "ASL/Formats/SlnProject.h"
        # 第 1305 批（MSBuild 工程）
        "ASL/Formats/VcxprojFile.h"
        # 第 1306 批（Ogg Opus 头）
        "ASL/Formats/OggOpus.h"
        # 第 1307 批（MP4 box 遍历）
        "ASL/Formats/Mp4BoxTree.h"
        # 第 1308 批（ADTS AAC 帧头）
        "ASL/Formats/AdtsAac.h"
        # 第 1309 批（WebP 容器）
        "ASL/Formats/WebpImage.h"
        # 第 1310 批（JPEG XL 码流头）
        "ASL/Formats/JxlCodestream.h"
        # 第 1311 批（AVIF 容器）
        "ASL/Formats/AvifContainer.h"
        # 第 1312 批（Zstandard 帧头）
        "ASL/Formats/ZstdFrame.h"
        # 第 1313 批（XZ 流头）
        "ASL/Formats/XzStream.h"
        # 第 1314 批（bzip2 流头）
        "ASL/Formats/Bzip2Header.h"
        # 第 1315 批（LZMA 独立格式）
        "ASL/Formats/LzmaAlone.h"
        # 第 1316 批（7z 头部）
        "ASL/Formats/SevenZipHeader.h"
        # 第 1317 批（RAR 签名）
        "ASL/Formats/RarHeader.h"
        # 第 1318 批（CAB 头）
        "ASL/Formats/CabHeader.h"
        # 第 1319 批（ISO 9660 卷描述符）
        "ASL/Formats/Iso9660.h"
        # 第 1320 批（SquashFS 超级块）
        "ASL/Formats/SquashFsSuper.h"
        # 第 1321 批（ext 超级块）
        "ASL/Formats/Ext4Superblock.h"
        # 第 1322 批（NTFS 引导扇区）
        "ASL/Formats/NtfsBootSector.h"
        # 第 1323 批（FAT 引导扇区）
        "ASL/Formats/FatBootSector.h"
        # 第 1324 批（GPT 头）
        "ASL/Formats/GptHeader.h"
        # 第 1325 批（MBR 分区表）
        "ASL/Formats/MbrPartition.h"
        # 第 1326 批（tar PAX 扩展头）
        "ASL/Formats/TarPax.h"
        # 第 1327 批（ZIP64 记录）
        "ASL/Formats/Zip64.h"
        # 第 1328 批（PDF 交叉引用表）
        "ASL/Formats/PdfXref.h"
        # 第 1329 批（WebAssembly 模块头）
        "ASL/Formats/WasmModuleHeader.h"
        # 第 1330 批（JSON Web Key）
        "ASL/Formats/JsonWebKey.h"
        # 第 1331 批（JSONC 注释剥离）
        "ASL/Formats/JsoncStrip.h"
        # 第 1852 批（ASCII 空白裁剪与折叠内核）
        "ASL/Text/WhitespaceKernels.h"
        # 第 1853 批（ASCII 大小写批量转换与忽略大小写匹配内核）
        "ASL/Text/AsciiCaseKernels.h"
        # 第 1854 批（UTF-8 校验与码点扫描内核）
        "ASL/Text/Utf8ScanKernels.h"
        # 第 1855 批（多行文本扫描内核）
        "ASL/Text/LineScanKernels.h"
        # 第 1856 批（十六进制编解码内核）
        "ASL/Text/HexKernels.h"
        # 第 1857 批（十进制数字扫描与格式化内核）
        "ASL/Text/NumberScanKernels.h"
        # 第 1858 批（整型数组统计内核）
        "ASL/Algorithms/ArrayStatsKernels.h"
        # 第 1859 批（排序与选择内核）
        "ASL/Algorithms/SortKernels.h"
        # 第 1860 批（有序数组二分查找内核）
        "ASL/Algorithms/BinarySearchKernels.h"
        # 第 1861 批（32/64 位位运算内核）
        "ASL/Algorithms/BitKernels.h"
        # 第 1862 批（滑动窗口统计内核）
        "ASL/Algorithms/SlidingStatsKernels.h"
        # 第 1863 批（整型矩阵运算内核）
        "ASL/Algorithms/MatrixKernels.h"
        # 第 1864 批（向量距离与相似度内核）
        "ASL/Algorithms/DistanceKernels.h"
        # 第 1865 批（前缀和/差分/极值内核）
        "ASL/Algorithms/PrefixKernels.h"
        # 第 1866 批（游程编码与压缩内核）
        "ASL/Algorithms/CompressionKernels.h"
        # 第 1867 批（区间与数值钳制内核）
        "ASL/Algorithms/RangeKernels.h"
        # 第 1868 批（序列原地改写内核）
        "ASL/Algorithms/SequenceKernels.h"
        # 第 1869 批（二叉堆操作内核）
        "ASL/Algorithms/HeapKernels.h"
        # 第 1870 批（64 位字位集批处理内核）
        "ASL/Collections/BitsetKernels.h"
        # 第 1871 批（环形字节缓冲操作内核）
        "ASL/Collections/RingBufferKernels.h"
        # 第 1872 批（开放寻址整型映射内核）
        "ASL/Collections/IntMapKernels.h"
        # 第 1873 批（字节频次统计内核）
        "ASL/Collections/ByteHistogramKernels.h"
        # 第 1874 批（位图区间置位/清零/计数内核）
        "ASL/Collections/RangeSetKernels.h"
        # 第 1875 批（LEB128 变长整数编解码内核）
        "ASL/Serialization/VarintKernels.h"
        # 第 1876 批（Base64 编解码内核）
        "ASL/Serialization/Base64Kernels.h"
        # 第 1877 批（CRC32/Adler32/Fletcher 校验内核）
        "ASL/Serialization/ChecksumKernels.h"
        # 第 1878 批（JSON 字符串转义内核）
        "ASL/Serialization/JsonEscapeKernels.h"
        # 第 1879 批（矩阵统计与归一化内核）
        "ASL/Data/MatrixStatsKernels.h"
        # 第 1880 批（表格列统计与行筛选内核）
        "ASL/Data/TableFilterKernels.h"
        # 第 1881 批（等宽分箱统计内核）
        "ASL/Data/BinKernels.h"
        # 第 1882 批（向量逐元素运算内核）
        "ASL/Data/VectorOpsKernels.h"
        # 第 1883 批（IPv4 地址解析与分类内核）
        "ASL/Net/Ipv4Kernels.h"
        # 第 1884 批（HTTP 头文本扫描内核）
        "ASL/Net/HttpHeaderKernels.h"
        # 第 1885 批（URL 百分号编码与结构扫描内核）
        "ASL/Net/UrlScanKernels.h"
        # 第 1886 批（MAC 地址解析与分类内核）
        "ASL/Net/MacKernels.h"
        # 第 1887 批（路径扫描内核）
        "ASL/IO/PathScanKernels.h"
        # 第 1888 批（换行风格检测与转换内核）
        "ASL/IO/LineEndingKernels.h"
        # 第 1889 批（通配符与路径匹配内核）
        "ASL/IO/PathMatchKernels.h"
        # 第 1890 批（字节流扫描内核）
        "ASL/IO/StreamScanKernels.h"
        # 第 1891 批（版本号解析与比较内核）
        "ASL/Runtime/VersionKernels.h"
        # 第 1892 批（时长与日期计算内核）
        "ASL/Runtime/TimeFormatKernels.h"
        # 第 1893 批（位域提取与插入内核）
        "ASL/Runtime/BitfieldKernels.h"
        # 第 1894 批（计时与比例换算内核）
        "ASL/Diagnostics/StopwatchKernels.h"
        # 第 1895 批（日志前缀与转义内核）
        "ASL/Diagnostics/LogFormatKernels.h"
        # 第 1896 批（样本分桶与滑动统计内核）
        "ASL/Diagnostics/HistogramKernels.h"
        # 第 1897 批（哈希混合与状态推进内核）
        "ASL/Cryptography/HashMixKernels.h"
        # 第 1898 批（RFC 4648 Base32 编解码内核）
        "ASL/Cryptography/Base32Kernels.h"
        # 第 1899 批（循环密钥异或流内核）
        "ASL/Cryptography/XorStreamKernels.h"
        # 第 1900 批（源码词法扫描内核）
        "ASL/CodeDom/TokenScanKernels.h"
        # 第 1901 批（二进制头读取内核）
        "ASL/Formats/HeaderReadKernels.h"
        # 第 1902 批（SquashFS 超级块头解析）
        "ASL/Formats/SquashFsHeader.h"
        # 第 1903 批（CramFS 超级块解析）
        "ASL/Formats/CramfsSuperblock.h"
        # 第 1904 批（JFFS2 节点头解析）
        "ASL/Formats/Jffs2Node.h"
        # 第 1905 批（LZ4 帧头解析）
        "ASL/Formats/Lz4BlockHeader.h"
        # 第 1906 批（Zstandard 帧头解析）
        "ASL/Formats/ZstdBlockHeader.h"
        # 第 1907 批（Bzip2 流头解析）
        "ASL/Formats/Bzip2StreamHeader.h"
        # 第 1908 批（XZ 流头解析）
        "ASL/Formats/XzStreamHeader.h"
        # 第 1909 批（Gzip 头解析）
        "ASL/Formats/GzipHeaderParse.h"
        # 第 1910 批（RPM lead 头解析）
        "ASL/Formats/RpmLeadHeader.h"
        # 第 1911 批（WIM 文件头解析）
        "ASL/Formats/WimHeader.h"
        # 第 1912 批（VHD 页脚解析）
        "ASL/Formats/VhdFooter.h"
        # 第 1913 批（QCOW2 镜像头解析）
        "ASL/Formats/Qcow2Header.h"
        # 第 1914 批（VMDK 稀疏头解析）
        "ASL/Formats/VmdkHeader.h"
        # 第 1915 批（ISO 9660 主卷描述符解析）
        "ASL/Formats/Iso9660Pvd.h"
        # 第 1916 批（ext4 超级块解析）
        "ASL/Formats/Ext4FsSuperblock.h"
        # 第 1917 批（Btrfs 超级块解析）
        "ASL/Formats/BtrfsSuperblock.h"
        # 第 1918 批（NTFS 卷启动扇区解析）
        "ASL/Formats/NtfsVolumeHeader.h"
        # 第 1919 批（GPT 分区表头解析）
        "ASL/Formats/GptPartitionHeader.h"
        # 第 1920 批（文本两端对齐与换行）
        "ASL/Text/TextJustify.h"
        # 第 1921 批（阅读时长估算工具）
        "ASL/Text/ReadingTime.h"
        # 第 1922 批（行级差异统计）
        "ASL/Text/LineDiffStat.h"
        # 第 1923 批（UTF-16 代理对与 UTF-8 转换）
        "ASL/Text/Utf16Surrogate.h"
        # 第 1924 批（UTF-8 码点边界工具）
        "ASL/Text/Utf8Boundary.h"
        # 第 1925 批（禁用词屏蔽工具）
        "ASL/Text/WordCensor.h"
        # 第 1926 批（Cookie 头全量键值解析）
        "ASL/Net/CookieList.h"
        # 第 1927 批（HTTP Range 请求头解析）
        "ASL/Net/HttpRangeHeader.h"
        # 第 1928 批（Content-Disposition 头解析）
        "ASL/Net/ContentDisposition.h"
        # 第 1929 批（HTTP 日期与 Unix 时间戳转换）
        "ASL/Net/HttpDateEpoch.h"
        # 第 1930 批（URL 路径点段规范化）
        "ASL/Net/UrlPathNormalize.h"
        # 第 1931 批（低位优先位写入器）
        "ASL/Serialization/BitWriterLite.h"
        # 第 1932 批（Quoted-Printable 编解码）
        "ASL/Serialization/QuotedPrintableCodec.h"
        # 第 1933 批（UTF-16LE 编解码）
        "ASL/Serialization/Utf16LeCodec.h"
        # 第 1934 批（XML 文本转义与反转义）
        "ASL/Serialization/XmlEscapeCodec.h"
        # 第 1935 批（CSV 字段与行写入器）
        "ASL/Serialization/CsvWriterLite.h"
        # 第 1936 批（键值分组编号工具）
        "ASL/Data/GroupIndices.h"
        # 第 1937 批（区间离群值过滤工具）
        "ASL/Data/OutlierFilter.h"
        # 第 1938 批（独热编码与解码）
        "ASL/Data/OneHotEncoder.h"
        # 第 1939 批（蓄水池抽样与确定性洗牌）
        "ASL/Data/ReservoirSampleKernels.h"
        # 第 1940 批（行号前缀格式化）
        "ASL/IO/NumberedLines.h"
        # 第 1941 批（临时文件名生成与清洗）
        "ASL/IO/TempNameGen.h"
        # 第 1942 批（PATH 风格路径列表拆分）
        "ASL/IO/PathListSplitter.h"
        # 第 1943 批（时区偏移解析与格式化）
        "ASL/Runtime/TimeZoneOffsetParse.h"
        # 第 1944 批（计时 tick 单位换算）
        "ASL/Runtime/TickConverter.h"
        # 第 1945 批（整数区间列表解析）
        "ASL/Runtime/RangeListParse.h"
        # 第 1946 批（样本概要统计工具）
        "ASL/Diagnostics/SampleSummary.h"
        # 第 1947 批（耗时对数量化直方图）
        "ASL/Diagnostics/DurationBuckets.h"
        # 第 1948 批（XTEA 64 位分组加解密）
        "ASL/Cryptography/XteaBlock.h"
        # 第 1949 批（模运算工具）
        "ASL/Cryptography/ModularArithmetic.h"
        # 第 1950 批（预处理指令行解析）
        "ASL/CodeDom/PreprocessorDirective.h"
        # 第 1951 批（字节码指令字编解码）
        "ASL/Scripting/BytecodeWord.h"
        # 第 2002 批（AppleDouble 资源分叉头解析）
        "ASL/Formats/AppleDoubleHeader.h"
        # 第 2003 批（Apple 二进制 plist 头解析）
        "ASL/Formats/BplistHeader.h"
        # 第 2004 批（Debian control 段落字段解析）
        "ASL/Formats/DebControlParse.h"
        # 第 2005 批（Mach-O Universal 胖二进制头解析）
        "ASL/Formats/FatMachOHeader.h"
        # 第 2006 批（LHA/LZH 归档头基础解析）
        "ASL/Formats/LhaHeader.h"
        # 第 2007 批（Mach-O 加载命令基础解析）
        "ASL/Formats/MachoLoadCommand.h"
        # 第 2008 批（iNES 卡带头解析）
        "ASL/Formats/NesRomHeader.h"
        # 第 2009 批（PE 资源目录表解析）
        "ASL/Formats/PeResourceDirectory.h"
        # 第 2010 批（UDF 卷描述符标签解析）
        "ASL/Formats/UdfVolumeDescriptor.h"
        # 第 2011 批（ZIP 本地文件头解析）
        "ASL/Formats/ZipLocalFileHeader.h"
        # 第 2012 批（驼峰命名分词工具）
        "ASL/Text/CamelCaseSplit.h"
        # 第 2013 批（贪心按词换行排版工具）
        "ASL/Text/LineWrapGreedy.h"
        # 第 2014 批（制表符按停靠位展开工具）
        "ASL/Text/TabExpand.h"
        # 第 2015 批（ASCII 进度条与填充条渲染工具）
        "ASL/Text/AsciiArtBar.h"
        # 第 2016 批（可读时长格式化工具）
        "ASL/Text/ReadableDuration.h"
        # 第 2017 批（SQL LIKE 模式匹配工具）
        "ASL/Text/SqlLikeMatch.h"
        # 第 2018 批（JSON \uXXXX 转义序列解码工具）
        "ASL/Text/UnicodeEscapeDecode.h"
        # 第 2019 批（HTTP Via 代理链解析工具）
        "ASL/Net/HttpViaParse.h"
        # 第 2020 批（SMTP 回复码与多行文本解析工具）
        "ASL/Net/SmtpReplyParse.h"
        # 第 2021 批（URL authority 用户信息拆分工具）
        "ASL/Net/UrlUserInfoSplit.h"
        # 第 2022 批（Accept-Language 质量值解析工具）
        "ASL/Net/AcceptLanguageParse.h"
        # 第 2023 批（IPv6 字符串压缩与解析轻量工具）
        "ASL/Net/Ipv6CompressLite.h"
        # 第 2024 批（MessagePack 头字节解码工具）
        "ASL/Serialization/MsgPackHeadDecode.h"
        # 第 2025 批（JSON Pointer 转义与分段工具）
        "ASL/Serialization/JsonPointerEscape.h"
        # 第 2026 批（UTF-32 与 UTF-8 互转工具）
        "ASL/Serialization/Utf32Codec.h"
        # 第 2027 批（Base45 编解码工具（RFC 9285））
        "ASL/Serialization/Base45Codec.h"
        # 第 2028 批（BER/DER 长度字段编解码工具）
        "ASL/Serialization/TlvLengthCodec.h"
        # 第 2029 批（双类别交叉频数统计工具）
        "ASL/Data/CrossTabCount.h"
        # 第 2030 批（均值标准差标准化工具）
        "ASL/Data/ZScoreNorm.h"
        # 第 2031 批（卡方拟合优度统计量工具）
        "ASL/Data/ChiSquareStats.h"
        # 第 2032 批（滑动窗口均值与极值工具）
        "ASL/Data/MovingStats.h"
        # 第 2033 批（稀疏向量点积与合并工具）
        "ASL/Data/SparseVectorOps.h"
        # 第 2034 批（原子写入临时路径生成工具）
        "ASL/IO/AtomicTempPath.h"
        # 第 2035 批（文件大小可读格式化工具）
        "ASL/IO/FileSizeFormat.h"
        # 第 2036 批（路径层级深度工具）
        "ASL/IO/DirectoryDepth.h"
        # 第 2037 批（相对路径计算工具）
        "ASL/IO/PathRelativeTo.h"
        # 第 2038 批（CPU 时间片格式化工具）
        "ASL/Runtime/CpuTimeFormat.h"
        # 第 2039 批（有限次重试策略轻量工具）
        "ASL/Runtime/RetryPolicyLite.h"
        # 第 2040 批（轻量命令行参数解析工具）
        "ASL/Runtime/ParsedArgsLite.h"
        # 第 2041 批（日志模板归一化与哈希工具）
        "ASL/Diagnostics/LogTemplateHash.h"
        # 第 2042 批（延迟分桶与分位数估算工具）
        "ASL/Diagnostics/LatencyHistogram.h"
        # 第 2043 批（MurmurHash3 终结混合工具）
        "ASL/Cryptography/MurmurFinalizerLite.h"
        # 第 2044 批（SipHash 单轮变换工具）
        "ASL/Cryptography/SipRoundLite.h"
        # 第 2045 批（HMAC 密钥填充与掩码工具）
        "ASL/Cryptography/HmacXorPad.h"
        # 第 2046 批（C++ 头文件引用关系提取工具）
        "ASL/CodeDom/CppIncludeGraph.h"
        # 第 2047 批（宏参数列表拆分工具）
        "ASL/CodeDom/MacroArgSplit.h"
        # 第 2048 批（XML 文档标签值提取工具）
        "ASL/CodeDom/DocTagExtract.h"
        # 第 2049 批（脚本调用栈帧轻量工具）
        "ASL/Scripting/StackFrameLite.h"
        # 第 2050 批（定容操作码分派表工具）
        "ASL/Scripting/OpcodeDispatchTable.h"
        # 第 2051 批（无全排序 Top-K 选择工具）
        "ASL/Algorithms/TopKSelection.h"
        # 第 1952 批（ASCII 字符分类批量扫描内核）
        "ASL/Text/CharClassKernels.h"
        # 第 1953 批（行边界扫描与切片内核）
        "ASL/Text/LineSliceKernels.h"
        # 第 1954 批（严格 UTF-8 校验与码点计数内核）
        "ASL/Text/Utf8ValidateKernels.h"
        # 第 1955 批（ASCII 单词边界扫描内核）
        "ASL/Text/WordScanKernels.h"
        # 第 1956 批（引号感知扫描与去引号内核）
        "ASL/Text/QuoteScanKernels.h"
        # 第 1957 批（整数快速格式化与分组内核）
        "ASL/Text/NumberFormatKernels.h"
        # 第 1958 批（转义序列扫描与还原内核）
        "ASL/Text/EscapeScanKernels.h"
        # 第 1959 批（制表分列宽度计算与行排版内核）
        "ASL/Text/ColumnLayoutKernels.h"
        # 第 1960 批（最大/最小子段和高性能内核）
        "ASL/Algorithms/KadaneKernels.h"
        # 第 1961 批（有序双指针与原地分区内核）
        "ASL/Algorithms/TwoPointerKernels.h"
        # 第 1962 批（异或前缀指纹与区间快速比对内核）
        "ASL/Algorithms/PrefixHashKernels.h"
        # 第 1963 批（快速选择与分位数计算内核）
        "ASL/Algorithms/HeapSelectKernels.h"
        # 第 1964 批（64 位位运算基础内核）
        "ASL/Algorithms/BitTrickKernels.h"
        # 第 1965 批（三次反转原地旋转内核）
        "ASL/Algorithms/RotateKernels.h"
        # 第 1966 批（游程编码与解码内核）
        "ASL/Algorithms/RunLengthKernels.h"
        # 第 1967 批（闭区间合并与覆盖查询内核）
        "ASL/Algorithms/IntervalKernels.h"
        # 第 1968 批（二维网格行列汇总与最大子矩形内核）
        "ASL/Algorithms/GridScanKernels.h"
        # 第 1969 批（原地分区与枢轴切分内核）
        "ASL/Algorithms/PartitionKernels.h"
        # 第 1970 批（有序扁平集合二分操作内核）
        "ASL/Collections/FlatSetKernels.h"
        # 第 1971 批（定容环形队列批量操作内核）
        "ASL/Collections/DenseQueueKernels.h"
        # 第 1972 批（64 位分块位集批量运算内核）
        "ASL/Collections/BlockBitsetKernels.h"
        # 第 1973 批（定容开放寻址整型映射内核）
        "ASL/Collections/SmallMapKernels.h"
        # 第 1974 批（定容双端优先堆内核）
        "ASL/Collections/PriorityRingKernels.h"
        # 第 1975 批（空闲索引池复用内核）
        "ASL/Collections/IndexPoolKernels.h"
        # 第 1976 批（LEB128 可变长整数流式内核）
        "ASL/Serialization/VarintStreamKernels.h"
        # 第 1977 批（十六进制流式编解码内核）
        "ASL/Serialization/HexStreamKernels.h"
        # 第 1978 批（查表驱动 CRC 计算内核）
        "ASL/Serialization/CrcTableKernels.h"
        # 第 1979 批（JSON 词法快速跳过与计数内核）
        "ASL/Serialization/JsonTokenKernels.h"
        # 第 1980 批（行优先表格列扫描统计内核）
        "ASL/Data/ColumnScanKernels.h"
        # 第 1981 批（等宽分箱直方图与桶统计内核）
        "ASL/Data/BucketStatsKernels.h"
        # 第 1982 批（矩阵转置与对称性检查内核）
        "ASL/Data/MatrixTransposeKernels.h"
        # 第 1983 批（行位图打包与解包内核）
        "ASL/Data/RowCodecsKernels.h"
        # 第 1984 批（HTTP 头名大小写不敏感查找内核）
        "ASL/Net/HeaderMapKernels.h"
        # 第 1985 批（URL 组件百分号编解码内核）
        "ASL/Net/UrlDecodeKernels.h"
        # 第 1986 批（IPv4 前缀掩码与归属判定内核）
        "ASL/Net/IpPrefixKernels.h"
        # 第 1987 批（端口列表解析与匹配内核）
        "ASL/Net/PortListKernels.h"
        # 第 1988 批（路径目录名与扩展名拆分内核）
        "ASL/IO/PathSplitKernels.h"
        # 第 1989 批（换行风格统一与统计内核）
        "ASL/IO/LineFeedKernels.h"
        # 第 1990 批（星号问号通配符匹配内核）
        "ASL/IO/WildcardKernels.h"
        # 第 1991 批（字节缓冲扫描与区间复制内核）
        "ASL/IO/BufferViewKernels.h"
        # 第 1992 批（时钟差值与耗时格式化内核）
        "ASL/Runtime/ClockMathKernels.h"
        # 第 1993 批（指数退避与抖动调度内核）
        "ASL/Runtime/SpinBackoffKernels.h"
        # 第 1994 批（布尔数组位图打包内核）
        "ASL/Runtime/BitsetPackKernels.h"
        # 第 1995 批（定容键计数与 Top-K 统计内核）
        "ASL/Diagnostics/TallyKernels.h"
        # 第 1996 批（滑动窗口指标环形缓冲内核）
        "ASL/Diagnostics/RollingMetricKernels.h"
        # 第 1997 批（32/64 位雪崩混合与摘要内核）
        "ASL/Cryptography/DigestMixKernels.h"
        # 第 1998 批（分块 Base64 流式编解码内核）
        "ASL/Cryptography/Base64StreamKernels.h"
        # 第 1999 批（异或折叠与流式异或内核）
        "ASL/Cryptography/XorFoldKernels.h"
        # 第 2000 批（C++ 标识符与关键字扫描内核）
        "ASL/CodeDom/IdentifierScanKernels.h"
        # 第 2001 批（文件魔数快速识别内核）
        "ASL/Formats/MagicScanKernels.h"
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
