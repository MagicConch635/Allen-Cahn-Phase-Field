
// PhaseFieldGroupingDlg.h: 头文件
//

#pragma once

#include "Graph.h"
#include "PhaseFieldModel.h"
#include "ExperimentData.h"
#include "GraphView.h"

// 工作线程参数
struct SimulationThreadParam
{
    CPhaseFieldModel* pModel;
    bool bSemiImplicit;
    HWND hNotifyWnd;
};

// CPhaseFieldGroupingDlg 对话框
class CPhaseFieldGroupingDlg : public CDialogEx
{
// 构造
public:
    CPhaseFieldGroupingDlg(CWnd* pParent = nullptr);
    virtual ~CPhaseFieldGroupingDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_PHASEFIELDGROUPING_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

// 实现
protected:
    HICON m_hIcon;

    // 核心对象
    CGraph m_graph;
    CPhaseFieldModel m_phaseField;
    CExperimentData m_experimentData;
    CGraphView m_graphView;

    // 视图模式
    ViewMode m_currentViewMode;

    // 参数值
    double m_epsilon;
    double m_dt;
    double m_lambda;
    int m_maxIterations;
    double m_tolerance;
    bool m_bSemiImplicit;

    // 生成数据参数
    int m_genSampleCount;
    int m_genFeatureCount;
    int m_genGroupCount;

    // 动画控制
    bool m_bAnimating;
    int m_animationStep;
    UINT_PTR m_animationTimer;

    // 仿真线程
    CWinThread* m_pSimThread;
    bool m_bSimulationRunning;

    // 菜单
    CMenu m_menu;

    // 左侧面板右边界（像素，运行时计算）
    int m_leftPanelRight;

    // 生成的消息映射函数
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnDestroy();

    // 数据管理
    afx_msg void OnBnClickedBtnLoadCsv();
    afx_msg void OnBnClickedBtnLoadTxt();
    afx_msg void OnBnClickedBtnGenerate();

    // 参数控制
    afx_msg void OnBnClickedBtnApplyParams();
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);

    // 仿真控制
    afx_msg void OnBnClickedBtnRun();
    afx_msg void OnBnClickedBtnStep();
    afx_msg void OnBnClickedBtnReset();
    afx_msg void OnBnClickedBtnLayout();

    // 演化动画
    afx_msg void OnBnClickedBtnPlayAnimation();
    afx_msg void OnBnClickedBtnStopAnimation();
    afx_msg void OnTimer(UINT_PTR nIDEvent);

    // 菜单命令
    afx_msg void OnFileLoadCsv();
    afx_msg void OnFileLoadText();
    afx_msg void OnFileGenerate();
    afx_msg void OnFileSaveResult();
    afx_msg void OnFileExit();
    afx_msg void OnViewGraph();
    afx_msg void OnViewPhaseField();
    afx_msg void OnViewEvolution();
    afx_msg void OnViewMatrix();
    afx_msg void OnViewGroups();
    afx_msg void OnSimulationRun();
    afx_msg void OnSimulationStep();
    afx_msg void OnSimulationReset();
    afx_msg void OnHelpAbout();
    afx_msg void OnHelpDocumentation();

    // 自定义消息
    afx_msg LRESULT OnSimulationComplete(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSimulationProgress(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()

    // 辅助函数
    void InitializeControls();
    void LayoutControls(int cx, int cy);
    void UpdateParameterControls();
    void UpdateStatusDisplay();
    void UpdateDataInfo();
    void SwitchViewMode(ViewMode mode);
    void RunSimulation();
    void StopSimulation();
    void UpdateEvolutionSlider();
    void UpdateMatrixInfo();

    // 对话框
    void ShowGenerateDialog();
    void ShowAboutDialog();
    void ShowDocumentationDialog();

    // 文件对话框
    CString ShowOpenFileDialog(LPCTSTR filter);
    CString ShowSaveFileDialog(LPCTSTR filter, LPCTSTR defaultExt);

public:
    // 线程完成回调
    static UINT SimulationThreadFunc(LPVOID pParam);
};

// 自定义消息
#define WM_SIMULATION_COMPLETE  (WM_USER + 100)
#define WM_SIMULATION_PROGRESS  (WM_USER + 101)
