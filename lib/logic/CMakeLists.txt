cmake_minimum_required(VERSION 3.16)
project(sudoku LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(TESSERACT tesseract)
endif()

add_library(sudoku SHARED
logic_solver.cpp
generator.cpp
reader.cpp
ocr.cpp
)

target_include_directories(sudoku PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} PRIVATE ${OpenCV_INCLUDE_DIRS} ${TESSERACT_INCLUDE_DIRS})
target_link_libraries(sudoku PRIVATE ${OpenCV_LIBS} ${TESSERACT_LIBRARIES})
