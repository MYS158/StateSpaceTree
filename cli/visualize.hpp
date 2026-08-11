#pragma once

#include <algorithm>
#include <array>
#include <iostream>
#include <optional>
#include <ostream>
#include <string>
#include <vector>
#include "console.hpp"
#include "node.hpp"

namespace detail {

constexpr std::array<const char*, 4> k_depth_colors = {
    ansi::cyan, ansi::yellow, ansi::green, ansi::red
};

template <typename State, typename Weight>
bool on_solution_path(const Node<State, Weight>* node,
                      const std::vector<Node<State, Weight>*>& path) {
    return std::find(path.begin(), path.end(), node) != path.end();
}

template <typename State, typename Weight>
void print_tree_impl(const Node<State, Weight>* node,
                     const std::string& prefix,
                     bool is_last,
                     const std::vector<Node<State, Weight>*>& path,
                     std::size_t max_depth,
                     std::ostream& os) {
    if (!node) return;
    std::size_t depth = node->depth();
    if (depth > max_depth) return;

    bool sol = on_solution_path(node, path);
    const char* color  = sol ? ansi::green : k_depth_colors[depth % k_depth_colors.size()];
    const char* weight = sol ? ansi::bold  : "";

    if (depth == 0) {
        os << weight << color << node->state() << ansi::reset << '\n';
    } else {
        os << prefix << (is_last ? "\xE2\x94\x94\xE2\x94\x80 " : "\xE2\x94\x9C\xE2\x94\x80 ")
           << weight << color << node->state() << ansi::reset;
        if (node->cost().has_value())
            os << " (" << *node->cost() << ')';
        os << '\n';
    }

    const std::string child_prefix = prefix + (depth == 0 ? "" : (is_last ? "   " : "\xE2\x94\x82  "));
    const auto& children = node->children();
    for (std::size_t i = 0; i < children.size(); ++i)
        print_tree_impl(children[i].get(), child_prefix, i + 1 == children.size(),
                        path, max_depth, os);
}

} // namespace detail

/// Prints the solution path with depth-indented arrows and optional total cost.
/// State must support operator<<.
template <typename State, typename Weight = double>
void print_path(const std::vector<Node<State, Weight>*>& path,
                std::optional<Weight> total_cost = std::nullopt,
                std::ostream& os = std::cout) {
    for (std::size_t i = 0; i < path.size(); ++i) {
        std::string indent(i * 2, ' ');
        os << indent << ansi::bold << "[" << i << "] " << ansi::reset
           << path[i]->state() << '\n';
        if (i + 1 < path.size()) {
            if (path[i + 1]->cost().has_value())
                os << indent << "  " << ansi::yellow
                   << "\xE2\x86\x93 (" << *path[i + 1]->cost() << ")"
                   << ansi::reset << '\n';
            else
                os << indent << "  " << ansi::yellow << "\xE2\x86\x93"
                   << ansi::reset << '\n';
        }
    }
    if (total_cost.has_value())
        os << ansi::bold << "Total cost: " << *total_cost << ansi::reset << '\n';
}

/// Prints the expanded state-space tree as ASCII art, ANSI-colored by depth.
/// path nodes rendered bold green; other nodes colored by depth level.
/// Stops at max_depth to avoid flooding the terminal. State must support operator<<.
template <typename State, typename Weight = double>
void print_tree(const Node<State, Weight>* root,
                const std::vector<Node<State, Weight>*>& path = {},
                std::size_t max_depth = 5,
                std::ostream& os = std::cout) {
    detail::print_tree_impl(root, "", true, path, max_depth, os);
}
