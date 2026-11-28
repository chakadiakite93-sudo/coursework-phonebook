// Test de createStorage : choix du stockage par fichier de configuration.
// Utilise la base "phonebook_test" pour la partie PostgreSQL.
#include <cstdio>
#include <fstream>
#include <iostream>
#include <QCoreApplication>
#include "../src/qt/PostgresStorage.h"
#include "../src/qt/StorageFactory.h"
#include "../src/storage/FileStorage.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { std::cout << "FAIL: " #cond "\n"; ++fails; } } while (0)

static void writeFile(const std::string& path, const std::string& text) {
    std::ofstream(path) << text;
}

static Contact sample(const char* first) {
    Contact c;
    c.firstName = first; c.lastName = "Test"; c.email = "t@t.fr";
    c.phones = {{PhoneType::Work, "+78120000000"}};
    return c;
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    try {
        // 1) type = file
        std::remove("/tmp/factory_contacts.csv");
        writeFile("/tmp/factory_file.ini",
                  "[storage]\ntype = file\n[file]\npath = /tmp/factory_contacts.csv\n");
        {
            auto s = createStorage("/tmp/factory_file.ini");
            CHECK(dynamic_cast<FileStorage*>(s.get()) != nullptr);
            s->add(sample("Fichier"));
        }
        CHECK(FileStorage("/tmp/factory_contacts.csv").getAll().size() == 1);

        // 2) type = postgres
        writeFile("/tmp/factory_pg.ini",
                  "[storage]\ntype = postgres\n[postgres]\ndatabase = phonebook_test\n");
        {
            auto s = createStorage("/tmp/factory_pg.ini");
            CHECK(dynamic_cast<PostgresStorage*>(s.get()) != nullptr);
            for (const auto& c : s->getAll()) s->remove(c.id);
            s->add(sample("Postgres"));
            CHECK(s->getAll().size() == 1);
        }

        // 3) fichier de configuration absent -> stockage fichier par défaut
        {
            auto s = createStorage("/tmp/n_existe_pas.ini");
            CHECK(dynamic_cast<FileStorage*>(s.get()) != nullptr);
        }

        // 4) type inconnu -> exception
        writeFile("/tmp/factory_bad.ini", "[storage]\ntype = mongo\n");
        bool thrown = false;
        try { createStorage("/tmp/factory_bad.ini"); } catch (const std::exception&) { thrown = true; }
        CHECK(thrown);

        // 5) mauvais mot de passe PostgreSQL -> exception
        writeFile("/tmp/factory_badpw.ini",
                  "[storage]\ntype = postgres\n[postgres]\ndatabase = phonebook_test\npassword = faux\n");
        thrown = false;
        try { createStorage("/tmp/factory_badpw.ini"); } catch (const std::exception&) { thrown = true; }
        CHECK(thrown);
    } catch (const std::exception& e) {
        std::cout << "EXCEPTION: " << e.what() << "\n";
        return 2;
    }
    std::cout << (fails ? "Des tests ont échoué\n" : "Tous les tests passent\n");
    return fails;
}
