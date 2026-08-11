#pragma once

#include <stack>
#include "../search_strategy.hpp"

/// Depth-first search — expands deepest nodes first; not guaranteed optimal.
/// Assumes acyclic state space; cyclic successor functions cause unbounded expansion.
template <typename State, typename Weight = double>
class DFS : public SearchStrategy<State, Weight> {
public:
    /// Searches tree depth-first; returns path root→goal or nullopt if no solution.
    std::optional<std::vector<Node<State, Weight>*>>
    solve(Tree<State, Weight>& tree, const Problem<State, Weight>& problem) override {
        std::stack<Node<State, Weight>*> frontier;
        frontier.push(tree.root());
        while (!frontier.empty()) {
            auto* node = frontier.top();
            frontier.pop();
            if (problem.is_goal(node->state()))
                return tree.path_to(node);
            auto children = tree.expand(node, problem.successors(node->state()));
            // push in reverse so left-to-right exploration order is preserved
            for (auto it = children.rbegin(); it != children.rend(); ++it)
                frontier.push(*it);
        }
        return std::nullopt;
    }
};
