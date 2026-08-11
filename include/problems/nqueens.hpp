#pragma once

#include <cstdlib>
#include <iostream>
#include <ostream>
#include <vector>
#include "problem.hpp"

/// N-Queens problem: place N non-attacking queens on an N×N board row by row.
/// State: state[i] = column of queen in row i; empty vector = start state.
class NQueensProblem : public Problem<std::vector<int>> {
public:
    explicit NQueensProblem(int n = 8) : n_(n) {}

    std::vector<int> initial_state() const override { return {}; }

    bool is_goal(const std::vector<int>& state) const override {
        return static_cast<int>(state.size()) == n_;
    }

    std::vector<std::pair<std::vector<int>, std::optional<double>>>
    successors(const std::vector<int>& state) const override {
        std::vector<std::pair<std::vector<int>, std::optional<double>>> result;
        int row = static_cast<int>(state.size());
        if (row >= n_) return result;
        result.reserve(static_cast<std::size_t>(n_));
        for (int col = 0; col < n_; ++col) {
            if (no_conflict(state, row, col)) {
                auto next = state;
                next.push_back(col);
                result.push_back({std::move(next), std::nullopt});
            }
        }
        return result;
    }

    int n() const { return n_; }

private:
    int n_;

    static bool no_conflict(const std::vector<int>& placed, int row, int col) {
        for (int r = 0; r < row; ++r) {
            if (placed[r] == col) return false;
            if (std::abs(placed[r] - col) == std::abs(r - row)) return false;
        }
        return true;
    }
};

/// Prints queen column positions as a compact inline list: [c0, c1, ...]; empty → [].
inline std::ostream& operator<<(std::ostream& os, const std::vector<int>& queens) {
    os << '[';
    for (std::size_t i = 0; i < queens.size(); ++i) {
        if (i > 0) os << ", ";
        os << queens[i];
    }
    os << ']';
    return os;
}

/// Prints the full N×N board as a spaced grid (Q = queen, . = empty).
inline void print_nqueens_board(const std::vector<int>& queens,
                                std::ostream& os = std::cout) {
    int n = static_cast<int>(queens.size());
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (c > 0) os << ' ';
            os << (queens[r] == c ? 'Q' : '.');
        }
        os << '\n';
    }
}
