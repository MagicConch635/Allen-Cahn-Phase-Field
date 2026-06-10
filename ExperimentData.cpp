#include "pch.h"
#include "ExperimentData.h"
#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CExperimentData::CExperimentData()
{
}

CExperimentData::~CExperimentData()
{
}

void CExperimentData::Clear()
{
    m_samples.clear();
    m_featureNames.clear();
}

void CExperimentData::AddSample(const ExperimentSample& sample)
{
    m_samples.push_back(sample);
}

int CExperimentData::GetFeatureCount() const
{
    if (m_samples.empty()) return 0;
    return static_cast<int>(m_samples[0].features.size());
}

CString CExperimentData::GetFeatureName(int index) const
{
    if (index >= 0 && index < static_cast<int>(m_featureNames.size()))
    {
        return m_featureNames[index];
    }
    CString name;
    name.Format(_T("特征%d"), index + 1);
    return name;
}

void CExperimentData::SetFeatureName(int index, const CString& name)
{
    if (index >= static_cast<int>(m_featureNames.size()))
    {
        m_featureNames.resize(index + 1);
    }
    m_featureNames[index] = name;
}

std::vector<SampleNode> CExperimentData::ToSampleNodes() const
{
    std::vector<SampleNode> nodes;
    for (const auto& sample : m_samples)
    {
        SampleNode node;
        node.id = sample.id;
        node.name = sample.name;
        node.features = sample.features;
        node.groupId = -1;
        node.phaseValue = 0.0;
        node.color = RGB(128, 128, 128);
        nodes.push_back(node);
    }
    return nodes;
}

CString CExperimentData::GetDataSummary() const
{
    CString summary;
    int n = GetSampleCount();
    int f = GetFeatureCount();
    summary.Format(_T("样本数量: %d\n特征维度: %d"), n, f);

    if (f > 0)
    {
        summary += _T("\n\n特征统计:\n");
        for (int i = 0; i < f; ++i)
        {
            double minVal, maxVal, avgVal;
            GetFeatureRange(i, minVal, maxVal);
            avgVal = 0.0;
            for (const auto& s : m_samples)
            {
                avgVal += s.features[i];
            }
            avgVal /= n;

            CString line;
            line.Format(_T("%s: [%.3f, %.3f], 均值=%.3f\n"),
                        GetFeatureName(i), minVal, maxVal, avgVal);
            summary += line;
        }
    }

    return summary;
}

void CExperimentData::GetFeatureRange(int featureIndex, double& minVal, double& maxVal) const
{
    minVal = maxVal = 0.0;
    if (m_samples.empty() || featureIndex < 0 ||
        featureIndex >= static_cast<int>(m_samples[0].features.size()))
    {
        return;
    }

    minVal = maxVal = m_samples[0].features[featureIndex];
    for (const auto& s : m_samples)
    {
        if (featureIndex < static_cast<int>(s.features.size()))
        {
            minVal = min(minVal, s.features[featureIndex]);
            maxVal = max(maxVal, s.features[featureIndex]);
        }
    }
}

std::vector<double> CExperimentData::GetNormalizedFeature(int featureIndex) const
{
    std::vector<double> result;
    double minVal, maxVal;
    GetFeatureRange(featureIndex, minVal, maxVal);
    double range = maxVal - minVal;
    if (range < 1e-10) range = 1.0;

    for (const auto& s : m_samples)
    {
        if (featureIndex < static_cast<int>(s.features.size()))
        {
            result.push_back((s.features[featureIndex] - minVal) / range);
        }
    }
    return result;
}

