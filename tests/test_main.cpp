#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include "test_runner.hpp"
#include "node.hpp"
#include "tree.hpp"
#include "problem.hpp"
#include "search_strategy.hpp"
#include "strategies/bfs.hpp"
#include "strategies/dfs.hpp"
#include "strategies/backtracking.hpp"
#include "strategies/ucs.hpp"
#include "problems/nqueens.hpp"

// ── Node tests ────────────────────────────────────────────────────────────────

static void test_node_root() {
    Node<int> root(42);
    CHECK(root.state() == 42);
    CHECK(root.parent() == nullptr);
    CHECK(root.depth() == 0);
    CHECK(!root.cost().has_value());
    CHECK(root.children().empty());
}

static void test_node_child() {
    Node<int> root(1);
    Node<int>* child = root.add_child(
        std::make_unique<Node<int>>(2, &root, std::optional<double>{1.5})
    );
    CHECK(child->state() == 2);
    CHECK(child->parent() == &root);
    CHECK(child->depth() == 1);
    CHECK(child->cost().has_value());
    CHECK(*child->cost() == 1.5);
}

static void test_node_depth_chain() {
    Node<int> root(0);
    Node<int>* a = root.add_child(std::make_unique<Node<int>>(1, &root));
    Node<int>* b = a->add_child(std::make_unique<Node<int>>(2, a));
    CHECK(a->depth() == 1);
    CHECK(b->depth() == 2);
}

static void test_node_multiple_children() {
    Node<int> root(0);
    root.add_child(std::make_unique<Node<int>>(1, &root));
    root.add_child(std::make_unique<Node<int>>(2, &root));
    root.add_child(std::make_unique<Node<int>>(3, &root));
    CHECK(root.children().size() == 3);
}

static void test_node_string_state() {
    Node<std::string> root("start");
    Node<std::string>* child = root.add_child(
        std::make_unique<Node<std::string>>("goal", &root, std::optional<double>{3.0})
    );
    CHECK(child->state() == "goal");
    CHECK(child->depth() == 1);
}

// ── Tree tests ────────────────────────────────────────────────────────────────

static void test_tree_root() {
    Tree<int> tree(42);
    CHECK(tree.root()->state() == 42);
    CHECK(tree.root()->parent() == nullptr);
}

static void test_tree_expand() {
    Tree<int> tree(0);
    auto children = tree.expand(tree.root(), {
        {1, std::nullopt},
        {2, std::nullopt},
        {3, std::nullopt}
    });
    CHECK(children.size() == 3);
    CHECK(children[0]->state() == 1);
    CHECK(children[1]->state() == 2);
    CHECK(children[2]->state() == 3);
    CHECK(tree.root()->children().size() == 3);
}

static void test_tree_path_to() {
    Tree<int> tree(0);
    auto lvl1 = tree.expand(tree.root(), {{1, std::nullopt}});
    auto lvl2 = tree.expand(lvl1[0], {{2, std::nullopt}});
    auto path = tree.path_to(lvl2[0]);
    CHECK(path.size() == 3);
    CHECK(path[0]->state() == 0);
    CHECK(path[1]->state() == 1);
    CHECK(path[2]->state() == 2);
}

static void test_tree_path_to_root() {
    Tree<int> tree(7);
    auto path = tree.path_to(tree.root());
    CHECK(path.size() == 1);
    CHECK(path[0]->state() == 7);
}

static void test_tree_cost_to_weighted() {
    Tree<int> tree(0);
    auto lvl1 = tree.expand(tree.root(), {{1, std::optional<double>{2.0}}});
    auto lvl2 = tree.expand(lvl1[0],    {{2, std::optional<double>{3.5}}});
    auto cost = tree.cost_to(lvl2[0]);
    CHECK(cost.has_value());
    CHECK(*cost == 5.5);
}

static void test_tree_cost_to_missing_edge() {
    Tree<int> tree(0);
    auto lvl1 = tree.expand(tree.root(), {{1, std::nullopt}});
    auto lvl2 = tree.expand(lvl1[0],    {{2, std::optional<double>{1.0}}});
    CHECK(!tree.cost_to(lvl2[0]).has_value());
}

static void test_tree_cost_to_root() {
    Tree<int> tree(0);
    auto cost = tree.cost_to(tree.root());
    CHECK(cost.has_value());
    CHECK(*cost == 0.0);
}

