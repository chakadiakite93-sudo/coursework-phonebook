// Графическая версия справочника. Хранилище выбирается через config.ini.
// Запуск: ./phonebook_gui [config.ini]
#include <QApplication>
#include <QMessageBox>
#include "../core/PhoneBook.h"
#include "../qt/MainWindow.h"
#include "../qt/StorageFactory.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    const QString configPath = (argc > 1) ? QString::fromLocal8Bit(argv[1]) : "config.ini";

    try {
        auto storage = createStorage(configPath);
        PhoneBook book(*storage);
        MainWindow window(book);
        window.resize(1150, 600);
        window.show();
        return app.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Ошибка", QString::fromUtf8(e.what()));
        return 1;
    }
}
