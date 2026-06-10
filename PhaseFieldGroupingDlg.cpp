
// PhaseFieldGroupingDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "PhaseFieldGrouping.h"
#include "PhaseFieldGroupingDlg.h"
#include "afxdialogex.h"
#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CPhaseFieldGroupingDlg 对话框

CPhaseFieldGroupingDlg::CPhaseFieldGroupingDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_PHASEFIELDGROUPING_DIALOG, pParent)
    , m_currentViewMode(ViewMode::GraphView)
    , m_epsilon(0.5)
    , m_dt(0.01)
    , m_lambda(1.0)
    , m_maxIterations(1000)
    , m_tolerance(1e-6)
    , m_bSemiImplicit(true)
    , m_genSampleCount(50)
    , m_genFeatureCount(5)
    , m_genGroupCount(2)
    , m_bAnimating(false)
    , m_animationStep(0)
    , m_animationTimer(0)
    , m_pSimThread(nullptr)
    , m_bSimulationRunning(false)
    , m_leftPanelRight(280)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

CPhaseFieldGroupingDlg::~CPhaseFieldGroupingDlg()
{
}

void CPhaseFieldGroupingDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);

    DDX_Text(pDX, IDC_EDIT_EPSILON, m_epsilon);
    DDV_MinMaxDouble(pDX, m_epsilon, 0.001, 10.0);
    DDX_Text(pDX, IDC_EDIT_DT, m_dt);
    DDV_MinMaxDouble(pDX, m_dt, 0.0001, 1.0);
    DDX_Text(pDX, IDC_EDIT_LAMBDA, m_lambda);
    DDV_MinMaxDouble(pDX, m_lambda, 0.001, 100.0);
    DDX_Text(pDX, IDC_EDIT_MAX_ITER, m_maxIterations);
    DDV_MinMaxInt(pDX, m_maxIterations, 10, 10000);
    DDX_Text(pDX, IDC_EDIT_TOLERANCE, m_tolerance);
    DDX_Check(pDX, IDC_CHECK_SEMI_IMPLICIT, (int&)m_bSemiImplicit);

    DDX_Text(pDX, IDC_EDIT_SAMPLE_COUNT, m_genSampleCount);
    DDV_MinMaxInt(pDX, m_genSampleCount, 5, 500);
    DDX_Text(pDX, IDC_EDIT_FEATURE_COUNT, m_genFeatureCount);
    DDV_MinMaxInt(pDX, m_genFeatureCount, 2, 50);
    DDX_Text(pDX, IDC_EDIT_GROUP_COUNT, m_genGroupCount);
    DDV_MinMaxInt(pDX, m_genGroupCount, 2, 6);
}

BEGIN_MESSAGE_MAP(CPhaseFieldGroupingDlg, CDialogEx)
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_SIZE()
    ON_WM_DESTROY()
    ON_WM_HSCROLL()
    ON_WM_TIMER()

    // 按钮
    ON_BN_CLICKED(IDC_BTN_LOAD_CSV, &CPhaseFieldGroupingDlg::OnBnClickedBtnLoadCsv)
    ON_BN_CLICKED(IDC_BTN_LOAD_TXT, &CPhaseFieldGroupingDlg::OnBnClickedBtnLoadTxt)
    ON_BN_CLICKED(IDC_BTN_GENERATE, &CPhaseFieldGroupingDlg::OnBnClickedBtnGenerate)
    ON_BN_CLICKED(IDC_BTN_APPLY_PARAMS, &CPhaseFieldGroupingDlg::OnBnClickedBtnApplyParams)
    ON_BN_CLICKED(IDC_BTN_RUN, &CPhaseFieldGroupingDlg::OnBnClickedBtnRun)
    ON_BN_CLICKED(IDC_BTN_STEP, &CPhaseFieldGroupingDlg::OnBnClickedBtnStep)
    ON_BN_CLICKED(IDC_BTN_RESET, &CPhaseFieldGroupingDlg::OnBnClickedBtnReset)
    ON_BN_CLICKED(IDC_BTN_LAYOUT, &CPhaseFieldGroupingDlg::OnBnClickedBtnLayout)
    ON_BN_CLICKED(IDC_BTN_PLAY_ANIMATION, &CPhaseFieldGroupingDlg::OnBnClickedBtnPlayAnimation)
    ON_BN_CLICKED(IDC_BTN_STOP_ANIMATION, &CPhaseFieldGroupingDlg::OnBnClickedBtnStopAnimation)

    // 菜单
    ON_COMMAND(ID_FILE_LOADCSV, &CPhaseFieldGroupingDlg::OnFileLoadCsv)
    ON_COMMAND(ID_FILE_LOADTEXT, &CPhaseFieldGroupingDlg::OnFileLoadText)
    ON_COMMAND(ID_FILE_GENERATE, &CPhaseFieldGroupingDlg::OnFileGenerate)
    ON_COMMAND(ID_FILE_SAVERESULT, &CPhaseFieldGroupingDlg::OnFileSaveResult)
    ON_COMMAND(ID_FILE_EXIT, &CPhaseFieldGroupingDlg::OnFileExit)
    ON_COMMAND(ID_VIEW_GRAPH, &CPhaseFieldGroupingDlg::OnViewGraph)
    ON_COMMAND(ID_VIEW_PHASEFIELD, &CPhaseFieldGroupingDlg::OnViewPhaseField)
    ON_COMMAND(ID_VIEW_EVOLUTION, &CPhaseFieldGroupingDlg::OnViewEvolution)
    ON_COMMAND(ID_VIEW_MATRIX, &CPhaseFieldGroupingDlg::OnViewMatrix)
    ON_COMMAND(ID_VIEW_GROUPS, &CPhaseFieldGroupingDlg::OnViewGroups)
    ON_COMMAND(ID_SIMULATION_RUN, &CPhaseFieldGroupingDlg::OnSimulationRun)
    ON_COMMAND(ID_SIMULATION_STEP, &CPhaseFieldGroupingDlg::OnSimulationStep)
    ON_COMMAND(ID_SIMULATION_RESET, &CPhaseFieldGroupingDlg::OnSimulationReset)
    ON_COMMAND(ID_HELP_ABOUT, &CPhaseFieldGroupingDlg::OnHelpAbout)
    ON_COMMAND(ID_HELP_DOCUMENTATION, &CPhaseFieldGroupingDlg::OnHelpDocumentation)

    // 自定义消息
    ON_MESSAGE(WM_SIMULATION_COMPLETE, &CPhaseFieldGroupingDlg::OnSimulationComplete)
    ON_MESSAGE(WM_SIMULATION_PROGRESS, &CPhaseFieldGroupingDlg::OnSimulationProgress)
