/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-26 11:09:33
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-27 22:32:33
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/interface/IMessageRouter.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */

#pragma once
#include <string>

#include "IMessageCodec.hpp"
#include "ISession.hpp"

class IMessageRouter
{
public:
    virtual ~IMessageRouter() = default;
    virtual void route(SessionSptr session, const DecodedMsg &decoded_msg) = 0;
};

typedef std::shared_ptr<IMessageRouter> MessageRouterSptr;