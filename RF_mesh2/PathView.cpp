// PathView.cpp -- path finding controls and drawing
#include "pch.h"
#include "framework.h"
#include "RF_mesh2View.h"
#include <cmath>

// Same order as the m_obstacles list in the header
static LPCTSTR kNames[] = {
    _T("Admin"), _T("Central Library"), _T("Auditorium"), _T("SEECS"),
    _T("NBS"), _T("C2"), _T("S3H"), _T("MRC"),
    _T("SNS"), _T("Academic Block") };

static const int kNameCount = sizeof(kNames) / sizeof(kNames[0]);

// ---------------- race: three nodes, one per algorithm ----------------
struct Racer
{
    int    node = 0;               // index in m_users
    std::vector<int> path;         // planned cells
    size_t next = 0;               // next cell to walk to
    bool   arrived = false;
    double metres = 0, seconds = 0, computeUs = 0;
    long long cells = 0;
    int    plans = 0;
};

static Racer  g_race[3];           // 0 = BFS, 1 = Greedy, 2 = A*
static bool   g_racing = false;
static int    g_startBuilding = 6;   // 0=Admin 1=Library 2=Auditorium 3=SEECS 4=Academic B
// 5=Cafeteria 6=Lab 7=Workshop 8=Boys 9=Girls hostel
static int    g_lastTick = 0;
static const double TIME_LIMIT = 900.0;     // simulated seconds

bool CRFmesh2View::IsRacer(int i) const
{
    return g_racing && (i == g_race[0].node || i == g_race[1].node || i == g_race[2].node);
}

void CRFmesh2View::StartRace()
{
    if ((int)m_users.size() < 3) return;
    if (g_startBuilding == m_target)
    {
        AfxMessageBox(_T("Start and destination are the same building."));
        g_racing = false;
        return;
    }

    for (int a = 0; a < 3; ++a)
    {
        g_race[a] = Racer();
        g_race[a].node = a;
    }
    m_source = 0;

    // line the three nodes up on the side of the start building that faces the target
    const Obstacle& from = m_obstacles[g_startBuilding];
    const Obstacle& to = m_obstacles[m_target];
    const float cx = (from.left + from.right) / 2, cy = (from.top + from.bottom) / 2;
    const float tx = (to.left + to.right) / 2 - cx, ty = (to.top + to.bottom) / 2 - cy;

    for (int a = 0; a < 3; ++a)
    {
        float x, y;
        if (fabs(tx) > fabs(ty))
        {
            x = tx > 0 ? from.right + 30 : from.left - 30;
            y = cy + (a - 1) * 20;
        }
        else
        {
            x = cx + (a - 1) * 20;
            y = ty > 0 ? from.bottom + 30 : from.top - 30;
        }
        m_users[a].x = x;
        m_users[a].y = y;
    }
    g_racing = true;
    g_lastTick = m_tickCount;
}

