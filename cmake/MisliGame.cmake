# misli_add_game(<target> <sources>...)
#
# Creates a Windows game executable linked against the engine and copies the
# engine's and the game's Content/ folders next to the executable after each build.
function(misli_add_game target)
    add_executable(${target} WIN32 ${ARGN})
    target_link_libraries(${target} PRIVATE Misli::Misli Misli::ProjectOptions)

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                "${MISLI_ENGINE_CONTENT_DIR}" "$<TARGET_FILE_DIR:${target}>/Content"
        COMMENT "Copying engine content for ${target}"
        VERBATIM)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Content")
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/Content" "$<TARGET_FILE_DIR:${target}>/Content"
            COMMENT "Copying game content for ${target}"
            VERBATIM)
    endif()

    # Debugging from Visual Studio starts in the output folder, like a shipped game.
    set_target_properties(${target} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>")
endfunction()
