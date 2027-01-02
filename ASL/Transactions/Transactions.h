#pragma once

// ============================================================================
//  ASL/Transactions/Transactions.h
//  事务 —— 对应 System.Transactions（Transaction / TransactionScope /
//  CommittableTransaction / IEnlistmentNotification）
//
//  语义
//  --------------------------------------------------------------------------
//  * 环境事务（ambient transaction）：TransactionScope 的可嵌套栈，线程局部；
//      - Required     ：有环境事务就加入，没有就新建；
//      - RequiresNew  ：总是新建，并压栈；
//      - Suppress     ：暂时屏蔽环境事务。
//  * 最外层 Scope 在 Dispose 时结算：只有所有层都 Complete() 且无 Rollback，
//    才依次调用各登记项的 Prepare → Commit；否则 Rollback。
//  * 两阶段提交在单进程内退化为"先 Prepare 全部，再 Commit 全部"；Prepare
//    返回 false 或抛异常 → 整体回滚。
//
//  边界
//  --------------------------------------------------------------------------
//  * 没有分布式事务（MSDTC）、没有隔离级别的真实实现（IsolationLevel 只是
//    元数据，供上层自行约束资源）；
//  * 没有超时强制中止的看门狗线程：Scope 构造时记录截止时间，Complete /
//    Dispose 时检查是否超时（超时即回滚）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "Saga.h"

#include <functional>

namespace ASL::Transactions
{
    // ========================================================================
    //  枚举与异常
    // ========================================================================
    /// <summary>类型 <c>IsolationLevel</c>：职责与用法见下列公开成员。</summary>
    enum class IsolationLevel : UInt8
    {
        /// <summary>枚举值 <c>ReadUncommitted</c>。</summary>
        ReadUncommitted = 0,
        /// <summary>枚举值 <c>ReadCommitted</c>。</summary>
        ReadCommitted = 1,
        /// <summary>枚举值 <c>RepeatableRead</c>。</summary>
        RepeatableRead = 2,
        /// <summary>枚举值 <c>Serializable</c>。</summary>
        Serializable = 3,
        /// <summary>枚举值 <c>Snapshot</c>。</summary>
        Snapshot = 4,
        /// <summary>枚举值 <c>Chaos</c>。</summary>
        Chaos = 5
    };

    /// <summary>类型 <c>TransactionStatus</c>：职责与用法见下列公开成员。</summary>
    enum class TransactionStatus : UInt8
    {
        /// <summary>枚举值 <c>Active</c>。</summary>
        Active = 0,
        /// <summary>枚举值 <c>Committed</c>。</summary>
        Committed = 1,
        /// <summary>枚举值 <c>RolledBack</c>。</summary>
        RolledBack = 2,
        /// <summary>枚举值 <c>Aborted</c>。</summary>
        Aborted = 3,
        /// <summary>枚举值 <c>InDoubt</c>。</summary>
        InDoubt = 4
    };

    /// <summary>类型 <c>TransactionScopeOption</c>：职责与用法见下列公开成员。</summary>
    enum class TransactionScopeOption : UInt8
    {
        /// <summary>枚举值 <c>Required</c>。</summary>
        Required = 0,
        /// <summary>枚举值 <c>RequiresNew</c>。</summary>
        RequiresNew = 1,
        /// <summary>枚举值 <c>Suppress</c>。</summary>
        Suppress = 2
    };

