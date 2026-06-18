/**
 * Мини-программа: unit-тесты для ProjectModel
 *
 * Тестирует добавление файлов, очистку и хранение вложенных сущностей.
 */
#include <catch2/catch_test_macros.hpp>
#include "TestHelper.h"
#include "model/ProjectModel.h"

using namespace TestHelper;

// ─────────────────────────────────────────────────────────────────────────────
// Тест 1: Начальное состояние новой модели
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ProjectModel: начальное состояние", "[model]") {
    ProjectModel m;

    SECTION("новая модель не содержит файлов") {
        REQUIRE(m.files.empty());
    }

    SECTION("размер вектора файлов равен нулю") {
        REQUIRE(m.files.size() == 0);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 2: Метод addFile — добавление файловых узлов
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ProjectModel::addFile — добавление файлов", "[model]") {
    ProjectModel m;

    SECTION("добавление одного файла увеличивает размер до 1") {
        m.addFile(makeFileNode("foo.h"));
        REQUIRE(m.files.size() == 1);
    }

    SECTION("добавление трёх файлов даёт размер 3") {
        m.addFile(makeFileNode("a.h"));
        m.addFile(makeFileNode("b.cpp"));
        m.addFile(makeFileNode("c.hpp"));
        REQUIRE(m.files.size() == 3);
    }

    SECTION("имя добавленного файла сохраняется корректно") {
        m.addFile(makeFileNode("my_class.h"));
        REQUIRE(m.files[0].name == "my_class.h");
    }

    SECTION("все поля FileNode сохраняются без изменений") {
        FileNode f = makeFileNode("test.h", true, "Brief описание");
        m.addFile(f);
        REQUIRE(m.files[0].documented == true);
        REQUIRE(m.files[0].brief == "Brief описание");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 3: Метод clear — очистка модели
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ProjectModel::clear — очистка модели", "[model]") {
    ProjectModel m;

    SECTION("clear на пустой модели не вызывает исключений") {
        REQUIRE_NOTHROW(m.clear());
        REQUIRE(m.files.empty());
    }

    SECTION("clear удаляет все добавленные файлы") {
        m.addFile(makeFileNode("a.h"));
        m.addFile(makeFileNode("b.h"));
        m.clear();
        REQUIRE(m.files.empty());
    }

    SECTION("после clear можно снова добавлять файлы") {
        m.addFile(makeFileNode("old.h"));
        m.clear();
        m.addFile(makeFileNode("new.h"));
        REQUIRE(m.files.size() == 1);
        REQUIRE(m.files[0].name == "new.h");
    }

    SECTION("повторный clear не нарушает работу модели") {
        m.addFile(makeFileNode("x.h"));
        m.clear();
        m.clear();
        REQUIRE(m.files.empty());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Тест 4: Хранение классов, функций и методов внутри файловых узлов
// ─────────────────────────────────────────────────────────────────────────────
TEST_CASE("ProjectModel: хранение вложенных сущностей", "[model]") {
    ProjectModel m;

    SECTION("классы внутри FileNode сохраняются корректно") {
        FileNode f = makeFileNode("a.h");
        f.classes.push_back(makeClass("MyClass"));
        m.addFile(f);
        REQUIRE(m.files[0].classes.size() == 1);
        REQUIRE(m.files[0].classes[0].name == "MyClass");
    }

    SECTION("функции внутри FileNode сохраняются корректно") {
        FileNode f = makeFileNode("a.h");
        f.functions.push_back(makeFunc("myFunc"));
        m.addFile(f);
        REQUIRE(m.files[0].functions.size() == 1);
        REQUIRE(m.files[0].functions[0].name == "myFunc");
    }

    SECTION("методы класса сохраняются и доступны через иерархию") {
        FileNode f = makeFileNode("a.h");
        ClassNode cls = makeClass("Foo");
        cls.methods.push_back(makeFunc("bar"));
        f.classes.push_back(cls);
        m.addFile(f);
        REQUIRE(m.files[0].classes[0].methods[0].name == "bar");
    }

    SECTION("несколько файлов хранятся независимо друг от друга") {
        FileNode f1 = makeFileNode("a.h");
        f1.classes.push_back(makeClass("A"));
        FileNode f2 = makeFileNode("b.h");
        f2.classes.push_back(makeClass("B"));
        m.addFile(f1);
        m.addFile(f2);
        REQUIRE(m.files[0].classes[0].name == "A");
        REQUIRE(m.files[1].classes[0].name == "B");
    }
}
