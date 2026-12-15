// ============================================================================
//  第 227 轮：动态 Variant（1 文件 / 8 能力，本体 Dynamic）
//  oracle：tools/round227_oracle.py
//  零开销验证：sizeof(Variant) == 24；数值/布尔/短文本全部内联，不堆分配。
// ============================================================================
#include "../ASL/Dynamic/Variant.h"

#include <limits>

static_assert(sizeof(::ASL::Dynamic::Variant) <= 24,
              "Variant 必须保持轻量，避免动态值本身带来额外开销");

void TestRound227()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Dynamic::Variant;
    using Dynamic::VariantKind;

    CHECK_SECTION("本体227 / 动态值语义对拍");
    for (const auto& c : VarCases)
    {
        Variant value;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: value = Variant(static_cast<Int32>(op.arg)); break;
            case 1: value = Variant(static_cast<Float64>(op.arg) / 10.0); break;
            case 2: value = Variant(op.arg != 0); break;
            case 3: value = Variant(StringView(op.text)); break;
            case 4: value = Variant(); break;
            case 5: got = static_cast<Int64>(value.Kind()); break;
            case 6: got = value.AsInt64(); break;
            case 7: got = static_cast<Int64>(value.AsDouble() * 100 + 0.5); break;
            case 8: got = value.AsBool() ? 1 : 0; break;
            case 9: got = static_cast<Int64>(value.AsView().Length()); break;
            case 10: got = value.IsTextInline() ? 1 : 0; break;
            default:
            {
                Int32 checksum = 0;
                const StringView text = value.AsView();
                for (SizeType k = 0; k < text.Length(); ++k)
                {
                    checksum += static_cast<unsigned char>(text[k]);
                }
                got = checksum;
                break;
            }
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体227 / 拷贝、移动与相等");
    {
        const Variant shortText(StringView("inline"));
        CHECK(shortText.IsTextInline());
        CHECK(shortText.Kind() == VariantKind::Text);
        const Variant copy = shortText;
        CHECK(copy.Equals(shortText));
        CHECK(copy.IsTextInline());       // 短文本拷贝仍零堆分配

        const Variant longText(StringView("a long text that must be heap allocated"));
        CHECK(!longText.IsTextInline());
        Variant longCopy = longText;
        CHECK(longCopy.Equals(longText));
        CHECK(!longCopy.IsTextInline());
        Variant moved = std::move(longCopy);
        CHECK(moved.Equals(longText));
        CHECK(longCopy.IsEmpty());        // 移动后源为空且不会二次释放

        const Variant numeric(42);
        CHECK(!numeric.Equals(Variant(StringView("42"))));   // 不做隐式字符串解析
        CHECK(numeric.Equals(Variant(static_cast<Int64>(42))));
        CHECK(Variant().Equals(Variant()));
        CHECK(!Variant().Equals(numeric));
    }

    CHECK_SECTION("本体227 / 实数转整数的越界安全");
    {
        // 直接 static_cast<Int64>(1e300) 是 UB；必须回退到调用方默认值。
        const Variant huge(1e300);
        CHECK(huge.AsInt64(-7) == -7);
        const Variant negativeHuge(-1e300);
        CHECK(negativeHuge.AsInt64(-8) == -8);
        const Variant nan(std::numeric_limits<Float64>::quiet_NaN());
        CHECK(nan.AsInt64(-9) == -9);
        const Variant beyondUpper(9223372036854775808.0);   // 2^63，刚好越界
        CHECK(beyondUpper.AsInt64(-10) == -10);

        // 边界内的值保持原有截断语义。
        const Variant valid(123.9);
        CHECK(valid.AsInt64() == 123);
        const Variant lowest(static_cast<Float64>((std::numeric_limits<Int64>::lowest)()));
        CHECK(lowest.AsInt64() == (std::numeric_limits<Int64>::lowest)());
    }
}
