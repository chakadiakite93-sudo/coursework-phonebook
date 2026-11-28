#include "Validator.h"
#include <codecvt>
#include <ctime>
#include <locale>
#include <regex>

std::string Validator::trim(const std::string& s) {
    const char* ws = " \t\r\n";
    size_t b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// std::regex ne comprend pas l'UTF-8 : pour accepter le cyrillique on
// convertit en wstring et on utilise std::wregex.
static std::wstring toWide(const std::string& s) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    try { return conv.from_bytes(s); } catch (...) { return L""; }
}

std::optional<std::string> Validator::name(const std::string& input) {
    std::string s = trim(input);
    // Commence par une lettre (latin/cyrillique), puis lettres/chiffres/espace/tiret,
    // et ne finit pas par un tiret (ni par un espace : déjà supprimé par trim).
    static const std::wregex re(
        L"^[A-Za-z\u0410-\u044F\u0401\u0451]"
        L"([A-Za-z0-9\u0410-\u044F\u0401\u0451 \\-]*[A-Za-z0-9\u0410-\u044F\u0401\u0451])?$");
    if (!std::regex_match(toWide(s), re)) return std::nullopt;
    return s;
}

std::optional<std::string> Validator::phone(const std::string& input) {
    std::string s = trim(input);
    // +78121234567 | 88121234567 | +7(812)1234567 | 8(812)1234567
    // +7(812)123-45-67 | 8(812)123-45-67
    static const std::regex re(
        R"(^(\+7|8)(\d{10}|\(\d{3}\)(\d{7}|\d{3}-\d{2}-\d{2}))$)");
    if (!std::regex_match(s, re)) return std::nullopt;

    // Normalisation : on garde uniquement les chiffres, préfixe +7
    std::string digits;
    for (char c : s) if (c >= '0' && c <= '9') digits += c;
    // digits = "7812..." ou "8812..." (11 chiffres) -> on remplace le 1er par 7
    return "+7" + digits.substr(1);
}

std::optional<std::string> Validator::email(const std::string& input) {
    // On supprime TOUS les espaces (y compris autour de @)
    std::string s;
    for (char c : input)
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') s += c;
    static const std::regex re(R"(^[A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*$)");
    if (!std::regex_match(s, re)) return std::nullopt;
    return s;
}

bool Validator::isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int Validator::daysInMonth(int m, int y) {
    static const int d[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    return (m == 2 && isLeapYear(y)) ? 29 : d[m - 1];
}

std::optional<Date> Validator::birthDate(const std::string& input) {
    std::string s = trim(input);
    static const std::regex re(R"(^(\d{1,2})\.(\d{1,2})\.(\d{4})$)");
    std::smatch m;
    if (!std::regex_match(s, m, re)) return std::nullopt;

    Date d{std::stoi(m[1]), std::stoi(m[2]), std::stoi(m[3])};
    if (d.month < 1 || d.month > 12) return std::nullopt;
    if (d.day < 1 || d.day > daysInMonth(d.month, d.year)) return std::nullopt;

    // Doit être strictement inférieure à la date du jour
    std::time_t t = std::time(nullptr);
    std::tm now = *std::localtime(&t);
    int cy = now.tm_year + 1900, cm = now.tm_mon + 1, cd = now.tm_mday;
    bool inPast = (d.year != cy) ? d.year < cy
                : (d.month != cm) ? d.month < cm
                : d.day < cd;
    if (!inPast) return std::nullopt;
    return d;
}