END_MESSAGE_MAP()

// 工作线程
UINT CPhaseFieldGroupingDlg::SimulationThreadFunc(LPVOID pParam)
{
    SimulationThreadParam* pThreadParam = reinterpret_cast<SimulationThreadParam*>(pParam);
    if (pThreadParam == nullptr || pThreadParam->pModel == nullptr)
    {
        delete pThreadParam;
        return 1;
    }

    bool success = pThreadParam->pModel->Evolve(pThreadParam->bSemiImplicit);

    // 通知主线程
    if (::IsWindow(pThreadParam->hNotifyWnd))
    {
        ::PostMessage(pThreadParam->hNotifyWnd, WM_SIMULATION_COMPLETE,
                      success ? 0 : 1, 0);
    }

    delete pThreadParam;
    return success ? 0 : 1;
}

// CPhaseFieldGroupingDlg 消息处理程序

BOOL CPhaseFieldGroupingDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // 设置此对话框的图标
    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    // 设置窗口标题
    SetWindowText(_T("Phase Field Grouping v1.0 - Liu Xianwu (2024011124)"));

    // 从资源加载菜单
    if (m_menu.LoadMenu(IDR_MAINFRAME))
    {
        SetMenu(&m_menu);
    }

    // 创建图视控件（基于占位符位置）
    CWnd* pPlaceholder = GetDlgItem(IDC_GRAPH_VIEW);
    if (pPlaceholder != nullptr)
    {
        CRect rect;
        pPlaceholder->GetWindowRect(&rect);
        ScreenToClient(&rect);
        pPlaceholder->DestroyWindow();
        m_graphView.Create(rect, this, IDC_GRAPH_VIEW);
    }

    // 初始化滑块控件
    CSliderCtrl* pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_EPSILON);
    if (pSlider)
    {
        pSlider->SetRange(1, 1000);
        pSlider->SetPos(static_cast<int>(m_epsilon * 100));
    }
    pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_DT);
    if (pSlider)
    {
        pSlider->SetRange(1, 1000);
        pSlider->SetPos(static_cast<int>(m_dt * 10000));
    }
    pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_LAMBDA);
    if (pSlider)
    {
        pSlider->SetRange(1, 1000);
        pSlider->SetPos(static_cast<int>(m_lambda * 100));
    }
    pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_EVOLUTION);
    if (pSlider)
    {
        pSlider->SetRange(0, 100);
        pSlider->SetPos(0);
    }

    // 计算左侧面板右边界（像素）- 取所有左侧面板控件中最靠右的
    CWnd* pLeftPanelCtrl = GetDlgItem(IDC_STATIC_DATA_INFO);
    if (pLeftPanelCtrl)
    {
        CRect leftRect;
        pLeftPanelCtrl->GetWindowRect(&leftRect);
        ScreenToClient(&leftRect);
        m_leftPanelRight = leftRect.right + 8;
    }
    // 确保最小值
    if (m_leftPanelRight < 200)
        m_leftPanelRight = 280;

    // 初始化参数编辑框
    CString str;
    str.Format(_T("%.3f"), m_epsilon);
    SetDlgItemText(IDC_EDIT_EPSILON, str);
    str.Format(_T("%.5f"), m_dt);
    SetDlgItemText(IDC_EDIT_DT, str);
    str.Format(_T("%.3f"), m_lambda);
    SetDlgItemText(IDC_EDIT_LAMBDA, str);
    str.Format(_T("%d"), m_maxIterations);
    SetDlgItemText(IDC_EDIT_MAX_ITER, str);
    str.Format(_T("%.6f"), m_tolerance);
    SetDlgItemText(IDC_EDIT_TOLERANCE, str);

    // 设置半隐式复选框
    CButton* pCheck = (CButton*)GetDlgItem(IDC_CHECK_SEMI_IMPLICIT);
    if (pCheck) pCheck->SetCheck(BST_CHECKED);

    // 初始化进度条
    CProgressCtrl* pProgress = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS_SIMULATION);
    if (pProgress) pProgress->SetRange(0, 100);

    UpdateStatusDisplay();

    // 默认生成合成数据
    m_experimentData.GenerateSyntheticData(30, 3, 2);
    auto nodes = m_experimentData.ToSampleNodes();
    m_graph.BuildFromSamples(nodes, 2.0);

    CRect viewRect;
    m_graphView.GetClientRect(&viewRect);
    m_graph.ComputeForceDirectedLayout(viewRect, 200, 8);

    m_graphView.SetGraph(&m_graph);
    m_phaseField.Initialize(&m_graph);
    m_graphView.SetPhaseFieldModel(&m_phaseField);  // 修复: 关联相场模型到视图
    m_graphView.UpdateView();
    UpdateDataInfo();

    // 限制窗口初始尺寸不超过屏幕工作区（排除任务栏）
    CRect workArea;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0);
    CRect windowRect;
    GetWindowRect(&windowRect);
    int winW = windowRect.Width();
    int winH = windowRect.Height();
    bool needResize = false;
    if (winW > workArea.Width())
    {
        winW = workArea.Width() - 20;
        needResize = true;
    }
    if (winH > workArea.Height())
    {
        winH = workArea.Height() - 20;
        needResize = true;
    }
    if (needResize)
    {
        // 居中显示
        int newX = workArea.left + (workArea.Width() - winW) / 2;
        int newY = workArea.top + (workArea.Height() - winH) / 2;
        SetWindowPos(nullptr, newX, newY, winW, winH,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }

    return TRUE;
}

void CPhaseFieldGroupingDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialogEx::OnSize(nType, cx, cy);
    LayoutControls(cx, cy);
}

void CPhaseFieldGroupingDlg::LayoutControls(int cx, int cy)
{
    if (m_graphView.GetSafeHwnd() == nullptr) return;

    const int margin = 7;

    // 使用运行时计算的左侧面板右边界，确保图视图与左侧面板不重叠
    int graphLeft = m_leftPanelRight + margin;

    // 最小图视图宽度保护：如果窗口太小，左侧面板可能遮挡图视图
    // 此时给图视图保留至少200像素的宽度
    if (cx - graphLeft - margin < 200)
    {
        // 窗口太小，图视图放在左侧面板下方
        CRect viewRect(margin, m_leftPanelRight > 0 ? m_leftPanelRight + margin : 300,
                       cx - margin, cy - margin);
        m_graphView.MoveWindow(viewRect);
    }
    else
    {
        // 正常布局：图视图在左侧面板右侧
        CRect viewRect(graphLeft, margin, cx - margin, cy - margin);
        m_graphView.MoveWindow(viewRect);
    }
}

void CPhaseFieldGroupingDlg::OnDestroy()
{
    CDialogEx::OnDestroy();

    if (m_animationTimer != 0)
    {
        KillTimer(m_animationTimer);
        m_animationTimer = 0;
    }

    StopSimulation();
}

void CPhaseFieldGroupingDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

HCURSOR CPhaseFieldGroupingDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CPhaseFieldGroupingDlg::InitializeControls()
{
    // 初始化控件状态
    CButton* pBtn = (CButton*)GetDlgItem(IDC_CHECK_SEMI_IMPLICIT);
    if (pBtn) pBtn->SetCheck(m_bSemiImplicit ? BST_CHECKED : BST_UNCHECKED);
}

void CPhaseFieldGroupingDlg::UpdateParameterControls()
{
    CSliderCtrl* pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_EPSILON);
    if (pSlider)
    {
        pSlider->SetPos(static_cast<int>(m_epsilon * 100));
    }
    pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_DT);
    if (pSlider)
    {
        pSlider->SetPos(static_cast<int>(m_dt * 10000));
    }
    pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_LAMBDA);
    if (pSlider)
    {
        pSlider->SetPos(static_cast<int>(m_lambda * 100));
    }
}

void CPhaseFieldGroupingDlg::UpdateStatusDisplay()
{
    CWnd* pStatus = GetDlgItem(IDC_STATIC_STATUS);
    CWnd* pEnergy = GetDlgItem(IDC_STATIC_ENERGY);
    CWnd* pIter = GetDlgItem(IDC_STATIC_ITERATION);

    if (m_bSimulationRunning)
    {
        if (pStatus) pStatus->SetWindowText(_T("状态: 运行中..."));
    }
    else if (m_phaseField.IsConverged())
    {
        if (pStatus) pStatus->SetWindowText(_T("状态: 已收敛"));
    }
    else
    {
        if (pStatus) pStatus->SetWindowText(_T("状态: 就绪"));
    }

    CString energyStr;
    energyStr.Format(_T("能量: %.6f"), m_phaseField.ComputeEnergy());
    if (pEnergy) pEnergy->SetWindowText(energyStr);

    CString iterStr;
    iterStr.Format(_T("迭代: %d / %d"), m_phaseField.GetCurrentIteration(), m_maxIterations);
    if (pIter) pIter->SetWindowText(iterStr);

    // 更新进度条
    CProgressCtrl* pProgress = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS_SIMULATION);
    if (pProgress && m_maxIterations > 0)
    {
        int percent = (m_phaseField.GetCurrentIteration() * 100) / m_maxIterations;
        pProgress->SetPos(percent);
    }
}

