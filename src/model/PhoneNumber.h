#pragma once
#include <string>

// Type d'un numéro de téléphone
enum class PhoneType { Work, Home, Service };

// Un numéro = un type + une valeur normalisée (ex: +78121234567)
struct PhoneNumber {
    PhoneType type;
    std::string number;
};
