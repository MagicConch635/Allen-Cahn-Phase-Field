#include "pch.h"
#include "GraphView.h"
#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CGraphView, CWnd)

BEGIN_MESSAGE_MAP(CGraphView, CWnd)
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_WM_MOUSEMOVE()
END_MESSAGE_MAP()

CGraphView::CGraphView()
    : m_pGraph(nullptr)
    , m_pPhaseField(nullptr)
    , m_viewMode(ViewMode::GraphView)
    , m_bShowEdges(true)
    , m_bShowLabels(true)
    , m_nodeSize(8)
    , m_evolutionStep(0)
    , m_bMemDCValid(false)
    , m_pOldBitmap(nullptr)
    , m_selectedNode(-1)
{
}

CGraphView::~CGraphView()
{
    CleanupMemDC();
}

BOOL CGraphView::Create(const RECT& rect, CWnd* pParentWnd, UINT nID)
{
    CString className = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS,
        ::LoadCursor(nullptr, IDC_ARROW),
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1),
        nullptr);

    return CWnd::Create(className, _T("GraphView"),
                        WS_CHILD | WS_VISIBLE | WS_BORDER,
                        rect, pParentWnd, nID);
}

void CGraphView::SetGraph(CGraph* pGraph)
{
    m_pGraph = pGraph;
    UpdateView();
}

void CGraphView::SetPhaseFieldModel(CPhaseFieldModel* pModel)
{
    m_pPhaseField = pModel;
    UpdateView();
}

void CGraphView::SetViewMode(ViewMode mode)
{
    m_viewMode = mode;
    UpdateView();
}

void CGraphView::SetEvolutionStep(int step)
{
    m_evolutionStep = step;
    if (m_viewMode == ViewMode::Evolution)
    {
        Invalidate();
    }
}

void CGraphView::UpdateView()
{
    Invalidate();
}

CString CGraphView::GetViewInfo() const
{
    CString info;
    switch (m_viewMode)
    {
    case ViewMode::GraphView:
        info = _T("图结构视图 - 显示样本相似度图");
        break;
    case ViewMode::PhaseField:
        info = _T("相场分布 - 显示各节点相场值");
        break;
    case ViewMode::Evolution:
        info.Format(_T("演化过程 - 步骤 %d"), m_evolutionStep);
        break;
    case ViewMode::MatrixView:
        info = _T("矩阵视图 - 显示拉普拉斯矩阵热力图");
        break;
    case ViewMode::GroupResult:
        info = _T("分组结果 - 显示最终聚类结果");
        break;
    }
    return info;
}

void CGraphView::InitMemDC(int cx, int cy)
{
    CleanupMemDC();

    CDC* pDC = GetDC();
    m_memDC.CreateCompatibleDC(pDC);
    m_memBitmap.CreateCompatibleBitmap(pDC, cx, cy);
    m_pOldBitmap = m_memDC.SelectObject(&m_memBitmap);
    ReleaseDC(pDC);

    m_bMemDCValid = true;
}

void CGraphView::CleanupMemDC()
{
    if (m_bMemDCValid)
    {
        m_memDC.SelectObject(m_pOldBitmap);
        m_memBitmap.DeleteObject();
        m_memDC.DeleteDC();
        m_bMemDCValid = false;
    }
}

void CGraphView::OnPaint()
{
    CPaintDC dc(this);
    CRect rect;
    GetClientRect(&rect);

    if (!m_bMemDCValid)
    {
        InitMemDC(rect.Width(), rect.Height());
    }

    // 在内存DC上绘制
    m_memDC.FillSolidRect(&rect, RGB(255, 255, 255));

    switch (m_viewMode)
    {
    case ViewMode::GraphView:
        DrawGraphView(&m_memDC, rect);
        break;
    case ViewMode::PhaseField:
        DrawPhaseField(&m_memDC, rect);
        break;
    case ViewMode::Evolution:
        DrawEvolution(&m_memDC, rect);
        break;
    case ViewMode::MatrixView:
        DrawMatrixView(&m_memDC, rect);
        break;
    case ViewMode::AdjMatrixView:
        DrawAdjacencyMatrixView(&m_memDC, rect);
        break;
    case ViewMode::GroupResult:
        DrawGroupResult(&m_memDC, rect);
        break;
    }

    // 复制到屏幕
    dc.BitBlt(0, 0, rect.Width(), rect.Height(), &m_memDC, 0, 0, SRCCOPY);
}

