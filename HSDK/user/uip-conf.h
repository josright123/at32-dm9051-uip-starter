/*
 * uip-conf.h — uIP 專案設定（AT32F413 + hello-world 範例）
 */
#ifndef __UIP_CONF_H__
#define __UIP_CONF_H__

#include <stdint.h>

typedef uint8_t  u8_t;
typedef uint16_t u16_t;
typedef unsigned short uip_stats_t;

#define UIP_CONF_MAX_CONNECTIONS 4
#define UIP_CONF_MAX_LISTENPORTS 4
#define UIP_CONF_BUFFER_SIZE     1500
#define UIP_CONF_BYTE_ORDER      UIP_LITTLE_ENDIAN
#define UIP_CONF_LOGGING         0
#define UIP_CONF_UDP             0
#define UIP_CONF_UDP_CHECKSUMS   1
#define UIP_CONF_STATISTICS      0

/* 本專案的應用：TCP port 1000 的 hello-world */
#include "hello-world.h"

#endif /* __UIP_CONF_H__ */
