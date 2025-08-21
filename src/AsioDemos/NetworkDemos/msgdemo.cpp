#include "chat_message_v1.hpp"
#include <iostream>
#include <iomanip> // 用于格式化打印十六进制

// 辅助函数：打印十六进制数据
void hex_dump(const char *data, size_t len)
{
    std::cout << "Hex dump (" << len << " bytes):" << std::endl;
    for (size_t i = 0; i < len; ++i)
    {
        std::cout << std::setfill('0') << std::setw(2) << std::hex
                  << (int)(unsigned char)data[i] << " ";
        if ((i + 1) % 16 == 0)
            std::cout << std::endl;
    }
    std::cout << std::dec << std::endl;
}

// 辅助函数：打印消息内容
void print_msg(const MsgBody &body)
{
    std::cout << "Message content:" << std::endl;
    if (body.room)
        std::cout << "  room: " << *body.room << std::endl;
    if (body.from)
        std::cout << "  from: " << *body.from << std::endl;
    if (body.to)
        std::cout << "  to: " << *body.to << std::endl;
    if (body.text)
        std::cout << "  text: " << *body.text << std::endl;
}

int main()
{
    // 1. 构造消息
    MessageV1 msg;

    // 2. 设置消息头
    msg.set_version(1);
    msg.set_type(MsgType::MSG_TYPE_CHAT);
    msg.set_flags(0);
    msg.set_seq(12345); // 示例序号



    // 3. 设置消息体 (TLV格式)
    msg.body_clear(); // 清空体
    msg.body_put_str(MsgBodyParam::ROOM, "chat_room_1");
    msg.body_put_str(MsgBodyParam::FROM, "alice");
    msg.body_put_str(MsgBodyParam::TEXT, "Hello, everyone!");

    // 4. 编码消息头（转网络字节序）
    msg.encode_header_and_resize();

    std::cout << "=== Encoded Message ===" << std::endl;
    std::cout << "Total length: " << msg.length() << std::endl;
    std::cout << "Body length: " << msg.body_length() << std::endl;
    hex_dump(msg.data(), msg.length());

    // 5. 解码演示
    std::cout << "\n=== Decoding Message ===" << std::endl;

    // 5.1 解码头
    if (msg.decode_header())
    {
        std::cout << "Header decoded:" << std::endl;
        std::cout << "  version: " << (int)msg.header().ver << std::endl;
        std::cout << "  type: " << (int)msg.header().type << std::endl;
        std::cout << "  flags: " << msg.header().flags << std::endl;
        std::cout << "  seq: " << msg.header().seq << std::endl;
        std::cout << "  body_len: " << msg.header().body_len << std::endl;

        // 5.2 解码体
        MsgBody body;
        if (msg.decode_body(body))
        {
            std::cout << "\nBody decoded successfully:" << std::endl;
            print_msg(body);
        }
        else
        {
            std::cout << "Failed to decode body" << std::endl;
        }
    }
    else
    {
        std::cout << "Failed to decode header" << std::endl;
    }

    // 更安全的未知字段演示
std::cout << "\n=== Forward Compatibility Demo ===" << std::endl;
MessageV1 msg2;
msg2.body_clear();
msg2.body_put_str(MsgBodyParam::ROOM, "room1");

// 构造一个包含未知字段的消息体
std::string temp;
temp.push_back(uint8_t(MsgBodyParam::ROOM));
put_be16(temp, 5);
temp.append("room1", 5);

temp.push_back(99);  // 未知字段类型
put_be16(temp, 5);   // 长度
temp.append("hello", 5);  // 值

temp.push_back(uint8_t(MsgBodyParam::TEXT));
put_be16(temp, 4);
temp.append("test", 4);

// 设置消息体
msg2.set_body(temp.data(), temp.size());
msg2.encode_header_and_resize();

// 解码：未知字段应该被跳过
MsgBody body2;
if (msg2.decode_body(body2)) {
    std::cout << "Message with unknown field decoded:" << std::endl;
    print_msg(body2);  // 应该只看到 room 和 text，中间的未知字段被跳过
} else {
    std::cout << "Failed to decode message with unknown field" << std::endl;
}
    return 0;
}