    /// <summary>类型 <c>EnlistmentOptions</c>：职责与用法见下列公开成员。</summary>
    enum class EnlistmentOptions : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>EnlistDuringPrepareRequired</c>。</summary>
        EnlistDuringPrepareRequired = 1
    };

    /// <summary>类型 <c>TransactionException</c>：职责与用法见下列公开成员。</summary>
    class TransactionException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>TransactionException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TransactionException() noexcept
            : Runtime::SystemException(String("Transaction error"))
        {}

        /// <summary>提供 <c>TransactionException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TransactionException(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>TransactionAbortedException</c>：职责与用法见下列公开成员。</summary>
    class TransactionAbortedException : public TransactionException
    {
    public:
        /// <summary>提供 <c>TransactionAbortedException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TransactionAbortedException() noexcept
            : TransactionException(String("The transaction has aborted"))
        {}

        /// <summary>提供 <c>TransactionAbortedException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TransactionAbortedException(String text) noexcept
            : TransactionException(std::move(text))
        {}
    };

    /// <summary>类型 <c>TransactionInDoubtException</c>：职责与用法见下列公开成员。</summary>
    class TransactionInDoubtException : public TransactionException
    {
    public:
        /// <summary>提供 <c>TransactionInDoubtException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TransactionInDoubtException(String text) noexcept
            : TransactionException(std::move(text))
        {}
    };

    // ========================================================================
    //  登记项
    // ========================================================================
    class PreparingEnlistment;

    /// <summary>易失登记项（对应 IEnlistmentNotification）</summary>
    class IEnlistmentNotification
    {
    public:
        /// <summary>提供 <c>~IEnlistmentNotification</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IEnlistmentNotification() = default;

        /// <summary>提供 <c>Prepare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="preparingEnlistment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Prepare(PreparingEnlistment& preparingEnlistment) = 0;
        /// <summary>提供 <c>Commit</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Commit() = 0;
        /// <summary>提供 <c>Rollback</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Rollback() = 0;
        /// <summary>提供 <c>InDoubt</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void InDoubt() {}
    };

    /// <summary>类型 <c>PreparingEnlistment</c>：职责与用法见下列公开成员。</summary>
    class PreparingEnlistment
    {
    public:
        /// <summary>提供 <c>PreparingEnlistment</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="prepared">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PreparingEnlistment(bool& prepared) noexcept
            : preparedFlag(prepared)
        {}

        /// <summary>表示本登记项已准备好；不调用则视为失败</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Prepared() noexcept { preparedFlag = true; }

        /// <summary>主动要求回滚</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ForceRollback() noexcept { preparedFlag = false; }

    private:
        /// <summary>保存 <c>preparedFlag</c> 的状态；类型与取值范围见声明。</summary>
        bool& preparedFlag;
    };

    // ========================================================================
    //  Transaction
    // ========================================================================
    /// <summary>类型 <c>Transaction</c>：职责与用法见下列公开成员。</summary>
    class Transaction
    {
    public:
        /// <summary>提供 <c>Transaction</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Transaction() = default;

        /// <summary>提供 <c>Transaction</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Transaction(IsolationLevel level) noexcept
            : isolation(level)
        {}

        /// <summary>提供 <c>~Transaction</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~Transaction() = default;

        /// <summary>构造 <c>Transaction</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Transaction&amp;</c>。</param>
        Transaction(const Transaction&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Transaction& operator=(const Transaction&) = delete;

        // ---- 环境事务 ------------------------------------------------------
        /// <summary>提供 <c>Current</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Transaction* Current() noexcept { return ambientDepth > 0 ? ambient : nullptr; }

        /// <summary>提供 <c>Status</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TransactionStatus Status() const noexcept { return status; }
        /// <summary>提供 <c>Level</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IsolationLevel Level() const noexcept { return isolation; }
        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept { return status != TransactionStatus::Active; }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name; }
        /// <summary>设置 <c>SetName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetName(const String& value) { name = value; }

        /// <summary>提供 <c>CreationTime</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime CreationTime() const noexcept { return createdAt; }

        // ---- 登记 ----------------------------------------------------------
        /// <summary>函数 <c>EnlistVolatile</c>：按参数完成对应操作。</summary>
        /// <param name="notification">输入参数 <c>notification</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <returns>操作结果。</returns>
        void EnlistVolatile(IEnlistmentNotification* notification,
                            EnlistmentOptions options = EnlistmentOptions::None)
        {
            (void)options;
            if (status != TransactionStatus::Active)
            {
                Runtime::ThrowHelper::Throw<TransactionException>(String("The transaction is not active."));
            }
            if (notification == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("notification");
            }
            volatileEnlistments.PushBack(notification);
        }

        /// <summary>轻量回滚钩子：提交时不调用，回滚时按登记的**逆序**调用</summary>
        DelegateList<void()>::Token EnlistRollback(Delegate<void()> action)
        {
            if (status != TransactionStatus::Active)
            {
                Runtime::ThrowHelper::Throw<TransactionException>(String("The transaction is not active."));
            }
            return rollbackActions.Add(std::move(action));
        }

        /// <summary>取消一个尚未结算的回滚钩子。</summary>
        bool CancelRollback(DelegateList<void()>::Token token)
        {
            return status == TransactionStatus::Active && rollbackActions.Remove(token);
        }

        /// <summary>主动回滚（任何一方都可以发起）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Rollback()
        {
            if (status != TransactionStatus::Active)
            {
                return;
            }
            ApplyRollback();
        }

        /// <summary>提供 <c>EnlistmentCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType EnlistmentCount() const noexcept
        {
            return volatileEnlistments.Count() + rollbackActions.Count();
        }

    protected:
        // ---- 结算（由 Scope / CommittableTransaction 调用）------------------
        /// <summary>提供 <c>CommitInternal</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CommitInternal()
        {
            if (status != TransactionStatus::Active)
            {
                return;
            }
            // 第一阶段：Prepare
            bool prepared = true;
            for (SizeType i = 0; i < volatileEnlistments.Count(); ++i)
            {
                bool ready = false;
                PreparingEnlistment enlistment(ready);
                volatileEnlistments[i]->Prepare(enlistment);
                if (!ready)
                {
                    prepared = false;
                    break;
                }
            }
            if (!prepared)
            {
                ApplyRollback();
                return;
            }

            // 第二阶段：Commit
            for (SizeType i = 0; i < volatileEnlistments.Count(); ++i)
            {
                volatileEnlistments[i]->Commit();
            }
            status = TransactionStatus::Committed;
            volatileEnlistments.Clear();
            rollbackActions.Clear();
        }

        /// <summary>提供 <c>ApplyRollback</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ApplyRollback()
        {
            for (SizeType i = volatileEnlistments.Count(); i > 0; --i)
            {
                volatileEnlistments[i - 1]->Rollback();
            }
            rollbackActions.InvokeReverse();
            status = TransactionStatus::RolledBack;
            volatileEnlistments.Clear();
            rollbackActions.Clear();
        }

        /// <summary>设置 <c>SetStatus</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetStatus(TransactionStatus value) noexcept { status = value; }

        /// <summary>保存 <c>ambient</c> 的状态；类型与取值范围见声明。</summary>
        static thread_local Transaction* ambient;
        /// <summary>保存 <c>ambientDepth</c> 的状态；类型与取值范围见声明。</summary>
        static thread_local SizeType ambientDepth;

        /// <summary>保存 <c>isolation</c> 的状态；类型与取值范围见声明。</summary>
        IsolationLevel isolation = IsolationLevel::ReadCommitted;
        /// <summary>保存 <c>status</c> 的状态；类型与取值范围见声明。</summary>
        TransactionStatus status = TransactionStatus::Active;
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        String name;
        /// <summary>保存 <c>createdAt</c> 的状态；类型与取值范围见声明。</summary>
        DateTime createdAt = DateTime::UtcNow();
        /// <summary>保存 <c>volatileEnlistments</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<IEnlistmentNotification*> volatileEnlistments;
        DelegateList<void()> rollbackActions;

        friend class TransactionScope;
        friend class CommittableTransaction;
    };

    // 环境事务的线程局部状态（头文件里的 static 成员定义需要 inline）
    /// <summary>字段 <c>ambient</c>：保存所属类型的状态。</summary>
    inline thread_local Transaction* Transaction::ambient = nullptr;
    /// <summary>字段 <c>ambientDepth</c>：保存所属类型的状态。</summary>
    inline thread_local SizeType Transaction::ambientDepth = 0;

    // ========================================================================
    //  CommittableTransaction
    // ========================================================================
    /// <summary>类型 <c>CommittableTransaction</c>：职责与用法见下列公开成员。</summary>
    class CommittableTransaction final : public Transaction
    {
    public:
        /// <summary>提供 <c>CommittableTransaction</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        CommittableTransaction() = default;

        /// <summary>提供 <c>CommittableTransaction</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CommittableTransaction(IsolationLevel level)
            : Transaction(level)
        {}

        /// <summary>显式提交（Scope 之外使用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Commit()
        {
            CommitInternal();
            if (Status() == TransactionStatus::RolledBack)
            {
                Runtime::ThrowHelper::Throw<TransactionAbortedException>();
            }
        }

        /// <summary>提供 <c>RollbackTransaction</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RollbackTransaction() { Rollback(); }
    };

    // ========================================================================
    //  TransactionScope
    //
    //  约定：与 .NET 一致，Scope 是"乐观"的——不调用 Complete() 就回滚。
    //  C++ 没有 using 语句，但 RAII 的语义正好对应：
    //      {
    //          TransactionScope scope;
    //          ... 干活 ...
    //          scope.Complete();
    //      }   // 析构时提交
    // ========================================================================
    /// <summary>类型 <c>TransactionScope</c>：职责与用法见下列公开成员。</summary>
    class TransactionScope
    {
    public:
        /// <summary>提供 <c>TransactionScope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TransactionScope()
            : TransactionScope(TransactionScopeOption::Required)
        {}

        /// <summary>提供 <c>TransactionScope</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="option">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit TransactionScope(TransactionScopeOption option)
            : previous(Transaction::ambient)
            , previousDepth(Transaction::ambientDepth)
        {
            switch (option)
            {
            case TransactionScopeOption::Suppress:
                Transaction::ambient = nullptr;
                Transaction::ambientDepth = 0;
                owned = nullptr;
                break;
            case TransactionScopeOption::RequiresNew:
                owned = new CommittableTransaction();
                Transaction::ambient = owned;
                Transaction::ambientDepth = 1;
                break;
            case TransactionScopeOption::Required:
            default:
                if (Transaction::ambient != nullptr)
                {
                    owned = nullptr;   // 加入现有事务
                    ++Transaction::ambientDepth;
                }
                else
                {
                    owned = new CommittableTransaction();
                    Transaction::ambient = owned;
                    Transaction::ambientDepth = 1;
                }
                break;
            }
            scopeTransaction = Transaction::ambient;
            deadline = DateTime::UtcNow().AddSeconds(static_cast<Int64>(TimeoutSeconds()));
        }

        /// <summary>提供 <c>TransactionScope</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="option">其类型与用途由方法签名决定。</param>
        /// <param name="level">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TransactionScope(TransactionScopeOption option, IsolationLevel level)
            : previous(Transaction::ambient)
            , previousDepth(Transaction::ambientDepth)
        {
            switch (option)
            {
            case TransactionScopeOption::Suppress:
                Transaction::ambient = nullptr;
                Transaction::ambientDepth = 0;
                owned = nullptr;
                break;
            case TransactionScopeOption::RequiresNew:
                owned = new CommittableTransaction(level);
                Transaction::ambient = owned;
                Transaction::ambientDepth = 1;
                break;
            case TransactionScopeOption::Required:
            default:
                if (Transaction::ambient != nullptr)
                {
                    owned = nullptr;
                    ++Transaction::ambientDepth;
                }
                else
                {
                    owned = new CommittableTransaction(level);
                    Transaction::ambient = owned;
                    Transaction::ambientDepth = 1;
                }
                break;
            }
            scopeTransaction = Transaction::ambient;
            deadline = DateTime::UtcNow().AddSeconds(static_cast<Int64>(TimeoutSeconds()));
        }

        /// <summary>构造 <c>TransactionScope</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TransactionScope&amp;</c>。</param>
        TransactionScope(const TransactionScope&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TransactionScope& operator=(const TransactionScope&) = delete;

        /// <summary>提供 <c>~TransactionScope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~TransactionScope() { Dispose(); }

        /// <summary>标记本层成功；最外层析构时才真正提交</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complete()
        {
            if (disposed)
            {
                Runtime::ThrowHelper::Throw<TransactionException>(String("The transaction scope has already completed."));
            }
            if (DateTime::UtcNow() > deadline)
            {
                completed = false;
                timedOut = true;
                return;
            }
            completed = true;
        }

        /// <summary>
        /// 当前作用域里的事务（可能是加入的父事务）。
        /// 注意：不能直接读 Transaction::ambient —— 内层 RequiresNew 会把它换掉，
        /// 那样外层 scope 读到的就是别人的事务了。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Transaction* Current() const noexcept { return scopeTransaction; }

        /// <summary>判断 <c>IsComplete</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsComplete() const noexcept { return completed; }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose()
        {
            if (disposed)
            {
                return;
            }
            disposed = true;

            const bool isOutermost = (owned != nullptr);

            if (isOutermost && owned != nullptr)
            {
                if (!completed || timedOut || scopeTransaction == nullptr)
                {
                    owned->Rollback();
                }
                else
                {
                    owned->CommitInternal();
                }
                delete owned;
                owned = nullptr;
            }
            else if (!isOutermost && !completed && scopeTransaction != nullptr)
            {
                // 内层没 Complete：整个环境事务作废
                scopeTransaction->Rollback();
            }

            Transaction::ambient = previous;
            Transaction::ambientDepth = previousDepth;
        }

        /// <summary>判断当前对象是否具有 <c>HasTimedOut</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasTimedOut() const noexcept { return timedOut; }

        /// <summary>设置 <c>SetTimeoutSeconds</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="seconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetTimeoutSeconds(Int32 seconds) noexcept
        {
            timeoutSeconds = seconds <= 0 ? 0 : seconds;
            deadline = DateTime::UtcNow().AddSeconds(static_cast<Int64>(timeoutSeconds));
        }

        /// <summary>提供 <c>TimeoutSeconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 TimeoutSeconds() const noexcept { return timeoutSeconds; }

    private:
        /// <summary>保存 <c>previous</c> 的状态；类型与取值范围见声明。</summary>
        Transaction* previous = nullptr;
        /// <summary>保存 <c>previousDepth</c> 的状态；类型与取值范围见声明。</summary>
        SizeType previousDepth = 0;
        /// <summary>保存 <c>owned</c> 的状态；类型与取值范围见声明。</summary>
        CommittableTransaction* owned = nullptr;
        /// <summary>保存 <c>scopeTransaction</c> 的状态；类型与取值范围见声明。</summary>
        Transaction* scopeTransaction = nullptr;
        /// <summary>保存 <c>deadline</c> 的状态；类型与取值范围见声明。</summary>
        DateTime deadline;
        /// <summary>保存 <c>timeoutSeconds</c> 的状态；类型与取值范围见声明。</summary>
        Int32 timeoutSeconds = 60;
        /// <summary>保存 <c>completed</c> 的状态；类型与取值范围见声明。</summary>
        bool completed = false;
        /// <summary>保存 <c>disposed</c> 的状态；类型与取值范围见声明。</summary>
        bool disposed = false;
        /// <summary>保存 <c>timedOut</c> 的状态；类型与取值范围见声明。</summary>
        bool timedOut = false;
    };

}  // namespace ASL::Transactions

// 补偿事务（Saga）与环境事务是两种不同的取舍，放在同一门类下并列提供
#include "WalPerfKernels.h"
