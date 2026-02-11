#ifndef MAXLASERCAM_H
#define MAXLASERCAM_H

//#include "../AppMainFram/Include/Base/BaseModule.h"
#include "BaseModule.h"

#include <QFontDatabase>

#include <QMessageBox>
#include <QFileDialog>
#include <QCloseEvent>
#include <QTimer>
#include <QCoreApplication>
//#include "../../Cad2D/CPP/DataSource/data_source.h"
//#include "../FileMgeCad2D/Libs/FileHandler.h"1
#include <QPushButton>

class TMessageBox : public QMessageBox {
    Q_OBJECT
public:
    TMessageBox(QWidget* parent = nullptr) : QMessageBox(parent)
    {
        this->setStandardButtons(TMessageBox::Yes | TMessageBox::No | TMessageBox::Cancel);
        m_aBtn[0] = this->button(QMessageBox::Yes);
        m_aBtn[1] = this->button(QMessageBox::No);
        m_aBtn[2] = this->button(QMessageBox::Cancel);
        m_btn[0] = new QPushButton(this);
        m_btn[0]->setText("是");
        m_btn[1] = new QPushButton(this);
        m_btn[1]->setText("否");
        m_btn[2] = new QPushButton(this);
        m_btn[2]->setText("取消");
        connect(m_btn[0], &QPushButton::clicked, this, &TMessageBox::onbtn0Clicked);
        connect(m_btn[1], &QPushButton::clicked, this, &TMessageBox::onbtn1Clicked);
        connect(m_btn[2], &QPushButton::clicked, this, &TMessageBox::onbtn2Clicked);
    }
    QPushButton* m_btn[3]{ nullptr };
    QAbstractButton* m_aBtn[3]{ nullptr };

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        int width = 75;
        int height = 25;
        m_btn[2]->setGeometry(this->width() - width - 11, this->height() - height - 11, width, height);
        m_btn[1]->setGeometry(m_btn[2]->x() - width - 6, this->height() - height - 11, width, height);
        m_btn[0]->setGeometry(m_btn[1]->x() - width - 6, this->height() - height - 11, width, height);
    }

    void closeEvent(QCloseEvent* event) override {
        this->hide();  // 让窗口隐藏而不是关闭
        event->ignore();  // 忽略关闭事件，防止 Qt 继续处理
    }
private slots:
    void onbtn0Clicked() {
        this->hide();
        emit btnClicked(0);
    }
    void onbtn1Clicked() {
        this->hide();
        emit btnClicked(1);
    }
    void onbtn2Clicked() {
        this->hide();
        emit btnClicked(2);
    }

signals:
    void btnClicked(int);
};

class FileDialog : public QFileDialog {
    Q_OBJECT
public:
    FileDialog(QWidget* parent = nullptr) : QFileDialog(parent)
    {
    }

