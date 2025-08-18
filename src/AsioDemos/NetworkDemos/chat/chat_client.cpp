/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-16 15:00:26
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-18 09:30:17
 * @FilePath: /AsioTests/AsioDemos/NetworkDemos/chat/chat_client.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "chat_message.hpp"

#include "asio.hpp"

#include <deque>
#include <iostream>

typedef std::deque<ChatMessage> ChatMessageQueue;

class chat_client
{
public:
    chat_client(asio::io_context &io_context, asio::ip::tcp::resolver::results_type &endpoints)
        : io_context_(io_context), socket_(io_context)
    {
        do_connect(endpoints);
    }

    void write(const ChatMessage &msg) {
        asio::post(io_context_, [this, msg]() {
            bool write_in_progress = !chat_msg_que_.empty();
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
            if (!ec) {
                do_read_header();
            } });
    }

    void do_read_header()
    {
        asio::async_read(socket_, asio::buffer(read_msg_.data(), ChatMessage::HEADLENGTH),
            [this](std::error_code ec, std::size_t header_length) {
                // std::cout << "do_read_header: " << header_length << std::endl;
                if (!ec && read_msg_.decode_header()) {
                    do_read_body();
                } else {
                    socket_.close();
                }
            });
    }

    void do_read_body()
    {
        asio::async_read(socket_, asio::buffer(read_msg_.body(), read_msg_.body_length()),
            [this](std::error_code ec, std::size_t body_length) {
                // std::cout << "do_read_body: " << body_length << std::endl;
                if (!ec) {
                    std::cout.write(read_msg_.body(), read_msg_.body_length());
                    std::cout << "\n";
                    do_read_header();
                } else {
                    socket_.close();
                }
            });
    }

    void do_write()
    {
        asio::async_write(socket_, asio::buffer(chat_msg_que_.front().data(), chat_msg_que_.front().length()),
        [this](std::error_code ec, std::size_t) {
            if (!ec) {
                // std::cout << "Chat client do_write: " << chat_msg_que_.front().body_length() << std::endl;
                chat_msg_que_.pop_front();
                if (!chat_msg_que_.empty()) {
                    do_write();
                }
            } else {
                socket_.close();
            }
        });
    }

private:
    asio::io_context &io_context_;
    asio::ip::tcp::socket socket_;

    ChatMessage read_msg_;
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
        asio::ip::tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve(argv[1], argv[2]);
        chat_client c(io_context, endpoints);
        std::thread t([&io_context]()
                      { io_context.run(); });
        char line[ChatMessage::MAXBODYLENGTH + 1];
        while (std::cin.getline(line, ChatMessage::MAXBODYLENGTH + 1))
        {
            ChatMessage msg;
            msg.body_length(strlen(line));
            std::memcpy(msg.body(), line, msg.body_length());
            msg.encode_header();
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

    return 0;
}