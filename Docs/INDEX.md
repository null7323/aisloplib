# ASL 文档索引与目录结构

本页是 `Docs/` 的统一导航入口。文档按「指南 → API 参考 → 逐符号网页 → 站点与演示」四层组织，
所有生成物均由源码与本地脚本产出，可随时重建。

## 目录布局

| 路径 | 类型 | 内容 |
|---|---|---|
| `Docs/*.md` | 手写指南 | 总览、架构、模块表、GUI、脚本、WebUI、扩展、构建、约定、速查、变更摘要 |
| `Docs/INDEX.md` | 索引 | 本页：目录结构、阅读路径与重建命令 |
| `Docs/api/*.md` | 自动生成 | 每个顶层模块一份 Markdown API 参考（签名 + XML 语义） |
| `Docs/api/index.json` | 自动生成 | 头文件、模块、类型/方法/字段与 100% 文档化统计 |
| `Docs/api/undocumented.md` | 自动生成 | 未文档化符号清单（当前为空，达标后不进站点导航） |
| `Docs/web/*.html` | 自动生成 | 零依赖静态站点，入口 `Docs/web/index.html` |
| `Docs/web/symbols/` | 自动生成 | 逐类型/逐方法/逐字段独立网页与可筛选符号总目录 |
| `Docs/webui/` | 手写演示 | 零依赖浏览器单页 WebUI 演示（模块浏览、控件示意、Agent 工具链） |
| `Docs/build_site.py` | 生成脚本 | 把 `Docs/*.md` 与 `Docs/api/*.md` 渲染为 `Docs/web/` 静态站点 |
| `../tools/ApiDocGen.py` | 生成脚本 | 扫描 `ASL/` 与 `Extension/` 头文件 XML 注释，输出 API 参考与统计 |
| `../tools/XmlDoc.py` / `XmlDocQuality.py` | 质量闸口 | XML 语法、100% 覆盖率与占位注释零容忍检查 |
| `../tools/SymbolDocSite.py` | 生成脚本 | 为全部公共符号生成独立网页（语义、参数、示例与预期结果） |

## 阅读路径

1. **了解全貌**：[总览](README.md) → [架构](Architecture.md) → [模块表](Modules.md)
2. **专题深入**：[GUI](Gui.md) · [脚本与 VM](Scripting.md) · [WebUI 库](WebUi.md) · [Agent 扩展](Extensions.md)
3. **按模块查 API**：[API 参考](ApiReference.md) 或 `Docs/api/<Module>.md`
4. **按单个类型/方法查语义与示例**：打开 [逐符号目录](web/symbols/index.html)，按模块/类别筛选或 Ctrl+K 检索
5. **动手实践**：[API 速查](ApiCheatsheet.md) → [构建与测试](BuildAndTest.md) → [设计约定](Conventions.md)

## 逐符号网页约定

`Docs/web/symbols/<Module>/<Kind>/<名称>~<短哈希>.html` 对每个公共符号提供独立页面：

- **详细语义**：XML `<summary>` / `<remarks>` 原文，加调用约定、类型种类、成员规模与失败语义要点
- **参数表**：逐参数列出名称、类型、默认值与说明
- **返回值与约束**：返回类型、`<returns>` 说明、模板参数与异常
- **示例**：包含头文件的 C++ 调用/声明片段，实参按参数类型推导
- **预期结果**：依据 `<returns>` 与返回类型给出返回值/状态预期
- **关联导航**：返回模块 API、所属类型页与同作用域成员列表

同名重载通过签名短哈希区分，不会互相覆盖。

## 重建命令

在项目根目录依次执行：

```bash
python tools/ApiDocGen.py                       # 刷新 Docs/api/*.md 与 index.json
python tools/SymbolDocSite.py                   # 刷新 Docs/web/symbols/ 全部逐符号网页
python Docs/build_site.py                       # 刷新 Docs/web/ 静态站点与首页统计
python tools/XmlDoc.py check                    # XML 语法闸口
python tools/XmlDocQuality.py check --max 0     # 占位注释零容忍
python tools/ApiDocGen.py --check --max-undocumented=0
python tools/SymbolDocSite.py --check           # 校验逐符号网页完整性
```

## 命名与整理约定

- 手写文档保持 `PascalCase.md`；生成物不手工编辑，只改源码注释或生成脚本。
- `Docs/web/` 只保留当前生成器产出的页面；过期模块页不再保留。
- `Docs/api/undocumented.md` 在文档覆盖率为 100% 时不进入站点导航。
- 新增模块后接入 `ASL/ASL.h` 与 `build.sh`，重新运行上述生成命令即可同步全部文档层级。
