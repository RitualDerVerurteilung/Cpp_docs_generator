cmake_minimum_required(VERSION 3.15)
project(DocGenerator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─────────────────────────────────────────────────────────────────────────────
# Основная библиотека (все исходники кроме main.cpp)
# ─────────────────────────────────────────────────────────────────────────────
include_directories(include)

file(GLOB_RECURSE LIB_SOURCES "src/*.cpp")
list(REMOVE_ITEM LIB_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

add_library(docgen_lib STATIC ${LIB_SOURCES})
target_include_directories(docgen_lib PUBLIC include)

# Основной исполняемый файл
add_executable(doc_generator src/main.cpp)
target_link_libraries(doc_generator PRIVATE docgen_lib)

if(MSVC)
    target_compile_options(doc_generator PRIVATE /W4)
    target_compile_options(docgen_lib    PRIVATE /W4)
else()
    target_compile_options(doc_generator PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(docgen_lib    PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Подключение внешней библиотеки Catch2 v3 через FetchContent
# ─────────────────────────────────────────────────────────────────────────────
include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.5.3
)
FetchContent_MakeAvailable(Catch2)

# Добавляем модули Catch2 в путь поиска cmake (для include(Catch))
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

enable_testing()

# ─────────────────────────────────────────────────────────────────────────────
# Вспомогательная функция для создания unit-теста (отдельная мини-программа)
# ─────────────────────────────────────────────────────────────────────────────
function(add_unit_test TEST_NAME SOURCE_FILE)
    add_executable(${TEST_NAME} ${SOURCE_FILE})
    target_include_directories(${TEST_NAME} PRIVATE
        include
        tests/helpers
    )
    target_link_libraries(${TEST_NAME} PRIVATE docgen_lib Catch2::Catch2WithMain)
    set_target_properties(${TEST_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
    )
    catch_discover_tests(${TEST_NAME})
endfunction()

# ─────────────────────────────────────────────────────────────────────────────
# Unit-тесты — каждый в отдельной мини-программе
# ─────────────────────────────────────────────────────────────────────────────
add_unit_test(test_DoxygenStrategy      tests/unit/test_DoxygenStrategy.cpp)
add_unit_test(test_TripleSlashStrategy  tests/unit/test_TripleSlashStrategy.cpp)
add_unit_test(test_ProjectModel         tests/unit/test_ProjectModel.cpp)
add_unit_test(test_CoverageCalculator   tests/unit/test_CoverageCalculator.cpp)
add_unit_test(test_ParserFactory        tests/unit/test_ParserFactory.cpp)
add_unit_test(test_CppFileParser        tests/unit/test_CppFileParser.cpp)
add_unit_test(test_ScanCommand          tests/unit/test_ScanCommand.cpp)
add_unit_test(test_HtmlGenerator        tests/unit/test_HtmlGenerator.cpp)

# ─────────────────────────────────────────────────────────────────────────────
# Тестовые сценарии — каждый в отдельной мини-программе
# ─────────────────────────────────────────────────────────────────────────────
function(add_scenario SCENARIO_NAME SOURCE_FILE)
    add_executable(${SCENARIO_NAME} ${SOURCE_FILE})
    target_include_directories(${SCENARIO_NAME} PRIVATE
        include
        tests/helpers
    )
    target_link_libraries(${SCENARIO_NAME} PRIVATE docgen_lib Catch2::Catch2WithMain)
    set_target_properties(${SCENARIO_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests/scenarios"
    )
    catch_discover_tests(${SCENARIO_NAME})
endfunction()

add_scenario(scenario1_full_pipeline        tests/scenarios/scenario1_full_pipeline.cpp)
add_scenario(scenario2_strategy_switch      tests/scenarios/scenario2_strategy_switch.cpp)
add_scenario(scenario3_coverage_metric      tests/scenarios/scenario3_coverage_metric.cpp)
add_scenario(scenario4_factory_extensibility tests/scenarios/scenario4_factory_extensibility.cpp)
