#pragma once
#include "ICommentStrategy.h"

/**
 * @brief Стратегия разбора комментариев в стиле Doxygen / Javadoc.
 *
 * Обрабатывает блоки вида:
 *   (двойная звёздочка) brief line
 *    details...
 * Также распознаёт теги \@brief, \@details, \@param, \@return.
 */
class DoxygenStrategy : public ICommentStrategy {
public:
    ParsedComment extract(const std::string& rawText) const override;
};