// ── Strategy test helpers ─────────────────────────────────────────────────────

/// Reusable integer problem: adjacency map, set of goal states.
struct IntProblem : Problem<int> {
    int start_;
    std::set<int> goals_;
    std::map<int, std::vector<std::pair<int, std::optional<double>>>> adj_;

    IntProblem(int start, std::set<int> goals,
               std::map<int, std::vector<std::pair<int, std::optional<double>>>> adj)
        : start_(start), goals_(std::move(goals)), adj_(std::move(adj)) {}

    int initial_state() const override { return start_; }
    bool is_goal(const int& s) const override { return goals_.count(s) > 0; }
    std::vector<std::pair<int, std::optional<double>>>
    successors(const int& s) const override {
        auto it = adj_.find(s);
        return it != adj_.end() ? it->second
                                : std::vector<std::pair<int, std::optional<double>>>{};
    }
};

// ── SearchStrategy interface test ─────────────────────────────────────────────

struct TrivialProblem : Problem<int> {
    int initial_state() const override { return 42; }
    bool is_goal(const int& s) const override { return s == 42; }
    std::vector<std::pair<int, std::optional<double>>>
    successors(const int&) const override { return {}; }
};

struct RootGoalStrategy : SearchStrategy<int> {
    std::optional<std::vector<Node<int>*>>
    solve(Tree<int>& tree, const Problem<int>& problem) override {
        if (problem.is_goal(tree.root()->state()))
            return tree.path_to(tree.root());
        return std::nullopt;
    }
};

static void test_strategy_interface_extensible() {
    TrivialProblem prob;
    Tree<int> tree(prob.initial_state());
    RootGoalStrategy strategy;
    auto result = strategy.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 1);
    CHECK((*result)[0]->state() == 42);
}

// ── BFS tests ─────────────────────────────────────────────────────────────────

static void test_bfs_root_is_goal() {
    IntProblem prob(42, {42}, {});
    Tree<int> tree(prob.initial_state());
    auto result = BFS<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 1);
    CHECK((*result)[0]->state() == 42);
}

static void test_bfs_finds_shallowest_goal() {
    // Graph: 0→{1,2}, 1→{3}. Goals: {2,3}.
    // Depth-1 goal (2) must be returned, not depth-2 goal (3).
    IntProblem prob(0, {2, 3}, {
        {0, {{1, std::nullopt}, {2, std::nullopt}}},
        {1, {{3, std::nullopt}}}
    });
    Tree<int> tree(prob.initial_state());
    auto result = BFS<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 2);
    CHECK(result->back()->state() == 2);
}

static void test_bfs_no_solution() {
    IntProblem prob(0, {99}, {});
    Tree<int> tree(prob.initial_state());
    CHECK(!BFS<int>{}.solve(tree, prob).has_value());
}

// ── DFS tests ─────────────────────────────────────────────────────────────────

static void test_dfs_root_is_goal() {
    IntProblem prob(42, {42}, {});
    Tree<int> tree(prob.initial_state());
    auto result = DFS<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 1);
    CHECK((*result)[0]->state() == 42);
}

static void test_dfs_finds_deep_goal_first() {
    // Same graph as BFS shallowest test; DFS goes left-first so finds depth-2 goal (3).
    IntProblem prob(0, {2, 3}, {
        {0, {{1, std::nullopt}, {2, std::nullopt}}},
        {1, {{3, std::nullopt}}}
    });
    Tree<int> tree(prob.initial_state());
    auto result = DFS<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 3);
    CHECK(result->back()->state() == 3);
}

static void test_dfs_no_solution() {
    IntProblem prob(0, {99}, {});
    Tree<int> tree(prob.initial_state());
    CHECK(!DFS<int>{}.solve(tree, prob).has_value());
}

// ── Backtracking tests ────────────────────────────────────────────────────────

static void test_backtracking_root_is_goal() {
    IntProblem prob(42, {42}, {});
    Tree<int> tree(prob.initial_state());
    auto result = Backtracking<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 1);
    CHECK((*result)[0]->state() == 42);
}

