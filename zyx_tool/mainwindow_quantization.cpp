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


// 构建“模型量化”页面的全部 UI 控件（左右分栏布局：左侧参数看板与控制面板，右侧动态日志输出），并绑定启动量化按钮的信号与槽。
void MainWindow::setupQuantizationTab(QWidget* tab)
{
    // 创建主水平布局
    QHBoxLayout* mainLayout = new QHBoxLayout(tab);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    mainLayout->setSpacing(15);

    // ================= 左侧：参数看板与控制面板 =================
    QGroupBox* configBox = new QGroupBox("🗜️ 量化配置", tab);
    configBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 15px; border: 2px solid #0078d4; border-radius: 8px; margin-top: 12px; padding-top: 18px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; color: #0078d4; }"
        );
    QVBoxLayout* configLayout = new QVBoxLayout(configBox);
    configLayout->setSpacing(12);
    configLayout->setContentsMargins(15, 20, 15, 15);

    // ===== 量化类型 =====
    QLabel* lblType = new QLabel("📋 量化类型", tab);
    lblType->setStyleSheet("font-size: 13px; font-weight: bold; color: #333;");
    configLayout->addWidget(lblType);

    QLabel* typeValue = new QLabel("训练后量化 (Post-Training Quantization)", tab);
    typeValue->setStyleSheet(
        "font-size: 13px; color: #0078d4; font-weight: bold; "
        "background: #E3F2FD; border-radius: 4px; padding: 5px 12px;"
        );
    configLayout->addWidget(typeValue);

    // ===== 量化途径 =====
    QLabel* lblMethod = new QLabel("🔧 量化途径", tab);
    lblMethod->setStyleSheet("font-size: 13px; font-weight: bold; color: #333; margin-top: 8px;");
    configLayout->addWidget(lblMethod);

    QLabel* methodValue = new QLabel("PyTorch 自带量化 (Dynamic Quantization)", tab);
    methodValue->setStyleSheet(
        "font-size: 13px; color: #0078d4; font-weight: bold; "
        "background: #E3F2FD; border-radius: 4px; padding: 5px 12px;"
        );
    configLayout->addWidget(methodValue);

    // ===== 分隔线 =====
    QFrame* line = new QFrame(tab);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background-color: #ddd; max-height: 1px; margin: 8px 0;");
    configLayout->addWidget(line);

    // ===== 量化参数详情 =====
    QLabel* lblParams = new QLabel("⚙️ 量化参数详情", tab);
    lblParams->setStyleSheet("font-size: 13px; font-weight: bold; color: #333;");
    configLayout->addWidget(lblParams);

    QGridLayout* paramsLayout = new QGridLayout();
    paramsLayout->setSpacing(6);
    paramsLayout->setContentsMargins(0, 5, 0, 5);

    QString paramLabelStyle = "font-size: 12px; color: #555; font-weight: bold;";
    QString paramValueStyle = "font-size: 12px; color: #333; font-family: 'Consolas', monospace;";

    // 输入精度
    QLabel* lblInputPrec = new QLabel("输入精度:", tab);
    lblInputPrec->setStyleSheet(paramLabelStyle);
    QLabel* inputPrec = new QLabel("FP32", tab);
    inputPrec->setStyleSheet(paramValueStyle);
    paramsLayout->addWidget(lblInputPrec, 0, 0);
    paramsLayout->addWidget(inputPrec, 0, 1);

    // 输出精度
    QLabel* lblOutputPrec = new QLabel("输出精度:", tab);
    lblOutputPrec->setStyleSheet(paramLabelStyle);
    QLabel* outputPrec = new QLabel("INT8 (qint8)", tab);
    outputPrec->setStyleSheet(paramValueStyle);
    paramsLayout->addWidget(lblOutputPrec, 1, 0);
    paramsLayout->addWidget(outputPrec, 1, 1);

    // 量化算子
    QLabel* lblOps = new QLabel("量化算子:", tab);
    lblOps->setStyleSheet(paramLabelStyle);
    QLabel* ops = new QLabel("torch.nn.Linear (全连接层)", tab);
    ops->setStyleSheet(paramValueStyle);
    paramsLayout->addWidget(lblOps, 2, 0);
    paramsLayout->addWidget(ops, 2, 1);

    // 部署设备
    QLabel* lblDevice = new QLabel("部署设备:", tab);
    lblDevice->setStyleSheet(paramLabelStyle);
    QLabel* device = new QLabel("CPU", tab);
    device->setStyleSheet(paramValueStyle);
    paramsLayout->addWidget(lblDevice, 3, 0);
    paramsLayout->addWidget(device, 3, 1);

    // 导出格式
    QLabel* lblFormat = new QLabel("导出格式:", tab);
    lblFormat->setStyleSheet(paramLabelStyle);
    QLabel* format = new QLabel("TorchScript (.torchscript)", tab);
    format->setStyleSheet(paramValueStyle);
    paramsLayout->addWidget(lblFormat, 4, 0);
    paramsLayout->addWidget(format, 4, 1);

    configLayout->addLayout(paramsLayout);

    // ===== 分隔线 =====
    QFrame* line2 = new QFrame(tab);
    line2->setFrameShape(QFrame::HLine);
    line2->setStyleSheet("background-color: #ddd; max-height: 1px; margin: 8px 0;");
    configLayout->addWidget(line2);

    // ===== 输入模型路径（可设置） =====
    QLabel* lblModelPath = new QLabel("📂 输入模型路径", tab);
    lblModelPath->setStyleSheet("font-size: 13px; font-weight: bold; color: #333;");
    configLayout->addWidget(lblModelPath);

    QWidget* modelRow = new QWidget(tab);
    QHBoxLayout* modelRowLayout = new QHBoxLayout(modelRow);
    modelRowLayout->setContentsMargins(0, 0, 0, 0);
    modelRowLayout->setSpacing(5);

    m_editQuantModelPath = new QLineEdit(tab);
    m_editQuantModelPath->setText("C:/Users/96089/PycharmProjects/zyx_results/yolo_traffic_lights2/weights/best.pt");
    m_editQuantModelPath->setStyleSheet(
        "QLineEdit { font-size: 12px; padding: 6px 10px; border: 2px solid #ddd; border-radius: 5px; background: #f9f9f9; }"
        "QLineEdit:focus { border-color: #0078d4; background: #fff; }"
        );
    m_editQuantModelPath->setMinimumHeight(32);

    QPushButton* btnBrowseModel = new QPushButton("浏览", tab);
    btnBrowseModel->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; border-radius: 4px; padding: 4px 10px; font-size: 11px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1976D2; }"
        );
    btnBrowseModel->setFixedHeight(32);

    modelRowLayout->addWidget(m_editQuantModelPath);
    modelRowLayout->addWidget(btnBrowseModel);

    configLayout->addWidget(modelRow);

    connect(btnBrowseModel, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "选择模型文件", "", "PyTorch Model (*.pt);;All Files (*)");
        if (!path.isEmpty()) {
            m_editQuantModelPath->setText(path);
        }
    });

    configLayout->addSpacing(10);

    // 开始量化按钮
    m_btnStartQuant = new QPushButton("⚡ 启动量化", tab);
    m_btnStartQuant->setMinimumHeight(48);
    m_btnStartQuant->setStyleSheet(
        "QPushButton {"
        "  background-color: #0078d4; color: white; font-size: 15px; font-weight: bold;"
        "  border-radius: 6px; border: none;"
        "}"
        "QPushButton:hover { background-color: #005a9e; }"
        "QPushButton:pressed { background-color: #004578; }"
        "QPushButton:disabled { background-color: #cccccc; color: #666666; }"
        );
    configLayout->addWidget(m_btnStartQuant);

    configLayout->addStretch();

    // ================= 右侧：独立日志显示区域 =================
    QGroupBox* logBox = new QGroupBox("📜 量化过程日志", tab);
    logBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 15px; border: 2px solid #4CAF50; border-radius: 8px; margin-top: 12px; padding-top: 18px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; color: #4CAF50; }"
        );
    QVBoxLayout* logLayout = new QVBoxLayout(logBox);
    logLayout->setContentsMargins(8, 12, 8, 8);

    m_textQuantLog = new QTextEdit(tab);
    m_textQuantLog->setReadOnly(true);
    m_textQuantLog->setStyleSheet(
        "background-color: #1e1e1e; "
        "color: #00ff00; "
        "font-family: 'Consolas', 'Monaco', monospace; "
        "font-size: 13px; "
        "border-radius: 4px; "
        "padding: 10px;"
        );
    logLayout->addWidget(m_textQuantLog);

    // 调整左右宽度比例为 1:2
    mainLayout->addWidget(configBox, 1);
    mainLayout->addWidget(logBox, 2);

    // 绑定信号
    connect(m_btnStartQuant, &QPushButton::clicked, this, &MainWindow::onStartQuantClicked);
}


