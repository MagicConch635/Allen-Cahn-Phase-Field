#include "pch.h"
#include "Graph.h"
#include <algorithm>
#include <random>
#include <cmath>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// 防止 Windows 头文件中定义的 min/max 宏干扰 std::min / std::max 或标识符
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

CGraph::CGraph()
{
}

CGraph::~CGraph()
{
    Clear();
}

void CGraph::Clear()
{
    m_nodes.clear();
    m_edges.clear();
    m_adjMatrix.clear();
    m_degMatrix.clear();
    m_lapMatrix.clear();
    m_normLapMatrix.clear();
    m_eigenvalues.clear();
    m_eigenvectors.clear();
}

void CGraph::AddNode(const SampleNode& node)
{
    m_nodes.push_back(node);
}

void CGraph::AddEdge(int from, int to, double weight)
{
    m_edges.emplace_back(from, to, weight);
}

double CGraph::EuclideanDistance(const std::vector<double>& a, const std::vector<double>& b)
{
    if (a.size() != b.size()) return -1.0;
    double sum = 0.0;
    for (size_t i = 0; i < a.size(); ++i)
    {
        double diff = a[i] - b[i];
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

double CGraph::GaussianSimilarity(const std::vector<double>& a, const std::vector<double>& b, double sigma)
{
    double dist = EuclideanDistance(a, b);
    if (dist < 0) return 0.0;
    return std::exp(-dist * dist / (2.0 * sigma * sigma));
}

void CGraph::BuildFromSamples(const std::vector<SampleNode>& samples, double sigma)
{
    Clear();
    m_nodes = samples;
    int n = static_cast<int>(m_nodes.size());
    if (n == 0) return;

    // 构建全连接图的边（使用高斯相似度）
    for (int i = 0; i < n; ++i)
    {
        for (int j = i + 1; j < n; ++j)
        {
            double sim = GaussianSimilarity(m_nodes[i].features, m_nodes[j].features, sigma);
            if (sim > 0.01) // 阈值过滤
            {
                AddEdge(i, j, sim);
            }
        }
    }

    // 构建各矩阵
    ComputeAdjacencyMatrix();
    ComputeDegreeMatrix();
    ComputeLaplacianMatrix();
}

void CGraph::ComputeAdjacencyMatrix()
{
    int n = GetNodeCount();
    m_adjMatrix.assign(n, std::vector<double>(n, 0.0));
    for (const auto& edge : m_edges)
    {
        m_adjMatrix[edge.from][edge.to] = edge.weight;
        m_adjMatrix[edge.to][edge.from] = edge.weight; // 无向图
    }
}

void CGraph::ComputeDegreeMatrix()
{
    int n = GetNodeCount();
    m_degMatrix.assign(n, std::vector<double>(n, 0.0));
    for (int i = 0; i < n; ++i)
    {
        double degree = 0.0;
        for (int j = 0; j < n; ++j)
        {
            degree += m_adjMatrix[i][j];
        }
        m_degMatrix[i][i] = degree;
    }
}

void CGraph::ComputeLaplacianMatrix()
{
    int n = GetNodeCount();
    m_lapMatrix.assign(n, std::vector<double>(n, 0.0));
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            m_lapMatrix[i][j] = m_degMatrix[i][j] - m_adjMatrix[i][j];
        }
    }
}

void CGraph::ComputeNormalizedLaplacian()
{
    int n = GetNodeCount();
    ComputeLaplacianMatrix();
    m_normLapMatrix.assign(n, std::vector<double>(n, 0.0));

    for (int i = 0; i < n; ++i)
    {
        double deg_ii = m_degMatrix[i][i];
        if (deg_ii < 1e-10) continue;
        double invSqrtDeg = 1.0 / std::sqrt(deg_ii);

        for (int j = 0; j < n; ++j)
        {
            double deg_jj = m_degMatrix[j][j];
            if (deg_jj < 1e-10) continue;
            m_normLapMatrix[i][j] = invSqrtDeg * m_lapMatrix[i][j] / std::sqrt(deg_jj);
        }
    }
}

std::vector<double> CGraph::MatrixVectorMultiply(
    const std::vector<std::vector<double>>& mat,
    const std::vector<double>& vec)
{
    int n = static_cast<int>(mat.size());
    std::vector<double> result(n, 0.0);
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            result[i] += mat[i][j] * vec[j];
        }
    }
    return result;
}

double CGraph::VectorDot(const std::vector<double>& a, const std::vector<double>& b)
{
    double sum = 0.0;
    for (size_t i = 0; i < a.size(); ++i)
    {
        sum += a[i] * b[i];
    }
    return sum;
}

