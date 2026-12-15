#pragma once

// ============================================================================
//  ASL/IO/TempDirectory.h
//  RAII 临时目录（构造即创建、析构即递归删除）
//
//  与 TempFile 的分工：TempFile 管"一个文件"，本模块管"一棵目录树"——
//  解压、编译、跑测试这类需要一堆中间文件的场景，用它可以保证无论正常
//  返回还是异常退出都不留垃圾。
//
//  内容
//  --------------------------------------------------------------------------
//    TempDirectory         —— 唯一命名的临时子目录，析构递归删除；
//                             Combine(name) 拼子路径，Discard() 立即删除；
//                             支持移动语义（转移删除责任）。
//
//  约定
//  --------------------------------------------------------------------------
//  * 目录名 = 前缀 + 进程内序号 + 尝试序号，创建时若已存在自动换名（最多 64 次）；
//  * 递归删除失败不抛异常（析构里不能抛），需要确认删除请显式调用 Discard 后查 Exists；
//  * 父目录必须已存在；默认父目录是系统临时目录。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "Directory.h"
#include "Path.h"

#include <atomic>
#include <cstdio>
#include <utility>

namespace ASL::IO
{
    /// <summary>RAII 临时目录。</summary>
    class TempDirectory final
    {
    private:
        /// <summary>目录路径。</summary>
        String path_;
        /// <summary>是否有效。</summary>
        bool valid_ = false;

        /// <summary>进程内单调序号。</summary>
        [[nodiscard]] static UInt32 NextSequence() noexcept
        {
            static std::atomic<UInt32> counter{0};
            return counter.fetch_add(1, std::memory_order_relaxed) + 1;
        }

    public:
        /// <summary>在系统临时目录创建唯一子目录。</summary>
        TempDirectory()
            : TempDirectory(Path::GetTempPath(), String("xcl-"))
        {}

        /// <summary>在指定父目录创建唯一子目录。</summary>
        /// <param name="parent">父目录（必须已存在）。</param>
        /// <param name="prefix">目录名前缀。</param>
        TempDirectory(const String& parent, const String& prefix)
        {
            // 父目录必须已存在：不在析构时"顺手"留下创建出来的中间目录
            if (parent.IsEmpty() || !Directory::Exists(parent)) { return; }
            for (UInt32 attempt = 0; attempt < 64; ++attempt)
            {
                char buffer[48] = {0};
                std::snprintf(buffer, sizeof(buffer), "%08x%08x",
                              static_cast<unsigned>(NextSequence()),
                              static_cast<unsigned>(attempt * 2654435761u + 1u));
                const String candidate = Path::Combine(parent, prefix + String(buffer));
                if (Directory::Exists(candidate)) { continue; }
                if (!Directory::CreateDirectory(candidate)) { continue; }
                path_ = candidate;
                valid_ = true;
                return;
            }
        }

        /// <summary>析构：递归删除目录树。</summary>
        ~TempDirectory() { Discard(); }

        /// <summary>禁止拷贝。</summary>
        TempDirectory(const TempDirectory&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        TempDirectory& operator=(const TempDirectory&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源对象。</param>
        TempDirectory(TempDirectory&& other) noexcept
            : path_(std::move(other.path_))
            , valid_(other.valid_)
        {
            other.valid_ = false;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        TempDirectory& operator=(TempDirectory&& other) noexcept
        {
            if (this != &other)
            {
                Discard();
                path_ = std::move(other.path_);
                valid_ = other.valid_;
                other.valid_ = false;
            }
            return *this;
        }

        /// <summary>目录路径。</summary>
        /// <returns>路径（无效时为空）。</returns>
        [[nodiscard]] const String& PathText() const noexcept { return path_; }

        /// <summary>是否成功创建且未被删除。</summary>
        /// <returns>可用时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid_; }

        /// <summary>拼出目录内的子路径。</summary>
        /// <param name="name">相对名字。</param>
        /// <returns>完整路径。</returns>
        [[nodiscard]] String Combine(const String& name) const
        {
            return path_.IsEmpty() ? name : Path::Combine(path_, name);
        }

        /// <summary>立即递归删除（幂等）。</summary>
        void Discard() noexcept
        {
            if (valid_ && !path_.IsEmpty()) { (void)Directory::Delete(path_, true); }
            valid_ = false;
        }
    };
}
