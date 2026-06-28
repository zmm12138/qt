#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QCoreApplication>
DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager(QObject* parent)
    : QObject(parent)
{
}

DatabaseManager::~DatabaseManager()
{
    closeDatabase();
}

bool DatabaseManager::initDatabase(const QString& dbPath)
{
    m_dbPath = dbPath;

    // 如果路径是相对路径，放到应用程序目录
    if (QFileInfo(dbPath).isRelative()) {
        QString appDir = QCoreApplication::applicationDirPath();
        m_dbPath = QDir(appDir).absoluteFilePath(dbPath);
    }

    // 确保目录存在
    QFileInfo info(m_dbPath);
    QDir().mkpath(info.absolutePath());

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(m_dbPath);

    if (!m_db.open()) {
        qDebug() << "无法打开数据库:" << m_db.lastError().text();
        return false;
    }

    // 启用外键约束
    QSqlQuery query(m_db);
    query.exec("PRAGMA foreign_keys = ON;");

    return createTables();
}

void DatabaseManager::closeDatabase()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_db);

    // 1. 训练记录表
    QString createTrainingTable = R"(
        CREATE TABLE IF NOT EXISTS training_records (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            train_path TEXT NOT NULL,
            val_path TEXT NOT NULL,
            epochs INTEGER DEFAULT 150,
            batch_size INTEGER DEFAULT 16,
            image_size INTEGER DEFAULT 640,
            learning_rate REAL DEFAULT 0.01,
            model_path TEXT,
            precision REAL,
            recall REAL,
            map50 REAL,
            map50_95 REAL,
            results_path TEXT,
            start_time DATETIME DEFAULT CURRENT_TIMESTAMP,
            end_time DATETIME,
            status TEXT DEFAULT 'running',
            error_message TEXT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        )
    )";

    if (!query.exec(createTrainingTable)) {
        qDebug() << "创建 training_records 表失败:" << query.lastError().text();
        return false;
    }

    // 2. 量化记录表
    QString createQuantTable = R"(
        CREATE TABLE IF NOT EXISTS quantization_records (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            training_id INTEGER,
            input_model_path TEXT NOT NULL,
            output_model_path TEXT NOT NULL,
            quant_type TEXT DEFAULT 'PTQ',
            quant_method TEXT DEFAULT 'Dynamic Quantization',
            format TEXT DEFAULT 'torchscript',
            original_size_mb REAL,
            quantized_size_mb REAL,
            start_time DATETIME DEFAULT CURRENT_TIMESTAMP,
            end_time DATETIME,
            status TEXT DEFAULT 'running',
            error_message TEXT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (training_id) REFERENCES training_records(id) ON DELETE SET NULL
        )
    )";

    if (!query.exec(createQuantTable)) {
        qDebug() << "创建 quantization_records 表失败:" << query.lastError().text();
        return false;
    }

    // 3. 推理记录表
    QString createInferenceTable = R"(
        CREATE TABLE IF NOT EXISTS inference_records (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            model_id INTEGER,
            model_type TEXT NOT NULL,
            model_file_name TEXT NOT NULL,
            image_path TEXT NOT NULL,
            result_image_path TEXT,
            confidence_threshold REAL DEFAULT 0.25,
            detections_json TEXT,
            total_detections INTEGER DEFAULT 0,
            timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,
            status TEXT DEFAULT 'success',
            error_message TEXT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            FOREIGN KEY (model_id) REFERENCES training_records(id) ON DELETE SET NULL
        )
    )";

    if (!query.exec(createInferenceTable)) {
        qDebug() << "创建 inference_records 表失败:" << query.lastError().text();
        return false;
    }

    // 4. 创建索引提升查询性能
    QStringList indexQueries = {
        "CREATE INDEX IF NOT EXISTS idx_train_status ON training_records(status)",
        "CREATE INDEX IF NOT EXISTS idx_train_start_time ON training_records(start_time DESC)",
        "CREATE INDEX IF NOT EXISTS idx_quant_training_id ON quantization_records(training_id)",
        "CREATE INDEX IF NOT EXISTS idx_inference_timestamp ON inference_records(timestamp DESC)",
        "CREATE INDEX IF NOT EXISTS idx_inference_model_id ON inference_records(model_id)"
    };

    for (const QString& sql : indexQueries) {
        if (!query.exec(sql)) {
            qDebug() << "创建索引失败:" << sql << query.lastError().text();
        }
    }

    qDebug() << "数据库初始化成功!";
    return true;
}

