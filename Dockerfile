# =============================================================================
# Стадия 1 — builder
# =============================================================================
FROM debian:bookworm-slim AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        git \
        ca-certificates \
        binutils \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .

# Сборка в Release — включает -O2, что уменьшает размер и ускоряет работу
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel "$(nproc)"

# Удаляем отладочные символы — бинари становятся в 3–5 раз меньше
RUN strip build/doc_generator \
    && strip build/tests/test_* \
    && strip build/tests/scenarios/*

# Тесты запускаются здесь: если падают — образ не создаётся
RUN cd build && ctest --output-on-failure

# =============================================================================
# Стадия 2 — runtime
# =============================================================================
FROM debian:bookworm-slim AS runtime

ENV DEBIAN_FRONTEND=noninteractive

# Только то, что нужно для запуска C++ бинаря
RUN apt-get update && apt-get install -y --no-install-recommends \
        libstdc++6 \
        libgcc-s1 \
    && rm -rf /var/lib/apt/lists/*

# Основной бинарь
COPY --from=builder /src/build/doc_generator /usr/local/bin/doc_generator

# Тестовые программы
COPY --from=builder /src/build/tests/test_DoxygenStrategy      /opt/tests/
COPY --from=builder /src/build/tests/test_TripleSlashStrategy   /opt/tests/
COPY --from=builder /src/build/tests/test_ProjectModel          /opt/tests/
COPY --from=builder /src/build/tests/test_CoverageCalculator    /opt/tests/
COPY --from=builder /src/build/tests/test_ParserFactory         /opt/tests/
COPY --from=builder /src/build/tests/test_CppFileParser         /opt/tests/
COPY --from=builder /src/build/tests/test_ScanCommand           /opt/tests/
COPY --from=builder /src/build/tests/test_HtmlGenerator         /opt/tests/
COPY --from=builder /src/build/tests/scenarios/scenario1_full_pipeline          /opt/tests/scenarios/
COPY --from=builder /src/build/tests/scenarios/scenario2_strategy_switch        /opt/tests/scenarios/
COPY --from=builder /src/build/tests/scenarios/scenario3_coverage_metric        /opt/tests/scenarios/
COPY --from=builder /src/build/tests/scenarios/scenario4_factory_extensibility  /opt/tests/scenarios/

# =============================================================================
# Entrypoint-скрипт: перехватывает специальные команды, иначе — doc_generator
#
#   docker run doc_generator                    → справка
#   docker run doc_generator test               → все тесты Catch2
#   docker run doc_generator test test_DoxygenStrategy → один тест
#   docker run doc_generator /src /out          → генерация документации
#   docker run doc_generator /src /out --strategy triple
#   docker run --rm ^ -v "path:/project:ro" ^ -v "out:/output" ^ doc_generator /project /output → ввод аргументов на виндовс
# =============================================================================
RUN cat > /usr/local/bin/entrypoint.sh << 'SCRIPT'
#!/bin/sh
set -e

# ── Без аргументов — справка ──────────────────────────────────────────────────
if [ $# -eq 0 ]; then
    exec doc_generator --help
fi

# ── Команда `test` — запуск тестов Catch2 ────────────────────────────────────
if [ "$1" = "test" ]; then
    shift

    # Если указано имя конкретного теста — запускаем только его
    if [ $# -ge 1 ]; then
        name="$1"; shift
        # Ищем бинарь сначала в unit-тестах, потом в сценариях
        for dir in /opt/tests /opt/tests/scenarios; do
            bin="$dir/$name"
            if [ -x "$bin" ]; then
                echo "Running: $name $*"
                exec "$bin" "$@"
            fi
        done
        echo "Test not found: $name"
        echo "Available tests:"
        ls /opt/tests/ /opt/tests/scenarios/
        exit 1
    fi

    # Все тесты
    echo "════════════════════════════════════════════"
    echo "  DocGenerator — Catch2 tests"
    echo "════════════════════════════════════════════"
    PASS=0; FAIL=0
    run() {
        printf "  %-45s" "$1"
        if "$2" --reporter compact > /tmp/test_out 2>&1; then
            echo "OK"
            PASS=$((PASS+1))
        else
            echo "FAILED"
            cat /tmp/test_out
            FAIL=$((FAIL+1))
        fi
    }
    echo "── Unit-тесты ──────────────────────────────"
    run test_DoxygenStrategy     /opt/tests/test_DoxygenStrategy
    run test_TripleSlashStrategy /opt/tests/test_TripleSlashStrategy
    run test_ProjectModel        /opt/tests/test_ProjectModel
    run test_CoverageCalculator  /opt/tests/test_CoverageCalculator
    run test_ParserFactory       /opt/tests/test_ParserFactory
    run test_CppFileParser       /opt/tests/test_CppFileParser
    run test_ScanCommand         /opt/tests/test_ScanCommand
    run test_HtmlGenerator       /opt/tests/test_HtmlGenerator
    echo "── Сценарии ────────────────────────────────"
    run scenario1_full_pipeline         /opt/tests/scenarios/scenario1_full_pipeline
    run scenario2_strategy_switch       /opt/tests/scenarios/scenario2_strategy_switch
    run scenario3_coverage_metric       /opt/tests/scenarios/scenario3_coverage_metric
    run scenario4_factory_extensibility /opt/tests/scenarios/scenario4_factory_extensibility
    echo "════════════════════════════════════════════"
    echo "  Passed: $PASS   Failed: $FAIL"
    echo "════════════════════════════════════════════"
    [ "$FAIL" -eq 0 ]
fi

# ── Всё остальное — передаём в doc_generator ─────────────────────────────────
exec doc_generator "$@"
SCRIPT
RUN chmod +x /usr/local/bin/entrypoint.sh

WORKDIR /workspace

ENTRYPOINT ["entrypoint.sh"]
CMD []
