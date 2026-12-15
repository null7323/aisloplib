// ============================================================================
//  第 429 批：输入校验（绑定层 + TextBox 错误态）
//  oracle：SetValidationError 的边框优先级（错误 > 焦点 > 常态）；
//  校验失败时目标值不写回源、文本框标红并保留消息；恢复后清除错误；
//  OneWayToSource 同步同样受校验约束；同值错误不重复通知。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiBinding.h"

static void TestRound429()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体429 / TextBox 校验错误态");
    {
        TextBox box;
        CHECK(!box.HasValidationError);
        box.SetValidationError(true, String("required"));
        CHECK(box.HasValidationError);
        CHECK(box.ValidationMessage == String("required"));
        CHECK(box.BorderBrush == box.ErrorBorder);

        box.SetFocus(true);
        CHECK(box.BorderBrush == box.ErrorBorder);   // 错误优先于焦点

        box.SetValidationError(false);
        CHECK(!box.HasValidationError);
        CHECK(box.ValidationMessage.IsEmpty());
        CHECK(box.BorderBrush == box.FocusBorder);   // 清除错误后回到焦点色

        box.SetFocus(false);
        CHECK(box.BorderBrush == Drawing::Color::FromArgb(0xFF707070u));
    }

    CHECK_SECTION("本体429 / 绑定校验拒绝写回");
    {
        ObservableValue<String> name(String("abc"));
        TextBox box;
        BindingGroup group;
        group.BindTextWithValidation(name, box, [](const String& value, String& message)
        {
            if (value.Length() < 3)
            {
                message = String("至少 3 个字符");
                return false;
            }
            return true;
        });
        group.Sync();
        CHECK(box.Text == String("abc"));
        CHECK(!box.HasValidationError);

        box.SetText(String("ab"));
        CHECK(name.Get() == String("abc"));      // 校验失败：不写回
        CHECK(box.HasValidationError);
        CHECK(box.ValidationMessage == String("至少 3 个字符"));
        CHECK(box.BorderBrush == box.ErrorBorder);
        // 构造时 Sync 一次 + 显式 group.Sync 一次；失败的写回不计入
        CHECK(group.TotalUpdateCount() == 2);

        box.SetText(String("abcd"));
        CHECK(name.Get() == String("abcd"));
        CHECK(!box.HasValidationError);
        CHECK(box.ValidationMessage.IsEmpty());
    }

    CHECK_SECTION("本体429 / 手动校验与单向回写");
    {
        ObservableValue<Int32> count(5);
        Int32 targetValue = 0;
        ControlBinding<Int32> binding(count, BindingMode::TwoWay,
            [&targetValue]() { return targetValue; },
            [&targetValue](const Int32& value) { targetValue = value; });
        binding.SetValidator([](const Int32& value, String& message)
        {
            if (value < 0)
            {
                message = String("negative");
                return false;
            }
            return true;
        });

        Int32 errorChanges = 0;
        binding.ValidationErrorChanged = [&errorChanges](ControlBinding<Int32>&) { ++errorChanges; };

        targetValue = 7;
        CHECK(binding.ValidateTarget());
        CHECK(!binding.HasError());
        CHECK(errorChanges == 0);

        targetValue = -1;
        CHECK(!binding.ValidateTarget());
        CHECK(binding.HasError());
        CHECK(binding.ErrorMessage() == String("negative"));
        CHECK(errorChanges == 1);
        CHECK(!binding.ValidateTarget());   // 相同错误不重复通知
        CHECK(errorChanges == 1);

        ObservableValue<Int32> source(1);
        Int32 inputValue = 2;
        ControlBinding<Int32> back(source, BindingMode::OneWayToSource,
            [&inputValue]() { return inputValue; },
            nullptr);
        back.SetValidator([](const Int32& value, String& message)
        {
            if (value <= 0)
            {
                message = String("positive only");
                return false;
            }
            return true;
        });

        back.Sync();
        CHECK(source.Get() == 2);
        CHECK(!back.HasError());

        inputValue = -5;
        back.Sync();
        CHECK(source.Get() == 2);       // 校验失败：源保持原值
        CHECK(back.HasError());
        CHECK(back.ErrorMessage() == String("positive only"));

        inputValue = 8;
        back.Sync();
        CHECK(source.Get() == 8);
        CHECK(!back.HasError());
    }
}