// ==================== 训练记录 ====================

int DatabaseManager::insertTrainingRecord(const TrainingRecord& record)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT INTO training_records (
            train_path, val_path, epochs, batch_size, image_size, learning_rate,
            model_path, precision, recall, map50, map50_95, results_path,
            start_time, end_time, status, error_message
        ) VALUES (
            :train_path, :val_path, :epochs, :batch_size, :image_size, :learning_rate,
            :model_path, :precision, :recall, :map50, :map50_95, :results_path,
            :start_time, :end_time, :status, :error_message
        )
    )");

    query.bindValue(":train_path", record.trainPath);
    query.bindValue(":val_path", record.valPath);
    query.bindValue(":epochs", record.epochs);
    query.bindValue(":batch_size", record.batchSize);
    query.bindValue(":image_size", record.imageSize);
    query.bindValue(":learning_rate", record.learningRate);
    query.bindValue(":model_path", record.modelPath);
    query.bindValue(":precision", record.precision);
    query.bindValue(":recall", record.recall);
    query.bindValue(":map50", record.mAP50);
    query.bindValue(":map50_95", record.mAP50_95);
    query.bindValue(":results_path", record.resultsPath);
    query.bindValue(":start_time", record.startTime.toString("yyyy-MM-dd hh:mm:ss"));
    query.bindValue(":end_time", record.endTime.toString("yyyy-MM-dd hh:mm:ss"));
    query.bindValue(":status", record.status);
    query.bindValue(":error_message", record.errorMessage);

    if (!query.exec()) {
        qDebug() << "插入训练记录失败:" << query.lastError().text();
        return -1;
    }

    return query.lastInsertId().toInt();
}

bool DatabaseManager::updateTrainingRecord(int id, const TrainingRecord& record)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE training_records SET
            train_path = :train_path,
            val_path = :val_path,
            epochs = :epochs,
            batch_size = :batch_size,
            image_size = :image_size,
            learning_rate = :learning_rate,
            model_path = :model_path,
            precision = :precision,
            recall = :recall,
            map50 = :map50,
            map50_95 = :map50_95,
            results_path = :results_path,
            end_time = :end_time,
            status = :status,
            error_message = :error_message
        WHERE id = :id
    )");

    query.bindValue(":id", id);
    query.bindValue(":train_path", record.trainPath);
    query.bindValue(":val_path", record.valPath);
    query.bindValue(":epochs", record.epochs);
    query.bindValue(":batch_size", record.batchSize);
    query.bindValue(":image_size", record.imageSize);
    query.bindValue(":learning_rate", record.learningRate);
    query.bindValue(":model_path", record.modelPath);
    query.bindValue(":precision", record.precision);
    query.bindValue(":recall", record.recall);
    query.bindValue(":map50", record.mAP50);
    query.bindValue(":map50_95", record.mAP50_95);
    query.bindValue(":results_path", record.resultsPath);
    query.bindValue(":end_time", record.endTime.toString("yyyy-MM-dd hh:mm:ss"));
    query.bindValue(":status", record.status);
    query.bindValue(":error_message", record.errorMessage);

    return query.exec();
}

bool DatabaseManager::updateTrainingMetrics(int id, double precision, double recall, double mAP50, double mAP50_95)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE training_records SET
            precision = :precision,
            recall = :recall,
            map50 = :map50,
            map50_95 = :map50_95,
            status = 'completed',
            end_time = CURRENT_TIMESTAMP
        WHERE id = :id
    )");

    query.bindValue(":id", id);
    query.bindValue(":precision", precision);
    query.bindValue(":recall", recall);
    query.bindValue(":map50", mAP50);
    query.bindValue(":map50_95", mAP50_95);

    return query.exec();
}