void CPhaseFieldGroupingDlg::UpdateDataInfo()
{
    CWnd* pInfo = GetDlgItem(IDC_STATIC_DATA_INFO);
    if (pInfo)
    {
        CString info = m_experimentData.GetDataSummary();
        pInfo->SetWindowText(info);
    }
}

void CPhaseFieldGroupingDlg::SwitchViewMode(ViewMode mode)
{
    m_currentViewMode = mode;
    m_graphView.SetViewMode(mode);

    // 更新演化滑块
    if (mode == ViewMode::Evolution)
    {
        UpdateEvolutionSlider();
    }

    // 更新矩阵信息
    if (mode == ViewMode::MatrixView)
    {
        UpdateMatrixInfo();
    }
}

void CPhaseFieldGroupingDlg::UpdateEvolutionSlider()
{
    CSliderCtrl* pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_EVOLUTION);
    CWnd* pLabel = GetDlgItem(IDC_STATIC_EVOLUTION_STEP);
    if (pSlider == nullptr) return;

    const auto& history = m_phaseField.GetEvolutionHistory();
    int steps = static_cast<int>(history.size());
    if (steps > 0)
    {
        pSlider->SetRange(0, steps - 1);
        pSlider->SetPos(min(m_animationStep, steps - 1));

        CString label;
        label.Format(_T("步骤: %d / %d"), min(m_animationStep, steps - 1), steps - 1);
        if (pLabel) pLabel->SetWindowText(label);
    }
    else
    {
        pSlider->SetRange(0, 0);
        pSlider->SetPos(0);
        if (pLabel) pLabel->SetWindowText(_T("步骤: 0 / 0"));
    }
}

void CPhaseFieldGroupingDlg::UpdateMatrixInfo()
{
    CWnd* pInfo = GetDlgItem(IDC_EDIT_RESULT_INFO);
    if (pInfo == nullptr) return;

    int n = m_graph.GetNodeCount();
    int e = m_graph.GetEdgeCount();
    CString info;
    info.Format(_T("Matrix: %dx%d | Nodes: %d | Edges: %d"),
                n, n, n, e);
    pInfo->SetWindowText(info);
}

// 数据管理 --------------------------------------------------------

void CPhaseFieldGroupingDlg::OnBnClickedBtnLoadCsv()
{
    OnFileLoadCsv();
}

void CPhaseFieldGroupingDlg::OnBnClickedBtnLoadTxt()
{
    OnFileLoadText();
}

void CPhaseFieldGroupingDlg::OnBnClickedBtnGenerate()
{
    OnFileGenerate();
}

// 参数控制 --------------------------------------------------------

void CPhaseFieldGroupingDlg::OnBnClickedBtnApplyParams()
{
    UpdateData(TRUE);

    m_phaseField.SetEpsilon(m_epsilon);
    m_phaseField.SetTimeStep(m_dt);
    m_phaseField.SetReactionCoeff(m_lambda);
    m_phaseField.SetMaxIterations(m_maxIterations);
    m_phaseField.SetConvergenceTol(m_tolerance);
}

void CPhaseFieldGroupingDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    int ctrlID = pScrollBar->GetDlgCtrlID();

    if (ctrlID == IDC_SLIDER_EPSILON)
    {
        CSliderCtrl* pSlider = (CSliderCtrl*)pScrollBar;
        m_epsilon = pSlider->GetPos() / 100.0;
        SetDlgItemText(IDC_EDIT_EPSILON, _T(""));
        CString str;
        str.Format(_T("%.3f"), m_epsilon);
        SetDlgItemText(IDC_EDIT_EPSILON, str);
    }
    else if (ctrlID == IDC_SLIDER_DT)
    {
        CSliderCtrl* pSlider = (CSliderCtrl*)pScrollBar;
        m_dt = pSlider->GetPos() / 10000.0;
        CString str;
        str.Format(_T("%.5f"), m_dt);
        SetDlgItemText(IDC_EDIT_DT, str);
    }
    else if (ctrlID == IDC_SLIDER_LAMBDA)
    {
        CSliderCtrl* pSlider = (CSliderCtrl*)pScrollBar;
        m_lambda = pSlider->GetPos() / 100.0;
        CString str;
        str.Format(_T("%.3f"), m_lambda);
        SetDlgItemText(IDC_EDIT_LAMBDA, str);
    }
    else if (ctrlID == IDC_SLIDER_EVOLUTION)
    {
        CSliderCtrl* pSlider = (CSliderCtrl*)pScrollBar;
        m_animationStep = pSlider->GetPos();
        m_graphView.SetEvolutionStep(m_animationStep);

        CString label;
        const auto& history = m_phaseField.GetEvolutionHistory();
        label.Format(_T("步骤: %d / %d"), m_animationStep,
                     max(0, static_cast<int>(history.size()) - 1));
        SetDlgItemText(IDC_STATIC_EVOLUTION_STEP, label);
    }

    CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}

