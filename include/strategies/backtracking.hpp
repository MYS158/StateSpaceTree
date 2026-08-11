#pragma once

#include "../search_strategy.hpp"

/// Backtracking search — recursive DFS with pruning; suited for constraint satisfaction problems.
template <typename State, typename Weight = double>
class Backtracking : public SearchStrategy<State, Weight> {
public:
    /// Searches tree with backtracking; returns path root→goal or nullopt if no solution.
    std::optional<std::vector<Node<State, Weight>*>>
    solve(Tree<State, Weight>& tree, const Problem<State, Weight>& problem) override {
        return search(tree, problem, tree.root());
    }

private:
    std::optional<std::vector<Node<State, Weight>*>>
    search(Tree<State, Weight>& tree, const Problem<State, Weight>& problem,
           Node<State, Weight>* node) {
        if (problem.is_goal(node->state()))
            return tree.path_to(node);
        for (auto* child : tree.expand(node, problem.successors(node->state()))) {
            if (auto result = search(tree, problem, child))
                return result;
        }
        return std::nullopt;
    }
};
