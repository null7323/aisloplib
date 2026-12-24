// ============================================================================
//  ASL/Formats/JUnitXml.h
//  JUnit XML 测试报告读写（testsuites / testsuite / testcase）。
//
//    * 用例结果四态：通过、失败（failure）、错误（error）、跳过（skipped）；
//    * 失败/错误保留 message 属性与正文（堆栈/细节）；
//    * 根元素可以是 testsuites（多套件）或单个 testsuite；
//    * 计数（tests/failures/errors/skipped）由用例推导，写出时一并输出；
//    * XML 损坏或根元素不符时返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_JUNITXML_H
#define ASL_FORMATS_JUNITXML_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Xml/Linq/XDocument.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>用例结果。</summary>
    enum class JUnitResult : UInt8
    {
        /// <summary>通过。</summary>
        Passed = 0,
        /// <summary>断言失败。</summary>
        Failure = 1,
        /// <summary>执行错误。</summary>
        Error = 2,
        /// <summary>跳过。</summary>
        Skipped = 3
    };

    /// <summary>一个测试用例。</summary>
    struct JUnitCase
    {
        /// <summary>类名/分组名。</summary>
        String ClassName;
        /// <summary>用例名。</summary>
        String Name;
        /// <summary>耗时文本（原样保留，如 "0.123"）。</summary>
        String Time;
        /// <summary>结果。</summary>
        JUnitResult Result = JUnitResult::Passed;
        /// <summary>失败/错误消息（message 属性）。</summary>
        String Message;
        /// <summary>失败/错误详情（元素正文）。</summary>
        String Detail;
    };

    /// <summary>一个测试套件。</summary>
    struct JUnitSuite
    {
        /// <summary>套件名。</summary>
        String Name;
        /// <summary>用例列表。</summary>
        Collections::List<JUnitCase> Cases;

        /// <summary>用例总数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 TestCount() const { return static_cast<Int32>(Cases.Count()); }

        /// <summary>按结果统计数量。</summary>
        /// <param name="result">结果类别。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 CountOf(JUnitResult result) const
        {
            Int32 total = 0;
            const SizeType CasesCount = Cases.Count();
            for (SizeType index = 0; index < CasesCount; ++index)
            {
                if (Cases[index].Result == result) { ++total; }
            }
            return total;
        }
    };

    /// <summary>一份测试报告。</summary>
    struct JUnitReport
    {
        /// <summary>报告名（可空）。</summary>
        String Name;
        /// <summary>套件列表。</summary>
        Collections::List<JUnitSuite> Suites;

        /// <summary>全部用例数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 TestCount() const
        {
            Int32 total = 0;
            const SizeType SuitesCount = Suites.Count();
            for (SizeType index = 0; index < SuitesCount; ++index)
            {
                total += Suites[index].TestCount();
            }
            return total;
        }

        /// <summary>按结果统计全部用例。</summary>
        /// <param name="result">结果类别。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 CountOf(JUnitResult result) const
        {
            Int32 total = 0;
            const SizeType SuitesCount = Suites.Count();
            for (SizeType index = 0; index < SuitesCount; ++index)
            {
                total += Suites[index].CountOf(result);
            }
            return total;
        }
    };

    /// <summary>JUnit XML 编解码器。</summary>
    class JUnitXml final
    {
    public:
        /// <summary>解析 JUnit XML。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="report">输出报告；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, JUnitReport& report, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Xml::Linq::XElement root;
            try
            {
                root = Xml::Linq::XElement::Parse(String(text));
            }
            catch (...)
            {
                SetError(error, "XML 解析失败");
                return false;
            }
            JUnitReport parsed;
            if (EqualsLocal(root.Name(), StringView("testsuites")))
            {
                parsed.Name = AttributeValue(root, StringView("name"));
                const Collections::List<Xml::Linq::XElement>& children = root.Elements();
                for (SizeType index = 0; index < children.Count(); ++index)
                {
                    if (!EqualsLocal(children[index].Name(), StringView("testsuite")))
                    {
                        continue;
                    }
                    JUnitSuite suite;
                    if (!ParseSuite(children[index], suite, error)) { return false; }
                    parsed.Suites.PushBack(std::move(suite));
                }
            }
            else if (EqualsLocal(root.Name(), StringView("testsuite")))
            {
                JUnitSuite suite;
                if (!ParseSuite(root, suite, error)) { return false; }
                parsed.Suites.PushBack(std::move(suite));
            }
            else
            {
                SetError(error, "根元素必须是 testsuites 或 testsuite");
                return false;
            }
            report = std::move(parsed);
            return true;
        }

        /// <summary>生成 JUnit XML（含 XML 声明与缩进）。</summary>
        /// <param name="report">报告。</param>
        /// <returns>XML 文本。</returns>
        static String Write(const JUnitReport& report)
        {
            using Xml::Linq::XElement;
            using Xml::Linq::XName;
            XElement root(XName::Get(String("testsuites")));
            if (!report.Name.IsEmpty())
            {
                root.SetAttributeValue(String("name"), report.Name);
            }
            root.SetAttributeValue(String("tests"), NumberText(report.TestCount()));
            root.SetAttributeValue(String("failures"),
                                   NumberText(report.CountOf(JUnitResult::Failure)));
            root.SetAttributeValue(String("errors"),
                                   NumberText(report.CountOf(JUnitResult::Error)));
            root.SetAttributeValue(String("skipped"),
                                   NumberText(report.CountOf(JUnitResult::Skipped)));
            for (SizeType index = 0; index < report.Suites.Count(); ++index)
            {
                const JUnitSuite& suite = report.Suites[index];
                XElement node(XName::Get(String("testsuite")));
                if (!suite.Name.IsEmpty())
                {
                    node.SetAttributeValue(String("name"), suite.Name);
                }
                node.SetAttributeValue(String("tests"), NumberText(suite.TestCount()));
                node.SetAttributeValue(String("failures"),
                                       NumberText(suite.CountOf(JUnitResult::Failure)));
                node.SetAttributeValue(String("errors"),
                                       NumberText(suite.CountOf(JUnitResult::Error)));
                node.SetAttributeValue(String("skipped"),
                                       NumberText(suite.CountOf(JUnitResult::Skipped)));
                for (SizeType caseIndex = 0; caseIndex < suite.Cases.Count(); ++caseIndex)
                {
                    const JUnitCase& item = suite.Cases[caseIndex];
                    XElement caseNode(XName::Get(String("testcase")));
                    if (!item.ClassName.IsEmpty())
                    {
                        caseNode.SetAttributeValue(String("classname"), item.ClassName);
                    }
                    caseNode.SetAttributeValue(String("name"), item.Name);
                    if (!item.Time.IsEmpty())
                    {
                        caseNode.SetAttributeValue(String("time"), item.Time);
                    }
                    if (item.Result != JUnitResult::Passed)
                    {
                        const String tag = item.Result == JUnitResult::Failure
                                               ? String("failure")
                                               : (item.Result == JUnitResult::Error
                                                      ? String("error")
                                                      : String("skipped"));
                        XElement resultNode(XName::Get(tag));
                        if (!item.Message.IsEmpty())
                        {
                            resultNode.SetAttributeValue(String("message"), item.Message);
                        }
                        if (!item.Detail.IsEmpty()) { resultNode.Add(item.Detail); }
                        caseNode.Add(resultNode);
                    }
                    node.Add(caseNode);
                }
                root.Add(node);
            }
            String text("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
            text.Append(root.ToIndentedString());
            text.PushBack('\n');
            return text;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>比较本地名。</summary>
        /// <param name="name">元素/属性名。</param>
        /// <param name="local">期望本地名。</param>
        /// <returns>一致返回 true。</returns>
        static bool EqualsLocal(const Xml::Linq::XName& name, StringView local)
        {
            String text = name.LocalName();
            const SizeType colon = text.LastIndexOf(':');
            const StringView candidate(colon == InvalidIndex
                                           ? StringView(text)
                                           : StringView(text.Data() + colon + 1,
                                                        text.Length() - colon - 1));
            return candidate == local;
        }

        /// <summary>取属性值（不存在返回空串）。</summary>
        /// <param name="element">元素。</param>
        /// <param name="local">属性本地名。</param>
        /// <returns>值。</returns>
        static String AttributeValue(const Xml::Linq::XElement& element, StringView local)
        {
            const Collections::List<Xml::Linq::XAttribute>& attributes = element.Attributes();
            for (SizeType index = 0; index < attributes.Count(); ++index)
            {
                if (EqualsLocal(attributes[index].Name(), local))
                {
                    return attributes[index].Value();
                }
            }
            return String();
        }

        /// <summary>解析一个套件元素。</summary>
        /// <param name="element">套件元素。</param>
        /// <param name="suite">输出套件。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseSuite(const Xml::Linq::XElement& element, JUnitSuite& suite,
                               String* error)
        {
            JUnitSuite parsed;
            parsed.Name = AttributeValue(element, StringView("name"));
            const Collections::List<Xml::Linq::XElement>& children = element.Elements();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                if (!EqualsLocal(children[index].Name(), StringView("testcase")))
                {
                    continue;
                }
                JUnitCase item;
                item.ClassName = AttributeValue(children[index], StringView("classname"));
                item.Name = AttributeValue(children[index], StringView("name"));
                item.Time = AttributeValue(children[index], StringView("time"));
                const Collections::List<Xml::Linq::XElement>& details =
                    children[index].Elements();
                for (SizeType detailIndex = 0; detailIndex < details.Count(); ++detailIndex)
                {
                    const Xml::Linq::XName& name = details[detailIndex].Name();
                    JUnitResult result = JUnitResult::Passed;
                    if (EqualsLocal(name, StringView("failure")))
                    {
                        result = JUnitResult::Failure;
                    }
                    else if (EqualsLocal(name, StringView("error")))
                    {
                        result = JUnitResult::Error;
                    }
                    else if (EqualsLocal(name, StringView("skipped")))
                    {
                        result = JUnitResult::Skipped;
                    }
                    else
                    {
                        continue;
                    }
                    item.Result = result;
                    item.Message = AttributeValue(details[detailIndex], StringView("message"));
                    item.Detail = details[detailIndex].Value();
                    break;
                }
                parsed.Cases.PushBack(std::move(item));
            }
            (void)error;
            suite = std::move(parsed);
            return true;
        }

        /// <summary>整数转十进制文本。</summary>
        /// <param name="value">数值。</param>
        /// <returns>文本。</returns>
        static String NumberText(Int32 value)
        {
            if (value <= 0) { return String("0"); }
            char buffer[12];
            SizeType length = 0;
            while (value > 0 && length < 12)
            {
                buffer[length++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            String text;
            while (length > 0) { text.PushBack(buffer[--length]); }
            return text;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_JUNITXML_H