void CGraphView::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    InitMemDC(cx, cy);
    Invalidate();
}

BOOL CGraphView::OnEraseBkgnd(CDC* pDC)
{
    return TRUE; // 防止闪烁
}

void CGraphView::OnLButtonDown(UINT nFlags, CPoint point)
{
    if (m_pGraph == nullptr) return;

    const auto& nodes = m_pGraph->GetNodes();
    m_selectedNode = -1;

    for (size_t i = 0; i < nodes.size(); ++i)
    {
        int dx = point.x - nodes[i].position.x;
        int dy = point.y - nodes[i].position.y;
        if (dx * dx + dy * dy <= m_nodeSize * m_nodeSize * 2)
        {
            m_selectedNode = static_cast<int>(i);
            break;
        }
    }

    Invalidate();
    CWnd::OnLButtonDown(nFlags, point);
}

void CGraphView::OnMouseMove(UINT nFlags, CPoint point)
{
    m_mousePos = point;
    CWnd::OnMouseMove(nFlags, point);
}

void CGraphView::DrawNode(CDC* pDC, const SampleNode& node, int size, const CRect& clipRect)
{
    // 如果节点中心在视图外，跳过绘制
    if (node.position.x < clipRect.left - size || node.position.x > clipRect.right + size ||
        node.position.y < clipRect.top - size || node.position.y > clipRect.bottom + size)
    {
        return;
    }

    CRect nodeRect(node.position.x - size, node.position.y - size,
                   node.position.x + size, node.position.y + size);

    CBrush brush(node.color);
    CBrush* pOldBrush = pDC->SelectObject(&brush);
    CPen pen(PS_SOLID, 2, RGB(50, 50, 50));
    CPen* pOldPen = pDC->SelectObject(&pen);

    pDC->Ellipse(&nodeRect);

    pDC->SelectObject(pOldPen);
    pDC->SelectObject(pOldBrush);

    // 绘制标签（限制在视图范围内）
    if (m_bShowLabels && !node.name.IsEmpty())
    {
        CFont font;
        font.CreatePointFont(80, _T("微软雅黑"));
        CFont* pOldFont = pDC->SelectObject(&font);
        pDC->SetTextColor(RGB(0, 0, 0));
        pDC->SetBkMode(TRANSPARENT);

        // 计算标签尺寸
        CSize textSize = pDC->GetTextExtent(node.name, static_cast<int>(_tcslen(node.name)));

        // 标签位置：节点右侧
        int labelX = node.position.x + size + 3;
        int labelY = node.position.y - textSize.cy / 2;

        // 如果右侧空间不足，尝试放在节点左侧
        if (labelX + textSize.cx > clipRect.right - 5)
        {
            labelX = node.position.x - size - 3 - textSize.cx;
        }
        // 如果左侧也不够，放在节点下方
        if (labelX < clipRect.left + 5)
        {
            labelX = node.position.x - textSize.cx / 2;
            labelY = node.position.y + size + 3;
        }

        // 确保标签在视图内
        labelX = std::max<long>(clipRect.left + 5, std::min<long>(labelX, clipRect.right - textSize.cx - 5));
        labelY = std::max<long>(clipRect.top + 2, std::min<long>(labelY, clipRect.bottom - textSize.cy - 2));

        pDC->TextOut(labelX, labelY, node.name);
        pDC->SelectObject(pOldFont);
        font.DeleteObject();
    }
}

void CGraphView::DrawEdge(CDC* pDC, const CPoint& from, const CPoint& to, double weight)
{
    int alpha = static_cast<int>(255 * min(weight, 1.0));
    COLORREF edgeColor = RGB(
        static_cast<int>(100 * (1 - weight)),
        static_cast<int>(100 * (1 - weight)),
        static_cast<int>(100 + 155 * weight));

    CPen pen(PS_SOLID, max(1, static_cast<int>(weight * 3)), edgeColor);
    CPen* pOldPen = pDC->SelectObject(&pen);

    pDC->MoveTo(from);
    pDC->LineTo(to);

    pDC->SelectObject(pOldPen);
}

