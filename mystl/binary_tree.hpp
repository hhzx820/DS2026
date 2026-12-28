#ifndef MYSTL_BINARY_TREE_HPP
#define MYSTL_BINARY_TREE_HPP

#include <cstddef>

namespace mystl {

template <class T>
struct BinaryNode {
    T value;
    BinaryNode* left;
    BinaryNode* right;

    explicit BinaryNode(const T& v) : value(v), left(0), right(0) {}
    BinaryNode(const T& v, BinaryNode* l, BinaryNode* r) : value(v), left(l), right(r) {}

    bool is_leaf() const { return left == 0 && right == 0; }
};

// 二叉树：负责结点生命周期，提供前序、中序、后序遍历与高度计算。
template <class T>
class BinaryTree {
public:
    typedef BinaryNode<T> node_type;

    BinaryTree() : root_(0) {}
    explicit BinaryTree(node_type* root) : root_(root) {}

    BinaryTree(const BinaryTree&) = delete;
    BinaryTree& operator=(const BinaryTree&) = delete;

    ~BinaryTree() { clear(); }

    node_type* root() const { return root_; }

    void set_root(node_type* root) {
        if (root_ != root) {
            clear();
            root_ = root;
        }
    }

    node_type* release_root() {
        node_type* root = root_;
        root_ = 0;
        return root;
    }

    void clear() {
        destroy(root_);
        root_ = 0;
    }

    bool empty() const { return root_ == 0; }

    std::size_t size() const { return count_nodes(root_); }
    std::size_t height() const { return height_of(root_); }
    std::size_t leaf_count() const { return count_leaves(root_); }

    template <class Visitor>
    void preorder(Visitor visitor) const {
        preorder_impl(root_, visitor);
    }

    template <class Visitor>
    void inorder(Visitor visitor) const {
        inorder_impl(root_, visitor);
    }

    template <class Visitor>
    void postorder(Visitor visitor) const {
        postorder_impl(root_, visitor);
    }

private:
    static void destroy(node_type* node) {
        if (!node) {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    static std::size_t count_nodes(node_type* node) {
        if (!node) {
            return 0;
        }
        return 1 + count_nodes(node->left) + count_nodes(node->right);
    }

    static std::size_t count_leaves(node_type* node) {
        if (!node) {
            return 0;
        }
        if (node->is_leaf()) {
            return 1;
        }
        return count_leaves(node->left) + count_leaves(node->right);
    }

    static std::size_t height_of(node_type* node) {
        if (!node) {
            return 0;
        }
        std::size_t left_height = height_of(node->left);
        std::size_t right_height = height_of(node->right);
        return 1 + (left_height > right_height ? left_height : right_height);
    }

    template <class Visitor>
    static void preorder_impl(node_type* node, Visitor& visitor) {
        if (!node) {
            return;
        }
        visitor(node);
        preorder_impl(node->left, visitor);
        preorder_impl(node->right, visitor);
    }

    template <class Visitor>
    static void inorder_impl(node_type* node, Visitor& visitor) {
        if (!node) {
            return;
        }
        inorder_impl(node->left, visitor);
        visitor(node);
        inorder_impl(node->right, visitor);
    }

    template <class Visitor>
    static void postorder_impl(node_type* node, Visitor& visitor) {
        if (!node) {
            return;
        }
        postorder_impl(node->left, visitor);
        postorder_impl(node->right, visitor);
        visitor(node);
    }

    node_type* root_;
};

} // namespace mystl

#endif
