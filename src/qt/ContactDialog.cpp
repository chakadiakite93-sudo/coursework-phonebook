#include "ContactDialog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include "../validation/Validator.h"

namespace {

const char* const kTypeNames[] = {"рабочий", "домашний", "служебный"};

PhoneType indexToType(int i) {
    return i == 1 ? PhoneType::Home : (i == 2 ? PhoneType::Service : PhoneType::Work);
}
int typeToIndex(PhoneType t) {
    return t == PhoneType::Home ? 1 : (t == PhoneType::Service ? 2 : 0);
}

std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }

// Проверки для подсветки полей по ходу ввода (те же регулярные выражения, что в Validator)
bool nameOk(const QString& s)  { return Validator::name(utf8(s)).has_value(); }
bool emailOk(const QString& s) { return Validator::email(utf8(s)).has_value(); }
bool phoneOk(const QString& s) { return Validator::phone(utf8(s)).has_value(); }

} // namespace

ContactDialog::ContactDialog(Submit submit, const Contact* existing, QWidget* parent)
    : QDialog(parent), submit_(std::move(submit)) {
    setWindowTitle(existing ? "Изменить контакт" : "Новый контакт");
    setMinimumWidth(520);

    // ---- текстовые поля ----
    firstName_  = new QLineEdit(this);  firstName_->setObjectName("firstName");
    lastName_   = new QLineEdit(this);  lastName_->setObjectName("lastName");
    patronymic_ = new QLineEdit(this);  patronymic_->setObjectName("patronymic");
    address_    = new QLineEdit(this);  address_->setObjectName("address");
    email_      = new QLineEdit(this);  email_->setObjectName("email");

    // ---- дата рождения: QDateEdit с календарём, строго раньше сегодняшнего дня ----
    hasBirthDate_ = new QCheckBox("указать", this);
    birthDate_ = new QDateEdit(this);
    birthDate_->setDisplayFormat("dd.MM.yyyy");
    birthDate_->setCalendarPopup(true);
    birthDate_->setDateRange(QDate(1900, 1, 1), QDate::currentDate().addDays(-1));
    birthDate_->setDate(QDate(2000, 1, 1));
    birthDate_->setEnabled(false);
    connect(hasBirthDate_, &QCheckBox::toggled, birthDate_, &QDateEdit::setEnabled);
    auto* birthRow = new QHBoxLayout;
    birthRow->addWidget(hasBirthDate_);
    birthRow->addWidget(birthDate_, 1);

    auto* formLayout = new QFormLayout;
    formLayout->addRow("Имя *", firstName_);
    formLayout->addRow("Фамилия *", lastName_);
    formLayout->addRow("Отчество", patronymic_);
    formLayout->addRow("Адрес", address_);
    formLayout->addRow("Дата рождения", birthRow);
    formLayout->addRow("Email *", email_);

    // ---- телефоны: любое количество, у каждого свой тип ----
    // Каждая строка — обычные виджеты (QComboBox + QLineEdit), без встроенного
    // редактирования ячеек таблицы.
    auto* phonesBox = new QWidget(this);
    phonesLayout_ = new QVBoxLayout(phonesBox);
    phonesLayout_->setContentsMargins(0, 0, 0, 0);
    phonesLayout_->setAlignment(Qt::AlignTop);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(phonesBox);
    scroll->setMinimumHeight(120);

    auto* addPhone = new QPushButton("Добавить номер", this);
    connect(addPhone, &QPushButton::clicked, this, [this]() { addPhoneRow(); });
    auto* phoneButtons = new QHBoxLayout;
    phoneButtons->addWidget(addPhone);
    phoneButtons->addStretch();

    // ---- ошибки + кнопки ----
    errorLabel_ = new QLabel(this);
    errorLabel_->setWordWrap(true);
    errorLabel_->setStyleSheet("color: #c62828;");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(formLayout);
    layout->addWidget(new QLabel("Телефоны * (минимум один):", this));
    layout->addWidget(scroll);
    layout->addLayout(phoneButtons);
    layout->addWidget(errorLabel_);
    layout->addWidget(buttons);

    // ---- подсветка неверного ввода по ходу набора ----
    markLiveValidity(firstName_, nameOk, true);
    markLiveValidity(lastName_, nameOk, true);
    markLiveValidity(patronymic_, nameOk, false);
    markLiveValidity(email_, emailOk, true);

    // ---- начальное содержимое ----
    if (existing) {
        ContactForm f;
        f.firstName = existing->firstName;
        f.lastName = existing->lastName;
        f.patronymic = existing->patronymic;
        f.address = existing->address;
        if (existing->birthDate.isSet())
            f.birthDate = QDate(existing->birthDate.year, existing->birthDate.month,
                                existing->birthDate.day).toString("dd.MM.yyyy").toStdString();
        f.email = existing->email;
        for (const auto& p : existing->phones) f.phones.push_back({p.type, p.number});
        setForm(f);
    } else {
        addPhoneRow();   // у нового контакта сразу есть строка для номера
    }
}