// 响应“启动量化”按钮。验证输入模型路径后，创建数据库量化记录，并启动后台 Python 进程执行 PyTorch 动态量化。
void MainWindow::onStartQuantClicked() {
    if (m_quantProcess->state() == QProcess::Running) return;

    QString modelPath = m_editQuantModelPath->text();
    if (modelPath.isEmpty()) {
        m_textQuantLog->append("<font color='red'>❌ 错误：请选择模型文件路径！</font>");
        return;
    }

    if (!QFile::exists(modelPath)) {
        m_textQuantLog->append("<font color='red'>❌ 错误：找不到模型文件，请确认路径是否正确！</font>");
        return;
    }

    m_textQuantLog->clear();
    m_textQuantLog->append("🚀 [系统] 正在启动 PyTorch PTQ 动态量化流程...");
    m_textQuantLog->append("📋 量化类型: 训练后量化 (PTQ)");
    m_textQuantLog->append("🔧 量化途径: PyTorch 自带动态量化");
    m_textQuantLog->append("📂 模型路径: " + modelPath);
    m_textQuantLog->append("📤 导出格式: TorchScript");
    m_textQuantLog->append("─────────────────────────────────");

    // 创建量化记录
    QuantizationRecord record;
    record.inputModelPath = modelPath;
    record.quantType = "PTQ";
    record.quantMethod = "Dynamic Quantization";
    record.format = "torchscript";
    record.startTime = QDateTime::currentDateTime();
    record.status = "running";

    // 尝试获取关联的训练ID
    TrainingRecord latestTrain = m_dbManager.getLatestTrainingRecord();
    record.trainingId = latestTrain.id;

    m_currentQuantId = m_dbManager.insertQuantizationRecord(record);
    if (m_currentQuantId > 0) {
        m_textQuantLog->append(QString("💾 量化记录已保存到数据库 (ID: %1)").arg(m_currentQuantId));
    }

    QString pythonExe = "D:/Anaconda/python.exe";
    QString scriptPath = "C:/Users/96089/PycharmProjects/zyx_tool/quantize_model.py";

    QStringList arguments;
    arguments << scriptPath
              << "--weights" << modelPath
              << "--format" << "torchscript"
              << "--int8" << "True";

    m_btnStartQuant->setEnabled(false);
    m_btnStartQuant->setText("⌛ 量化中...");

    m_quantProcess->start(pythonExe, arguments);
}


