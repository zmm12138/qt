//结构声明（包括 GUI 控件、数据成员、函数接口）

#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "database.h"
#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QFileInfoList>
#include <QRectF>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPainter>
#include <QImage>
#include <QPixmap>
#include <QMap>
#include <QEvent>
#include <QProcess>
#include <QLineEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QFormLayout>
#include <QCloseEvent>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QDoubleSpinBox>
#include <QMenu>

struct AnnotationBox {
    int id; //框唯一标识
    int classId; //类别ID
    QString className; //类别名称
    QRectF rect; //框的坐标和大小
    QRectF originalRect;  //框原始坐标
    QGraphicsRectItem* rectItem; //矩形图形
    QGraphicsTextItem* textItem; //文本图形
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onOpenClicked();
    void onPrevClicked();
    void onNextClicked();
    void onSaveClicked();
    void onClassChanged(int index);
    void onStartTrainingClicked();
    void onProcessReadyReadStdOut();
    void onProcessReadyReadStdErr();
    void onQuantReadyReadStdOut();
    void onQuantReadyReadStdErr();
    void onQuantFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onStartQuantClicked();
    void onStartInferenceClicked();
    void onChangeClassClicked();

private:
    // ================= 全局与公共核心 =================
    QTabWidget* m_tabWidget;
    DatabaseManager& m_dbManager;
    QMap<int, QString> m_classNames;    // 全局类别字典 (标注与推理共用)
    bool m_headerJustPrinted = false;

    // ================= 页面 1：数据标注 =================
    // [1.1 UI 控件]
    QGraphicsView* m_graphicsView;
    QComboBox* m_comboBox;
    QPushButton* m_btnOpen;
    QPushButton* m_btnPrev;
    QPushButton* m_btnNext;
    QPushButton* m_btnSave;
    QLabel* m_labelStatus;
    QTableWidget* m_annotationTable;
    QTableWidget* m_imageListTable;
    QMenu* m_contextMenu;

    // [1.2 图像与场景数据]
    QGraphicsScene* m_scene;
    QGraphicsPixmapItem* m_pixmapItem;
    QImage m_currentImage;
    QString m_currentImagePath;
    QFileInfoList m_imageFiles;
    int m_currentImageIndex;
    double m_currentRotation;

    // [1.3 标注框业务数据]
    QList<AnnotationBox*> m_boxes;
    int m_nextBoxId;
    int m_currentClassId;
    QString m_currentClassName;

    // [1.4 交互状态机：绘制/选中/移动/缩放]
    bool m_isDrawing;
    QPointF m_drawStart;
    QGraphicsRectItem* m_drawingRect = nullptr;
    int m_selectedBox;
    bool m_isMoving;
    QPointF m_moveStart;
    QRectF m_moveStartRect;
    bool m_isResizing;
    int m_resizeHandle;
    QPointF m_resizeStart;
    QRectF m_resizeStartRect;


    // ================= 页面 2：模型训练 =================
    // [2.1 UI 控件与进程]
    QProcess* m_process;
    QLineEdit* m_editTrainPath;
    QLineEdit* m_editValPath;
    QSpinBox* m_spinEpochs;
    QSpinBox* m_spinBatch;
    QSpinBox* m_spinImgSize;
    QDoubleSpinBox* m_spinLR;
    QPushButton* m_btnStartTrain;
    QTextEdit* m_textLog;
    QLabel* m_labelPrecision;
    QLabel* m_labelRecall;
    QLabel* m_labelmAP50;
    QLabel* m_labelmAP50_95;
    QLabel* m_labelModelInfo;
    QLabel* m_labelChartView;

    // [2.2 训练业务数据]
    QString m_currentResultsPath;
    int m_currentTrainingId;      // 关联数据库的训练任务ID


    // ================= 页面 3：模型量化 =================
    // [3.1 UI 控件与进程]
    QProcess* m_quantProcess;
    QTextEdit* m_textQuantLog;
    QPushButton* m_btnStartQuant;
    QLineEdit* m_editQuantModelPath;

    // [3.2 量化业务数据]
    int m_currentQuantId;


    // ================= 页面 4：图像推理 =================
    // [4.1 UI 控件]
    QDoubleSpinBox* m_spinConf;
    QTableWidget* m_tableResults;
    QPushButton* m_btnStartInference;
    QLineEdit* m_editInferPath;
    QLabel* m_labelInferView;
    QComboBox* m_comboInferMethod;
    QPushButton* m_btnLoadImage;
    QPushButton* m_btnClearResult;
    QLineEdit* m_editModelPath;
    QPushButton* m_btnPrevResult;
    QPushButton* m_btnNextResult;
    QLabel* m_labelPageInfo;

    // [4.2 推理业务数据]
    QList<QString> m_resultHistory;
    int m_currentResultIndex;


    // ================= 私有方法 (UI初始化与业务逻辑) =================
    void setupUI();
    void setupAnnotationTab(QWidget* tab);
    void setupTrainingTab(QWidget* tab);
    void setupQuantizationTab(QWidget* tab);
    void setupInferenceTab(QWidget* tab);
    void initClasses();

    // 标注页面专属方法
    void loadImage(const QString& path);
    void loadAnnotations();
    void saveAnnotations();
    void addBox(const QRectF& rect, int classId);
    void removeBox(int index);
    void selectBox(int index);
    void clearSelection();
    QPointF toImagePos(const QPointF& scenePos);
    QRectF toSceneRect(const QRectF& imageRect);
    QRectF rotateRect(const QRectF& rect, double angle, const QSize& imageSize);
    void updateDisplay();
    void rotateImage(double angle);
    void updateImageDisplay();
    void updateImageList();
    void addBoxOriginal(const QRectF& rect, int classId);
    QString getAnnotationFilePath(const QString& imagePath);
    void updateAnnotationTable();
    void showContextMenu(const QPoint& pos);
    void changeBoxClass(int index, int newClassId);
    int getResizeHandle(const QPointF& pos, AnnotationBox* box);
    void updateCursorForHandle(int handle);

    // 训练与推理专属方法
    void updateModelInfoAndChart();
    void showResultAtIndex(int index, QLabel* pageLabel);
};

#endif // MAINWINDOW_H