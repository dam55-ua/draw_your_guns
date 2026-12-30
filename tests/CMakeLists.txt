# Tests del proyecto. Se incluye desde el CMakeLists.txt raíz (que llama a
# enable_testing()) solo si BUILD_TESTING está activado.

# Los ejecutables se dejan junto al del juego y no en build/tests: los tests
# que cargan assets los buscan en la carpeta de su ejecutable (ResourceManager)
# y la CI de Windows copia ahí las DLL de Mesa.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# Boost.Test como librería enlazada (no la versión header-only). CONFIG usa el
# BoostConfig.cmake que trae Boost.
find_package(Boost 1.71 REQUIRED CONFIG COMPONENTS unit_test_framework)

# Prueba RoundTracker y MapEventManager. Son header-only y solo usan la
# STL, así que el test no enlaza con libCore ni con raylib.
add_executable(round_events_test round_events_test.cpp)
target_include_directories(round_events_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src/core
)
target_link_libraries(round_events_test PRIVATE Boost::unit_test_framework)
dyg_set_warnings(round_events_test)

add_test(NAME round_events COMMAND round_events_test)

# Prueba DeathSequence (muertes normales y ahogamientos). Solo necesita
# DeathSequence.cpp; raylib llega a través de libCore.
add_executable(death_sequence_test
    death_sequence_test.cpp
    ${PROJECT_SOURCE_DIR}/src/core/DeathSequence.cpp
)
target_include_directories(death_sequence_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src/core
    ${PROJECT_SOURCE_DIR}/src/entities
)
target_link_libraries(death_sequence_test PRIVATE
    libCore
    Boost::unit_test_framework
)
dyg_set_warnings(death_sequence_test)

add_test(NAME death_sequence COMMAND death_sequence_test)

# Prueba CreditWallet (créditos por equipo, issue #94). Es header-only y
# solo usa la STL, así que no enlaza con libCore ni con raylib.
add_executable(credit_wallet_test credit_wallet_test.cpp)
target_include_directories(credit_wallet_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src/core
)
target_link_libraries(credit_wallet_test PRIVATE Boost::unit_test_framework)
dyg_set_warnings(credit_wallet_test)

add_test(NAME credit_wallet COMMAND credit_wallet_test)

# Los tres eventos usan MainGameState. Compilamos sus dependencias una
# sola vez para los tests, sin el main del juego.
set(EVENT_TEST_SOURCES ${GAME_SOURCES})
list(REMOVE_ITEM EVENT_TEST_SOURCES src/main.cpp)
# GAME_SOURCES tiene rutas relativas a la raíz del proyecto.
list(TRANSFORM EVENT_TEST_SOURCES PREPEND ${PROJECT_SOURCE_DIR}/)
add_library(event_test_support STATIC ${EVENT_TEST_SOURCES})
target_include_directories(event_test_support PUBLIC
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/entities
    ${PROJECT_SOURCE_DIR}/src/map
)
target_link_libraries(event_test_support PUBLIC libCore)
dyg_set_warnings(event_test_support)

foreach(test IN ITEMS inventory projectile)
    add_executable(${test}_test ${test}_test.cpp)
    target_link_libraries(${test}_test PRIVATE
        event_test_support
        Boost::unit_test_framework
    )
    dyg_set_warnings(${test}_test)
    add_test(NAME ${test} COMMAND ${test}_test)
endforeach()

# Tests pendientes de migrar a Boost.Test.
foreach(test IN ITEMS airstrike_event ufo_event water_rise_event player_terrain_collision
                      map_destruction)
    add_executable(${test}_test ${test}_test.cpp)
    target_link_libraries(${test}_test PRIVATE event_test_support)
    dyg_set_warnings(${test}_test)

    # Estos tests usan assert(), que no hace nada si NDEBUG está definido, y
    # Release lo define. Se quita solo para estos targets para que comprueben
    # de verdad en cualquier configuración (Debug, Release, RelWithDebInfo...).
    if(MSVC)
        target_compile_options(${test}_test PRIVATE /UNDEBUG)
    else()
        target_compile_options(${test}_test PRIVATE -UNDEBUG)
    endif()

    add_test(NAME ${test} COMMAND ${test}_test)
endforeach()
