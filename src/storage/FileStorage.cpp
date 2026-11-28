#include "FileStorage.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {

// ---------- échappement ----------
std::string escape(const std::string& s) {
    std::string r;
    for (char c : s) {
        switch (c) {
            case '\\': r += "\\\\"; break;
            case ';':  r += "\\;";  break;
            case '|':  r += "\\|";  break;
            case ':':  r += "\\:";  break;
            case '\n': r += "\\n";  break;
            case '\r': break;
            default:   r += c;
        }
    }
    return r;
}

// Découpe s selon sep, en ignorant les séparateurs échappés, puis déséchappe.
std::vector<std::string> splitEscaped(const std::string& s, char sep) {
    std::vector<std::string> parts;
    std::string cur;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            cur += (n == 'n') ? '\n' : n;
        } else if (s[i] == sep) {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur += s[i];
        }
    }
    parts.push_back(cur);
    return parts;
}

// Variante qui garde les échappements (pour découper en plusieurs niveaux).
std::vector<std::string> splitRaw(const std::string& s, char sep) {
    std::vector<std::string> parts;
    std::string cur;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            cur += s[i];
            cur += s[++i];
        } else if (s[i] == sep) {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur += s[i];
        }
    }
    parts.push_back(cur);
    return parts;
}

std::string unescape(const std::string& s) {
    auto p = splitEscaped(s, '\0'); // '\0' n'apparaît jamais : un seul morceau
    return p.front();
}

// ---------- types de téléphone ----------
const char* typeToStr(PhoneType t) {
    switch (t) {
        case PhoneType::Work:    return "work";
        case PhoneType::Home:    return "home";
        case PhoneType::Service: return "service";
    }
    return "work";
}

PhoneType strToType(const std::string& s) {
    if (s == "home")    return PhoneType::Home;
    if (s == "service") return PhoneType::Service;
    return PhoneType::Work;
}

// ---------- date ----------
std::string dateToStr(const Date& d) {
    if (!d.isSet()) return "";
    std::ostringstream o;
    o << std::setfill('0') << std::setw(2) << d.day << '.'
      << std::setw(2) << d.month << '.' << d.year;
    return o.str();
}

Date strToDate(const std::string& s) {
    Date d;
    if (s.empty()) return d;
    char dot1, dot2;
    std::istringstream in(s);
    in >> d.day >> dot1 >> d.month >> dot2 >> d.year;
    return d;
}

// ---------- contact <-> ligne ----------
std::string toLine(const Contact& c) {
    std::string phones;
    for (size_t i = 0; i < c.phones.size(); ++i) {
        if (i) phones += '|';
        phones += typeToStr(c.phones[i].type);
        phones += ':';
        phones += escape(c.phones[i].number);
    }
    return std::to_string(c.id) + ';' + escape(c.firstName) + ';' +
           escape(c.lastName) + ';' + escape(c.patronymic) + ';' +
           escape(c.address) + ';' + dateToStr(c.birthDate) + ';' +
           escape(c.email) + ';' + phones;
}

bool fromLine(const std::string& line, Contact& c) {
    auto f = splitRaw(line, ';');
    if (f.size() != 8) return false;
    try { c.id = std::stoi(f[0]); } catch (...) { return false; }
    c.firstName  = unescape(f[1]);
    c.lastName   = unescape(f[2]);
    c.patronymic = unescape(f[3]);
    c.address    = unescape(f[4]);
    c.birthDate  = strToDate(f[5]);
    c.email      = unescape(f[6]);
    c.phones.clear();
    if (!f[7].empty()) {
        for (const auto& p : splitRaw(f[7], '|')) {
            auto kv = splitRaw(p, ':');
            if (kv.size() != 2) continue;
            c.phones.push_back({strToType(kv[0]), unescape(kv[1])});
        }
    }
    return true;
}

} // namespace

// ---------- FileStorage ----------
FileStorage::FileStorage(const std::string& path) : path_(path) { load(); }

void FileStorage::load() {
    contacts_.clear();
    nextId_ = 1;
    std::ifstream in(path_);
    if (!in) return; // fichier absent : annuaire vide
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        Contact c;
        if (fromLine(line, c)) {
            contacts_.push_back(c);
            nextId_ = std::max(nextId_, c.id + 1);
        }
    }
}

void FileStorage::save() {
    std::ofstream out(path_, std::ios::trunc);
    for (const auto& c : contacts_) out << toLine(c) << '\n';
}

std::vector<Contact> FileStorage::getAll() { return contacts_; }

int FileStorage::add(const Contact& c) {
    Contact copy = c;
    copy.id = nextId_++;
    contacts_.push_back(copy);
    save();
    return copy.id;
}

bool FileStorage::update(const Contact& c) {
    auto it = std::find_if(contacts_.begin(), contacts_.end(),
                           [&](const Contact& x) { return x.id == c.id; });
    if (it == contacts_.end()) return false;
    *it = c;
    save();
    return true;
}

bool FileStorage::remove(int id) {
    auto it = std::remove_if(contacts_.begin(), contacts_.end(),
                             [&](const Contact& x) { return x.id == id; });
    if (it == contacts_.end()) return false;
    contacts_.erase(it, contacts_.end());
    save();
    return true;
}
