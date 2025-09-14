cmake_minimum_required(VERSION 3.12)

# 指向根目录的 asio 头文件
set(ASIO_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/_deps/asio/include")
if(NOT EXISTS "${ASIO_INCLUDE_DIR}/asio.hpp")
  message(FATAL_ERROR "asio.hpp 未找到，期望路径: ${ASIO_INCLUDE_DIR}/asio.hpp")
endif()

# 添加 asio 和当前目录到包含路径
include_directories(
    ${ASIO_INCLUDE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/chat_v1
)

# 查找线程库
find_package(Threads REQUIRED)

# 设置编译选项
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Chat 示例程序
add_executable(chat_server
    ${CMAKE_CURRENT_SOURCE_DIR}/chat/chat_server.cpp
)
target_link_libraries(chat_server PRIVATE Threads::Threads)

add_executable(chat_client
    ${CMAKE_CURRENT_SOURCE_DIR}/chat/chat_client.cpp
)
target_link_libraries(chat_client PRIVATE Threads::Threads)

# 消息编解码演示程序
add_executable(msgdemo
    ${CMAKE_CURRENT_SOURCE_DIR}/msgdemo.cpp
)
# msgdemo 不需要线程库，因为不涉及网络操作
target_include_directories(msgdemo PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/chat_v1  # 让它能找到 chat_message_v1.hpp
)

# chat_v1_server
set(CHAT_V1_SERVER_SOURCES
chat_v1/main.cpp
chat_v1/codec/MessageV1Codec.cpp
chat_v1/chatroom/ChatRoom.cpp
chat_v1/directory/RoomDirectory.cpp
chat_v1/chatsession/ChatSession.cpp
chat_v1/messageroute/MessageRouter.cpp
)

set(CHAT_V1_CLIENT_SOURCES
chat_v1/chatclient/ChatClient.cpp
)

add_executable(chat_v1_server ${CHAT_V1_SERVER_SOURCES})
target_compile_definitions(chat_v1_server PRIVATE ASIO_STANDALONE ASIO_NO_DEPRECATED)
target_link_libraries(chat_v1_server PRIVATE Threads::Threads)

add_executable(chat_v1_client ${CHAT_V1_CLIENT_SOURCES})
target_compile_definitions(chat_v1_client PRIVATE ASIO_STANDALONE ASIO_NO_DEPRECATED)
target_link_libraries(chat_v1_client PRIVATE Threads::Threads)

# 可选：编译 codec_test
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/chat_v1/test/codec_test.cpp")
    add_executable(chat_v1_codec_test
        chat_v1/test/codec_test.cpp
        chat_v1/codec/MessageV1Codec.cpp
    )
    target_compile_definitions(chat_v1_codec_test PRIVATE ASIO_STANDALONE ASIO_NO_DEPRECATED)
    target_link_libraries(chat_v1_codec_test PRIVATE Threads::Threads)
    target_include_directories(chat_v1_codec_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/chat_v1)
endif()

# 为所有目标添加编译定义（如果需要）
foreach(target chat_server chat_client)
    target_compile_definitions(${target} PRIVATE
        ASIO_STANDALONE    # 使用独立的 ASIO，不依赖 Boost
        ASIO_NO_DEPRECATED # 不使用废弃的 API
    )
    
    # 根据操作系统添加特定的编译选项
    if(WIN32)
        target_compile_definitions(${target} PRIVATE
            _WIN32_WINNT=0x0601  # Windows 7 或更高版本
            WIN32_LEAN_AND_MEAN  # 精简 Windows 头文件
        )
    endif()
endforeach()
