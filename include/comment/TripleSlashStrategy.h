#pragma once
#include "ICommentStrategy.h"

/**
 * @brief Стратегия разбора комментариев в стиле triple-slash (///).
 *
 * Каждая строка /// накапливается последовательно.
 * Первая строка становится brief, остальные — details.
 */
class TripleSlashStrategy : public ICommentStrategy {
public:
    ParsedComment extract(const std::string& rawText) const override;
};