// 仿真控制 --------------------------------------------------------

void CPhaseFieldGroupingDlg::OnBnClickedBtnRun()
{
    OnSimulationRun();
}

void CPhaseFieldGroupingDlg::OnBnClickedBtnStep()
{
    OnSimulationStep();
}

void CPhaseFieldGroupingDlg::OnBnClickedBtnReset()
{
    OnSimulationReset();
}

void CPhaseFieldGroupingDlg::OnBnClickedBtnLayout()
{
    CRect viewRect;
    m_graphView.GetClientRect(&viewRect);
    m_graph.ComputeForceDirectedLayout(viewRect, 200, 8);
    m_graphView.UpdateView();
}

void CPhaseFieldGroupingDlg::RunSimulation()
{
    if (m_bSimulationRunning) return;
    if (m_graph.GetNodeCount() == 0) return;

    // 应用参数
    OnBnClickedBtnApplyParams();

    // 初始化相场
    // 修复: 先ClearHistory再RandomInitialize，确保step 0被正确记录
    m_phaseField.Initialize(&m_graph);
    m_phaseField.ClearHistory();
    m_phaseField.StructuredInitialize();  // 使用结构化初始化代替纯随机

    // 启动工作线程
    m_bSimulationRunning = true;
    UpdateStatusDisplay();

    SimulationThreadParam* pParam = new SimulationThreadParam;
    pParam->pModel = &m_phaseField;
    pParam->bSemiImplicit = m_bSemiImplicit;
    pParam->hNotifyWnd = m_hWnd;

    m_pSimThread = AfxBeginThread(SimulationThreadFunc, pParam,
                                   THREAD_PRIORITY_NORMAL, 0, 0, nullptr);
}

void CPhaseFieldGroupingDlg::StopSimulation()
{
    if (m_pSimThread != nullptr)
    {
        // 等待线程结束
        WaitForSingleObject(m_pSimThread->m_hThread, 5000);
        m_pSimThread = nullptr;
    }
    m_bSimulationRunning = false;
}

// 演化动画 --------------------------------------------------------

void CPhaseFieldGroupingDlg::OnBnClickedBtnPlayAnimation()
{
    if (m_bAnimating)
    {
        return;
    }

    m_bAnimating = true;
    m_animationStep = 0;
    m_animationTimer = SetTimer(1, 100, nullptr); // 100ms 间隔
}

void CPhaseFieldGroupingDlg::OnBnClickedBtnStopAnimation()
{
    if (m_animationTimer != 0)
    {
        KillTimer(m_animationTimer);
        m_animationTimer = 0;
    }
    m_bAnimating = false;
}

void CPhaseFieldGroupingDlg::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == 1 && m_bAnimating)
    {
        const auto& history = m_phaseField.GetEvolutionHistory();
        if (history.empty())
        {
            OnBnClickedBtnStopAnimation();
            return;
        }

        m_animationStep++;
        if (m_animationStep >= static_cast<int>(history.size()))
        {
            m_animationStep = 0; // 循环播放
        }

        CSliderCtrl* pSlider = (CSliderCtrl*)GetDlgItem(IDC_SLIDER_EVOLUTION);
        if (pSlider) pSlider->SetPos(m_animationStep);

        m_graphView.SetEvolutionStep(m_animationStep);

        CString label;
        label.Format(_T("步骤: %d / %d"), m_animationStep,
                     static_cast<int>(history.size()) - 1);
        SetDlgItemText(IDC_STATIC_EVOLUTION_STEP, label);
    }

    CDialogEx::OnTimer(nIDEvent);
}

// 自定义消息处理 --------------------------------------------------

LRESULT CPhaseFieldGroupingDlg::OnSimulationComplete(WPARAM wParam, LPARAM lParam)
{
    m_bSimulationRunning = false;
    m_pSimThread = nullptr;

    UpdateStatusDisplay();
    UpdateEvolutionSlider();

    // 更新结果信息
    CWnd* pResult = GetDlgItem(IDC_EDIT_RESULT_INFO);
    if (pResult)
    {
        CString info = _T("=== 相场演化完成 ===\n");
        info += m_experimentData.GetGroupSummary();

        CString energyInfo;
        int historyCount = static_cast<int>(m_phaseField.GetEvolutionHistory().size());
        energyInfo.Format(_T("\n\n最终能量: %.6f\n界面能: %.6f\n体积能: %.6f\n总迭代: %d\n演化记录: %d 步"),
                          m_phaseField.ComputeEnergy(),
                          m_phaseField.ComputeInterfaceEnergy(),
                          m_phaseField.ComputeBulkEnergy(),
                          m_phaseField.GetCurrentIteration(),
                          historyCount);
        info += energyInfo;
        pResult->SetWindowText(info);
    }

    // 如果当前在演化视图，更新显示
    if (m_currentViewMode == ViewMode::Evolution)
    {
        m_graphView.SetEvolutionStep(0);
        m_graphView.UpdateView();
    }

    // 提示用户演化数据已可用
    CString msg;
    int steps = static_cast<int>(m_phaseField.GetEvolutionHistory().size());
    msg.Format(_T("仿真已完成！\n共记录 %d 个演化步骤。\n\n可通过以下方式查看演化过程：\n1. 切换到'Evolution'视图\n2. 使用演化滑块或点击Play播放动画"), steps);
    MessageBox(msg, _T("完成"), MB_OK | MB_ICONINFORMATION);
    return 0;
}

