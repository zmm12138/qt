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

//======================================== UI 初始化与核心绑定 ===============================================
//构建“数据标注”页面的全部UI控件（表格、绘图区、按钮等），并绑定所有的信号与槽，是这个页面的“骨架”。
void MainWindow::setupAnnotationTab(QWidget* tab)
{
    // 改为垂直布局
    QVBoxLayout* mainLayout = new QVBoxLayout(tab);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    // 上半部分：图像列表
    QLabel* listLabel = new QLabel("📁 图像列表", tab);
    listLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #333;");
    mainLayout->addWidget(listLabel);

    m_imageListTable = new QTableWidget(tab);
    m_imageListTable->setColumnCount(4);
    m_imageListTable->setHorizontalHeaderLabels({"序号", "文件名", "标注数量", "状态"});
    m_imageListTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_imageListTable->setMinimumHeight(150);
    m_imageListTable->setMaximumHeight(200);
    m_imageListTable->setStyleSheet(
        "QTableWidget { "
        "  background-color: #ffffff; "
        "  border: 1px solid #ddd; "
        "  border-radius: 6px; "
        "  gridline-color: #e0e0e0; "
        "}"
        "QTableWidget::item { "
        "  padding: 5px; "
        "  font-size: 12px; "
        "}"
        "QHeaderView::section { "
        "  background-color: #2196F3; "
        "  color: white; "
        "  font-weight: bold; "
        "  font-size: 12px; "
        "  padding: 6px; "
        "  border: none; "
        "}"
        "QTableWidget::item:selected { "
        "  background-color: #E3F2FD; "
        "  color: #333; "
        "}"
        );
    m_imageListTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_imageListTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_imageListTable->setAlternatingRowColors(true);
    m_imageListTable->setShowGrid(true);
    mainLayout->addWidget(m_imageListTable);

    // 连接点击图像列表跳转到对应图片
    connect(m_imageListTable, &QTableWidget::itemClicked, this, [this](QTableWidgetItem* item) {
        int row = item->row();
        if (row >= 0 && row < m_imageFiles.size()) {
            // 保存当前标注
            saveAnnotations();
            // 切换到选中的图片
            m_currentImageIndex = row;
            loadImage(m_imageFiles[row].absoluteFilePath());
            // 高亮选中的行
            m_imageListTable->selectRow(row);
        }
    });

    // 下半部分：图像显示 + 控制面板（水平布局）
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->setSpacing(15);

    // 左侧图像区域
    m_graphicsView = new QGraphicsView(tab);
    m_graphicsView->setRenderHint(QPainter::Antialiasing);
    m_graphicsView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_graphicsView->setResizeAnchor(QGraphicsView::AnchorUnderMouse);
    m_graphicsView->setMouseTracking(true);
    m_scene = new QGraphicsScene(tab);
    m_graphicsView->setScene(m_scene);
    bottomLayout->addWidget(m_graphicsView, 3);

    // 右侧控制面板
    QWidget* rightPanel = new QWidget(tab);
    rightPanel->setMaximumWidth(300);
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);

    QLabel* classLabel = new QLabel("🎯 选择类别", tab);
    m_comboBox = new QComboBox(tab);
    rightLayout->addWidget(classLabel);
    rightLayout->addWidget(m_comboBox);

    m_btnOpen = new QPushButton("📂 打开图片文件夹", tab);
    m_btnPrev = new QPushButton("⏪ 上一张图片", tab);
    m_btnNext = new QPushButton("⏩ 下一张图片", tab);
    m_btnSave = new QPushButton("💾 保存标注", tab);

    QString btnStyle = R"(
        QPushButton {
            background-color: #4CAF50;
            color: white;
            border: none;
            border-radius: 6px;
            padding: 10px;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton:hover { background-color: #45a049; }
        QPushButton:pressed { background-color: #3d8b40; }
    )";
    m_btnOpen->setStyleSheet(btnStyle);
    m_btnPrev->setStyleSheet(btnStyle);
    m_btnNext->setStyleSheet(btnStyle);
    m_btnSave->setStyleSheet(btnStyle);

    rightLayout->addWidget(m_btnOpen);
    rightLayout->addWidget(m_btnPrev);
    rightLayout->addWidget(m_btnNext);
    rightLayout->addWidget(m_btnSave);

    // 标注列表标题
    QLabel* annoListLabel = new QLabel("📋 当前图片标注列表", tab);
    annoListLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #333; margin-top: 10px;");
    rightLayout->addWidget(annoListLabel);

    // 创建标注列表表格
    m_annotationTable = new QTableWidget(tab);
    m_annotationTable->setColumnCount(6);
    m_annotationTable->setHorizontalHeaderLabels({"ID", "类别", "X", "Y", "宽度", "高度"});
    m_annotationTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_annotationTable->setMinimumHeight(150);
    m_annotationTable->setMaximumHeight(200);
    m_annotationTable->setStyleSheet(
        "QTableWidget { "
        "  background-color: #ffffff; "
        "  border: 1px solid #ddd; "
        "  border-radius: 6px; "
        "  gridline-color: #e0e0e0; "
        "}"
        "QTableWidget::item { "
        "  padding: 5px; "
        "  font-size: 12px; "
        "}"
        "QHeaderView::section { "
        "  background-color: #4CAF50; "
        "  color: white; "
        "  font-weight: bold; "
        "  font-size: 12px; "
        "  padding: 6px; "
        "  border: none; "
        "}"
        "QTableWidget::item:selected { "
        "  background-color: #E8F5E9; "
        "  color: #333; "
        "}"
        );
    m_annotationTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_annotationTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_annotationTable->setAlternatingRowColors(true);
    m_annotationTable->setShowGrid(true);
    rightLayout->addWidget(m_annotationTable);

    // 连接点击标注列表选中对应标注框
    connect(m_annotationTable, &QTableWidget::itemClicked, this, [this](QTableWidgetItem* item) {
        int row = item->row();
        if (row >= 0 && row < m_boxes.size()) {
            selectBox(row);
            QRectF rect = toSceneRect(m_boxes[row]->rect);
            m_graphicsView->centerOn(rect.center());
        }
    });

    QPushButton* btnRotateLeft = new QPushButton("↺ 左旋转 90°", tab);
    QPushButton* btnRotateRight = new QPushButton("↻ 右旋转 90°", tab);
    btnRotateLeft->setStyleSheet(btnStyle);
    btnRotateRight->setStyleSheet(btnStyle);

    m_labelStatus = new QLabel("就绪", tab);
    rightLayout->addWidget(m_labelStatus);
    rightLayout->addStretch();
    rightLayout->addWidget(btnRotateLeft);
    rightLayout->addWidget(btnRotateRight);

    bottomLayout->addWidget(rightPanel);
    mainLayout->addLayout(bottomLayout);

    // 事件过滤
    m_graphicsView->viewport()->installEventFilter(this);
    // 创建右键菜单
    m_contextMenu = new QMenu(this);
    QAction* actionChangeClass = new QAction("更改类别", this);
    connect(actionChangeClass, &QAction::triggered, this, &MainWindow::onChangeClassClicked);
    m_contextMenu->addAction(actionChangeClass);
    m_contextMenu->addSeparator();
    m_graphicsView->installEventFilter(this);

    // 绑定信号槽
    connect(m_btnOpen, &QPushButton::clicked, this, &MainWindow::onOpenClicked);
    connect(m_btnPrev, &QPushButton::clicked, this, &MainWindow::onPrevClicked);
    connect(m_btnNext, &QPushButton::clicked, this, &MainWindow::onNextClicked);
    connect(m_btnSave, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    connect(m_comboBox, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, &MainWindow::onClassChanged);
    connect(btnRotateLeft, &QPushButton::clicked, this, [this]() {
        qDebug() << "Left rotate button clicked!";
        rotateImage(-90);
    });
    connect(btnRotateRight, &QPushButton::clicked, this, [this]() {
        qDebug() << "Right rotate button clicked!";
        rotateImage(90);
    });
}
//======================================== UI 初始化与核心绑定 ===============================================


//======================================== 图片与标注文件读写 ===============================================
//当用户选择新图片时调用。负责清空旧数据，把新图片加载到画布上，并触发加载对应的 XML 标注文件。
void MainWindow::loadImage(const QString& path)
{
    m_currentImagePath = path;
    m_currentImage.load(path);

    if (m_currentImage.isNull()) {
        QMessageBox::warning(this, "错误", "无法加载图片");
        return;
    }

    // 清除现有标注
    for (auto box : m_boxes) {
        delete box->rectItem;
        delete box->textItem;
        delete box;
    }
    m_boxes.clear();
    m_selectedBox = -1;
    m_nextBoxId = 0;

    // 显示图片
    m_scene->clear();
    m_pixmapItem = m_scene->addPixmap(QPixmap::fromImage(m_currentImage));
    m_currentRotation = 0;  // 重置旋转角度
    m_scene->setSceneRect(m_pixmapItem->boundingRect());
    m_graphicsView->fitInView(m_pixmapItem, Qt::KeepAspectRatio);

    // 加载标注
    loadAnnotations();
    updateAnnotationTable();
    updateImageList();
    // 更新状态
    QFileInfo info(path);
    setWindowTitle(QString("🚦 交通信号灯标注工具 - %1 (%2/%3)")
                       .arg(info.fileName()).arg(m_currentImageIndex + 1).arg(m_imageFiles.size()));
    m_labelStatus->setText(QString("📷 图片 %1/%2 | 标注框: %3")
                               .arg(m_currentImageIndex + 1).arg(m_imageFiles.size()).arg(m_boxes.size()));
}

//专门负责解析 .xml 文件。读取坐标信息并在图上还原标注框。
void MainWindow::loadAnnotations()
{
    QString xmlPath = getAnnotationFilePath(m_currentImagePath);

    QFile file(xmlPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;

    QXmlStreamReader xml(&file);
    QString currentName;
    int xmin = 0, ymin = 0, xmax = 0, ymax = 0;
    bool inObject = false;
    bool inBndBox = false;

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();
        if (token == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();
            if (name == "object") inObject = true;
            else if (name == "name" && inObject) currentName = xml.readElementText();
            else if (name == "bndbox" && inObject) inBndBox = true;
            else if (name == "xmin" && inBndBox) xmin = xml.readElementText().toInt();
            else if (name == "ymin" && inBndBox) ymin = xml.readElementText().toInt();
            else if (name == "xmax" && inBndBox) xmax = xml.readElementText().toInt();
            else if (name == "ymax" && inBndBox) ymax = xml.readElementText().toInt();
        } else if (token == QXmlStreamReader::EndElement) {
            QString name = xml.name().toString();
            if (name == "object") {
                inObject = false;
                int classId = m_classNames.key(currentName, 0);
                QRectF rect(xmin, ymin, xmax - xmin, ymax - ymin);
                // 直接调用 addBoxOriginal 来保存原始坐标
                addBoxOriginal(rect, classId);
            } else if (name == "bndbox") {
                inBndBox = false;
            }
        }
    }
    file.close();
}

//将当前画的所有标注框坐标，反向生成/覆盖保存为标准的 .xml 文件。如果没有框则自动删除对应的 xml。
void MainWindow::saveAnnotations()
{
    if (m_currentImagePath.isEmpty()) return;

    QString xmlPath = getAnnotationFilePath(m_currentImagePath);

    // 如果没有标注框，删除XML文件
    if (m_boxes.isEmpty()) {
        if (QFile::exists(xmlPath)) {
            QFile::remove(xmlPath);
            m_labelStatus->setText("🗑️ 已删除标注文件（无标注框）");
        }
        updateImageList();
        return;
    }

    QFileInfo imgInfo(m_currentImagePath);

    // 如果 Annotations 文件夹不存在，则自动创建
    QFileInfo xmlInfo(xmlPath);
    QDir().mkpath(xmlInfo.absolutePath());

    QFile file(xmlPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误", "无法保存 XML 标注文件");
        return;
    }

    QXmlStreamWriter xml(&file);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement("annotation");

    xml.writeTextElement("folder", "JPEGImages");
    xml.writeTextElement("filename", imgInfo.fileName());
    xml.writeTextElement("path", m_currentImagePath);

    xml.writeStartElement("source");
    xml.writeTextElement("database", "S2TLD");
    xml.writeEndElement();

    xml.writeStartElement("size");
    xml.writeTextElement("width", QString::number(m_currentImage.width()));
    xml.writeTextElement("height", QString::number(m_currentImage.height()));
    xml.writeTextElement("depth", "3");
    xml.writeEndElement();

    xml.writeTextElement("segmented", "0");

    for (auto box : m_boxes) {
        xml.writeStartElement("object");
        xml.writeTextElement("name", box->className);
        xml.writeTextElement("pose", "Unspecified");
        xml.writeTextElement("truncated", "0");
        xml.writeTextElement("difficult", "0");

        xml.writeStartElement("bndbox");
        int xmin = qMax(0, int(box->rect.x()));
        int ymin = qMax(0, int(box->rect.y()));
        int xmax = qMin(m_currentImage.width(), int(box->rect.x() + box->rect.width()));
        int ymax = qMin(m_currentImage.height(), int(box->rect.y() + box->rect.height()));

        xml.writeTextElement("xmin", QString::number(xmin));
        xml.writeTextElement("ymin", QString::number(ymin));
        xml.writeTextElement("xmax", QString::number(xmax));
        xml.writeTextElement("ymax", QString::number(ymax));
        xml.writeEndElement();

        xml.writeEndElement();
    }

    xml.writeEndElement();
    xml.writeEndDocument();
    file.close();

    m_labelStatus->setText(QString("💾 已保存 %1 个标注 (XML格式)").arg(m_boxes.size()));
    updateImageList();
}
//======================================== 图片与标注文件读写 ===============================================


//====================================== 标注框的增删改查逻辑 ===============================================
//核心绘图函数。根据鼠标拖拽生成的矩形坐标，创建一个 AnnotationBox 对象，同时生成对应的 Qt 图形元素。
void MainWindow::addBox(const QRectF& rect, int classId)
{
    qDebug() << "addBox called: rect=" << rect << "classId=" << classId;

    AnnotationBox* box = new AnnotationBox();
    box->id = m_nextBoxId++;
    box->classId = classId;
    box->className = m_classNames[classId];
    box->rect = rect;
    box->originalRect = rect;

    QColor color;
    switch(classId) {
    case 0: color = Qt::red; break;
    case 1: color = Qt::yellow; break;
    case 2: color = Qt::green; break;
    case 3: color = Qt::magenta; break;
    case 4: color = QColor(255, 200, 0); break;
    case 5: color = QColor(0, 200, 100); break;
    default: color = Qt::blue; break;
    }

    box->rectItem = m_scene->addRect(toSceneRect(rect), QPen(color, 2));
    box->rectItem->setZValue(1);

    box->textItem = m_scene->addText(box->className);
    box->textItem->setDefaultTextColor(color);
    box->textItem->setPos(toSceneRect(rect).topLeft());
    box->textItem->setZValue(2);

    m_boxes.append(box);
    updateAnnotationTable();
}

//删除指定的标注框，同时释放其图形元素的内存，并刷新右侧表格。
void MainWindow::removeBox(int index)
{
    if (index < 0 || index >= m_boxes.size()) return;

    delete m_boxes[index]->rectItem;
    delete m_boxes[index]->textItem;
    delete m_boxes[index];
    m_boxes.removeAt(index);
    updateAnnotationTable();
    if (m_selectedBox >= m_boxes.size()) {
        m_selectedBox = -1;
    }
}

//选中某个特定的框时调用。会加粗这个框的边框，给用户视觉反馈，方便后续拖拽或删除。
void MainWindow::selectBox(int index)
{
    clearSelection();

    if (index < 0 || index >= m_boxes.size()) return;

    m_selectedBox = index;
    AnnotationBox* box = m_boxes[index];

    QColor color;
    switch(box->classId) {
    case 0: color = Qt::red; break;
    case 1: color = Qt::yellow; break;
    case 2: color = Qt::green; break;
    case 3: color = Qt::magenta; break;
    case 4: color = QColor(255, 200, 0); break;
    case 5: color = QColor(0, 200, 100); break;
    default: color = Qt::blue; break;
    }
    box->rectItem->setPen(QPen(color, 3));
}

//取消所有框的选中状态，恢复默认边框粗细。
void MainWindow::clearSelection()
{
    if (m_selectedBox >= 0 && m_selectedBox < m_boxes.size()) {
        AnnotationBox* box = m_boxes[m_selectedBox];
        QColor color;
        switch(box->classId) {
        case 0: color = Qt::red; break;
        case 1: color = Qt::yellow; break;
        case 2: color = Qt::green; break;
        case 3: color = Qt::magenta; break;
        case 4: color = QColor(255, 200, 0); break;
        case 5: color = QColor(0, 200, 100); break;
        default: color = Qt::blue; break;
        }
        box->rectItem->setPen(QPen(color, 2));
    }
    m_selectedBox = -1;
}

//当框被移动或缩放后，批量强制更新所有图形元素在屏幕上的位置。
void MainWindow::updateDisplay()
{
    for (auto box : m_boxes) {
        box->rectItem->setRect(toSceneRect(box->rect));
        box->textItem->setPos(toSceneRect(box->rect).topLeft());
    }
}

//实时刷新右侧的“当前图片标注列表”表格，展示每个框的ID、类别和宽高坐标。
void MainWindow::updateAnnotationTable()
{
    if (!m_annotationTable) return;

    m_annotationTable->setRowCount(0);

    for (int i = 0; i < m_boxes.size(); i++) {
        AnnotationBox* box = m_boxes[i];
        m_annotationTable->insertRow(i);

        // ID
        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(box->id));
        idItem->setTextAlignment(Qt::AlignCenter);
        m_annotationTable->setItem(i, 0, idItem);

        // 类别（带颜色）
        QTableWidgetItem* classItem = new QTableWidgetItem(box->className);
        classItem->setTextAlignment(Qt::AlignCenter);
        QColor color;
        switch(box->classId) {
        case 0: color = Qt::red; break;
        case 1: color = Qt::yellow; break;
        case 2: color = Qt::green; break;
        case 3: color = Qt::magenta; break;
        case 4: color = QColor(255, 200, 0); break;
        case 5: color = QColor(0, 200, 100); break;
        default: color = Qt::blue; break;
        }
        classItem->setForeground(color);
        m_annotationTable->setItem(i, 1, classItem);

        // X, Y, 宽度, 高度
        QTableWidgetItem* xItem = new QTableWidgetItem(QString::number(int(box->rect.x())));
        xItem->setTextAlignment(Qt::AlignCenter);
        m_annotationTable->setItem(i, 2, xItem);

        QTableWidgetItem* yItem = new QTableWidgetItem(QString::number(int(box->rect.y())));
        yItem->setTextAlignment(Qt::AlignCenter);
        m_annotationTable->setItem(i, 3, yItem);

        QTableWidgetItem* wItem = new QTableWidgetItem(QString::number(int(box->rect.width())));
        wItem->setTextAlignment(Qt::AlignCenter);
        m_annotationTable->setItem(i, 4, wItem);

        QTableWidgetItem* hItem = new QTableWidgetItem(QString::number(int(box->rect.height())));
        hItem->setTextAlignment(Qt::AlignCenter);
        m_annotationTable->setItem(i, 5, hItem);
    }
}
//====================================== 标注框的增删改查逻辑 ===============================================


//====================================== 图像变换与显示更新 ===============================================
//接收旋转角度（90或-90），累加到当前旋转状态中，然后触发画面刷新。
void MainWindow::rotateImage(double angle)
{
    qDebug() << "rotateImage called with angle:" << angle;  // 调试输出

    if (m_currentImage.isNull()) {
        qDebug() << "ERROR: m_currentImage is null!";
        return;
    }

    qDebug() << "Current rotation before:" << m_currentRotation;

    // 更新旋转角度
    m_currentRotation += angle;
    while (m_currentRotation >= 360) m_currentRotation -= 360;
    while (m_currentRotation < 0) m_currentRotation += 360;

    qDebug() << "Current rotation after:" << m_currentRotation;

    updateImageDisplay();
}

//核心渲染逻辑。将图片旋转后贴回屏幕，并利用数学转换重新计算所有标注框的新坐标。
void MainWindow::updateImageDisplay()
{
    qDebug() << "updateImageDisplay called, rotation:" << m_currentRotation;

    if (m_currentImage.isNull()) {
        qDebug() << "ERROR: m_currentImage is null!";
        return;
    }
    if (!m_pixmapItem) {
        qDebug() << "ERROR: m_pixmapItem is null!";
        return;
    }

    // 清空场景中除了图片项以外的所有项（即标注框）
    QList<QGraphicsItem*> items = m_scene->items();
    for (QGraphicsItem* item : items) {
        if (item != m_pixmapItem) {
            m_scene->removeItem(item);
        }
    }

    // 旋转图片
    QTransform transform;
    transform.rotate(m_currentRotation);
    QPixmap rotatedPix = QPixmap::fromImage(m_currentImage).transformed(transform);
    m_pixmapItem->setPixmap(rotatedPix);

    // 重新计算场景矩形并适应视图
    m_scene->setSceneRect(m_pixmapItem->boundingRect());
    m_graphicsView->fitInView(m_pixmapItem, Qt::KeepAspectRatio);

    // 重新创建标注框 - 从原始坐标重新计算
    QList<AnnotationBox*> oldBoxes = m_boxes;
    m_boxes.clear();

    for (AnnotationBox* box : oldBoxes) {
        QRectF rotatedRect = rotateRect(box->originalRect, m_currentRotation, m_currentImage.size());
        qDebug() << "originalRect:" << box->originalRect << "-> rotatedRect:" << rotatedRect;

        // 直接创建新的 AnnotationBox，手动设置所有字段
        AnnotationBox* newBox = new AnnotationBox();
        newBox->id = m_nextBoxId++;
        newBox->classId = box->classId;
        newBox->className = box->className;
        newBox->rect = rotatedRect;
        newBox->originalRect = box->originalRect;  // 关键：保留原始坐标！

        QColor color;
        switch(newBox->classId) {
        case 0: color = Qt::red; break;
        case 1: color = Qt::yellow; break;
        case 2: color = Qt::green; break;
        case 3: color = Qt::magenta; break;
        case 4: color = QColor(255, 200, 0); break;
        case 5: color = QColor(0, 200, 100); break;
        default: color = Qt::blue; break;
        }

        newBox->rectItem = m_scene->addRect(toSceneRect(rotatedRect), QPen(color, 2));
        newBox->rectItem->setZValue(1);

        newBox->textItem = m_scene->addText(newBox->className);
        newBox->textItem->setDefaultTextColor(color);
        newBox->textItem->setPos(toSceneRect(rotatedRect).topLeft());
        newBox->textItem->setZValue(2);

        m_boxes.append(newBox);
        delete box->rectItem;
        delete box->textItem;
        delete box;
    }

    // 强制刷新视图
    m_graphicsView->viewport()->update();
    m_graphicsView->update();
    updateAnnotationTable();
    m_labelStatus->setText(QString("🔄 旋转角度: %1° | 标注框: %2")
                               .arg(m_currentRotation).arg(m_boxes.size()));
}
//====================================== 图像变换与显示更新 ===============================================


//====================================== 全局事件拦截器 ===============================================
//整个标注交互的“超级心脏”。拦截图片区所有的鼠标按下、移动、松开和滚轮操作，包含状态机逻辑。
bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_graphicsView->viewport()) {

        // 1. 处理鼠标按下
        if (event->type() == QEvent::MouseButtonPress) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);

            // Shift + 左键：平移画布
            if (mouseEvent->modifiers() & Qt::ShiftModifier) {
                m_graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
                return false;
            }

            QPointF scenePos = m_graphicsView->mapToScene(mouseEvent->pos());

            if (mouseEvent->button() == Qt::LeftButton) {
                if (!m_scene->sceneRect().contains(scenePos)) return false;

                bool hitBox = false;
                // 从后往前遍历，确保优先选中最上层的框
                for (int i = m_boxes.size() - 1; i >= 0; i--) {
                    QRectF rect = toSceneRect(m_boxes[i]->rect);

                    // 先检查是否点击到拖拽手柄
                    int handle = getResizeHandle(scenePos, m_boxes[i]);
                    if (handle > 0) {
                        selectBox(i);
                        m_isResizing = true;
                        m_resizeHandle = handle;
                        m_resizeStart = toImagePos(scenePos);
                        m_resizeStartRect = m_boxes[i]->rect;
                        hitBox = true;
                        break;
                    }

                    if (rect.contains(scenePos)) {
                        selectBox(i);
                        m_isMoving = true;
                        m_moveStart = toImagePos(scenePos);
                        m_moveStartRect = m_boxes[i]->rect;
                        hitBox = true;
                        break;
                    }
                }

                if (!hitBox) {
                    clearSelection();
                    m_isDrawing = true;
                    m_drawStart = toImagePos(scenePos);
                    QRectF startSceneRect = toSceneRect(QRectF(m_drawStart, QSizeF(1, 1)));
                    m_drawingRect = m_scene->addRect(startSceneRect.x(), startSceneRect.y(), 0, 0,
                                                     QPen(Qt::red, 2, Qt::DashLine));
                }
                return true;
            }
            // 右键取消绘制
            else if (mouseEvent->button() == Qt::RightButton) {
                if (m_isDrawing && m_drawingRect) {
                    delete m_drawingRect;
                    m_drawingRect = nullptr;
                    m_isDrawing = false;
                    m_labelStatus->setText("❌ 已取消绘制");
                }
                // 检查是否点击在某个标注框上
                QPointF scenePos = m_graphicsView->mapToScene(mouseEvent->pos());
                bool hitBox = false;
                for (int i = m_boxes.size() - 1; i >= 0; i--) {
                    QRectF rect = toSceneRect(m_boxes[i]->rect);
                    if (rect.contains(scenePos)) {
                        selectBox(i);
                        hitBox = true;
                        break;
                    }
                }

                if (hitBox) {
                    QPoint globalPos = m_graphicsView->viewport()->mapToGlobal(mouseEvent->pos());
                    m_contextMenu->exec(globalPos);
                } else {
                    clearSelection();
                }
                return true;
            }
        }

        // 2. 处理鼠标移动
        else if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            QPointF scenePos = m_graphicsView->mapToScene(mouseEvent->pos());

            // 如果正在拖拽调整大小
            if (m_isResizing && m_selectedBox >= 0) {
                QPointF imagePos = toImagePos(scenePos);
                QPointF delta = imagePos - m_resizeStart;

                QRectF newRect = m_resizeStartRect;
                QRectF imageBounds(0, 0, m_currentImage.width(), m_currentImage.height());

                switch(m_resizeHandle) {
                case 1: // 左上角
                    newRect.setTopLeft(newRect.topLeft() + delta);
                    break;
                case 2: // 右上角
                    newRect.setTopRight(newRect.topRight() + delta);
                    break;
                case 3: // 左下角
                    newRect.setBottomLeft(newRect.bottomLeft() + delta);
                    break;
                case 4: // 右下角
                    newRect.setBottomRight(newRect.bottomRight() + delta);
                    break;
                }

                // 限制最小大小和边界
                if (newRect.width() < 5) newRect.setWidth(5);
                if (newRect.height() < 5) newRect.setHeight(5);
                newRect = newRect.intersected(imageBounds);

                m_boxes[m_selectedBox]->rect = newRect;
                m_boxes[m_selectedBox]->originalRect = newRect;
                updateDisplay();
                updateAnnotationTable();
                return true;
            }

            // 如果正在拖拽移动
            else if (m_isMoving && m_selectedBox >= 0) {
                QPointF imagePos = toImagePos(scenePos);
                QPointF delta = imagePos - m_moveStart;

                QRectF newRect = m_moveStartRect.translated(delta);
                // 限制边界
                newRect.setX(qBound(0.0, newRect.x(), m_currentImage.width() - newRect.width()));
                newRect.setY(qBound(0.0, newRect.y(), m_currentImage.height() - newRect.height()));

                m_boxes[m_selectedBox]->rect = newRect;
                m_boxes[m_selectedBox]->originalRect = newRect;
                updateDisplay();
                updateAnnotationTable();
                return true;
            }

            // 检查鼠标是否在某个框的拖拽手柄上
            bool onHandle = false;
            for (int i = m_boxes.size() - 1; i >= 0; i--) {
                int handle = getResizeHandle(scenePos, m_boxes[i]);
                if (handle > 0) {
                    updateCursorForHandle(handle);
                    onHandle = true;
                    break;
                }
            }

            if (!onHandle) {
                // 检查鼠标是否在某个框上
                bool onBox = false;
                for (int i = 0; i < m_boxes.size(); i++) {
                    if (toSceneRect(m_boxes[i]->rect).contains(scenePos)) {
                        onBox = true;
                        break;
                    }
                }
                m_graphicsView->viewport()->setCursor(onBox ? Qt::SizeAllCursor : Qt::CrossCursor);
            }

            if (m_isDrawing && m_drawingRect) {
                QPointF imagePos = toImagePos(scenePos);
                QRectF imageRect = QRectF(m_drawStart, imagePos).normalized();
                m_drawingRect->setRect(toSceneRect(imageRect));
                return true;
            }
        }

        // 3. 处理鼠标释放
        else if (event->type() == QEvent::MouseButtonRelease) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            m_graphicsView->setDragMode(QGraphicsView::NoDrag);

            if (mouseEvent->button() == Qt::LeftButton) {
                if (m_isDrawing) {
                    QPointF scenePos = m_graphicsView->mapToScene(mouseEvent->pos());
                    QRectF imageRect = QRectF(m_drawStart, toImagePos(scenePos)).normalized();

                    if (imageRect.width() > 5 && imageRect.height() > 5) {
                        addBox(imageRect, m_currentClassId);
                        m_labelStatus->setText(QString("➕ 添加 %1 标注").arg(m_classNames[m_currentClassId]));
                    }

                    if (m_drawingRect) {
                        delete m_drawingRect;
                        m_drawingRect = nullptr;
                    }
                    m_isDrawing = false;
                }
                m_isMoving = false;
                m_isResizing = false;
                m_resizeHandle = 0;
                return true;
            }
        }

        // 4. 处理滚轮缩放
        else if (event->type() == QEvent::Wheel) {
            QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
            if (wheelEvent->angleDelta().y() > 0) {
                m_graphicsView->scale(1.1, 1.1);
            } else {
                m_graphicsView->scale(0.9, 0.9);
            }
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

//拦截键盘按键。实现按 Delete 删除选中框，按 A/D 或 ←/→ 快速切换图片。
void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Delete && m_selectedBox >= 0) {
        removeBox(m_selectedBox);
        m_selectedBox = -1;
        updateDisplay();
        m_labelStatus->setText(QString("🗑️ 删除标注，剩余 %1 个").arg(m_boxes.size()));
    }
    // 快捷键切换图片
    else if (event->key() == Qt::Key_A || event->key() == Qt::Key_Left) {
        onPrevClicked(); // 按 A 或 左方向键 切换上一张
    }
    else if (event->key() == Qt::Key_D || event->key() == Qt::Key_Right) {
        onNextClicked(); // 按 D 或 右方向键 切换下一张
    }
}
//====================================== 全局事件拦截器 ===============================================


