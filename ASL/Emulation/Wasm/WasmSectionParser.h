#pragma once

// ============================================================================
//  ASL/Emulation/Wasm/WasmSectionParser.h
//  WebAssembly 二进制模块段布局解析 —— 段目录、负载偏移与合法性校验
//
//  解析内容
//  --------------------------------------------------------------------------
//  * 校验 8 字节头（魔数 00 61 73 6d，版本 1）；
//  * 逐段读取 id、LEB128 负载长度与负载区间，记录负载起始偏移与长度；
//  * 段 id 必须在 0..12 内；非 custom 段不允许重复；
//    1–11 段须按 id 升序出现（data-count=12 按规范可位于 code 之前，不参与
//    升序检查，仅参与去重）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  头非法、段 id 未知、段重复或乱序、长度编码非法、负载截断时返回 false，
//  输出布局保持不变并在 error 写入原因。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "Leb128.h"

#include <vector>

namespace ASL::Emulation::Wasm
{
    /// <summary>单个 WebAssembly 段的布局信息。</summary>
    struct WasmSectionInfo final
    {
        /// <summary>段 id（0 custom，1 type，2 import，3 function，4 table，5 memory，6 global，7 export，8 start，9 element，10 code，11 data，12 data-count）。</summary>
        UInt8 Id = 0;
        /// <summary>段名称。</summary>
        String Name;
        /// <summary>负载起始字节偏移。</summary>
        SizeType PayloadOffset = 0;
        /// <summary>负载字节长度。</summary>
        SizeType PayloadLength = 0;
    };

    /// <summary>WebAssembly 模块段布局。</summary>
    struct WasmModuleLayout final
    {
        /// <summary>解析是否成功。</summary>
        bool Valid = false;
        /// <summary>模块版本号（固定为 1）。</summary>
        UInt32 Version = 0;
        /// <summary>模块总字节数。</summary>
        SizeType TotalBytes = 0;
        /// <summary>按出现顺序排列的段信息。</summary>
        Collections::List<WasmSectionInfo> Sections;
    };

    /// <summary>WebAssembly 段布局解析器。</summary>
    class WasmSectionParser final
    {
    public:
        /// <summary>取段 id 对应的标准名称。</summary>
        /// <param name="id">段 id。</param>
        /// <returns>段名；未知 id 返回 "unknown"。</returns>
        [[nodiscard]] static String SectionName(UInt8 id)
        {
            switch (id)
            {
            case 0: return String("custom");
            case 1: return String("type");
            case 2: return String("import");
            case 3: return String("function");
            case 4: return String("table");
            case 5: return String("memory");
            case 6: return String("global");
            case 7: return String("export");
            case 8: return String("start");
            case 9: return String("element");
            case 10: return String("code");
            case 11: return String("data");
            case 12: return String("data-count");
            default: return String("unknown");
            }
        }

        /// <summary>解析字节缓冲区中的 WebAssembly 段布局。</summary>
        /// <param name="bytes">字节起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="output">输出：布局；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* bytes, SizeType size,
                                        WasmModuleLayout& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (bytes == nullptr || size < 8)
            {
                return Fail(error, "truncated wasm header");
            }
            if (bytes[0] != 0x00 || bytes[1] != 0x61 || bytes[2] != 0x73 || bytes[3] != 0x6d)
            {
                return Fail(error, "invalid wasm magic");
            }
            const UInt32 version = static_cast<UInt32>(bytes[4]) |
                                   (static_cast<UInt32>(bytes[5]) << 8) |
                                   (static_cast<UInt32>(bytes[6]) << 16) |
                                   (static_cast<UInt32>(bytes[7]) << 24);
            if (version != 1)
            {
                return Fail(error, "unsupported wasm version");
            }
            WasmModuleLayout layout;
            layout.Valid = true;
            layout.Version = version;
            std::vector<UInt8> seen(13, 0);
            UInt8 lastStandard = 0;
            SizeType cursor = 8;
            while (cursor < size)
            {
                const UInt8 id = bytes[cursor++];
                if (id > 12)
                {
                    String message("unknown section id: ");
                    AppendNumber(message, id);
                    return Fail(error, message);
                }
                String name = SectionName(id);
                if (id != 0)
                {
                    if (seen[id] != 0)
                    {
                        return Fail(error, String("duplicate section: ") + name);
                    }
                    seen[id] = 1;
                    if (id <= 11)
                    {
                        if (id < lastStandard)
                        {
                            return Fail(error, String("section out of order: ") + name);
                        }
                        lastStandard = id;
                    }
                }
                SizeType consumed = 0;
                UInt32 payloadLength = 0;
                if (!Leb128::DecodeUInt32(bytes + cursor, size - cursor,
                                          consumed, payloadLength) || consumed == 0)
                {
                    return Fail(error, "invalid section length");
                }
                cursor += consumed;
                if (static_cast<SizeType>(payloadLength) > size - cursor)
                {
                    return Fail(error, "truncated section payload");
                }
                WasmSectionInfo info;
                info.Id = id;
                info.Name = std::move(name);
                info.PayloadOffset = cursor;
                info.PayloadLength = static_cast<SizeType>(payloadLength);
                layout.Sections.PushBack(std::move(info));
                cursor += static_cast<SizeType>(payloadLength);
            }
            layout.TotalBytes = cursor;
            output = std::move(layout);
            return true;
        }

        /// <summary>解析 String 缓冲区中的 WebAssembly 字节。</summary>
        /// <param name="bytes">原始字节文本。</param>
        /// <param name="output">输出：布局；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(const String& bytes, WasmModuleLayout& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            return Parse(reinterpret_cast<const UInt8*>(bytes.Data()), bytes.Length(),
                         output, error);
        }

        /// <summary>按 id 查找首个匹配段。</summary>
        /// <param name="layout">模块布局。</param>
        /// <param name="id">段 id。</param>
        /// <returns>命中段指针；未找到返回 nullptr。</returns>
        [[nodiscard]] static const WasmSectionInfo* Find(const WasmModuleLayout& layout,
                                                         UInt8 id) noexcept
        {
            for (SizeType i = 0; i < layout.Sections.Count(); ++i)
            {
                if (layout.Sections[i].Id == id) { return &layout.Sections[i]; }
            }
            return nullptr;
        }

        /// <summary>统计指定 id 的段数量（custom 段可能多个）。</summary>
        /// <param name="layout">模块布局。</param>
        /// <param name="id">段 id。</param>
        /// <returns>段数量。</returns>
        [[nodiscard]] static SizeType Count(const WasmModuleLayout& layout, UInt8 id) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i < layout.Sections.Count(); ++i)
            {
                if (layout.Sections[i].Id == id) { ++count; }
            }
            return count;
        }

    private:
        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="message">错误文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const String& message)
        {
            if (error != nullptr) { *error = message; }
            return false;
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendNumber(String& output, UInt8 value)
        {
            char buffer[4];
            int count = 0;
            UInt8 current = value;
            do
            {
                buffer[count++] = static_cast<char>('0' + current % 10);
                current = static_cast<UInt8>(current / 10);
            } while (current > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Emulation::Wasm
