include(FetchContent)

macro(LinkFreeType TARGET ACCESS)
    FetchContent_Declare(
            freeType
            GIT_REPOSITORY https://github.com/freetype/freetype.git
            GIT_TAG VER-2-13-3
    )

    FetchContent_GetProperties(freeType)

    if (NOT freeType_POPULATED)
        FetchContent_MakeAvailable(freeType)
    endif()

    target_include_directories(${TARGET} ${ACCESS} ${freetype_SOURCE_DIR}/include)
    target_link_libraries(${TARGET} ${ACCESS} freetype)
endmacro()