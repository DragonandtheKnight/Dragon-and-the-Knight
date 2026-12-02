
cmake_minimum_required(VERSION 3.24)

project(DragonAndTheKnight LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_COVERAGE "Instrument the build for gcov/lcov reports" OFF)
option(ENABLE_SANITIZERS
    "Instrument the build with AddressSanitizer (and LeakSanitizer on Linux)"
    OFF)
if(ENABLE_COVERAGE AND ENABLE_SANITIZERS)
    message(FATAL_ERROR
        "ENABLE_COVERAGE and ENABLE_SANITIZERS cannot be enabled together")
endif()

if(ENABLE_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "ENABLE_SANITIZERS needs GCC or Clang")
    endif()
    set(SANITIZER_FLAGS -fsanitize=address)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        list(APPEND SANITIZER_FLAGS -fsanitize=leak)
    else()
        message(STATUS
            "LeakSanitizer is not supported on ${CMAKE_SYSTEM_NAME}; "
            "enabling AddressSanitizer only")
    endif()
    add_compile_options(
        ${SANITIZER_FLAGS} -g -O0 -fno-inline -fno-omit-frame-pointer)
    add_link_options(${SANITIZER_FLAGS})
endif()

set(FTXUI_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(FTXUI_QUIET ON CACHE BOOL "" FORCE)
add_subdirectory(lib/ftxui EXCLUDE_FROM_ALL)

# Applied after FTXUI so the third-party library is not instrumented.
if(ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "ENABLE_COVERAGE needs GCC or Clang")
    endif()
    add_compile_options(--coverage -O0)
    add_link_options(--coverage)
endif()

# Core game and enemy implementations
add_library(dragon_knight_game STATIC)
target_sources(dragon_knight_game
    PRIVATE
        src/game/game_state_machine.cc
        src/game/rng.cc
        src/enemy/enemy.cc
        src/enemy/goblin.cc
        src/enemy/slime.cc
        src/enemy/shaman.cc
        src/enemy/giant.cc
        src/enemy/dragon.cc
        src/enemy/empty_enemy.cc
    PUBLIC
    FILE_SET HEADERS
    BASE_DIRS src
    FILES
        src/game/difficulty.h
        src/game/game_state_machine.h
        src/game/rng.h
        src/enemy/enemy.h
        src/enemy/enemy_skill.h
        src/enemy/enemy_type.h
        src/enemy/goblin.h
        src/enemy/slime.h
        src/enemy/shaman.h
        src/enemy/giant.h
        src/enemy/dragon.h
        src/enemy/empty_enemy.h
)

# Card library
add_library(card
    src/card/card.cc
    src/card/card.h
    src/card/card_rarity.h
    src/card/card_type.h
    src/card/card_effect.h
    src/card/effect_context.h
    src/card/target_type.h
)
target_include_directories(card PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

# Deck library
add_library(deck
    src/card/deck.cc
    src/card/deck.h
)
target_link_libraries(deck PUBLIC card dragon_knight_game)

# Player library
add_library(player STATIC src/player/player.cc)
target_sources(player
    PUBLIC
    FILE_SET HEADERS
    BASE_DIRS src
    FILES
        src/player/player.h
)
target_link_libraries(player PUBLIC deck)

# Concrete effects use both Player and Enemy. Keep Card available to Deck
# without linking the Card library back to Player.
add_library(card_effects STATIC
    src/card/block_effect.cc
    src/card/card_factory.cc
    src/card/damage_effect.cc
    src/card/effect_targets.cc
    src/card/heal_effect.cc
)
target_link_libraries(card_effects PUBLIC player PRIVATE combat)

# Level and map library
add_library(level_map STATIC
    src/level/level.cc
    src/level/level.h
    src/level/level_type.h

    src/level/shop.cc
    src/level/shop.h
    src/level/rest.cc
    src/level/rest.h
    src/level/event.cc
    src/level/event.h
    src/level/entertainment.cc
    src/level/entertainment.h

    src/level/combat_level.cc
    src/level/combat_level.h

    src/map/encounter_generator.cc
    src/map/encounter_generator.h
    src/map/floor_map.cc
    src/map/floor_map.h
)
target_include_directories(level_map PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(level_map PUBLIC player dragon_knight_game)

# Buff library
add_library(buff STATIC
    src/combat/buff.cc
    src/combat/buff.h
)
target_include_directories(buff PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(buff PUBLIC card)

# Battle library
add_library(combat STATIC
    src/combat/combat.cc
    src/combat/combat.h
    src/combat/enemy_skill_cards.cc
    src/combat/enemy_skill_cards.h

    src/combat/skill_cards/damage_player_effect.cc
    src/combat/skill_cards/damage_player_effect.h

    src/combat/skill_cards/heal_target_effect.cc
    src/combat/skill_cards/heal_target_effect.h

    src/combat/skill_cards/shield_target_effect.cc
    src/combat/skill_cards/shield_target_effect.h

    src/combat/skill_cards/heal_enemies_effect.cc
    src/combat/skill_cards/heal_enemies_effect.h

    src/combat/skill_cards/shield_max_hp_enemy_effect.cc
    src/combat/skill_cards/shield_max_hp_enemy_effect.h
)
target_include_directories(combat PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(combat PUBLIC player buff)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(combat PRIVATE -Wswitch)
endif()

# One run: the knight, the floors and what happens on them
add_library(dragon_knight_run STATIC)
target_sources(dragon_knight_run
    PRIVATE
        src/game/card_sampling.cc
        src/game/game.cc
    PUBLIC
    FILE_SET HEADERS
    BASE_DIRS src
    FILES
        src/game/card_sampling.h
        src/game/game.h
        src/game/loot_offer.h
)
target_link_libraries(dragon_knight_run
    PUBLIC
        combat
        level_map
        dragon_knight_game
    PRIVATE
        card_effects
)

# UI library
# Verifying the header set compiles every header on its own.
add_library(dragon_knight_ui STATIC)
target_sources(dragon_knight_ui
    PRIVATE
        src/ui/app.cc
        src/ui/battle_screen.cc
        src/ui/combat_log_view.cc
        src/ui/exchange_card_screen.cc
        src/ui/floor_transition_screen.cc
        src/ui/game_over_screen.cc
        src/ui/inventory_screen.cc
        src/ui/load_game_screen.cc
        src/ui/loot_screen.cc
        src/ui/main_menu_screen.cc
        src/ui/map_lines.cc
        src/ui/map_screen.cc
        src/ui/new_game_screen.cc
        src/ui/node_event_screen.cc
        src/ui/settings_screen.cc
        src/ui/shop_screen.cc
        src/ui/widgets.cc
    PUBLIC
    FILE_SET HEADERS
    BASE_DIRS src
    FILES
        src/ui/app.h
        src/ui/battle_screen.h
        src/ui/combat_log_view.h
        src/ui/exchange_card_screen.h
        src/ui/game_over_screen.h
        src/ui/map_lines.h
        src/ui/node_event_screen.h
        src/ui/floor_transition_screen.h
        src/ui/load_game_screen.h
        src/ui/new_game_screen.h
        src/ui/inventory_screen.h
        src/ui/loot_screen.h
        src/ui/main_menu_screen.h
        src/ui/map_screen.h
        src/ui/settings_screen.h
        src/ui/shop_screen.h
        src/ui/widgets.h
)
target_link_libraries(dragon_knight_ui PUBLIC
    dragon_knight_run
    dragon_knight_game
    level_map
    ftxui::component
    ftxui::dom
    ftxui::screen
)
set_target_properties(dragon_knight_ui PROPERTIES
    VERIFY_INTERFACE_HEADER_SETS ON
)
add_custom_target(check_ui_headers ALL)
add_dependencies(check_ui_headers
    dragon_knight_ui_verify_interface_header_sets
)

# ============================================================
# Testing
# ============================================================

# The game
add_executable(dragon_and_the_knight src/main.cc)
target_link_libraries(dragon_and_the_knight PRIVATE dragon_knight_ui)

enable_testing()

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
add_subdirectory(lib/googletest EXCLUDE_FROM_ALL)
include(GoogleTest)

# PRE_TEST lists the tests when ctest runs, so a test binary that crashes on
# start fails the test run instead of the build.

# Core game and enemy tests
add_executable(dragon_knight_game_tests
    test/game/game_state_machine_test.cc
    test/game/rng_test.cc
    test/enemy/enemy_test.cc
    test/enemy/goblin_test.cc
    test/enemy/slime_test.cc
    test/enemy/shaman_test.cc
    test/enemy/giant_test.cc
    test/enemy/dragon_test.cc
    test/enemy/empty_enemy_test.cc
)
target_link_libraries(dragon_knight_game_tests PRIVATE
    dragon_knight_game
    GTest::gtest_main
)
gtest_discover_tests(
    dragon_knight_game_tests
    DISCOVERY_MODE PRE_TEST
)

# Player tests
add_executable(player_tests
    test/player/player_test.cc
)
target_link_libraries(player_tests PRIVATE
    player
    GTest::gtest_main
)
gtest_discover_tests(
    player_tests
    TEST_PREFIX "player."
    DISCOVERY_MODE PRE_TEST
)

# Card tests
add_executable(card_tests
    test/card/card_test.cc
)
target_link_libraries(card_tests PRIVATE
    card
    GTest::gtest_main
)
gtest_discover_tests(
    card_tests
    TEST_PREFIX "card."
    DISCOVERY_MODE PRE_TEST
)

# CardEffect TDD
# Example: cmake -S . -B <build-dir> -DCARD_TDD_POISON=ON
#          cmake --build <build-dir> --target card_tdd_poison
# Future modules deliberately remain compile-time RED until proposed APIs exist.
function(add_card_tdd module enabled)
    string(TOUPPER "${module}" upper)
    option(CARD_TDD_${upper} "Build ${module} CardEffect tests" ${enabled})
    if(CARD_TDD_${upper})
        add_executable(card_tdd_${module} ${ARGN})
        target_link_libraries(card_tdd_${module} PRIVATE card_effects GTest::gtest_main)
        gtest_discover_tests(card_tdd_${module} TEST_PREFIX "card_tdd.${module}."
            DISCOVERY_MODE PRE_TEST PROPERTIES LABELS "card_tdd;${module}")
    else()
        message(STATUS "Card TDD ${module}: OFF (not compiled/executed)")
    endif()
endfunction()
add_card_tdd(damage ON test/card/damage_effect_test.cc)
add_card_tdd(block ON test/card/block_effect_test.cc)
add_card_tdd(heal ON test/card/heal_effect_test.cc)
add_card_tdd(target ON test/card/effect_target_test.cc)
add_card_tdd(multi ON test/card/card_multi_effect_test.cc)
if(CARD_TDD_MULTI)
    target_link_libraries(card_tdd_multi PRIVATE combat)
endif()

add_card_tdd(player_factory ON test/card/card_factory_test.cc)

add_card_tdd(initial_deck ON test/card/initial_deck_test.cc)
add_card_tdd(price ON test/card/card_price_test.cc)
add_card_tdd(pool ON test/card/card_pool_test.cc)

add_card_tdd(additional_cards ON test/card/additional_cards_test.cc)

# Planned API modules are independently opt-in.
add_card_tdd(poison OFF test/card/poison_effect_test.cc)
add_card_tdd(bleeding OFF test/card/bleeding_effect_test.cc)
add_card_tdd(hot OFF test/card/hot_effect_test.cc)
add_card_tdd(buff OFF test/card/buff_test.cc)
add_card_tdd(calculation OFF test/card/buff_calculation_test.cc)
add_card_tdd(status OFF test/card/status_manager_test.cc)
add_card_tdd(factory OFF test/card/enemy_card_factory_test.cc)

# Deck tests
add_executable(deck_tests
    test/card/deck_test.cc
)
target_link_libraries(deck_tests PRIVATE
    deck
    GTest::gtest_main
)
gtest_discover_tests(
    deck_tests
    TEST_PREFIX "deck."
    DISCOVERY_MODE PRE_TEST
)

# Level and map tests
add_executable(level_map_tests
    test/map/floor_map_test.cc
    test/map/floor_map_encounter_test.cc
)
target_link_libraries(level_map_tests PRIVATE
    level_map
    GTest::gtest_main
)
gtest_discover_tests(
    level_map_tests
    DISCOVERY_MODE PRE_TEST
)

# Non-combat level tests
add_executable(non_combat_level_tests
    test/level/shop_test.cc
    test/level/rest_test.cc
    test/level/event_test.cc
    test/level/entertainment_test.cc
)
target_link_libraries(non_combat_level_tests PRIVATE
    level_map
    player
    GTest::gtest_main
)
gtest_discover_tests(
    non_combat_level_tests
    TEST_PREFIX "non_combat."
    DISCOVERY_MODE PRE_TEST
)

# Battle tests
add_executable(combat_tests
    test/combat/buff_cards_test.cc
    test/combat/combat_test.cc
    test/combat/combat_buff_test.cc
    test/combat/combat_card_integration_test.cc
    test/combat/combat_log_test.cc
    test/combat/damage_player_effect_test.cc
    test/combat/heal_target_effect_test.cc
    test/combat/shield_target_effect_test.cc
    test/combat/heal_enemies_effect_test.cc
    test/combat/shield_max_hp_enemy_effect_test.cc
    test/combat/skill_card_table_test.cc
)
target_link_libraries(combat_tests PRIVATE
    card_effects
    combat
    GTest::gtest_main
)
gtest_discover_tests(
    combat_tests
    TEST_PREFIX "combat."
    DISCOVERY_MODE PRE_TEST
)

# Buff tests
add_executable(buff_tests
    test/buff/buff_test.cc
    test/buff/buff_apply_test.cc
)
target_link_libraries(buff_tests PRIVATE
    buff
    GTest::gtest_main
)
gtest_discover_tests(
    buff_tests
    TEST_PREFIX "buff."
    DISCOVERY_MODE PRE_TEST
)

# Run tests
add_executable(game_run_tests
    test/game/card_sampling_test.cc
    test/game/game_test.cc
)
target_link_libraries(game_run_tests PRIVATE
    dragon_knight_run
    GTest::gtest_main
)
gtest_discover_tests(
    game_run_tests
    TEST_PREFIX "run."
    DISCOVERY_MODE PRE_TEST
)

# UI tests
add_executable(dragon_knight_tests
    test/ui/app_test.cc
    test/ui/battle_screen_test.cc
    test/ui/combat_log_view_test.cc
    test/ui/exchange_card_screen_test.cc
    test/ui/floor_transition_screen_test.cc
    test/ui/game_over_screen_test.cc
    test/ui/inventory_screen_test.cc
    test/ui/load_game_screen_test.cc
    test/ui/loot_screen_test.cc
    test/ui/main_menu_screen_test.cc
    test/ui/map_lines_test.cc
    test/ui/map_screen_test.cc
    test/ui/new_game_screen_test.cc
    test/ui/node_event_screen_test.cc
    test/ui/settings_screen_test.cc
    test/ui/shop_screen_test.cc
    test/ui/widgets_test.cc
)
target_include_directories(dragon_knight_tests PRIVATE test)
target_link_libraries(dragon_knight_tests PRIVATE
    dragon_knight_ui
    GTest::gtest_main
)
gtest_discover_tests(
    dragon_knight_tests
    DISCOVERY_MODE PRE_TEST
)