double CGraph::VectorNorm(const std::vector<double>& vec)
{
    return std::sqrt(VectorDot(vec, vec));
}

void CGraph::VectorNormalize(std::vector<double>& vec)
{
    double norm = VectorNorm(vec);
    if (norm > 1e-10)
    {
        for (auto& v : vec)
        {
            v /= norm;
        }
    }
}

void CGraph::DeflateMatrix(std::vector<std::vector<double>>& mat,
                           const std::vector<double>& eigenvec,
                           double eigenval)
{
    int n = static_cast<int>(mat.size());
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            mat[i][j] -= eigenval * eigenvec[i] * eigenvec[j];
        }
    }
}

bool CGraph::PowerIteration(const std::vector<std::vector<double>>& matrix,
                            std::vector<double>& eigenvector,
                            double& eigenvalue,
                            int maxIter, double tol)
{
    int n = static_cast<int>(matrix.size());
    if (n == 0) return false;

    // 随机初始化
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(-1.0, 1.0);

    eigenvector.resize(n);
    for (int i = 0; i < n; ++i)
    {
        eigenvector[i] = dis(gen);
    }
    VectorNormalize(eigenvector);

    double prevEigenvalue = 0.0;
    for (int iter = 0; iter < maxIter; ++iter)
    {
        // y = A * x
        std::vector<double> y = MatrixVectorMultiply(matrix, eigenvector);

        // Rayleigh quotient
        double rayleigh = VectorDot(eigenvector, y);

        // 归一化
        VectorNormalize(y);
        eigenvector = y;
        eigenvalue = rayleigh;

        // 检查收敛
        if (std::abs(eigenvalue - prevEigenvalue) < tol)
        {
            return true;
        }
        prevEigenvalue = eigenvalue;
    }
    return true; // 达到最大迭代次数
}

bool CGraph::ComputeEigenvalues(int numEigenvalues)
{
    int n = GetNodeCount();
    if (n == 0) return false;

    ComputeNormalizedLaplacian();

    // 我们需要的是最小特征值，所以对 -L 进行幂迭代
    std::vector<std::vector<double>> negLap = m_normLapMatrix;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            negLap[i][j] = -negLap[i][j];
        }
    }

    m_eigenvalues.clear();
    m_eigenvectors.clear();

    int numToCompute = std::min(numEigenvalues, n);
    for (int k = 0; k < numToCompute; ++k)
    {
        std::vector<double> eigenvec;
        double eigenval;
        if (PowerIteration(negLap, eigenvec, eigenval))
        {
            m_eigenvalues.push_back(-eigenval); // 取反得到原矩阵的特征值
            m_eigenvectors.push_back(eigenvec);
            DeflateMatrix(negLap, eigenvec, -eigenval);
        }
    }

    return !m_eigenvalues.empty();
}

std::vector<int> CGraph::SpectralClustering(int k)
{
    int n = GetNodeCount();
    std::vector<int> clusters(n, 0);
    if (n == 0 || k <= 0) return clusters;

    // 计算前k个特征向量
    if (m_eigenvectors.size() < static_cast<size_t>(k))
    {
        ComputeEigenvalues(k);
    }

    if (m_eigenvectors.empty()) return clusters;

    // K-means on eigenvectors (simplified: use first non-trivial eigenvector for 2-way cut)
    if (k == 2 && m_eigenvectors.size() >= 2)
    {
        // 使用Fiedler向量（第二小特征值对应的特征向量）
        const auto& fiedler = m_eigenvectors[1];
        double median = 0.0;
        std::vector<double> sorted = fiedler;
        std::sort(sorted.begin(), sorted.end());
        median = sorted[n / 2];

        for (int i = 0; i < n; ++i)
        {
            clusters[i] = (fiedler[i] >= median) ? 1 : 0;
            m_nodes[i].groupId = clusters[i];
        }
    }
    else
    {
        // 对于k>2，使用第一特征向量的符号
        for (int i = 0; i < n; ++i)
        {
            double sum = 0.0;
            for (int j = 1; j < std::min(k, static_cast<int>(m_eigenvectors.size())); ++j)
            {
                sum += m_eigenvectors[j][i];
            }
            clusters[i] = (sum >= 0) ? 1 : 0;
            m_nodes[i].groupId = clusters[i];
        }
    }

    return clusters;
}

