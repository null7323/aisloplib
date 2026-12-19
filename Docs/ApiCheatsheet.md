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

## 格式与编解码（Round 719–738）

```cpp
#include "ASL/Formats/Ubjson.h"
#include "ASL/Formats/QoiImage.h"
#include "ASL/Formats/DnsMessage.h"
#include "ASL/Formats/SemverRange.h"

// UBJSON：二进制 JSON 值树
ASL::Formats::UbjsonValue value;
value.Type = ASL::Formats::UbjsonType::Object;
value.Keys.PushBack(ASL::String("count"));
ASL::Formats::UbjsonValue number;
number.Type = ASL::Formats::UbjsonType::Int;
number.IntValue = 42;
value.Items.PushBack(number);
const ASL::String binary = ASL::Formats::Ubjson::Write(value);
ASL::Formats::UbjsonValue parsed;
ASL::String error;
(void)ASL::Formats::Ubjson::Parse(ASL::StringView(binary), parsed, &error);

// QOI：RGBA 像素无损编解码
ASL::Formats::QoiImage image;
image.Header.Width = 1;
image.Header.Height = 1;
image.Header.Channels = 4;
image.Pixels = ASL::String("\x10\x20\x30\xff", 4);
const ASL::String qoi = ASL::Formats::QoiCodec::Write(image);

// DNS 线格式与 SemVer 范围匹配
const bool hit = ASL::Formats::SemverRange::Matches(
    ASL::StringView("^1.2.3 || ~2.0.0"), ASL::StringView("1.9.0"));
```

## 格式与编解码（Round 739–768）

```cpp
#include "ASL/Formats/WavAudio.h"
#include "ASL/Formats/PngChunks.h"
#include "ASL/Formats/JavaClass.h"
#include "ASL/Formats/Mt940.h"

// WAVE：PCM 音频容器
ASL::Formats::WavDocument wav;
wav.Format.Channels = 1;
wav.Format.SampleRate = 8000;
wav.Format.BitsPerSample = 16;
wav.Format.BlockAlign = 2;
wav.Format.ByteRate = 16000;
wav.Data = ASL::String("\x00\x01", 2);
const ASL::String waveBytes = ASL::Formats::WavAudio::Write(wav);
ASL::Formats::WavDocument parsedWav;
ASL::String error;
(void)ASL::Formats::WavAudio::Parse(ASL::StringView(waveBytes), parsedWav, &error);

// PNG：块容器与 CRC 校验
ASL::Formats::PngDocument png;
ASL::Formats::PngChunk ihdr;
ihdr.Type = ASL::String("IHDR");
ihdr.Data = ASL::String("\x00\x00\x00\x01\x00\x00\x00\x01\x08\x02\x00\x00\x00", 13);
png.Chunks.PushBack(ihdr);
ASL::Formats::PngChunk iend;
iend.Type = ASL::String("IEND");
png.Chunks.PushBack(iend);
const ASL::String pngBytes = ASL::Formats::PngChunks::Write(png);

// MT940 对账单与 Java .class
ASL::Formats::Mt940Document statement;
ASL::String mt940;
(void)ASL::Formats::Mt940::Parse(
    ASL::StringView(":20:REF\n:25:ACC\n:60F:C261218EUR10,00\n:62F:C261218EUR10,00\n-\n"),
    statement, &mt940);
```

## 脚本工具链、动态查询与多语言生成（Round 769–798）

```cpp
#include "ASL/Scripting/ScriptRepl.h"
#include "ASL/Scripting/ScriptTemplate.h"
#include "ASL/Scripting/ScriptSourceMap.h"
#include "ASL/Dynamic/DynamicQuery.h"
#include "ASL/Dynamic/DynamicDiff.h"
#include "ASL/CodeDom/GoEmitter.h"
#include "ASL/CodeDom/JsonSchemaEmitter.h"

// REPL 会话：逐行求值与命令
ASL::Scripting::ScriptRepl repl;
auto reply = repl.Feed(ASL::StringView("2 * 21"));
const ASL::Scripting::ScriptRepl::ReplResponse collected = reply;

// 源码行列索引与模板插值
ASL::Scripting::ScriptSourceMap sourceMap{ASL::StringView("let x = 1;\nfoo();")};
const auto position = sourceMap.PositionAt(14);
ASL::Scripting::ScriptEngine engine;
engine.SetGlobal(ASL::StringView("name"), ASL::Scripting::ScriptValue::Text(ASL::String("ASL")));
ASL::String rendered;
ASL::String error;
(void)ASL::Scripting::ScriptTemplate::Render(
    engine, ASL::StringView("Hello ${name}"), rendered, error);

// 动态值查询与结构差异
ASL::Dynamic::DynamicValue users;
(void)ASL::Dynamic::DynamicValue::TryParse(
    ASL::String("[{\"name\":\"Alice\",\"role\":\"admin\"},{\"name\":\"Bob\",\"role\":\"user\"}]"),
    users, &error);
ASL::Dynamic::DynamicValue admins;
(void)ASL::Dynamic::DynamicQuery::Filter(
    users, ASL::StringView("role"), ASL::Dynamic::DynamicValue(ASL::String("admin")), admins);
ASL::Collections::List<ASL::Dynamic::DynamicDiff::Change> changes;
(void)ASL::Dynamic::DynamicDiff::Diff(users, users, changes);

// 多语言代码生成
ASL::CodeDom::GoStruct go;
go.Package = ASL::String("demo");
go.Name = ASL::String("User");
ASL::CodeDom::GoField field;
field.Name = ASL::String("ID");
field.Type = ASL::String("Int64");
field.JsonTag = ASL::String("id");
go.Fields.PushBack(field);
ASL::String goCode;
(void)ASL::CodeDom::GoEmitter::Emit(go, goCode, &error);

ASL::CodeDom::JsonSchemaObject schema;
schema.Title = ASL::String("User");
ASL::String schemaText;
(void)ASL::CodeDom::JsonSchemaEmitter::Emit(schema, schemaText, &error);
```
