// ============================================================================
//  第 549 批：DescriptionList 按标签读写
//  oracle：IndexOf/TryGetValue/SetValue/RemoveItem 的首个匹配语义、重复标签、
//  缺失标签、同值写入不重绘、删除后顺序与测量高度。
// ============================================================================
#include "../ASL/Gui/Gui.h"
#include "../ASL/Gui/GuiDataDisplay.h"

static void TestRound549()
{
    using namespace ASL;
    using namespace ASL::Gui;

    CHECK_SECTION("本体549 / 查找与读取");
    {
        DescriptionList list;
        list.AddItem(String("Owner"), String("alice"));
        list.AddItem(String("Size"), String("128"));
        list.AddItem(String("Owner"), String("bob"));
        CHECK(list.ItemCount() == 3);
        CHECK(list.IndexOf(String("Owner")) == 0);
        CHECK(list.IndexOf(String("Size")) == 1);
        CHECK(list.IndexOf(String("Missing")) == -1);

        String value;
        CHECK(list.TryGetValue(String("Owner"), value));
        CHECK(value == String("alice"));
        CHECK(list.TryGetValue(String("Size"), value));
        CHECK(value == String("128"));
        CHECK(!list.TryGetValue(String("Missing"), value));
        CHECK(value == String("128"));
    }

    CHECK_SECTION("本体549 / 改值与同值");
    {
        DescriptionList list;
        list.AddItem(String("A"), String("1"));
        list.AddItem(String("B"), String("2"));
        list.AddItem(String("A"), String("3"));

        CHECK(list.SetValue(String("A"), String("9")));
        String value;
        CHECK(list.TryGetValue(String("A"), value));
        CHECK(value == String("9"));
        CHECK(list.ItemCount() == 3);
        // 重复标签的后续行不受影响
        CHECK(list.Items[2].Value == String("3"));

        // 同值写入仍报告找到，但不改变行数
        CHECK(list.SetValue(String("B"), String("2")));
        CHECK(list.ItemCount() == 3);
        CHECK(list.TryGetValue(String("B"), value));
        CHECK(value == String("2"));

        CHECK(!list.SetValue(String("Z"), String("0")));
        CHECK(list.ItemCount() == 3);
    }

    CHECK_SECTION("本体549 / 删除与测量");
    {
        DescriptionList list;
        list.AddItem(String("K1"), String("V1"));
        list.AddItem(String("K2"), String("V2"));
        list.AddItem(String("K3"), String("V3"));
        const Int32 heightBefore = list.MeasureOverride(UiSize(400, 400)).Height;

        CHECK(list.RemoveItem(String("K2")));
        CHECK(list.ItemCount() == 2);
        CHECK(list.IndexOf(String("K2")) == -1);
        CHECK(list.Items[0].Label == String("K1"));
        CHECK(list.Items[1].Label == String("K3"));
        const Int32 heightAfter = list.MeasureOverride(UiSize(400, 400)).Height;
        CHECK(heightAfter < heightBefore);

        CHECK(!list.RemoveItem(String("K2")));
        // 清空后高度只剩内边距
        list.Clear();
        CHECK(list.ItemCount() == 0);
        CHECK(list.MeasureOverride(UiSize(400, 400)).Height ==
              list.Padding.Vertical());
    }

    CHECK_SECTION("本体549 / 渲染不回归");
    {
        UiSurface surface(240, 160);
        auto* list = new DescriptionList();
        list->AddItem(String("Name"), String("demo"));
        list->SetValue(String("Name"), String("updated"));
        list->AddItem(String("State"), String("ready"));
        surface.SetRoot(list);
        surface.Render();
        CHECK(list->GetRowRect(0).Width > 0);
        CHECK(list->GetRowRect(1).Y > list->GetRowRect(0).Y);
        CHECK(list->GetRowRect(2).Width == 0);
        CHECK(list->EffectiveLabelWidth() > 0);
    }
}
