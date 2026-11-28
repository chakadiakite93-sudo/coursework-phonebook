#pragma once
#include <memory>
#include <QString>
#include "../storage/IStorage.h"

// Crée le stockage choisi dans le fichier de configuration (format INI) :
//
//   [storage]
//   type = file            ; "file" ou "postgres"
//   [file]
//   path = contacts.csv
//   [postgres]
//   host = localhost
//   port = 5432
//   database = phonebook
//   user = phonebook
//   password = phonebook
//
// Si le fichier de configuration n'existe pas : stockage "file" par défaut.
// Type inconnu ou connexion impossible : lève std::runtime_error.
std::unique_ptr<IStorage> createStorage(const QString& configPath);
