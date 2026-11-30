set(SPACE_INVADERS_CORE_SOURCES
    src/EntityPools.cpp
    src/SpaceInvadersGame.cpp
    src/SpaceInvadersRules.cpp
)

add_executable(space_invaders
    ${SPACE_INVADERS_CORE_SOURCES}
    src/ArcadeGame.cpp
    src/SpaceInvadersAssets.cpp
    src/main.cpp
)
target_include_directories(space_invaders PRIVATE src)
target_link_libraries(space_invaders PRIVATE Engine)

set(SPACE_INVADERS_ASSETS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/invader_1.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/invader_2.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/player_turret.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/projectile.png"
)
add_custom_command(TARGET space_invaders POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:space_invaders>/space_invaders_assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${SPACE_INVADERS_ASSETS} "$<TARGET_FILE_DIR:space_invaders>/space_invaders_assets"
)

add_executable(SpaceInvadersTests
    ${SPACE_INVADERS_CORE_SOURCES}
    tests/SpaceInvadersTest.cpp
)
target_include_directories(SpaceInvadersTests PRIVATE src)
target_link_libraries(SpaceInvadersTests PRIVATE EngineCore)
add_test(NAME SpaceInvadersTests COMMAND SpaceInvadersTests)

if(MSVC)
    target_compile_options(space_invaders PRIVATE /W4)
    target_compile_options(SpaceInvadersTests PRIVATE /W4)
else()
    target_compile_options(space_invaders PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(SpaceInvadersTests PRIVATE -Wall -Wextra -Wpedantic)
endif()
