#pragma once

// ============================================================================
//  ASL/Serialization/Serialization.h
//  序列化模块汇总头
//
//    * Json.h            —— JSON 值模型、解析器、写出器
//    * JsonSerializer.h  —— 反射 <-> JSON 的桥（ToJson / FromJson / ToJsonText）
//    * Json/JsonNode.h   —— 可变 DOM（JsonNode / JsonObject / JsonArray / JsonPrimitive）
//    * Utf8JsonWriter.h  —— 流式写出（不建 DOM；可写内存也可写 Stream）
//    * Utf8JsonReader.h  —— 流式读取（token 级、零拷贝、严格校验）
//    * JsonSchema.h      —— JSON Schema 校验（Draft 2020-12 常用子集，
//                           含 $ref / 组合关键字 / 完整错误路径）
// ============================================================================

#include "Json.h"
#include "JsonConverter.h"
#include "JsonDocument.h"
#include "JsonSchema.h"
#include "JsonSerializer.h"
#include "Json/JsonNode.h"
#include "Json/JsonCanonical.h"
#include "Utf8JsonWriter.h"
#include "Utf8JsonReader.h"
#include "Protobuf.h"
#include "JsonPatch.h"
