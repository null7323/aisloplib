// ============================================================================
//  Bridge/Tests/BridgeTests.cpp
//  Bridge 独立测试：不依赖主库 tests/ASL_Tests.cpp，不接触 ASL::Scripting VM。
// ============================================================================

#include "../Bridge.h"

namespace
{
    bool BridgeBatchCheck(bool condition, const char* expression, const char* file, int line);
    void BridgeBatchRegister(void (*fn)());
}

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    int g_checks = 0;
    int g_failures = 0;

    void Check(bool condition, const char* expression, const char* file, int line)
    {
        ++g_checks;
        if (!condition)
        {
            ++g_failures;
            std::fprintf(stderr, "FAIL %s:%d: %s\n", file, line, expression);
        }
    }
}

#define CHECK(expr) Check((expr), #expr, __FILE__, __LINE__)

using namespace ASL;
using namespace ASL::Bridge;

namespace
{
    void RegisterMathFunctions(BridgeRegistry& registry)
    {
        BridgeError error;
        CHECK(registry.Register(
            BridgeFunctionDescriptor(String("add"), 2, 2, BridgeValueKind::Integer,
                                     String("integer sum")),
            [](const BridgeValue* args, SizeType) -> BridgeValue
            {
                return BridgeValue::Integer(args[0].AsInteger() + args[1].AsInteger());
            }, error));
        CHECK(error.IsOk());
        CHECK(registry.Register(
            BridgeFunctionDescriptor(String("fail"), 0, 0, BridgeValueKind::Null,
                                     String("throws to verify exception barrier")),
            [](const BridgeValue*, SizeType) -> BridgeValue
            {
                throw std::runtime_error("intentional bridge error");
            }, error));
        CHECK(error.IsOk());
        CHECK(registry.Register(
            BridgeFunctionDescriptor(String("echo"), 1, 1, BridgeValueKind::Object,
                                     String("returns its argument")),
            [](const BridgeValue* args, SizeType) -> BridgeValue { return args[0]; }, error));
        CHECK(error.IsOk());
    }

    void TestValues()
    {
        std::printf("[Bridge] values & marshalling\n");
        BridgeError error;
        BridgeValue object = BridgeValue::Object();
        object.Set(String("name"), BridgeValue::Text(String("asl")));
        object.Set(String("count"), BridgeValue::Integer(42));
        BridgeValue items = BridgeValue::Array();
        items.Push(BridgeValue::Boolean(true));
        items.Push(BridgeValue::Float(1.5));
        object.Set(String("items"), items);

        CHECK(object.IsObject());
        CHECK(object.FindPath(String("name"))->AsString() == String("asl"));
        CHECK(object.FindPath(String("count"))->AsInteger() == 42);
        CHECK(object.FindPath(String("items.0"))->AsBoolean());
        CHECK(std::fabs(object.FindPath(String("items.1"))->AsFloat() - 1.5) < 1e-9);
        CHECK(object.FindPath(String("items.9")) == nullptr);

        const String json = object.ToJsonText();
        BridgeValue parsed;
        CHECK(BridgeValue::FromJsonText(json, parsed, error));
        CHECK(parsed.Equals(object));

        const BridgeValue bytes = BridgeValue::Binary(
            reinterpret_cast<const UInt8*>("A\0B"), 3);
        CHECK(bytes.IsBytes());
        CHECK(bytes.AsBytes().size() == 3);
        const String base64 = BridgeValue::EncodeBase64(bytes.AsBytes().data(), 3);
        BridgeValue::ByteStorage decoded;
        CHECK(BridgeValue::DecodeBase64(base64, decoded));
        CHECK(decoded == bytes.AsBytes());
        CHECK(!BridgeValue::DecodeBase64(String("!!!!"), decoded));

        BridgeLimits limits;
        limits.MaxDepth = 2;
        BridgeValue deep = BridgeValue::Array();
        BridgeValue level1 = BridgeValue::Array();
        BridgeValue level2 = BridgeValue::Array();
        level2.Push(BridgeValue::Integer(1));
        level1.Push(level2);
        deep.Push(level1);
        CHECK(!deep.Validate(limits, error));
        CHECK(error.Status() == BridgeStatus::LimitExceeded);

        Serialization::JsonValue parsedJson;
        CHECK(Serialization::JsonValue::TryParse(
            String("{\"user_name\":{\"first_name\":\"a\"}}"), parsedJson));
        const BridgeValue converted = BridgeJsonBridge::ConvertKeyStyle(
            BridgeValue::FromJson(parsedJson), true);
        CHECK(converted.FindPath(String("userName.firstName")) != nullptr);

        Int32 small = 0;
        CHECK(BridgeScalar<Int32>::Read(BridgeValue::Integer(2147483647), small, error));
        CHECK(small == 2147483647);
        CHECK(!BridgeScalar<Int32>::Read(BridgeValue::Integer(2147483648LL), small, error));
        CHECK(error.Status() == BridgeStatus::OutOfRange);

        const BridgeRecord record(object);
        Int64 count = 0;
        CHECK(record.ReadRequired(String("count"), count, error));
        CHECK(count == 42);
        CHECK(record.Require(String("missing"), error) == nullptr);
        CHECK(error.Status() == BridgeStatus::InvalidArgument);
    }

