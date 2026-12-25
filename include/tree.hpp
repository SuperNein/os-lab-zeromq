#pragma once

#include <functional>
#include <memory>
#include <vector>

class Tree {
public:
    bool contains(int id) const noexcept;
    bool insert(int id);
    bool remove(int id, const std::function<bool(int)>& available);

    std::vector<int> path_to(int id) const;

private:
    struct Vertex {
        int id;
        std::unique_ptr<Vertex> left;
        std::unique_ptr<Vertex> right;
    };

    std::unique_ptr<Vertex>& find_link(int id);

    std::unique_ptr<Vertex> root_;
};
