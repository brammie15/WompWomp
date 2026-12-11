include(FetchContent)

macro(LinkGLM TARGET ACCESS)
    FetchContent_Declare(
            glm
            GIT_REPOSITORY https://github.com/g-truc/glm
            GIT_TAG 0.9.9.8
            # glm is header only and its CMakeLists asks for CMake 3.2, which CMake 4 refuses.
            # Pointing SOURCE_SUBDIR at a folder that doesn't exist makes MakeAvailable only
            # download it, so no -DCMAKE_POLICY_VERSION_MINIMUM is needed.
            SOURCE_SUBDIR do-not-configure
    )

    FetchContent_GetProperties(glm)

    if (NOT glm_POPULATED)
        FetchContent_MakeAvailable(glm)
    endif()

    target_include_directories(${TARGET} ${ACCESS} ${glm_SOURCE_DIR})
endmacro()