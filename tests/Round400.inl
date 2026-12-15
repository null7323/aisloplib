// ============================================================================
//  第 400 批：硬件窗口宿主与脏矩形
//  检查点：脏矩形求交/合并/上限归并/包围盒、扩张裁剪、
//  隐藏窗口宿主能建链并渲染一帧（环境不支持的机器上跳过）。
// ============================================================================
#include "../ASL/Gui/GuiDamageRegion.h"
#include "../ASL/Gui/GuiHardwareWindow.h"

#include "../ASL/Collections/List.h"

static void TestRound400()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体400 / 脏矩形合并");
    {
        GuiDamageRegion damage(100, 80);
        CHECK(damage.IsEmpty());
        CHECK(damage.Count() == 0);
        CHECK(damage.Bounds().IsEmpty());

        damage.Add(UiRect(10, 10, 20, 20));
        CHECK(damage.Count() == 1);
        CHECK(damage[0] == UiRect(10, 10, 20, 20));

        // 相交：合并成一个包围盒
        damage.Add(UiRect(25, 25, 20, 20));
        CHECK(damage.Count() == 1);
        CHECK(damage[0] == UiRect(10, 10, 35, 35));

        // 不相交：保留两个
        damage.Add(UiRect(70, 60, 10, 10));
        CHECK(damage.Count() == 2);
        CHECK(damage.Bounds() == UiRect(10, 10, 70, 60));

        // 相邻（边界接触）也合并，避免一像素缝隙
        damage.Add(UiRect(0, 0, 10, 20));
        CHECK(damage.Count() == 2);

        damage.Clear();
        CHECK(damage.IsEmpty());
    }

    CHECK_SECTION("本体400 / 越界裁剪与空矩形");
    {
        GuiDamageRegion damage(50, 50);
        damage.Add(UiRect(-20, -20, 30, 30));      // 只保留 (0,0,10,10)
        CHECK(damage.Count() == 1);
        CHECK(damage[0] == UiRect(0, 0, 10, 10));

        damage.Add(UiRect(100, 100, 10, 10));      // 完全在外
        CHECK(damage.Count() == 1);

        damage.Add(UiRect(0, 0, 0, 0));            // 空矩形
        CHECK(damage.Count() == 1);

        damage.Add(UiRect(40, 40, 30, 30));        // 越界部分裁掉后与前者不相交
        CHECK(damage.Count() == 2);
        CHECK(damage.Bounds() == UiRect(0, 0, 50, 50));
    }

    CHECK_SECTION("本体400 / 数量上限归并");
    {
        GuiDamageRegion damage(400, 400);
        for (Int32 i = 0; i < 40; ++i)
        {
            damage.Add(UiRect(i * 9, 0, 4, 4));
        }
        CHECK(damage.Count() <= GuiDamageRegion::MaxRectangles);
        CHECK(!damage.IsEmpty());
    }

    CHECK_SECTION("本体400 / 扩张与区域叠加");
    {
        GuiDamageRegion damage(100, 100);
        damage.Add(UiRect(10, 10, 10, 10));
        damage.Inflate(4);
        CHECK(damage.Count() == 1);
        CHECK(damage[0] == UiRect(6, 6, 18, 18));

        GuiDamageRegion other(100, 100);
        other.Add(UiRect(60, 60, 10, 10));
        other.Add(UiRect(80, 80, 10, 10));
        damage.Add(other);
        CHECK(damage.Count() == 3);

        damage.SetSurface(50, 50);
        CHECK(damage.IsEmpty());
    }

    CHECK_SECTION("本体400 / List::Erase 堆字符串回归");
    {
        // 旧实现先析构再对已析构对象做移动赋值：内联短串（≤15 字节）不崩，
        // 堆串会从垃圾指针里释放内存。这里用 24 字节的串盯住它。
        Collections::List<String> items;
        items.PushBack(String("0123456789abcdef012345"));
        items.PushBack(String("fedcba9876543210fedcba"));
        items.PushBack(String("last"));
        items.RemoveAt(0);
        CHECK(items.Count() == 2);
        CHECK(items[0] == String("fedcba9876543210fedcba"));
        CHECK(items[1] == String("last"));

        items.RemoveAt(1);
        CHECK(items.Count() == 1);
        CHECK(items[0] == String("fedcba9876543210fedcba"));

        // 区间删除同样先搬移后析构
        Collections::List<String> range;
        for (int i = 0; i < 4; ++i)
        {
            range.PushBack(String("0123456789abcdef01234") + String(StringView("X")));
        }
        range.RemoveRange(1, 2);
        CHECK(range.Count() == 2);
    }

    CHECK_SECTION("本体400 / 隐藏窗口渲染一帧");
    {
        GuiHardwareWindow window(320, 200, String("ASL Gui Test"), true);
        if (window.IsOpen())
        {
            auto* panel = new StackPanel();
            auto* label = new TextBlock();
            label->Text = String("Hello");
            label->DesiredWidth = 160;
            label->DesiredHeight = 30;
            panel->AddChild(label);
            window.SetContent(panel);

            window.InvalidateAll();
            CHECK(window.HasPendingDamage());
            window.RenderFrame();
            CHECK(!window.HasPendingDamage());
            CHECK(window.PendingDamageCount() == 0);

            // 再渲染一帧：没有脏区域时应直接跳过
            window.RenderFrame();
            CHECK(!window.HasPendingDamage());

            window.Invalidate(UiRect(0, 0, 10, 10));
            CHECK(window.HasPendingDamage());
            CHECK(window.PendingDamageCount() == 1);
        }
    }
}