QList<TrainingRecord> DatabaseManager::getAllTrainingRecords()
{
    QList<TrainingRecord> records;
    QSqlQuery query("SELECT * FROM training_records ORDER BY id DESC");

    while (query.next()) {
        TrainingRecord record;
        record.id = query.value("id").toInt();
        record.trainPath = query.value("train_path").toString();
        record.valPath = query.value("val_path").toString();
        record.epochs = query.value("epochs").toInt();
        record.batchSize = query.value("batch_size").toInt();
        record.imageSize = query.value("image_size").toInt();
        record.learningRate = query.value("learning_rate").toDouble();
        record.modelPath = query.value("model_path").toString();
        record.precision = query.value("precision").toDouble();
        record.recall = query.value("recall").toDouble();
        record.mAP50 = query.value("map50").toDouble();
        record.mAP50_95 = query.value("map50_95").toDouble();
        record.resultsPath = query.value("results_path").toString();
        record.startTime = query.value("start_time").toDateTime();
        record.endTime = query.value("end_time").toDateTime();
        record.status = query.value("status").toString();
        record.errorMessage = query.value("error_message").toString();
        records.append(record);
    }

    return records;
}

TrainingRecord DatabaseManager::getTrainingRecordById(int id)
{
    TrainingRecord record;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM training_records WHERE id = :id");
    query.bindValue(":id", id);

    if (query.exec() && query.next()) {
        record.id = query.value("id").toInt();
        record.trainPath = query.value("train_path").toString();
        record.valPath = query.value("val_path").toString();
        record.epochs = query.value("epochs").toInt();
        record.batchSize = query.value("batch_size").toInt();
        record.imageSize = query.value("image_size").toInt();
        record.learningRate = query.value("learning_rate").toDouble();
        record.modelPath = query.value("model_path").toString();
        record.precision = query.value("precision").toDouble();
        record.recall = query.value("recall").toDouble();
        record.mAP50 = query.value("map50").toDouble();
        record.mAP50_95 = query.value("map50_95").toDouble();
        record.resultsPath = query.value("results_path").toString();
        record.startTime = query.value("start_time").toDateTime();
        record.endTime = query.value("end_time").toDateTime();
        record.status = query.value("status").toString();
        record.errorMessage = query.value("error_message").toString();
    }

    return record;
}

TrainingRecord DatabaseManager::getLatestTrainingRecord()
{
    QSqlQuery query("SELECT * FROM training_records ORDER BY id DESC LIMIT 1");

    if (query.next()) {
        TrainingRecord record;
        record.id = query.value("id").toInt();
        record.trainPath = query.value("train_path").toString();
        record.valPath = query.value("val_path").toString();
        record.epochs = query.value("epochs").toInt();
        record.batchSize = query.value("batch_size").toInt();
        record.imageSize = query.value("image_size").toInt();
        record.learningRate = query.value("learning_rate").toDouble();
        record.modelPath = query.value("model_path").toString();
        record.precision = query.value("precision").toDouble();
        record.recall = query.value("recall").toDouble();
        record.mAP50 = query.value("map50").toDouble();
        record.mAP50_95 = query.value("map50_95").toDouble();
        record.resultsPath = query.value("results_path").toString();
        record.startTime = query.value("start_time").toDateTime();
        record.endTime = query.value("end_time").toDateTime();
        record.status = query.value("status").toString();
        record.errorMessage = query.value("error_message").toString();
        return record;
    }

    return TrainingRecord();
}

// ==================== 量化记录 ====================

