
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

set(SOURCE_FILES
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/TestBed.h ${SRC_DIR}/TestBed.cpp
    ${SRC_DIR}/App.h

    ${SRC_DIR}/Apps/SpritesApp.h ${SRC_DIR}/Apps/SpritesApp.cpp
    ${SRC_DIR}/Apps/RectsApp.h ${SRC_DIR}/Apps/RectsApp.cpp
    ${SRC_DIR}/Apps/TextApp.h ${SRC_DIR}/Apps/TextApp.cpp
    ${SRC_DIR}/Apps/InputApp.h ${SRC_DIR}/Apps/InputApp.cpp
    ${SRC_DIR}/Apps/ParticlesApp.h ${SRC_DIR}/Apps/ParticlesApp.cpp

    ${SRC_DIR}/DeltaTime.h ${SRC_DIR}/DeltaTime.cpp
    ${SRC_DIR}/ParticleSystem.cpp ${SRC_DIR}/ParticleSystem.h
)

add_executable(TestBed ${SOURCE_FILES})

target_link_libraries(TestBed PRIVATE WompLib)

target_include_directories(TestBed PRIVATE ${SRC_DIR} ${CMAKE_SOURCE_DIR}/WompLib/src)

# Resource Copying
set(RESOURCE_SRC_DIR "${CMAKE_SOURCE_DIR}/resources")
set(RESOURCE_DST_DIR "${CMAKE_BINARY_DIR}/resources")

add_custom_target(CopyResources ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different  ${RESOURCE_SRC_DIR} ${RESOURCE_DST_DIR}
        COMMENT "Copying resources folder to build directory"
)
add_dependencies(TestBed CopyResources)

# Set startup project in VS
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT TestBed)

# Packaging, see WompLib/Cmake/Package.cmake
install(TARGETS TestBed RUNTIME DESTINATION bin COMPONENT TestBed)
install(DIRECTORY "${RESOURCE_SRC_DIR}" DESTINATION . COMPONENT TestBed
        FILE_PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
if(MSVC)
    # Puts the Visual C++ runtime next to the exe, so nobody has to install it
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION bin)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT TestBed)
    include(InstallRequiredSystemLibraries)
endif()
