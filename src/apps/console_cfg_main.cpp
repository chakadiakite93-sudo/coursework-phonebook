// Консольная версия, у которой хранилище выбирается через config.ini.
// Запуск: ./phonebook_cfg [config.ini]
#include <iostream>
#include <QCoreApplication>
#include "../core/PhoneBook.h"
#include "../qt/StorageFactory.h"
#include "../ui/ConsoleUI.h"

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QString configPath = (argc > 1) ? QString::fromLocal8Bit(argv[1]) : "config.ini";

    try {
        auto storage = createStorage(configPath);
        PhoneBook book(*storage);
        ConsoleUI ui(book);
        ui.run();
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
