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

// 构建“模型训练”页面的全部 UI 控件。采用左右分栏布局：左侧为训练超参数配置，右侧为训练状态监控（实时日志、指标动态刷新、结果图表）。
void MainWindow::setupTrainingTab(QWidget* tab)
{
    QHBoxLayout* mainLayout = new QHBoxLayout(tab);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // ============================================================
    // 左侧：训练参数配置 (宽度占比 2)
    // ============================================================
    QWidget* leftPanel = new QWidget(tab);
    leftPanel->setMaximumWidth(350);
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setSpacing(8);

    QGroupBox* configBox = new QGroupBox("📊 训练参数配置", tab);
    configBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 15px; border: 2px solid #4CAF50; border-radius: 8px; margin-top: 12px; padding-top: 18px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; color: #4CAF50; }"
        );
    QVBoxLayout* configLayout = new QVBoxLayout(configBox);
    configLayout->setSpacing(10);
    configLayout->setContentsMargins(15, 20, 15, 15);

    QString labelStyle = "font-size: 12px; font-weight: bold; color: #333; margin-bottom: 1px;";
    QString inputStyle =
        "QLineEdit { font-size: 12px; padding: 6px 10px; border: 2px solid #ddd; border-radius: 5px; background: #f9f9f9; }"
        "QLineEdit:focus { border-color: #4CAF50; background: #fff; }"
        "QSpinBox { font-size: 12px; padding: 6px 10px; border: 2px solid #ddd; border-radius: 5px; background: #f9f9f9; }"
        "QSpinBox:focus { border-color: #4CAF50; background: #fff; }"
        "QDoubleSpinBox { font-size: 12px; padding: 6px 10px; border: 2px solid #ddd; border-radius: 5px; background: #f9f9f9; }"
        "QDoubleSpinBox:focus { border-color: #4CAF50; background: #fff; }"
        "QSpinBox::up-button { width: 20px; }"
        "QSpinBox::down-button { width: 20px; }";

    // 训练集路径
    QLabel* lblTrain = new QLabel("📁 训练集图片路径", tab);
    lblTrain->setStyleSheet(labelStyle);
    m_editTrainPath = new QLineEdit(tab);
    m_editTrainPath->setPlaceholderText("请选择训练集图片文件夹");
    m_editTrainPath->setStyleSheet(inputStyle);
    m_editTrainPath->setMinimumHeight(30);
    m_editTrainPath->setText("C:/Users/96089/PycharmProjects/zyx_tool_datasets/YOLO_split/images/train");

    QPushButton* btnBrowseTrain = new QPushButton("浏览", tab);
    btnBrowseTrain->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; border-radius: 4px; padding: 4px 10px; font-size: 11px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1976D2; }"
        );
    btnBrowseTrain->setFixedHeight(30);

    QWidget* trainRow = new QWidget(tab);
    QHBoxLayout* trainRowLayout = new QHBoxLayout(trainRow);
    trainRowLayout->setContentsMargins(0, 0, 0, 0);
    trainRowLayout->setSpacing(5);
    trainRowLayout->addWidget(m_editTrainPath);
    trainRowLayout->addWidget(btnBrowseTrain);

    configLayout->addWidget(lblTrain);
    configLayout->addWidget(trainRow);

    connect(btnBrowseTrain, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getExistingDirectory(this, "选择训练集图片文件夹");
        if (!path.isEmpty()) {
            m_editTrainPath->setText(path);
        }
    });

    // 验证集路径
    QLabel* lblVal = new QLabel("📁 验证集图片路径", tab);
    lblVal->setStyleSheet(labelStyle);
    m_editValPath = new QLineEdit(tab);
    m_editValPath->setPlaceholderText("请选择验证集图片文件夹");
    m_editValPath->setStyleSheet(inputStyle);
    m_editValPath->setMinimumHeight(30);
    m_editValPath->setText("C:/Users/96089/PycharmProjects/zyx_tool_datasets/YOLO_split/images/val");

    QPushButton* btnBrowseVal = new QPushButton("浏览", tab);
    btnBrowseVal->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; border-radius: 4px; padding: 4px 10px; font-size: 11px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1976D2; }"
        );
    btnBrowseVal->setFixedHeight(30);

    QWidget* valRow = new QWidget(tab);
    QHBoxLayout* valRowLayout = new QHBoxLayout(valRow);
    valRowLayout->setContentsMargins(0, 0, 0, 0);
    valRowLayout->setSpacing(5);
    valRowLayout->addWidget(m_editValPath);
    valRowLayout->addWidget(btnBrowseVal);

    configLayout->addWidget(lblVal);
    configLayout->addWidget(valRow);

    connect(btnBrowseVal, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getExistingDirectory(this, "选择验证集图片文件夹");
        if (!path.isEmpty()) {
            m_editValPath->setText(path);
        }
    });

    // ========== 分隔线 ==========
    QFrame* line = new QFrame(tab);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background-color: #ddd; max-height: 1px; margin: 5px 0;");
    configLayout->addWidget(line);

    // 训练超参数 - 两列布局
    QLabel* lblHyper = new QLabel("⚙️ 训练超参数", tab);
    lblHyper->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    configLayout->addWidget(lblHyper);

    QGridLayout* paramLayout = new QGridLayout();
    paramLayout->setSpacing(8);
    paramLayout->setContentsMargins(0, 5, 0, 5);

    // 训练轮数
    QLabel* lblEpochs = new QLabel("🔄 训练轮数", tab);
    lblEpochs->setStyleSheet(labelStyle);
    m_spinEpochs = new QSpinBox(tab);
    m_spinEpochs->setRange(1, 1000);
    m_spinEpochs->setValue(150);
    m_spinEpochs->setStyleSheet(inputStyle);
    m_spinEpochs->setMinimumHeight(30);
    m_spinEpochs->setSuffix(" epochs");
    paramLayout->addWidget(lblEpochs, 0, 0);
    paramLayout->addWidget(m_spinEpochs, 0, 1);

    // 批大小
    QLabel* lblBatch = new QLabel("📦 批大小", tab);
    lblBatch->setStyleSheet(labelStyle);
    m_spinBatch = new QSpinBox(tab);
    m_spinBatch->setRange(1, 128);
    m_spinBatch->setValue(16);
    m_spinBatch->setStyleSheet(inputStyle);
    m_spinBatch->setMinimumHeight(30);
    m_spinBatch->setSuffix(" images");
    paramLayout->addWidget(lblBatch, 1, 0);
    paramLayout->addWidget(m_spinBatch, 1, 1);

    // 图像尺寸
    QLabel* lblImgSize = new QLabel("🖼️ 图像尺寸", tab);
    lblImgSize->setStyleSheet(labelStyle);
    m_spinImgSize = new QSpinBox(tab);
    m_spinImgSize->setRange(320, 1280);
    m_spinImgSize->setSingleStep(32);
    m_spinImgSize->setValue(640);
    m_spinImgSize->setStyleSheet(inputStyle);
    m_spinImgSize->setMinimumHeight(30);
    m_spinImgSize->setSuffix(" px");
    paramLayout->addWidget(lblImgSize, 2, 0);
    paramLayout->addWidget(m_spinImgSize, 2, 1);

    // 学习率
    QLabel* lblLR = new QLabel("📈 学习率", tab);
    lblLR->setStyleSheet(labelStyle);
    m_spinLR = new QDoubleSpinBox(tab);
    m_spinLR->setRange(0.0001, 0.1);
    m_spinLR->setSingleStep(0.0005);
    m_spinLR->setValue(0.01);
    m_spinLR->setDecimals(4);
    m_spinLR->setStyleSheet(inputStyle);
    m_spinLR->setMinimumHeight(30);
    paramLayout->addWidget(lblLR, 3, 0);
    paramLayout->addWidget(m_spinLR, 3, 1);

    configLayout->addLayout(paramLayout);

    configLayout->addSpacing(8);

    // 开始训练按钮
    m_btnStartTrain = new QPushButton("▶️ 开始训练", tab);
    m_btnStartTrain->setMinimumHeight(44);
    m_btnStartTrain->setStyleSheet(
        "QPushButton {"
        "  background-color: #4CAF50; color: white; font-size: 15px; font-weight: bold;"
        "  border-radius: 6px; border: none;"
        "}"
        "QPushButton:hover { background-color: #45a049; }"
        "QPushButton:pressed { background-color: #3d8b40; }"
        );
    configLayout->addWidget(m_btnStartTrain);

    configLayout->addStretch();
    leftLayout->addWidget(configBox);
    leftLayout->addStretch();

    // ============================================================
    // 右侧：日志、图表、指标、模型信息 (宽度占比 5)
    // ============================================================
    QWidget* rightPanel = new QWidget(tab);
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setSpacing(8);

    // ===== 第一行：日志 (占 2 份) =====
    QGroupBox* logBox = new QGroupBox("🖥️ 训练控制与输出", tab);
    logBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 14px; border: 2px solid #2196F3; border-radius: 8px; margin-top: 12px; padding-top: 18px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; color: #2196F3; }"
        );
    QVBoxLayout* logLayout = new QVBoxLayout(logBox);
    logLayout->setContentsMargins(8, 12, 8, 8);

    m_textLog = new QTextEdit(tab);
    m_textLog->setReadOnly(true);
    m_textLog->setMinimumHeight(150);
    m_textLog->setStyleSheet(
        "background-color: #1e1e1e; "
        "color: #ffffff; "
        "font-family: 'Consolas', 'Monaco', monospace; "
        "font-size: 12px; "
        "border-radius: 4px; "
        "padding: 8px;"
        );
    logLayout->addWidget(m_textLog);
    rightLayout->addWidget(logBox, 2);

    // ===== 第二行：图表 + 指标 (占 2 份) =====
    QHBoxLayout* rowLayout = new QHBoxLayout();
    rowLayout->setSpacing(10);

    // 图表 (占 2 份)
    QGroupBox* chartBox = new QGroupBox("📊 训练结果图表", tab);
    chartBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 14px; border: 2px solid #9C27B0; border-radius: 8px; margin-top: 12px; padding-top: 18px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; color: #9C27B0; }"
        );
    QVBoxLayout* chartLayout = new QVBoxLayout(chartBox);
    chartLayout->setContentsMargins(8, 12, 8, 8);

    m_labelChartView = new QLabel(tab);
    m_labelChartView->setAlignment(Qt::AlignCenter);
    m_labelChartView->setMinimumHeight(180);
    m_labelChartView->setStyleSheet(
        "background-color: #1e1e1e; "
        "border: 1px solid #333; "
        "border-radius: 4px; "
        "color: #666; "
        "font-size: 13px; "
        );
    m_labelChartView->setText("⏳ 训练完成后显示图表");
    chartLayout->addWidget(m_labelChartView);
    rowLayout->addWidget(chartBox, 2);

    // 指标 (占 1 份)
    QGroupBox* metricsBox = new QGroupBox("📈 训练结果指标", tab);
    metricsBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 14px; border: 2px solid #FF9800; border-radius: 8px; margin-top: 12px; padding-top: 18px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; color: #FF9800; }"
        );
    QGridLayout* metricsLayout = new QGridLayout(metricsBox);
    metricsLayout->setSpacing(6);
    metricsLayout->setContentsMargins(12, 15, 12, 12);

    QString metricLabelStyle2 = "font-size: 12px; font-weight: bold; color: #555;";
    QString metricValueStyle2 =
        "font-size: 14px; font-weight: bold; color: #4CAF50; "
        "border: 1px solid #e0e0e0; border-radius: 4px; "
        "background: #f5f5f5; padding: 4px 8px;";

    QLabel* lblPrecision = new QLabel("🎯 Precision", tab);
    lblPrecision->setStyleSheet(metricLabelStyle2);
    m_labelPrecision = new QLabel("--", tab);
    m_labelPrecision->setStyleSheet(metricValueStyle2);
    m_labelPrecision->setAlignment(Qt::AlignCenter);

    QLabel* lblRecall = new QLabel("📊 Recall", tab);
    lblRecall->setStyleSheet(metricLabelStyle2);
    m_labelRecall = new QLabel("--", tab);
    m_labelRecall->setStyleSheet(metricValueStyle2);
    m_labelRecall->setAlignment(Qt::AlignCenter);

    QLabel* lblmAP50 = new QLabel("🏆 mAP@0.5", tab);
    lblmAP50->setStyleSheet(metricLabelStyle2);
    m_labelmAP50 = new QLabel("--", tab);
    m_labelmAP50->setStyleSheet(metricValueStyle2);
    m_labelmAP50->setAlignment(Qt::AlignCenter);

    QLabel* lblmAP50_95 = new QLabel("🥇 mAP@0.5:0.95", tab);
    lblmAP50_95->setStyleSheet(metricLabelStyle2);
    m_labelmAP50_95 = new QLabel("--", tab);
    m_labelmAP50_95->setStyleSheet(metricValueStyle2);
    m_labelmAP50_95->setAlignment(Qt::AlignCenter);

    metricsLayout->addWidget(lblPrecision, 0, 0);
    metricsLayout->addWidget(m_labelPrecision, 0, 1);
    metricsLayout->addWidget(lblRecall, 1, 0);
    metricsLayout->addWidget(m_labelRecall, 1, 1);
    metricsLayout->addWidget(lblmAP50, 2, 0);
    metricsLayout->addWidget(m_labelmAP50, 2, 1);
    metricsLayout->addWidget(lblmAP50_95, 3, 0);
    metricsLayout->addWidget(m_labelmAP50_95, 3, 1);

    rowLayout->addWidget(metricsBox, 1);
    rightLayout->addLayout(rowLayout, 2);

    // ===== 第三行：模型文件信息 (占 1 份) =====
    QGroupBox* modelInfoBox = new QGroupBox("📁 模型文件信息", tab);
    modelInfoBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 14px; border: 2px solid #4CAF50; border-radius: 8px; margin-top: 12px; padding-top: 18px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 8px; color: #4CAF50; }"
        );
    QHBoxLayout* modelInfoLayout = new QHBoxLayout(modelInfoBox);
    modelInfoLayout->setContentsMargins(12, 15, 12, 12);

    m_labelModelInfo = new QLabel(tab);
    m_labelModelInfo->setStyleSheet(
        "font-size: 12px; "
        "color: #333; "
        "background: #f5f5f5; "
        "border-radius: 4px; "
        "padding: 8px 12px; "
        "font-family: 'Consolas', 'Monaco', monospace;"
        );
    m_labelModelInfo->setText("⏳ 等待训练完成...");
    modelInfoLayout->addWidget(m_labelModelInfo);
    rightLayout->addWidget(modelInfoBox, 1);

    // ============================================================
    // 组装主布局
    // ============================================================
    mainLayout->addWidget(leftPanel, 2);
    mainLayout->addWidget(rightPanel, 5);

    connect(m_btnStartTrain, &QPushButton::clicked, this, &MainWindow::onStartTrainingClicked);
}