bool CExperimentData::LoadFromCSV(const CString& filePath)
{
    CStdioFile file;
    if (!file.Open(filePath, CFile::modeRead | CFile::typeText))
    {
        return false;
    }

    Clear();

    // 读取标题行
    CString header;
    if (!file.ReadString(header))
    {
        file.Close();
        return false;
    }

    auto headers = ParseCSVLine(header);
    // 假设前两个字段是ID和名称，最后一个是标签，中间是特征
    for (int i = 2; i < static_cast<int>(headers.size()) - 1; ++i)
    {
        m_featureNames.push_back(headers[i]);
    }

    // 读取数据行
    CString line;
    int id = 0;
    while (file.ReadString(line))
    {
        auto fields = ParseCSVLine(line);
        if (fields.size() < 3) continue;

        ExperimentSample sample;
        sample.id = id++;
        sample.name = fields[0];

        // 读取特征
        int featureEnd = static_cast<int>(fields.size()) - 1;
        for (int i = 1; i < featureEnd; ++i)
        {
            sample.features.push_back(CStringToDouble(fields[i]));
        }

        if (!fields.empty())
        {
            // 修复：std::vector 没有 getsize()，使用 back() 或 size()-1 获取最后一项
            sample.label = fields.back();
        }

        m_samples.push_back(sample);
    }

    file.Close();
    return !m_samples.empty();
}

bool CExperimentData::LoadFromText(const CString& filePath)
{
    // 简单文本格式：每行一个样本，数值用空格或制表符分隔
    CStdioFile file;
    if (!file.Open(filePath, CFile::modeRead | CFile::typeText))
    {
        return false;
    }

    Clear();

    CString line;
    int id = 0;
    while (file.ReadString(line))
    {
        line.Trim();
        if (line.IsEmpty() || line[0] == _T('#')) continue; // 跳过空行和注释

        ExperimentSample sample;
        sample.id = id++;
        sample.name.Format(_T("样本%d"), sample.id + 1);

        // 解析数值
        std::wstring wstr(line.GetString());
        std::wistringstream iss(wstr);
        double value;
        while (iss >> value)
        {
            sample.features.push_back(value);
        }

        if (!sample.features.empty())
        {
            m_samples.push_back(sample);
        }
    }

    file.Close();

    // 生成默认特征名
    int fcount = GetFeatureCount();
    for (int i = 0; i < fcount; ++i)
    {
        CString name;
        name.Format(_T("特征%d"), i + 1);
        m_featureNames.push_back(name);
    }

    return !m_samples.empty();
}

bool CExperimentData::GenerateSyntheticData(int numSamples, int numFeatures, int numGroups)
{
    if (numSamples <= 0 || numFeatures <= 0 || numGroups <= 0)
        return false;

    Clear();

    std::random_device rd;
    std::mt19937 gen(rd());

    // 为每个组生成中心点
    std::vector<std::vector<double>> centers(numGroups);
    for (int g = 0; g < numGroups; ++g)
    {
        centers[g].resize(numFeatures);
        std::uniform_real_distribution<> centerDist(-5.0, 5.0);
        for (int f = 0; f < numFeatures; ++f)
        {
            centers[g][f] = centerDist(gen);
        }
    }

    int samplesPerGroup = numSamples / numGroups;
    int id = 0;

    for (int g = 0; g < numGroups; ++g)
    {
        int count = (g == numGroups - 1) ?
                    (numSamples - g * samplesPerGroup) : samplesPerGroup;

        std::normal_distribution<> noise(0.0, 1.0);

        for (int i = 0; i < count; ++i)
        {
            ExperimentSample sample;
            sample.id = id++;
            sample.name.Format(_T("样本%d(G%d)"), sample.id + 1, g + 1);
            sample.label.Format(_T("组%d"), g + 1);

            for (int f = 0; f < numFeatures; ++f)
            {
                sample.features.push_back(centers[g][f] + noise(gen));
            }

            m_samples.push_back(sample);
        }
    }

    // 生成特征名
    for (int i = 0; i < numFeatures; ++i)
    {
        CString name;
        name.Format(_T("特征%d"), i + 1);
        m_featureNames.push_back(name);
    }

    return true;
}

