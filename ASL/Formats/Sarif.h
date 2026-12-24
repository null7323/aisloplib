// ============================================================================
//  ASL/Formats/Sarif.h
//  SARIF 2.1.0 静态分析结果读写（GitHub Code Scanning 使用的交换格式）。
//
//    * 读取 runs / tool.driver（名称、版本）/ results（规则、级别、消息、位置）；
//    * 级别限定为 none / note / warning / error，缺省按 warning；
//    * 位置取第一条 locations[0].physicalLocation 的 uri 与 region 起始行列；
//    * 结构非法（缺 runs、消息缺 text、级别非法、行号非正）返回 false 且不修改输出；
//    * 写出为规范 SARIF 2.1.0（含 $schema、version、runs）。
// ============================================================================
#ifndef ASL_FORMATS_SARIF_H
#define ASL_FORMATS_SARIF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Serialization/Json.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>一条结果的位置。</summary>
    struct SarifLocation
    {
        /// <summary>文件 URI（可空）。</summary>
        String Uri;
        /// <summary>起始行（1 基；0 表示未提供）。</summary>
        Int32 StartLine = 0;
        /// <summary>起始列（1 基；0 表示未提供）。</summary>
        Int32 StartColumn = 0;
        /// <summary>结束行（0 表示未提供）。</summary>
        Int32 EndLine = 0;
    };

    /// <summary>一条分析结果。</summary>
    struct SarifResult
    {
        /// <summary>规则标识（可空）。</summary>
        String RuleId;
        /// <summary>级别：none/note/warning/error。</summary>
        String Level = String("warning");
        /// <summary>消息正文。</summary>
        String Message;
        /// <summary>位置。</summary>
        SarifLocation Location;
        /// <summary>是否带位置。</summary>
        bool HasLocation = false;
    };

    /// <summary>一次工具运行。</summary>
    struct SarifRun
    {
        /// <summary>工具名。</summary>
        String ToolName;
        /// <summary>工具版本。</summary>
        String ToolVersion;
        /// <summary>结果列表。</summary>
        Collections::List<SarifResult> Results;

        /// <summary>按级别统计结果数量。</summary>
        /// <param name="level">级别文本。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 CountOf(StringView level) const
        {
            Int32 total = 0;
            const SizeType ResultsCount = Results.Count();
            for (SizeType index = 0; index < ResultsCount; ++index)
            {
                if (StringView(Results[index].Level) == level) { ++total; }
            }
            return total;
        }
    };

    /// <summary>一份 SARIF 日志。</summary>
    struct SarifLog
    {
        /// <summary>版本（默认 2.1.0）。</summary>
        String Version = String("2.1.0");
        /// <summary>$schema 地址（可空）。</summary>
        String Schema;
        /// <summary>运行列表。</summary>
        Collections::List<SarifRun> Runs;

        /// <summary>全部结果数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 ResultCount() const
        {
            Int32 total = 0;
            const SizeType RunsCount = Runs.Count();
            for (SizeType index = 0; index < RunsCount; ++index)
            {
                total += static_cast<Int32>(Runs[index].Results.Count());
            }
            return total;
        }
    };

    /// <summary>SARIF 编解码器。</summary>
    class Sarif final
    {
    public:
        /// <summary>默认的 JSON Schema 地址。</summary>
        static constexpr const char* DefaultSchema =
            "https://json.schemastore.org/sarif-2.1.0.json";

        /// <summary>解析 SARIF 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="log">输出日志；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, SarifLog& log, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonValue root;
            if (!Serialization::JsonValue::TryParse(String(text), root, error))
            {
                return false;
            }
            if (!root.IsObject())
            {
                SetError(error, "顶层必须是对象");
                return false;
            }
            const Serialization::JsonValue* version = root.Find("version");
            if (version == nullptr || !version->IsString())
            {
                SetError(error, "缺少 version");
                return false;
            }
            const Serialization::JsonValue* runs = root.Find("runs");
            if (runs == nullptr || !runs->IsArray())
            {
                SetError(error, "runs 必须是数组");
                return false;
            }
            SarifLog parsed;
            parsed.Version = version->AsString();
            if (const Serialization::JsonValue* schema = root.Find("$schema"))
            {
                if (schema->IsString()) { parsed.Schema = schema->AsString(); }
            }
            for (SizeType index = 0; index < runs->Count(); ++index)
            {
                SarifRun run;
                if (!ParseRun((*runs)[index], run, error)) { return false; }
                parsed.Runs.PushBack(std::move(run));
            }
            log = std::move(parsed);
            return true;
        }

        /// <summary>生成 JSON 值。</summary>
        /// <param name="log">日志。</param>
        /// <returns>SARIF 对象。</returns>
        static Serialization::JsonValue ToJson(const SarifLog& log)
        {
            using Serialization::JsonValue;
            JsonValue root = JsonValue::MakeObject();
            root.Set("$schema", JsonValue(log.Schema.IsEmpty() ? String(DefaultSchema)
                                                               : log.Schema));
            root.Set("version", JsonValue(log.Version.IsEmpty() ? String("2.1.0")
                                                               : log.Version));
            JsonValue runs = JsonValue::MakeArray();
            for (SizeType index = 0; index < log.Runs.Count(); ++index)
            {
                const SarifRun& run = log.Runs[index];
                JsonValue node = JsonValue::MakeObject();
                JsonValue tool = JsonValue::MakeObject();
                JsonValue driver = JsonValue::MakeObject();
                driver.Set("name", JsonValue(run.ToolName));
                if (!run.ToolVersion.IsEmpty())
                {
                    driver.Set("version", JsonValue(run.ToolVersion));
                }
                tool.Set("driver", std::move(driver));
                node.Set("tool", std::move(tool));
                JsonValue results = JsonValue::MakeArray();
                for (SizeType resultIndex = 0; resultIndex < run.Results.Count();
                     ++resultIndex)
                {
                    const SarifResult& result = run.Results[resultIndex];
                    JsonValue item = JsonValue::MakeObject();
                    if (!result.RuleId.IsEmpty())
                    {
                        item.Set("ruleId", JsonValue(result.RuleId));
                    }
                    item.Set("level", JsonValue(result.Level));
                    JsonValue message = JsonValue::MakeObject();
                    message.Set("text", JsonValue(result.Message));
                    item.Set("message", std::move(message));
                    if (result.HasLocation)
                    {
                        JsonValue locations = JsonValue::MakeArray();
                        JsonValue location = JsonValue::MakeObject();
                        JsonValue physical = JsonValue::MakeObject();
                        if (!result.Location.Uri.IsEmpty())
                        {
                            JsonValue artifact = JsonValue::MakeObject();
                            artifact.Set("uri", JsonValue(result.Location.Uri));
                            physical.Set("artifactLocation", std::move(artifact));
                        }
                        JsonValue region = JsonValue::MakeObject();
                        if (result.Location.StartLine > 0)
                        {
                            region.Set("startLine",
                                       JsonValue(static_cast<Int64>(result.Location.StartLine)));
                        }
                        if (result.Location.StartColumn > 0)
                        {
                            region.Set("startColumn", JsonValue(
                                static_cast<Int64>(result.Location.StartColumn)));
                        }
                        if (result.Location.EndLine > 0)
                        {
                            region.Set("endLine",
                                       JsonValue(static_cast<Int64>(result.Location.EndLine)));
                        }
                        physical.Set("region", std::move(region));
                        location.Set("physicalLocation", std::move(physical));
                        locations.Add(std::move(location));
                        item.Set("locations", std::move(locations));
                    }
                    results.Add(std::move(item));
                }
                node.Set("results", std::move(results));
                runs.Add(std::move(node));
            }
            root.Set("runs", std::move(runs));
            return root;
        }

        /// <summary>生成 SARIF 文本。</summary>
        /// <param name="log">日志。</param>
        /// <param name="pretty">是否缩进。</param>
        /// <returns>JSON 文本。</returns>
        static String Write(const SarifLog& log, bool pretty = false)
        {
            return ToJson(log).ToText(pretty, 2);
        }

        /// <summary>判断级别文本是否合法。</summary>
        /// <param name="level">级别。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidLevel(StringView level) noexcept
        {
            return level == StringView("none") || level == StringView("note") ||
                   level == StringView("warning") || level == StringView("error");
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>读取正整数（缺失返回 0）。</summary>
        /// <param name="object">父对象。</param>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法返回 true。</returns>
        static bool ReadPositive(const Serialization::JsonValue& object, const char* key,
                                 Int32& value)
        {
            const Serialization::JsonValue* item = object.Find(key);
            if (item == nullptr) { return true; }
            if (!item->IsNumber())
            {
                value = -1;
                return false;
            }
            const Int64 number = item->AsInteger();
            if (number < 1 || number > 0x7FFFFFFF)
            {
                value = -1;
                return false;
            }
            value = static_cast<Int32>(number);
            return true;
        }

        /// <summary>解析一次运行。</summary>
        /// <param name="value">JSON 值。</param>
        /// <param name="run">输出运行。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseRun(const Serialization::JsonValue& value, SarifRun& run,
                             String* error)
        {
            if (!value.IsObject())
            {
                SetError(error, "run 必须是对象");
                return false;
            }
            SarifRun parsed;
            if (const Serialization::JsonValue* tool = value.Find("tool"))
            {
                if (!tool->IsObject())
                {
                    SetError(error, "tool 必须是对象");
                    return false;
                }
                if (const Serialization::JsonValue* driver = tool->Find("driver"))
                {
                    if (!driver->IsObject())
                    {
                        SetError(error, "driver 必须是对象");
                        return false;
                    }
                    if (const Serialization::JsonValue* name = driver->Find("name"))
                    {
                        if (name->IsString()) { parsed.ToolName = name->AsString(); }
                    }
                    if (const Serialization::JsonValue* toolVersion =
                            driver->Find("version"))
                    {
                        if (toolVersion->IsString())
                        {
                            parsed.ToolVersion = toolVersion->AsString();
                        }
                    }
                }
            }
            if (const Serialization::JsonValue* results = value.Find("results"))
            {
                if (!results->IsArray())
                {
                    SetError(error, "results 必须是数组");
                    return false;
                }
                for (SizeType index = 0; index < results->Count(); ++index)
                {
                    SarifResult result;
                    if (!ParseResult((*results)[index], result, error)) { return false; }
                    parsed.Results.PushBack(std::move(result));
                }
            }
            run = std::move(parsed);
            return true;
        }

        /// <summary>解析一条结果。</summary>
        /// <param name="value">JSON 值。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseResult(const Serialization::JsonValue& value, SarifResult& result,
                                String* error)
        {
            if (!value.IsObject())
            {
                SetError(error, "result 必须是对象");
                return false;
            }
            SarifResult parsed;
            if (const Serialization::JsonValue* ruleId = value.Find("ruleId"))
            {
                if (ruleId->IsString()) { parsed.RuleId = ruleId->AsString(); }
            }
            if (const Serialization::JsonValue* level = value.Find("level"))
            {
                if (!level->IsString() || !IsValidLevel(StringView(level->AsString())))
                {
                    SetError(error, "结果级别非法");
                    return false;
                }
                parsed.Level = level->AsString();
            }
            const Serialization::JsonValue* message = value.Find("message");
            if (message == nullptr || !message->IsObject())
            {
                SetError(error, "结果缺少 message");
                return false;
            }
            const Serialization::JsonValue* text = message->Find("text");
            if (text == nullptr || !text->IsString())
            {
                SetError(error, "结果消息缺少 text");
                return false;
            }
            parsed.Message = text->AsString();
            if (const Serialization::JsonValue* locations = value.Find("locations"))
            {
                if (!locations->IsArray())
                {
                    SetError(error, "locations 必须是数组");
                    return false;
                }
                if (locations->Count() > 0)
                {
                    const Serialization::JsonValue& location = (*locations)[0];
                    if (!location.IsObject())
                    {
                        SetError(error, "location 必须是对象");
                        return false;
                    }
                    const Serialization::JsonValue* physical =
                        location.Find("physicalLocation");
                    if (physical != nullptr)
                    {
                        if (!physical->IsObject())
                        {
                            SetError(error, "physicalLocation 必须是对象");
                            return false;
                        }
                        if (const Serialization::JsonValue* artifact =
                                physical->Find("artifactLocation"))
                        {
                            if (artifact->IsObject())
                            {
                                if (const Serialization::JsonValue* uri =
                                        artifact->Find("uri"))
                                {
                                    if (uri->IsString())
                                    {
                                        parsed.Location.Uri = uri->AsString();
                                    }
                                }
                            }
                        }
                        if (const Serialization::JsonValue* region = physical->Find("region"))
                        {
                            if (!region->IsObject())
                            {
                                SetError(error, "region 必须是对象");
                                return false;
                            }
                            if (!ReadPositive(*region, "startLine",
                                              parsed.Location.StartLine) ||
                                !ReadPositive(*region, "startColumn",
                                              parsed.Location.StartColumn) ||
                                !ReadPositive(*region, "endLine",
                                              parsed.Location.EndLine))
                            {
                                SetError(error, "位置行号非法");
                                return false;
                            }
                        }
                        parsed.HasLocation = true;
                    }
                }
            }
            result = std::move(parsed);
            return true;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_SARIF_H
