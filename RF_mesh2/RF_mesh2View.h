#pragma once
// ============================================================
//  RF_mesh2View.h  --  THE HEADER (class blueprint ONLY)
// ============================================================

#include <afxwin.h>
#include <vector>
#include <random>
#include <cmath>

// ---------------- World constants ----------------
constexpr int   GRID_SIZE = 1000;
constexpr int   NUM_NODES = 50;
constexpr float MIN_DISTANCE = 10.0f;
constexpr float EDGE_MARGIN = 20.0f;
constexpr float SPEED = 2.0f;
constexpr float TURN_DEG = 45.0f;
constexpr float PI_F = 3.14159265359f;

struct User
{
    int      id;
    float    x, y;
    float    heading;
    COLORREF color;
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
    std::mt19937      m_rng;
    int               m_tickCount = 0;

    void  InitializeUsers();
    void  UpdateSimulation();
    bool  IsTooCloseToOthers(int index, float newX, float newY) const;
    static float NormalizeAngle(float a);

    void DrawGrid(CDC* pDC, int w, int h);
    void DrawUsers(CDC* pDC, int w, int h);

    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;
    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnDestroy();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    DECLARE_MESSAGE_MAP()
};