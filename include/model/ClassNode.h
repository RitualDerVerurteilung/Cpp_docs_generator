#pragma once
#include "DocumentationNode.h"
#include "FunctionNode.h"
#include <vector>

/// @brief Представляет класс или структуру, найденные в исходном файле.
struct ClassNode : public DocumentationNode {
    std::vector<FunctionNode> methods; ///< Методы класса
};