COLORREF CGraphView::PhaseValueToColor(double phaseValue) const
{
    // 将相场值映射到颜色: 负值->蓝色, 正值->红色, 零->白色
    double t = tanh(phaseValue * 2.0); // 压缩到 [-1, 1]

    if (t < 0)
    {
        int r = static_cast<int>(255 * (1.0 + t) * 0.8 + 100);
        int g = static_cast<int>(255 * (1.0 + t) * 0.8 + 100);
        int b = static_cast<int>(255 * (-t) * 0.9 + 155);
        return RGB(min(255, r), min(255, g), min(255, b));
    }
    else
    {
        int r = static_cast<int>(255 * t * 0.9 + 155);
        int g = static_cast<int>(255 * (1.0 - t) * 0.8 + 100);
        int b = static_cast<int>(255 * (1.0 - t) * 0.8 + 100);
        return RGB(min(255, r), min(255, g), min(255, b));
    }
}

COLORREF CGraphView::HeatmapColor(double value, double minVal, double maxVal) const
{
    double t = (maxVal > minVal) ? (value - minVal) / (maxVal - minVal) : 0.5;
    t = max(0.0, min(1.0, t));

    // 从蓝色到红色
    int r = static_cast<int>(255 * t);
    int g = static_cast<int>(255 * (1.0 - abs(t - 0.5) * 2));
    int b = static_cast<int>(255 * (1.0 - t));
    return RGB(r, g, b);
}

COLORREF CGraphView::SymmetricHeatmapColor(double value, double maxAbs) const
{
    // 以0为中心的对称颜色映射
    // 负值->蓝色, 正值->红色, 0->白色
    if (maxAbs < 1e-15) return RGB(128, 128, 128);

    double t = value / maxAbs;  // [-1, 1]
    t = max(-1.0, min(1.0, t));

    if (t < 0)
    {
        // 蓝色系: 深蓝(t=-1) -> 纯白(t=0)
        int intensity = static_cast<int>(255 * (1.0 + t));
        return RGB(intensity, intensity, 200 + static_cast<int>(55 * (-t)));
    }
    else
    {
        // 红色系: 纯白(t=0) -> 深红(t=1)
        int intensity = static_cast<int>(255 * (1.0 - t));
        return RGB(200 + static_cast<int>(55 * t), intensity, intensity);
    }
}

