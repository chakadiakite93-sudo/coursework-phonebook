#pragma once
#include <functional>
#include <QDialog>
#include "../core/PhoneBook.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QVBoxLayout;

// Форма добавления / изменения контакта.
// Данные проверяет PhoneBook (через функцию submit): если есть ошибки, они
// показываются в самом окне, и окно остаётся открытым.
class ContactDialog : public QDialog {
    Q_OBJECT
public:
    // submit сохраняет контакт (PhoneBook::add или update) и возвращает результат
    using Submit = std::function<Result(const ContactForm&)>;

    // existing == nullptr -> новый контакт, иначе поля заполняются из existing
    explicit ContactDialog(Submit submit, const Contact* existing = nullptr,
                           QWidget* parent = nullptr);

    ContactForm form() const;                 // что сейчас введено в форме
    void setForm(const ContactForm& form);    // заполнить форму
    QString errorText() const;                // текст ошибок под формой

    void accept() override;                   // "Сохранить": проверка, затем сохранение

private:
    // Одна строка телефона = тип (QComboBox) + номер (QLineEdit) + кнопка "Удалить"
    struct PhoneRow { QWidget* widget; QComboBox* type; QLineEdit* number; };
    void addPhoneRow(PhoneType type = PhoneType::Work, const QString& number = QString());
    void removePhoneRow(QWidget* rowWidget);
    void clearPhoneRows();
    void markLiveValidity(QLineEdit* edit, bool (*isValid)(const QString&), bool required);

    Submit submit_;
    QLineEdit *firstName_, *lastName_, *patronymic_, *address_, *email_;
    QCheckBox* hasBirthDate_;
    QDateEdit* birthDate_;
    QVBoxLayout* phonesLayout_;
    std::vector<PhoneRow> phoneRows_;
    QLabel* errorLabel_;
};
