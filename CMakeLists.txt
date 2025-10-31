cmake_minimum_required(VERSION 3.16)
project(CarSimulator)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specify MinGW compiler
set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)

# Find Qt6 components
find_package(Qt6 REQUIRED COMPONENTS Core Widgets OpenGL OpenGLWidgets)

# Enable OpenGL
find_package(OpenGL REQUIRED)

# Enable Qt MOC, UIC, and RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Source files
set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/openglwidget.cpp
    src/renderer2d.cpp
    src/renderer3d.cpp
    src/car.cpp
    src/road.cpp
    src/sensor.cpp
    src/motor.cpp
    src/controlpanel.cpp
    src/datadisplay.cpp
    src/controlalgorithm.cpp
    src/sizeconfigdialog.cpp
)

# Header files
set(HEADERS
    src/mainwindow.h
    src/openglwidget.h
    src/baserenderer.h
    src/renderer2d.h
    src/renderer3d.h
    src/car.h
    src/road.h
    src/sensor.h
    src/motor.h
    src/controlpanel.h
    src/datadisplay.h
    src/controlalgorithm.h
    src/sizeconfigdialog.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link Qt6 libraries
target_link_libraries(${PROJECT_NAME} 
    Qt6::Core 
    Qt6::Widgets 
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    ${OPENGL_LIBRARIES}
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE src)