// 响应“开始训练/停止训练”按钮。
// 原理：它不仅负责拼装命令行参数启动 Python 进程，还在内部管理着状态机。如果当前已经在运行，它就化身为“停止”按钮，安全杀死进程并记录失败。
void MainWindow::onStartTrainingClicked()
{
    if (m_process->state() == QProcess::Running) {
        int ret = QMessageBox::warning(this, "终止训练", "确定要强制停止当前的 YOLO 训练吗？",
                                       QMessageBox::Yes | QMessageBox::No);
        if (ret == QMessageBox::Yes) {
            m_process->kill();
            m_textLog->append("\n⚠️ 用户已手动强制终止训练！");
            // ✅ 新增：更新数据库状态为失败
            if (m_currentTrainingId > 0) {
                TrainingRecord record = m_dbManager.getTrainingRecordById(m_currentTrainingId);
                record.status = "failed";
                record.errorMessage = "用户手动终止";
                record.endTime = QDateTime::currentDateTime();
                m_dbManager.updateTrainingRecord(m_currentTrainingId, record);
            }
        }
        return;
    }

    // 检查必填项
    QString trainPath = m_editTrainPath->text();
    if (trainPath.isEmpty()) {
        QMessageBox::warning(this, "错误", "请先选择训练集图片路径！");
        return;
    }

    QString valPath = m_editValPath->text();
    if (valPath.isEmpty()) {
        QMessageBox::warning(this, "错误", "请先选择验证集图片路径！");
        return;
    }

    m_textLog->clear();
    m_textLog->append("⏳ 正在启动训练环境... \n");
    m_textLog->append("📂 训练集: " + trainPath);
    m_textLog->append("📂 验证集: " + valPath);
    m_textLog->append("⚙️ Epochs: " + QString::number(m_spinEpochs->value()));
    m_textLog->append("⚙️ Batch: " + QString::number(m_spinBatch->value()));
    m_textLog->append("⚙️ Image Size: " + QString::number(m_spinImgSize->value()));
    m_textLog->append("⚙️ Learning Rate: " + QString::number(m_spinLR->value()));
    m_textLog->append("─────────────────────────────────\n");

    // ✅ 新增：创建训练数据库记录
    TrainingRecord record;
    record.trainPath = trainPath;
    record.valPath = valPath;
    record.epochs = m_spinEpochs->value();
    record.batchSize = m_spinBatch->value();
    record.imageSize = m_spinImgSize->value();
    record.learningRate = m_spinLR->value();
    record.startTime = QDateTime::currentDateTime();
    record.status = "running";
    record.resultsPath = "C:/Users/96089/PycharmProjects/zyx_results/yolo_traffic_lights";

    m_currentTrainingId = m_dbManager.insertTrainingRecord(record);
    if (m_currentTrainingId > 0) {
        m_textLog->append(QString("💾 训练记录已保存到数据库 (ID: %1)").arg(m_currentTrainingId));
    }

    QString pythonExe = "D:/Anaconda/python.exe";
    QString scriptPath = "C:/Users/96089/PycharmProjects/zyx_tool/train_yolo.py";

    QStringList arguments;
    arguments << scriptPath
              << "--train" << trainPath
              << "--val" << valPath
              << "--epochs" << QString::number(m_spinEpochs->value())
              << "--batch" << QString::number(m_spinBatch->value())
              << "--imgsz" << QString::number(m_spinImgSize->value())
              << "--lr" << QString::number(m_spinLR->value());

    m_btnStartTrain->setText("🛑 停止训练");
    m_btnStartTrain->setStyleSheet("background-color: #f44336; color: white; border-radius: 6px; padding: 12px; font-weight: bold;");

    m_process->start(pythonExe, arguments);
}


