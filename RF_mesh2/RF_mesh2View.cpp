#include "pch.h"
#include "framework.h"
#include "RF_mesh2View.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CRFmesh2View, CView)

BEGIN_MESSAGE_MAP(CRFmesh2View, CView)
    ON_WM_CREATE()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_WM_LBUTTONDOWN()
    ON_WM_RBUTTONDOWN()
    ON_WM_KEYDOWN()
END_MESSAGE_MAP()

// ============================================================================
// Construction / destruction
// ============================================================================
CRFmesh2View::CRFmesh2View() noexcept
{
    std::random_device rd;
    m_rng.seed(rd());
    InitializeUsers();
}

CRFmesh2View::~CRFmesh2View() {}

BOOL CRFmesh2View::PreCreateWindow(CREATESTRUCT& cs)
{
    return CView::PreCreateWindow(cs);
}

int CRFmesh2View::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CView::OnCreate(lpCreateStruct) == -1)
        return -1;

    SetTimer(1, 50, nullptr);
    return 0;
}

void CRFmesh2View::OnDestroy()
{
    KillTimer(1);
    CView::OnDestroy();
}

// ============================================================================
// THE SIMULATION LOOP
// ============================================================================
void CRFmesh2View::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == 1)
    {
        UpdateSimulation();
        UpdatePaths();
        StepRace();
        Invalidate(FALSE);
    }
    CView::OnTimer(nIDEvent);
}

// ============================================================================
// Place 50 nodes, guaranteed >= 10 m apart and outside obstacles
// ============================================================================
void CRFmesh2View::InitializeUsers()
{
    m_users.clear();
    m_users.reserve(NUM_NODES);
    m_tickCount = 0;

    std::uniform_real_distribution<float> posDist(EDGE_MARGIN, GRID_SIZE - EDGE_MARGIN);
    std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * PI_F);

    int attempts = 0;
    while ((int)m_users.size() < NUM_NODES && attempts < 100000)
    {
        ++attempts;
        User u;
        u.id = (int)m_users.size();
        u.x = posDist(m_rng);
        u.y = posDist(m_rng);
        u.heading = angleDist(m_rng);
        u.color = RGB(220, 50, 50);

        bool valid = !HitsObstacle(u.x, u.y);
        for (const auto& existing : m_users)
        {
            float dx = u.x - existing.x;
            float dy = u.y - existing.y;
            if (dx * dx + dy * dy < MIN_DISTANCE * MIN_DISTANCE)
            {
                valid = false;
                break;
            }
        }
        if (valid)
            m_users.push_back(u);
    }
}

// ============================================================================
// One physics step for every node
// ============================================================================
void CRFmesh2View::UpdateSimulation()
{
    ++m_tickCount;

    for (int i = 0; i < (int)m_users.size(); ++i)
    {
        if (IsRacer(i)) continue;      // racers are moved by StepRace

        User& u = m_users[i];

        float newX = u.x + SPEED * cos(u.heading);
        float newY = u.y + SPEED * sin(u.heading);

        bool tooClose = IsTooCloseToOthers(i, newX, newY);
        bool nearEdge = (newX < EDGE_MARGIN || newX > GRID_SIZE - EDGE_MARGIN ||
            newY < EDGE_MARGIN || newY > GRID_SIZE - EDGE_MARGIN);
        bool hitObstacle = HitsObstacle(newX, newY);

        if (tooClose || nearEdge || hitObstacle)
        {
            u.heading = NormalizeAngle(u.heading + TURN_DEG * PI_F / 180.0f);
        }
        else
        {
            u.x = newX < 0.0f ? 0.0f : (newX > GRID_SIZE ? (float)GRID_SIZE : newX);
            u.y = newY < 0.0f ? 0.0f : (newY > GRID_SIZE ? (float)GRID_SIZE : newY);
        }
    }
}

// ============================================================================
// O(N^2) proximity check
// ============================================================================
bool CRFmesh2View::IsTooCloseToOthers(int index, float newX, float newY) const
{
    for (int j = 0; j < (int)m_users.size(); ++j)
    {
        if (j == index) continue;
        float dx = newX - m_users[j].x;
        float dy = newY - m_users[j].y;
        if (dx * dx + dy * dy < MIN_DISTANCE * MIN_DISTANCE)
            return true;
    }
    return false;
}

