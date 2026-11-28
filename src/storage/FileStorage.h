#pragma once
#include <string>
#include "IStorage.h"

// Stockage dans un fichier texte CSV (séparateur ';', une ligne = un contact).
// Format d'une ligne :
//   id;prenom;nom;patronyme;adresse;JJ.MM.AAAA;email;work:+7...|home:+7...
// Les caractères spéciaux (\ ; | : et fin de ligne) sont échappés avec '\'.
class FileStorage : public IStorage {
public:
    explicit FileStorage(const std::string& path);

    std::vector<Contact> getAll() override;
    int  add(const Contact& c) override;
    bool update(const Contact& c) override;
    bool remove(int id) override;

private:
    void load();   // lit le fichier (s'il existe)
    void save();   // réécrit tout le fichier

    std::string path_;
    std::vector<Contact> contacts_;
    int nextId_ = 1;
};
