// ============================================================================
//  ASL/Dynamic/DynamicPathFast.h
//  预编译动态值路径：一次解析段序列，多次零字符串分配求值
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  模板渲染、查询管道与配置热更新会反复按同一路径（如 "user.items[0].name"）
//  访问动态值。每次解析路径都要扫描字符、拆分点号与方括号并构造临时字符串；
//  本文件把路径预编译成段列表（对象键或数组下标），求值时只做指针跳转与
//  已缓存键的比较，失败不修改输出指针，适合循环或高并发读。
// ============================================================================
#ifndef ASL_DYNAMIC_DYNAMICPATHFAST_H
#define ASL_DYNAMIC_DYNAMICPATHFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "DynamicCoercion.h"

namespace ASL::Dynamic
{
    /// <summary>动态值路径预编译器与求值器。</summary>
    class DynamicPathFast final
    {
    public:
        /// <summary>路径中的单个段：对象键名或数组下标。</summary>
        struct Segment
        {
            /// <summary>对象键名（IsIndex 为 false 时有效）。</summary>
            String Name;
            /// <summary>数组下标（IsIndex 为 true 时有效）。</summary>
            SizeType Index = 0;
            /// <summary>true 表示数组下标段，false 表示对象键段。</summary>
            bool IsIndex = false;
        };

        /// <summary>编译后的路径段序列。</summary>
        struct CompiledPath
        {
            /// <summary>按访问顺序排列的段列表。</summary>
            Collections::List<Segment> Segments;

            /// <summary>是否为空路径（直接代表根值）。</summary>
            /// <returns>无段时返回 true。</returns>
            [[nodiscard]] bool IsEmpty() const noexcept { return Segments.IsEmpty(); }
        };

        /// <summary>静态类，禁止实例化。</summary>
        DynamicPathFast() = delete;

        /// <summary>把路径文本编译为段序列。</summary>
        /// <param name="path">路径文本，支持 "a.b[0].c" 语法；空串表示根值。</param>
        /// <param name="output">成功时写入编译结果；失败保持不变。</param>
        /// <param name="error">可选：失败时写入原因说明。</param>
        /// <returns>路径合法返回 true；空段、非法括号或未闭合括号返回 false。</returns>
        static bool Compile(StringView path, CompiledPath& output,
                             String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            CompiledPath compiled;
            SizeType pos = 0;
            while (pos < path.Length())
            {
                if (path[pos] == '.')
                {
                    if (error != nullptr) { *error = String("empty path segment"); }
                    return false;
                }
                if (path[pos] == '[')
                {
                    if (!ParseIndex(path, pos, compiled, error)) { return false; }
                    continue;
                }
                const SizeType start = pos;
                while (pos < path.Length() && path[pos] != '.' && path[pos] != '[' &&
                       path[pos] != ']')
                {
                    ++pos;
                }
                if (pos == start)
                {
                    if (error != nullptr) { *error = String("empty path segment"); }
                    return false;
                }
                Segment segment;
                segment.Name = String(path.SubView(start, pos - start));
                compiled.Segments.PushBack(std::move(segment));
                if (pos < path.Length() && path[pos] == '.')
                {
                    ++pos;
                    if (pos >= path.Length())
                    {
                        if (error != nullptr) { *error = String("trailing dot"); }
                        return false;
                    }
                }
                else if (pos < path.Length() && path[pos] == ']')
                {
                    if (error != nullptr) { *error = String("unexpected ]"); }
                    return false;
                }
            }
            output = std::move(compiled);
            return true;
        }

        /// <summary>按预编译路径在动态值中查找子值。</summary>
        /// <param name="root">根动态值。</param>
        /// <param name="path">已编译路径。</param>
        /// <param name="output">命中时写入值指针；未命中保持不变。</param>
        /// <returns>路径存在返回 true。</returns>
        [[nodiscard]] static bool TryGet(const DynamicValue& root,
                                          const CompiledPath& path,
                                          const DynamicValue*& output) noexcept
        {
            const DynamicValue* current = &root;
            for (SizeType i = 0; i < path.Segments.Count(); ++i)
            {
                const Segment& segment = path.Segments[i];
                if (segment.IsIndex)
                {
                    if (!current->IsArray() || segment.Index >= current->Count())
                    {
                        return false;
                    }
                    current = &(*current)[segment.Index];
                }
                else
                {
                    if (!current->IsObject()) { return false; }
                    const DynamicValue* next = current->Find(segment.Name.Data());
                    if (next == nullptr) { return false; }
                    current = next;
                }
            }
            output = current;
            return true;
        }

    private:
        static bool ParseIndex(StringView path, SizeType& pos, CompiledPath& compiled,
                                String* error)
        {
            ++pos;   // 跳过 '['
            const SizeType digitsStart = pos;
            SizeType index = 0;
            while (pos < path.Length() && path[pos] >= '0' && path[pos] <= '9')
            {
                index = index * 10 + static_cast<SizeType>(path[pos] - '0');
                ++pos;
            }
            if (pos == digitsStart || pos >= path.Length() || path[pos] != ']')
            {
                if (error != nullptr) { *error = String("invalid index segment"); }
                return false;
            }
            ++pos;   // 跳过 ']'
            Segment segment;
            segment.IsIndex = true;
            segment.Index = index;
            compiled.Segments.PushBack(std::move(segment));
            if (pos < path.Length() && path[pos] == '.')
            {
                ++pos;
                if (pos >= path.Length())
                {
                    if (error != nullptr) { *error = String("trailing dot"); }
                    return false;
                }
            }
            else if (pos < path.Length() && path[pos] == '[')
            {
                // 连续下标（如 a[0][1]）允许，下一轮循环继续解析
            }
            else if (pos < path.Length() && path[pos] != ']')
            {
                // 下标后直接跟键名不合法，要求点号或另一个下标
                if (error != nullptr) { *error = String("missing dot after index"); }
                return false;
            }
            return true;
        }
    };
}  // namespace ASL::Dynamic

#endif  // ASL_DYNAMIC_DYNAMICPATHFAST_H