// 异步截获 YOLO 训练的标准输出。
// 核心原理：由于 YOLO 输出极大，必须通过 canReadLine() 逐行读取防截断。代码通过拆解特定字符串，
// 实时提取验证集（val）的 P, R, mAP 指标，动态刷新到前端面板并同步至数据库。
void MainWindow::onProcessReadyReadStdOut()
{
    m_process->setReadChannel(QProcess::StandardOutput);

    // 🌟 关键修改：使用 canReadLine 按完整的行读取，防止数据截断
    while (m_process->canReadLine()) {
        QByteArray data = m_process->readLine();
        QString line = QString::fromUtf8(data);

        // 清理控制字符
        QRegularExpression ansiRegex("\\x1b\\[[0-9;]*[a-zA-Z]");
        line.remove(ansiRegex);

        QString trimmedLine = line.trimmed();
        if (trimmedLine.isEmpty()) continue;

        // ===== 解析训练结果路径 =====
        if (trimmedLine.contains("Results saved to")) {
            int idx = trimmedLine.indexOf("Results saved to");
            QString pathPart = trimmedLine.mid(idx + QString("Results saved to").length()).trimmed();
            if (pathPart.endsWith('.')) pathPart.chop(1);
            if (pathPart.endsWith(',')) pathPart.chop(1);
            m_currentResultsPath = pathPart;
            qDebug() << "训练结果路径:" << m_currentResultsPath;
        }

        // 3. 分类别美化输出
        if (trimmedLine.contains("all") && trimmedLine.contains("0.")) {
            m_textLog->insertHtml("<br><font color=\"#ffffff\"><b>🏆 阶段性验证结果 (Results):</b></font><br>");
            m_textLog->insertHtml("<font color=\"#ffffff\"><i>Class | Images | Instances | Precision | Recall | mAP50 | mAP50-95</i></font><br>");
            m_textLog->insertHtml("<font color=\"#ffffff\"><b>" + trimmedLine.toHtmlEscaped() + "</b></font><br>");
        }
        else if (trimmedLine.contains("Epoch")) {
            m_textLog->insertHtml("<br><font color=\"#ffffff\"><b>📊 " + trimmedLine.toHtmlEscaped() + "</b></font><br>");
        }
        else if (trimmedLine.contains("%")) {
            m_textLog->insertHtml("<font color=\"#ffffff\">" + trimmedLine.toHtmlEscaped() + "</font><br>");
        }
        else {
            m_textLog->insertHtml("<font color=\"#ffffff\">" + trimmedLine.toHtmlEscaped() + "</font><br>");
        }

        // 解析验证结果指标
        QStringList parts = trimmedLine.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);

        if (parts.size() >= 7 && parts[0] == "all") {
            bool ok;
            parts[3].toDouble(&ok);

            if (ok) {
                QString precision = parts[3];
                QString recall = parts[4];
                QString map50 = parts[5];
                QString map50_95 = parts[6];

                m_labelPrecision->setText(precision);
                m_labelPrecision->setStyleSheet(
                    "font-size: 16px; font-weight: bold; color: #4CAF50; "
                    "border: 2px solid #4CAF50; border-radius: 6px; "
                    "background: #E8F5E9; padding: 8px 15px;"
                    );

                m_labelRecall->setText(recall);
                m_labelRecall->setStyleSheet(
                    "font-size: 16px; font-weight: bold; color: #2196F3; "
                    "border: 2px solid #2196F3; border-radius: 6px; "
                    "background: #E3F2FD; padding: 8px 15px;"
                    );

                m_labelmAP50->setText(map50);
                m_labelmAP50->setStyleSheet(
                    "font-size: 16px; font-weight: bold; color: #FF9800; "
                    "border: 2px solid #FF9800; border-radius: 6px; "
                    "background: #FFF3E0; padding: 8px 15px;"
                    );

                m_labelmAP50_95->setText(map50_95);
                m_labelmAP50_95->setStyleSheet(
                    "font-size: 16px; font-weight: bold; color: #9C27B0; "
                    "border: 2px solid #9C27B0; border-radius: 6px; "
                    "background: #F3E5F5; padding: 8px 15px;"
                    );

                // 更新数据库中的指标
                if (m_currentTrainingId > 0) {
                    double p = precision.toDouble();
                    double r = recall.toDouble();
                    double m50 = map50.toDouble();
                    double m5095 = map50_95.toDouble();
                    m_dbManager.updateTrainingMetrics(m_currentTrainingId, p, r, m50, m5095);
                }
            }
        }
    }

    // 4. 始终滚动到最下方
    m_textLog->verticalScrollBar()->setValue(m_textLog->verticalScrollBar()->maximum());
}


