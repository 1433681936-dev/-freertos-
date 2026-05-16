#ifndef __PROTOCOL_FRAME_H
#define __PROTOCOL_FRAME_H

#include <stdint.h>
#include "AppConfig.h"

/*
 * 协议帧基础结构。
 *
 * 这是很常见的一种通信打包格式：
 * 帧头 + 命令字 + 长度 + 数据区 + 校验
 *
 * 以后无论你走串口、485、无线链路，
 * 都可以沿用这种思路来组织数据。
 */
typedef struct
{
    /* 帧头：用于告诉接收方“这里是一帧新数据的开始” */
    uint8_t head;

    /* 命令字：表示这帧数据属于哪种类型 */
    uint8_t cmd;

    /* payload 的实际长度 */
    uint8_t len;

    /* 有效数据区 */
    uint8_t payload[APP_FRAME_PAYLOAD_MAX];

    /* 校验字节：后面可扩展为和校验、异或、CRC 等 */
    uint8_t checksum;
} ProtocolFrame_t;

void ProtocolFrame_Init(void);

#endif