LRESULT CPhaseFieldGroupingDlg::OnSimulationProgress(WPARAM wParam, LPARAM lParam)
{
    UpdateStatusDisplay();
    return 0;
}

// 菜单命令 --------------------------------------------------------

void CPhaseFieldGroupingDlg::OnFileLoadCsv()
{
    CString filePath = ShowOpenFileDialog(
        _T("CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"));
    if (filePath.IsEmpty()) return;

    if (m_experimentData.LoadFromCSV(filePath))
    {
        auto nodes = m_experimentData.ToSampleNodes();
        m_graph.Clear();
        m_graph.BuildFromSamples(nodes, 2.0);

        CRect viewRect;
        m_graphView.GetClientRect(&viewRect);
        m_graph.ComputeForceDirectedLayout(viewRect, 200, 8);

        m_graphView.SetGraph(&m_graph);
        m_phaseField.Initialize(&m_graph);
        m_graphView.SetPhaseFieldModel(&m_phaseField);  // 修复: 关联相场模型

        UpdateDataInfo();
        m_graphView.UpdateView();

        MessageBox(_T("CSV数据加载成功！"), _T("成功"), MB_OK | MB_ICONINFORMATION);
    }
    else
    {
        MessageBox(_T("加载CSV文件失败！"), _T("错误"), MB_OK | MB_ICONERROR);
    }
}

void CPhaseFieldGroupingDlg::OnFileLoadText()
{
    CString filePath = ShowOpenFileDialog(
        _T("Text Files (*.txt)|*.txt|All Files (*.*)|*.*||"));
    if (filePath.IsEmpty()) return;

    if (m_experimentData.LoadFromText(filePath))
    {
        auto nodes = m_experimentData.ToSampleNodes();
        m_graph.Clear();
        m_graph.BuildFromSamples(nodes, 2.0);

        CRect viewRect;
        m_graphView.GetClientRect(&viewRect);
        m_graph.ComputeForceDirectedLayout(viewRect, 200, 8);

        m_graphView.SetGraph(&m_graph);
        m_phaseField.Initialize(&m_graph);
        m_graphView.SetPhaseFieldModel(&m_phaseField);  // 修复: 关联相场模型

        UpdateDataInfo();
        m_graphView.UpdateView();

        MessageBox(_T("文本数据加载成功！"), _T("成功"), MB_OK | MB_ICONINFORMATION);
    }
    else
    {
        MessageBox(_T("加载文本文件失败！"), _T("错误"), MB_OK | MB_ICONERROR);
    }
}

void CPhaseFieldGroupingDlg::OnFileGenerate()
{
    ShowGenerateDialog();
}

