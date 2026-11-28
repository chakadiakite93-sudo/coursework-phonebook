#include "PostgresStorage.h"
#include <atomic>
#include <map>
#include <stdexcept>
#include <QDate>
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

[[noreturn]] void fail(const QString& what, const QSqlQuery& q) {
    throw std::runtime_error((what + ": " + q.lastError().text()).toStdString());
}

// Exécute la requête préparée, sinon lève une exception
void run(QSqlQuery& q, const char* what) {
    if (!q.exec()) fail(what, q);
}

QString toQ(const std::string& s) { return QString::fromUtf8(s.c_str()); }
std::string fromQ(const QString& s) { return s.toUtf8().toStdString(); }

QString typeToStr(PhoneType t) {
    switch (t) {
        case PhoneType::Work:    return "work";
        case PhoneType::Home:    return "home";
        case PhoneType::Service: return "service";
    }
    return "work";
}

PhoneType strToType(const QString& s) {
    if (s == "home")    return PhoneType::Home;
    if (s == "service") return PhoneType::Service;
    return PhoneType::Work;
}

// Date -> valeur SQL (NULL si la date n'est pas renseignée)
QVariant dateToSql(const Date& d) {
    if (!d.isSet()) return QVariant(QMetaType::fromType<QDate>());
    return QDate(d.year, d.month, d.day);
}

// Transaction qui s'annule automatiquement si on ne fait pas commit()
class Transaction {
public:
    explicit Transaction(QSqlDatabase& db) : db_(db) {
        if (!db_.transaction()) throw std::runtime_error("Impossible de démarrer la transaction");
    }
    ~Transaction() { if (!done_) db_.rollback(); }
    void commit() {
        if (!db_.commit()) throw std::runtime_error("Échec du commit");
        done_ = true;
    }
private:
    QSqlDatabase& db_;
    bool done_ = false;
};

std::atomic<int> g_counter{0};

} // namespace

PostgresStorage::PostgresStorage(const PgConfig& cfg) {
    connectionName_ = QString("phonebook_pg_%1").arg(++g_counter);
    db_ = QSqlDatabase::addDatabase("QPSQL", connectionName_);
    db_.setHostName(toQ(cfg.host));
    db_.setPort(cfg.port);
    db_.setDatabaseName(toQ(cfg.database));
    db_.setUserName(toQ(cfg.user));
    db_.setPassword(toQ(cfg.password));

    if (!db_.open()) {
        QString err = db_.lastError().text();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(connectionName_);
        throw std::runtime_error(("Connexion à PostgreSQL impossible: " + err).toStdString());
    }
    createTables();
}

PostgresStorage::~PostgresStorage() {
    db_.close();
    db_ = QSqlDatabase();                       // libère la référence avant removeDatabase
    QSqlDatabase::removeDatabase(connectionName_);
}

void PostgresStorage::createTables() {
    QSqlQuery q(db_);
    if (!q.exec("CREATE TABLE IF NOT EXISTS contacts ("
                " id SERIAL PRIMARY KEY,"
                " first_name TEXT NOT NULL,"
                " last_name TEXT NOT NULL,"
                " patronymic TEXT NOT NULL DEFAULT '',"
                " address TEXT NOT NULL DEFAULT '',"
                " birth_date DATE,"
                " email TEXT NOT NULL)"))
        fail("Création de la table contacts", q);

    if (!q.exec("CREATE TABLE IF NOT EXISTS phones ("
                " id SERIAL PRIMARY KEY,"
                " contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,"
                " type TEXT NOT NULL,"
                " number TEXT NOT NULL)"))
        fail("Création de la table phones", q);
}

void PostgresStorage::insertPhones(int contactId, const std::vector<PhoneNumber>& phones) {
    QSqlQuery q(db_);
    q.prepare("INSERT INTO phones (contact_id, type, number) VALUES (?, ?, ?)");
    for (const auto& p : phones) {
        q.addBindValue(contactId);
        q.addBindValue(typeToStr(p.type));
        q.addBindValue(toQ(p.number));
        run(q, "Insertion d'un numéro");
    }
}

std::vector<Contact> PostgresStorage::getAll() {
    std::vector<Contact> result;
    std::map<int, size_t> indexById;

    QSqlQuery q(db_);
    if (!q.exec("SELECT id, first_name, last_name, patronymic, address, birth_date, email "
                "FROM contacts ORDER BY id"))
        fail("Lecture des contacts", q);
    while (q.next()) {
        Contact c;
        c.id = q.value(0).toInt();
        c.firstName  = fromQ(q.value(1).toString());
        c.lastName   = fromQ(q.value(2).toString());
        c.patronymic = fromQ(q.value(3).toString());
        c.address    = fromQ(q.value(4).toString());
        QDate d = q.value(5).toDate();
        if (d.isValid()) c.birthDate = {d.day(), d.month(), d.year()};
        c.email      = fromQ(q.value(6).toString());
        indexById[c.id] = result.size();
        result.push_back(c);
    }

    QSqlQuery p(db_);
    if (!p.exec("SELECT contact_id, type, number FROM phones ORDER BY id"))
        fail("Lecture des numéros", p);
    while (p.next()) {
        auto it = indexById.find(p.value(0).toInt());
        if (it == indexById.end()) continue;
        result[it->second].phones.push_back(
            {strToType(p.value(1).toString()), fromQ(p.value(2).toString())});
    }
    return result;
}

int PostgresStorage::add(const Contact& c) {
    Transaction tr(db_);

    QSqlQuery q(db_);
    q.prepare("INSERT INTO contacts (first_name, last_name, patronymic, address, birth_date, email) "
              "VALUES (?, ?, ?, ?, ?, ?) RETURNING id");
    q.addBindValue(toQ(c.firstName));
    q.addBindValue(toQ(c.lastName));
    q.addBindValue(toQ(c.patronymic));
    q.addBindValue(toQ(c.address));
    q.addBindValue(dateToSql(c.birthDate));
    q.addBindValue(toQ(c.email));
    run(q, "Insertion du contact");
    if (!q.next()) throw std::runtime_error("Insertion du contact: id non renvoyé");
    int id = q.value(0).toInt();

    insertPhones(id, c.phones);
    tr.commit();
    return id;
}

bool PostgresStorage::update(const Contact& c) {
    Transaction tr(db_);

    QSqlQuery q(db_);
    q.prepare("UPDATE contacts SET first_name=?, last_name=?, patronymic=?, address=?, "
              "birth_date=?, email=? WHERE id=?");
    q.addBindValue(toQ(c.firstName));
    q.addBindValue(toQ(c.lastName));
    q.addBindValue(toQ(c.patronymic));
    q.addBindValue(toQ(c.address));
    q.addBindValue(dateToSql(c.birthDate));
    q.addBindValue(toQ(c.email));
    q.addBindValue(c.id);
    run(q, "Modification du contact");
    if (q.numRowsAffected() == 0) return false;   // id introuvable (rollback automatique)

    // On remplace tous les numéros par la nouvelle liste
    QSqlQuery del(db_);
    del.prepare("DELETE FROM phones WHERE contact_id=?");
    del.addBindValue(c.id);
    run(del, "Suppression des anciens numéros");
    insertPhones(c.id, c.phones);

    tr.commit();
    return true;
}

bool PostgresStorage::remove(int id) {
    QSqlQuery q(db_);
    q.prepare("DELETE FROM contacts WHERE id=?");   // les numéros partent avec (ON DELETE CASCADE)
    q.addBindValue(id);
    run(q, "Suppression du contact");
    return q.numRowsAffected() > 0;
}