bool CExperimentData::SaveToCSV(const CString& filePath)
{
    CStdioFile file;
    if (!file.Open(filePath, CFile::modeCreate | CFile::modeWrite | CFile::typeText))
    {
        return false;
    }

    // 写入标题 (使用ASCII避免编码问题, 显式\r\n)
    CString header = _T("ID,Name");
    for (int i = 0; i < GetFeatureCount(); ++i)
    {
        header += _T(",") + GetFeatureName(i);
    }
    header += _T(",Label\r\n");
    file.WriteString(header);

    // 写入数据
    for (const auto& sample : m_samples)
    {
        CString line;
        line.Format(_T("%d,%s"), sample.id, sample.name.GetString());
        for (double f : sample.features)
        {
            CString val;
            val.Format(_T(",%.6f"), f);
            line += val;
        }
        line += _T(",") + sample.label + _T("\r\n");
        file.WriteString(line);
    }

    file.Close();
    return true;
}

bool CExperimentData::SaveResults(const CString& filePath)
{
    CStdioFile file;
    if (!file.Open(filePath, CFile::modeCreate | CFile::modeWrite | CFile::typeText))
    {
        return false;
    }

    // 写入标题
    CString header = _T("ID,名称,相场值,分组");
    for (int i = 0; i < GetFeatureCount(); ++i)
    {
        header += _T(",") + GetFeatureName(i);
    }
    header += _T("\r\n");
    file.WriteString(header);

    // 写入数据
    for (const auto& sample : m_samples)
    {
        CString line;
        // 从label推导分组ID: "组1"->1, "组2"->2, etc.
        int derivedGroup = 0;
        _stscanf_s(sample.label.GetString(), _T("组%d"), &derivedGroup);
        double derivedPhase = (derivedGroup > 1) ? 1.0 : -1.0;
        line.Format(_T("%d,%s,%.6f,%s"),
                    sample.id,
                    sample.name.GetString(),
                    derivedPhase,
                    sample.label.GetString());
        for (double f : sample.features)
        {
            CString val;
            val.Format(_T(",%.6f"), f);
            line += val;
        }
        line += _T("\r\n");
        file.WriteString(line);
    }

    file.Close();
    return true;
}

void CExperimentData::SetGroupResult(int sampleIndex, int groupId)
{
    if (sampleIndex >= 0 && sampleIndex < static_cast<int>(m_samples.size()))
    {
        m_samples[sampleIndex].label.Format(_T("组%d"), groupId + 1);
    }
}

std::vector<int> CExperimentData::GetGroupCounts() const
{
    std::vector<int> counts;
    for (const auto& sample : m_samples)
    {
        int groupId = 0;
        if (_stscanf_s(sample.label.GetString(), _T("组%d"), &groupId) == 1)
        {
            groupId--; // 转换为0-based
            if (groupId >= static_cast<int>(counts.size()))
            {
                counts.resize(groupId + 1, 0);
            }
            counts[groupId]++;
        }
    }
    return counts;
}

CString CExperimentData::GetGroupSummary() const
{
    auto counts = GetGroupCounts();
    CString summary;
    int total = 0;
    for (size_t i = 0; i < counts.size(); ++i)
    {
        CString line;
        line.Format(_T("组%d: %d 个样本\n"), static_cast<int>(i) + 1, counts[i]);
        summary += line;
        total += counts[i];
    }
    CString totalLine;
    totalLine.Format(_T("总计: %d 个样本"), total);
    summary += totalLine;
    return summary;
}

std::vector<CString> CExperimentData::ParseCSVLine(const CString& line)
{
    std::vector<CString> fields;
    CString current;
    bool inQuotes = false;

    for (int i = 0; i < line.GetLength(); ++i)
    {
        TCHAR ch = line[i];
        if (ch == _T('"'))
        {
            inQuotes = !inQuotes;
        }
        else if (ch == _T(',') && !inQuotes)
        {
            current.Trim();
            fields.push_back(current);
            current.Empty();
        }
        else
        {
            current += ch;
        }
    }

    current.Trim();
    if (!current.IsEmpty() || !fields.empty())
    {
        fields.push_back(current);
    }

    return fields;
}

double CExperimentData::CStringToDouble(const CString& str)
{
    return _ttof(str.GetString());
}

CString CExperimentData::DoubleToCString(double val)
{
    CString str;
    str.Format(_T("%.6f"), val);
    return str;
}
