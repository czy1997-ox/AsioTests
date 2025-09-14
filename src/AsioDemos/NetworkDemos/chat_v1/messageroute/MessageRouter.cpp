/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-27 13:48:39
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-09-02 20:27:36
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/messageroute/MessageRouter.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "MessageRouter.hpp"

#include <iostream>

void MessageRouter::route(SessionSptr session, const DecodedMsg &decoded_msg) {
    auto msg_type = static_cast<MsgType>(decoded_msg.type);
    std::cout << "Receive message type: " << static_cast<int>(msg_type) << std::endl;
    switch (msg_type) {
    case MsgType::MSG_TYPE_JOIN_ROOM:
        std::cout << "Receive join room message." << std::endl;
        handle_join_room(session, decoded_msg);
        break;
    case MsgType::MSG_TYPE_LEAVE_ROOM:
        std::cout << "Receive leave room message." << std::endl;
        handle_leave_room(session, decoded_msg);
        break;
    case MsgType::MSG_TYPE_CHAT:
        std::cout << "Receive chat message." << std::endl;
        handle_chat_message(session, decoded_msg);
        break;
    case MsgType::MSG_TYPE_DIRECT:
        std::cout << "Receive direct message." << std::endl;
        handle_direct_message(session, decoded_msg);
        break;
    case MsgType::MSG_TYPE_PING:
        std::cout << "Receive ping message." << std::endl;
        handle_ping(session, decoded_msg);
        break;
    default:
        std::cout << "Receive unknown message." << std::endl;
        break;
    }
}

void MessageRouter::handle_join_room(SessionSptr session, const DecodedMsg &decoded_msg) {
    if (decoded_msg.room.empty()) {
        /* TODO: log error */
        return;
    }

    uint32_t room_id = std::stoul(decoded_msg.room);
    auto room = room_directory_->get_room(room_id);
    if (!room) {
        room = room_directory_->create_room(room_id);
    }

    session->join_room(room_id);
    room->join(std::weak_ptr<ISession>(session));

    /* TODO:send joined response to client */

}

void MessageRouter::handle_leave_room(SessionSptr session, const DecodedMsg &decoded_msg) {
    if (decoded_msg.room.empty()) {
        /* TODO: log error */
        return;
    }

    int32_t room_id = std::stoul(decoded_msg.room);
    auto room = room_directory_->get_room(room_id);
    if (!room) {
        /* TODO: log error */
        return;
    }

    session->leave_room(room_id);
    room->leave(std::weak_ptr<ISession>(session));

}

void MessageRouter::handle_chat_message(SessionSptr session, const DecodedMsg &decoded_msg) {
    if (decoded_msg.room.empty()) {
        /* TODO: log error */
        return;
    }

    int32_t room_id = std::stoul(decoded_msg.room);
    auto room = room_directory_->get_room(room_id);
    if (!room) {
        /* TODO: log error */
        return;
    }

    std::string encoded_msg;
    if (message_codec_->encode(decoded_msg, encoded_msg)) {
        room->broadcast(encoded_msg, std::weak_ptr<ISession>(session));
    }
}

void MessageRouter::handle_direct_message(SessionSptr session, const DecodedMsg &decoded_msg) {
    if (decoded_msg.to.empty()) {
        /* TODO: log error */
        return;
    }

    /* TODO: Send message to user directly */
}

void MessageRouter::handle_ping(SessionSptr session, const DecodedMsg &decoded_msg) {
    DecodedMsg pong;
    pong.type = static_cast<uint32_t>(MsgType::MSG_TYPE_PONG);
    pong.seq = decoded_msg.seq;

    std::cout << "This is handle_ping" << std::endl;

    // std::string encoded_msg;
    // if (message_codec_->encode(pong, encoded_msg)) {
    //     session->deliver(encoded_msg);
    // }
}