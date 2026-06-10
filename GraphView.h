#pragma once

// 自定义图可视化控件
// 用于绘制样本节点、边连接、相场演化过程

#include "Graph.h"
#include "PhaseFieldModel.h"

// 显示模式
enum class ViewMode
{
    GraphView,      // 图结构视图
    PhaseField,     // 相场值分布
    Evolution,      // 演化动画
    MatrixView,     // 矩阵热力图（拉普拉斯）
    AdjMatrixView,  // 邻接矩阵热力图
    GroupResult     // 分组结果
};

class CGraphView : public CWnd
{
    DECLARE_DYNAMIC(CGraphView)

public:
    CGraphView();
    virtual ~CGraphView();

    BOOL Create(const RECT& rect, CWnd* pParentWnd, UINT nID);

    // 设置数据
    void SetGraph(CGraph* pGraph);
    void SetPhaseFieldModel(CPhaseFieldModel* pModel);
    void SetViewMode(ViewMode mode);
    void SetEvolutionStep(int step);

    // 渲染控制
    void SetShowEdges(bool bShow) { m_bShowEdges = bShow; }
    void SetShowLabels(bool bShow) { m_bShowLabels = bShow; }
    void SetNodeSize(int size) { m_nodeSize = size; }

    // 获取当前显示信息
    CString GetViewInfo() const;

    // 刷新
    void UpdateView();

protected:
    CGraph* m_pGraph;
    CPhaseFieldModel* m_pPhaseField;
    ViewMode m_viewMode;

    // 显示选项
    bool m_bShowEdges;
    bool m_bShowLabels;
    int m_nodeSize;
    int m_evolutionStep;

    // 双缓冲绘图
    CDC m_memDC;
    CBitmap m_memBitmap;
    CBitmap* m_pOldBitmap;
    bool m_bMemDCValid;

    // 消息映射
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    DECLARE_MESSAGE_MAP()

    // 绘制函数
    void DrawGraphView(CDC* pDC, CRect rect);
    void DrawPhaseField(CDC* pDC, CRect rect);
    void DrawEvolution(CDC* pDC, CRect rect);
    void DrawMatrixView(CDC* pDC, CRect rect);
    void DrawAdjacencyMatrixView(CDC* pDC, CRect rect);
    void DrawGroupResult(CDC* pDC, CRect rect);

    void DrawNode(CDC* pDC, const SampleNode& node, int size, const CRect& clipRect);
    void DrawEdge(CDC* pDC, const CPoint& from, const CPoint& to, double weight);

    // 颜色映射
    COLORREF PhaseValueToColor(double phaseValue) const;
    COLORREF HeatmapColor(double value, double minVal, double maxVal) const;
    // 对称颜色映射（用于拉普拉斯矩阵，以0为中心）
    COLORREF SymmetricHeatmapColor(double value, double maxAbs) const;

    // 选中节点
    int m_selectedNode;
    CPoint m_mousePos;

    void InitMemDC(int cx, int cy);
    void CleanupMemDC();
};