    FileDialog(QWidget* parent = nullptr,
        const QString& caption = QString(),
        const QString& directory = QString(),
        const QString& filter = QString()) : QFileDialog(parent, caption, directory, filter) {
        setAcceptMode(QFileDialog::AcceptSave);
        setFileMode(QFileDialog::AnyFile);
        // 监听后缀过滤器变更
        QObject::connect(this, &QFileDialog::filterSelected, [&](const QString& filter) {
            auto idx = filter.indexOf(".");
            if (idx > 0)
            {
                m_currentSuffix = filter.mid(idx, filter.size() - idx - 1);
            }
            });
    }

protected:
    void done(int result) override
    {
        if (result == 1)
        {
            QStringList selectedFiles = this->selectedFiles();
            if (!selectedFiles.isEmpty())
            {
                QString filePath = selectedFiles[0];
                //                if (m_currentSuffix.isEmpty())
                //                {//软件第一次打开，点保存按钮没有操作选择类型，会出现m_currentSuffix为空，靠m_openType去判断默认类型
                //                    if(m_openType==0){
                //                        m_currentSuffix = ".dxf";//解决问题《保存文件名称选择.yzt，打开文件名称仍显示dxf》
                //                    }
                //                    else if(m_openType==1){
                //                        m_currentSuffix= ".yzt";
                //                    }
                //                }
                //                //软件不是第一次打开，m_currentSuffix已经被赋值不为空，第二次打开保存按钮的弹框，默认只能保存yzt格式
                //                if(m_openType == 1){
                //                    m_currentSuffix= ".yzt";
                //                }
                if (filePath.indexOf(".") == -1)
                {
                    filePath.append(m_currentSuffix);
                }
                // 先保存需要发送的数据
                QString savedFilePath = filePath;
                QString savedSuffix = m_currentSuffix;
                int savedType = m_nType;
                
                // 先隐藏对话框
                this->hide();
                
                // 处理所有待处理的事件，确保隐藏操作完成
                QCoreApplication::processEvents();
				// 使用 QTimer::singleShot 延迟发送信号，确保对话框完全关闭后再触发后续操作
				QTimer::singleShot(100, this, [this, savedFilePath, savedSuffix, savedType]() {
					emit saveBtnClicked(savedFilePath, savedSuffix, savedType);
					});
                return; // 不调用父类 done()，避免重复触发
            }
        }
        // 对于其他情况（取消等）
        this->hide();
    }
    void reject() override
    {
        this->hide();
    }
    void closeEvent(QCloseEvent* event) override {
        this->hide();
        event->ignore();  // 忽略关闭事件，防止 Qt 继续处理
    }
public:

    QString m_currentSuffix;
    int m_nType = 0;//0.ProcessCad2D导出 1.FileMgeCad2D导出

signals:
    void saveBtnClicked(const QString&, const QString&,const int& nType=0);
};

class MaxLaserCam : public BaseModule
{
    Q_OBJECT

public:
    MaxLaserCam(QString name = "MaxLaserCam");
    ~MaxLaserCam();

    virtual void init() override;

    //module间通信
    virtual void handle_cmd(QString cmd) override;
    void TcpFileTransfer_cmd(QString cmd);
    void ComTcpClient_cmd(QString cmd);
    void HalconDKJ_cmd(QString cmd);
    void Qml_cmd(QString cmd);
    void ProcessCad2D_cmd(QString cmd);

    //########################QML接口函数######################
    Q_INVOKABLE QVariant  get_time() { return QTime::currentTime().toString("hh:mm:ss "); }
    Q_INVOKABLE QVariant  get_time_z() { return QTime::currentTime().toString("hh:mm:ss.zzz "); }

    Q_INVOKABLE QVariantList  get_laser_tech();//获取激光切割工艺
    Q_INVOKABLE QStringList get_fonts() {
        QFontDatabase fontbase;
        return fontbase.families();
    }
    Q_INVOKABLE QStringList get_single_line_fonts();
    //单个格式
    Q_INVOKABLE QStringList get_all_file(QString path, QString filter = "*");
    //多种格式
    Q_INVOKABLE QStringList get_all_files(QString path, QString filter = "*", int nAndDir = 0);
    Q_INVOKABLE QVariantList get_all_dirs(QString path);

    Q_INVOKABLE QVariantList get_dest_dirs(QString para_name);
    Q_INVOKABLE QVariantList get_all_pack_dirs();
    Q_INVOKABLE QVariantList get_all_material_dirs();
    Q_INVOKABLE QVariantList get_all_tech_dirs();

    Q_INVOKABLE QVariantList get_para_selector(QString paratile);
    Q_INVOKABLE QVariant get_foldernum(QString title);//获取目录编号

    Q_INVOKABLE void importFile(QString strPath = "");
    Q_INVOKABLE void exportFile(QString strPath = "");
    Q_INVOKABLE void tranFileToArm();//下载参数到终端
    Q_INVOKABLE void tranRestoreSettingsToArm();//下载出厂配置参数到终端
    Q_INVOKABLE void getFileFromArm();//从终端读取参数

