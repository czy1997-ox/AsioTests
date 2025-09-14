/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-28 19:17:15
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-31 21:06:13
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/directory/RoomDirectory.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once
#include "../interface/Directory.hpp"
#include "../interface/IRoom.hpp"
#include "../chatroom/ChatRoom.hpp"

#include <unordered_map>
#include <shared_mutex>
#include <memory>

class RoomDirectory : public IRoomDirectory
{
public:
    RoomDirectory(asio::any_io_executor exec);

    void shutdown();

    [[nodiscard]] std::shared_ptr<IRoom> create_room(uint32_t room_id) override;
    [[nodiscard]] std::shared_ptr<IRoom> get_room(uint32_t room_id) override;
    void remove_room(uint32_t room_id) override;
    std::size_t room_count() const override;

private:
    asio::any_io_executor exec_;
    asio::strand<asio::any_io_executor> dir_strand_;
    std::unordered_map<uint32_t, std::shared_ptr<IRoom>> rooms_;

    /* TODO: 先不使用读写锁 后期进行strand以及读写锁测试 */
    mutable std::shared_mutex rooms_mutex_;
};

typedef std::shared_ptr<RoomDirectory> RoomDirectorySptr;