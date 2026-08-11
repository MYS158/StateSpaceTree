#include "console.hpp"
#include "visualize.hpp"
#include "engine.hpp"
#include "problems/nqueens.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using Entry = std::pair<std::string, std::string>;

static const std::vector<Entry> k_problems = {
    {"nqueens",  "N-Queens"},
    {"8puzzle",  "8-Puzzle"},
    {"tsp",      "TSP (Traveling Salesman)"},
};

static const std::vector<Entry> k_strategies = {
    {"bfs",          "BFS  (Breadth-First Search)"},
    {"dfs",          "DFS  (Depth-First Search)"},
    {"backtracking", "Backtracking"},
    {"ucs",          "UCS  (Uniform-Cost Search)"},
};

static bool is_valid(const std::string& key, const std::vector<Entry>& items) {
    return std::any_of(items.begin(), items.end(),
        [&](const Entry& e){ return e.first == key; });
}

/// Prints a numbered menu and returns the selected key, or empty string on bad input.
static std::string prompt_menu(const char* title, const std::vector<Entry>& items) {
    std::cout << ansi::bold << ansi::cyan << title << ansi::reset << "\n";
    for (std::size_t i = 0; i < items.size(); ++i)
        std::cout << "  " << ansi::yellow << "[" << (i + 1) << "]"
                  << ansi::reset << "  " << items[i].second << "\n";
    std::cout << "\n> ";
    int choice = 0;
    if (!(std::cin >> choice) || choice < 1 || choice > static_cast<int>(items.size()))
        return {};
    return items[static_cast<std::size_t>(choice - 1)].first;
}

static void dispatch(const std::string& problem, const std::string& strategy) {
    if (problem == "nqueens") {
        if (strategy == "ucs") {
            std::cerr << ansi::red
                      << "UCS requires edge costs; N-Queens is unweighted. "
                         "Use backtracking, dfs, or bfs.\n"
                      << ansi::reset;
            return;
        }
        NQueensProblem prob(8);
        Tree<std::vector<int>> tree(prob.initial_state());
        std::optional<std::vector<Node<std::vector<int>>*>> result;
        if (strategy == "backtracking")
            result = Backtracking<std::vector<int>>{}.solve(tree, prob);
        else if (strategy == "dfs")
            result = DFS<std::vector<int>>{}.solve(tree, prob);
        else if (strategy == "bfs")
            result = BFS<std::vector<int>>{}.solve(tree, prob);
        else {
            std::cerr << ansi::red << "Strategy '" << strategy
                      << "' not supported for nqueens.\n" << ansi::reset;
            return;
        }
        if (result) {
            std::cout << ansi::green << "Solution found in "
                      << (result->size() - 1) << " steps.\n\n" << ansi::reset;
            print_path(*result, tree.cost_to(result->back()));
            std::cout << '\n' << ansi::bold << "Solution board:\n\n" << ansi::reset;
            print_nqueens_board(result->back()->state());
            std::cout << '\n'
                      << ansi::bold << "State-space tree"
                      << ansi::reset
                      << " (depth \xE2\x89\xA4 3, "
                      << ansi::green << ansi::bold << "green = solution path"
                      << ansi::reset << "):\n\n";
            print_tree(tree.root(), *result, 3);
        } else {
            std::cout << ansi::red << "No solution found.\n" << ansi::reset;
        }
    } else {
        std::cout << ansi::yellow << "Problem '" << problem
                  << "' not yet implemented.\n" << ansi::reset;
    }
}

int main(int argc, char* argv[]) {
    enable_ansi();

    std::string problem_arg, strategy_arg;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--problem") == 0 && i + 1 < argc)
            problem_arg = argv[++i];
        else if (std::strcmp(argv[i], "--strategy") == 0 && i + 1 < argc)
            strategy_arg = argv[++i];
    }

    if (!problem_arg.empty() && !is_valid(problem_arg, k_problems)) {
        std::cerr << ansi::red << "Unknown problem: " << problem_arg << ansi::reset << "\n";
        problem_arg.clear();
    }
    if (!strategy_arg.empty() && !is_valid(strategy_arg, k_strategies)) {
        std::cerr << ansi::red << "Unknown strategy: " << strategy_arg << ansi::reset << "\n";
        strategy_arg.clear();
    }

    std::cout << ansi::bold << ansi::cyan
              << "╔══════════════════════════════╗\n"
                 "║   State-Space Tree Solver    ║\n"
                 "╚══════════════════════════════╝\n"
              << ansi::reset << "\n";

    if (problem_arg.empty())
        problem_arg = prompt_menu("Select a problem:", k_problems);
    if (strategy_arg.empty())
        strategy_arg = prompt_menu("Select a strategy:", k_strategies);

    if (problem_arg.empty() || strategy_arg.empty()) {
        std::cerr << ansi::red << "Invalid selection.\n" << ansi::reset;
        return 1;
    }

    dispatch(problem_arg, strategy_arg);
    return 0;
}
