#include "pch.h"
#include "PhaseFieldModel.h"
#include <random>
#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPhaseFieldModel::CPhaseFieldModel()
    : m_pGraph(nullptr)
    , m_epsilon(0.5)
    , m_dt(0.01)
    , m_maxIterations(1000)
    , m_convergenceTol(1e-6)
    , m_lambda(1.0)
    , m_bInitialized(false)
    , m_bConverged(false)
    , m_currentIter(0)
    , m_historyInterval(1)
{
}

CPhaseFieldModel::~CPhaseFieldModel()
{
}

void CPhaseFieldModel::Initialize(CGraph* pGraph)
{
    m_pGraph = pGraph;
    int n = pGraph->GetNodeCount();
    m_phase.resize(n, 0.0);
    m_phasePrev.resize(n, 0.0);
    m_bInitialized = true;
    m_bConverged = false;
    m_currentIter = 0;
    m_history.clear();
}

void CPhaseFieldModel::SetInitialPhase(const std::vector<double>& initial)
{
    if (!m_bInitialized) return;
    int n = static_cast<int>(m_phase.size());
    int copySize = min(static_cast<int>(initial.size()), n);
    for (int i = 0; i < copySize; ++i)
    {
        m_phase[i] = initial[i];
    }
    m_phasePrev = m_phase;
}

void CPhaseFieldModel::RandomInitialize(unsigned int seed)
{
    if (!m_bInitialized) return;
    int n = static_cast<int>(m_phase.size());

    std::mt19937 gen(seed == 0 ? std::random_device{}() : seed);
    // 增大扰动范围到[-0.5, 0.5]，确保正负值都有足够的驱动力
    std::uniform_real_distribution<> dis(-0.5, 0.5);

    for (int i = 0; i < n; ++i)
    {
        m_phase[i] = dis(gen);
    }
    m_phasePrev = m_phase;

    // 保存初始状态到历史 (注意: 调用者需确保history已清空或需要step0)
    RecordHistoryStep(0, 0.0);
}

void CPhaseFieldModel::StructuredInitialize()
{
    if (!m_bInitialized || m_pGraph == nullptr) return;
    int n = static_cast<int>(m_phase.size());
    if (n == 0) return;

    const auto& nodes = m_pGraph->GetNodes();

    // 策略: 基于样本第一特征的排序来分配初始符号
    // 收集第一特征值并排序，前半部分取正，后半部分取负
    std::vector<std::pair<double, int>> sortedByFeature;
    for (int i = 0; i < n; ++i)
    {
        double val = 0.0;
        if (!nodes[i].features.empty())
            val = nodes[i].features[0];
        sortedByFeature.push_back({val, i});
    }

    std::sort(sortedByFeature.begin(), sortedByFeature.end());

    // 前半部分设为 +0.5 (正)，后半部分设为 -0.5 (负)
    int half = n / 2;
    for (int i = 0; i < n; ++i)
    {
        int idx = sortedByFeature[i].second;
        m_phase[idx] = (i < half) ? 0.5 : -0.5;
    }

    // 添加微小随机扰动打破对称性
    std::mt19937 gen(std::random_device{}());
    std::normal_distribution<> noise(0.0, 0.05);
    for (int i = 0; i < n; ++i)
    {
        m_phase[i] += noise(gen);
    }

    m_phasePrev = m_phase;

    // 保存初始状态
    RecordHistoryStep(0, 0.0);
}

void CPhaseFieldModel::RecordHistoryStep(int step, double time)
{
    EvolutionStep evoStep;
    evoStep.step = step;
    evoStep.time = time;
    evoStep.phaseValues = m_phase;
    evoStep.groupAssignments = GetGroupAssignment();
    evoStep.energy = ComputeEnergy();
    m_history.push_back(evoStep);
}


double CPhaseFieldModel::DoubleWellPotential(double phi)
{
    double phi2 = phi * phi;
    return (phi2 - 1.0) * (phi2 - 1.0) / 4.0;
}

double CPhaseFieldModel::DoubleWellDerivative(double phi)
{
    return phi * phi * phi - phi; // phi^3 - phi
}