void CPhaseFieldGroupingDlg::OnFileSaveResult()
{
    CString filePath = ShowSaveFileDialog(
        _T("CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"), _T("csv"));
    if (filePath.IsEmpty()) return;

    // 使用 CFile 直接写入，确保完整的换行符控制
    CFile file;
    if (!file.Open(filePath, CFile::modeCreate | CFile::modeWrite))
    {
        MessageBox(_T("无法创建文件！"), _T("错误"), MB_OK | MB_ICONERROR);
        return;
    }

    // 写入 UTF-8 BOM，确保 Excel 正确识别编码
    const unsigned char utf8BOM[] = { 0xEF, 0xBB, 0xBF };
    file.Write(utf8BOM, 3);

    const auto& nodes = m_graph.GetNodes();
    const auto& phaseValues = m_phaseField.GetPhaseValues();
    int nodeCount = static_cast<int>(nodes.size());
    const auto& samples = m_experimentData.GetSamples();
    int sampleCount = static_cast<int>(samples.size());
    int featureCount = m_experimentData.GetFeatureCount();

    // 辅助函数：写入UTF-8文本行（使用 Windows 换行符 \r\n）
    auto WriteLine = [&file](const CString& line)
    {
        // 将 CString (UTF-16) 转换为 UTF-8
        int utf8Len = WideCharToMultiByte(CP_UTF8, 0, line.GetString(), -1, nullptr, 0, nullptr, nullptr);
        if (utf8Len > 1)
        {
            std::vector<char> utf8Buf(utf8Len);
            WideCharToMultiByte(CP_UTF8, 0, line.GetString(), -1, utf8Buf.data(), utf8Len, nullptr, nullptr);
            file.Write(utf8Buf.data(), utf8Len - 1);  // -1 排除终止符
        }
        // 写入 Windows 换行符 \r\n
        const char crlf[] = "\r\n";
        file.Write(crlf, 2);
    };

    // 标题行（使用 ASCII 英文避免编码问题）
    CString header = _T("ID,Name,PhaseValue,GroupID,GroupLabel");
    for (int i = 0; i < featureCount; ++i)
    {
        CString fname = m_experimentData.GetFeatureName(i);
        header += _T(",") + fname;
    }
    WriteLine(header);

    // 数据行
    for (int i = 0; i < nodeCount; ++i)
    {
        double phaseVal = (i < static_cast<int>(phaseValues.size())) ? phaseValues[i] : 0.0;
        int groupId = nodes[i].groupId;
        if (groupId < 0)
            groupId = (phaseVal >= 0.0) ? 1 : 0;

        CString groupLabel;
        groupLabel.Format(_T("Group%d"), groupId + 1);

        CString line;
        line.Format(_T("%d,%s,%.6f,%d,%s"),
                    nodes[i].id,
                    nodes[i].name.GetString(),
                    phaseVal,
                    groupId,
                    groupLabel.GetString());

        if (i < sampleCount)
        {
            for (double f : samples[i].features)
            {
                CString val;
                val.Format(_T(",%.6f"), f);
                line += val;
            }
        }
        WriteLine(line);
    }

    file.Close();

    CString msg;
    msg.Format(_T("导出成功！共 %d 条记录。\n\n文件已保存为 UTF-8 格式（带BOM），可直接用 Excel 打开。"), nodeCount);
    MessageBox(msg, _T("成功"), MB_OK | MB_ICONINFORMATION);
}

void CPhaseFieldGroupingDlg::OnFileExit()
{
    PostMessage(WM_CLOSE);
}

void CPhaseFieldGroupingDlg::OnViewGraph()
{
    SwitchViewMode(ViewMode::GraphView);
}

void CPhaseFieldGroupingDlg::OnViewPhaseField()
{
    SwitchViewMode(ViewMode::PhaseField);
}

void CPhaseFieldGroupingDlg::OnViewEvolution()
{
    SwitchViewMode(ViewMode::Evolution);
    UpdateEvolutionSlider();
}

void CPhaseFieldGroupingDlg::OnViewMatrix()
{
    SwitchViewMode(ViewMode::MatrixView);
}

void CPhaseFieldGroupingDlg::OnViewGroups()
{
    SwitchViewMode(ViewMode::GroupResult);
}

void CPhaseFieldGroupingDlg::OnSimulationRun()
{
    RunSimulation();
}

void CPhaseFieldGroupingDlg::OnSimulationStep()
{
    if (m_graph.GetNodeCount() == 0) return;

    // 应用参数
    OnBnClickedBtnApplyParams();

    // 如果是第一次，初始化
    if (m_phaseField.GetNodeCount() == 0)
    {
        m_phaseField.Initialize(&m_graph);
        m_phaseField.ClearHistory();
        m_phaseField.StructuredInitialize();
    }

    // 单步执行
    if (m_bSemiImplicit)
    {
        m_phaseField.StepSemiImplicit();
    }
    else
    {
        m_phaseField.StepExplicitEuler();
    }

    m_phaseField.ApplyResultsToGraph();
    m_graphView.UpdateView();
    UpdateStatusDisplay();
    UpdateEvolutionSlider();
}

void CPhaseFieldGroupingDlg::OnSimulationReset()
{
    StopSimulation();
    m_phaseField.Initialize(&m_graph);
    m_phaseField.ClearHistory();
    m_phaseField.StructuredInitialize();
    m_graphView.UpdateView();
    UpdateStatusDisplay();
}

void CPhaseFieldGroupingDlg::OnHelpAbout()
{
    ShowAboutDialog();
}

void CPhaseFieldGroupingDlg::OnHelpDocumentation()
{
    ShowDocumentationDialog();
}

// 对话框 ----------------------------------------------------------

class CGenDataDialog : public CDialogEx
{
public:
    int m_nSamples;
    int m_nFeatures;
    int m_nGroups;

    CGenDataDialog(CWnd* pParent = nullptr)
        : CDialogEx(IDD_GENERATE_DATA_DIALOG, pParent)
        , m_nSamples(50)
        , m_nFeatures(5)
        , m_nGroups(2)
    {}

protected:
    virtual BOOL OnInitDialog()
    {
        CDialogEx::OnInitDialog();
        SetDlgItemInt(IDC_EDIT_SAMPLE_COUNT, m_nSamples);
        SetDlgItemInt(IDC_EDIT_FEATURE_COUNT, m_nFeatures);
        SetDlgItemInt(IDC_EDIT_GROUP_COUNT, m_nGroups);
        return TRUE;
    }

    virtual void OnOK()
    {
        m_nSamples = GetDlgItemInt(IDC_EDIT_SAMPLE_COUNT);
        m_nFeatures = GetDlgItemInt(IDC_EDIT_FEATURE_COUNT);
        m_nGroups = GetDlgItemInt(IDC_EDIT_GROUP_COUNT);
        CDialogEx::OnOK();
    }
};

