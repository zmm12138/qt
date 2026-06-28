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

// 构建“图像推理”页面的全部 UI 控件（左右分栏布局、参数配置、历史记录表格、图像预览区），并绑定相关按钮的信号与槽。
void MainWindow::setupInferenceTab(QWidget* tab)
{
    QHBoxLayout* mainLayout = new QHBoxLayout(tab);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    // --- 左侧：配置区 ---
    QWidget* leftWidget = new QWidget(tab);
    leftWidget->setMaximumWidth(400);  // 🔴 限制左侧最大宽度
    QVBoxLayout* leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setSpacing(15);

    // 1. 文件选择区
    QGroupBox* fileBox = new QGroupBox("📁 待识别图片", tab);
    fileBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 16px; border: 2px solid #2196F3; border-radius: 8px; margin-top: 15px; padding-top: 20px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 8px; color: #2196F3; }"
        );
    QVBoxLayout* fileLayout = new QVBoxLayout(fileBox);
    fileLayout->setSpacing(10);
    fileLayout->setContentsMargins(15, 20, 15, 15);

    QLabel* lblPath = new QLabel("📂 图片路径", tab);
    lblPath->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    fileLayout->addWidget(lblPath);

    m_editInferPath = new QLineEdit(tab);
    m_editInferPath->setPlaceholderText("请选择待识别的图片...");
    m_editInferPath->setStyleSheet(
        "QLineEdit { font-size: 14px; padding: 10px 15px; border: 2px solid #ddd; border-radius: 6px; background: #f9f9f9; }"
        "QLineEdit:focus { border-color: #2196F3; background: #fff; }"
        );
    m_editInferPath->setMinimumHeight(40);
    fileLayout->addWidget(m_editInferPath);

    QWidget* btnRow = new QWidget(tab);
    QHBoxLayout* btnRowLayout = new QHBoxLayout(btnRow);
    btnRowLayout->setContentsMargins(0, 0, 0, 0);
    btnRowLayout->setSpacing(5);

    m_btnLoadImage = new QPushButton("📂 选择图片", tab);
    m_btnLoadImage->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; font-size: 14px; font-weight: bold; "
        "border-radius: 6px; padding: 10px; border: none; }"
        "QPushButton:hover { background-color: #1976D2; }"
        );
    m_btnLoadImage->setMinimumHeight(40);

    m_btnClearResult = new QPushButton("🗑️ 清除结果", tab);
    m_btnClearResult->setStyleSheet(
        "QPushButton { background-color: #f44336; color: white; font-size: 14px; font-weight: bold; "
        "border-radius: 6px; padding: 10px; border: none; }"
        "QPushButton:hover { background-color: #d32f2f; }"
        );
    m_btnClearResult->setMinimumHeight(40);

    btnRowLayout->addWidget(m_btnLoadImage);
    btnRowLayout->addWidget(m_btnClearResult);
    fileLayout->addWidget(btnRow);
    leftLayout->addWidget(fileBox);

    // 2. 推理参数配置
    QGroupBox* paramBox = new QGroupBox("⚙️ 推理参数配置", tab);
    paramBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 16px; border: 2px solid #FF9800; border-radius: 8px; margin-top: 15px; padding-top: 20px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 8px; color: #FF9800; }"
        );
    QFormLayout* configForm = new QFormLayout(paramBox);
    configForm->setSpacing(15);
    configForm->setContentsMargins(20, 25, 20, 20);
    configForm->setLabelAlignment(Qt::AlignRight);

    QLabel* lblMethod = new QLabel("🔧 推理方式:", tab);
    lblMethod->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    m_comboInferMethod = new QComboBox(tab);
    m_comboInferMethod->addItem("Python + PyTorch 模型 (.pt)");
    m_comboInferMethod->addItem("C++ + TorchScript 量化模型 (.torchscript)");
    m_comboInferMethod->setStyleSheet(
        "QComboBox { font-size: 14px; padding: 10px 15px; border: 2px solid #ddd; border-radius: 6px; background: #f9f9f9; }"
        "QComboBox:focus { border-color: #FF9800; background: #fff; }"
        );
    m_comboInferMethod->setMinimumHeight(40);
    configForm->addRow(lblMethod, m_comboInferMethod);

    QLabel* lblModelPath = new QLabel("📂 模型文件:", tab);
    lblModelPath->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");

    QWidget* modelRow = new QWidget(tab);
    QHBoxLayout* modelRowLayout = new QHBoxLayout(modelRow);
    modelRowLayout->setContentsMargins(0, 0, 0, 0);
    modelRowLayout->setSpacing(5);

    m_editModelPath = new QLineEdit(tab);
    m_editModelPath->setPlaceholderText("请选择模型文件...");
    m_editModelPath->setStyleSheet(
        "QLineEdit { font-size: 14px; padding: 10px 15px; border: 2px solid #ddd; border-radius: 6px; background: #f9f9f9; }"
        "QLineEdit:focus { border-color: #FF9800; background: #fff; }"
        );
    m_editModelPath->setMinimumHeight(40);
    m_editModelPath->clear();

    QPushButton* btnBrowseModel = new QPushButton("浏览", tab);
    btnBrowseModel->setStyleSheet(
        "QPushButton { background-color: #FF9800; color: white; border-radius: 4px; padding: 8px 15px; font-size: 13px; font-weight: bold; }"
        "QPushButton:hover { background-color: #F57C00; }"
        );
    btnBrowseModel->setMinimumHeight(40);

    modelRowLayout->addWidget(m_editModelPath);
    modelRowLayout->addWidget(btnBrowseModel);
    configForm->addRow(lblModelPath, modelRow);

    // 浏览按钮信号
    connect(btnBrowseModel, &QPushButton::clicked, this, [this]() {
        QString filter;
        int currentMethod = m_comboInferMethod->currentIndex();
        if (currentMethod == 0) {
            filter = "PyTorch Model (*.pt);;All Files (*)";
        } else {
            filter = "TorchScript Model (*.torchscript);;All Files (*)";
        }
        QString path = QFileDialog::getOpenFileName(this, "选择模型文件", "", filter);
        if (!path.isEmpty()) {
            m_editModelPath->setText(path);
            if (path.endsWith(".pt", Qt::CaseInsensitive)) {
                m_comboInferMethod->setCurrentIndex(0);
            } else if (path.endsWith(".torchscript", Qt::CaseInsensitive)) {
                m_comboInferMethod->setCurrentIndex(1);
            }
        }
    });

    // 推理方式切换
    connect(m_comboInferMethod, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                QString currentPath = m_editModelPath->text();
                if (index == 0) {
                    if (!currentPath.isEmpty() && !currentPath.endsWith(".pt", Qt::CaseInsensitive)) {
                        m_editModelPath->clear();
                        m_editModelPath->setPlaceholderText("请选择 .pt 模型文件...");
                    } else if (currentPath.isEmpty()) {
                        m_editModelPath->setPlaceholderText("请选择 .pt 模型文件...");
                    }
                } else {
                    if (!currentPath.isEmpty() && !currentPath.endsWith(".torchscript", Qt::CaseInsensitive)) {
                        m_editModelPath->clear();
                        m_editModelPath->setPlaceholderText("请选择 .torchscript 模型文件...");
                    } else if (currentPath.isEmpty()) {
                        m_editModelPath->setPlaceholderText("请选择 .torchscript 模型文件...");
                    }
                }
            });

    QLabel* lblConf = new QLabel("🎯 置信度阈值:", tab);
    lblConf->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    m_spinConf = new QDoubleSpinBox(tab);
    m_spinConf->setRange(0.01, 1.0);
    m_spinConf->setSingleStep(0.05);
    m_spinConf->setValue(0.25);
    m_spinConf->setDecimals(2);
    m_spinConf->setStyleSheet(
        "QDoubleSpinBox { font-size: 16px; padding: 10px 15px; border: 2px solid #ddd; border-radius: 6px; background: #f9f9f9; }"
        "QDoubleSpinBox:focus { border-color: #FF9800; background: #fff; }"
        );
    m_spinConf->setMinimumHeight(40);
    configForm->addRow(lblConf, m_spinConf);

    leftLayout->addWidget(paramBox);

    // 3. 开始推理按钮
    m_btnStartInference = new QPushButton("🔵 开始推理", tab);
    m_btnStartInference->setMinimumHeight(55);
    m_btnStartInference->setStyleSheet(
        "QPushButton {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #4CAF50, stop:1 #45a049);"
        "  color: white; font-size: 18px; font-weight: bold;"
        "  border-radius: 10px; border: none;"
        "}"
        "QPushButton:hover {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #66BB6A, stop:1 #4CAF50);"
        "}"
        "QPushButton:pressed {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #388E3C, stop:1 #2E7D32);"
        "}"
        "QPushButton:disabled {"
        "  background: #cccccc; color: #666666;"
        "}"
        );
    m_btnStartInference->setCursor(Qt::PointingHandCursor);
    leftLayout->addWidget(m_btnStartInference);

    leftLayout->addStretch();

    // --- 右侧：结果区 ---
    QWidget* rightWidget = new QWidget(tab);
    QVBoxLayout* rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setSpacing(15);

    // 1. 图片预览框
    QGroupBox* viewBox = new QGroupBox("🖼️ 识别结果可视化", tab);
    viewBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 16px; border: 2px solid #9C27B0; border-radius: 8px; margin-top: 15px; padding-top: 20px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 8px; color: #9C27B0; }"
        );
    QVBoxLayout* viewLayout = new QVBoxLayout(viewBox);
    viewLayout->setContentsMargins(15, 20, 15, 15);

    m_labelInferView = new QLabel("请选择图片", tab);
    m_labelInferView->setAlignment(Qt::AlignCenter);
    m_labelInferView->setMinimumSize(500, 350);
    m_labelInferView->setStyleSheet(
        "background-color: #1e1e1e; "
        "border: 2px solid #333; "
        "border-radius: 8px; "
        "color: #666; "
        "font-size: 16px; "
        "font-weight: bold;"
        );
    m_labelInferView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    viewLayout->addWidget(m_labelInferView);

    // 翻页控制
    QHBoxLayout* navLayout = new QHBoxLayout();
    navLayout->setSpacing(10);

    m_btnPrevResult = new QPushButton("◀ 上一张", tab);
    m_btnPrevResult->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; border-radius: 4px; padding: 8px 20px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1976D2; }"
        "QPushButton:disabled { background-color: #cccccc; color: #666666; }"
        );
    m_btnPrevResult->setEnabled(false);

    m_btnNextResult = new QPushButton("下一张 ▶", tab);
    m_btnNextResult->setStyleSheet(
        "QPushButton { background-color: #2196F3; color: white; border-radius: 4px; padding: 8px 20px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1976D2; }"
        "QPushButton:disabled { background-color: #cccccc; color: #666666; }"
        );
    m_btnNextResult->setEnabled(false);

    m_labelPageInfo = new QLabel("0 / 0", tab);
    m_labelPageInfo->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");

    navLayout->addStretch();
    navLayout->addWidget(m_btnPrevResult);
    navLayout->addWidget(m_labelPageInfo);
    navLayout->addWidget(m_btnNextResult);
    navLayout->addStretch();

    viewLayout->addLayout(navLayout);
    rightLayout->addWidget(viewBox, 5);

    // 2. 推理历史记录
    QGroupBox* historyBox = new QGroupBox("📋 推理历史记录", tab);
    historyBox->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 16px; border: 2px solid #4CAF50; border-radius: 8px; margin-top: 15px; padding-top: 20px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 8px; color: #4CAF50; }"
        );
    QVBoxLayout* historyLayout = new QVBoxLayout(historyBox);
    historyLayout->setContentsMargins(15, 20, 15, 15);

    m_tableResults = new QTableWidget(tab);
    m_tableResults->setColumnCount(7);
    m_tableResults->setHorizontalHeaderLabels({"序号", "文件名", "检测总数", "类别详情", "推理方式", "模型文件", "时间"});
    m_tableResults->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tableResults->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_tableResults->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_tableResults->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_tableResults->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_tableResults->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    m_tableResults->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    m_tableResults->setMinimumHeight(200);
    m_tableResults->setMaximumHeight(250);
    m_tableResults->setStyleSheet(
        "QTableWidget { "
        "  background-color: #ffffff; "
        "  border: 1px solid #ddd; "
        "  border-radius: 6px; "
        "  gridline-color: #e0e0e0; "
        "}"
        "QTableWidget::item { "
        "  padding: 8px; "
        "  font-size: 13px; "
        "}"
        "QHeaderView::section { "
        "  background-color: #4CAF50; "
        "  color: white; "
        "  font-weight: bold; "
        "  font-size: 13px; "
        "  padding: 8px; "
        "  border: none; "
        "}"
        "QTableWidget::item:selected { "
        "  background-color: #E8F5E9; "
        "  color: #333; "
        "}"
        );
    m_tableResults->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableResults->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableResults->setAlternatingRowColors(true);
    m_tableResults->setShowGrid(true);

    historyLayout->addWidget(m_tableResults);
    rightLayout->addWidget(historyBox, 3);

    // 🔴 添加到主布局：左侧固定宽度，右侧占满
    mainLayout->addWidget(leftWidget);
    mainLayout->addWidget(rightWidget, 1);

    // 连接翻页按钮
    connect(m_btnPrevResult, &QPushButton::clicked, this, [this]() {
        if (m_currentResultIndex > 0) {
            m_currentResultIndex--;
            showResultAtIndex(m_currentResultIndex, m_labelPageInfo);
        }
    });

    connect(m_btnNextResult, &QPushButton::clicked, this, [this]() {
        if (m_currentResultIndex < m_resultHistory.size() - 1) {
            m_currentResultIndex++;
            showResultAtIndex(m_currentResultIndex, m_labelPageInfo);
        }
    });

    // 点击历史表格行显示对应结果
    connect(m_tableResults, &QTableWidget::itemClicked, this, [this](QTableWidgetItem* item) {
        int row = item->row();
        if (row >= 0 && row < m_resultHistory.size()) {
            QString savePath = m_resultHistory[row];
            if (!savePath.isEmpty() && QFile::exists(savePath)) {
                m_currentResultIndex = row;
                showResultAtIndex(m_currentResultIndex, m_labelPageInfo);
            }
        }
    });

    // 信号绑定 - 选择图片
    connect(m_btnLoadImage, &QPushButton::clicked, this, [this](){
        QString path = QFileDialog::getOpenFileName(this, "选择待识别图片", "",
                                                    "图片文件 (*.jpg *.jpeg *.png *.bmp *.tiff *.webp);;所有文件 (*)");
        if(!path.isEmpty()){
            m_editInferPath->setText(path);
            QPixmap pix(path);
            if (!pix.isNull()) {
                m_labelInferView->setPixmap(pix.scaled(m_labelInferView->size(),
                                                       Qt::KeepAspectRatio,
                                                       Qt::SmoothTransformation));
                m_labelInferView->setStyleSheet(
                    "background-color: #1e1e1e; "
                    "border: 2px solid #4CAF50; "
                    "border-radius: 8px;"
                    );
                QFileInfo info(path);
                m_labelStatus->setText(QString("📷 已选择: %1 (%2x%3)")
                                           .arg(info.fileName())
                                           .arg(pix.width())
                                           .arg(pix.height()));
            }
        }
    });

    // 清除结果
    connect(m_btnClearResult, &QPushButton::clicked, this, [this](){
        m_tableResults->setRowCount(0);
        m_resultHistory.clear();
        m_currentResultIndex = -1;
        m_labelInferView->setText("请选择图片");
        m_labelInferView->setStyleSheet(
            "background-color: #1e1e1e; "
            "border: 2px solid #333; "
            "border-radius: 8px; "
            "color: #666; "
            "font-size: 16px; "
            "font-weight: bold;"
            );
        m_btnPrevResult->setEnabled(false);
        m_btnNextResult->setEnabled(false);
        if (m_labelPageInfo) m_labelPageInfo->setText("0 / 0");
        m_labelStatus->setText("🗑️ 已清除所有历史记录");
    });

    connect(m_btnStartInference, &QPushButton::clicked, this, &MainWindow::onStartInferenceClicked);
}


