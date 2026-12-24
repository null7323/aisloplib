#pragma once

// ============================================================================
//  ASL/Algorithms/MerkleTree.h
//  MerkleTree —— 泛型默克尔树（哈希由调用方提供）与包含证明
//
//  设计要点
//  --------------------------------------------------------------------------
//  * HashType 固定为 UInt64；THash 只需形如 `UInt64 operator()(StringView)`，
//    即 std::hash<StringView> 风格的回调，从而不绑定任何具体哈希算法；
//  * 叶子哈希 = hasher(leaf)；节点配对数为奇数时复制最后一个；
//  * 内部节点哈希 = hasher("<left十进制>:<right十进制>")，只复用同一个回调；
//  * Proof 产出 {"index":n,"siblings":["<十进制哈希>", ...]}，siblings 自底
//    向上，每项是该层兄弟节点的哈希字符串；
//  * Verify 逐层重组，index 的奇偶决定拼接顺序；不抛异常，
//    结构/类型/范围/数值错误一律返回 false；
//  * 空叶列表时根为 hasher("")（空 StringView），不保存任何层数据。
//
//  用法
//  --------------------------------------------------------------------------
//      ASL::Algorithms::MerkleTree<> tree;
//      ASL::Collections::List<ASL::String> leaves;
//      leaves.PushBack("a");
//      leaves.PushBack("b");
//      leaves.PushBack("c");
//      tree.Build(leaves);
//      auto proof = tree.Proof(2);
//      bool ok = tree.Verify(tree.Root(), 2, "c", proof);
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"

#include <functional>
#include <string_view>

namespace ASL::Algorithms
{
    /// <summary>
    /// 默认哈希器：把 StringView 交给 std::hash&lt;std::string_view&gt;，返回 UInt64。
    /// 调用方可传入自己的 THash 来替换任何具体哈希算法。
    /// </summary>
    struct MerkleTreeDefaultHash final
    {
        /// <summary>计算只读视图的 64 位哈希。</summary>
        /// <param name="value">待哈希的只读视图。</param>
        /// <returns>UInt64 哈希值。</returns>
        [[nodiscard]] UInt64 operator()(StringView value) const noexcept
        {
            return static_cast<UInt64>(std::hash<std::string_view>{}(value.ToStdView()));
        }
    };

    /// <summary>泛型默克尔树，支持包含证明的生成与校验。</summary>
    /// <typeparam name="THash">
    /// 可调用对象，签名满足 `UInt64 operator()(StringView) const`；
    /// 默认是 <see cref="MerkleTreeDefaultHash"/>。
    /// </typeparam>
    template <typename THash = MerkleTreeDefaultHash>
    class MerkleTree final
    {
    public:
        /// <summary>哈希值类型，固定为 UInt64。</summary>
        using HashType = UInt64;

        /// <summary>构造空树，语义等同于以空叶列表调用 Build。</summary>
        /// <param name="hasher">哈希回调，须可默认构造或显式传入。</param>
        explicit MerkleTree(THash hasher = THash{})
            : hasher_(hasher)
        {
            root_ = hasher_(StringView());
        }

        /// <summary>由叶子列表重建整棵树，覆盖旧内容；不抛异常。</summary>
        /// <param name="leaves">叶子文本列表；为空时根为 hasher("")。</param>
        void Build(const Collections::List<String>& leaves)
        {
            layers_.Clear();
            leafCount_ = leaves.Count();
            if (leafCount_ == 0)
            {
                root_ = hasher_(StringView());
                return;
            }

            {
                Collections::List<HashType>& level = layers_.EmplaceBack();
                level.Reserve(leafCount_);
                for (SizeType i = 0; i < leafCount_; ++i)
                {
                    level.PushBack(hasher_(leaves[i].View()));
                }
            }

            while (layers_.Back().Count() > 1)
            {
                const SizeType previousIndex = layers_.Count() - 1;
                const SizeType previousCount = layers_[previousIndex].Count();
                const SizeType nextCount = (previousCount + 1) / 2;

                // EmplaceBack 可能使外层 List 扩容，故 previous 必须在之后再取。
                Collections::List<HashType>& level = layers_.EmplaceBack();
                level.Reserve(nextCount);
                const Collections::List<HashType>& previous = layers_[previousIndex];

                for (SizeType i = 0; i < nextCount; ++i)
                {
                    const HashType left = previous[i * 2];
                    const HashType right = (i * 2 + 1 < previousCount)
                        ? previous[i * 2 + 1]
                        : left; // 奇数节点复制最后一个
                    level.PushBack(Combine(left, right));
                }
            }

            root_ = layers_.Back()[0];
        }

        /// <summary>取当前树根哈希。</summary>
        /// <returns>根哈希；空树为 hasher("")。</returns>
        [[nodiscard]] HashType Root() const
        {
            return root_;
        }

        /// <summary>取叶子数量。</summary>
        /// <returns>最近一次 Build 的叶子数。</returns>
        [[nodiscard]] SizeType LeafCount() const noexcept
        {
            return leafCount_;
        }

