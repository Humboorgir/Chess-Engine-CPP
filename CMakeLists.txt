cmake_minimum_required(VERSION 3.16)
project(ChessBoard VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

include(FetchContent)
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.2
)
FetchContent_MakeAvailable(SFML)

add_executable(chess_board
    src/main.cpp
    src/Board.cpp
    src/Engine.cpp
)

target_include_directories(chess_board PRIVATE src)
target_link_libraries(chess_board PRIVATE sfml-graphics sfml-window sfml-system)

if(BUILD_TESTING)
    add_executable(chess_board_tests
        tests/BoardCastlingTests.cpp
        src/Board.cpp
        src/Engine.cpp
    )
    target_include_directories(chess_board_tests PRIVATE src)
    target_link_libraries(chess_board_tests PRIVATE sfml-graphics sfml-window sfml-system)
    add_test(NAME chess_board_tests COMMAND chess_board_tests)

    add_executable(chess_board_history_tests
        tests/BoardHistoryTests.cpp
        src/Board.cpp
        src/Engine.cpp
    )
    target_include_directories(chess_board_history_tests PRIVATE src)
    target_link_libraries(chess_board_history_tests PRIVATE sfml-graphics sfml-window sfml-system)
    add_test(NAME chess_board_history_tests COMMAND chess_board_history_tests)

    add_executable(chess_board_engine_tests
        tests/EngineSearchTests.cpp
        src/Board.cpp
        src/Engine.cpp
    )
    target_include_directories(chess_board_engine_tests PRIVATE src)
    target_link_libraries(chess_board_engine_tests PRIVATE sfml-graphics sfml-window sfml-system)
    add_test(NAME chess_board_engine_tests COMMAND chess_board_engine_tests)
endif()

if(WIN32)
    foreach(sfml_target sfml-system sfml-window sfml-graphics)
        add_custom_command(TARGET chess_board POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:${sfml_target}>
                $<TARGET_FILE_DIR:chess_board>
        )
    endforeach()
endif()
