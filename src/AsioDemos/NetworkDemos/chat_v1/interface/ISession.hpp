/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-23 17:54:52
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-27 22:42:07
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/interface/ISession.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include "asio.hpp"

#include "IParticipant.hpp"


class ISession : public IParticipant {
public:
    virtual asio::any_io_executor get_executor() const = 0;
    virtual void start() = 0;
    virtual void close() = 0;

    virtual void set_user_id(const uint32_t user_id) = 0;
    virtual const uint32_t get_user_id() const = 0;

    virtual void join_room(const uint32_t room_id) = 0;
    virtual void leave_room(const uint32_t room_id) = 0;
    virtual std::vector<uint32_t> joined_rooms() const = 0;
};

typedef std::shared_ptr<ISession> SessionSptr;