// 异步截获后台 Python 进程的报错输出 (stderr)，并用红色字体高亮显示在日志框中。
// 注意：有些第三方库（如 tqdm 进度条）默认也会输出到 stderr，因此不一定是真正的崩溃报错。
void MainWindow::onProcessReadyReadStdErr()
{
    // 读取错误/警告输出（Python有时候把进度条也打在 stderr 里）
    QByteArray data = m_process->readAllStandardError();
    QString text = QString::fromUtf8(data);

    // 用红色显示错误
    m_textLog->moveCursor(QTextCursor::End);
    m_textLog->insertHtml("<font color=\"#ff5555\">" + text.toHtmlEscaped() + "</font>");
    m_textLog->insertPlainText("\n");
    m_textLog->moveCursor(QTextCursor::End);
}


// 监听 Python 训练进程的彻底结束信号。
// 负责重置控制按钮外观，核对退出状态以判定训练是正常跑完还是崩溃退出，并最终固化数据库状态。
void MainWindow::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    // 恢复按钮...
    m_btnStartTrain->setText("▶️ 启动 YOLO 训练");
    m_btnStartTrain->setStyleSheet(R"(
        QPushButton {
            background-color: #4CAF50;
            color: white;
            border: none;
            border-radius: 6px;
            padding: 12px;
            font-size: 14px;
            font-weight: bold;
            min-height: 20px;
        }
        QPushButton:hover { background-color: #45a049; }
        QPushButton:pressed { background-color: #3d8b40; }
    )");

    if (exitStatus == QProcess::CrashExit) {
        m_textLog->append("\n🛑 进程已被终止。");
        m_labelStatus->setText("🛑 训练已停止");

        // 更新数据库
        if (m_currentTrainingId > 0) {
            TrainingRecord record = m_dbManager.getTrainingRecordById(m_currentTrainingId);
            record.status = "failed";
            record.errorMessage = "进程崩溃";
            record.endTime = QDateTime::currentDateTime();
            m_dbManager.updateTrainingRecord(m_currentTrainingId, record);
        }
    }
    else if(exitCode == 0) {
        m_textLog->append("\n");
        m_textLog->insertHtml("<font color=\"#ffffff\">📁 详细结果已保存至: " + m_currentResultsPath + "</font><br>");
        m_textLog->insertHtml("<font color=\"#ffffff\">📈 请查看 <b>results.png</b> 获取精度曲线图。</font><br>");

        // 更新数据库 - 训练完成
        if (m_currentTrainingId > 0) {
            TrainingRecord record = m_dbManager.getTrainingRecordById(m_currentTrainingId);
            record.status = "completed";
            record.endTime = QDateTime::currentDateTime();
            record.modelPath = m_currentResultsPath + "/weights/best.pt";
            record.resultsPath = m_currentResultsPath;
            m_dbManager.updateTrainingRecord(m_currentTrainingId, record);
        }

        // 延迟更新，确保文件已写入完成
        QTimer::singleShot(1000, this, &MainWindow::updateModelInfoAndChart);
    }
    else {
        m_textLog->append("\n❌ 训练进程异常退出，请检查上方报错！");
        m_labelStatus->setText("❌ 训练失败");

        // 更新数据库
        if (m_currentTrainingId > 0) {
            TrainingRecord record = m_dbManager.getTrainingRecordById(m_currentTrainingId);
            record.status = "failed";
            record.errorMessage = "训练进程异常退出，退出码: " + QString::number(exitCode);
            record.endTime = QDateTime::currentDateTime();
            m_dbManager.updateTrainingRecord(m_currentTrainingId, record);
        }
    }
}


// 训练圆满结束后调用。前往磁盘指定目录下抓取 YOLO 生成的 best.pt 大小属性，
// 以及 results.png 折线图（涵盖 Loss 与 mAP），并缩放平铺显示到右侧图表监控区。
void MainWindow::updateModelInfoAndChart()
{
    // 如果还没有结果路径，使用默认值
    if (m_currentResultsPath.isEmpty()) {
        // 尝试从日志中已经解析的路径获取，或者使用默认
        m_currentResultsPath = "C:/Users/96089/PycharmProjects/zyx_results/yolo_traffic_lights";
    }

    QString resultsPath = m_currentResultsPath;

    // 如果路径包含反斜杠，转换为正斜杠
    resultsPath = resultsPath.replace('\\', '/');

    // 更新模型文件信息
    QString modelPath = resultsPath + "/weights/best.pt";
    QFileInfo modelInfo(modelPath);

    if (modelInfo.exists()) {
        double sizeMB = modelInfo.size() / (1024.0 * 1024.0);

        // 获取模型修改时间
        QString modifyTime = modelInfo.lastModified().toString("yyyy-MM-dd hh:mm:ss");

        QString infoText = QString(
                               "📄 模型文件: best.pt\n"
                               "📏 文件大小: %1 MB\n"
                               "📅 修改时间: %2\n"
                               "📊 模型参数: YOLOv8n (约 3.0M 参数)"
                               ).arg(sizeMB, 0, 'f', 2).arg(modifyTime);

        m_labelModelInfo->setText(infoText);
        m_labelModelInfo->setStyleSheet(
            "font-size: 12px; "
            "color: #333; "
            "background: #E8F5E9; "
            "border-radius: 4px; "
            "padding: 8px 12px; "
            "font-family: 'Consolas', 'Monaco', monospace;"
            );
    } else {
        m_labelModelInfo->setText("⏳ 模型文件尚未生成，请完成训练");
        m_labelModelInfo->setStyleSheet(
            "font-size: 12px; "
            "color: #999; "
            "background: #f5f5f5; "
            "border-radius: 4px; "
            "padding: 8px 12px; "
            "font-family: 'Consolas', 'Monaco', monospace;"
            );
    }

    // 更新图表显示
    QString chartPath = resultsPath + "/results.png";
    QFileInfo chartInfo(chartPath);

    if (chartInfo.exists()) {
        QPixmap chart(chartPath);
        if (!chart.isNull()) {
            int w = m_labelChartView->width() - 20;
            int h = m_labelChartView->height() - 20;
            if (w < 100) w = 400;
            if (h < 100) h = 250;

            QPixmap scaled = chart.scaled(w, h,
                                          Qt::KeepAspectRatio,
                                          Qt::SmoothTransformation);
            m_labelChartView->setPixmap(scaled);
            m_labelChartView->setStyleSheet(
                "background-color: #1e1e1e; "
                "border: 1px solid #4CAF50; "
                "border-radius: 4px;"
                );
            m_labelChartView->setAlignment(Qt::AlignCenter);
        }
    } else {
        m_labelChartView->setText("⏳ 训练完成后将显示 results.png 图表");
        m_labelChartView->setStyleSheet(
            "background-color: #1e1e1e; "
            "border: 1px solid #333; "
            "border-radius: 4px; "
            "color: #666; "
            "font-size: 13px;"
            );
        m_labelChartView->setAlignment(Qt::AlignCenter);
    }
}
