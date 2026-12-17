/*
 * dm9051.c — DM9051 輪詢式驅動（無 RTOS、無中斷，先求通）
 *
 * 暫存器位址與初始化序列參考 aozima/dm9051 開源驅動（Apache-2.0），
 * 該驅動在 RT-Thread + lwIP 下驗證過；這裡只換掉 SPI/GPIO/延遲介面。
 */
#include "dm9051.h"
#include "board_config.h"

/* ---- 暫存器 ---- */
#define REG_NCR     0x00
#define REG_NSR     0x01
#define REG_TCR     0x02
#define REG_RCR     0x05
#define REG_BPTR    0x08
#define REG_FCTR    0x09
#define REG_FCR     0x0A
#define REG_EPCR    0x0B
#define REG_EPAR    0x0C
#define REG_EPDRL   0x0D
#define REG_EPDRH   0x0E
#define REG_PAR     0x10   /* MAC 位址，連續 6 個 */
#define REG_MAR     0x16   /* multicast hash，連續 8 個 */
#define REG_GPCR    0x1E
#define REG_GPR     0x1F
#define REG_VIDL    0x28
#define REG_VIDH    0x29
#define REG_PIDL    0x2A
#define REG_PIDH    0x2B
#define REG_ATCR    0x30
#define REG_INTCR   0x39
#define REG_PPCR    0x3D
#define REG_BCASTCR 0x53
#define REG_INTCKCR 0x54
#define REG_MPCR    0x55
#define REG_NLEDCR  0x57
#define REG_TXPLL   0x7C
#define REG_TXPLH   0x7D
#define REG_ISR     0x7E
#define REG_IMR     0x7F

#define SPI_WR      0x80
#define SPI_MRCMD   0x72   /* burst read RX FIFO */
#define SPI_MWCMD   0x78   /* burst write TX FIFO（加 SPI_WR = 0xF8） */
#define SPI_MRCMDX  0x70
#define SPI_MRCMDX1 0x71

#define NSR_LINKST  (1 << 6)
#define NSR_TX1END  (1 << 2)
#define NSR_TX2END  (1 << 3)
#define NSR_RXRDY   (1 << 0)
#define RCR_DEFAULT ((1 << 5) | (1 << 4) | (1 << 0)) /* DIS_LONG | DIS_CRC | RXEN */
#define IMR_OFF     (1 << 7)                          /* PAR 位元，關閉中斷 */

/* ---- SPI 基本讀寫（CS 由 GPIO 手動控制） ---- */
static uint8_t read_reg(uint8_t reg)
{
    uint8_t v;
    board_dm9051_cs(0);
    board_spi_transfer(reg);            /* 讀：最高位元 0 */
    v = board_spi_transfer(0xFF);
    board_dm9051_cs(1);
    return v;
}

static void write_reg(uint8_t reg, uint8_t v)
{
    board_dm9051_cs(0);
    board_spi_transfer(reg | SPI_WR);
    board_spi_transfer(v);
    board_dm9051_cs(1);
}

static void read_mem(uint8_t *buf, uint16_t len)
{
    uint16_t i;
    board_dm9051_cs(0);
    board_spi_transfer(SPI_MRCMD);
    for (i = 0; i < len; i++)
        buf[i] = board_spi_transfer(0xFF);
    board_dm9051_cs(1);
}

static void write_mem(const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    board_dm9051_cs(0);
    board_spi_transfer(SPI_WR | SPI_MWCMD);
    for (i = 0; i < len; i++)
        board_spi_transfer(buf[i]);
    board_dm9051_cs(1);
}

/* ---- PHY 讀寫（透過 EPAR/EPCR/EPDR） ---- */
#define PHY_ADDR 0x40   /* PHY 位址 0x01 << 6 */

static void phy_write(uint8_t reg, uint16_t v)
{
    write_reg(REG_EPAR, PHY_ADDR | reg);
    write_reg(REG_EPDRL, v & 0xFF);
    write_reg(REG_EPDRH, (v >> 8) & 0xFF);
    write_reg(REG_EPCR, 0x0A);
    while (read_reg(REG_EPCR) & 0x01)
        board_delay_ms(1);
    write_reg(REG_EPCR, 0x00);
}