// 响应“开始推理”按钮。核心引擎：验证输入后启动后台 Python 进程执行 YOLO 推理，
// 通过捕获和解析 Python 返回的 JSON 字符串（异步回调），动态更新前端的图片显示和历史数据表，并将结果持久化到 SQLite 数据库中。
void MainWindow::onStartInferenceClicked()
{
    QString targetPath = m_editInferPath->text();
    if (targetPath.isEmpty()) {
        QMessageBox::warning(this, "错误", "请先选择一张图片！");
        return;
    }

    QString modelPath = m_editModelPath->text();
    if (modelPath.isEmpty()) {
        QMessageBox::warning(this, "错误", "请先选择模型文件！");
        return;
    }

    if (!QFile::exists(modelPath)) {
        QMessageBox::warning(this, "错误", "模型文件不存在，请确认路径是否正确！");
        return;
    }

    // ========== 获取推理方式和模型文件名（用于记录） ==========
    int method = m_comboInferMethod->currentIndex();
    QString methodName = (method == 0) ? "Python (.pt)" : "C++ (.torchscript)";
    QFileInfo modelFileInfo(modelPath);
    QString modelFileName = modelFileInfo.fileName();

    // ========== 根据推理方式验证文件格式 ==========
    if (method == 0) {
        if (!modelPath.endsWith(".pt", Qt::CaseInsensitive)) {
            QMessageBox::warning(this, "错误",
                                 "当前推理方式为「Python + PyTorch 模型」\n"
                                 "请选择 .pt 格式的模型文件！");
            return;
        }
    } else {
        if (!modelPath.endsWith(".torchscript", Qt::CaseInsensitive)) {
            QMessageBox::warning(this, "错误",
                                 "当前推理方式为「C++ + TorchScript 量化模型」\n"
                                 "请选择 .torchscript 格式的模型文件！");
            return;
        }
    }

    m_btnStartInference->setEnabled(false);
    m_btnStartInference->setText("⌛ 推理中...");
    m_btnStartInference->setStyleSheet(
        "QPushButton {"
        "  background: #FF9800; color: white; font-size: 18px; font-weight: bold;"
        "  border-radius: 10px; border: none;"
        "}"
        );

    QProcess* inferProcess = new QProcess(this);
    QString pythonExe = "D:/Anaconda/python.exe";
    QString scriptPath = "C:/Users/96089/PycharmProjects/zyx_tool/inference_yolo.py";

    QStringList args;
    args << scriptPath << modelPath << targetPath << QString::number(m_spinConf->value());

    connect(inferProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, inferProcess, targetPath, methodName, modelFileName](int exitCode, QProcess::ExitStatus status){
                m_btnStartInference->setEnabled(true);
                m_btnStartInference->setText("🔵 开始推理");
                m_btnStartInference->setStyleSheet(
                    "QPushButton {"
                    "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #4CAF50, stop:1 #45a049);"
                    "  color: white; font-size: 18px; font-weight: bold;"
                    "  border-radius: 10px; border: none;"
                    "}"
                    "QPushButton:hover {"
                    "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #66BB6A, stop:1 #4CAF50);"
                    "}"
                    );

                if (status == QProcess::NormalExit && exitCode == 0) {
                    QString outputStr = QString::fromUtf8(inferProcess->readAllStandardOutput());

                    QRegularExpression ansiRegex("\\x1b\\[[0-9;]*[a-zA-Z]");
                    outputStr.remove(ansiRegex);

                    int startIndex = outputStr.indexOf('{');
                    int endIndex = outputStr.lastIndexOf('}');

                    if (startIndex != -1 && endIndex != -1) {
                        QString jsonStr = outputStr.mid(startIndex, endIndex - startIndex + 1);
                        QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());

                        if (!doc.isNull()) {
                            QJsonObject root = doc.object();

                            if (root.contains("error")) {
                                QString errorMsg = root["error"].toString();
                                QMessageBox::warning(this, "推理错误", "Python 脚本错误: " + errorMsg);

                                // ✅ 保存失败记录到数据库
                                InferenceRecord inferRecord;
                                inferRecord.modelType = methodName;
                                inferRecord.modelFileName = modelFileName;
                                inferRecord.imagePath = targetPath;
                                inferRecord.confidenceThreshold = m_spinConf->value();
                                inferRecord.timestamp = QDateTime::currentDateTime();
                                inferRecord.status = "failed";
                                inferRecord.errorMessage = errorMsg;
                                inferRecord.modelId = m_dbManager.getLatestTrainingRecord().id;
                                m_dbManager.insertInferenceRecord(inferRecord);

                                inferProcess->deleteLater();
                                return;
                            }

                            // ✅ 获取保存路径
                            QString savePath = root["save_path"].toString();

                            QJsonObject stats = root["stats"].toObject();

                            // ✅ 构建检测结果JSON
                            QJsonObject detectionsJson;
                            QString classDetails;
                            int totalCount = 0;

                            for (auto it = stats.begin(); it != stats.end(); ++it) {
                                int count = it.value().toInt();
                                if (count > 0) {
                                    if (!classDetails.isEmpty()) classDetails += ", ";
                                    QString className = it.key();
                                    classDetails += className + ":" + QString::number(count);
                                    totalCount += count;
                                    detectionsJson[className] = count;
                                }
                            }

                            QFileInfo fileInfo(targetPath);
                            QString fileName = fileInfo.fileName();
                            QString time = QDateTime::currentDateTime().toString("HH:mm:ss");

                            // ========== 添加到历史表格（7列） ==========
                            int row = m_tableResults->rowCount();
                            m_tableResults->insertRow(row);

                            // 列0: 序号
                            QTableWidgetItem* itemNo = new QTableWidgetItem(QString::number(row + 1));
                            itemNo->setTextAlignment(Qt::AlignCenter);
                            m_tableResults->setItem(row, 0, itemNo);

                            // 列1: 文件名
                            QTableWidgetItem* itemName = new QTableWidgetItem(fileName);
                            itemName->setTextAlignment(Qt::AlignCenter);
                            m_tableResults->setItem(row, 1, itemName);

                            // 列2: 检测总数
                            QTableWidgetItem* itemTotal = new QTableWidgetItem(QString::number(totalCount));
                            itemTotal->setTextAlignment(Qt::AlignCenter);
                            if (totalCount > 0) {
                                itemTotal->setForeground(Qt::blue);
                            }
                            m_tableResults->setItem(row, 2, itemTotal);

                            // 列3: 类别详情
                            QTableWidgetItem* itemDetails = new QTableWidgetItem(classDetails.isEmpty() ? "--" : classDetails);
                            itemDetails->setTextAlignment(Qt::AlignCenter);
                            m_tableResults->setItem(row, 3, itemDetails);

                            // 列4: 推理方式
                            QTableWidgetItem* itemMethod = new QTableWidgetItem(methodName);
                            itemMethod->setTextAlignment(Qt::AlignCenter);
                            if (methodName.contains("Python")) {
                                itemMethod->setForeground(QColor(33, 150, 243));
                            } else {
                                itemMethod->setForeground(QColor(255, 152, 0));
                            }
                            m_tableResults->setItem(row, 4, itemMethod);

                            // 列5: 模型文件
                            QTableWidgetItem* itemModel = new QTableWidgetItem(modelFileName);
                            itemModel->setTextAlignment(Qt::AlignCenter);
                            itemModel->setForeground(QColor(156, 39, 176));
                            m_tableResults->setItem(row, 5, itemModel);

                            // 列6: 时间
                            QTableWidgetItem* itemTime = new QTableWidgetItem(time);
                            itemTime->setTextAlignment(Qt::AlignCenter);
                            m_tableResults->setItem(row, 6, itemTime);

                            m_tableResults->scrollToBottom();
                            m_labelStatus->setText(QString("✅ 推理完成 | 检测到 %1 个目标").arg(totalCount));

                            // ========== ✅ 保存成功记录到数据库 ==========
                            InferenceRecord inferRecord;
                            inferRecord.modelType = methodName;
                            inferRecord.modelFileName = modelFileName;
                            inferRecord.imagePath = targetPath;
                            inferRecord.resultImagePath = savePath;
                            inferRecord.confidenceThreshold = m_spinConf->value();
                            inferRecord.detections = detectionsJson;
                            inferRecord.totalDetections = totalCount;
                            inferRecord.timestamp = QDateTime::currentDateTime();
                            inferRecord.status = "success";

                            // 关联最新的训练记录ID
                            TrainingRecord latestTrain = m_dbManager.getLatestTrainingRecord();
                            inferRecord.modelId = latestTrain.id;

                            int inferId = m_dbManager.insertInferenceRecord(inferRecord);
                            if (inferId > 0) {
                                qDebug() << "✅ 推理记录已保存到数据库 (ID:" << inferId << ")";
                            }

                            // 显示结果图片
                            if (!savePath.isEmpty() && QFile::exists(savePath)) {
                                m_resultHistory.append(savePath);
                                m_currentResultIndex = m_resultHistory.size() - 1;

                                QPixmap resultPix(savePath);
                                if (!resultPix.isNull()) {
                                    m_labelInferView->setPixmap(resultPix.scaled(m_labelInferView->size(),
                                                                                 Qt::KeepAspectRatio,
                                                                                 Qt::SmoothTransformation));
                                    m_labelInferView->setStyleSheet(
                                        "background-color: #1e1e1e; "
                                        "border: 2px solid #4CAF50; "
                                        "border-radius: 8px;"
                                        );
                                }

                                m_btnPrevResult->setEnabled(m_currentResultIndex > 0);
                                m_btnNextResult->setEnabled(m_currentResultIndex < m_resultHistory.size() - 1);

                                if (m_labelPageInfo) {
                                    m_labelPageInfo->setText(QString("%1 / %2")
                                                                 .arg(m_currentResultIndex + 1)
                                                                 .arg(m_resultHistory.size()));
                                }
                            } else {
                                QPixmap originalPix(targetPath);
                                if (!originalPix.isNull()) {
                                    m_labelInferView->setPixmap(originalPix.scaled(m_labelInferView->size(),
                                                                                   Qt::KeepAspectRatio,
                                                                                   Qt::SmoothTransformation));
                                }
                            }
                        }
                    }
                } else {
                    QString errorOutput = QString::fromUtf8(inferProcess->readAllStandardError());
                    QMessageBox::warning(this, "推理失败", "推理进程异常退出，请检查日志\n\n" + errorOutput);

                    // ✅ 保存失败记录到数据库
                    InferenceRecord inferRecord;
                    inferRecord.modelType = methodName;
                    inferRecord.modelFileName = modelFileName;
                    inferRecord.imagePath = targetPath;
                    inferRecord.confidenceThreshold = m_spinConf->value();
                    inferRecord.timestamp = QDateTime::currentDateTime();
                    inferRecord.status = "failed";
                    inferRecord.errorMessage = errorOutput;
                    inferRecord.modelId = m_dbManager.getLatestTrainingRecord().id;
                    m_dbManager.insertInferenceRecord(inferRecord);
                }
                inferProcess->deleteLater();
            });

    inferProcess->start(pythonExe, args);

    if (!inferProcess->waitForStarted(3000)) {
        m_btnStartInference->setEnabled(true);
        m_btnStartInference->setText("🔵 开始推理");
        QMessageBox::warning(this, "错误", "无法启动 Python 推理进程，请检查 Python 路径是否正确");
        inferProcess->deleteLater();
    }
}


