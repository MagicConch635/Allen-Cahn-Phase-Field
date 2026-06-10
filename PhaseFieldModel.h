#pragma once

// 相场模型核心类
// 实现图上的Allen-Cahn方程求解
// d(phi)/dt = -epsilon^2 * L * phi - W'(phi)
// 其中 W(phi) = (phi^2 - 1)^2 / 4 是双势阱函数

#include "Graph.h"

// 演化步骤数据（用于动画显示）
struct EvolutionStep
{
    int step;
    double time;
    std::vector<double> phaseValues;
    std::vector<int> groupAssignments;
    double energy;
};

class CPhaseFieldModel
{
public:
    CPhaseFieldModel();
    virtual ~CPhaseFieldModel();

    // 参数设置
    void SetEpsilon(double eps) { m_epsilon = eps; }
    void SetTimeStep(double dt) { m_dt = dt; }
    void SetMaxIterations(int maxIter) { m_maxIterations = maxIter; }
    void SetConvergenceTol(double tol) { m_convergenceTol = tol; }
    void SetReactionCoeff(double lambda) { m_lambda = lambda; }

    double GetEpsilon() const { return m_epsilon; }
    double GetTimeStep() const { return m_dt; }
    int GetMaxIterations() const { return m_maxIterations; }
    double GetConvergenceTol() const { return m_convergenceTol; }
    double GetReactionCoeff() const { return m_lambda; }

    // 初始化
    void Initialize(CGraph* pGraph);
    void SetInitialPhase(const std::vector<double>& initial);
    void RandomInitialize(unsigned int seed = 0);

    // 结构化初始化：基于图的Fiedler向量或数据特征设置初始条件
    // 确保相场初始值具有明确的两类结构，提高分组质量
    void StructuredInitialize();

    // K-way分组：通过递归二分实现多组分割
    // 返回每个节点所属的组ID (0, 1, 2, ...)
    std::vector<int> GetKWayAssignment(int k) const;

    // Allen-Cahn方程单步求解
    // d(phi)/dt = epsilon^2 * Delta(phi) - lambda * W'(phi)
    // 使用显式欧拉法
    bool StepExplicitEuler();

    // 使用半隐式格式（更稳定）
    bool StepSemiImplicit();

    // 完整演化
    bool Evolve(bool bSemiImplicit = true);

    // 能量计算
    double ComputeEnergy() const;
    double ComputeInterfaceEnergy() const;
    double ComputeBulkEnergy() const;

    // 双势阱函数 W(phi) = (phi^2 - 1)^2 / 4
    static double DoubleWellPotential(double phi);
    static double DoubleWellDerivative(double phi); // W'(phi) = phi^3 - phi

    // 获取结果
    const std::vector<double>& GetPhaseValues() const { return m_phase; }
    std::vector<int> GetGroupAssignment() const;
    int GetNodeCount() const { return static_cast<int>(m_phase.size()); }

    // 演化历史（用于可视化）
    const std::vector<EvolutionStep>& GetEvolutionHistory() const { return m_history; }
    void ClearHistory() { m_history.clear(); }
    void SetHistoryInterval(int interval) { m_historyInterval = interval; }

    // 检查收敛
    bool IsConverged() const { return m_bConverged; }
    int GetCurrentIteration() const { return m_currentIter; }

    // 将结果写回图的节点
    void ApplyResultsToGraph();

    // 记录历史步骤（内部辅助）
    void RecordHistoryStep(int step, double time);

private:
    CGraph* m_pGraph;
    std::vector<double> m_phase;        // 相场值
    std::vector<double> m_phasePrev;    // 上一步相场值

    // 参数
    double m_epsilon;       // 界面厚度参数
    double m_dt;            // 时间步长
    int m_maxIterations;    // 最大迭代次数
    double m_convergenceTol; // 收敛容差
    double m_lambda;        // 反应项系数

    // 状态
    bool m_bInitialized;
    bool m_bConverged;
    int m_currentIter;
    int m_historyInterval;

    std::vector<EvolutionStep> m_history;

    // 求解线性系统 (用于半隐式格式)
    std::vector<double> SolveLinearSystem(const std::vector<std::vector<double>>& A,
                                          const std::vector<double>& b);

    // 共轭梯度法
    std::vector<double> ConjugateGradient(const std::vector<std::vector<double>>& A,
                                          const std::vector<double>& b,
                                          int maxIter = 1000, double tol = 1e-8);
};
