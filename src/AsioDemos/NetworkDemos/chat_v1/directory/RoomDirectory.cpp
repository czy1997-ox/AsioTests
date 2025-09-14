/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-28 19:37:28
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-29 10:52:15
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/directory/RoomDirectory.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "RoomDirectory.hpp"

#include <iostream>

RoomDirectory::RoomDirectory(asio::any_io_executor exec)
    : exec_(exec), dir_strand_(asio::make_strand(exec)) {}

void RoomDirectory::shutdown()
{
    asio::dispatch(dir_strand_, [this]()
                   { rooms_.clear(); });
}

std::shared_ptr<IRoom> RoomDirectory::create_room(uint32_t room_id)
{
    std::shared_ptr<IRoom> room_sptr;
    asio::dispatch(dir_strand_, [this, room_id, &room_sptr]()
                   {
        auto it = rooms_.find(room_id);
        if (it != rooms_.end()) {
            /* room already exists */
            room_sptr = it->second;
            return;
        } else {
            room_sptr = std::make_shared<ChatRoom>(exec_, room_id);
            rooms_[room_id] = room_sptr;
        } });
    return room_sptr;
}

std::shared_ptr<IRoom> RoomDirectory::get_room(uint32_t room_id)
{
    std::shared_ptr<IRoom> room_sptr;
    asio::dispatch(dir_strand_, [this, room_id, &room_sptr]()
                   {
        auto it = rooms_.find(room_id);
        if (it == rooms_.end()) {
            std::cout << "Room not found" << std::endl;
            return;
        }
        room_sptr = it->second; });
    return room_sptr;
}

void RoomDirectory::remove_room(uint32_t room_id)
{
    asio::dispatch(dir_strand_, [this, room_id]()
                   {
        auto it = rooms_.find(room_id);
        if (it == rooms_.end()) {
            std::cout << "Room not found" << std::endl;
            return;
        }
        rooms_.erase(it); });
}

std::size_t RoomDirectory::room_count() const
{
    std::size_t count = 0;
    asio::dispatch(dir_strand_, [this, &count]()
                   { count = rooms_.size(); });
    return count;
}