void CGraph::ComputeForceDirectedLayout(CRect rect, int iterations, int nodeSize)
{
    int n = GetNodeCount();
    if (n == 0) return;

    // 边距：考虑节点大小和标签空间
    // 左右留更多空间用于标签，上下留较少空间
    int hMargin = 20 + nodeSize;           // 水平边距
    int vMargin = 15 + nodeSize;           // 垂直边距
    int labelMargin = 60;                  // 右侧额外边距（用于标签）

    // 确保视图足够大
    int availableWidth = rect.Width() - hMargin - std::max(hMargin, labelMargin);
    int availableHeight = rect.Height() - vMargin * 2;
    if (availableWidth < 50 || availableHeight < 50)
    {
        // 视图太小，使用紧凑布局
        hMargin = 10 + nodeSize;
        vMargin = 10 + nodeSize;
        labelMargin = 20;
    }

    // 初始化随机位置（均匀分布在整个可用区域）
    std::random_device rd;
    std::mt19937 gen(rd());
    int xMin = rect.left + hMargin;
    int xMax = rect.right - std::max(hMargin, labelMargin);
    int yMin = rect.top + vMargin;
    int yMax = rect.bottom - vMargin;

    std::uniform_int_distribution<> xDist(xMin, std::max(xMin, xMax));
    std::uniform_int_distribution<> yDist(yMin, std::max(yMin, yMax));

    for (int i = 0; i < n; ++i)
    {
        m_nodes[i].position.x = xDist(gen);
        m_nodes[i].position.y = yDist(gen);
    }

    // 力导向布局迭代
    double area = static_cast<double>(rect.Width()) * static_cast<double>(rect.Height());
    double k = std::sqrt(area / std::max(n, 1));
    double temperature = rect.Width() / 10.0;
    double cooling = 0.95;

    // 中心引力系数（防止节点飘散）
    double centerGravity = 0.05;
    CPoint center((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);

    for (int iter = 0; iter < iterations; ++iter)
    {
        std::vector<CPoint> displacements(n, CPoint(0, 0));

        // 斥力（所有节点对）
        for (int i = 0; i < n; ++i)
        {
            for (int j = i + 1; j < n; ++j)
            {
                double dx = static_cast<double>(m_nodes[i].position.x - m_nodes[j].position.x);
                double dy = static_cast<double>(m_nodes[i].position.y - m_nodes[j].position.y);
                double dist = std::sqrt(dx * dx + dy * dy);
                if (dist < 1.0) dist = 1.0;

                double force = k * k / dist;
                double fx = force * dx / dist;
                double fy = force * dy / dist;

                displacements[i].x += static_cast<int>(fx);
                displacements[i].y += static_cast<int>(fy);
                displacements[j].x -= static_cast<int>(fx);
                displacements[j].y -= static_cast<int>(fy);
            }
        }

        // 引力（边连接的节点）
        for (const auto& edge : m_edges)
        {
            int i = edge.from;
            int j = edge.to;
            double dx = static_cast<double>(m_nodes[j].position.x - m_nodes[i].position.x);
            double dy = static_cast<double>(m_nodes[j].position.y - m_nodes[i].position.y);
            double dist = std::sqrt(dx * dx + dy * dy);
            if (dist < 1.0) dist = 1.0;

            double force = dist * dist / k * edge.weight;
            double fx = force * dx / dist;
            double fy = force * dy / dist;

            displacements[i].x += static_cast<int>(fx);
            displacements[i].y += static_cast<int>(fy);
            displacements[j].x -= static_cast<int>(fx);
            displacements[j].y -= static_cast<int>(fy);
        }

        // 中心引力（将所有节点 gently 拉向中心，防止飘散）
        for (int i = 0; i < n; ++i)
        {
            displacements[i].x += static_cast<int>((center.x - m_nodes[i].position.x) * centerGravity);
            displacements[i].y += static_cast<int>((center.y - m_nodes[i].position.y) * centerGravity);
        }

        // 应用位移（限制在温度范围内）
        for (int i = 0; i < n; ++i)
        {
            double dispDist = std::sqrt(static_cast<double>(displacements[i].x * displacements[i].x) +
                                        static_cast<double>(displacements[i].y * displacements[i].y));
            if (dispDist > 0)
            {
                double scale = std::min(dispDist, temperature) / dispDist;
                m_nodes[i].position.x += static_cast<int>(displacements[i].x * scale);
                m_nodes[i].position.y += static_cast<int>(displacements[i].y * scale);
            }

            // 限制在矩形内，考虑节点大小和标签空间
            int nodeHalf = nodeSize + 2;  // 额外2像素缓冲
            int rightBound = rect.right - labelMargin;  // 右侧留出标签空间

            m_nodes[i].position.x = std::max<long>(rect.left + hMargin,
                                        std::min<long>(rightBound - nodeHalf, m_nodes[i].position.x));
            m_nodes[i].position.y = std::max<long>(rect.top + vMargin,
                                        std::min<long>(rect.bottom - vMargin - nodeHalf, m_nodes[i].position.y));
        }

        temperature *= cooling;
    }
}
