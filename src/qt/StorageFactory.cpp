#include "StorageFactory.h"
#include <stdexcept>
#include <QFileInfo>
#include <QSettings>
#include "../storage/FileStorage.h"
#include "PostgresStorage.h"

std::unique_ptr<IStorage> createStorage(const QString& configPath) {
    // Fichier absent : on utilise les valeurs par défaut (stockage dans un fichier)
    QSettings cfg(configPath, QSettings::IniFormat);
    const bool exists = QFileInfo::exists(configPath);

    const QString type = exists
        ? cfg.value("storage/type", "file").toString().trimmed().toLower()
        : QString("file");

    if (type == "file") {
        QString path = cfg.value("file/path", "contacts.csv").toString();
        return std::make_unique<FileStorage>(path.toUtf8().toStdString());
    }

    if (type == "postgres") {
        PgConfig pg;
        pg.host     = cfg.value("postgres/host", "localhost").toString().toStdString();
        pg.port     = cfg.value("postgres/port", 5432).toInt();
        pg.database = cfg.value("postgres/database", "phonebook").toString().toStdString();
        pg.user     = cfg.value("postgres/user", "phonebook").toString().toStdString();
        pg.password = cfg.value("postgres/password", "phonebook").toString().toStdString();
        return std::make_unique<PostgresStorage>(pg);
    }

    throw std::runtime_error(
        ("Неизвестный тип хранилища в конфигурации: \"" + type + "\" (нужно file или postgres)")
            .toStdString());
}
