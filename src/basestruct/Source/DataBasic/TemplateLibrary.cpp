#include "DataBasic/TemplateLibrary.h"

TemplateNode::TemplateNode() {
    m_pTemplateDraw = nullptr;
    m_nEnableAllMirror = 0;
    m_nChangeShape = 0;
    m_strTemplateName = "";
    m_nTemplateIndex = 0;
    m_nLimitAngle = 0;
    m_nMustMirror = 0;
    m_bSelect = false;
}
TemplateNode::~TemplateNode() {
    relaseTemplateNode();
}

TemplateNode* TemplateNode::clone()
{
    TemplateNode* tNewNode = new TemplateNode();
    tNewNode->m_pTemplateDraw = m_pTemplateDraw->Clone();
    tNewNode->m_nEnableAllMirror = m_nEnableAllMirror;
    tNewNode->m_nChangeShape = m_nChangeShape;
    tNewNode->m_strTemplateName = m_strTemplateName;
    tNewNode->m_nTemplateIndex = m_nTemplateIndex;
    tNewNode->m_nLimitAngle = m_nLimitAngle;
    tNewNode->m_nMustMirror = m_nMustMirror;
    tNewNode->m_bSelect = m_bSelect;
    return tNewNode;
}
void TemplateNode::relaseTemplateNode() {
    if (m_pTemplateDraw != nullptr) {
        delete m_pTemplateDraw;
        m_pTemplateDraw = nullptr;
    }
}
bool TemplateNode::get_select_std() {
    return m_bSelect;
}
void TemplateNode::set_select_std(bool bSelect) {
    m_bSelect = bSelect;
}
QString TemplateNode::get_template_name() {
    return m_strTemplateName;
}
void TemplateNode::set_template_name(QString strTemplateName) {
    m_strTemplateName = strTemplateName;
}
void TemplateNode::set_template_draw(CDraw* pDraw) {
    m_pTemplateDraw = pDraw;
}
CDraw* TemplateNode::get_template_draw() {
    return m_pTemplateDraw;
}
CDraw* TemplateNode::clone_template_draw() {
    CDraw* pDraw = m_pTemplateDraw->Clone();
    return pDraw;
}

int TemplateNode::get_template_process()
{
    return m_nEnableProcess;
}

void TemplateNode::set_template_process(int nEnablePorcess)
{
    m_nEnableProcess = nEnablePorcess;
}
int TemplateNode::get_template_index() {
    return m_nTemplateIndex;
}
void TemplateNode::set_template_index(int nTemplateIndex) {
    m_nTemplateIndex = nTemplateIndex;
}
int TemplateNode::get_template_all_mirror() {
    return m_nEnableAllMirror;
}
void TemplateNode::set_template_all_mirror(int nEnableMirror) {
    m_nEnableAllMirror = nEnableMirror;
}
int TemplateNode::get_template_shape() {
    return m_nChangeShape;
}
void TemplateNode::set_template_shape(int nChangeShape) {
    m_nChangeShape = nChangeShape;
}
int TemplateNode::get_template_mirror() {
    return m_nMustMirror;
}
void TemplateNode::set_template_mirror(int nMustMirror) {
    m_nMustMirror = nMustMirror;
}
int TemplateNode::get_template_lmt_angle() {
    return m_nLimitAngle;
}
void TemplateNode::set_template_lmt_angle(int nLimitAngle) {
    m_nLimitAngle = nLimitAngle;
}

TemplateLibrary::TemplateLibrary(QObject* parent) : QObject(parent)
{
}

TemplateLibrary::~TemplateLibrary()
{
    releaseTemplateList();
}

void TemplateLibrary::refreshList(QList<TemplateNode*>& tPieceList)
{
    releaseTemplateList();
    foreach(auto tNode, tPieceList) {
        m_TemplateList.append(tNode->clone());
    }
}

void TemplateLibrary::releaseTemplateList() {
    QList<TemplateNode*> tPieceList;
    foreach(auto pNode, m_TemplateList) {
        tPieceList.append(pNode);
    }
    m_TemplateList.clear();

    foreach(auto pNode, tPieceList) {
        delete pNode;
    }
    tPieceList.clear();
}

void TemplateLibrary::append(TemplateNode* pNode)
{
    m_TemplateList.append(pNode);
}

int TemplateLibrary::append_draw(CDraw* pDraw)
{
    int nLen = m_TemplateList.count();
    CDraw* pNewDraw = pDraw->Clone();
    CRectEx tOldRect = pDraw->CalcRect();
    QPoint ptCenter = tOldRect.CenterPoint();
    //    double dRadian = CadMath::AngleToRadian(90);
    //    pNewDraw->TransRotate(ptCenter.x(), ptCenter.y(), dRadian, true);

    pNewDraw->TransMove(-ptCenter.x(), -ptCenter.y());//平移

    TemplateNode* pNode = new TemplateNode();
    pNode->set_template_name("default");
    pNode->set_template_draw(pNewDraw);
    pNode->set_template_process(0);
    pNode->set_template_index(nLen);

    append(pNode);
    return nLen;
}
