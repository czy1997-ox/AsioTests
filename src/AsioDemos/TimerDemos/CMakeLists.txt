cmake_minimum_required(VERSION 3.12)

# 指向根目录的 asio 头文件
set(ASIO_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/_deps/asio/include")
if(NOT EXISTS "${ASIO_INCLUDE_DIR}/asio.hpp")
  message(FATAL_ERROR "asio.hpp 未找到，期望路径: ${ASIO_INCLUDE_DIR}/asio.hpp")
endif()
include_directories(${ASIO_INCLUDE_DIR})

find_package(Threads REQUIRED)

add_executable(timerdemo
  ${CMAKE_CURRENT_LIST_DIR}/timerdemo.cpp
)
target_link_libraries(timerdemo PRIVATE Threads::Threads)


add_executable(main
  ${CMAKE_CURRENT_LIST_DIR}/main.cpp
  ${CMAKE_CURRENT_LIST_DIR}/Sensor/TemperatureSensor.cpp
  ${CMAKE_CURRENT_LIST_DIR}/Sensor/TemperatureSensor.hpp
  ${CMAKE_CURRENT_LIST_DIR}/Metrics/Aggregator.cpp
  ${CMAKE_CURRENT_LIST_DIR}/Metrics/Aggregator.hpp
)
target_include_directories(main PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(main PRIVATE Threads::Threads)
