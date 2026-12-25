#include "tree.hpp"

bool Tree::contains(int id) const noexcept {
    auto node = root_.get();

    while (node && node->id != id) {
        node = id < node->id ? node->left.get() : node->right.get();
    }

    return node != nullptr;
}

std::unique_ptr<Tree::Vertex>& Tree::find_link(int id) {
    auto link = &root_;

    while (*link && (*link)->id != id) {
        link = id < (*link)->id ? &(*link)->left : &(*link)->right;
    }

    return *link;
}

bool Tree::insert(int id) {
    auto& node = find_link(id);
    if (node) {
        return false;
    }

    node = std::make_unique<Vertex>();
    node->id = id;
    return true;
}

bool Tree::remove(int id, const std::function<bool(int)>& available) {
    auto& node = find_link(id);
    if (!node) {
        return false;
    }

    if (!node->left || !node->right) {
        auto old = std::move(node);
        node = old->left ? std::move(old->left) : std::move(old->right);
        return true;
    }

    auto replacement = &node->right;
    while ((*replacement)->left) {
        replacement = &(*replacement)->left;
    }

    if (!available((*replacement)->id)) {
        replacement = &node->left;
        while ((*replacement)->right) {
            replacement = &(*replacement)->right;
        }

        if (!available((*replacement)->id)) {
            return false;
        }
    }

    auto next = std::move(*replacement);
    node->id = next->id;
    *replacement = next->left ? std::move(next->left) : std::move(next->right);
    return true;
}

std::vector<int> Tree::path_to(int id) const {
    std::vector<int> path;
    auto node = root_.get();

    while (node) {
        path.push_back(node->id);

        if (node->id == id) {
            break;
        }

        node = id < node->id ? node->left.get() : node->right.get();
    }

    return path;
}
