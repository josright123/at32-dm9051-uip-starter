# AT32F413 + DM9051 + uIP 起始包（Keil MDK）

不用等接腳資訊就能先放進工程的部分，我先寫好了。接腳確定後，
只需要補 `user/board_config.h` 裡標 TODO 的地方，其餘不用改。

## 內容
- `user/board_config.h` — 唯一要你填的檔案：SPI 是哪一組、CS/INT/RST 接腳、IP、MAC
- `user/dm9051.h` / `user/dm9051.c` — DM9051 輪詢式驅動（暫存器讀寫、初始化、收發封包）
  暫存器設定參考 aozima/dm9051 開源驅動（Apache-2.0），拿掉 RT-Thread 相依，
  只靠 `board_config.h` 提供的 SPI/GPIO/延遲函式。先用輪詢、不用 INT，通了再加中斷。
- `user/uip-conf.h` — uIP 設定（4 條連線、buffer 1500、掛 hello-world 應用）
- `user/clock-arch.h` / `user/clock-arch.c` — uIP 計時，接 SysTick 毫秒計數
- `user/main_uip_example.c` — 主迴圈範例：收封包 → uip_input → 送出；0.5 秒 periodic、10 秒 ARP

## 放進 Keil 工程
1. 把 `user/` 五個檔案加進工程，並把 uIP 倉庫的 `uip/`、`apps/hello-world/`
   加進 Include Paths。
2. uIP 核心要編譯的檔案：`uip.c`、`uip_arp.c`、`psock.c`、`timer.c`，
   加上 `apps/hello-world/hello-world.c`。
3. 填 `board_config.h` 的 TODO（SPI 初始化、CS/RST GPIO、毫秒延遲）。
   SPI 設定：主模式、8-bit、MSB first、mode 0（CPOL=0, CPHA=0）、先 ≤10 MHz。
4. SysTick 每 1 ms 呼叫一次 `clock_tick_1ms()`（或把計數改接你現有的 tick）。

## 驗證順序（不要跳步）
1. `dm9051_read_id()` 回傳 `0x90510A46` → SPI 通了。讀不到先查 CS、mode、接線。
2. `dm9051_link_up()` 為真 → 網路線和 PHY 通了。
3. 電腦 `ping 192.168.1.100`（或你填的 IP）有回應 → uIP + ARP 通了。
4. `telnet <IP> 1000` 看到「Hello. What is your name?」→ 完成。

## 注意
- IP 先用固定 IP，且要跟電腦同網段、不跟其他裝置衝突；MAC 先用範例值，
  同一網路不要有第二台用同一個。
- uIP 1.0 原始碼較舊，學習與原型適合，產品化需另外評估。
