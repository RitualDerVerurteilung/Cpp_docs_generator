#pragma once
#include "DocumentationNode.h"

/// @brief Представляет функцию или метод, найденный в исходном файле.
struct FunctionNode : public DocumentationNode {
    std::string returnType; ///< Тип возвращаемого значения
    std::string params;     ///< Список параметров (строка)
};