        /// <summary>
        /// 生成第 index 个叶子的包含证明：
        /// {"index":n,"siblings":["&lt;十进制哈希&gt;", ...]}。
        /// 越界 index 不抛异常，返回带空 siblings 的合法对象。
        /// </summary>
        /// <param name="index">叶子下标。</param>
        /// <returns>证明 JSON 对象。</returns>
        [[nodiscard]] Serialization::JsonValue Proof(SizeType index) const
        {
            Serialization::JsonValue proof = Serialization::JsonValue::MakeObject();
            proof.Set("index", Serialization::JsonValue(static_cast<UInt64>(index)));

            Serialization::JsonValue siblings = Serialization::JsonValue::MakeArray();
            if (index < leafCount_)
            {
                SizeType cursor = index;
                const SizeType levelCount = layers_.Count();
                for (SizeType level = 0; level + 1 < levelCount; ++level)
                {
                    const Collections::List<HashType>& nodes = layers_[level];
                    SizeType siblingIndex = (cursor % 2 == 0) ? cursor + 1 : cursor - 1;
                    if (siblingIndex >= nodes.Count())
                    {
                        // 奇数层的末节点与其副本配对，兄弟即自身。
                        siblingIndex = nodes.Count() - 1;
                    }
                    siblings.Add(Serialization::JsonValue(HashToString(nodes[siblingIndex])));
                    cursor /= 2;
                }
            }
            proof.Set("siblings", siblings);
            return proof;
        }

        /// <summary>
        /// 校验包含证明：自底向上逐层重组，index 的奇偶决定拼接顺序。
        /// 不抛异常；结构、类型、范围或数值错误一律返回 false。
        /// </summary>
        /// <param name="root">期望的根哈希。</param>
        /// <param name="index">叶子下标。</param>
        /// <param name="leaf">叶子文本。</param>
        /// <param name="proof">由 <see cref="Proof"/> 产生的证明。</param>
        /// <returns>证明有效且重组结果等于 root 时为 true。</returns>
        [[nodiscard]] bool Verify(const HashType& root, SizeType index, const String& leaf,
                                  const Serialization::JsonValue& proof) const
        {
            if (!proof.IsObject())
            {
                return false;
            }
            const Serialization::JsonValue* indexValue = proof.Find("index");
            const Serialization::JsonValue* siblings = proof.Find("siblings");
            if (indexValue == nullptr || siblings == nullptr ||
                !indexValue->IsNumber() || !siblings->IsArray())
            {
                return false;
            }
            if (indexValue->AsUnsignedInteger() != static_cast<UInt64>(index))
            {
                return false;
            }
            if (index >= leafCount_ || layers_.Count() == 0)
            {
                return false;
            }

            const SizeType levelCount = layers_.Count() - 1; // 根层不产生兄弟
            if (siblings->Count() != levelCount)
            {
                return false;
            }

            HashType current = hasher_(leaf.View());
            SizeType cursor = index;
            for (SizeType level = 0; level < levelCount; ++level)
            {
                const Serialization::JsonValue& item = (*siblings)[level];
                if (!item.IsString())
                {
                    return false;
                }
                HashType sibling = 0;
                if (!TryParseDecimal(item.StringValue().View(), sibling))
                {
                    return false;
                }
                current = (cursor % 2 == 0) ? Combine(current, sibling) : Combine(sibling, current);
                cursor /= 2;
            }
            return current == root;
        }

    private:
        /// <summary>把哈希值转成十进制字符串（Proof 的存储格式）。</summary>
        /// <param name="value">哈希值。</param>
        /// <returns>十进制文本。</returns>
        [[nodiscard]] static String HashToString(HashType value)
        {
            StringBuilder builder;
            builder.Append(value);
            return builder.ToStringMove();
        }

        /// <summary>解析十进制哈希字符串；非法字符或溢出返回 false。</summary>
        /// <param name="text">十进制文本。</param>
        /// <param name="output">解析结果。</param>
        /// <returns>解析成功为 true。</returns>
        [[nodiscard]] static bool TryParseDecimal(StringView text, HashType& output) noexcept
        {
            if (text.IsEmpty())
            {
                return false;
            }
            const HashType maximum = static_cast<HashType>(-1);
            HashType value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9')
                {
                    return false;
                }
                const HashType digit = static_cast<HashType>(c - '0');
                if (value > (maximum - digit) / 10)
                {
                    return false;
                }
                value = value * 10 + digit;
            }
            output = value;
            return true;
        }

        /// <summary>用同一个回调把两个子哈希合并成父哈希。</summary>
        /// <param name="left">左子哈希。</param>
        /// <param name="right">右子哈希。</param>
        /// <returns>父节点哈希。</returns>
        [[nodiscard]] HashType Combine(HashType left, HashType right) const
        {
            StringBuilder builder;
            builder.Append(left);
            builder.Append(':');
            builder.Append(right);
            const String text = builder.ToString();
            return hasher_(text.View());
        }

        /// <summary>哈希回调。</summary>
        THash hasher_;
        /// <summary>自底向上的各层节点哈希；最后一层只含根。</summary>
        Collections::List<Collections::List<HashType>> layers_;
        /// <summary>叶子数量。</summary>
        SizeType leafCount_ = 0;
        /// <summary>缓存的根哈希。</summary>
        HashType root_ = 0;
    };
}
