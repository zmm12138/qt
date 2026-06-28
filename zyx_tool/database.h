#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVariant>
#include <QDebug>

struct TrainingRecord {  //训练结果保存
    int id;
    QString trainPath;
    QString valPath;
    int epochs;
    int batchSize;
    int imageSize;
    double learningRate;
    QString modelPath;
    double precision;
    double recall;
    double mAP50;
    double mAP50_95;
    QString resultsPath;
    QDateTime startTime;
    QDateTime endTime;
    QString status;  // "completed", "failed", "running"
    QString errorMessage;
};

struct QuantizationRecord {
    int id;
    int trainingId;  // 关联到训练记录
    QString inputModelPath;
    QString outputModelPath;
    QString quantType;      // "PTQ"
    QString quantMethod;    // "Dynamic Quantization"
    QString format;         // "torchscript"
    double originalSizeMB;
    double quantizedSizeMB;
    QDateTime startTime;
    QDateTime endTime;
    QString status;
    QString errorMessage;
};

struct InferenceRecord {
    int id;
    int modelId;           // 关联到训练或量化记录
    QString imagePath;
    QString resultImagePath;
    QString modelType;     // "Python (.pt)" 或 "C++ (.torchscript)"
    QString modelFileName;
    double confidenceThreshold;
    QJsonObject detections; // 检测结果JSON
    int totalDetections;
    QDateTime timestamp;
    QString status;
    QString errorMessage;
};

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager& instance();
    bool initDatabase(const QString& dbPath = "zyx_tool_data.db");
    void closeDatabase();

    // 训练记录
    int insertTrainingRecord(const TrainingRecord& record);
    bool updateTrainingRecord(int id, const TrainingRecord& record);
    bool updateTrainingMetrics(int id, double precision, double recall, double mAP50, double mAP50_95);
    QList<TrainingRecord> getAllTrainingRecords();
    TrainingRecord getTrainingRecordById(int id);
    TrainingRecord getLatestTrainingRecord();

    // 量化记录
    int insertQuantizationRecord(const QuantizationRecord& record);
    bool updateQuantizationRecord(int id, const QuantizationRecord& record);
    QList<QuantizationRecord> getQuantizationRecordsByTrainingId(int trainingId);
    QuantizationRecord getQuantizationRecordById(int id);
    QuantizationRecord getLatestQuantizationRecord();

    // 推理记录
    int insertInferenceRecord(const InferenceRecord& record);
    bool updateInferenceRecord(int id, const InferenceRecord& record);
    QList<InferenceRecord> getInferenceRecords(int limit = 100);
    QList<InferenceRecord> getInferenceRecordsByModelId(int modelId);
    InferenceRecord getInferenceRecordById(int id);
    bool deleteInferenceRecord(int id);

    // 统计查询
    int getTotalTrainingCount();
    int getTotalInferenceCount();
    double getAveragePrecision();
    double getBestPrecision();

private:
    DatabaseManager(QObject* parent = nullptr);
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool createTables();
    bool migrateDatabase();

    QSqlDatabase m_db;
    QString m_dbPath;
};

#endif // DATABASE_H