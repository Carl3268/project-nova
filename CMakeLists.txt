cmake_minimum_required(VERSION 3.21)
project(PhanLoaiRac VERSION 1.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  add_compile_options(/utf-8 /W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(sorter src/sorter.cpp src/journal.cpp)
target_include_directories(sorter PUBLIC src)
include(CTest)
if(BUILD_TESTING)
  add_executable(test_sorter tests/test_sorter.cpp)
  target_link_libraries(test_sorter PRIVATE sorter)
  add_test(NAME routing_and_gate COMMAND test_sorter)
  add_executable(test_journal tests/test_journal.cpp)
  target_link_libraries(test_journal PRIVATE sorter)
  add_test(NAME session_journal COMMAND test_journal)
endif()

option(WITH_CAMERA "Build the classifier (requires OpenCV and OpenVINO)" ON)
if(WITH_CAMERA)
  find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc imgcodecs videoio highgui)
  add_subdirectory(engine)
  add_executable(phanloairac src/main.cpp src/vision.cpp)
  target_include_directories(phanloairac PRIVATE ${OpenCV_INCLUDE_DIRS})
  target_link_libraries(phanloairac PRIVATE sorter waste_model ${OpenCV_LIBS})
  if(WIN32)
    target_link_libraries(phanloairac PRIVATE shell32 gdi32 user32)
  endif()
  if(BUILD_TESTING)
    add_test(NAME classroom_demo COMMAND phanloairac --demo)
    add_test(NAME evaluation_csv COMMAND ${CMAKE_COMMAND}
      -DAPP=$<TARGET_FILE:phanloairac> -DROOT=${PROJECT_SOURCE_DIR}
      -P ${PROJECT_SOURCE_DIR}/tests/check_csv.cmake)
    add_test(NAME demo_journal COMMAND ${CMAKE_COMMAND}
      -DAPP=$<TARGET_FILE:phanloairac> -DROOT=${PROJECT_SOURCE_DIR}
      -P ${PROJECT_SOURCE_DIR}/tests/check_journal.cmake)
    add_test(NAME single_photo COMMAND ${CMAKE_COMMAND}
      -DAPP=$<TARGET_FILE:phanloairac> -DROOT=${PROJECT_SOURCE_DIR}
      -P ${PROJECT_SOURCE_DIR}/tests/check_photo.cmake)
    set_tests_properties(classroom_demo PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
  endif()
endif()
