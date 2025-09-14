/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-26 19:37:24
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-27 10:24:31
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/test/codec_test.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "../codec/MessageV1Codec.hpp"
#include <iostream>
#include <iomanip>
#include <cassert>
#include <vector>

void analyze_message(const std::string& data, const std::string& title = "") {
    if (!title.empty()) std::cout << title << ":\n";
    
    if (data.size() < 12) {
        std::cout << "❌ 数据太短，无法解析消息头\n\n";
        return;
    }
    
    const uint8_t* p = reinterpret_cast<const uint8_t*>(data.data());
    
    // 解析头部
    uint8_t ver = p[0];
    uint8_t type = p[1];
    uint16_t flags = (uint16_t(p[2]) << 8) | p[3];
    uint32_t seq = (uint32_t(p[4]) << 24) | (uint32_t(p[5]) << 16) | 
                   (uint32_t(p[6]) << 8) | p[7];
    uint32_t body_len = (uint32_t(p[8]) << 24) | (uint32_t(p[9]) << 16) | 
                        (uint32_t(p[10]) << 8) | p[11];
    
    std::cout << "消息头分析:\n";
    std::cout << "  版本号: " << static_cast<int>(ver) << "\n";
    std::cout << "  消息类型: " << static_cast<int>(type) << "\n";
    std::cout << "  标志位: 0x" << std::hex << flags << std::dec << "\n";
    std::cout << "  序列号: " << seq << "\n";
    std::cout << "  消息体长度: " << body_len << "\n";
    std::cout << "  总长度: " << data.size() << " (预期: " << (12 + body_len) << ")\n";
    
    // 十六进制转储
    std::cout << "\n原始数据 (十六进制):\n";
    for (size_t i = 0; i < data.size(); ++i) {
        if (i % 16 == 0) {
            if (i > 0) std::cout << "\n";
            std::cout << std::setw(4) << std::setfill('0') << std::hex << i << ": ";
        }
        unsigned char byte = static_cast<unsigned char>(data[i]);
        std::cout << std::setw(2) << std::setfill('0') << std::hex 
                  << static_cast<unsigned int>(byte) << " ";
    }
    std::cout << std::dec << "\n\n";
    
    // 如果有消息体，尝试解析
    if (body_len > 0 && data.size() >= 12 + body_len) {
        std::cout << "消息体分析:\n";
        size_t pos = 12;
        while (pos + 3 <= data.size()) {
            uint8_t param_type = p[pos++];
            uint16_t param_len = (uint16_t(p[pos]) << 8) | p[pos + 1];
            pos += 2;
            
            if (pos + param_len > data.size()) break;
            
            std::string value(reinterpret_cast<const char*>(&p[pos]), param_len);
            pos += param_len;
            
            std::cout << "  参数 " << static_cast<int>(param_type) << ": \"" << value << "\"\n";
        }
    }
    std::cout << "\n";
}

// 辅助函数：十六进制打印
void hex_dump(const std::string &data, const std::string &title = "")
{
    if (!title.empty())
        std::cout << title << ":\n";
    for (size_t i = 0; i < data.size(); ++i)
    {
        if (i % 16 == 0 && i > 0)
            std::cout << "\n";
        std::cout << std::hex << std::setw(2) << std::setfill('0')
                  << (unsigned char)data[i] << " ";
    }
    std::cout << std::dec << "\n\n";
}

// 测试1：基本编码解码测试
void test_basic_encode_decode()
{
    std::cout << "=== 测试1：基本编码解码 ===\n";

    MessageV1Codec codec;

    // 构造测试消息
    DecodedMsg original;
    original.ver = 1;
    original.type = static_cast<uint8_t>(MsgType::MSG_TYPE_CHAT);
    original.flags = 0x0001;
    original.seq = 12345;
    original.room = "general";
    original.from = "alice";
    original.text = "Hello World!";

    // 编码
    std::string encoded;
    bool encode_ok = codec.encode(original, encoded);
    assert(encode_ok);

    analyze_message(encoded, "编码后的数据");

    // 解码
    DecodedMsg decoded;
    bool decode_ok = codec.decode(encoded.data(), encoded.size(), decoded);
    assert(decode_ok);

    // 验证结果
    assert(decoded.ver == original.ver);
    assert(decoded.type == original.type);
    assert(decoded.flags == original.flags);
    assert(decoded.seq == original.seq);
    assert(decoded.room == original.room);
    assert(decoded.from == original.from);
    assert(decoded.text == original.text);
    assert(decoded.to.empty()); // 未设置的字段应为空

    std::cout << "✅ 编码解码测试通过\n\n";
}