//==================================== 按钮点击与槽函数响应 ===============================================
//响应右键菜单，弹出一个下拉框窗口让用户修改已画框的类别。
void MainWindow::onChangeClassClicked()
{
    if (m_selectedBox >= 0 && m_selectedBox < m_boxes.size()) {
        // 弹出对话框让用户选择类别
        QDialog dialog(this);
        dialog.setWindowTitle("更改标注类别");
        QVBoxLayout* layout = new QVBoxLayout(&dialog);

        QComboBox* comboBox = new QComboBox(&dialog);
        for (int i = 0; i < m_classNames.size(); i++) {
            comboBox->addItem(m_classNames[i]);
        }
        comboBox->setCurrentIndex(m_boxes[m_selectedBox]->classId);

        QDialogButtonBox* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        layout->addWidget(new QLabel("选择新类别:", &dialog));
        layout->addWidget(comboBox);
        layout->addWidget(buttonBox);

        if (dialog.exec() == QDialog::Accepted) {
            int newClassId = comboBox->currentIndex();
            changeBoxClass(m_selectedBox, newClassId);
        }
    }
}

//响应“打开图片文件夹”按钮。弹出目录选择器，扫描所有的图片文件并加入列表。
void MainWindow::onOpenClicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "选择图片文件夹");
    if (dir.isEmpty()) return;

    m_imageFiles.clear();
    QDir directory(dir);
    QStringList filters;
    filters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp";

    for (const QString& filter : filters) {
        m_imageFiles.append(directory.entryInfoList(QStringList() << filter, QDir::Files));
    }

    if (m_imageFiles.isEmpty()) {
        QMessageBox::warning(this, "警告", "文件夹中没有图片");
        return;
    }

    m_currentImageIndex = 0;
    loadImage(m_imageFiles[0].absoluteFilePath());
    updateImageList();
}

