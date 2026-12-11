# find_package(WompLib REQUIRED)
# target_link_libraries(YourApp PRIVATE WompLib::WompLib)
#
# Needs Vulkan to link against (the Vulkan SDK on Windows, libvulkan-dev on Linux).

include(CMakeFindDependencyMacro)
find_dependency(Vulkan)
find_dependency(Threads)

get_filename_component(WOMPLIB_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)

if(NOT TARGET WompLib::WompLib)
    add_library(WompLib::WompLib STATIC IMPORTED)
    set_target_properties(WompLib::WompLib PROPERTIES
            IMPORTED_LOCATION "${WOMPLIB_ROOT}/lib/${CMAKE_STATIC_LIBRARY_PREFIX}WompLib${CMAKE_STATIC_LIBRARY_SUFFIX}"
            INTERFACE_INCLUDE_DIRECTORIES "${WOMPLIB_ROOT}/include"
            INTERFACE_COMPILE_DEFINITIONS TRACY_VK_USE_SYMBOL_TABLE
            INTERFACE_COMPILE_FEATURES cxx_std_20
    )
    target_link_libraries(WompLib::WompLib INTERFACE Vulkan::Vulkan Threads::Threads)
    if(UNIX)
        target_link_libraries(WompLib::WompLib INTERFACE m ${CMAKE_DL_LIBS})
    endif()
endif()
