/*
 * dm9051.h — DM9051 SPI 乙太網路控制器輪詢式驅動
 * 暫存器設定參考 aozima/dm9051（Apache-2.0），移除 RT-Thread 相依。
 */
#ifndef DM9051_H
#define DM9051_H

#include <stdint.h>

/* 初始化：硬體 reset、寫 MAC、啟動 PHY 與接收。mac 為 6 bytes。 */
void dm9051_init(const uint8_t mac[6]);

/* 讀晶片 ID，正常應為 0x90510A46。用來驗證 SPI 是否通。 */
uint32_t dm9051_read_id(void);

/* 網路線 link 是否建立（NSR link 位元） */
int dm9051_link_up(void);

/* 輪詢收一個封包到 buf（最多 max_len bytes），回傳長度；沒封包回傳 0。 */
uint16_t dm9051_rx(uint8_t *buf, uint16_t max_len);

/* 送出一個封包（長度 <= 1514）。 */
void dm9051_tx(const uint8_t *buf, uint16_t len);

#endif /* DM9051_H */