//响应“下一张”按钮。先自动保存当前图片的标注，然后跳转加载下一张。
void MainWindow::onNextClicked()
{
    if (m_imageFiles.isEmpty()) return;

    saveAnnotations();

    if (m_currentImageIndex + 1 < m_imageFiles.size()) {
        m_currentImageIndex++;
        loadImage(m_imageFiles[m_currentImageIndex].absoluteFilePath());
    } else {
        QMessageBox::information(this, "提示", "已是最后一张");
    }
}

//响应“上一张”按钮。先自动保存当前图片的标注，然后跳转加载上一张。
void MainWindow::onPrevClicked()
{
    if (m_imageFiles.isEmpty()) return;

    // 切换前先保存当前图片的标注
    saveAnnotations();

    if (m_currentImageIndex > 0) {
        m_currentImageIndex--;
        loadImage(m_imageFiles[m_currentImageIndex].absoluteFilePath());
    } else {
        QMessageBox::information(this, "提示", "已是第一张图片");
    }
}

//响应“保存标注”按钮。手动触发生成 XML 文件。
void MainWindow::onSaveClicked()
{
    saveAnnotations();
    QMessageBox::information(this, "保存成功",
                             QString("已保存 %1 个标注框").arg(m_boxes.size()));
}

//响应右上角“选择类别”下拉框的变化，记住用户当前要画什么颜色的红绿灯。
void MainWindow::onClassChanged(int index)
{
    m_currentClassId = index;
    m_currentClassName = m_classNames[index];
    m_labelStatus->setText(QString("🎯 当前类别: %1 (ID:%2)").arg(m_currentClassName).arg(index));
}
//==================================== 按钮点击与槽函数响应 ===============================================


