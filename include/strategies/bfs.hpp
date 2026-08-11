#pragma once

#include <queue>
#include "../search_strategy.hpp"

/// Breadth-first search — expands shallowest nodes first; optimal for unweighted trees.
/// Assumes acyclic state space; cyclic successor functions cause unbounded expansion.
template <typename State, typename Weight = double>
class BFS : public SearchStrategy<State, Weight> {
public:
    /// Searches tree breadth-first; returns path root→goal or nullopt if no solution.
    std::optional<std::vector<Node<State, Weight>*>>
    solve(Tree<State, Weight>& tree, const Problem<State, Weight>& problem) override {
        std::queue<Node<State, Weight>*> frontier;
        frontier.push(tree.root());
        while (!frontier.empty()) {
            auto* node = frontier.front();
            frontier.pop();
            if (problem.is_goal(node->state()))
                return tree.path_to(node);
            for (auto* child : tree.expand(node, problem.successors(node->state())))
                frontier.push(child);
        }
        return std::nullopt;
    }
};
