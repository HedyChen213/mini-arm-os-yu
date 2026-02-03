#include <stdint.h>
#include "reg.h"

#define USART_FLAG_TXE	((uint16_t) 0x0080)

// 01 test
static char greet[] = "Hello World!\n";

void print_str(const char *str)
{
	while (*str) {
		while (!(*(USART2_SR) & USART_FLAG_TXE));
		*(USART2_DR) = (*str & 0xFF);
		str++;
	}
}

// 計算 PCLK1
#define HSI_VALUE 8000000UL
#define HSE_VALUE 8000000UL  // 如果板子外部晶振不是 8MHz，改這裡

static uint32_t ahb_prescaler(uint32_t hpre)
{
    // hpre is 4-bit value (CFGR[7:4])
    if ((hpre & 0x8U) == 0) return 1; // 0xxx => /1
    switch (hpre) {
        case 0x8: return 2;
        case 0x9: return 4;
        case 0xA: return 8;
        case 0xB: return 16;
        case 0xC: return 64;
        case 0xD: return 128;
        case 0xE: return 256;
        case 0xF: return 512;
        default:  return 1;
    }
}

static uint32_t apb_prescaler(uint32_t ppre)
{
    // ppre is 3-bit value (CFGR[10:8])
    if ((ppre & 0x4U) == 0) return 1; // 0xx => /1
    switch (ppre) {
        case 0x4: return 2;
        case 0x5: return 4;
        case 0x6: return 8;
        case 0x7: return 16;
        default:  return 1;
    }
}

static uint32_t get_sysclk_hz(void)
{
    uint32_t cfgr = *RCC_CFGR;
    uint32_t sws  = (cfgr >> 2) & 0x3U;   // SWS[1:0]

    if (sws == 0x0) {
        // HSI used as system clock
        return HSI_VALUE;
    } else if (sws == 0x1) {
        // HSE used as system clock
        return HSE_VALUE;
    } else if (sws == 0x2) {
        // PLL used as system clock
        // 需要用到 PLL 設定：PLLSRC, PLLXTPRE, PLLMUL (都在 CFGR)
        uint32_t pllmul_bits = (cfgr >> 18) & 0xFU;   // PLLMUL[3:0]
        uint32_t pllmul = (pllmul_bits <= 0xD) ? (pllmul_bits + 2U) : 16U; // F1: 0000=×2 ... 1101=×16 (常用範圍)

        uint32_t pllsrc = (cfgr >> 16) & 0x1U;       // PLLSRC
        uint32_t pllxtpre = (cfgr >> 17) & 0x1U;     // PLLXTPRE (HSE/2)

        uint32_t pll_in;
        if (pllsrc == 0) {
            // HSI/2
            pll_in = HSI_VALUE / 2U;
        } else {
            // HSE or HSE/2
            pll_in = (pllxtpre ? (HSE_VALUE / 2U) : HSE_VALUE);
        }
        return pll_in * pllmul;
    } else {
        // reserved
        return HSI_VALUE;
    }
}

uint32_t get_pclk1_hz(void)
{
    uint32_t cfgr = *RCC_CFGR;

    uint32_t sysclk = get_sysclk_hz();

    uint32_t hpre  = (cfgr >> 4) & 0xFU;   // HPRE[3:0]
    uint32_t ppre1 = (cfgr >> 8) & 0x7U;   // PPRE1[2:0]

    uint32_t hclk  = sysclk / ahb_prescaler(hpre);
    uint32_t pclk1 = hclk   / apb_prescaler(ppre1);

    return pclk1;
}

// int 轉成 string 輸出
static void puts_u32(uint32_t v)
{
    char buf[11];              // uint32_t 最大 10 位數 + '\0'
    int i = 0;

    if (v == 0) {
        puts("0");
        return;
    }

    while (v > 0 && i < 10) {
        buf[i++] = '0' + (v % 10);
        v /= 10;
    }
    buf[i] = '\0';

    // buf 目前是反過來的，倒序輸出
    while (i > 0) {
        while (!(*USART2_SR & USART_FLAG_TXE));
        *USART2_DR = (uint8_t)buf[--i];
    }
}

// 輸出字串
int puts(const char *str)
{
	while (*str) {
		while (!(*(USART2_SR) & USART_FLAG_TXE));  // 傳送暫存器空
		// *(USART2_DR) = *str++ & 0xFF;
		*(USART2_DR) = (uint8_t)*str++;   // 等同

	}
	return 0;
}

void main(void)
{	
	// 開啟 AFIO + GPIOA 的時脈
	// *(RCC_APB2ENR) |= (uint32_t) (0x00000001 | 0x00000004);
	// 另一種(1<<n) 的寫法:
	*RCC_APB2ENR |= (1U<<0) | (1U<<2);
	// 開啟 USART2
	// *(RCC_APB1ENR) |= (uint32_t) (0x00020000);
	*(RCC_APB1ENR) |= (1U<<17);

	/* USART2 Configuration */
	*(GPIOA_CRL) = 0x00004B00;
	*(GPIOA_CRH) = 0x44444444;

	// *(USART2_CR1) = 0x0000000C;
	// *(USART2_CR1) |= 0x2000;

	/* USART BBR 設定 baud rate（擇一） */
	*USART2_BRR = 0x0045;  // 若 PCLK1=8MHz, 115200
	// *USART2_BRR = 0x0138;    // 若 PCLK1=36MHz, 115200

	*(USART2_CR1) = (1U<<2) | (1U<<3);  // Enable RX + TX (開UE & RE)
	*(USART2_CR1) |= (1U<<13);   // UE = 1
	puts("Hello World!\n");

	// 調用計算 PCLK1
	uint32_t pclk1 = get_pclk1_hz();
	puts("PCLK1=");
	puts_u32(pclk1);

	puts("\n");

	while (1);
}