void CGraphView::DrawGraphView(CDC* pDC, CRect rect)
{
    if (m_pGraph == nullptr || m_pGraph->GetNodeCount() == 0)
    {
        pDC->SetTextColor(RGB(128, 128, 128));
        pDC->TextOut(rect.CenterPoint().x - 60, rect.CenterPoint().y, _T("请先加载或生成数据"));
        return;
    }

    // 绘制边
    if (m_bShowEdges)
    {
        const auto& edges = m_pGraph->GetEdges();
        const auto& nodes = m_pGraph->GetNodes();
        for (const auto& edge : edges)
        {
            DrawEdge(pDC, nodes[edge.from].position, nodes[edge.to].position, edge.weight);
        }
    }

    // 绘制节点
    const auto& nodes = m_pGraph->GetNodes();
    for (const auto& node : nodes)
    {
        DrawNode(pDC, node, m_nodeSize, rect);
    }

    // 选中节点高亮
    if (m_selectedNode >= 0 && m_selectedNode < static_cast<int>(nodes.size()))
    {
        CPen pen(PS_SOLID, 3, RGB(255, 200, 0));
        CPen* pOldPen = pDC->SelectObject(&pen);
        CRect selRect(nodes[m_selectedNode].position.x - m_nodeSize - 4,
                      nodes[m_selectedNode].position.y - m_nodeSize - 4,
                      nodes[m_selectedNode].position.x + m_nodeSize + 4,
                      nodes[m_selectedNode].position.y + m_nodeSize + 4);
        pDC->Ellipse(&selRect);
        pDC->SelectObject(pOldPen);

        // 显示信息（自动选择位置避免覆盖节点）
        CString info;
        info.Format(_T("选中: %s\n相场值: %.4f\n分组: %d"),
                    nodes[m_selectedNode].name.GetString(),
                    nodes[m_selectedNode].phaseValue,
                    nodes[m_selectedNode].groupId);

        // 计算信息框尺寸
        CFont font;
        font.CreatePointFont(80, _T("微软雅黑"));
        CFont* pOldFont = pDC->SelectObject(&font);
        CSize textSize = pDC->GetTextExtent(info);
        pDC->SelectObject(pOldFont);
        font.DeleteObject();

        int infoW = std::min<long>(170, std::max<long>(140, textSize.cx + 20));
        int infoH = std::min<long>(75, std::max<long>(60, textSize.cy + 20));

        // 优先在选中节点左上方显示，如果空间不足则调整到其他位置
        int infoX = nodes[m_selectedNode].position.x - infoW - 10;
        int infoY = nodes[m_selectedNode].position.y - infoH - 10;

        if (infoX < rect.left + 5)
            infoX = nodes[m_selectedNode].position.x + m_nodeSize + 10;
        if (infoY < rect.top + 5)
            infoY = nodes[m_selectedNode].position.y + m_nodeSize + 10;
        if (infoX + infoW > rect.right - 5)
            infoX = rect.right - infoW - 5;
        if (infoY + infoH > rect.bottom - 5)
            infoY = rect.bottom - infoH - 5;

        CRect infoRect(infoX, infoY, infoX + infoW, infoY + infoH);
        pDC->FillSolidRect(&infoRect, RGB(255, 255, 220));
        pDC->Draw3dRect(&infoRect, RGB(200, 200, 0), RGB(100, 100, 0));

        CFont infoFont;
        infoFont.CreatePointFont(80, _T("微软雅黑"));
        CFont* pInfoFont = pDC->SelectObject(&infoFont);
        pDC->SetTextColor(RGB(0, 0, 0));
        pDC->SetBkMode(TRANSPARENT);
        pDC->DrawText(info, &infoRect, DT_LEFT | DT_TOP | DT_WORDBREAK);
        pDC->SelectObject(pInfoFont);
        infoFont.DeleteObject();
    }
}

