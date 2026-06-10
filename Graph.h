#pragma once

// 图论核心类
// 实现邻接矩阵、度矩阵、拉普拉斯矩阵及相关图算法
// 为相场模型提供图结构基础

#include <vector>
#include <cmath>

// 样本节点结构
struct SampleNode
{
    int id;                     // 节点编号
    CString name;               // 样本名称
    std::vector<double> features; // 特征向量
    double phaseValue;          // 相场值（用于分组）
    int groupId;                // 所属组ID (-1表示未分组)
    CPoint position;            // 2D显示位置
    COLORREF color;             // 显示颜色

    SampleNode() : id(0), phaseValue(0.0), groupId(-1), color(RGB(128, 128, 128)) {}
};

// 边结构
struct Edge
{
    int from;       // 起点
    int to;         // 终点
    double weight;  // 权重（相似度）

    Edge(int f, int t, double w) : from(f), to(t), weight(w) {}
};

class CGraph
{
public:
    CGraph();
    virtual ~CGraph();

    // 图构建
    void Clear();
    void AddNode(const SampleNode& node);
    void AddEdge(int from, int to, double weight);
    void BuildFromSamples(const std::vector<SampleNode>& samples, double sigma = 1.0);

    // 相似度计算
    static double GaussianSimilarity(const std::vector<double>& a, const std::vector<double>& b, double sigma);
    static double EuclideanDistance(const std::vector<double>& a, const std::vector<double>& b);

    // 矩阵运算
    void ComputeAdjacencyMatrix();
    void ComputeDegreeMatrix();
    void ComputeLaplacianMatrix();      // L = D - A
    void ComputeNormalizedLaplacian();  // L_sym = D^(-1/2) * L * D^(-1/2)

    // 特征值/特征向量计算（幂迭代法）
    bool ComputeEigenvalues(int numEigenvalues);
    bool PowerIteration(const std::vector<std::vector<double>>& matrix,
                        std::vector<double>& eigenvector, double& eigenvalue,
                        int maxIter = 1000, double tol = 1e-6);

    // 图分割（基于相场值）
    std::vector<int> SpectralClustering(int k);

    // Getters
    int GetNodeCount() const { return static_cast<int>(m_nodes.size()); }
    int GetEdgeCount() const { return static_cast<int>(m_edges.size()); }
    const std::vector<SampleNode>& GetNodes() const { return m_nodes; }
    std::vector<SampleNode>& GetNodes() { return m_nodes; }
    const std::vector<Edge>& GetEdges() const { return m_edges; }
    const std::vector<std::vector<double>>& GetAdjacencyMatrix() const { return m_adjMatrix; }
    const std::vector<std::vector<double>>& GetDegreeMatrix() const { return m_degMatrix; }
    const std::vector<std::vector<double>>& GetLaplacianMatrix() const { return m_lapMatrix; }
    const std::vector<std::vector<double>>& GetNormalizedLaplacian() const { return m_normLapMatrix; }
    const std::vector<double>& GetEigenvalues() const { return m_eigenvalues; }
    const std::vector<std::vector<double>>& GetEigenvectors() const { return m_eigenvectors; }

    // 布局算法
    void ComputeForceDirectedLayout(CRect rect, int iterations = 100, int nodeSize = 8);

private:
    std::vector<SampleNode> m_nodes;
    std::vector<Edge> m_edges;

    // 矩阵
    std::vector<std::vector<double>> m_adjMatrix;
    std::vector<std::vector<double>> m_degMatrix;
    std::vector<std::vector<double>> m_lapMatrix;
    std::vector<std::vector<double>> m_normLapMatrix;

    // 特征分解
    std::vector<double> m_eigenvalues;
    std::vector<std::vector<double>> m_eigenvectors;

    // 矩阵运算辅助函数
    std::vector<double> MatrixVectorMultiply(const std::vector<std::vector<double>>& mat, const std::vector<double>& vec);
    double VectorDot(const std::vector<double>& a, const std::vector<double>& b);
    double VectorNorm(const std::vector<double>& vec);
    void VectorNormalize(std::vector<double>& vec);
    void DeflateMatrix(std::vector<std::vector<double>>& mat, const std::vector<double>& eigenvec, double eigenval);
};
