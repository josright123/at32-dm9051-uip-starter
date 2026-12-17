/*
 * board_config.h — AT32F413 + DM9051 板級設定
 *
 * 這是整個起始包唯一需要你填的檔案。接腳確定後，把下面標 TODO 的
 * 函式用 Artery BSP 的 SPI / GPIO 寫法補上即可，驅動和 uIP 都不用改。
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <stdint.h>

/* ---- 網路設定（可直接改） ---- */
#define BOARD_IP_ADDR    {192, 168, 1, 100}
#define BOARD_NETMASK    {255, 255, 255, 0}
#define BOARD_GATEWAY    {192, 168, 1, 1}
/* 本地管理 MAC（第二個 byte 的 bit1 = 1），同一網路不要重複 */
#define BOARD_MAC_ADDR   {0x02, 0x00, 0x00, 0x00, 0x00, 0x01}

/* ---- TODO: 依你的板子實作以下函式（可放在 board_config.c） ---- */

/* 初始化 SPI 主模式 + CS/RST GPIO。
 * SPI: 8-bit, MSB first, mode 0 (CPOL=0, CPHA=0), 先用 <= 10 MHz。
 * CS 預設拉高；RST 預設拉高（DM9051 為低電位 reset）。 */
void board_spi_init(void);

/* 送出一個 byte 並回傳同時收到的 byte（全雙工） */
uint8_t board_spi_transfer(uint8_t tx);

/* CS 控制：1 = 拉高（結束傳輸），0 = 拉低（開始傳輸） */
void board_dm9051_cs(int high);

/* RST 控制：1 = 拉高，0 = 拉低（reset） */
void board_dm9051_rst(int high);

/* 毫秒延遲（忙等或接 SysTick 皆可） */
void board_delay_ms(uint32_t ms);

#endif /* BOARD_CONFIG_H */
