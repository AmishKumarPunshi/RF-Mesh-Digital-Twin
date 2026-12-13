#pragma once
// ============================================================
//  RF_mesh2View.h  --  THE HEADER (class blueprint ONLY)
// ============================================================

#include <afxwin.h>
#include <vector>
#include <random>
#include <cmath>
#include "PathFinder.h"

// ---------------- World constants ----------------
constexpr int   GRID_SIZE = 1000;
constexpr int   NUM_NODES = 50;
constexpr float MIN_DISTANCE = 10.0f;
constexpr float EDGE_MARGIN = 20.0f;
constexpr float SPEED = 2.0f;
constexpr float TURN_DEG = 45.0f;
constexpr float PI_F = 3.14159265359f;
constexpr float OBSTACLE_MARGIN = 10.0f;                      // NEW

struct User
{
    int      id;
    float    x, y;
    float    heading;
    COLORREF color;
};

struct Obstacle                                              // NEW
{
    float left, top, right, bottom;   // world units (0 to GRID_SIZE)
};

class CRFmesh2View : public CView
{
protected:
    CRFmesh2View() noexcept;
    DECLARE_DYNCREATE(CRFmesh2View)

public:
    virtual ~CRFmesh2View();
    virtual void OnDraw(CDC* pDC) override;

protected:
    std::vector<User> m_users;
    std::vector<Obstacle> m_obstacles{
        // left,   top,    right,  bottom
        { 395.0f, 810.0f, 505.0f, 860.0f },   // Admin block (wide)
        { 128.0f, 720.0f, 183.0f, 820.0f },   // Library (tall)
        { 735.0f, 755.0f, 815.0f, 835.0f },   // Auditorium (big square)
        { 260.0f, 562.0f, 380.0f, 607.0f },   // Academic block A (long)
        { 808.0f, 565.0f, 853.0f, 675.0f },   // Academic block B (tall)
        { 540.0f, 475.0f, 600.0f, 535.0f },   // Cafeteria (small square)
        { 100.0f, 370.0f, 150.0f, 460.0f },   // Lab block (tall)
        { 750.0f, 328.0f, 860.0f, 373.0f },   // Workshop (wide)
        { 265.0f, 170.0f, 355.0f, 240.0f },   // Boys hostel (medium)
        { 565.0f, 160.0f, 695.0f, 200.0f },   // Girls hostel 

        // unnamed obstacles (keep them after the 10 buildings)
        { 580.0f, 680.0f, 630.0f, 730.0f },
        { 450.0f, 280.0f, 520.0f, 320.0f },
        { 910.0f, 450.0f, 950.0f, 500.0f },
        { 280.0f, 720.0f, 330.0f, 770.0f }
    };
    std::mt19937      m_rng;
    int               m_tickCount = 0;

    void  InitializeUsers();
    void  UpdateSimulation();
    bool  IsTooCloseToOthers(int index, float newX, float newY) const;
    bool  HitsObstacle(float x, float y) const;              // NEW
    static float NormalizeAngle(float a);

    void DrawGrid(CDC* pDC, int w, int h);
    void DrawObstacles(CDC* pDC, int w, int h);              // NEW
    void DrawUsers(CDC* pDC, int w, int h);

    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;
    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnDestroy();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);

    int        m_source = -1;       // chosen node
    int        m_target = 3;        // chosen building (3 = SEECS)
    int        m_drawW = 0, m_drawH = 0;
    PathResult m_paths[3];          // BFS, DFS, A*
    void UpdatePaths();
    void DrawPaths(CDC* pDC, int w, int h);
    void StartRace();               // press R
    void StepRace();
    bool IsRacer(int i) const;
    afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    DECLARE_MESSAGE_MAP()
};