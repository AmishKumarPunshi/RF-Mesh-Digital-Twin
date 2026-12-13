#pragma once
// Path finding on a 50 x 50 grid (each cell is 20 m x 20 m)
// Moves in 8 directions: straight = cost 10, diagonal = cost 14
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

enum class Algo { BFS, DFS, ASTAR };

struct PathResult
{
    std::vector<int> cells;      // path from start to goal (empty = no path)
    int    visited = 0;          // cells the algorithm explored
    double microsec = 0.0;       // time taken
    double metres = 0.0;         // real length of the path
};

// h[i] = estimated steps from cell i to the goal (used by A* only)
inline PathResult FindPath(Algo algo, int start,
    const std::vector<char>& blocked,
    const std::vector<char>& goal,
    const std::vector<int>& h)
{
    auto t0 = std::chrono::steady_clock::now();
    PathResult res;

    std::vector<int>  parent(NCELLS, -1);
    std::vector<int>  cost(NCELLS, INT_MAX);
    std::vector<char> done(NCELLS, 0);
    std::vector<int>  came(NCELLS, -1);                 // DFS: direction of travel

    std::deque<int> list;                               // BFS queue / DFS stack
    typedef std::tuple<int, int, int> Item;             // f, h, cell
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;   // A*

    cost[start] = 0;
    if (algo == Algo::ASTAR) open.push(Item(h[start] * 7, h[start] * 7, start));
    else                     list.push_back(start);

    while (algo == Algo::ASTAR ? !open.empty() : !list.empty())
    {
        int c;
        if (algo == Algo::ASTAR) { c = std::get<2>(open.top()); open.pop(); }
        else if (algo == Algo::BFS) { c = list.front(); list.pop_front(); }
        else { c = list.back();  list.pop_back(); }

        if (done[c]) continue;
        done[c] = 1;
        ++res.visited;

        if (goal[c])
        {
            for (int p = c; p != -1; p = parent[p]) res.cells.push_back(p);
            std::reverse(res.cells.begin(), res.cells.end());
            break;
        }

        const int col = c % COLS, row = c / COLS;
        // right, left, down, up, then the four diagonals
        static const int dc[8] = { 1, -1, 0, 0, 1, -1, 1, -1 };
        static const int dr[8] = { 0, 0, 1, -1, 1, 1, -1, -1 };

        // DFS keeps going straight: the current direction is added last,
        // so it is explored first. It turns only when that way is not free.
        int order[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
        if (algo == Algo::DFS && came[c] >= 0)
        {
            int* p = std::find(order, order + 8, came[c]);
            std::rotate(p, p + 1, order + 8);
        }
        else if (algo == Algo::DFS)      // first move: head towards the goal
        {
            auto est = [&](int d)
                {
                    const int nc = col + dc[d], nr = row + dr[d];
                    return (nc < 0 || nc >= COLS || nr < 0 || nr >= COLS)
                        ? INT_MAX : h[nr * COLS + nc];
                };
            std::stable_sort(order, order + 8,
                [&](int a, int b) { return est(a) > est(b); });
        }

        for (int d : order)
        {
            const int nc = col + dc[d], nr = row + dr[d];
            if (nc < 0 || nc >= COLS || nr < 0 || nr >= COLS) continue;
            const int n = nr * COLS + nc;
            if (blocked[n] || done[n]) continue;
            // do not cut across the corner of an obstacle
            if (d >= 4 && (blocked[row * COLS + nc] || blocked[nr * COLS + col])) continue;

            const int step = d < 4 ? 10 : 14;
            if (algo == Algo::DFS)
            {
                parent[n] = c;
                came[n] = d;
                list.push_back(n);
            }
            else if (algo == Algo::BFS)
            {
                if (cost[n] == INT_MAX)
                {
                    cost[n] = cost[c] + 1;
                    parent[n] = c;
                    list.push_back(n);
                }
            }
            else if (cost[c] + step < cost[n])
            {
                cost[n] = cost[c] + step;
                parent[n] = c;
                open.push(Item(cost[n] + h[n] * 7, h[n] * 7, n));   // 7 keeps A* exact
            }
        }
    }

    for (size_t i = 1; i < res.cells.size(); ++i)
    {
        const bool diagonal = res.cells[i] % COLS != res.cells[i - 1] % COLS &&
            res.cells[i] / COLS != res.cells[i - 1] / COLS;
        res.metres += CELL_SIZE * (diagonal ? 1.41421356 : 1.0);
    }

    res.microsec = std::chrono::duration<double, std::micro>(
        std::chrono::steady_clock::now() - t0).count();
    return res;
}