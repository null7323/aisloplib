#pragma once

// ============================================================================
//  ASL/Text/Text.h
//  Text 门类汇总头
//
//    * Encoding.h            —— UTF-8/16/32 转换、Base32/Base64、Encoding 门面
//    * StringFormat.h        —— String::Format / FormatProvider / StringBuilder
//    * StringAlgorithms.h    —— Trim / Split / Join / Replace 等 Boost.StringAlgo 风格算法
//    * LexicalCast.h         —— Boost.LexicalCast 风格值 ↔ 文本转换
//    * UnicodeString.h       —— U8String / U16String / U32String / WString 互转
//    * Unicode.h             —— UnicodeRanges / Rune / Utf8
//    * RegularExpressions.h  —— Regex / Match / Group
//    * Encodings/            —— HtmlEncoder / JavaScriptEncoder / UrlEncoder
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Text.Encoding           → Text::Encoding
//    System.Text.Rune               → Text::Rune
//    System.Text.Unicode.UnicodeRanges → Text::UnicodeRanges
//    System.Text.RegularExpressions → Text::Regex
//    System.Text.Encodings.Web      → Text::Encodings::HtmlEncoder 等
//    Boost.StringAlgo               → Text::BasicStringAlgorithms<CharT, Traits>
//    Boost.LexicalCast              → Text::LexicalCast / TryLexicalCast
// ============================================================================

#include "Encoding.h"
#include "EncodingDetection.h"
#include "StringFormat.h"
#include "StringAlgorithms.h"
#include "LexicalCast.h"
#include "UnicodeString.h"
#include "Unicode.h"
#include "DisplayWidth.h"
#include "GraphemeClusters.h"
#include "AnsiText.h"
#include "RomanNumeral.h"
#include "Encodings/WebEncoders.h"
#include "RegularExpressions.h"
#include "StringSimilarity.h"
#include "Diff.h"
#include "MarkdownRenderer.h"
#include "SecretMasking.h"
#include "UnifiedDiff.h"
#include "TemplateRenderer.h"
#include "NaturalSort.h"
#include "GlobMatcher.h"
#include "HtmlEntities.h"
#include "PhoneticCodes.h"
#include "Slugify.h"
#include "Eertree.h"
#include "RollingHash.h"
#include "TextRank.h"
#include "Sparkline.h"
#include "UriParser.h"
#include "PorterStemmer.h"
#include "Base91.h"
