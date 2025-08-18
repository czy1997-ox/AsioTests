/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-16 11:00:59
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-16 16:38:22
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/SocketDemos/chat/chat_server.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "asio.hpp"

#include "chat_message.hpp"

#include <iostream>
#include <memory>
//#include <map>
#include <set>
#include <deque>

typedef std::deque<ChatMessage> ChatMessageQueue;

class chat_participant {
public:
    virtual ~chat_participant() {}
    // virtual void ip() = 0;
    virtual void deliver(const ChatMessage& msg) = 0;
};

typedef std::shared_ptr<chat_participant> chat_participant_ptr;

class chat_room {
public:
    void join(chat_participant_ptr participant) {
        participants_.insert(participant);
        for (auto msg : recent_msgs_) {
            participant->deliver(msg);
        }
    }
    void leave(chat_participant_ptr participant) {
        participants_.erase(participant);
    }

    void deliver(const ChatMessage& msg, chat_participant_ptr sender) {
        recent_msgs_.push_back(msg);
        while (recent_msgs_.size() > max_recent_msgs) {
            recent_msgs_.pop_front();
        }
        for (auto participant : participants_) {
            if (participant != sender) {
                participant->deliver(msg);
            }
        }
    }
private:
    // std::map<int, chat_participant_ptr> participants_;
    std::set<chat_participant_ptr> participants_;
    enum { max_recent_msgs = 100 };
    ChatMessageQueue recent_msgs_;
};

class chat_session
    : public chat_participant,
      public std::enable_shared_from_this<chat_session> {
public:
    chat_session(asio::ip::tcp::socket socket, chat_room& room)
        : socket_(std::move(socket)), room_(room), ip_(0) {}

    void start() {
        room_.join(shared_from_this());
        do_read_header();
    }

    void deliver(const ChatMessage& msg) override {
        bool write_in_progress = !write_msgs_.empty();
        write_msgs_.push_back(msg);
        if (!write_in_progress) {
            do_write();
        }
    }

private:
    void do_read_header() {
        asio::async_read(socket_, asio::buffer(read_msg_.data(), ChatMessage::HEADLENGTH),
            [this, self = shared_from_this()](std::error_code ec, std::size_t /* length */) {
                // std::cout << "Server do read header " << ChatMessage::HEADLENGTH << std::endl;
                if (!ec && read_msg_.decode_header()) {
                    do_read_body();
                } else {
                    room_.leave(self);
                }
            }
        );
    }

    void do_read_body() {
        asio::async_read(socket_, asio::buffer(read_msg_.body(), read_msg_.body_length()),
            [this, self = shared_from_this()](std::error_code ec, std::size_t /* length */) {
                // std::cout << "Server do read body " << read_msg_.body_length() << std::endl;
                if (!ec) {
                    room_.deliver(read_msg_, self);
                    do_read_header();
                } else {
                    room_.leave(self);
                }
            }
        );
    }

    void do_write() {
        asio::async_write(socket_, asio::buffer(write_msgs_.front().data(), write_msgs_.front().length()),
            [this, self = shared_from_this()](std::error_code ec, std::size_t /* length */) {
                // std::cout << "Server do write " << write_msgs_.front().body_length() << std::endl;
                if (!ec) {
                    write_msgs_.pop_front();
                    if (!write_msgs_.empty()) {
                        do_write();
                    }
                } else {
                    room_.leave(self);
                }
            }
        );
    }
private:
    asio::ip::tcp::socket socket_;
    chat_room& room_;
    ChatMessage read_msg_;
    ChatMessageQueue write_msgs_;
    int ip_;
};


class chat_server {
public:
    chat_server(asio::io_context& io_context, 
          const asio::ip::tcp::endpoint& endpoint)
        : acceptor_(io_context, endpoint) {
            do_accept();
        }

    void do_accept() {
        acceptor_.async_accept(
            [this](std::error_code ec, asio::ip::tcp::socket socket) {
                if (!ec) {
                    std::make_shared<chat_session>(std::move(socket), room_)->start();
                }
                do_accept();
            }
        );
    }
private:
    asio::ip::tcp::acceptor acceptor_;
    chat_room room_;
};

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            std::cerr << "Usage: chat_server <port> [<port> ...]\n";
            return 1;
        }

        asio::io_context io_context;
        chat_server server(io_context, asio::ip::tcp::endpoint(asio::ip::tcp::v4(), std::atoi(argv[1])));
        io_context.run();
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    }
}