    static ASLBridgeStatus EchoHandler(const BridgeValue* args, SizeType count,
                                       BridgeValue* out)
    {
        if (count != 1) { return static_cast<ASLBridgeStatus>(BridgeStatus::InvalidArgument); }
        *out = args[0];
        return 0;
    }

    void TestRegistryAndAbi()
    {
        std::printf("[Bridge] registry & C ABI\n");
        BridgeRegistry registry;
        RegisterMathFunctions(registry);
        CHECK(registry.Count() == 3);
        CHECK(registry.Contains(String("add")));

        BridgeError error;
        const String result = registry.InvokeJson(String("add"), String("[13,29]"), error);
        CHECK(error.IsOk());
        CHECK(result == String("42"));

        const String failing = registry.InvokeJson(String("fail"), String("[]"), error);
        CHECK(failing.IsEmpty());
        CHECK(error.Status() == BridgeStatus::RuntimeError);
        CHECK(error.Message().IndexOf(String("intentional")) >= 0);

        const String badArity = registry.InvokeJson(String("add"), String("[1]"), error);
        CHECK(badArity.IsEmpty());
        CHECK(error.Status() == BridgeStatus::InvalidArgument);

        CHECK(registry.Unregister(String("fail")));
        CHECK(registry.Count() == 2);

        ASLBridgeRuntime* runtime = ASLBridge_RuntimeCreate();
        CHECK(runtime != nullptr);
        CHECK(ASLBridge_Version() == 100);
        CHECK(ASLBridge_Register(runtime, "echo", 1, 1, &EchoHandler) == 0);
        char* outJson = nullptr;
        const ASLBridgeStatus status = ASLBridge_CallJson(runtime, "echo",
            "[{\"k\":[1,2,3]}]", &outJson);
        CHECK(status == 0);
        CHECK(outJson != nullptr);
        if (outJson != nullptr)
        {
            CHECK(std::strcmp(outJson, "{\"k\":[1,2,3]}") == 0);
            ASLBridge_FreeString(outJson);
        }
        char* errText = ASLBridge_LastError(runtime);
        CHECK(errText != nullptr);
        ASLBridge_FreeString(errText);
        ASLBridge_RuntimeDestroy(runtime);

        // 句柄表：代际校验防止悬垂使用
        BridgeHandleTable<String> table;
        const BridgeHandle first = table.Create(String("alpha"));
        CHECK(table.Contains(first));
        CHECK(*table.TryGet(first) == String("alpha"));
        CHECK(table.Release(first));
        CHECK(!table.Release(first));
        CHECK(table.TryGet(first) == nullptr);
        const BridgeHandle second = table.Create(String("beta"));
        CHECK(first.Generation() != second.Generation());
        CHECK(!table.Contains(first));
        CHECK(*table.TryGet(second) == String("beta"));
    }

