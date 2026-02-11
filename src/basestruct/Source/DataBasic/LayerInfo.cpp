#include "DataBasic/LayerInfo.h"
#include "DataBasic/ColorInit.h"
#include "DataBasic/global.h"
LayerInfo::LayerInfo(QObject* parent) : QObject(parent)
{
}

LayerInfo::~LayerInfo()
{
    release_info();
}

void LayerInfo::WriteDataFile(QDataStream& yztCmd)
{
    int nLen = m_LayerList.count();
    //    foreach(auto layerNode,m_LayerList){
    //        if(layerNode.m_nVisible==1){
    //            layerNode.WriteDataFile(yztCmd);
    //            nLen++;
    //        }
    //    }
    yztCmd << nLen;
    foreach(auto layerNode, m_LayerList) {
        //        if(layerNode.m_nVisible==1){
        layerNode->WriteDataFile(yztCmd);
        //        }
    }
}

void LayerInfo::ReadDataFile(QDataStream& yztCmd)
{
    int nLen;
    yztCmd >> nLen;
    if (m_LayerList.count() != 0) {
        m_LayerList.clear();
    }
    for (int i = 0; i < nLen; i++) {
        LayerNode* tNode = new LayerNode();
        tNode->ReadDataFile(yztCmd);
        m_LayerList.append(tNode);
    }
}

/** 根据从CAD获取最新的图层数据，更新图层信息
 * @brief refreshList
 * @param nLayerArr
 * @param nNum
 */
void LayerInfo::refreshList(int* nLayerArr, int nNum) {
    //把新的图层加入到链表
    for (int i = 0; i < nNum; i++) {
        if (nLayerArr[i] == 1)//i数值对应的图层号有CDraw图形
        {
            bool bHave = false;
            foreach(auto tNode, m_LayerList) {//检测在图层链表里是否已经存在该图层数据，没有再后面新建，有就直接跳过
                if (tNode->m_nLayer == i) {
                    bHave = true;
                    break;
                }
            }
            if (bHave == false) {
                LayerNode* newNode = new LayerNode();
                newNode->m_nLayer = i;
                newNode->m_clrLayer = g_CadColor.m_Color[i].name();
                newNode->m_nTechNameType = 0;
                m_LayerList.append(newNode);
            }
        }
    }

    //把已经不存在的图层从链表里去除
    int j = 0;
    foreach(auto tNode, m_LayerList) {
        bool bHave = false;
        for (int i = 0; i < nNum; i++) {
            if (nLayerArr[i] == 1) {
                if (tNode->m_nLayer == i) {
                    bHave = true;
                    break;
                }
            }
        }
        if (bHave == false) {
            //删除该节点
            delete m_LayerList[j];
            m_LayerList.removeAt(j);
        }
        else {
            j++;
        }
    }
}

void LayerInfo::release_info()
{
    foreach(auto pNode, m_LayerList) {
        delete pNode;
    }
    m_LayerList.clear();
}

LayerNode::LayerNode()
{
}
LayerNode::~LayerNode()
{
    release_node();
}

void LayerNode::WriteDataFile(QDataStream& yztCmd)
{
    yztCmd << m_nLayer;
    //yztCmd << m_clrLayer;
    yztCmd << m_nTechNameType;
    yztCmd << m_bSelect;
    yztCmd << m_nVisible;
}

void LayerNode::ReadDataFile(QDataStream& yztCmd)
{
    yztCmd >> m_nLayer;
    m_clrLayer = g_CadColor.m_Color[m_nLayer].name();
    yztCmd >> m_nTechNameType;
    yztCmd >> m_bSelect;
    yztCmd >> m_nVisible;
}

void LayerNode::release_node()
{
    if (m_ScanList.count() != 0) {
        foreach(auto pDraw, m_ScanList) {
            delete pDraw;
        }
    }
    m_ScanList.clear();
}