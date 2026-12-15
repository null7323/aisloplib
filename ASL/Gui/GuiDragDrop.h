#pragma once

// ============================================================================
//  ASL/Gui/GuiDragDrop.h
//  拖放辅助工具（核心状态机在 UiSurface / UiElement 里，见 Gui.h）
//
//  用法（与 WPF 的对应关系）
//  --------------------------------------------------------------------------
//      // 目标：AllowDrop = true，并覆写 OnDragEnter/OnDragOver/OnDrop
//      zone->AllowDrop = true;
//      // 源：按下后开始拖拽
//      surface.StartDrag(DragDrop::Text(String("row 3")), DragDropEffects::Copy, source);
//      // 移动超过 DragThreshold 自动进入拖拽态；松手时派发 OnDrop；
//      // Esc 取消；surface.DragCompleted 拿到最终效果。
//
//  本头只提供纯函数级别的便利：构造数据、效果求交、效果名（调试输出用）。
// ============================================================================

#include "Gui.h"

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Gui::DragDrop
{
    /// <summary>构造文本拖拽数据。</summary>
    /// <param name="text">文本载荷。</param>
    /// <param name="format">格式名。</param>
    /// <returns>数据。</returns>
    [[nodiscard]] inline GuiDragData MakeText(String text, String format = String("text"))
    {
        GuiDragData data;
        data.Text = std::move(text);
        data.Format = std::move(format);
        return data;
    }

    /// <summary>求两个效果集合的交集（源允许 ∩ 目标接受）。</summary>
    /// <param name="left">第一个集合。</param>
    /// <param name="right">第二个集合。</param>
    /// <returns>交集。</returns>
    [[nodiscard]] inline DragDropEffects Common(DragDropEffects left, DragDropEffects right) noexcept
    {
        return static_cast<DragDropEffects>(static_cast<UInt32>(left) & static_cast<UInt32>(right));
    }

    /// <summary>效果是否为空。</summary>
    /// <param name="effects">效果集合。</param>
    /// <returns>为空返回 true。</returns>
    [[nodiscard]] inline bool IsNone(DragDropEffects effects) noexcept
    {
        return effects == DragDropEffects::None;
    }

    /// <summary>效果名（"Copy"/"Move"/"Link"/"None"，组合用 | 连接）。</summary>
    /// <param name="effects">效果集合。</param>
    /// <returns>可读文本。</returns>
    [[nodiscard]] inline String Name(DragDropEffects effects)
    {
        if (IsNone(effects)) { return String("None"); }
        String result;
        const auto append = [&result](const char* name)
        {
            if (!result.IsEmpty()) { result.PushBack('|'); }
            result.Append(StringView(name));
        };
        if (HasDragEffect(effects, DragDropEffects::Copy)) { append("Copy"); }
        if (HasDragEffect(effects, DragDropEffects::Move)) { append("Move"); }
        if (HasDragEffect(effects, DragDropEffects::Link)) { append("Link"); }
        return result;
    }
}  // namespace ASL::Gui::DragDrop
