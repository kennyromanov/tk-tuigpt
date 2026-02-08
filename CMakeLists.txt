cmake_minimum_required(VERSION 4.1)
project(tuigpt)

set(CMAKE_CXX_STANDARD 20)

add_executable(tuigpt main.cpp)

find_package(CURL CONFIG REQUIRED)
target_link_libraries(tuigpt PRIVATE CURL::libcurl)

find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(tuigpt PRIVATE nlohmann_json::nlohmann_json)

add_subdirectory(external/dotenv-cpp)
target_link_libraries(tuigpt PRIVATE dotenv)

find_package(fmt CONFIG REQUIRED)
target_link_libraries(tuigpt PRIVATE fmt::fmt)
