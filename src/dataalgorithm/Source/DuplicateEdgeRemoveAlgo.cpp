#include "DuplicateEdgeRemoveAlgo.h"
#include "enhanced_logging.h"

// ���ƣ�ȥ���ظ���
// ��Ч��Selectʱ��Ч
//
// ԭ��
// 1.ȥ���㹻������ͶӰ�ص��Ĳ���
// 2.����������-�ߣ�Բ-Բ��Բ-������-��
// 3.ֻ������������-������������������ (�߶β��ܺͶ���ߵ�����һ�����ã�

class EdgeRemovalAlgo
{
public:
    void remove(std::vector<ElementBase*>& edges, std::vector<ElementBase*>& keptEdges, std::vector<ElementBase*>& removedEdges);
};

void EdgeRemovalAlgo::remove(std::vector<ElementBase*>& edges, std::vector<ElementBase*>& keptEdges, std::vector<ElementBase*>& removedEdges)
{
    LOG_INFO("Called with " << edges.size() << " edges");

    int count = (int)edges.size();
    if (count == 0) {
        LOG_WARNING("edges is empty");
        return;
    }
    
    // 0 : not processed. 1: to keep. -1: to remove
    std::vector<int> flags(count, 0);

    int tol = 2;
    for (int i = 0; i < count; i++)
    {
        auto pEdge1 = edges[i];
        if (flags[i] == -1)
        {
            continue;
        }

        for (int j = i + 1; j < count; j++)
        {
            if (flags[j] == -1)
            {
                continue;
            }

            auto pEdge2 = edges[j];
            EdgeDuplicationRel rel = GeoUtility::calcEdgesDupRel(pEdge1, pEdge2, tol);
            if (rel == DUP_REL_SAME_SEG || rel == DUP_REL_SAME_ARC || rel == DUP_REL_SAME_CIRCLE ||
                rel == DUP_REL_SEG2_IN_SEG1 || rel == DUP_REL_ARC2_IN_CIRCLE1)
            {
                flags[j] = -1;
                continue;
            }

            if (rel == DUP_REL_SEG1_IN_SEG2 || rel == DUP_REL_ARC1_IN_CIRCLE2)
            {
                flags[i] = -1;
                continue;
            }
        }
    }

    for (int i = 0; i < flags.size(); i++)
    {
        int flag = flags[i];
        auto pEdge = edges[i];

        if (flag == -1)
        {
            removedEdges.push_back(pEdge);
        }
        else
        {
            keptEdges.push_back(pEdge);
        }
    }

    LOG_INFO("Completed - kept: " << keptEdges.size() << ", removed: " << removedEdges.size());
    return;
}

void removeDuplicateEdges(std::vector<ElementBase*>& edges, std::vector<ElementBase*>& keptEdges, std::vector<ElementBase*>& removedEdges)
{
    LOG_INFO("Called with " << edges.size() << " edges");

    EdgeRemovalAlgo era;
    era.remove(edges, keptEdges, removedEdges);

    LOG_INFO("Completed");
    return;
}