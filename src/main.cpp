#include <iostream>
#include "core/PhoneBook.h"
#include "storage/FileStorage.h"
#include "ui/ConsoleUI.h"

// Usage : ./phonebook [fichier.csv]     (par défaut : contacts.csv)
int main(int argc, char* argv[]) {
    std::string path = (argc > 1) ? argv[1] : "contacts.csv";

    FileStorage storage(path);
    PhoneBook book(storage);
    ConsoleUI ui(book);
    ui.run();
    return 0;
}
