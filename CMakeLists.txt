cmake_minimum_required(VERSION 3.20)

project(MiniGolf)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML CONFIG REQUIRED COMPONENTS Graphics Window System Audio)

add_executable(MiniGolf main.cpp)

target_link_libraries(MiniGolf PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Audio)

add_custom_command(TARGET MiniGolf POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:MiniGolf>/assets"
)

# Deja las DLL de SFML junto al ejecutable para que se pueda abrir con doble clic.
if (WIN32)
    add_custom_command(TARGET MiniGolf POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy -t $<TARGET_FILE_DIR:MiniGolf>
            $<TARGET_RUNTIME_DLLS:MiniGolf>
        COMMAND_EXPAND_LISTS
    )

    # SFML instalada con vcpkg también depende de estas DLL indirectas.
    get_filename_component(SFML_INSTALLED_ROOT "${SFML_DIR}/../.." ABSOLUTE)
    file(GLOB SFML_AUXILIARY_DLLS "${SFML_INSTALLED_ROOT}/debug/bin/*.dll")
    if (SFML_AUXILIARY_DLLS)
        add_custom_command(TARGET MiniGolf POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${SFML_AUXILIARY_DLLS} $<TARGET_FILE_DIR:MiniGolf>
            COMMAND_EXPAND_LISTS
        )
    endif()
endif()
