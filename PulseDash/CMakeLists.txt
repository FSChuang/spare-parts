set(PULSE_DASH_CORE_SOURCES
    src/ParticleSystem.cpp
    src/PlayerController.cpp
    src/PulseDashRules.cpp
)

add_executable(pulse_dash
    ${PULSE_DASH_CORE_SOURCES}
    src/PulseDashAssets.cpp
    src/PulseDashGame.cpp
    src/main.cpp
)
target_include_directories(pulse_dash PRIVATE src)
target_link_libraries(pulse_dash PRIVATE Engine)

set(PULSE_DASH_ASSETS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/block_tile.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/finish_portal.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/ground_tile.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/jump_pad.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/player_cube.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/spike.png"
)
add_custom_command(TARGET pulse_dash POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:pulse_dash>/pulse_dash_assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${PULSE_DASH_ASSETS} "$<TARGET_FILE_DIR:pulse_dash>/pulse_dash_assets"
)

add_executable(PulseDashTests
    ${PULSE_DASH_CORE_SOURCES}
    tests/PulseDashTest.cpp
)
target_include_directories(PulseDashTests PRIVATE src)
target_link_libraries(PulseDashTests PRIVATE EngineCore)
add_test(NAME PulseDashTests COMMAND PulseDashTests)

if(MSVC)
    target_compile_options(pulse_dash PRIVATE /W4)
    target_compile_options(PulseDashTests PRIVATE /W4)
else()
    target_compile_options(pulse_dash PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(PulseDashTests PRIVATE -Wall -Wextra -Wpedantic)
endif()
