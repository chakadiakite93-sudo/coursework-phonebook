#pragma once
#include <optional>
#include <string>
#include "../model/Contact.h"

// Chaque fonction nettoie l'entrée (trim) puis la vérifie avec une regex.
// Retour : la valeur nettoyée/normalisée si valide, std::nullopt sinon.
class Validator {
public:
    static std::optional<std::string> name(const std::string& input);   // nom, prénom, patronyme
    static std::optional<std::string> phone(const std::string& input);  // -> +7XXXXXXXXXX
    static std::optional<std::string> email(const std::string& input);
    static std::optional<Date> birthDate(const std::string& input);     // format JJ.MM.AAAA

    static bool isLeapYear(int year);
    static int daysInMonth(int month, int year);

private:
    static std::string trim(const std::string& s);
};
