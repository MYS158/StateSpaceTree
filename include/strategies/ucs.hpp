#pragma once

#include <functional>
#include <queue>
#include <utility>
#include <vector>
#include "../search_strategy.hpp"

/// Uniform-cost search — expands lowest-cost node first; optimal for weighted trees.
/// Assumes acyclic state space; cyclic successor functions cause unbounded expansion.
template <typename State, typename Weight = double>
class UCS : public SearchStrategy<State, Weight> {
public:
    /// Searches tree by cumulative cost; returns minimum-cost path root→goal or nullopt.
    /// Nodes with nullopt edge cost are treated as zero cost.
    std::optional<std::vector<Node<State, Weight>*>>
    solve(Tree<State, Weight>& tree, const Problem<State, Weight>& problem) override {
        using Entry = std::pair<Weight, Node<State, Weight>*>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> frontier;
        frontier.push({Weight{}, tree.root()});
        while (!frontier.empty()) {
            auto [cumulative_cost, node] = frontier.top();
            frontier.pop();
            if (problem.is_goal(node->state()))
                return tree.path_to(node);
            for (auto* child : tree.expand(node, problem.successors(node->state()))) {
                Weight child_cost = cumulative_cost;
                if (child->cost().has_value())
                    child_cost += *child->cost();
                frontier.push({child_cost, child});
            }
        }
        return std::nullopt;
    }
};