// 测试2：不同消息类型测试
void test_different_message_types()
{
    std::cout << "=== 测试2：不同消息类型 ===\n";

    MessageV1Codec codec;

    // 测试PING消息（空消息体）
    {
        DecodedMsg ping;
        ping.type = static_cast<uint8_t>(MsgType::MSG_TYPE_PING);
        ping.seq = 999;

        std::string encoded;
        assert(codec.encode(ping, encoded));

        DecodedMsg decoded;
        assert(codec.decode(encoded.data(), encoded.size(), decoded));
        assert(decoded.type == ping.type);
        assert(decoded.seq == ping.seq);
        assert(decoded.room.empty());

        std::cout << "✅ PING消息测试通过\n";
    }

    // 测试JOIN消息
    {
        DecodedMsg join;
        join.type = static_cast<uint8_t>(MsgType::MSG_TYPE_JOIN_ROOM);
        join.room = "lobby";
        join.from = "bob";

        std::string encoded;
        assert(codec.encode(join, encoded));

        DecodedMsg decoded;
        assert(codec.decode(encoded.data(), encoded.size(), decoded));
        assert(decoded.type == join.type);
        assert(decoded.room == join.room);
        assert(decoded.from == join.from);

        std::cout << "✅ JOIN消息测试通过\n";
    }

    // 测试DIRECT消息
    {
        DecodedMsg direct;
        direct.type = static_cast<uint8_t>(MsgType::MSG_TYPE_DIRECT);
        direct.from = "alice";
        direct.to = "bob";
        direct.text = "Private message";

        std::string encoded;
        assert(codec.encode(direct, encoded));

        DecodedMsg decoded;
        assert(codec.decode(encoded.data(), encoded.size(), decoded));
        assert(decoded.type == direct.type);
        assert(decoded.from == direct.from);
        assert(decoded.to == direct.to);
        assert(decoded.text == direct.text);

        std::cout << "✅ DIRECT消息测试通过\n";
    }

    std::cout << "\n";
}

// 测试3：feed_bytes 流式处理测试
void test_feed_bytes()
{
    std::cout << "=== 测试3：流式处理测试 ===\n";

    MessageV1Codec codec;
    std::vector<std::string> received_frames;

    // 回调函数收集完整帧
    auto on_frame = [&received_frames](const char *data, std::size_t len)
    {
        received_frames.emplace_back(data, len);
    };

    // 准备两个测试消息
    DecodedMsg msg1, msg2;
    msg1.type = static_cast<uint8_t>(MsgType::MSG_TYPE_CHAT);
    msg1.room = "room1";
    msg1.text = "Message 1";

    msg2.type = static_cast<uint8_t>(MsgType::MSG_TYPE_PING);
    msg2.seq = 42;

    std::string frame1, frame2;
    assert(codec.encode(msg1, frame1));
    assert(codec.encode(msg2, frame2));

    // 合并两个帧
    std::string combined = frame1 + frame2;

    // 测试场景1：一次性输入完整数据
    {
        received_frames.clear();
        MessageV1Codec codec1;
        codec1.feed_bytes(combined.data(), combined.size(), on_frame);

        assert(received_frames.size() == 2);
        assert(received_frames[0] == frame1);
        assert(received_frames[1] == frame2);
        std::cout << "✅ 完整数据一次输入测试通过\n";
    }

    // 测试场景2：分片输入
    {
        received_frames.clear();
        MessageV1Codec codec2;

        // 按字节逐个输入
        for (size_t i = 0; i < combined.size(); ++i)
        {
            codec2.feed_bytes(&combined[i], 1, on_frame);
        }

        assert(received_frames.size() == 2);
        assert(received_frames[0] == frame1);
        assert(received_frames[1] == frame2);
        std::cout << "✅ 逐字节输入测试通过\n";
    }

    // 测试场景3：不规则分片
    {
        received_frames.clear();
        MessageV1Codec codec3;

        size_t pos = 0;
        std::vector<size_t> chunk_sizes = {5, 3, 8, 10, 100}; // 不规则分片

        for (size_t chunk_size : chunk_sizes)
        {
            if (pos >= combined.size())
                break;
            size_t actual_size = std::min(chunk_size, combined.size() - pos);
            codec3.feed_bytes(&combined[pos], actual_size, on_frame);
            pos += actual_size;
        }

        assert(received_frames.size() == 2);
        std::cout << "✅ 不规则分片测试通过\n";
    }

    std::cout << "\n";
}