//========================================== 坐标与几何转换 ==================================================
//把鼠标在屏幕上的点击位置，换算成图片上的真实像素坐标。
QPointF MainWindow::toImagePos(const QPointF& scenePos)
{
    if (!m_pixmapItem) return QPointF();

    QRectF sceneRect = m_scene->sceneRect();
    QRectF imageRect = m_pixmapItem->boundingRect();

    double x = (scenePos.x() - sceneRect.x()) / sceneRect.width() * imageRect.width();
    double y = (scenePos.y() - sceneRect.y()) / sceneRect.height() * imageRect.height();

    return QPointF(qBound(0.0, x, imageRect.width()),
                   qBound(0.0, y, imageRect.height()));
}

//把图片上真实的矩形坐标，换算成屏幕上应该画多大的框。
QRectF MainWindow::toSceneRect(const QRectF& imageRect)
{
    if (!m_pixmapItem) return QRectF();

    QRectF sceneRect = m_scene->sceneRect();
    QRectF imageBounds = m_pixmapItem->boundingRect();

    double x = sceneRect.x() + (imageRect.x() / imageBounds.width()) * sceneRect.width();
    double y = sceneRect.y() + (imageRect.y() / imageBounds.height()) * sceneRect.height();
    double w = (imageRect.width() / imageBounds.width()) * sceneRect.width();
    double h = (imageRect.height() / imageBounds.height()) * sceneRect.height();

    return QRectF(x, y, w, h);
}

