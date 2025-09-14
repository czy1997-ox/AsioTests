/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-29 11:27:32
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-09-02 20:16:51
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/chatserver/ChatServer.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include "../net/TcpChannel.hpp"
#include "../codec/MessageV1Codec.hpp"
#include "../messageroute/MessageRouter.hpp"
#include "../chatsession/ChatSession.hpp"
#include "../directory/RoomDirectory.hpp"

#include "asio.hpp"

#include <memory>
#include <iostream>
#include <set>

class ChatServer {
public:
    ChatServer(asio::io_context& io_context, const asio::ip::tcp::endpoint& endpoint)
        : exec_(io_context.get_executor()), acceptor_(io_context, endpoint), room_directory_(std::make_shared<RoomDirectory>(exec_)) {
            std::cout << "ChatServer constructor. Will do accept." << std::endl;
            do_accept();
        }
    
    void do_accept() {
        acceptor_.async_accept(
            [this](std::error_code ec, asio::ip::tcp::socket socket) {
                if (!ec) {
                    std::cout << "ChatServer do_accept. Will create channel, codec, router, session." << std::endl;
                    auto channel_sptr = std::make_shared<TcpChannel>(std::move(socket));
                    auto codec_sptr = std::make_shared<MessageV1Codec>();
                    auto router_sptr = std::make_shared<MessageRouter>(room_directory_, codec_sptr);
                    auto session_sptr = std::make_shared<ChatSession>(channel_sptr, router_sptr, codec_sptr);
                    sessions_.insert(session_sptr);
                    session_sptr->start();
                    std::cout << "ChatServer do_accept. Will start session." << std::endl;
                } else {
                    std::cout << "ChatServer do accept error." << std::endl;
                }
                std::cout << "ChatServer do_accept. Will do accept again." << std::endl;
                do_accept();
            }
        );
    }

private:
    asio::any_io_executor exec_;

    asio::ip::tcp::acceptor acceptor_;

    RoomDirectorySptr room_directory_;
    std::set<std::shared_ptr<ChatSession>> sessions_;
};