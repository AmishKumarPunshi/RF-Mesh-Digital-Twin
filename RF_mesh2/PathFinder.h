#pragma once

// Path finding on a 50 x 50 grid.
// Each cell represents 20 m x 20 m.
// Search costs: straight = 10, diagonal = 14.

#include <vector>
#include <deque>
#include <queue>
#include <tuple>
#include <functional>
#include <algorithm>
#include <chrono>
#include <climits>

constexpr int CELL_SIZE = 20;
constexpr int COLS = 50;
constexpr int NCELLS = COLS * COLS;

// g(n) uses movement-cost units (10 straight, 14 diagonal).
// h[] supplied by PathView.cpp is Manhattan distance in grid-cell units.
// Multiplying Manhattan distance by 7 converts it to an admissible
// lower-bound estimate in the same cost units as g(n).
constexpr int HEURISTIC_SCALE = 7;

enum class Algo { BFS, GREEDY, ASTAR };

struct PathResult
{
    std::vector<int> cells;  // Path from start to goal; empty means no path.
    int visited = 0;         // Number of cells explored.
    double microsec = 0.0;   // Search time in microseconds.
    double metres = 0.0;     // Real path length in metres.
};

// h[i] is Manhattan distance (in grid cells) from cell i to the goal region.
// Greedy ranks cells using h(n) only. A* uses g(n) + 7*h(n).
inline PathResult FindPath(
    Algo algo,
    int start,
    const std::vector<char>& blocked,
    const std::vector<char>& goal,
    const std::vector<int>& h)
{
    const auto t0 = std::chrono::steady_clock::now();
    PathResult result;

    if (start < 0 || start >= NCELLS ||
        blocked.size() < NCELLS || goal.size() < NCELLS || h.size() < NCELLS ||
        blocked[start])
    {
        result.microsec = std::chrono::duration<double, std::micro>(
            std::chrono::steady_clock::now() - t0).count();
        return result;
    }

    std::vector<int> parent(NCELLS, -1);
    // For A*: actual accumulated cost g(n).
    // For BFS/Greedy: used to mark cells already discovered.
    std::vector<int> gScore(NCELLS, INT_MAX);
    std::vector<char> done(NCELLS, 0);

    std::deque<int> bfsQueue;
    using Item = std::tuple<int, int, int>; // priority, tie-break, cell
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;

    gScore[start] = 0;

    if (algo == Algo::BFS)
    {
        bfsQueue.push_back(start);
    }
    else if (algo == Algo::GREEDY)
    {
        // Greedy Best-First: f(n) = h(n).
        // Multiplying all heuristic priorities by 7 would not change their order,
        // so Greedy can use the original Manhattan values directly.
        open.push(Item(h[start], 0, start));
    }
    else // A*
    {
        // A*: f(n) = g(n) + h_cost(n).
        // At the start, g(start) = 0.
        const int startHCost = HEURISTIC_SCALE * h[start];
        const int startF = gScore[start] + startHCost;
        open.push(Item(startF, startHCost, start));
    }

    while (algo == Algo::BFS ? !bfsQueue.empty() : !open.empty())
    {
        int current;

        if (algo == Algo::BFS)
        {
            current = bfsQueue.front();
            bfsQueue.pop_front();
        }
        else
        {
            current = std::get<2>(open.top());
            open.pop();
        }

        if (done[current])
            continue;

        done[current] = 1;
        ++result.visited;

        if (goal[current])
        {
            for (int cell = current; cell != -1; cell = parent[cell])
                result.cells.push_back(cell);

            std::reverse(result.cells.begin(), result.cells.end());
            break;
        }

        const int col = current % COLS;
        const int row = current / COLS;

        // Right, left, down, up, then the four diagonal directions.
        static const int dc[8] = { 1, -1, 0, 0, 1, -1, 1, -1 };
        static const int dr[8] = { 0, 0, 1, -1, 1, 1, -1, -1 };

        for (int direction = 0; direction < 8; ++direction)
        {
            const int nextCol = col + dc[direction];
            const int nextRow = row + dr[direction];

            if (nextCol < 0 || nextCol >= COLS ||
                nextRow < 0 || nextRow >= COLS)
                continue;

            const int next = nextRow * COLS + nextCol;

            if (blocked[next] || done[next])
                continue;

            // Do not cut diagonally across the corner of an obstacle.
            if (direction >= 4 &&
                (blocked[row * COLS + nextCol] ||
                    blocked[nextRow * COLS + col]))
                continue;

            const int stepCost = (direction < 4) ? 10 : 14;

            if (algo == Algo::BFS)
            {
                if (gScore[next] == INT_MAX)
                {
                    gScore[next] = gScore[current] + 1;
                    parent[next] = current;
                    bfsQueue.push_back(next);
                }
            }
            else if (algo == Algo::GREEDY)
            {
                // Greedy: priority depends only on Manhattan h(n).
                if (gScore[next] == INT_MAX)
                {
                    gScore[next] = gScore[current] + stepCost;
                    parent[next] = current;
                    open.push(Item(h[next], 0, next));
                }
            }
            else // A*
            {
                // g(n): actual cost from the start to this neighbour.
                const int newG = gScore[current] + stepCost;

                if (newG < gScore[next])
                {
                    gScore[next] = newG;
                    parent[next] = current;

                    // h[] is in cells; scale it to movement-cost units.
                    const int newHCost = HEURISTIC_SCALE * h[next];

                    // A*: f(n) = g(n) + h_cost(n).
                    const int newF = newG + newHCost;
                    open.push(Item(newF, newHCost, next));
                }
            }
        }
    }

    // Convert the returned cell path into real-world path length.
    for (size_t i = 1; i < result.cells.size(); ++i)
    {
        const int previous = result.cells[i - 1];
        const int current = result.cells[i];
        const bool diagonal =
            (current % COLS != previous % COLS) &&
            (current / COLS != previous / COLS);

        result.metres += CELL_SIZE * (diagonal ? 1.41421356 : 1.0);
    }

    result.microsec = std::chrono::duration<double, std::micro>(
        std::chrono::steady_clock::now() - t0).count();

    return result;
}
