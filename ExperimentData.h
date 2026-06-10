#pragma once

// 实验数据管理类
// 负责加载、保存、管理实验样本数据

#include "Graph.h"

// 实验样本结构
struct ExperimentSample
{
    int id;
    CString name;
    std::vector<double> features;
    CString label;
    CString description;

    ExperimentSample() : id(0) {}
};

class CExperimentData
{
public:
    CExperimentData();
    virtual ~CExperimentData();

    // 数据加载
    bool LoadFromCSV(const CString& filePath);
    bool LoadFromText(const CString& filePath);
    bool GenerateSyntheticData(int numSamples, int numFeatures, int numGroups);

    // 数据保存
    bool SaveToCSV(const CString& filePath);
    bool SaveResults(const CString& filePath);

    // 数据管理
    void Clear();
    void AddSample(const ExperimentSample& sample);
    int GetSampleCount() const { return static_cast<int>(m_samples.size()); }
    const std::vector<ExperimentSample>& GetSamples() const { return m_samples; }
    std::vector<ExperimentSample>& GetSamples() { return m_samples; }

    // 转换为图节点
    std::vector<SampleNode> ToSampleNodes() const;

    // 数据信息
    int GetFeatureCount() const;
    CString GetFeatureName(int index) const;
    void SetFeatureName(int index, const CString& name);
    CString GetDataSummary() const;

    // 分组结果
    void SetGroupResult(int sampleIndex, int groupId);
    std::vector<int> GetGroupCounts() const;
    CString GetGroupSummary() const;

    // 获取特征范围（用于归一化）
    void GetFeatureRange(int featureIndex, double& minVal, double& maxVal) const;
    std::vector<double> GetNormalizedFeature(int featureIndex) const;

private:
    std::vector<ExperimentSample> m_samples;
    std::vector<CString> m_featureNames;

    // 解析CSV行
    std::vector<CString> ParseCSVLine(const CString& line);
    double CStringToDouble(const CString& str);
    CString DoubleToCString(double val);
};