// Красная рамка, если поле заполнено неверно (пустое обязательное поле не подсвечивается)
void ContactDialog::markLiveValidity(QLineEdit* edit, bool (*isValid)(const QString&), bool required) {
    Q_UNUSED(required);
    connect(edit, &QLineEdit::textChanged, edit, [edit, isValid](const QString& text) {
        const bool bad = !text.trimmed().isEmpty() && !isValid(text);
        edit->setStyleSheet(bad ? "border: 1px solid #c62828;" : "");
    });
}

void ContactDialog::addPhoneRow(PhoneType type, const QString& number) {
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* combo = new QComboBox(row);
    for (const char* name : kTypeNames) combo->addItem(QString::fromUtf8(name));
    combo->setCurrentIndex(typeToIndex(type));

    auto* edit = new QLineEdit(row);
    edit->setObjectName("phoneNumber");
    edit->setPlaceholderText("+7(812)123-45-67");
    markLiveValidity(edit, phoneOk, false);
    edit->setText(number);                       // после connect: подсветка сработает сразу

    auto* remove = new QPushButton("Удалить", row);
    remove->setObjectName("removePhone");
    connect(remove, &QPushButton::clicked, this, [this, row]() { removePhoneRow(row); });

    layout->addWidget(combo);
    layout->addWidget(edit, 1);
    layout->addWidget(remove);

    phonesLayout_->addWidget(row);
    phoneRows_.push_back({row, combo, edit});
}

void ContactDialog::removePhoneRow(QWidget* rowWidget) {
    for (auto it = phoneRows_.begin(); it != phoneRows_.end(); ++it) {
        if (it->widget == rowWidget) {
            phoneRows_.erase(it);
            break;
        }
    }
    phonesLayout_->removeWidget(rowWidget);
    rowWidget->hide();
    rowWidget->deleteLater();
}

void ContactDialog::clearPhoneRows() {
    while (!phoneRows_.empty()) removePhoneRow(phoneRows_.back().widget);
}

ContactForm ContactDialog::form() const {
    ContactForm f;
    f.firstName  = utf8(firstName_->text());
    f.lastName   = utf8(lastName_->text());
    f.patronymic = utf8(patronymic_->text());
    f.address    = utf8(address_->text());
    f.email      = utf8(email_->text());
    if (hasBirthDate_->isChecked()) f.birthDate = utf8(birthDate_->date().toString("dd.MM.yyyy"));

    for (const auto& row : phoneRows_) {
        const QString number = row.number->text();
        if (number.trimmed().isEmpty()) continue;            // пустые строки пропускаем
        f.phones.push_back({indexToType(row.type->currentIndex()), utf8(number)});
    }
    return f;
}

void ContactDialog::setForm(const ContactForm& f) {
    firstName_->setText(QString::fromUtf8(f.firstName.c_str()));
    lastName_->setText(QString::fromUtf8(f.lastName.c_str()));
    patronymic_->setText(QString::fromUtf8(f.patronymic.c_str()));
    address_->setText(QString::fromUtf8(f.address.c_str()));
    email_->setText(QString::fromUtf8(f.email.c_str()));

    const QDate d = QDate::fromString(QString::fromUtf8(f.birthDate.c_str()), "dd.MM.yyyy");
    hasBirthDate_->setChecked(d.isValid());
    if (d.isValid()) birthDate_->setDate(d);

    clearPhoneRows();
    for (const auto& p : f.phones) addPhoneRow(p.first, QString::fromUtf8(p.second.c_str()));
    if (f.phones.empty()) addPhoneRow();
}

QString ContactDialog::errorText() const { return errorLabel_->text(); }

void ContactDialog::accept() {
    if (!submit_) { QDialog::accept(); return; }

    Result result;
    try {
        result = submit_(form());
    } catch (const std::exception& e) {                      // например, база данных недоступна
        errorLabel_->setText(QString("Ошибка хранилища: ") + QString::fromUtf8(e.what()));
        return;
    }

    if (!result.ok) {
        QStringList lines;
        for (const auto& e : result.errors) lines << "• " + QString::fromUtf8(e.c_str());
        errorLabel_->setText(lines.join("\n"));              // окно остаётся открытым
        return;
    }
    errorLabel_->clear();
    QDialog::accept();
}
