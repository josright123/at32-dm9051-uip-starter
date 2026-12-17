/*
 * main_uip_example.c — uIP 主迴圈範例
 * 把內容併入你工程的 main.c；board_* 函式在 board_config.h 宣告。
 * 流程：收封包 -> ARP/IP 處理 -> 有回覆就送出；定時跑 periodic 與 ARP timer。
 */
#include "board_config.h"
#include "dm9051.h"
#include "uip.h"
#include "uip_arp.h"
#include "timer.h"
#include "hello-world.h"

#define BUF ((struct uip_eth_hdr *)&uip_buf[0])

int main(void)
{
    int i;
    uip_ipaddr_t ipaddr;
    struct timer periodic_timer, arp_timer;
    static const uint8_t mac[6] = BOARD_MAC_ADDR;
    struct uip_eth_addr ethaddr;

    /* TODO: 系統時鐘、SysTick 1ms（呼叫 clock_tick_1ms）初始化放這裡 */
    board_spi_init();

    /* 驗證第 1 步：dm9051_read_id() 應為 0x90510A46，
       可先用 debugger watch 或 UART 印出來確認 SPI 通了再往下。 */
    dm9051_init(mac);

    clock_init();
    timer_set(&periodic_timer, CLOCK_SECOND / 2);
    timer_set(&arp_timer, CLOCK_SECOND * 10);

    uip_init();

    ethaddr.addr[0] = mac[0]; ethaddr.addr[1] = mac[1];
    ethaddr.addr[2] = mac[2]; ethaddr.addr[3] = mac[3];
    ethaddr.addr[4] = mac[4]; ethaddr.addr[5] = mac[5];
    uip_setethaddr(ethaddr);

    {
        static const uint8_t ip[4]  = BOARD_IP_ADDR;
        static const uint8_t msk[4] = BOARD_NETMASK;
        static const uint8_t gw[4]  = BOARD_GATEWAY;
        uip_ipaddr(ipaddr, ip[0], ip[1], ip[2], ip[3]);
        uip_sethostaddr(ipaddr);
        uip_ipaddr(ipaddr, msk[0], msk[1], msk[2], msk[3]);
        uip_setnetmask(ipaddr);
        uip_ipaddr(ipaddr, gw[0], gw[1], gw[2], gw[3]);
        uip_setdraddr(ipaddr);
    }

    hello_world_init();                 /* 監聽 TCP port 1000 */

    for (;;) {
        uip_len = dm9051_rx(uip_buf, UIP_BUFSIZE);
        if (uip_len > 0) {
            if (BUF->type == HTONS(UIP_ETHTYPE_IP)) {
                uip_arp_ipin();
                uip_input();
                if (uip_len > 0) {
                    uip_arp_out();
                    dm9051_tx(uip_buf, uip_len);
                }
            } else if (BUF->type == HTONS(UIP_ETHTYPE_ARP)) {
                uip_arp_arpin();
                if (uip_len > 0)
                    dm9051_tx(uip_buf, uip_len);
            }
        } else if (timer_expired(&periodic_timer)) {
            timer_reset(&periodic_timer);
            for (i = 0; i < UIP_CONNS; i++) {
                uip_periodic(i);
                if (uip_len > 0) {
                    uip_arp_out();
                    dm9051_tx(uip_buf, uip_len);
                }
            }
            if (timer_expired(&arp_timer)) {
                timer_reset(&arp_timer);
                uip_arp_timer();
            }
        }
    }
}
