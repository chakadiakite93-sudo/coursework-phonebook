cmake_minimum_required(VERSION 3.10)
project(phonebook CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------- Partie sans Qt (Tâche 1) ----------
# Tout src/ sauf main.cpp et le dossier src/qt (qui dépend de Qt)
file(GLOB_RECURSE LIB_SOURCES src/*.cpp)
list(FILTER LIB_SOURCES EXCLUDE REGEX ".*/src/main\\.cpp$")
list(FILTER LIB_SOURCES EXCLUDE REGEX ".*/src/qt/.*")
list(FILTER LIB_SOURCES EXCLUDE REGEX ".*/src/apps/.*")
add_library(phonebook_lib ${LIB_SOURCES})

add_executable(phonebook src/main.cpp)
target_link_libraries(phonebook phonebook_lib)

foreach(t test_validator test_storage test_phonebook)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} phonebook_lib)
endforeach()

# ---------- Partie Qt (Tâche 2) : construite seulement si Qt 6 est installé ----------
find_package(Qt6 QUIET COMPONENTS Core Sql Widgets)
if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)

    file(GLOB QT_SOURCES src/qt/*.cpp)
    add_library(phonebook_qt ${QT_SOURCES})
    target_link_libraries(phonebook_qt PUBLIC phonebook_lib Qt6::Core Qt6::Sql Qt6::Widgets)

    foreach(t test_postgres test_factory test_gui test_dialog)
        add_executable(${t} tests/${t}.cpp)
        target_link_libraries(${t} phonebook_qt)
    endforeach()

    # Консольная версия с выбором хранилища через config.ini
    add_executable(phonebook_cfg src/apps/console_cfg_main.cpp)
    target_link_libraries(phonebook_cfg phonebook_qt)

    # Графическая версия (Qt Widgets)
    add_executable(phonebook_gui src/apps/qt_main.cpp)
    target_link_libraries(phonebook_gui phonebook_qt)
else()
    message(STATUS "Qt6 introuvable : seule la version console est construite")
endif()
