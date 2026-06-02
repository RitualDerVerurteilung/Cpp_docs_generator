#pragma once
#include <string>

/**
 * @brief Простой статический логгер.
 *
 * Выводит сообщения в stdout/stderr с префиксами [INFO] и [ERROR].
 */
class Logger {
public:
    static void info(const std::string& msg);
    static void error(const std::string& msg);
};
