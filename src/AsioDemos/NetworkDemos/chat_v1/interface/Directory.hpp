/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-26 10:43:31
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-31 21:03:50
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/interface/Directory.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once
#include "IRoom.hpp"
#include "ISession.hpp"

class IRoomDirectory
{
public:
    virtual ~IRoomDirectory() = default;
    [[nodiscard]] virtual std::shared_ptr<IRoom> create_room(uint32_t room_id) = 0;
    [[nodiscard]] virtual std::shared_ptr<IRoom> get_room(uint32_t room_id) = 0;
    virtual void remove_room(uint32_t room_id) = 0;
    virtual std::size_t room_count() const = 0;
};

class IUserDirectory
{
public:
    virtual ~IUserDirectory() = default;
    virtual void bind_user(const uint32_t user_id, SessionSptr session_sptr) = 0;
    virtual void unbind_user(const uint32_t user_id) = 0;
    virtual SessionSptr find_session(const uint32_t user_id) = 0;
    virtual std::size_t user_count() const = 0;
};