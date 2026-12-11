include(FetchContent)

macro(LinkVolk TARGET ACCESS)
    FetchContent_Declare(
            volk
            GIT_REPOSITORY https://github.com/zeux/volk.git
    )

    FetchContent_GetProperties(volk)

    if (NOT volk_POPULATED)
        FetchContent_MakeAvailable(volk)
    endif()

    #    target_include_directories(${TARGET} ${ACCESS} ${vma_SOURCE_DIR} ${vma_INCLUDE_DIR})
    target_link_libraries(${TARGET} ${ACCESS} volk::volk)
endmacro()