//当点击“旋转图片”时，负责用数学公式算出标注框跟着旋转后的新位置。
QRectF MainWindow::rotateRect(const QRectF& rect, double angle, const QSize& imageSize)
{
    if (angle == 0) return rect;

    double x = rect.x();
    double y = rect.y();
    double w = rect.width();
    double h = rect.height();

    // 标准化角度到 0-360
    int normalizedAngle = int(angle) % 360;
    if (normalizedAngle < 0) normalizedAngle += 360;

    if (normalizedAngle == 90) {
        // 右旋转90度
        return QRectF(imageSize.height() - y - h, x, h, w);
    }
    else if (normalizedAngle == 180) {
        // 旋转180度
        return QRectF(imageSize.width() - x - w, imageSize.height() - y - h, w, h);
    }
    else if (normalizedAngle == 270) {
        // 左旋转90度（或右旋转270度）
        return QRectF(y, imageSize.width() - x - w, h, w);
    }
    return rect;
}
//=========================================== 坐标与几何转换 =================================================


//========================================= 鼠标拖拽与 UI 交互 ===============================================
//判断鼠标是不是正好放在了标注框的四个角上。
int MainWindow::getResizeHandle(const QPointF& pos, AnnotationBox* box)
{
    if (!box) return 0;

    QRectF rect = toSceneRect(box->rect);
    double handleSize = 10.0;  // 拖拽手柄大小

    // 检查四个角
    QRectF topLeft(rect.topLeft().x() - handleSize/2, rect.topLeft().y() - handleSize/2, handleSize, handleSize);
    QRectF topRight(rect.topRight().x() - handleSize/2, rect.topRight().y() - handleSize/2, handleSize, handleSize);
    QRectF bottomLeft(rect.bottomLeft().x() - handleSize/2, rect.bottomLeft().y() - handleSize/2, handleSize, handleSize);
    QRectF bottomRight(rect.bottomRight().x() - handleSize/2, rect.bottomRight().y() - handleSize/2, handleSize, handleSize);

    if (topLeft.contains(pos)) return 1;
    if (topRight.contains(pos)) return 2;
    if (bottomLeft.contains(pos)) return 3;
    if (bottomRight.contains(pos)) return 4;

    return 0;
}

