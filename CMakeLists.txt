cmake_minimum_required(VERSION 3.21)

project(QTW3D VERSION 0.1.2)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(QT_NO_PRIVATE_MODULE_WARNING ON)
set(SOURCES main.cpp glPainter.cpp fieldmodel.cpp shaders.qrc vkPainter.cpp vkwindow.cpp)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGLWidgets)
qt_policy(SET QTP0002 NEW)
qt_standard_project_setup()
find_package(Vulkan REQUIRED COMPONENTS glslc)
find_program(GLSLC glslc HINTS $ENV{VULKAN_SDK}/Bin)
set(SHADER_SOURCES
    ${CMAKE_SOURCE_DIR}/shaders/vulkan/triangle.vert
    ${CMAKE_SOURCE_DIR}/shaders/vulkan/triangle.frag
)
set(SPIRV_BINARIES "")
foreach(SHADER ${SHADER_SOURCES})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(SPIRV_OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/shaders/${SHADER_NAME}.spv)
    add_custom_command(
        OUTPUT ${SPIRV_OUTPUT}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shaders
        COMMAND ${GLSLC} ${SHADER} -o ${SPIRV_OUTPUT}
        DEPENDS ${SHADER}
        COMMENT "Compiling ${SHADER_NAME} to SPIR-V"
    )
    list(APPEND SPIRV_BINARIES ${SPIRV_OUTPUT})
endforeach()
add_custom_target(compile_shaders DEPENDS ${SPIRV_BINARIES})

qt_add_executable(QTW3D  ${SOURCES})

add_dependencies(QTW3D compile_shaders)

qt_add_resources(QTW3D "shaders" PREFIX "/shaders" FILES shaders/vertex.glsl shaders/fragment.glsl shaders/mesh_vertex.glsl shaders/mesh_fragment.glsl)
qt_add_resources(QTW3D "shaders_vulkan" PREFIX "/shaders/vulkan" BASE ${CMAKE_CURRENT_BINARY_DIR}/shaders FILES ${SPIRV_BINARIES})


target_link_libraries(QTW3D PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::OpenGLWidgets Vulkan::Vulkan)
