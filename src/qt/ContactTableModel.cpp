#include "ContactTableModel.h"
#include <QDate>

namespace {

QString phoneTypeName(PhoneType t) {
    switch (t) {
        case PhoneType::Work:    return "рабочий";
        case PhoneType::Home:    return "домашний";
        case PhoneType::Service: return "служебный";
    }
    return "";
}

QString phonesText(const Contact& c) {
    QStringList parts;
    for (const auto& p : c.phones)
        parts << phoneTypeName(p.type) + " " + QString::fromUtf8(p.number.c_str());
    return parts.join("; ");
}

} // namespace

ContactTableModel::ContactTableModel(PhoneBook& book, QObject* parent)
    : QAbstractTableModel(parent), book_(book) {}

int ContactTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(contacts_.size());
}

int ContactTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= rowCount()) return {};
    const Contact& c = contacts_[static_cast<size_t>(index.row())];

    if (role == Qt::DisplayRole || role == SortRole) {
        switch (index.column()) {
            case FirstName:  return QString::fromUtf8(c.firstName.c_str());
            case LastName:   return QString::fromUtf8(c.lastName.c_str());
            case Patronymic: return QString::fromUtf8(c.patronymic.c_str());
            case BirthDate:
                if (!c.birthDate.isSet())
                    return role == SortRole ? QVariant(QDate()) : QVariant(QString());
                if (role == SortRole)
                    return QDate(c.birthDate.year, c.birthDate.month, c.birthDate.day);
                return QDate(c.birthDate.year, c.birthDate.month, c.birthDate.day)
                           .toString("dd.MM.yyyy");
            case Email:      return QString::fromUtf8(c.email.c_str());
            case Phones:     return phonesText(c);
            case Address:    return QString::fromUtf8(c.address.c_str());
        }
    }
    return {};
}

QVariant ContactTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return {};
    static const char* const names[] = {"Имя", "Фамилия", "Отчество", "Дата рождения",
                                        "Email", "Телефоны", "Адрес"};
    return (section >= 0 && section < ColumnCount) ? QString::fromUtf8(names[section]) : QVariant();
}

void ContactTableModel::reload(const std::vector<std::pair<Field, std::string>>& criteria) {
    beginResetModel();
    contacts_ = book_.search(criteria);   // без критериев — все контакты
    endResetModel();
}
