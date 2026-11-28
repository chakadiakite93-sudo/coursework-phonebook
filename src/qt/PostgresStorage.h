#pragma once
#include <string>
#include <QSqlDatabase>
#include <QString>
#include "../storage/IStorage.h"

// Paramètres de connexion à PostgreSQL
struct PgConfig {
    std::string host = "localhost";
    int port = 5432;
    std::string database = "phonebook";
    std::string user = "phonebook";
    std::string password = "phonebook";
};

// Stockage dans une base PostgreSQL (via QtSql, pilote QPSQL).
// Tables : contacts (1 ligne par contact) et phones (1 ligne par numéro).
// En cas d'erreur (connexion, SQL), lève std::runtime_error.
class PostgresStorage : public IStorage {
public:
    explicit PostgresStorage(const PgConfig& config);
    ~PostgresStorage() override;

    std::vector<Contact> getAll() override;
    int  add(const Contact& c) override;
    bool update(const Contact& c) override;
    bool remove(int id) override;

private:
    void createTables();
    void insertPhones(int contactId, const std::vector<PhoneNumber>& phones);

    QSqlDatabase db_;
    QString connectionName_;
};
