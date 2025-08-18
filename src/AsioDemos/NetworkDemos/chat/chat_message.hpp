/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-16 15:30:22
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-16 16:42:56
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat/chat_message.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>

class ChatMessage
{
public:
    static constexpr std::size_t HEADLENGTH = 4;
    static constexpr std::size_t MAXBODYLENGTH = 512;

    ChatMessage()
        : body_length_(0)
    {
    }

    const char *data() const
    {
        return data_;
    }

    char *data()
    {
        return data_;
    }

    std::size_t length() const
    {
        return HEADLENGTH + body_length_;
    }

    const char *body() const
    {
        return data_ + HEADLENGTH;
    }

    char *body()
    {
        return data_ + HEADLENGTH;
    }

    std::size_t body_length() const
    {
        return body_length_;
    }

    void body_length(std::size_t new_length)
    {
        body_length_ = new_length;
        if (body_length_ > MAXBODYLENGTH)
            body_length_ = MAXBODYLENGTH;
    }

    bool decode_header()
    {
        char header[HEADLENGTH + 1] = "";
        std::strncat(header, data_, HEADLENGTH);
        body_length_ = std::atoi(header);
        if (body_length_ > MAXBODYLENGTH)
        {
            body_length_ = 0;
            return false;
        }
        return true;
    }

    void encode_header()
    {
        char header[HEADLENGTH + 1] = "";
        std::snprintf(header, HEADLENGTH + 1,
                      "%4d", static_cast<int>(body_length_));
        std::memcpy(data_, header, HEADLENGTH);
    }

private:
    char data_[HEADLENGTH + MAXBODYLENGTH];
    std::size_t body_length_;
};
