# Packaging, used by .github/workflows/build.yml:
#   cmake --build build --target WompLibBundle
#   cmake --install build --component WompLib --prefix <dir>
#
# The bundle is WompLib and every static dependency merged into one archive, so whoever links
# it only needs Vulkan and what the OS ships.

set(BUNDLE_TARGETS ${LIBRARY_NAME} glfw freetype volk vk-bootstrap TracyClient)
set(BUNDLE_FILE "${CMAKE_CURRENT_BINARY_DIR}/bundle/${CMAKE_STATIC_LIBRARY_PREFIX}WompLib${CMAKE_STATIC_LIBRARY_SUFFIX}")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bundle")

set(BUNDLE_INPUTS "")
set(BUNDLE_SCRIPT "CREATE ${BUNDLE_FILE}\n")
foreach(BUNDLE_TARGET ${BUNDLE_TARGETS})
    list(APPEND BUNDLE_INPUTS "$<TARGET_FILE:${BUNDLE_TARGET}>")
    string(APPEND BUNDLE_SCRIPT "ADDLIB $<TARGET_FILE:${BUNDLE_TARGET}>\n")
endforeach()
string(APPEND BUNDLE_SCRIPT "SAVE\nEND\n")

if(MSVC)
    set(BUNDLE_COMMAND "${CMAKE_AR}" /NOLOGO "/OUT:${BUNDLE_FILE}" ${BUNDLE_INPUTS})
else()
    set(BUNDLE_SCRIPT_FILE "${CMAKE_CURRENT_BINARY_DIR}/bundle-$<CONFIG>.mri")
    file(GENERATE OUTPUT "${BUNDLE_SCRIPT_FILE}" CONTENT "${BUNDLE_SCRIPT}")
    set(BUNDLE_COMMAND "${CMAKE_AR}" -M < "${BUNDLE_SCRIPT_FILE}")
endif()

add_custom_target(WompLibBundle
        COMMAND ${BUNDLE_COMMAND}
        DEPENDS ${BUNDLE_TARGETS}
        COMMENT "Merging WompLib and its dependencies into ${BUNDLE_FILE}"
        VERBATIM
)

# === Install ===
install(FILES "${BUNDLE_FILE}" DESTINATION lib COMPONENT WompLib)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/Cmake/WompLibConfig.cmake" DESTINATION lib/cmake/WompLib COMPONENT WompLib)

# Our headers include the dependencies' headers, so those ship too
install(DIRECTORY "${SRC_DIR}/" DESTINATION include COMPONENT WompLib FILES_MATCHING PATTERN "*.h")
install(DIRECTORY
        "${glfw_SOURCE_DIR}/include/"
        "${freetype_SOURCE_DIR}/include/"
        "${vma_SOURCE_DIR}/include/"
        "${tracy_SOURCE_DIR}/public/"
        "${vkbootstrap_SOURCE_DIR}/src/"
        DESTINATION include COMPONENT WompLib
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp" PATTERN "*.inl"
)
install(FILES "${volk_SOURCE_DIR}/volk.h" DESTINATION include COMPONENT WompLib)
install(DIRECTORY "${glm_SOURCE_DIR}/glm" DESTINATION include COMPONENT WompLib
        FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h" PATTERN "*.inl")

# A distro's Vulkan headers can be older than vk-bootstrap wants, ours are known to work
install(DIRECTORY "${Vulkan_INCLUDE_DIR}/vulkan" "${Vulkan_INCLUDE_DIR}/vk_video" DESTINATION include COMPONENT WompLib
        FILES_MATCHING PATTERN "*.h")

# Both packages contain the dependencies' code, so both carry the licenses
foreach(PACKAGE WompLib TestBed)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE" DESTINATION . COMPONENT ${PACKAGE})
    foreach(DEPENDENCY
            "glfw|${glfw_SOURCE_DIR}/LICENSE.md"
            "freetype|${freetype_SOURCE_DIR}/docs/FTL.TXT"
            "glm|${glm_SOURCE_DIR}/copying.txt"
            "tracy|${tracy_SOURCE_DIR}/LICENSE"
            "vk-bootstrap|${vkbootstrap_SOURCE_DIR}/LICENSE.txt"
            "vma|${vma_SOURCE_DIR}/LICENSE.txt"
            "volk|${volk_SOURCE_DIR}/LICENSE.md")
        string(REPLACE "|" ";" DEPENDENCY "${DEPENDENCY}")
        list(GET DEPENDENCY 0 DEPENDENCY_NAME)
        list(GET DEPENDENCY 1 DEPENDENCY_LICENSE)
        install(FILES "${DEPENDENCY_LICENSE}" DESTINATION licenses RENAME "${DEPENDENCY_NAME}.txt" COMPONENT ${PACKAGE})
    endforeach()
endforeach()
