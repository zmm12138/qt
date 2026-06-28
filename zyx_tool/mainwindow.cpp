//具体实现（包括创建 GUI、实现所有功能、处理事件）

#include "mainwindow.h"
#include <QFileDialog>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QApplication>
#include <QStatusBar>
#include <QPainter>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QDir>
#include <QFileInfo>
#include <QScrollBar>
#include <QRegularExpression>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QDebug>
#include <QMenu>
#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QLabel>
#include <QPixmap>
#include <QFileInfo>
#include <QTimer>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_dbManager(DatabaseManager::instance())  // 初始化数据库管理器
    , m_currentTrainingId(-1)
    , m_currentQuantId(-1)
    , m_graphicsView(nullptr)
    , m_comboBox(nullptr)
    , m_btnOpen(nullptr)
    , m_btnNext(nullptr)
    , m_btnSave(nullptr)
    , m_labelStatus(nullptr)
    , m_scene(nullptr)
    , m_pixmapItem(nullptr)
    , m_currentImageIndex(-1)
    , m_nextBoxId(0)
    , m_isDrawing(false)
    , m_currentClassId(0)
    , m_selectedBox(-1)
    , m_isMoving(false)
    , m_headerJustPrinted(false)
    , m_currentRotation(0)
    , m_isResizing(false)
    , m_resizeHandle(0)
    , m_currentResultsPath("")
    , m_currentResultIndex(-1)
    , m_labelPageInfo(nullptr)
{
    // 初始化数据库
    if (!m_dbManager.initDatabase("zyx_tool_data.db")) {
        QMessageBox::warning(this, "警告", "数据库初始化失败，数据将不会持久化保存");
    }

    setupUI();
    // 在构造函数内部添加
    m_quantProcess = new QProcess(this);
    m_quantProcess->setProcessChannelMode(QProcess::SeparateChannels);

    // 绑定量化专用的信号
    connect(m_quantProcess, &QProcess::readyReadStandardOutput, this, &MainWindow::onQuantReadyReadStdOut);
    connect(m_quantProcess, &QProcess::readyReadStandardError, this, &MainWindow::onQuantReadyReadStdErr);
    connect(m_quantProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MainWindow::onQuantFinished);
    // 初始化外部进程
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::SeparateChannels);

    // 绑定进程信号
    connect(m_process, &QProcess::readyReadStandardOutput, this, &MainWindow::onProcessReadyReadStdOut);
    connect(m_process, &QProcess::readyReadStandardError, this, &MainWindow::onProcessReadyReadStdErr);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MainWindow::onProcessFinished);
    initClasses();

    setWindowTitle("🚦 交通信号灯标注工具");
    resize(1400, 900);

    m_labelStatus->setText("✅ 就绪 | 请打开图片文件夹");
}

MainWindow::~MainWindow()
{
    for (auto box : m_boxes) {
        delete box->rectItem;
        delete box->textItem;
        delete box;
    }
}


//======================================== 主界面布局搭建 ===============================================
// 搭建顶层 TabWidget 框架，并将各个页面的具体搭建工作“下放”给对应的子函数，实现 UI 代码解耦。
void MainWindow::setupUI()
{
    // 创建中央控件和主选项卡
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setStyleSheet("QTabBar::tab { font-size: 14px; font-weight: bold; padding: 10px 20px; }");
    mainLayout->addWidget(m_tabWidget);

    // 创建四个独立页面
    QWidget* tabAnnotation = new QWidget();
    QWidget* tabTraining = new QWidget();
    QWidget* tabQuantization = new QWidget();
    QWidget* tabInference = new QWidget();

    m_tabWidget->addTab(tabAnnotation, "🎯 数据标注");
    m_tabWidget->addTab(tabTraining, "🚀 模型训练");
    m_tabWidget->addTab(tabQuantization, "🗜️ 模型量化");
    m_tabWidget->addTab(tabInference, "🔍 图像推理");

    // 分别初始化各个页面的 UI
    setupAnnotationTab(tabAnnotation);
    setupTrainingTab(tabTraining);
    setupQuantizationTab(tabQuantization);
    setupInferenceTab(tabInference);
}
//======================================== 主界面布局搭建 ===============================================


//======================================== 退出事件拦截 (安全机制) ===============================================
// 拦截用户点击右上角红叉 (X) 的行为。
// 原理：如果后台 YOLO 还在疯狂训练，直接关掉界面会导致 Python 变成“幽灵进程”永远跑在后台吃 CPU。这里做了一个强力防呆阻断。
void MainWindow::closeEvent(QCloseEvent *event)
{
    // 如果进程存在，并且正在运行
    if (m_process && m_process->state() == QProcess::Running) {

        // 弹出警告框确认
        int ret = QMessageBox::warning(this, "⚠️ 退出警告",
                                       "YOLO 训练正在后台运行！\n现在退出将强制终止训练，进度可能会丢失。\n\n确定要退出程序吗？",
                                       QMessageBox::Yes | QMessageBox::No,
                                       QMessageBox::No); // 默认高亮选“No”防误触

        if (ret == QMessageBox::Yes) {
            // 用户执意要退出，先杀掉后台 Python 进程
            m_process->kill();
            m_process->waitForFinished(2000); // 稍微等2秒，确保进程死透
            event->accept(); // 允许关闭窗口
        } else {
            // 用户后悔了，忽略关闭指令，留在软件里
            event->ignore();
        }
    } else {
        // 没有在训练，正常关闭软件
        event->accept();
    }
}
//======================================== 退出事件拦截 (安全机制) ===============================================