int DatabaseManager::insertQuantizationRecord(const QuantizationRecord& record)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT INTO quantization_records (
            training_id, input_model_path, output_model_path, quant_type,
            quant_method, format, original_size_mb, quantized_size_mb,
            start_time, end_time, status, error_message
        ) VALUES (
            :training_id, :input_model_path, :output_model_path, :quant_type,
            :quant_method, :format, :original_size_mb, :quantized_size_mb,
            :start_time, :end_time, :status, :error_message
        )
    )");

    query.bindValue(":training_id", record.trainingId);
    query.bindValue(":input_model_path", record.inputModelPath);
    query.bindValue(":output_model_path", record.outputModelPath);
    query.bindValue(":quant_type", record.quantType);
    query.bindValue(":quant_method", record.quantMethod);
    query.bindValue(":format", record.format);
    query.bindValue(":original_size_mb", record.originalSizeMB);
    query.bindValue(":quantized_size_mb", record.quantizedSizeMB);
    query.bindValue(":start_time", record.startTime.toString("yyyy-MM-dd hh:mm:ss"));
    query.bindValue(":end_time", record.endTime.toString("yyyy-MM-dd hh:mm:ss"));
    query.bindValue(":status", record.status);
    query.bindValue(":error_message", record.errorMessage);

    if (!query.exec()) {
        qDebug() << "插入量化记录失败:" << query.lastError().text();
        return -1;
    }

    return query.lastInsertId().toInt();
}

bool DatabaseManager::updateQuantizationRecord(int id, const QuantizationRecord& record)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE quantization_records SET
            training_id = :training_id,
            input_model_path = :input_model_path,
            output_model_path = :output_model_path,
            quant_type = :quant_type,
            quant_method = :quant_method,
            format = :format,
            original_size_mb = :original_size_mb,
            quantized_size_mb = :quantized_size_mb,
            end_time = :end_time,
            status = :status,
            error_message = :error_message
        WHERE id = :id
    )");

    query.bindValue(":id", id);
    query.bindValue(":training_id", record.trainingId);
    query.bindValue(":input_model_path", record.inputModelPath);
    query.bindValue(":output_model_path", record.outputModelPath);
    query.bindValue(":quant_type", record.quantType);
    query.bindValue(":quant_method", record.quantMethod);
    query.bindValue(":format", record.format);
    query.bindValue(":original_size_mb", record.originalSizeMB);
    query.bindValue(":quantized_size_mb", record.quantizedSizeMB);
    query.bindValue(":end_time", record.endTime.toString("yyyy-MM-dd hh:mm:ss"));
    query.bindValue(":status", record.status);
    query.bindValue(":error_message", record.errorMessage);

    return query.exec();
}

QList<QuantizationRecord> DatabaseManager::getQuantizationRecordsByTrainingId(int trainingId)
{
    QList<QuantizationRecord> records;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM quantization_records WHERE training_id = :training_id ORDER BY id DESC");
    query.bindValue(":training_id", trainingId);

    while (query.exec() && query.next()) {
        QuantizationRecord record;
        record.id = query.value("id").toInt();
        record.trainingId = query.value("training_id").toInt();
        record.inputModelPath = query.value("input_model_path").toString();
        record.outputModelPath = query.value("output_model_path").toString();
        record.quantType = query.value("quant_type").toString();
        record.quantMethod = query.value("quant_method").toString();
        record.format = query.value("format").toString();
        record.originalSizeMB = query.value("original_size_mb").toDouble();
        record.quantizedSizeMB = query.value("quantized_size_mb").toDouble();
        record.startTime = query.value("start_time").toDateTime();
        record.endTime = query.value("end_time").toDateTime();
        record.status = query.value("status").toString();
        record.errorMessage = query.value("error_message").toString();
        records.append(record);
    }

    return records;
}

QuantizationRecord DatabaseManager::getQuantizationRecordById(int id)
{
    QuantizationRecord record;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM quantization_records WHERE id = :id");
    query.bindValue(":id", id);

    if (query.exec() && query.next()) {
        record.id = query.value("id").toInt();
        record.trainingId = query.value("training_id").toInt();
        record.inputModelPath = query.value("input_model_path").toString();
        record.outputModelPath = query.value("output_model_path").toString();
        record.quantType = query.value("quant_type").toString();
        record.quantMethod = query.value("quant_method").toString();
        record.format = query.value("format").toString();
        record.originalSizeMB = query.value("original_size_mb").toDouble();
        record.quantizedSizeMB = query.value("quantized_size_mb").toDouble();
        record.startTime = query.value("start_time").toDateTime();
        record.endTime = query.value("end_time").toDateTime();
        record.status = query.value("status").toString();
        record.errorMessage = query.value("error_message").toString();
    }

    return record;
}

