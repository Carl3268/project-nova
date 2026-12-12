# The Linux OpenVINO SDK can use a different libstdc++ string ABI from system OpenCV.
# Keep its compile definitions here. The public model boundary uses only primitive types.
find_package(OpenVINO REQUIRED COMPONENTS Runtime)
add_library(waste_model STATIC model.cpp)
target_include_directories(waste_model PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(waste_model PRIVATE openvino::runtime)
