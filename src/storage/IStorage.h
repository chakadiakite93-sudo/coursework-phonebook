#pragma once
#include <vector>
#include "../model/Contact.h"

// Interface de stockage : PhoneBook ne connaît QUE cette interface.
// FileStorage (Tâche 1) et PostgresStorage (Tâche 2) l'implémentent.
class IStorage {
public:
    virtual ~IStorage() = default;

    virtual std::vector<Contact> getAll() = 0;
    virtual int  add(const Contact& c) = 0;     // renvoie l'id attribué
    virtual bool update(const Contact& c) = 0;  // false si id introuvable
    virtual bool remove(int id) = 0;            // false si id introuvable
};