//当鼠标放在框的角落时，把鼠标指针变成“斜向拉伸”的箭头。
void MainWindow::updateCursorForHandle(int handle)
{
    switch(handle) {
    case 1: m_graphicsView->viewport()->setCursor(Qt::SizeFDiagCursor); break;
    case 2: m_graphicsView->viewport()->setCursor(Qt::SizeBDiagCursor); break;
    case 3: m_graphicsView->viewport()->setCursor(Qt::SizeBDiagCursor); break;
    case 4: m_graphicsView->viewport()->setCursor(Qt::SizeFDiagCursor); break;
    default: m_graphicsView->viewport()->setCursor(Qt::CrossCursor); break;
    }
}

//右键点击框时，弹出来的那个小菜单。
void MainWindow::showContextMenu(const QPoint& pos)
{
    if (m_selectedBox >= 0 && m_selectedBox < m_boxes.size()) {
        m_contextMenu->exec(m_graphicsView->viewport()->mapToGlobal(pos));
    }
}

//通过右键菜单修改某个框的红绿灯类别。
void MainWindow::changeBoxClass(int index, int newClassId)
{
    if (index < 0 || index >= m_boxes.size()) return;
    if (newClassId < 0 || newClassId >= m_classNames.size()) return;

    AnnotationBox* box = m_boxes[index];

    // 更新类别
    box->classId = newClassId;
    box->className = m_classNames[newClassId];

    // 更新颜色
    QColor color;
    switch(newClassId) {
    case 0: color = Qt::red; break;
    case 1: color = Qt::yellow; break;
    case 2: color = Qt::green; break;
    case 3: color = Qt::magenta; break;
    case 4: color = QColor(255, 200, 0); break;
    case 5: color = QColor(0, 200, 100); break;
    default: color = Qt::blue; break;
    }

    // 更新矩形框颜色
    box->rectItem->setPen(QPen(color, 2));

    // 更新文本标签
    box->textItem->setPlainText(box->className);
    box->textItem->setDefaultTextColor(color);

    // 更新标注列表
    updateAnnotationTable();

    m_labelStatus->setText(QString("🔄 已将标注框类别改为: %1").arg(box->className));
}
//========================================== 鼠标拖拽与 UI 交互 ==============================================