bool CPhaseFieldModel::StepExplicitEuler()
{
    if (!m_bInitialized || m_pGraph == nullptr) return false;

    int n = static_cast<int>(m_phase.size());
    const auto& laplacian = m_pGraph->GetLaplacianMatrix();

    m_phasePrev = m_phase;

    // phi_new = phi_old + dt * (epsilon^2 * Delta(phi) - lambda * W'(phi))
    for (int i = 0; i < n; ++i)
    {
        // 计算图拉普拉斯作用于phi: (L * phi)_i = sum_j L_ij * phi_j
        double lapPhi = 0.0;
        for (int j = 0; j < n; ++j)
        {
            lapPhi += laplacian[i][j] * m_phasePrev[j];
        }

        double diffusion = m_epsilon * m_epsilon * lapPhi;
        double reaction = -m_lambda * DoubleWellDerivative(m_phasePrev[i]);

        m_phase[i] = m_phasePrev[i] + m_dt * (diffusion + reaction);
    }

    m_currentIter++;

    // 每步都记录历史（确保演化动画有完整数据）
    RecordHistoryStep(m_currentIter, m_currentIter * m_dt);

    // 检查收敛
    double maxDiff = 0.0;
    for (int i = 0; i < n; ++i)
    {
        maxDiff = max(maxDiff, fabs(m_phase[i] - m_phasePrev[i]));
    }

    if (maxDiff < m_convergenceTol)
    {
        m_bConverged = true;
    }

    return true;
}

bool CPhaseFieldModel::StepSemiImplicit()
{
    if (!m_bInitialized || m_pGraph == nullptr) return false;

    int n = static_cast<int>(m_phase.size());
    const auto& laplacian = m_pGraph->GetLaplacianMatrix();

    m_phasePrev = m_phase;

    // 半隐式格式:
    // (I + dt * epsilon^2 * L) * phi_new = phi_old - dt * lambda * W'(phi_old)
    // 令 A = I + dt * epsilon^2 * L, b = phi_old - dt * lambda * W'(phi_old)

    std::vector<std::vector<double>> A(n, std::vector<double>(n, 0.0));
    std::vector<double> b(n, 0.0);

    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            if (i == j)
                A[i][j] = 1.0 + m_dt * m_epsilon * m_epsilon * laplacian[i][j];
            else
                A[i][j] = m_dt * m_epsilon * m_epsilon * laplacian[i][j];
        }
        b[i] = m_phasePrev[i] - m_dt * m_lambda * DoubleWellDerivative(m_phasePrev[i]);
    }

    // 使用共轭梯度法求解
    m_phase = ConjugateGradient(A, b, 1000, 1e-8);

    m_currentIter++;

    // 每步都记录历史（确保演化动画有完整数据）
    RecordHistoryStep(m_currentIter, m_currentIter * m_dt);

    // 检查收敛
    double maxDiff = 0.0;
    for (int i = 0; i < n; ++i)
    {
        maxDiff = max(maxDiff, fabs(m_phase[i] - m_phasePrev[i]));
    }

    if (maxDiff < m_convergenceTol)
    {
        m_bConverged = true;
    }

    return true;
}

bool CPhaseFieldModel::Evolve(bool bSemiImplicit)
{
    if (!m_bInitialized) return false;

    m_bConverged = false;

    for (int iter = m_currentIter; iter < m_maxIterations; ++iter)
    {
        bool success = bSemiImplicit ? StepSemiImplicit() : StepExplicitEuler();
        if (!success) return false;

        if (m_bConverged)
        {
            // 收敛已在RecordHistoryStep中记录，无需重复
            break;
        }
    }

    ApplyResultsToGraph();
    return true;
}

double CPhaseFieldModel::ComputeEnergy() const
{
    return ComputeInterfaceEnergy() + ComputeBulkEnergy();
}

double CPhaseFieldModel::ComputeInterfaceEnergy() const
{
    if (!m_bInitialized || m_pGraph == nullptr) return 0.0;

    int n = static_cast<int>(m_phase.size());
    const auto& adjMatrix = m_pGraph->GetAdjacencyMatrix();

    double energy = 0.0;
    for (int i = 0; i < n; ++i)
    {
        for (int j = i + 1; j < n; ++j)
        {
            double diff = m_phase[i] - m_phase[j];
            energy += 0.5 * m_epsilon * m_epsilon * adjMatrix[i][j] * diff * diff;
        }
    }
    return energy;
}

double CPhaseFieldModel::ComputeBulkEnergy() const
{
    if (!m_bInitialized) return 0.0;

    double energy = 0.0;
    for (double phi : m_phase)
    {
        energy += m_lambda * DoubleWellPotential(phi);
    }
    return energy;
}

