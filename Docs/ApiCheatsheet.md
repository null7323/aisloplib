# 常用 API 速查

## Core / Collections

```cpp
#include "ASL/Collections/Collections.h"

ASL::Collections::List<ASL::Int32> list{3, 1, 2};
list.Sort();
list.PushBack(4);
const ASL::Int32 first = list[0];

ASL::Collections::Dictionary<ASL::String, ASL::Int32> map;
map.InsertOrAssign(ASL::String("a"), 1);   // Insert 不覆盖，覆盖请用 InsertOrAssign
```

## String / Text

```cpp
ASL::String text = ASL::String("ASL");
text += ASL::String(" docs");
const bool has = text.Contains(ASL::StringView("docs"));
const ASL::String upper = text.ToUpper();
```

## IO

```cpp
#include "ASL/IO/IO.h"

ASL::String content;
if (ASL::IO::File::ReadAllText(ASL::String("in.txt"), content))
{
    (void)ASL::IO::File::WriteAllText(ASL::String("out.txt"), content);
}
```

## Threading

```cpp
#include "ASL/Threading/Threading.h"

ASL::Threading::ThreadPool pool(4);
auto task = pool.Submit([] { return 42; });
task.Wait();
const int value = task.Result();
```

## Time

```cpp
#include "ASL/Time/Time.h"

const auto now = ASL::Time::DateTime::Now();
const auto later = now.AddHours(2);
```

## JSON

```cpp
#include "ASL/Serialization/Json.h"

ASL::Serialization::JsonValue root;
ASL::String error;
if (ASL::Serialization::JsonValue::TryParse(ASL::String("{\"a\":1}"), root, &error))
{
    const ASL::Serialization::JsonValue* a = root.Find("a");
}
```

## GUI

```cpp
#include "ASL/Gui/GuiXaml.h"

ASL::Gui::UiSurface surface(640, 480);
ASL::Gui::XamlContext context;
ASL::Gui::XamlLoader::Apply(ASL::String(
    "<StackPanel Spacing=\"8\">"
    "  <TextBlock Text=\"Hi\"/>"
    "  <Button Text=\"OK\"/>"
    "</StackPanel>"), surface, context);
surface.Render();
```

## GUI 绑定

```cpp
ASL::Gui::ObservableValue<ASL::String> name(ASL::String("ASL"));
ASL::Gui::TextBlock label;
ASL::Gui::BindingGroup group;
group.BindText(name, label);

ASL::Gui::RelayCommand cmd([]{ /* ... */ });
ASL::Gui::Button button;
group.BindCommand(button, cmd);
```

## WinUI 补充控件

```cpp
#include "ASL/Gui/GuiXaml.h"

ASL::Gui::PipsPager pager;
pager.NumberOfPages = 4;
pager.SelectedPageIndex = 1;

ASL::Gui::TwoPaneView twoPane;
twoPane.Pane1Length = 240;
twoPane.SetPane1(new ASL::Gui::Border());
twoPane.SetPane2(new ASL::Gui::Border());

ASL::Gui::ItemsRepeater list;
list.ItemCount = 1000;          // 只渲染可视行
list.ItemHeight = 24;
list.ItemTemplate = [](ASL::Gui::RenderContext& context,
                       ASL::Int32 index, const ASL::Gui::UiRect& row)
{
    (void)index;
    context.FillRectangle(row, ASL::Drawing::Color::FromArgb(0xFF252526u));
};
list.ScrollToItem(500);
```

```xml
<PipsPager NumberOfPages="3" SelectedPageIndex="1"/>
<DropDownButton Text="菜单" IsOpen="True"/>
<ItemsRepeater ItemCount="40"/>
<TeachingTip Title="标题" Subtitle="正文" IsOpen="True"/>
```

## OSLibrary：窗口查询

```cpp
#include "ASL/OSLibrary/Windows/Windowing.h"

namespace OS = ASL::OSLibrary::Windows;
const OS::WindowHandle foreground = OS::Windowing::Foreground();
const ASL::String title = OS::Windowing::GetTitle(foreground);
if (foreground.IsValid())
{
    (void)OS::Windowing::SetBounds(foreground,
        OS::WindowRect(100, 100, 800, 600));
}
if (foreground.IsValid())
{
    (void)OS::Windowing::SetBounds(foreground,
        OS::WindowRect(100, 100, 800, 600));
}
for (const OS::WindowInfo& info : OS::Windowing::EnumerateTopLevel())
{
    if (info.IsVisible) { /* 记录可见窗口 */ }
}
```

## OSLibrary：窗口查询