// 图像浏览辅助函数。当用户点击“上一张/下一张”或在历史表格中点击某一行时，
// 负责在预览区域加载对应的检测结果图片，并更新底部的分页状态指示器。
void MainWindow::showResultAtIndex(int index, QLabel* pageLabel)
{
    if (index < 0 || index >= m_resultHistory.size()) return;

    QString savePath = m_resultHistory[index];
    if (!QFile::exists(savePath)) {
        m_labelInferView->setText("图片文件不存在");
        return;
    }

    QPixmap resultPix(savePath);
    if (!resultPix.isNull()) {
        m_labelInferView->setPixmap(resultPix.scaled(m_labelInferView->size(),
                                                     Qt::KeepAspectRatio,
                                                     Qt::SmoothTransformation));
        m_labelInferView->setStyleSheet(
            "background-color: #1e1e1e; "
            "border: 2px solid #4CAF50; "
            "border-radius: 8px;"
            );
    }

    // 更新翻页按钮状态
    m_btnPrevResult->setEnabled(index > 0);
    m_btnNextResult->setEnabled(index < m_resultHistory.size() - 1);

    // 更新页码信息
    if (pageLabel) {
        pageLabel->setText(QString("%1 / %2").arg(index + 1).arg(m_resultHistory.size()));
    }
}