// 异步截获后台 Python 进程的正常打印输出 (stdout)，并实时追加到界面右侧的黑框日志中，提供过程反馈。
void MainWindow::onQuantReadyReadStdOut() {
    QByteArray data = m_quantProcess->readAllStandardOutput();
    QString text = QString::fromUtf8(data);

    // 清理 ANSI 颜色字符
    QRegularExpression ansiRegex("\\x1b\\[[0-9;]*[a-zA-Z]");
    text.remove(ansiRegex);

    m_textQuantLog->moveCursor(QTextCursor::End);
    m_textQuantLog->insertPlainText(text);
    m_textQuantLog->verticalScrollBar()->setValue(m_textQuantLog->verticalScrollBar()->maximum());
}


// 异步截获后台 Python 进程的报错输出 (stderr)，并用红色字体高亮显示在日志框中。
void MainWindow::onQuantReadyReadStdErr() {
    QByteArray data = m_quantProcess->readAllStandardError();
    m_textQuantLog->append("<font color='#ff5555'>" + QString::fromUtf8(data).toHtmlEscaped() + "</font>");
}


// 监听 Python 量化进程的结束信号。根据退出状态码更新 UI，计算量化前后的模型文件大小，并将最终结果和状态更新到 SQLite 数据库中。
void MainWindow::onQuantFinished(int exitCode, QProcess::ExitStatus exitStatus) {
    m_btnStartQuant->setEnabled(true);
    m_btnStartQuant->setText("⚡ 启动量化");

    if (exitCode == 0) {
        m_textQuantLog->append("\n✅ 量化任务成功结束！");
        QString outputPath = m_editQuantModelPath->text().replace(".pt", ".torchscript");
        m_textQuantLog->append("📁 量化模型已保存至: " + outputPath);
        m_textQuantLog->append("📊 模型精度: FP32 → INT8 (qint8)");
        m_textQuantLog->append("💻 部署设备: CPU");

        // 更新量化记录
        if (m_currentQuantId > 0) {
            QuantizationRecord record = m_dbManager.getQuantizationRecordById(m_currentQuantId);
            record.status = "completed";
            record.endTime = QDateTime::currentDateTime();
            record.outputModelPath = outputPath;

            // 计算文件大小
            QFileInfo inputInfo(m_editQuantModelPath->text());
            QFileInfo outputInfo(outputPath);
            record.originalSizeMB = inputInfo.exists() ? inputInfo.size() / (1024.0 * 1024.0) : 0;
            record.quantizedSizeMB = outputInfo.exists() ? outputInfo.size() / (1024.0 * 1024.0) : 0;

            m_dbManager.updateQuantizationRecord(m_currentQuantId, record);
        }
    } else {
        m_textQuantLog->append("\n❌ 量化进程异常退出。");

        // 更新量化记录
        if (m_currentQuantId > 0) {
            QuantizationRecord record = m_dbManager.getQuantizationRecordById(m_currentQuantId);
            record.status = "failed";
            record.errorMessage = "量化进程异常退出，退出码: " + QString::number(exitCode);
            record.endTime = QDateTime::currentDateTime();
            m_dbManager.updateQuantizationRecord(m_currentQuantId, record);
        }
    }
}