```cpp
#include "ASL/OSLibrary/Windows/Windowing.h"

namespace OS = ASL::OSLibrary::Windows;
const OS::WindowHandle foreground = OS::Windowing::Foreground();
const ASL::String title = OS::Windowing::GetTitle(foreground);
for (const OS::WindowInfo& info : OS::Windowing::EnumerateTopLevel())
{
    if (info.IsVisible) { /* 记录可见窗口 */ }
}
```

## 模态对话框

```cpp
ASL::Gui::ContentDialog dialog;
dialog.Title = ASL::String("确认删除");
dialog.SetContent(new ASL::Gui::TextBlock());
dialog.Show();
if (dialog.Result == ASL::Gui::ContentDialog::DialogResult::Primary)
{
    // 用户点了主按钮
}
```

## 模态对话框

```cpp
ASL::Gui::ContentDialog dialog;
dialog.Title = ASL::String("确认删除");
dialog.SetContent(new ASL::Gui::TextBlock());
dialog.Show();
if (dialog.Result == ASL::Gui::ContentDialog::DialogResult::Primary)
{
    // 用户点了主按钮
}
```

## 停靠布局

```cpp
ASL::Gui::DockingManager manager;
auto* left = new ASL::Gui::DockPane();
left->Title = ASL::String("资源管理器");
left->SetContent(new ASL::Gui::Border());
manager.SetPane(ASL::Gui::DockingManager::Edge::Left, left);
manager.SetEdgeSize(ASL::Gui::DockingManager::Edge::Left, 200);
(void)left->Closing.Add([](ASL::Gui::DockPane&) { /* 保存状态 */ });
```

## 停靠布局

```cpp
ASL::Gui::DockingManager manager;
auto* left = new ASL::Gui::DockPane();
left->Title = ASL::String("资源管理器");
left->SetContent(new ASL::Gui::Border());
manager.SetPane(ASL::Gui::DockingManager::Edge::Left, left);
manager.SetEdgeSize(ASL::Gui::DockingManager::Edge::Left, 200);
(void)left->Closing.Add([](ASL::Gui::DockPane&) { /* 保存状态 */ });
```

## OSLibrary：键鼠输入

```cpp
#include "ASL/OSLibrary/Windows/InputDevices.h"

namespace OS = ASL::OSLibrary::Windows;

OS::KeyStateTracker keys;
keys.Update();
if (keys.WasPressed(OS::VirtualKey::Space)) { /* 空格刚按下 */ }

(void)OS::Keyboard::Chord(OS::VirtualKey::Control, OS::VirtualKey::KeyA);
(void)OS::Keyboard::TypeText(ASL::String("Hello"));

const OS::ScreenPoint before = OS::Mouse::Position();
(void)OS::Mouse::Drag(OS::ScreenPoint(100, 100), OS::ScreenPoint(300, 200));
(void)OS::Mouse::SetPosition(before);   // 复位
```

> 输入注入作用于当前桌面会话，测试时避免向不可预期的窗口发送按键。

## OSLibrary：键鼠输入

```cpp
#include "ASL/OSLibrary/Windows/InputDevices.h"

namespace OS = ASL::OSLibrary::Windows;

OS::KeyStateTracker keys;
keys.Update();
if (keys.WasPressed(OS::VirtualKey::Space)) { /* 空格刚按下 */ }

(void)OS::Keyboard::Chord(OS::VirtualKey::Control, OS::VirtualKey::KeyA);
(void)OS::Keyboard::TypeText(ASL::String("Hello"));

const OS::ScreenPoint before = OS::Mouse::Position();
(void)OS::Mouse::Drag(OS::ScreenPoint(100, 100), OS::ScreenPoint(300, 200));
(void)OS::Mouse::SetPosition(before);   // 复位
```

> 输入注入作用于当前桌面会话，测试时避免向不可预期的窗口发送按键。

## Scripting

```cpp
#include "ASL/Scripting/ScriptEngine.h"

ASL::Scripting::ScriptEngine engine;
engine.SetGlobal(ASL::StringView("n"), ASL::Scripting::ScriptValue::Number(3));

ASL::Scripting::ScriptResult result;
engine.Run(ASL::Scripting::ScriptLanguage::JavaScript,
           ASL::StringView("n * 2"), result);
const double value = result.Value.AsNumber();
```

## 机器学习

```cpp
#include "ASL/MachineLearning/NeuralNetwork.h"

ASL::MachineLearning::NeuralNetworkOptions options;
options.HiddenLayers.Add(16);
options.Epochs = 200;

ASL::MachineLearning::NeuralNetworkModel model;
model.Fit(trainData, ASL::MachineLearning::MlDataView(), options);
const std::vector<ASL::Byte> bytes = model.Serialize();   // 魔数 ASLMLP01
```

## 密码学

```cpp
#include "ASL/Cryptography/Cryptography.h"

const auto digest = ASL::Cryptography::Sha256::Compute(
    reinterpret_cast<const ASL::Byte*>(data), length);
```
