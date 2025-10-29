cmake_minimum_required(VERSION 3.16)
project(CarSimulator)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt5 components
find_package(Qt5 REQUIRED COMPONENTS Core Widgets OpenGL)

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
    src/car.cpp
    src/road.cpp
    src/sensor.cpp
    src/motor.cpp
    src/controlpanel.cpp
    src/datadisplay.cpp
    src/controlalgorithm.cpp
)

# Header files
set(HEADERS
    src/mainwindow.h
    src/openglwidget.h
    src/car.h
    src/road.h
    src/sensor.h
    src/motor.h
    src/controlpanel.h
    src/datadisplay.h
    src/controlalgorithm.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link Qt5 libraries
target_link_libraries(${PROJECT_NAME} 
    Qt5::Core 
    Qt5::Widgets 
    Qt5::OpenGL
    ${OPENGL_LIBRARIES}
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE src)
