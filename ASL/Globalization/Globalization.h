#pragma once

// ============================================================================
//  ASL/Globalization/Globalization.h
//  Globalization 门类汇总头（对应 System.Globalization 的常用子集）
//
//    * CultureInfo.h —— CultureInfo / NumberFormatInfo / DateTimeFormatInfo /
//                       TextInfo / CompareInfo / CompareOptions
//    * StringInfo.h  —— StringInfo（文本元素）/ IdnMapping（Punycode 域名）
//    * RegionInfo.h  —— RegionInfo（ISO 3166 地区 + 货币元数据）
//    * ISOWeek.h     —— ISO 8601 周编号（GetWeekOfYear / GetYear / ToDateTime）
//    * Iban.h        —— Iban（ISO 13616 银行账号：TryParse / IsValid /
//                        ComputeCheckDigits / Format / PrintFormat）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    CultureInfo        → Globalization::CultureInfo
//    NumberFormatInfo   → Globalization::NumberFormatInfo
//    DateTimeFormatInfo → Globalization::DateTimeFormatInfo
//    TextInfo           → Globalization::TextInfo
//    CompareInfo        → Globalization::CompareInfo
//    CompareOptions     → Globalization::CompareOptions（含 .NET 10 的
//                         NumericOrdering）
//
//  本库补充（.NET 没有对应类型）
//  --------------------------------------------------------------------------
//    PluralRules —— CLDR 复数类别（zero/one/two/few/many/other），
//                   覆盖 zh/ja/ko/en/de/fr/ru/uk/pl/cs/ar/lt/lv/ro 等规则
// ============================================================================

#include "CultureInfo.h"
#include "PluralRules.h"
#include "Calendar.h"
#include "ISOWeek.h"
#include "JulianDay.h"
#include "Iban.h"
#include "NumberSpelling.h"
#include "PhoneNumber.h"
#include "RegionInfo.h"
#include "StringInfo.h"
#include "LocaleFallback.h"
#include "AddressFormat.h"
#include "Tzif.h"
#include "PosixTz.h"
#include "Bcp47.h"
#include "LocaleTextPerfKernels.h"
