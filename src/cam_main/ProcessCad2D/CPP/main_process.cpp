#include "Tools/acppmain_process.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QDateTime>
#include <QMessageBox>
#include <QTextCodec>
#include <QTranslator>
#include <qfontdatabase.h>

#ifdef Q_OS_WIN
#include <Windows.h>
#include <DbgHelp.h>
#include <locale.h>
//#include "../CopyDll/widget.h"

static std::string ws2s(const std::wstring& ws)
{
    std::string curLocale = setlocale(LC_ALL, NULL);     //curLocale="C"
    setlocale(LC_ALL, "chs");

    const wchar_t* wcs = ws.c_str();
    size_t dByteNum = sizeof(wchar_t) * ws.size() + 1;
    //cout << "ws.size():" << ws.size() << endl;

    char* dest = new char[dByteNum];
    wcstombs_s(NULL, dest, dByteNum, wcs, _TRUNCATE);
    std::string result = dest;
    delete[] dest;
    setlocale(LC_ALL, curLocale.c_str());

    return result;
}

// 进行程序异常捕获
LONG ApplicationCrashHandler(EXCEPTION_POINTERS* pException) {//程式异常捕获
    //创建 Dump 文件
    QString filename = QDateTime::currentDateTime().toString("yyyy年MM月dd日HH时mm分ss秒") + ".dmp";

#ifdef UNICODE
    auto cStr = filename.toStdWString().c_str();
#else
    std::string stdStr = ws2s(filename.toStdWString());
    auto cStr = stdStr.c_str();
#endif

    HANDLE hDumpFile = CreateFile(cStr, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hDumpFile != INVALID_HANDLE_VALUE) {
        //Dump信息
        MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
        dumpInfo.ExceptionPointers = pException;
        dumpInfo.ThreadId = GetCurrentThreadId();
        dumpInfo.ClientPointers = TRUE;
        //写入Dump文件内容
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hDumpFile, MiniDumpNormal, &dumpInfo, NULL, NULL);
    }
    //这里弹出一个错误对话框并退出程序
    EXCEPTION_RECORD* record = pException->ExceptionRecord;
    QString errCode(QString::number(record->ExceptionCode, 16)), errAdr(QString::number((uint)record->ExceptionAddress, 16)), errMod;
    QMessageBox::critical(NULL, "程式崩溃", "<FONT size=4><div><b>对于发生的错误，表示诚挚的歉意</b><br/></div>" +
        QString("<div>错误代码：%1</div><div>错误地址：%2</div></FONT>").arg(errCode).arg(errAdr) +
        QString("<div>错误日志文件：%1 </div>").arg(filename) +
        QString("<div>请把日志文件提交给技术员分析处理，谢谢！</div>"),
        QMessageBox::Ok);

    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

int main(int argc, char* argv[])
{
#ifdef Q_OS_WIN // 记录软件崩溃日志
    SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)ApplicationCrashHandler);//注冊异常捕获函数
#endif

    // 生成LOG日志
    //qInstallMessageHandler(outputMessage);

    // 软件环境配置
    QApplication app(argc, argv);
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

    QString strPath = QString("%1/Config/").arg(STR_MACRO(PARA_PATH));   //开发模式下的路径名
    GlobalPara* para = GlobalPara::get_instance();
    para->set_para_path(strPath);
    para->init_parameters(strPath);//初始化全局参数配置文件
    QString strLogFilePath = para->try_get_para("m_strLogFilePath", "0").toString();
    para->set_logfile_path(strLogFilePath);//初始化日志文件路径
    QString    strVisionPath = QString("%1/Language/").arg(STR_MACRO(PRO_PATH));//
    QString pathLanguage = qApp->applicationDirPath() + "/Language";
    QFileInfo infoVision(pathLanguage);
    if (infoVision.exists()) {
        strVisionPath = pathLanguage + "/";
    }

    QTranslator translator;
    QVariant tVar;
    QString language = "英文";
    //tVar = para->try_get_para("m_strLanguage","简体中文");
        //language = tVar.toString();
    int nLanguage = para->try_get_para("m_nPCLanguage", "0").toInt();
    if (nLanguage == 0) { language = "简体中文"; }
    else if (nLanguage == 1) { language = "英文"; }
    else if (nLanguage == 2) { language = "西班牙文"; }
    else if (nLanguage == 3) { language = "葡萄牙文"; }
    else if (nLanguage == 4) { language = "德语"; }
    else if (nLanguage == 5) { language = "法语"; }
    else if (nLanguage == 6) { language = "波兰语"; }

    if (language == "简体中文") {
        translator.load(strVisionPath + "Translate_CN.qm");
    }
    else if (language == "英文") {
        translator.load(strVisionPath + "Translate_EN.qm");
    }
    else if (language == "西班牙文") {
        translator.load(strVisionPath + "Translate_ES.qm");
    }
    else if (language == "葡萄牙文") {
        translator.load(strVisionPath + "Translate_PT.qm");
    }
    else if (language == "德语") {
        translator.load(strVisionPath + "Translate_DE.qm");
    }
    else if (language == "法语") {
        translator.load(strVisionPath + "Translate_FR.qm");
    }
    else if (language == "波兰语") {
        translator.load(strVisionPath + "Translate_PO.qm");
    }
    else {
        translator.load(strVisionPath + "Translate_CN.qm");
    }
    app.installTranslator(&translator);

    QString  m_strFontPath = QString("%1/QML/Fonts/").arg(STR_MACRO(PRO_PATH));//第三方字体文件存放目录
    QString fontPath = qApp->applicationDirPath() + "/Fonts";
    QFileInfo infofont(fontPath);
    if (infofont.exists()) {
        m_strFontPath = fontPath + "/";
    }

    // 加载自定义字体文件
    int fontId = QFontDatabase::addApplicationFont(m_strFontPath + "SourceHanSansCN-Regular.ttf");
    if (fontId != -1) {
        // 获取字体族名称
        QString fontName = QFontDatabase::applicationFontFamilies(fontId).at(0);

        // 使用自定义字体
        QFont font;
        font.setFamily(fontName);
        font.setPointSize(10);
        //        font.setPixelSize(15);
        QApplication::setFont(font);
    }

    //    ABuilder builer(&app);
    //    builer.init_all();

    int nNeedCheckDoubleExe = para->try_get_para("m_nNeedCheckDoubleExe", "0").toInt();

    if (nNeedCheckDoubleExe == 1) {
#ifdef Q_OS_WIN
        //L"字符串"：表示将ANSI字符串转换成unicode的字符串，使每个字符占两个字节


#ifdef UNICODE
        HANDLE mutex = ::CreateMutex(Q_NULLPTR, true, L"CraftExpress_lase");
#else
        std::string stdStr = ws2s(L"CraftExpress_lase");
        auto cStr = stdStr.c_str();
        HANDLE mutex = ::CreateMutex(Q_NULLPTR, true, cStr);
#endif

        if (GetLastError() == ERROR_ALREADY_EXISTS)
        {
            QMessageBox waringBox(QMessageBox::Warning, QStringLiteral("Warning"), QStringLiteral("Craft Express is running,Don't open again!"));
            waringBox.setButtonText(QMessageBox::Ok, QStringLiteral("OK"));
            waringBox.setStandardButtons(QMessageBox::Ok);
            waringBox.exec();

            ::CloseHandle(mutex);
            return 0;
        }
#endif
    }
    else {
        //para->set_para("m_nNeedCheckDoubleExe","1");
    }

    //    Widget w;
    //    w.show();

        // 进入架构部分
    ACppMain cpp_main;
    cpp_main.init_all();

    return app.exec();
}
