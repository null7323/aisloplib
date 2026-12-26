#pragma once

// ============================================================================
//  ASL/Xml/Xml.h
//  Xml 门类汇总头
//
//  顶层
//  --------------------------------------------------------------------------
//    XmlReader.h  —— XmlReader / XmlReaderSettings / XmlNodeType / XmlException
//    XmlNode.h    —— XmlDocument / XmlElement / XmlAttribute / XmlNode（DOM）
//    XmlWriter.h  —— XmlWriter / XmlWriterSettings
//    XPath.h      —— XPath / XPathExpression / XPathNodeIterator
//
//  子命名空间
//  --------------------------------------------------------------------------
//    Xml::Linq        —— XDocument / XElement / XAttribute / XName（值语义）
//    Xml::Resolvers   —— XmlResolver / XmlUrlResolver / XmlPreloadedResolver
//    Xml::Schema      —— XmlSchemaSet / XmlSchema / 校验（XSD 1.0 子集）
//    Xml::Serialization —— XmlSerializer<T>（契约驱动的 XML 序列化）
//    Xml::Xsl         —— XslCompiledTransform（XSLT 1.0 子集）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Xml.XmlReader              → Xml::XmlReader
//    System.Xml.XmlDocument            → Xml::XmlDocument
//    System.Xml.XmlElement             → Xml::XmlElement
//    System.Xml.XmlWriter              → Xml::XmlWriter
//    System.Xml.XPath.XPathExpression  → Xml::XPathExpression
//    System.Xml.Linq.XDocument         → Xml::Linq::XDocument
//    System.Xml.XmlResolver            → Xml::Resolvers::XmlResolver
// ============================================================================

#include "XmlReader.h"
#include "XmlNode.h"
#include "XmlWriter.h"
#include "XPath.h"

#include "Linq/XDocument.h"
#include "Resolvers/XmlResolver.h"
#include "Schema/XmlSchema.h"
#include "Serialization/XmlSerializer.h"
#include "Xsl/XslCompiledTransform.h"
#include "MarkupScanPerfKernels.h"