std::vector<int> CPhaseFieldModel::GetGroupAssignment() const
{
    int n = static_cast<int>(m_phase.size());
    std::vector<int> groups(n, 0);
    for (int i = 0; i < n; ++i)
    {
        groups[i] = (m_phase[i] >= 0.0) ? 1 : 0;
    }
    return groups;
}

std::vector<int> CPhaseFieldModel::GetKWayAssignment(int k) const
{
    int n = static_cast<int>(m_phase.size());
    std::vector<int> groups(n, 0);
    if (k <= 1) return groups;

    // 将相场值排序后等宽分桶
    std::vector<std::pair<double, int>> sorted(n);
    for (int i = 0; i < n; ++i)
    {
        sorted[i] = {m_phase[i], i};
    }
    std::sort(sorted.begin(), sorted.end());

    // 等宽分配到k个组
    int perGroup = n / k;
    int remainder = n % k;
    int pos = 0;
    for (int g = 0; g < k; ++g)
    {
        int count = perGroup + (g < remainder ? 1 : 0);
        for (int i = 0; i < count; ++i)
        {
            groups[sorted[pos + i].second] = g;
        }
        pos += count;
    }
    return groups;
}

void CPhaseFieldModel::ApplyResultsToGraph()
{
    if (m_pGraph == nullptr) return;

    auto& nodes = m_pGraph->GetNodes();
    int n = min(static_cast<int>(m_phase.size()), static_cast<int>(nodes.size()));

    std::vector<int> groups = GetGroupAssignment();

    // 多组颜色表（支持最多6组）
    COLORREF groupColors[] = {
        RGB(100, 150, 255),  // 蓝
        RGB(255, 100, 100),  // 红
        RGB(100, 255, 100),  // 绿
        RGB(255, 200, 100),  // 橙
        RGB(200, 100, 255),  // 紫
        RGB(255, 255, 100),  // 黄
    };
    int numColors = sizeof(groupColors) / sizeof(groupColors[0]);

    for (int i = 0; i < n; ++i)
    {
        nodes[i].phaseValue = m_phase[i];
        nodes[i].groupId = groups[i];
        int colorIdx = max(0, min(groups[i], numColors - 1));
        nodes[i].color = groupColors[colorIdx];
    }
}

std::vector<double> CPhaseFieldModel::SolveLinearSystem(
    const std::vector<std::vector<double>>& A,
    const std::vector<double>& b)
{
    return ConjugateGradient(A, b);
}

std::vector<double> CPhaseFieldModel::ConjugateGradient(
    const std::vector<std::vector<double>>& A,
    const std::vector<double>& b,
    int maxIter, double tol)
{
    int n = static_cast<int>(b.size());
    std::vector<double> x(n, 0.0);

    // r = b - A * x
    std::vector<double> r(n);
    for (int i = 0; i < n; ++i)
    {
        double Ax = 0.0;
        for (int j = 0; j < n; ++j)
        {
            Ax += A[i][j] * x[j];
        }
        r[i] = b[i] - Ax;
    }

    std::vector<double> p = r;
    double rsOld = 0.0;
    for (int i = 0; i < n; ++i)
    {
        rsOld += r[i] * r[i];
    }

    for (int iter = 0; iter < maxIter; ++iter)
    {
        // A * p
        std::vector<double> Ap(n, 0.0);
        for (int i = 0; i < n; ++i)
        {
            for (int j = 0; j < n; ++j)
            {
                Ap[i] += A[i][j] * p[j];
            }
        }

        double pAp = 0.0;
        for (int i = 0; i < n; ++i)
        {
            pAp += p[i] * Ap[i];
        }

        if (fabs(pAp) < 1e-15) break;

        double alpha = rsOld / pAp;

        for (int i = 0; i < n; ++i)
        {
            x[i] += alpha * p[i];
            r[i] -= alpha * Ap[i];
        }

        double rsNew = 0.0;
        for (int i = 0; i < n; ++i)
        {
            rsNew += r[i] * r[i];
        }

        if (sqrt(rsNew) < tol) break;

        double beta = rsNew / rsOld;
        for (int i = 0; i < n; ++i)
        {
            p[i] = r[i] + beta * p[i];
        }

        rsOld = rsNew;
    }

    return x;
}
