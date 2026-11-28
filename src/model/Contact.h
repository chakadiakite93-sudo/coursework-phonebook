#pragma once
#include <string>
#include <vector>
#include "PhoneNumber.h"

// Date de naissance (optionnelle : 0/0/0 = non renseignée)
struct Date {
    int day = 0, month = 0, year = 0;
    bool isSet() const { return year != 0; }
};

struct Contact {
    int id = 0;
    std::string firstName;   // obligatoire
    std::string lastName;    // obligatoire
    std::string patronymic;  // facultatif
    std::string address;     // facultatif
    Date birthDate;          // facultatif
    std::string email;       // obligatoire
    std::vector<PhoneNumber> phones; // au moins 1 à la création
};
