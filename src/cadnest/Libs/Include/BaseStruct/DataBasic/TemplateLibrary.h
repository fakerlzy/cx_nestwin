#ifndef TEMPLATELIBRARY_H
#define TEMPLATELIBRARY_H

#include <QObject>
#include "CDraw.h"

class BASESTRUCT_EXPORT TemplateNode
{
public:

    TemplateNode* clone();
    TemplateNode();
    ~TemplateNode();
    void relaseTemplateNode();

    bool get_select_std();
    void set_select_std(bool bSelect);
    QString get_template_name();
    void set_template_name(QString strTemplateName);
    void set_template_draw(CDraw* pDraw);
    CDraw* get_template_draw();
    CDraw* clone_template_draw();
    int get_template_process();
    void set_template_process(int nEnablePorcess);
    int get_template_index();
    void set_template_index(int nTemplateIndex);
    int get_template_all_mirror();
    void set_template_all_mirror(int nEnableMirror);
    int get_template_shape();
    void set_template_shape(int nChangeShape);
    int get_template_mirror();
    void set_template_mirror(int nMustMirror);
    int get_template_lmt_angle();
    void set_template_lmt_angle(int nLimitAngle);

private:
    bool m_bSelect;//是否选中，0.未选中 1.选中 用于判断是否用于生成模版
    int m_nEnablePorcess;//是否加工
    int m_nTemplateIndex;//裁片编号
    int m_nEnableAllMirror;//是否需要左右镜像
    int m_nChangeShape;//启用微变形
    int m_nMustMirror;//强制镜像
    int m_nLimitAngle;//启用匹配角度限制
    CDraw* m_pTemplateDraw;
    QString m_strTemplateName;//裁片名称
};

class BASESTRUCT_EXPORT TemplateLibrary : public QObject
{
    Q_OBJECT
public:
    TemplateLibrary(QObject* parent = nullptr);
    ~TemplateLibrary();

    void refreshList(QList<TemplateNode*>& tPieceList);

    void releaseTemplateList();
    void append(TemplateNode* pNode);
    int append_draw(CDraw* pDraw);

public:
    QList<TemplateNode*> m_TemplateList; //存放文件下的不同裁片模板属性
};

#endif // TEMPLATELIBRARY_H