QuantizationRecord DatabaseManager::getLatestQuantizationRecord()
{
    QSqlQuery query("SELECT * FROM quantization_records ORDER BY id DESC LIMIT 1");

    if (query.next()) {
        QuantizationRecord record;
        record.id = query.value("id").toInt();
        record.trainingId = query.value("training_id").toInt();
        record.inputModelPath = query.value("input_model_path").toString();
        record.outputModelPath = query.value("output_model_path").toString();
        record.quantType = query.value("quant_type").toString();
        record.quantMethod = query.value("quant_method").toString();
        record.format = query.value("format").toString();
        record.originalSizeMB = query.value("original_size_mb").toDouble();
        record.quantizedSizeMB = query.value("quantized_size_mb").toDouble();
        record.startTime = query.value("start_time").toDateTime();
        record.endTime = query.value("end_time").toDateTime();
        record.status = query.value("status").toString();
        record.errorMessage = query.value("error_message").toString();
        return record;
    }

    return QuantizationRecord();
}

// ==================== 推理记录 ====================

int DatabaseManager::insertInferenceRecord(const InferenceRecord& record)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        INSERT INTO inference_records (
            model_id, model_type, model_file_name, image_path, result_image_path,
            confidence_threshold, detections_json, total_detections,
            timestamp, status, error_message
        ) VALUES (
            :model_id, :model_type, :model_file_name, :image_path, :result_image_path,
            :confidence_threshold, :detections_json, :total_detections,
            :timestamp, :status, :error_message
        )
    )");

    query.bindValue(":model_id", record.modelId);
    query.bindValue(":model_type", record.modelType);
    query.bindValue(":model_file_name", record.modelFileName);
    query.bindValue(":image_path", record.imagePath);
    query.bindValue(":result_image_path", record.resultImagePath);
    query.bindValue(":confidence_threshold", record.confidenceThreshold);
    query.bindValue(":detections_json", QJsonDocument(record.detections).toJson(QJsonDocument::Compact));
    query.bindValue(":total_detections", record.totalDetections);
    query.bindValue(":timestamp", record.timestamp.toString("yyyy-MM-dd hh:mm:ss"));
    query.bindValue(":status", record.status);
    query.bindValue(":error_message", record.errorMessage);

    if (!query.exec()) {
        qDebug() << "插入推理记录失败:" << query.lastError().text();
        return -1;
    }

    return query.lastInsertId().toInt();
}

bool DatabaseManager::updateInferenceRecord(int id, const InferenceRecord& record)
{
    QSqlQuery query(m_db);
    query.prepare(R"(
        UPDATE inference_records SET
            model_id = :model_id,
            model_type = :model_type,
            model_file_name = :model_file_name,
            image_path = :image_path,
            result_image_path = :result_image_path,
            confidence_threshold = :confidence_threshold,
            detections_json = :detections_json,
            total_detections = :total_detections,
            status = :status,
            error_message = :error_message
        WHERE id = :id
    )");

    query.bindValue(":id", id);
    query.bindValue(":model_id", record.modelId);
    query.bindValue(":model_type", record.modelType);
    query.bindValue(":model_file_name", record.modelFileName);
    query.bindValue(":image_path", record.imagePath);
    query.bindValue(":result_image_path", record.resultImagePath);
    query.bindValue(":confidence_threshold", record.confidenceThreshold);
    query.bindValue(":detections_json", QJsonDocument(record.detections).toJson(QJsonDocument::Compact));
    query.bindValue(":total_detections", record.totalDetections);
    query.bindValue(":status", record.status);
    query.bindValue(":error_message", record.errorMessage);

    return query.exec();
}