// ============================================================================
// Obstacle check (world units)
// ============================================================================
bool CRFmesh2View::HitsObstacle(float x, float y) const
{
    for (const Obstacle& o : m_obstacles)
    {
        if (x >= o.left - OBSTACLE_MARGIN && x <= o.right + OBSTACLE_MARGIN &&
            y >= o.top - OBSTACLE_MARGIN && y <= o.bottom + OBSTACLE_MARGIN)
            return true;
    }
    return false;
}
float CRFmesh2View::NormalizeAngle(float a)
{
    while (a < 0.0f)         a += 2.0f * PI_F;
    while (a >= 2.0f * PI_F) a -= 2.0f * PI_F;
    return a;
}
// ============================================================================
// RENDERING
// ============================================================================
void CRFmesh2View::DrawGrid(CDC* pDC, int w, int h)
{
    pDC->FillSolidRect(0, 0, w, h, RGB(255, 255, 255));

    CPen gridPen(PS_SOLID, 1, RGB(210, 210, 210));
    CPen* pOldPen = pDC->SelectObject(&gridPen);

    for (int i = 0; i <= GRID_SIZE; i += 100)
    {
        int sx = (int)((float)i / GRID_SIZE * w);
        int sy = (int)(h - (float)i / GRID_SIZE * h);
        pDC->MoveTo(sx, 0);  pDC->LineTo(sx, h);
        pDC->MoveTo(0, sy);  pDC->LineTo(w, sy);
    }

    CPen borderPen(PS_SOLID, 2, RGB(100, 100, 100));
    pDC->SelectObject(&borderPen);
    pDC->MoveTo(0, 0);         pDC->LineTo(w - 1, 0);
    pDC->LineTo(w - 1, h - 1); pDC->LineTo(0, h - 1);
    pDC->LineTo(0, 0);

    pDC->SelectObject(pOldPen);
}

// Screen y is flipped, the same way as in DrawGrid and DrawUsers
void CRFmesh2View::DrawObstacles(CDC* pDC, int w, int h)
{
    for (const Obstacle& o : m_obstacles)
    {
        CRect r((int)(o.left / GRID_SIZE * w),
            (int)(h - o.bottom / GRID_SIZE * h),
            (int)(o.right / GRID_SIZE * w),
            (int)(h - o.top / GRID_SIZE * h));
        pDC->FillSolidRect(r, RGB(150, 150, 150));
    }
}

void CRFmesh2View::DrawUsers(CDC* pDC, int w, int h)
{
    const int radius = 5;
    CBrush userBrush(RGB(220, 50, 50));
    CPen   userPen(PS_SOLID, 1, RGB(150, 0, 0));
    CBrush* pOldBrush = pDC->SelectObject(&userBrush);
    CPen* pOldPen = pDC->SelectObject(&userPen);

    for (const auto& u : m_users)
    {
        int cx = (int)(u.x / GRID_SIZE * w);
        int cy = (int)(h - u.y / GRID_SIZE * h);

        pDC->Ellipse(cx - radius, cy - radius, cx + radius, cy + radius);

        CPen headingPen(PS_SOLID, 1, RGB(0, 0, 0));
        CPen* pOld = pDC->SelectObject(&headingPen);
        int hx = cx + (int)(radius * 2 * cos(u.heading));
        int hy = cy - (int)(radius * 2 * sin(u.heading));
        pDC->MoveTo(cx, cy);
        pDC->LineTo(hx, hy);
        pDC->SelectObject(pOld);
    }

    pDC->SelectObject(pOldBrush);
    pDC->SelectObject(pOldPen);
}

void CRFmesh2View::OnDraw(CDC* pDC)
{
    CRect rc;
    GetClientRect(&rc);
    int w = rc.Width(), h = rc.Height();
    if (w <= 0 || h <= 0) return;

    CDC memDC;
    memDC.CreateCompatibleDC(pDC);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(pDC, w, h);
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    DrawGrid(&memDC, w, h);
    DrawObstacles(&memDC, w, h);
    DrawPaths(&memDC, w, h);
    DrawUsers(&memDC, w, h);

    pDC->BitBlt(0, 0, w, h, &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}

void CRFmesh2View::OnLButtonDown(UINT nFlags, CPoint point)
{
    InitializeUsers();
    Invalidate(FALSE);
    CView::OnLButtonDown(nFlags, point);
}