static void test_backtracking_finds_goal_past_dead_ends() {
    // Graph: 0→{1,2,3}, 1→{4}(dead end), 2→{}(dead end), 3→{5}(goal).
    IntProblem prob(0, {5}, {
        {0, {{1, std::nullopt}, {2, std::nullopt}, {3, std::nullopt}}},
        {1, {{4, std::nullopt}}},
        {3, {{5, std::nullopt}}}
    });
    Tree<int> tree(prob.initial_state());
    auto result = Backtracking<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 3);
    CHECK((*result)[1]->state() == 3);
    CHECK(result->back()->state() == 5);
}

static void test_backtracking_no_solution() {
    IntProblem prob(0, {99}, {
        {0, {{1, std::nullopt}, {2, std::nullopt}}},
        {1, {{3, std::nullopt}}}
    });
    Tree<int> tree(prob.initial_state());
    CHECK(!Backtracking<int>{}.solve(tree, prob).has_value());
}

// ── UCS tests ─────────────────────────────────────────────────────────────────

static void test_ucs_picks_minimum_cost_path() {
    // Two paths to goal 99:
    //   0→1 (cost 1) →99 (cost 10) = total 11
    //   0→2 (cost 5) →99 (cost 1)  = total 6  ← UCS must pick this
    IntProblem prob(0, {99}, {
        {0,  {{1, std::optional<double>{1.0}}, {2, std::optional<double>{5.0}}}},
        {1,  {{99, std::optional<double>{10.0}}}},
        {2,  {{99, std::optional<double>{1.0}}}}
    });
    Tree<int> tree(prob.initial_state());
    auto result = UCS<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(result->size() == 3);
    CHECK((*result)[1]->state() == 2);
    CHECK(result->back()->state() == 99);
}

static void test_ucs_cost_to_goal() {
    // Verify tree.cost_to() on the returned goal matches expected accumulated cost.
    IntProblem prob(0, {99}, {
        {0,  {{1, std::optional<double>{3.0}}}},
        {1,  {{99, std::optional<double>{4.0}}}}
    });
    Tree<int> tree(prob.initial_state());
    auto result = UCS<int>{}.solve(tree, prob);
    CHECK(result.has_value());
    auto cost = tree.cost_to(result->back());
    CHECK(cost.has_value());
    CHECK(*cost == 7.0);
}

static void test_ucs_no_solution() {
    IntProblem prob(0, {99}, {});
    Tree<int> tree(prob.initial_state());
    CHECK(!UCS<int>{}.solve(tree, prob).has_value());
}

// ── N-Queens integration test ─────────────────────────────────────────────────

static void test_nqueens_4_backtracking() {
    NQueensProblem prob(4);
    Tree<std::vector<int>> tree(prob.initial_state());
    auto result = Backtracking<std::vector<int>>{}.solve(tree, prob);
    CHECK(result.has_value());
    CHECK(static_cast<int>(result->back()->state().size()) == 4);
    CHECK(prob.is_goal(result->back()->state()));
}

int main() {
    RUN_TEST(test_node_root);
    RUN_TEST(test_node_child);
    RUN_TEST(test_node_depth_chain);
    RUN_TEST(test_node_multiple_children);
    RUN_TEST(test_node_string_state);

    RUN_TEST(test_tree_root);
    RUN_TEST(test_tree_expand);
    RUN_TEST(test_tree_path_to);
    RUN_TEST(test_tree_path_to_root);
    RUN_TEST(test_tree_cost_to_weighted);
    RUN_TEST(test_tree_cost_to_missing_edge);
    RUN_TEST(test_tree_cost_to_root);

    RUN_TEST(test_strategy_interface_extensible);

    RUN_TEST(test_bfs_root_is_goal);
    RUN_TEST(test_bfs_finds_shallowest_goal);
    RUN_TEST(test_bfs_no_solution);

    RUN_TEST(test_dfs_root_is_goal);
    RUN_TEST(test_dfs_finds_deep_goal_first);
    RUN_TEST(test_dfs_no_solution);

    RUN_TEST(test_backtracking_root_is_goal);
    RUN_TEST(test_backtracking_finds_goal_past_dead_ends);
    RUN_TEST(test_backtracking_no_solution);

    RUN_TEST(test_ucs_picks_minimum_cost_path);
    RUN_TEST(test_ucs_cost_to_goal);
    RUN_TEST(test_ucs_no_solution);

    RUN_TEST(test_nqueens_4_backtracking);

    return TEST_RESULTS();
}
