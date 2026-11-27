set(DIGJIM_GAME_SOURCES
    src/Game/Game.cpp
    src/Game/Settings.cpp
    src/Survival/World.cpp
    src/Survival/Menu.cpp
)

add_executable(DiggingJim
    src/main.cpp
    ${DIGJIM_GAME_SOURCES}
    $<$<BOOL:${WIN32}>:res/game.rc>
)

target_include_directories(DiggingJim PRIVATE include)

target_link_libraries(DiggingJim PRIVATE DiggingJimLib)

if(WIN32)
    target_link_options(DiggingJim PRIVATE
        $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:MSVC>>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>
        $<$<AND:$<CONFIG:Release>,$<NOT:$<CXX_COMPILER_ID:MSVC>>>:-mwindows>
    )
endif()

add_custom_command(
    TARGET DiggingJim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:DiggingJim>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:DiggingJim>/assets
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:DiggingJim>/caves
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:DiggingJim>
            "D:/OneDrive/Desktop/games/Digjim/DiggingJim.exe"
)

add_executable(DigjimSurvival
    src/main_survival.cpp
    ${DIGJIM_GAME_SOURCES}
    $<$<BOOL:${WIN32}>:res/game.rc>
)

target_include_directories(DigjimSurvival PRIVATE include)

target_link_libraries(DigjimSurvival PRIVATE DiggingJimLib)

if(WIN32)
    target_link_options(DigjimSurvival PRIVATE
        $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:MSVC>>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>
        $<$<AND:$<CONFIG:Release>,$<NOT:$<CXX_COMPILER_ID:MSVC>>>:-mwindows>
    )
endif()

add_custom_command(
    TARGET DigjimSurvival POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:DigjimSurvival>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:DigjimSurvival>/assets
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:DigjimSurvival>/survival/saves
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:DigjimSurvival>/survival/structures
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/survival
            $<TARGET_FILE_DIR:DigjimSurvival>/survival
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:DigjimSurvival>
            "D:/OneDrive/Desktop/games/Digjim/digjim_survival.exe"
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "D:/OneDrive/Desktop/games/Digjim/survival/saves"
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "D:/OneDrive/Desktop/games/Digjim/survival/structures"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/survival
            "D:/OneDrive/Desktop/games/Digjim/survival"
)