    void TestBindingGenerators()
    {
        std::printf("[Bridge] binding generators\n");
        BridgeRegistry registry;
        RegisterMathFunctions(registry);
        const String py = Generators::PythonBindingEmitter::Emit(registry);
        CHECK(py.IndexOf(String("def add(*args):")) >= 0);
        CHECK(py.IndexOf(String("ASLBridge_FreeString")) >= 0);
        const String cs = DotNet::CSharpBindingEmitter::Emit(registry);
        CHECK(cs.IndexOf(String("public static string add(")) >= 0);
        const String rs = Rust::RustBindingEmitter::Emit(registry);
        CHECK(rs.IndexOf(String("pub fn call_add(")) >= 0);
        const String go = Go::GoBindingEmitter::Emit(registry);
        CHECK(go.IndexOf(String("func CallAdd(")) >= 0);
        const String js = Generators::NodeBindingEmitter::Emit(registry);
        CHECK(js.IndexOf(String("add: (...args)")) >= 0);
        const String lua = Generators::LuaBindingEmitter::Emit(registry);
        CHECK(lua.IndexOf(String("M.add = function")) >= 0);
        const String java = Java::JavaBindingEmitter::Emit(registry);
        CHECK(java.IndexOf(String("package asl.bridge")) >= 0);
        const String schema = Generators::SchemaEmitter::Emit(registry);
        CHECK(schema.IndexOf(String("\"abiVersion\"")) >= 0);
        CHECK(schema.IndexOf(String("\"add\"")) >= 0);
        CHECK(std::strcmp(Rust::RustAbiMapper::RustType(BridgeValueKind::Integer), "i64") == 0);
        CHECK(std::strcmp(Go::GoAbiMapper::GoType(BridgeValueKind::Object),
                          "map[string]any") == 0);
    }

    void TestPythonBridge()
    {
        std::printf("[Bridge] Python C API\n");
        BridgeError error;
        Python::PythonRuntime py;
        if (!py.Initialize(error))
        {
            std::printf("  [skip] Python runtime unavailable: %s\n", error.Format().CStr());
            return;
        }
        BridgeRegistry registry;
        RegisterMathFunctions(registry);
        CHECK(py.InstallHostModule(registry, error));
        CHECK(py.Exec(String(
            "import json\n"
            "def add2(a, b):\n    return a + b\n"
            "def make_obj():\n    return {'name': 'asl', 'vals': [1, 2, 3], 'ok': True}\n"
            "host_sum = json.loads(bridge_call('add', '[17, 25]'))\n"
            "host_names = json.loads(bridge_list())\n"), error));

        BridgeValue out;
        CHECK(py.Eval(String("host_sum"), out, error));
        CHECK(out.IsInteger() && out.AsInteger() == 42);
        CHECK(py.Eval(String("len(host_names)"), out, error));
        CHECK(out.AsInteger() == 3);
        CHECK(py.Eval(String("make_obj()"), out, error));
        CHECK(out.IsObject());
        CHECK(out.FindPath(String("name"))->AsString() == String("asl"));
        CHECK(out.FindPath(String("vals.2"))->AsInteger() == 3);
        CHECK(out.FindPath(String("ok"))->AsBoolean());

        BridgeValue args = BridgeValue::Array();
        args.Push(10);
        args.Push(32);
        CHECK(py.Call(String("__main__"), String("add2"), args.AsArray().data(), 2,
                      out, error));
        CHECK(out.IsInteger() && out.AsInteger() == 42);
        CHECK(!py.Exec(String("raise ValueError('bad')"), error));
        CHECK(error.Status() == BridgeStatus::RuntimeError);
        CHECK(error.Message().IndexOf(String("bad")) >= 0);
        py.Shutdown();
    }

    void TestLuaBridge()
    {
        std::printf("[Bridge] Lua 5.4 C API\n");
        BridgeError error;
        Lua::LuaRuntime lua;
        if (!lua.Initialize(error))
        {
            std::printf("  [skip] Lua runtime unavailable: %s\n", error.Format().CStr());
            return;
        }
        BridgeRegistry registry;
        RegisterMathFunctions(registry);
        CHECK(lua.InstallHostFunctions(registry));
        CHECK(lua.Exec(String(
            "function add2(a, b) return a + b end\n"
            "function make_obj() return {name='asl', vals={4,5,6}, ok=true} end\n"
            "host_sum = bridge_call('add', '[19, 23]')\n"
            "host_names = bridge_list()\n"), error));
        BridgeValue out;
        CHECK(lua.Eval(String("host_sum"), out, error));
        CHECK(out.IsString() && out.AsString() == String("42"));
        CHECK(lua.Eval(String("host_names"), out, error));
        CHECK(out.IsString() && out.AsString().Length() > 4);
        CHECK(lua.Eval(String("make_obj()"), out, error));
        CHECK(out.IsObject());
        CHECK(out.FindPath(String("name"))->AsString() == String("asl"));
        CHECK(out.FindPath(String("vals.2"))->AsInteger() == 6);
        CHECK(out.FindPath(String("ok"))->AsBoolean());
        BridgeValue args = BridgeValue::Array();
        args.Push(20);
        args.Push(22);
        CHECK(lua.Call(String("add2"), args.AsArray().data(), 2, out, error));
        CHECK(out.IsInteger() && out.AsInteger() == 42);
        CHECK(!lua.Exec(String("error('lua bad')"), error));
        CHECK(error.Status() == BridgeStatus::RuntimeError);
        lua.Shutdown();
    }