void CGraphView::DrawPhaseField(CDC* pDC, CRect rect)
{
    if (m_pPhaseField == nullptr || m_pPhaseField->GetNodeCount() == 0)
    {
        pDC->SetTextColor(RGB(128, 128, 128));
        pDC->TextOut(rect.CenterPoint().x - 60, rect.CenterPoint().y, _T("请先运行相场演化"));
        return;
    }

    const auto& phase = m_pPhaseField->GetPhaseValues();
    const auto& nodes = m_pGraph->GetNodes();

    // 绘制节点，颜色表示相场值
    int n = min(static_cast<int>(phase.size()), static_cast<int>(nodes.size()));
    for (int i = 0; i < n; ++i)
    {
        SampleNode coloredNode = nodes[i];
        coloredNode.color = PhaseValueToColor(phase[i]);
        DrawNode(pDC, coloredNode, m_nodeSize + 4, rect);

        // 显示相场值（限制在视图范围内）
        CString valStr;
        valStr.Format(_T("%.2f"), phase[i]);
        CFont font;
        font.CreatePointFont(70, _T("Arial"));
        CFont* pOldFont = pDC->SelectObject(&font);
        pDC->SetTextColor(RGB(0, 0, 0));
        pDC->SetBkMode(TRANSPARENT);
        CSize textSize = pDC->GetTextExtent(valStr);

        int textX = coloredNode.position.x - textSize.cx / 2;
        int textY = coloredNode.position.y - m_nodeSize - 14;

        // 确保文本在视图内
        textX = std::max<long>(rect.left + 2, std::min<long>(textX, rect.right - textSize.cx - 2));
        textY = std::max<long>(rect.top + 2, textY);

        pDC->TextOut(textX, textY, valStr);
        pDC->SelectObject(pOldFont);
        font.DeleteObject();
    }

    // 绘制图例（右下角，确保不超出视图）
    int legendW = 90;
    int legendH = 16;
    int legendX = std::max<long>(rect.left + 5, rect.right - legendW - 10);
    int legendY = std::max<long>(rect.top + 5, rect.bottom - legendH - 25);

    CRect legendRect(legendX, legendY, legendX + legendW, legendY + legendH);
    for (int x = legendRect.left; x < legendRect.right; ++x)
    {
        double t = static_cast<double>(x - legendRect.left) / std::max<long>(1, legendRect.Width());
        double val = -1.0 + t * 2.0;
        CPen pen(PS_SOLID, 1, PhaseValueToColor(val));
        CPen* pOldPen = pDC->SelectObject(&pen);
        pDC->MoveTo(x, legendRect.top);
        pDC->LineTo(x, legendRect.bottom);
        pDC->SelectObject(pOldPen);
    }
    pDC->Draw3dRect(&legendRect, RGB(0, 0, 0), RGB(0, 0, 0));

    CFont font;
    font.CreatePointFont(65, _T("微软雅黑"));
    CFont* pOldFont = pDC->SelectObject(&font);
    pDC->SetTextColor(RGB(0, 0, 0));
    pDC->SetBkMode(TRANSPARENT);
    pDC->TextOut(legendRect.left, legendRect.bottom + 2, _T("-1.0"));
    CSize sz = pDC->GetTextExtent(_T("+1.0"));
    pDC->TextOut(std::min<long>(legendRect.right - sz.cx, legendRect.left + legendW - sz.cx),
                 legendRect.bottom + 2, _T("+1.0"));
    CSize sz0 = pDC->GetTextExtent(_T("0"));
    pDC->TextOut(legendRect.left + (legendRect.Width() - sz0.cx) / 2,
                 legendRect.bottom + 2, _T("0"));
    pDC->SelectObject(pOldFont);
    font.DeleteObject();
}

void CGraphView::DrawEvolution(CDC* pDC, CRect rect)
{
    if (m_pPhaseField == nullptr || m_pPhaseField->GetNodeCount() == 0)
    {
        pDC->SetTextColor(RGB(128, 128, 128));
        pDC->TextOut(rect.CenterPoint().x - 60, rect.CenterPoint().y, _T("无演化数据"));
        return;
    }

    const auto& history = m_pPhaseField->GetEvolutionHistory();
    if (history.empty())
    {
        DrawPhaseField(pDC, rect);
        return;
    }

    // 显示指定步骤
    int step = max(0, min(m_evolutionStep, static_cast<int>(history.size()) - 1));
    const auto& evoStep = history[step];

    const auto& nodes = m_pGraph->GetNodes();
    int n = min(static_cast<int>(evoStep.phaseValues.size()), static_cast<int>(nodes.size()));

    for (int i = 0; i < n; ++i)
    {
        SampleNode coloredNode = nodes[i];
        coloredNode.color = PhaseValueToColor(evoStep.phaseValues[i]);
        DrawNode(pDC, coloredNode, m_nodeSize + 4, rect);
    }

    // 显示步骤信息（带背景确保可读）
    CString info;
    info.Format(_T("步骤: %d | 时间: %.4f | 能量: %.4f"),
                evoStep.step, evoStep.time, evoStep.energy);

    CFont font;
    font.CreatePointFont(90, _T("微软雅黑"));
    CFont* pOldFont = pDC->SelectObject(&font);
    CSize textSize = pDC->GetTextExtent(info);

    // 信息背景
    CRect infoRect(rect.left + 5, rect.top + 5,
                   rect.left + 10 + textSize.cx, rect.top + 10 + textSize.cy);
    pDC->FillSolidRect(&infoRect, RGB(255, 255, 255));
    pDC->Draw3dRect(&infoRect, RGB(180, 180, 180), RGB(120, 120, 120));

    pDC->SetTextColor(RGB(0, 0, 0));
    pDC->SetBkMode(TRANSPARENT);
    pDC->TextOut(rect.left + 8, rect.top + 6, info);
    pDC->SelectObject(pOldFont);
    font.DeleteObject();
}

