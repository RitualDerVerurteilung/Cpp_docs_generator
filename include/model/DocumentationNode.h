#pragma once
#include <string>

/// @brief Базовая структура для любого документируемого элемента кода.
struct DocumentationNode {
    std::string name;       ///< Имя элемента
    std::string brief;      ///< Краткое описание из комментария
    std::string details;    ///< Подробное описание
    bool documented = false;///< Имеет ли элемент документирующий комментарий
};