QList<InferenceRecord> DatabaseManager::getInferenceRecords(int limit)
{
    QList<InferenceRecord> records;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM inference_records ORDER BY id DESC LIMIT :limit");
    query.bindValue(":limit", limit);

    if (query.exec()) {
        while (query.next()) {
            InferenceRecord record;
            record.id = query.value("id").toInt();
            record.modelId = query.value("model_id").toInt();
            record.modelType = query.value("model_type").toString();
            record.modelFileName = query.value("model_file_name").toString();
            record.imagePath = query.value("image_path").toString();
            record.resultImagePath = query.value("result_image_path").toString();
            record.confidenceThreshold = query.value("confidence_threshold").toDouble();
            record.detections = QJsonDocument::fromJson(query.value("detections_json").toByteArray()).object();
            record.totalDetections = query.value("total_detections").toInt();
            record.timestamp = query.value("timestamp").toDateTime();
            record.status = query.value("status").toString();
            record.errorMessage = query.value("error_message").toString();
            records.append(record);
        }
    }

    return records;
}

QList<InferenceRecord> DatabaseManager::getInferenceRecordsByModelId(int modelId)
{
    QList<InferenceRecord> records;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM inference_records WHERE model_id = :model_id ORDER BY id DESC");
    query.bindValue(":model_id", modelId);

    if (query.exec()) {
        while (query.next()) {
            InferenceRecord record;
            record.id = query.value("id").toInt();
            record.modelId = query.value("model_id").toInt();
            record.modelType = query.value("model_type").toString();
            record.modelFileName = query.value("model_file_name").toString();
            record.imagePath = query.value("image_path").toString();
            record.resultImagePath = query.value("result_image_path").toString();
            record.confidenceThreshold = query.value("confidence_threshold").toDouble();
            record.detections = QJsonDocument::fromJson(query.value("detections_json").toByteArray()).object();
            record.totalDetections = query.value("total_detections").toInt();
            record.timestamp = query.value("timestamp").toDateTime();
            record.status = query.value("status").toString();
            record.errorMessage = query.value("error_message").toString();
            records.append(record);
        }
    }

    return records;
}

InferenceRecord DatabaseManager::getInferenceRecordById(int id)
{
    InferenceRecord record;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM inference_records WHERE id = :id");
    query.bindValue(":id", id);

    if (query.exec() && query.next()) {
        record.id = query.value("id").toInt();
        record.modelId = query.value("model_id").toInt();
        record.modelType = query.value("model_type").toString();
        record.modelFileName = query.value("model_file_name").toString();
        record.imagePath = query.value("image_path").toString();
        record.resultImagePath = query.value("result_image_path").toString();
        record.confidenceThreshold = query.value("confidence_threshold").toDouble();
        record.detections = QJsonDocument::fromJson(query.value("detections_json").toByteArray()).object();
        record.totalDetections = query.value("total_detections").toInt();
        record.timestamp = query.value("timestamp").toDateTime();
        record.status = query.value("status").toString();
        record.errorMessage = query.value("error_message").toString();
    }

    return record;
}

bool DatabaseManager::deleteInferenceRecord(int id)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM inference_records WHERE id = :id");
    query.bindValue(":id", id);
    return query.exec();
}

// ==================== 统计查询 ====================

int DatabaseManager::getTotalTrainingCount()
{
    QSqlQuery query("SELECT COUNT(*) FROM training_records");
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

int DatabaseManager::getTotalInferenceCount()
{
    QSqlQuery query("SELECT COUNT(*) FROM inference_records");
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

double DatabaseManager::getAveragePrecision()
{
    QSqlQuery query("SELECT AVG(precision) FROM training_records WHERE precision > 0");
    if (query.next()) {
        return query.value(0).toDouble();
    }
    return 0.0;
}

double DatabaseManager::getBestPrecision()
{
    QSqlQuery query("SELECT MAX(precision) FROM training_records");
    if (query.next()) {
        return query.value(0).toDouble();
    }
    return 0.0;
}