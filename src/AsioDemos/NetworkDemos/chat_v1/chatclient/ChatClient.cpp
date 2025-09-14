/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-09-02 16:35:16
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-09-02 19:51:57
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/chatclient/ChatClient.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include <asio.hpp>
#include <iostream>
#include <array>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <deque>

#include "../chat_message_v1.hpp"

using asio::ip::tcp;

// V1 protocol constants
static constexpr uint8_t kVer = 1;
static constexpr uint8_t kTypePing = 6;
static constexpr uint8_t kTypePong = 7;
static constexpr std::size_t kHeaderSize = 12;

typedef std::deque<MessageV1> ChatMessageQueue;
class chat_client
{
public:
    chat_client(asio::io_context &io_context, asio::ip::tcp::resolver::results_type &endpoints)
        : io_context_(io_context), socket_(io_context)
    {
        do_connect(endpoints);
    }

    void write(const MessageV1 msg)
    {
        asio::post(io_context_, [this, msg]() {
            bool write_in_progress = !chat_msg_que_.empty();
            std::cout << "flag :" << write_in_progress << std::endl;
            chat_msg_que_.push_back(msg);
            if (!write_in_progress) {
                do_write();
            } 
        });
    }

    void close()
    {
        asio::post(io_context_, [this]()
                   { socket_.close(); });
    }

private:
    void do_connect(asio::ip::tcp::resolver::results_type &endpoints)
    {
        asio::async_connect(socket_, endpoints, [this](std::error_code ec, asio::ip::tcp::endpoint)
                            {
                                if(!ec) {
                                    std::cout << "Connect successfully." << std::endl;
                                    // do_write();
                                } else {
                                    std::cout << "Connect failed." << std::endl;
                                    socket_.close();
                                } });
    }

    void do_write()
    {
        if (chat_msg_que_.empty()) {
            return; // 防止空队列访问
        }
    
        // 直接使用消息内部缓冲区，避免临时对象
        auto& m = chat_msg_que_.front();
        auto buf = asio::buffer(m.data(), m.length());
    
        asio::async_write(socket_, buf,
            [this](std::error_code ec, std::size_t written) {
                if (!ec) {
                    // 可选：打印写入字节数
                    // std::cout << "wrote " << written << " bytes\n";
                    chat_msg_que_.pop_front();
                    if (!chat_msg_que_.empty()) {
                        do_write();
                    }
                } else {
                    // 可选：打印错误
                    // std::cout << "write error: " << ec.message() << "\n";
                    socket_.close();
                }
            });
    }

private:
    asio::io_context &io_context_;
    asio::ip::tcp::socket socket_;

    ChatMessageQueue chat_msg_que_;
};

int main(int argc, char *argv[])
{
    try
    {
        if (argc != 3)
        {
            std::cerr << "Usage: chat_client <host> <port>\n";
            return 1;
        }

        asio::io_context io_context;
        auto work = asio::make_work_guard(io_context.get_executor()); // 保活
        asio::ip::tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve(argv[1], argv[2]);
        chat_client c(io_context, endpoints);
        std::thread t([&io_context]()
                      { io_context.run(); });
        char line[512 + 1];
        while (std::cin.getline(line, 512 + 1))
        {
            MessageV1 msg;
            msg.set_version(kVer);
            msg.set_type(MsgType::MSG_TYPE_PING);
            msg.set_flags(0);
            msg.set_seq(1);
            msg.body_clear();
            // msg.set_body(line, strlen(line));
            msg.encode_header_and_resize();
            std::cout << "Will write data: " << std::string(msg.data(), msg.length()) << ", ping msg size: " << msg.length() << std::endl;
            for (size_t i = 0; i < msg.length(); ++i)
            {
                printf("%02x ", static_cast<unsigned char>(msg.data()[i]));
            }
            std::cout << std::endl;
            c.write(msg);
        }

        c.close();
        t.join();
    }
    catch (std::exception &e)
    {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    }
}