static void soft_reset(void)
{
    board_delay_ms(2);
    write_reg(REG_NCR, 0x01);           /* NCR reset */
    board_delay_ms(2);
    write_reg(REG_NCR, 0x00);

    write_reg(REG_IMR, IMR_OFF);
    write_reg(REG_TCR, 0x00);
    write_reg(REG_BPTR, 0x3F);
    write_reg(REG_FCTR, 0x38);
    write_reg(REG_FCR, 0x00);           /* flow control 關 */
    write_reg(REG_INTCR, 0x00);
    write_reg(REG_INTCKCR, 0x81);
    write_reg(REG_NSR, 1 << 5);         /* 清 WAKEST */
    write_reg(REG_ISR, 0x3F);           /* 清中斷狀態 */
    write_reg(REG_PPCR, 0x08);
    write_reg(REG_NLEDCR, 0x81);
    write_reg(REG_ATCR, 0x80);          /* TX auto-send：寫完 FIFO 自動送出 */
    write_reg(REG_BCASTCR, 0xC0);       /* 收 broadcast（ARP 需要） */
    write_reg(REG_RCR, RCR_DEFAULT);
}

void dm9051_init(const uint8_t mac[6])
{
    int i;

    /* 硬體 reset */
    board_dm9051_rst(0);
    board_delay_ms(2);
    board_dm9051_rst(1);
    board_delay_ms(2);

    write_reg(REG_NCR, 0x01);
    board_delay_ms(2);
    write_reg(REG_NCR, 0x00);

    write_reg(REG_GPCR, 0x01);
    write_reg(REG_GPR, 0x00);           /* PHY 上電 */
    board_delay_ms(100);

    /* PHY：關 NWAY 省電、宣告 10/100 全/半雙工、重啟 auto-negotiation */
    phy_write(20, 0x0200);
    phy_write(4, 0x01E1);
    phy_write(0, 0x1200);

    for (i = 0; i < 6; i++)
        write_reg(REG_PAR + i, mac[i]);
    for (i = 0; i < 8; i++)
        write_reg(REG_MAR + i, 0x00);

    soft_reset();
}

uint32_t dm9051_read_id(void)
{
    uint32_t id;
    id  = read_reg(REG_VIDL);
    id |= (uint32_t)read_reg(REG_VIDH) << 8;
    id |= (uint32_t)read_reg(REG_PIDL) << 16;
    id |= (uint32_t)read_reg(REG_PIDH) << 24;
    return id;                          /* 正常為 0x90510A46 */
}

int dm9051_link_up(void)
{
    return (read_reg(REG_NSR) & NSR_LINKST) != 0;
}

uint16_t dm9051_rx(uint8_t *buf, uint16_t max_len)
{
    uint8_t hdr[4];
    uint16_t status, len;

    if (!(read_reg(REG_NSR) & NSR_RXRDY))
        return 0;

    /* MRCMDX 連讀兩次，第二次才是有效值；0x01 表示有封包 */
    (void)read_reg(SPI_MRCMDX);
    if (read_reg(SPI_MRCMDX1) != 0x01) {
        write_reg(REG_MPCR, 0x01);      /* reset RX pointer，丟掉壞資料 */
        return 0;
    }

    read_mem(hdr, 4);
    status = hdr[0] | (hdr[1] << 8);
    len    = hdr[2] | (hdr[3] << 8);

    if (len < 12 || len > 1536 || (status & 0x3900)) {
        write_reg(REG_MPCR, 0x01);      /* 長度/狀態異常，reset RX */
        return 0;
    }
    if (len > max_len) {
        /* 讀掉超出部分，避免 FIFO 卡住 */
        uint16_t i;
        read_mem(buf, max_len);
        for (i = max_len; i < len; i++) {
            uint8_t dummy;
            read_mem(&dummy, 1);
        }
        return max_len;
    }

    read_mem(buf, len);
    return len;
}

void dm9051_tx(const uint8_t *buf, uint16_t len)
{
    int retry;

    /* 等前一個封包送完（TX1END/TX2END 任一為 1 即可再送） */
    for (retry = 0; retry < 100; retry++) {
        if (read_reg(REG_NSR) & (NSR_TX1END | NSR_TX2END))
            break;
        board_delay_ms(1);
    }
    if ((read_reg(REG_NSR) & (NSR_TX1END | NSR_TX2END)) ==
        (NSR_TX1END | NSR_TX2END))
        write_reg(REG_MPCR, 0x02);      /* reset TX pointer */

    write_reg(REG_TXPLL, len & 0xFF);
    write_reg(REG_TXPLH, (len >> 8) & 0xFF);
    write_mem(buf, len);
    /* ATCR auto-send 已開啟，寫完 FIFO 即自動送出，不需再下 TXREQ */
}