void CPhaseFieldGroupingDlg::ShowGenerateDialog()
{
    CGenDataDialog dlg(this);
    dlg.m_nSamples = m_genSampleCount;
    dlg.m_nFeatures = m_genFeatureCount;
    dlg.m_nGroups = m_genGroupCount;

    if (dlg.DoModal() == IDOK)
    {
        m_genSampleCount = dlg.m_nSamples;
        m_genFeatureCount = dlg.m_nFeatures;
        m_genGroupCount = dlg.m_nGroups;

        if (m_experimentData.GenerateSyntheticData(m_genSampleCount,
                                                    m_genFeatureCount,
                                                    m_genGroupCount))
        {
            auto nodes = m_experimentData.ToSampleNodes();
            m_graph.Clear();
            m_graph.BuildFromSamples(nodes, 2.0);

            CRect viewRect;
            m_graphView.GetClientRect(&viewRect);
            m_graph.ComputeForceDirectedLayout(viewRect, 200, 8);

            m_graphView.SetGraph(&m_graph);
            m_phaseField.Initialize(&m_graph);
            m_graphView.SetPhaseFieldModel(&m_phaseField);  // 修复: 关联相场模型

            UpdateDataInfo();
            m_graphView.UpdateView();

            CString msg;
            msg.Format(_T("Generated: %d samples, %d features, %d groups"),
                       m_genSampleCount, m_genFeatureCount, m_genGroupCount);
            MessageBox(msg, _T("Success"), MB_OK | MB_ICONINFORMATION);
        }
    }
}

void CPhaseFieldGroupingDlg::ShowAboutDialog()
{
    CDialogEx(IDD_ABOUTBOX, this).DoModal();
}

class CDocDialog : public CDialogEx
{
public:
    CDocDialog(CWnd* pParent = nullptr)
        : CDialogEx(IDD_DOCUMENTATION_DIALOG, pParent) {}

protected:
    virtual BOOL OnInitDialog()
    {
        CDialogEx::OnInitDialog();
        CEdit* pEdit = (CEdit*)GetDlgItem(IDC_EDIT_DOC_TEXT);
        if (pEdit != nullptr)
        {
            pEdit->SetWindowText(m_docText);
        }
        return TRUE;
    }

public:
    CString m_docText;
};

void CPhaseFieldGroupingDlg::ShowDocumentationDialog()
{
    CDocDialog dlg(this);
    dlg.m_docText = _T(
        "Phase Field Data Grouping - User Guide\r\n"
        "========================================\r\n\r\n"
        "[Overview]\r\n"
        "This tool uses the Allen-Cahn phase field model on graphs to intelligently group experimental samples.\r\n"
        "It builds a similarity graph and simulates reaction-diffusion evolution, assigning groups based on phase field sign.\r\n\r\n"
        "[Core Algorithm]\r\n"
        "1. Graph: Weighted graph from Gaussian similarity of sample features\r\n"
        "2. Laplacian: L = D - A (Degree - Adjacency)\r\n"
        "3. Allen-Cahn: d(phi)/dt = eps^2 * L * phi - lambda * W'(phi)\r\n"
        "   W(phi) = (phi^2 - 1)^2 / 4 (double-well potential)\r\n"
        "4. Grouping: phi >= 0 -> Group 1, phi < 0 -> Group 0\r\n\r\n"
        "[Steps]\r\n"
        "1. Prepare data: Load CSV/Text or generate synthetic data\r\n"
        "2. Set parameters: epsilon, dt, lambda\r\n"
        "3. Run simulation: Click Run or press F5\r\n"
        "4. View results: Switch between 5 view modes\r\n\r\n"
        "[Shortcuts]\r\n"
        "F5  - Run simulation\r\n"
        "F10 - Single step\r\n"
        "Alt+C - Load CSV\r\n"
        "Alt+G - Generate data\r\n\r\n"
        "[Parameter Tips]\r\n"
        "- epsilon: 0.1~1.0 (interface thickness)\r\n"
        "- dt: 0.001~0.1 (time step, smaller = more stable)\r\n"
        "- lambda: 0.5~2.0 (reaction strength)\r\n"
        "- Semi-implicit is more stable than explicit Euler\r\n"
    );
    dlg.DoModal();
}

// 文件对话框 ------------------------------------------------------

CString CPhaseFieldGroupingDlg::ShowOpenFileDialog(LPCTSTR filter)
{
    CFileDialog dlg(TRUE, nullptr, nullptr,
                    OFN_HIDEREADONLY | OFN_FILEMUSTEXIST,
                    filter, this);
    if (dlg.DoModal() == IDOK)
    {
        return dlg.GetPathName();
    }
    return _T("");
}

CString CPhaseFieldGroupingDlg::ShowSaveFileDialog(LPCTSTR filter, LPCTSTR defaultExt)
{
    CFileDialog dlg(FALSE, defaultExt, nullptr,
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
                    filter, this);
    if (dlg.DoModal() == IDOK)
    {
        return dlg.GetPathName();
    }
    return _T("");
}
