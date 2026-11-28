#pragma once
#include <string>
#include <utility>
#include <vector>
#include "../model/Contact.h"
#include "../storage/IStorage.h"

// Champs sur lesquels on peut trier / chercher
enum class Field { FirstName, LastName, Patronymic, Address, BirthDate, Email, Phone };

// Données brutes saisies par l'utilisateur (avant validation)
struct ContactForm {
    std::string firstName, lastName, patronymic, address;
    std::string birthDate;   // "JJ.MM.AAAA" ou vide
    std::string email;
    std::vector<std::pair<PhoneType, std::string>> phones;
};

// Résultat d'une opération d'ajout / modification
struct Result {
    bool ok = false;
    int id = 0;                       // id du contact (si ok)
    std::vector<std::string> errors;  // messages d'erreur (si !ok)
};

class PhoneBook {
public:
    explicit PhoneBook(IStorage& storage) : storage_(storage) {}

    Result add(const ContactForm& form);
    Result update(int id, const ContactForm& form);
    bool   remove(int id);

    // Tous les contacts triés par un champ
    std::vector<Contact> sorted(Field field, bool ascending = true);

    // Recherche : le contact doit vérifier TOUS les critères (champ contient texte,
    // sans tenir compte de la casse).
    std::vector<Contact> search(const std::vector<std::pair<Field, std::string>>& criteria);

    // Recherche simple : le texte apparaît dans AU MOINS UN champ.
    std::vector<Contact> searchAny(const std::string& text);

private:
    // Valide le formulaire ; remplit `out` si tout est correct.
    bool validate(const ContactForm& form, Contact& out, std::vector<std::string>& errors);

    IStorage& storage_;
};
