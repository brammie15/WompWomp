include(FetchContent)

# Tracy profiler client. Pinned to the same version as Destrum, the profiler GUI has to match
# the client's protocol version to connect.
macro(LinkTracy TARGET ACCESS)
    option(WOMP_ENABLE_TRACY "Build WompLib with the Tracy profiler client" ON)

    # Only collect data while a profiler is connected, so running without one costs ~nothing
    set(TRACY_ENABLE ${WOMP_ENABLE_TRACY} CACHE BOOL "" FORCE)
    set(TRACY_ON_DEMAND ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
            tracy
            GIT_REPOSITORY https://github.com/wolfpld/tracy.git
            GIT_TAG v0.13.1
            GIT_SHALLOW TRUE
            GIT_PROGRESS TRUE
    )

    FetchContent_GetProperties(tracy)

    if (NOT tracy_POPULATED)
        FetchContent_MakeAvailable(tracy)
    endif()

    # TracyClient carries TRACY_ENABLE / TRACY_ON_DEMAND as public definitions.
    # The symbol table makes TracyVulkan.hpp load its Vulkan functions through
    # vkGet*ProcAddr, which is what volk gives us.
    target_link_libraries(${TARGET} ${ACCESS} Tracy::TracyClient)
    target_compile_definitions(${TARGET} ${ACCESS} TRACY_VK_USE_SYMBOL_TABLE)
endmacro()