    Q_INVOKABLE void importTechFile(QString strPath = "");
    Q_INVOKABLE void exportTechFile(QString strPath = "");
    Q_INVOKABLE void tranTechFileToArm();
    Q_INVOKABLE void getTechFileFromArm();

    Q_INVOKABLE void importLockFile(QString strPath = "");
    Q_INVOKABLE void exportLockFile(QString strPath = "");

    Q_INVOKABLE QVariantList get_curTextureValue();
    Q_INVOKABLE QVariant get_curTextureIndex();

    Q_INVOKABLE QStringList tool_GetDiskName();
    Q_INVOKABLE QString tool_GetSelPath();

    Q_INVOKABLE void refresh_para();

    Q_INVOKABLE void reload_para_pack();
    Q_INVOKABLE void updateCameraVisible(bool bStd);

    Q_INVOKABLE QVariant get_config_path(); //用于qml获取config文件夹路径

    Q_INVOKABLE QString tool_GetUserPath(QString strPathName);

public:
    void autoSaveDxfFile();

    void set_cur_module(QString strModuleID);//设置当前接收参数的module
    void send_para(QString strParaName, QVariant varValue);//通过写对应module的ini文件实现参数传递

    void exportSubFile(QString ini_file, QSettings* pSet);
    void importSubFile(QString ini_file, QSettings* pSet);
    void importSubFile_para(QString ini_file, QSettings* pSet);

    void deleteMaterial(QString strPack, QString strMaterial);
    void AddNewMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);
    void modifyMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);

    void deleteMaterial_Glue(QString strPack, QString strMaterial);
    void AddNewMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);
    void modifyMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);

    bool delete_file(QString strPath); //删除对应路径的文件或者文件夹
    bool _clearDir(QString path);

    QFileInfoList ergodic_compression_my(QDataStream& t_stream, QString rootPath, QString filePath);
    //压缩文件
    void compression_file_my(QString srcPath, QString destPath, QString strSuffix = ".yszip");
    //解压文件
    void decompression_file_my(QString srcPathAndName, QString destPath);
    void ergodic_decompression_my(QDataStream& t_stream, QString rootPath, QString filePath);

    //文件导入导出
    int export_file(int nType=0);

    QString save_file(int nType = 0);
signals:
    void qml_recvlog(QString str);
    void update_paralist();
private:
    QString    m_strTechPath = QString("%1/Config/TechLibrary/").arg(STR_MACRO(PRO_PATH));//工艺参数相关文件存放目录
    QString    m_strParaPath = QString("%1/Config/").arg(STR_MACRO(PRO_PATH));//工艺参数相关文件存放目录
    QString    m_strRootPath = QString("%1/").arg(STR_MACRO(PRO_PATH));//软件根目录
    QString    m_strVisionPath = QString("%1/Vision/").arg(STR_MACRO(PRO_PATH));//vision相关文件存放目录
    QString  m_strYstPath = QString("%1/Project/").arg(STR_MACRO(PRO_PATH));//yzt相关文件存放目录

    QString m_strCurModuleID;

    double m_dLastMaterialThick = 0;//记录上次一的材质厚度。
    double m_dLastThcikOffset = 0.0;//记录上次材质偏移值

    FileDialog* m_fileDialog = nullptr;
    FileDialog* m_fileDialog1 = nullptr;
    void getSavedFilePath(const QString& filepath, const QString& currentSuffix,const int& nType);
    void getSavedPath(const QString& filepath, const QString& currentSuffix,const int& nType);
    uint8_t m_optionType = 0;
    uint8_t m_openType = 0;//0.保存多个类型文件  1.只保存yzt文件
    QString m_strProjectPath;
    QString m_strCurFileName;
    uint8_t m_mbxType = 0;
    TMessageBox* m_MBox = nullptr;
    void newDrawBtnClicked(int btnIdx);
};

#endif // PARAMMGE_H