void CGraphView::DrawMatrixView(CDC* pDC, CRect rect)
{
    if (m_pGraph == nullptr)
    {
        pDC->SetTextColor(RGB(128, 128, 128));
        pDC->TextOut(rect.CenterPoint().x - 60, rect.CenterPoint().y, _T("无图数据"));
        return;
    }

    const auto& laplacian = m_pGraph->GetLaplacianMatrix();
    int n = static_cast<int>(laplacian.size());
    if (n == 0) return;

    // 计算单元格大小
    int cellSize = min((rect.Width() - 60) / n, (rect.Height() - 60) / n);
    cellSize = max(2, min(cellSize, 30));

    int startX = (rect.Width() - n * cellSize) / 2;
    int startY = (rect.Height() - n * cellSize) / 2;

    // 找到矩阵的绝对最大值（用于对称颜色映射）
    double maxAbs = 0.0;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            maxAbs = max(maxAbs, fabs(laplacian[i][j]));
        }
    }

    // 绘制热力图（使用对称颜色映射，以0为中心）
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            CRect cell(startX + j * cellSize, startY + i * cellSize,
                       startX + (j + 1) * cellSize, startY + (i + 1) * cellSize);
            COLORREF color = SymmetricHeatmapColor(laplacian[i][j], maxAbs);
            pDC->FillSolidRect(&cell, color);
        }
    }

    // 智能网格线: cellSize较小时减少/省略网格线以避免灰色化
    if (cellSize > 6)
    {
        // 正常网格线
        CPen pen(PS_SOLID, 1, RGB(180, 180, 180));
        CPen* pOldPen = pDC->SelectObject(&pen);
        for (int i = 0; i <= n; ++i)
        {
            pDC->MoveTo(startX, startY + i * cellSize);
            pDC->LineTo(startX + n * cellSize, startY + i * cellSize);
            pDC->MoveTo(startX + i * cellSize, startY);
            pDC->LineTo(startX + i * cellSize, startY + n * cellSize);
        }
        pDC->SelectObject(pOldPen);
    }
    else if (cellSize > 3)
    {
        // cellSize小时间隔画网格线(每隔5个单元格)
        CPen pen(PS_SOLID, 1, RGB(160, 160, 160));
        CPen* pOldPen = pDC->SelectObject(&pen);
        for (int i = 0; i <= n; i += 5)
        {
            pDC->MoveTo(startX, startY + i * cellSize);
            pDC->LineTo(startX + n * cellSize, startY + i * cellSize);
            pDC->MoveTo(startX + i * cellSize, startY);
            pDC->LineTo(startX + i * cellSize, startY + n * cellSize);
        }
        // 外边框始终绘制
        pDC->MoveTo(startX, startY);
        pDC->LineTo(startX + n * cellSize, startY);
        pDC->LineTo(startX + n * cellSize, startY + n * cellSize);
        pDC->LineTo(startX, startY + n * cellSize);
        pDC->LineTo(startX, startY);
        pDC->SelectObject(pOldPen);
    }
    else
    {
        // cellSize<=3时不画网格线，只画外边框，避免整体呈灰色
        CPen pen(PS_SOLID, 1, RGB(100, 100, 100));
        CPen* pOldPen = pDC->SelectObject(&pen);
        pDC->MoveTo(startX, startY);
        pDC->LineTo(startX + n * cellSize, startY);
        pDC->LineTo(startX + n * cellSize, startY + n * cellSize);
        pDC->LineTo(startX, startY + n * cellSize);
        pDC->LineTo(startX, startY);
        pDC->SelectObject(pOldPen);
    }

    // 标题 + 图例说明
    CFont font;
    font.CreatePointFont(80, _T("微软雅黑"));
    CFont* pOldFont = pDC->SelectObject(&font);
    pDC->SetTextColor(RGB(0, 0, 0));
    pDC->SetBkMode(TRANSPARENT);
    CString title;
    title.Format(_T("拉普拉斯矩阵热力图 L = D - A (蓝色=负值, 红色=正值, 白色=0)"));
    CSize sz = pDC->GetTextExtent(title);
    int titleX = (rect.Width() - sz.cx) / 2;
    if (titleX < 5) titleX = 5;  // 确保标题不超出左边界
    pDC->TextOut(titleX, 5, title);
    pDC->SelectObject(pOldFont);
    font.DeleteObject();
}