// 测试4：错误处理测试
void test_error_handling()
{
    std::cout << "=== 测试4：错误处理测试 ===\n";

    MessageV1Codec codec;
    DecodedMsg decoded;

    // 测试数据太短
    {
        std::string short_data = "hello"; // 少于12字节
        bool result = codec.decode(short_data.data(), short_data.size(), decoded);
        assert(!result);
        std::cout << "✅ 数据太短测试通过\n";
    }

    // 测试无效版本号
    {
        DecodedMsg invalid;
        invalid.ver = 2; // decode_header中只接受版本1
        invalid.type = static_cast<uint8_t>(MsgType::MSG_TYPE_CHAT);

        std::string encoded;
        assert(codec.encode(invalid, encoded));

        // 手动修改版本号为无效值
        encoded[0] = 99; // 无效版本号

        bool result = codec.decode(encoded.data(), encoded.size(), decoded);
        assert(!result);
        std::cout << "✅ 无效版本号测试通过\n";
    }

    // 测试无效消息类型
    {
        DecodedMsg invalid;
        invalid.type = 99; // 超出范围的消息类型

        std::string encoded;
        // 这里encode应该会成功（因为encode没有验证）
        assert(codec.encode(invalid, encoded));

        // 但decode应该失败
        bool result = codec.decode(encoded.data(), encoded.size(), decoded);
        assert(!result);
        std::cout << "✅ 无效消息类型测试通过\n";
    }

    std::cout << "\n";
}

// 测试5：边界条件测试
void test_boundary_conditions()
{
    std::cout << "=== 测试5：边界条件测试 ===\n";

    MessageV1Codec codec;

    // 测试最大消息体长度
    {
        DecodedMsg large_msg;
        large_msg.type = static_cast<uint8_t>(MsgType::MSG_TYPE_CHAT);
        large_msg.text = std::string(60000, 'A'); // 接近64KB限制

        std::string encoded;
        bool encode_ok = codec.encode(large_msg, encoded);
        assert(encode_ok);

        DecodedMsg decoded;
        bool decode_ok = codec.decode(encoded.data(), encoded.size(), decoded);
        assert(decode_ok);
        assert(decoded.text == large_msg.text);

        std::cout << "✅ 大消息测试通过 (消息体大小: " << large_msg.text.size() << " 字节)\n";
    }


    // 测试超出最大消息体长度
    {
        DecodedMsg large_msg;
        large_msg.type = static_cast<uint8_t>(MsgType::MSG_TYPE_CHAT);
        large_msg.text = std::string(65*1024, 'A'); // 超过64KB限制

        std::string encoded;
        bool encode_ok = codec.encode(large_msg, encoded);
        assert(encode_ok);

        std::cout << "✅ 大消息测试通过 (消息体大小: " << large_msg.text.size() << " 字节)\n";
    }

    // 测试空字符串字段
    {
        DecodedMsg empty_msg;
        empty_msg.type = static_cast<uint8_t>(MsgType::MSG_TYPE_CHAT);
        empty_msg.room = ""; // 空字符串应该被忽略
        empty_msg.text = "Only text";

        std::string encoded;
        assert(codec.encode(empty_msg, encoded));

        DecodedMsg decoded;
        assert(codec.decode(encoded.data(), encoded.size(), decoded));
        assert(decoded.room.empty()); // 空字符串不应该被编码
        assert(decoded.text == "Only text");

        std::cout << "✅ 空字符串处理测试通过\n";
    }

    std::cout << "\n";
}

int main()
{
    std::cout << "🚀 开始 MessageV1Codec 功能测试\n\n";

    try
    {
        test_basic_encode_decode();
        test_different_message_types();
        test_feed_bytes();
        test_error_handling();
        test_boundary_conditions();

        std::cout << "🎉 所有测试通过！MessageV1Codec 功能正确\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "❌ 测试失败: " << e.what() << std::endl;
        return 1;
    }
    catch (...)
    {
        std::cerr << "❌ 测试失败: 未知异常" << std::endl;
        return 1;
    }
}