    void TestDynamicLibraryFallback()
    {
        std::printf("[Bridge] dynamic library fallback\n");
        BridgeError error;
        BridgeDynamicLibrary lib;
        CHECK(!lib.Open(String("definitely_missing_bridge_library_xyz.dll"), error));
        CHECK(error.Status() == BridgeStatus::LibraryLoadFailed);
        CHECK(!lib.IsOpen());
        CHECK(lib.ResolveRaw("anything", error) == nullptr);
        CHECK(error.Status() == BridgeStatus::InvalidArgument);
        CHECK(std::strcmp(StatusName(BridgeStatus::Ok), "Ok") == 0);
    }
}

#include "Batches/Batch_001_010.cpp"
#include "Batches/Batch_011_020.cpp"
#include "Batches/Batch_021_030.cpp"
#include "Batches/Batch_031_040.cpp"
#include "Batches/Batch_041_050.cpp"
#include "Batches/Batch_051_060.cpp"
#include "Batches/Batch_061_070.cpp"
#include "Batches/Batch_071_080.cpp"
#include "Batches/Batch_081_090.cpp"
#include "Batches/Batch_091_100.cpp"
#include "Batches/Batch_101_110.cpp"
#include "Batches/Batch_111_120.cpp"
#include "Batches/Batch_121_130.cpp"
#include "Batches/Batch_131_140.cpp"
#include "Batches/Batch_141_150.cpp"
#include "Batches/Batch_151_160.cpp"
#include "Batches/Batch_161_170.cpp"
#include "Batches/Batch_171_180.cpp"
#include "Batches/Batch_181_190.cpp"
#include "Batches/Batch_191_200.cpp"
#include "Batches/Batch_201_210.cpp"
#include "Batches/Batch_211_220.cpp"
#include "Batches/Batch_221_230.cpp"
#include "Batches/Batch_231_240.cpp"
#include "Batches/Batch_241_250.cpp"

namespace
{
    std::vector<void (*)()>& BatchTests()
    {
        static std::vector<void (*)()> tests;
        return tests;
    }

    void BridgeBatchRegister(void (*fn)()) { BatchTests().push_back(fn); }

    bool BridgeBatchCheck(bool condition, const char* expression, const char* file, int line)
    {
        Check(condition, expression, file, line);
        return condition;
    }
}

int main()
{
    RegisterBridgeBatches_001_010();
    RegisterBridgeBatches_011_020();
    RegisterBridgeBatches_021_030();
    RegisterBridgeBatches_031_040();
    RegisterBridgeBatches_041_050();
    RegisterBridgeBatches_051_060();
    RegisterBridgeBatches_061_070();
    RegisterBridgeBatches_071_080();
    RegisterBridgeBatches_081_090();
    RegisterBridgeBatches_091_100();
    RegisterBridgeBatches_101_110();
    RegisterBridgeBatches_111_120();
    RegisterBridgeBatches_121_130();
    RegisterBridgeBatches_131_140();
    RegisterBridgeBatches_141_150();
    RegisterBridgeBatches_151_160();
    RegisterBridgeBatches_161_170();
    RegisterBridgeBatches_171_180();
    RegisterBridgeBatches_181_190();
    RegisterBridgeBatches_191_200();
    RegisterBridgeBatches_201_210();
    RegisterBridgeBatches_211_220();
    RegisterBridgeBatches_221_230();
    RegisterBridgeBatches_231_240();
    RegisterBridgeBatches_241_250();
    for (const auto fn : BatchTests()) { fn(); }
    std::printf("[Bridge/Tests] batch tests=%zu\n", BatchTests().size());
    TestValues();
    TestRegistryAndAbi();
    TestBindingGenerators();
    TestPythonBridge();
    TestLuaBridge();
    TestDynamicLibraryFallback();
    std::printf("[Bridge/Tests] checks=%d failures=%d\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
