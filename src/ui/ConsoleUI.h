#pragma once
#include <string>
#include <vector>
#include "../core/PhoneBook.h"

// Interface console : affiche un menu et appelle PhoneBook.
class ConsoleUI {
public:
    explicit ConsoleUI(PhoneBook& book) : book_(book) {}
    void run();

private:
    // menu
    void showList();
    void addContact();
    void editContact();
    void deleteContact();
    void searchContacts();

    // saisie
    bool ask(const std::string& prompt, const std::string& current, std::string& out);
    int  askInt(const std::string& prompt);
    bool readForm(ContactForm& form);          // false si l'utilisateur annule / fin de saisie
    void readPhones(ContactForm& form);
    int  askField(const std::string& prompt);  // renvoie un Field ou -1

    // affichage
    void print(const Contact& c) const;
    void printAll(const std::vector<Contact>& list) const;

    PhoneBook& book_;
    bool eof_ = false;   // fin de l'entrée standard
};
