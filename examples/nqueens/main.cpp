#include <iostream>
#include "engine.hpp"
#include "problems/nqueens.hpp"

int main() {
    NQueensProblem prob(8);
    Tree<std::vector<int>> tree(prob.initial_state());
    Backtracking<std::vector<int>> strategy;
    auto result = strategy.solve(tree, prob);
    if (result) {
        std::cout << "8-Queens solution (" << (result->size() - 1) << " steps):\n\n";
        print_nqueens_board(result->back()->state());
    } else {
        std::cout << "No solution found.\n";
    }
    return 0;
}
