#pragma once

/**
 * @brief Точка входа в приложение.
 *
 * Разбирает аргументы командной строки, создаёт цепочку команд
 * и запускает её последовательно.
 */
class Application {
public:
    /**
     * @brief Запустить приложение.
     * @param argc Количество аргументов.
     * @param argv Массив аргументов.
     * @return Код завершения (0 — успех).
     */
    int run(int argc, char* argv[]);

private:
    void printUsage(const char* programName) const;
};