//========================================== 文件列表与数据加载 ===============================================
//初始化 5 个红绿灯类别（red, yellow, green 等），并把它们塞进下拉框里。
void MainWindow::initClasses()
{
    m_classNames.clear();
    m_comboBox->clear();

    // 5 个类别
    m_classNames[0] = "red";
    m_classNames[1] = "yellow";
    m_classNames[2] = "green";
    m_classNames[3] = "off";
    m_classNames[4] = "wait_on";

    for (int i = 0; i < m_classNames.size(); i++) {
        m_comboBox->addItem(m_classNames[i]);
    }

    m_currentClassId = 0;
    m_currentClassName = m_classNames[0];
}

//更新左侧的“图像列表”表格，显示文件名、有没有标过注
void MainWindow::updateImageList()
{
    if (!m_imageListTable) return;

    m_imageListTable->setRowCount(0);

    for (int i = 0; i < m_imageFiles.size(); i++) {
        m_imageListTable->insertRow(i);

        // 序号
        QTableWidgetItem* indexItem = new QTableWidgetItem(QString::number(i + 1));
        indexItem->setTextAlignment(Qt::AlignCenter);
        m_imageListTable->setItem(i, 0, indexItem);

        // 文件名
        QTableWidgetItem* nameItem = new QTableWidgetItem(m_imageFiles[i].fileName());
        nameItem->setTextAlignment(Qt::AlignCenter);
        m_imageListTable->setItem(i, 1, nameItem);

        // 标注数量（需要读取对应的XML文件）
        QString xmlPath = getAnnotationFilePath(m_imageFiles[i].absoluteFilePath());
        int boxCount = 0;
        QFile file(xmlPath);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QXmlStreamReader xml(&file);
            while (!xml.atEnd() && !xml.hasError()) {
                if (xml.readNext() == QXmlStreamReader::StartElement) {
                    if (xml.name().toString() == "object") {
                        boxCount++;
                    }
                }
            }
            file.close();
        }
        QTableWidgetItem* countItem = new QTableWidgetItem(QString::number(boxCount));
        countItem->setTextAlignment(Qt::AlignCenter);
        m_imageListTable->setItem(i, 2, countItem);

        // 状态
        QString status = (i == m_currentImageIndex) ? "🟢 当前" : (boxCount > 0 ? "✅ 已标注" : "⬜ 未标注");
        QTableWidgetItem* statusItem = new QTableWidgetItem(status);
        statusItem->setTextAlignment(Qt::AlignCenter);
        if (i == m_currentImageIndex) {
            statusItem->setForeground(Qt::green);
        } else if (boxCount > 0) {
            statusItem->setForeground(Qt::blue);
        } else {
            statusItem->setForeground(Qt::gray);
        }
        m_imageListTable->setItem(i, 3, statusItem);
    }

    // 高亮当前行
    if (m_currentImageIndex >= 0 && m_currentImageIndex < m_imageFiles.size()) {
        m_imageListTable->selectRow(m_currentImageIndex);
    }
}