void CRFmesh2View::StepRace()
{
    if (!g_racing) return;
    if (m_tickCount < g_lastTick) { g_racing = false; return; }   // nodes were reset
    g_lastTick = m_tickCount;

    const Obstacle& t = m_obstacles[m_target];
    const float reach = OBSTACLE_MARGIN + CELL_SIZE;

    std::vector<char> walls(NCELLS, 0), goal(NCELLS, 0);
    std::vector<int>  h(NCELLS, 0);
    for (int i = 0; i < NCELLS; ++i)
    {
        float x = (i % COLS + 0.5f) * CELL_SIZE, y = (i / COLS + 0.5f) * CELL_SIZE;
        walls[i] = HitsObstacle(x, y) || x < EDGE_MARGIN || x > GRID_SIZE - EDGE_MARGIN ||
            y < EDGE_MARGIN || y > GRID_SIZE - EDGE_MARGIN;
        float dx = 0.0f, dy = 0.0f;
        if (x < t.left - reach)        dx = t.left - reach - x;
        else if (x > t.right + reach)  dx = x - t.right - reach;
        if (y < t.top - reach)         dy = t.top - reach - y;
        else if (y > t.bottom + reach) dy = y - t.bottom - reach;
        goal[i] = !walls[i] && dx == 0.0f && dy == 0.0f;
        h[i] = (int)((dx + dy) / CELL_SIZE);
    }

    // the other (non-racing) nodes are obstacles too
    std::vector<char> blocked = walls;
    for (int n = 0; n < (int)m_users.size(); ++n)
    {
        if (IsRacer(n)) continue;
        int c0 = (int)(m_users[n].x / CELL_SIZE), r0 = (int)(m_users[n].y / CELL_SIZE);
        for (int r = r0 - 1; r <= r0 + 1; ++r)
            for (int c = c0 - 1; c <= c0 + 1; ++c)
            {
                if (r < 0 || r >= COLS || c < 0 || c >= COLS) continue;
                float dx = (c + 0.5f) * CELL_SIZE - m_users[n].x;
                float dy = (r + 0.5f) * CELL_SIZE - m_users[n].y;
                if (dx * dx + dy * dy < MIN_DISTANCE * MIN_DISTANCE) blocked[r * COLS + c] = 1;
            }
    }

    for (int a = 0; a < 3; ++a)
    {
        Racer& rc = g_race[a];
        User& u = m_users[rc.node];

        // for this racer, squares within 10 m of the other racers are blocked too
        std::vector<char> mine = blocked;
        for (int k = 0; k < 3; ++k)
        {
            if (k == a) continue;
            const User& o = m_users[g_race[k].node];
            for (int i = 0; i < NCELLS; ++i)
            {
                float ex = (i % COLS + 0.5f) * CELL_SIZE - o.x;
                float ey = (i / COLS + 0.5f) * CELL_SIZE - o.y;
                if (ex * ex + ey * ey < MIN_DISTANCE * MIN_DISTANCE) mine[i] = 1;
            }
        }

        // steps of 2 m per frame: raise the 1 below to make the race faster
        for (int step = 0; step < 1 && !rc.arrived && rc.seconds < TIME_LIMIT; ++step)
        {
            rc.seconds += 0.05;

            // plan only at the start, or when the next cell becomes blocked
            if (rc.next >= rc.path.size() || mine[rc.path[rc.next]])
            {
                int col = (int)(u.x / CELL_SIZE), row = (int)(u.y / CELL_SIZE);
                if (col >= COLS) col = COLS - 1;
                if (row >= COLS) row = COLS - 1;
                PathResult r = FindPath((Algo)a, row * COLS + col, mine, goal, h);
                rc.computeUs += r.microsec;
                rc.cells += r.visited;
                ++rc.plans;
                rc.path = r.cells;
                rc.next = 0;
                if (rc.path.empty()) break;          // boxed in: wait
            }

            float tx = (rc.path[rc.next] % COLS + 0.5f) * CELL_SIZE;
            float ty = (rc.path[rc.next] / COLS + 0.5f) * CELL_SIZE;
            float dx = tx - u.x, dy = ty - u.y;
            float d = sqrt(dx * dx + dy * dy);
            if (d > 0.001f) u.heading = atan2(dy, dx);

            // keep 10 m from ordinary nodes
            const float nx = d <= SPEED ? tx : u.x + SPEED * dx / d;
            const float ny = d <= SPEED ? ty : u.y + SPEED * dy / d;
            bool tooNear = false;
            for (int n = 0; n < (int)m_users.size(); ++n)
            {
                if (n == rc.node) continue;
                const float ox = m_users[n].x, oy = m_users[n].y;
                const float after = (nx - ox) * (nx - ox) + (ny - oy) * (ny - oy);
                const float before = (u.x - ox) * (u.x - ox) + (u.y - oy) * (u.y - oy);
                if (after < MIN_DISTANCE * MIN_DISTANCE && after < before)
                    tooNear = true;
            }
            if (tooNear) { rc.path.clear(); rc.next = 0; break; }   // wait, then replan

            if (d <= SPEED)
            {
                u.x = tx; u.y = ty; rc.metres += d;
                if (goal[rc.path[rc.next]]) rc.arrived = true;
                ++rc.next;
            }
            else
            {
                u.x += SPEED * dx / d; u.y += SPEED * dy / d; rc.metres += SPEED;
            }
        }
    }
}