void CGraphView::DrawAdjacencyMatrixView(CDC* pDC, CRect rect)
{
    if (m_pGraph == nullptr)
    {
        pDC->SetTextColor(RGB(128, 128, 128));
        pDC->TextOut(rect.CenterPoint().x - 60, rect.CenterPoint().y, _T("无图数据"));
        return;
    }

    const auto& adjMatrix = m_pGraph->GetAdjacencyMatrix();
    int n = static_cast<int>(adjMatrix.size());
    if (n == 0) return;

    // 计算单元格大小
    int cellSize = min((rect.Width() - 60) / n, (rect.Height() - 60) / n);
    cellSize = max(2, min(cellSize, 30));

    int startX = (rect.Width() - n * cellSize) / 2;
    int startY = (rect.Height() - n * cellSize) / 2;

    // 找到最大值（邻接矩阵非负）
    double maxVal = 0.0;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            maxVal = max(maxVal, adjMatrix[i][j]);
        }
    }
    if (maxVal < 1e-15) maxVal = 1.0;

    // 绘制热力图（邻接矩阵非负，使用标准热力图）
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            CRect cell(startX + j * cellSize, startY + i * cellSize,
                       startX + (j + 1) * cellSize, startY + (i + 1) * cellSize);
            COLORREF color = HeatmapColor(adjMatrix[i][j], 0.0, maxVal);
            pDC->FillSolidRect(&cell, color);
        }
    }

    // 智能网格线
    if (cellSize > 6)
    {
        CPen pen(PS_SOLID, 1, RGB(180, 180, 180));
        CPen* pOldPen = pDC->SelectObject(&pen);
        for (int i = 0; i <= n; ++i)
        {
            pDC->MoveTo(startX, startY + i * cellSize);
            pDC->LineTo(startX + n * cellSize, startY + i * cellSize);
            pDC->MoveTo(startX + i * cellSize, startY);
            pDC->LineTo(startX + i * cellSize, startY + n * cellSize);
        }
        pDC->SelectObject(pOldPen);
    }
    else if (cellSize > 3)
    {
        CPen pen(PS_SOLID, 1, RGB(160, 160, 160));
        CPen* pOldPen = pDC->SelectObject(&pen);
        for (int i = 0; i <= n; i += 5)
        {
            pDC->MoveTo(startX, startY + i * cellSize);
            pDC->LineTo(startX + n * cellSize, startY + i * cellSize);
            pDC->MoveTo(startX + i * cellSize, startY);
            pDC->LineTo(startX + i * cellSize, startY + n * cellSize);
        }
        CPen borderPen(PS_SOLID, 1, RGB(100, 100, 100));
        pDC->SelectObject(&borderPen);
        pDC->MoveTo(startX, startY);
        pDC->LineTo(startX + n * cellSize, startY);
        pDC->LineTo(startX + n * cellSize, startY + n * cellSize);
        pDC->LineTo(startX, startY + n * cellSize);
        pDC->LineTo(startX, startY);
        pDC->SelectObject(pOldPen);
    }
    else
    {
        CPen pen(PS_SOLID, 1, RGB(100, 100, 100));
        CPen* pOldPen = pDC->SelectObject(&pen);
        pDC->MoveTo(startX, startY);
        pDC->LineTo(startX + n * cellSize, startY);
        pDC->LineTo(startX + n * cellSize, startY + n * cellSize);
        pDC->LineTo(startX, startY + n * cellSize);
        pDC->LineTo(startX, startY);
        pDC->SelectObject(pOldPen);
    }

    // 标题
    CFont font;
    font.CreatePointFont(80, _T("微软雅黑"));
    CFont* pOldFont = pDC->SelectObject(&font);
    pDC->SetTextColor(RGB(0, 0, 0));
    pDC->SetBkMode(TRANSPARENT);
    CString title;
    title.Format(_T("邻接矩阵热力图 A (高斯相似度, sigma=2.0, max=%.3f)"), maxVal);
    CSize sz = pDC->GetTextExtent(title);
    int titleX = (rect.Width() - sz.cx) / 2;
    if (titleX < 5) titleX = 5;
    pDC->TextOut(titleX, 5, title);
    pDC->SelectObject(pOldFont);
    font.DeleteObject();
}