//自动把图片的路径（比如 JPEGImages/xx.jpg）替换成保存 XML 标签的路径（Annotations/xx.xml）。
QString MainWindow::getAnnotationFilePath(const QString& imagePath)
{
    // 将路径统一为 Qt 习惯的正斜杠
    QString path = QDir::fromNativeSeparators(imagePath);

    // 自动将图片目录 JPEGImages 映射到标注目录 Annotations
    int lastIndex = path.lastIndexOf("/JPEGImages/");
    if (lastIndex != -1) {
        path.replace(lastIndex, 12, "/Annotations/");
    }

    // 将后缀改为 .xml
    int lastDot = path.lastIndexOf('.');
    if (lastDot > 0) {
        path = path.left(lastDot);
    }
    return path + ".xml";
}

//专门在读取 XML 文件时使用的函数，用来在图片上还原之前画好的框。
void MainWindow::addBoxOriginal(const QRectF& rect, int classId)
{
    qDebug() << "addBoxOriginal called: rect=" << rect << "classId=" << classId;

    AnnotationBox* box = new AnnotationBox();
    box->id = m_nextBoxId++;
    box->classId = classId;
    box->className = m_classNames[classId];
    box->rect = rect;
    box->originalRect = rect;  // 保存原始坐标

    QColor color;
    switch(classId) {
    case 0: color = Qt::red; break;
    case 1: color = Qt::yellow; break;
    case 2: color = Qt::green; break;
    case 3: color = Qt::magenta; break;
    case 4: color = QColor(255, 200, 0); break;
    case 5: color = QColor(0, 200, 100); break;
    default: color = Qt::blue; break;
    }

    box->rectItem = m_scene->addRect(toSceneRect(rect), QPen(color, 2));
    box->rectItem->setZValue(1);

    box->textItem = m_scene->addText(box->className);
    box->textItem->setDefaultTextColor(color);
    box->textItem->setPos(toSceneRect(rect).topLeft());
    box->textItem->setZValue(2);

    m_boxes.append(box);
    updateAnnotationTable();
}
//========================================== 文件列表与数据加载 ===============================================