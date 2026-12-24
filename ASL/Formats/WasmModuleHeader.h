// ASL/Formats/WasmModuleHeader.h
// WebAssembly 模块头与段表
#ifndef ASL_FORMATS_WASMMODULEHEADER_H
#define ASL_FORMATS_WASMMODULEHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
namespace ASL::Formats
{
    /// <summary>WebAssembly 段。</summary>
    struct WasmSection
    {
        /// <summary>段 ID（1 type、2 import、3 function、10 code、11 data 等）。</summary>
        UInt8 Id = 0;
        /// <summary>负载长度。</summary>
        UInt32 Size = 0;
        /// <summary>负载起始偏移。</summary>
        SizeType PayloadOffset = 0;

        /// <summary>段名（按规范 ID 映射）。</summary>
        /// <returns>静态名称；未知返回 "custom/unknown"。</returns>
        [[nodiscard]] const char* Name() const noexcept
        {
            switch (Id)
            {
            case 0: return "custom";
            case 1: return "type";
            case 2: return "import";
            case 3: return "function";
            case 4: return "table";
            case 5: return "memory";
            case 6: return "global";
            case 7: return "export";
            case 8: return "start";
            case 9: return "element";
            case 10: return "code";
            case 11: return "data";
            case 12: return "datacount";
            default: return "custom/unknown";
            }
        }
    };

    /// <summary>WebAssembly 模块头解析器。</summary>
    class WasmModuleHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WasmModuleHeader() = delete;
        /// <summary>魔法与版本。</summary>
        static constexpr UInt32 Magic = 0x6D736100u;
        /// <summary>当前二进制版本。</summary>
        static constexpr UInt32 Version = 1;
        /// <summary>解析模块头与段表（不解码段内容）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="sections">输出段表（先清空）。</param>
        /// <returns>段个数；头非法返回 0。</returns>
        static SizeType Parse(const Byte* data, SizeType count,
                              Collections::List<WasmSection>& sections)
        {
            sections.Clear();
            sections.Reserve(count);
            if (data == nullptr || count < 8) { return 0; }
            if (Byte(data[0]) != 0x00 || data[1] != 0x61 || data[2] != 0x73 || data[3] != 0x6D)
            {
                return 0;
            }
            if (data[4] != 0x01 || data[5] != 0x00 || data[6] != 0x00 || data[7] != 0x00)
            {
                return 0;
            }
            SizeType offset = 8;
            while (offset < count)
            {
                WasmSection section;
                section.Id = data[offset++];
                UInt32 size = 0;
                if (!ReadLeb128(data, count, offset, size)) { break; }
                if (offset + size > count) { break; }
                section.Size = size;
                section.PayloadOffset = offset;
                sections.PushBack(section);
                offset += size;
            }
            return sections.Count();
        }
        /// <summary>判断缓冲是否为 wasm 模块。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>是 wasm 返回 true。</returns>
        [[nodiscard]] static bool IsWasm(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 4) { return false; }
            return data[0] == 0x00 && data[1] == 0x61 && data[2] == 0x73 && data[3] == 0x6D;
        }
    private:
        /// <summary>读取无符号 LEB128（最多 32 位）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">游标（就地推进）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadLeb128(const Byte* data, SizeType count, SizeType& offset,
                               UInt32& value) noexcept
        {
            value = 0;
            UInt32 shift = 0;
            while (offset < count && shift < 35)
            {
                const Byte byte = data[offset++];
                value |= static_cast<UInt32>(byte & 0x7Fu) << shift;
                shift += 7;
                if ((byte & 0x80u) == 0) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_FORMATS_WASMMODULEHEADER_H
