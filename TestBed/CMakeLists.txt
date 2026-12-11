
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