void CRFmesh2View::UpdatePaths()
{
    if (m_source < 0 || m_source >= (int)m_users.size() ||
        m_target >= (int)m_obstacles.size())
        return;

    const Obstacle& t = m_obstacles[m_target];
    const float reach = OBSTACLE_MARGIN + CELL_SIZE;    // "arrived" distance

    std::vector<char> blocked(NCELLS, 0), goal(NCELLS, 0);
    std::vector<int>  h(NCELLS, 0);

    for (int i = 0; i < NCELLS; ++i)
    {
        float x = (i % COLS + 0.5f) * CELL_SIZE;
        float y = (i / COLS + 0.5f) * CELL_SIZE;

        blocked[i] = HitsObstacle(x, y) ||
            x < EDGE_MARGIN || x > GRID_SIZE - EDGE_MARGIN ||
            y < EDGE_MARGIN || y > GRID_SIZE - EDGE_MARGIN;

        float dx = 0.0f, dy = 0.0f;
        if (x < t.left - reach)        dx = t.left - reach - x;
        else if (x > t.right + reach)  dx = x - t.right - reach;
        if (y < t.top - reach)         dy = t.top - reach - y;
        else if (y > t.bottom + reach) dy = y - t.bottom - reach;

        goal[i] = !blocked[i] && dx == 0.0f && dy == 0.0f;
        h[i] = (int)((dx + dy) / CELL_SIZE);
    }

    // every OTHER node is also an obstacle
    const float nodeRadius = 15.0f;          // metres to stay away
    for (int i = 0; i < NCELLS; ++i)
    {
        float x = (i % COLS + 0.5f) * CELL_SIZE;
        float y = (i / COLS + 0.5f) * CELL_SIZE;
        for (int n = 0; n < (int)m_users.size(); ++n)
        {
            if (n == m_source) continue;
            float dx = x - m_users[n].x, dy = y - m_users[n].y;
            if (dx * dx + dy * dy < nodeRadius * nodeRadius)
            {
                blocked[i] = 1;
                goal[i] = 0;
                break;
            }
        }
    }

    const User& u = m_users[m_source];
    int col = (int)(u.x / CELL_SIZE), row = (int)(u.y / CELL_SIZE);
    if (col >= COLS) col = COLS - 1;
    if (row >= COLS) row = COLS - 1;
    int start = row * COLS + col;

    m_paths[0] = FindPath(Algo::BFS, start, blocked, goal, h);
    m_paths[1] = FindPath(Algo::GREEDY, start, blocked, goal, h);
    m_paths[2] = FindPath(Algo::ASTAR, start, blocked, goal, h);
}