void CGraphView::DrawGroupResult(CDC* pDC, CRect rect)
{
    if (m_pGraph == nullptr || m_pGraph->GetNodeCount() == 0)
    {
        pDC->SetTextColor(RGB(128, 128, 128));
        pDC->TextOut(rect.CenterPoint().x - 60, rect.CenterPoint().y, _T("无分组数据"));
        return;
    }

    const auto& nodes = m_pGraph->GetNodes();

    // 绘制边（淡化）
    if (m_bShowEdges && m_pGraph != nullptr)
    {
        const auto& edges = m_pGraph->GetEdges();
        for (const auto& edge : edges)
        {
            CPen pen(PS_SOLID, 1, RGB(220, 220, 220));
            CPen* pOldPen = pDC->SelectObject(&pen);
            pDC->MoveTo(nodes[edge.from].position);
            pDC->LineTo(nodes[edge.to].position);
            pDC->SelectObject(pOldPen);
        }
    }

    // 统计各组
    int maxGroup = 0;
    for (const auto& node : nodes)
    {
        maxGroup = max(maxGroup, node.groupId);
    }

    // 组颜色
    std::vector<COLORREF> groupColors;
    groupColors.push_back(RGB(100, 150, 255)); // 蓝
    groupColors.push_back(RGB(255, 100, 100)); // 红
    groupColors.push_back(RGB(100, 255, 100)); // 绿
    groupColors.push_back(RGB(255, 200, 100)); // 橙
    groupColors.push_back(RGB(200, 100, 255)); // 紫
    groupColors.push_back(RGB(255, 255, 100)); // 黄

    // 绘制节点（按组着色）
    for (const auto& node : nodes)
    {
        SampleNode coloredNode = node;
        int colorIdx = max(0, min(node.groupId, static_cast<int>(groupColors.size()) - 1));
        coloredNode.color = groupColors[colorIdx];
        DrawNode(pDC, coloredNode, m_nodeSize + 6, rect);
    }

    // 图例（限制在视图范围内，自动调整位置）
    int legendX = rect.right - 90;
    int legendY = rect.top + 10;
    int legendItemH = 18;
    int legendW = 80;

    // 如果右侧空间不足，放在左侧
    if (legendX < rect.left + 10)
        legendX = rect.left + 10;

    // 如果图例过多，调整每个项目的高度
    int totalLegendH = (maxGroup + 1) * legendItemH;
    if (totalLegendH > rect.Height() - 20)
    {
        legendItemH = std::max<long>(12, (rect.Height() - 20) / std::max<long>(maxGroup + 1, 1));
    }

    // 绘制图例背景
    CRect legendBg(legendX - 2, legendY - 2,
                   legendX + legendW, legendY + totalLegendH + 2);
    pDC->FillSolidRect(&legendBg, RGB(255, 255, 255));
    pDC->Draw3dRect(&legendBg, RGB(200, 200, 200), RGB(120, 120, 120));

    int curY = legendY;
    for (int g = 0; g <= maxGroup; ++g)
    {
        if (curY + 14 > rect.bottom - 5) break;  // 超出视图底部则停止

        CRect colorRect(legendX, curY, legendX + 16, curY + 12);
        int colorIdx = min(g, static_cast<int>(groupColors.size()) - 1);
        pDC->FillSolidRect(&colorRect, groupColors[colorIdx]);
        pDC->Draw3dRect(&colorRect, RGB(0, 0, 0), RGB(0, 0, 0));

        CString label;
        label.Format(_T("组 %d"), g + 1);
        pDC->SetTextColor(RGB(0, 0, 0));
        pDC->SetBkMode(TRANSPARENT);
        pDC->TextOut(legendX + 20, curY, label);

        curY += legendItemH;
    }
}