void CRFmesh2View::DrawPaths(CDC* pDC, int w, int h)
{
    m_drawW = w;        // remembered for mouse clicks
    m_drawH = h;

    auto sx = [&](float x) { return (int)(x / GRID_SIZE * w); };
    auto sy = [&](float y) { return (int)(h - y / GRID_SIZE * h); };

    pDC->SetBkMode(TRANSPARENT);

    // building names (target in red)
    for (int i = 0; i < (int)m_obstacles.size() && i < kNameCount; ++i)
    {
        const Obstacle& o = m_obstacles[i];
        CString s;
        s.Format(_T("%d %s"), (i + 1) % 10, kNames[i]);
        pDC->SetTextColor(RGB(0, 0, 0));
        pDC->TextOut(sx(o.left), sy(o.top) + 2, s);
        if (i == g_startBuilding)
        {
            pDC->SetTextColor(RGB(0, 130, 0));
            pDC->TextOut(sx(o.left), sy(o.bottom) - 18, _T("START"));
        }
    }

    pDC->SetTextColor(RGB(0, 0, 0));
    if (!g_racing)
    {
        pDC->TextOut(10, 10, _T("Shift+number = start, number = destination, R = race"));
        return;
    }

    const LPCTSTR  algoName[3] = { _T("BFS"), _T("Greedy"), _T("A*") };
    const COLORREF color[3] = { RGB(0, 110, 255), RGB(255, 150, 0), RGB(0, 170, 0) };

    int  winner = -1;
    bool finished = true;
    for (int a = 0; a < 3; ++a)
    {
        const Racer& rc = g_race[a];
        const User& u = m_users[rc.node];

        // ring and name on the node (no path lines)
        CPen pen(PS_SOLID, 3, color[a]);
        CPen* pOld = pDC->SelectObject(&pen);
        CBrush* pOldBrush = (CBrush*)pDC->SelectStockObject(NULL_BRUSH);
        pDC->Ellipse(sx(u.x) - 9, sy(u.y) - 9, sx(u.x) + 9, sy(u.y) + 9);
        pDC->SelectObject(pOldBrush);
        pDC->SelectObject(pOld);
        pDC->SetTextColor(color[a]);
        pDC->TextOut(sx(u.x) + 12, sy(u.y) - 30 + a * 16, algoName[a]);

        const LPCTSTR status = rc.arrived ? _T("ARRIVED") :
            (rc.seconds >= TIME_LIMIT ? _T("did not arrive") : _T("moving"));
        CString s;
        s.Format(_T("%s: %s | %.1f s | %.0f m | %lld cells searched | %.0f us | planned %d times"),
            algoName[a], status, rc.seconds, rc.metres, rc.cells, rc.computeUs, rc.plans);
        pDC->TextOut(10, 10 + 18 * a, s);

        if (!rc.arrived && rc.seconds < TIME_LIMIT) finished = false;
        if (rc.arrived && (winner < 0 || rc.seconds < g_race[winner].seconds ||
            (rc.seconds == g_race[winner].seconds && rc.computeUs < g_race[winner].computeUs)))
            winner = a;
    }

    if (finished && winner >= 0)
    {
        CString s;
        s.Format(_T("RESULT: %s is best (reached first)"), algoName[winner]);
        pDC->SetTextColor(RGB(200, 0, 0));
        pDC->TextOut(10, 70, s);
    }
}

void CRFmesh2View::OnRButtonDown(UINT nFlags, CPoint point)
{
    SetFocus();                    // so that number keys work
    if (m_drawW <= 0 || m_drawH <= 0) return;

    int best = -1;
    int bestDist = 20 * 20;        // click within 20 pixels of a node
    for (int i = 0; i < (int)m_users.size(); ++i)
    {
        int dx = (int)(m_users[i].x / GRID_SIZE * m_drawW) - point.x;
        int dy = (int)(m_drawH - m_users[i].y / GRID_SIZE * m_drawH) - point.y;
        if (dx * dx + dy * dy < bestDist)
        {
            bestDist = dx * dx + dy * dy;
            best = i;
        }
    }
    if (best >= 0)
    {
        m_source = best;
        UpdatePaths();
        Invalidate(FALSE);
    }
}

void CRFmesh2View::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == 'R') { StartRace(); Invalidate(FALSE); }

    if (nChar >= '0' && nChar <= '9')
    {
        const int b = (nChar == '0') ? 9 : (int)(nChar - '1');
        if (GetKeyState(VK_SHIFT) < 0) g_startBuilding = b;    // Shift = start
        else                           m_target = b;           // destination
        g_racing = false;
        UpdatePaths();
        Invalidate(FALSE);
    }
    CView::OnKeyDown(nChar, nRepCnt, nFlags);
}