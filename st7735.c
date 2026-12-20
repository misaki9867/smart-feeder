// st7735.c - ST7735 LCD (128x160) ���� (��д, ����ʵ��Ҫ��)
//
// ʹ�� TM4C123GXL �� SSI0 (SPI) �� ST7735 ͨ��:
//   ����: SCK=PA2, MOSI=PA5 (SSI0), CS=PA3, DC=PB6, RST=PB7
// ����"��ͼ"�������ն����Ϊ: ���ô��� (set_window) + ������д������ɫ��
// д���� = ���ֿ����, �Ѷ�Ӧ���ص��ǰ��ɫ��
#include "st7735.h"
#include "delay.h"
#include "font5x7.h"
#include "lab_types.h"           // ���ݶ��� bool, ������ hw_types.h / driverlib ֮ǰ
#include "inc/hw_types.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/ssi.h"
#include "driverlib/sysctl.h"
#include "inc/hw_memmap.h"

// ===== ���Ŷ��� (�뻻����ֻ������) =====
#define LCD_CS_PORT    GPIO_PORTA_BASE
#define LCD_CS_PIN     GPIO_PIN_3
#define LCD_DC_PORT    GPIO_PORTB_BASE
#define LCD_DC_PIN     GPIO_PIN_6
#define LCD_RST_PORT   GPIO_PORTB_BASE
#define LCD_RST_PIN    GPIO_PIN_7
#define LCD_SCK_PIN    GPIO_PIN_2     // PA2 -> SSI0Clk
#define LCD_MOSI_PIN   GPIO_PIN_5     // PA5 -> SSI0Tx

// ========== �ײ�: SPI ��һ���ֽ� ==========
static void spi_write8(uint8_t dat)
{
    SSIDataPut(SSI0_BASE, (uint32_t)dat);
    while (SSIBusy(SSI0_BASE)) { }     // �ȷ������
}

// ========== �ײ�: ������ / ������ ==========
// DC=0 ʱ���͵���"����", DC=1 ʱ���͵���"����"
static void lcd_write_cmd(uint8_t cmd)
{
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, 0);          // CS ����ѡ��
    GPIOPinWrite(LCD_DC_PORT, LCD_DC_PIN, 0);          // DC=0 ����
    spi_write8(cmd);
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, LCD_CS_PIN); // CS ����
}

static void lcd_write_data(uint8_t dat)
{
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, 0);
    GPIOPinWrite(LCD_DC_PORT, LCD_DC_PIN, LCD_DC_PIN); // DC=1 ����
    spi_write8(dat);
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, LCD_CS_PIN);
}

// ========== ����д�봰�� (��������) ==========
static void lcd_set_window(int x0, int y0, int x1, int y1)
{
    lcd_write_cmd(0x2A);                      // CASET: ��(��)��Χ
    lcd_write_data((uint8_t)(x0 >> 8)); lcd_write_data((uint8_t)x0);
    lcd_write_data((uint8_t)(x1 >> 8)); lcd_write_data((uint8_t)x1);

    lcd_write_cmd(0x2B);                      // RASET: ��(��)��Χ
    lcd_write_data((uint8_t)(y0 >> 8)); lcd_write_data((uint8_t)y0);
    lcd_write_data((uint8_t)(y1 >> 8)); lcd_write_data((uint8_t)y1);

    lcd_write_cmd(0x2C);                      // RAMWR: ׼��д�Դ�
}

// ========== ��ʼ�� ==========
void st7735_init(void)
{
    /* 1) ������ʱ�� */
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI0);

    /* 2) CS/DC/RST ����ͨ GPIO ��� */
    GPIOPinTypeGPIOOutput(LCD_CS_PORT, LCD_CS_PIN);
    GPIOPinTypeGPIOOutput(LCD_DC_PORT, LCD_DC_PIN);
    GPIOPinTypeGPIOOutput(LCD_RST_PORT, LCD_RST_PIN);

    /* 3) SSI0: PA2=SCK, PA5=MOSI, 8MHz, SPI ģʽ0 */
    GPIOPinConfigure(GPIO_PA2_SSI0CLK);
    GPIOPinConfigure(GPIO_PA5_SSI0TX);
    GPIOPinTypeSSI(GPIO_PORTA_BASE, LCD_SCK_PIN | LCD_MOSI_PIN);
    SSIConfigSetExpClk(SSI0_BASE, SysCtlClockGet(),
                       SSI_FRF_MOTO_MODE_0, SSI_MODE_MASTER,
                       SysCtlClockGet() / 20, 8);   // 4MHz, 8bit (long dupont wires: noise margin)
    SSIEnable(SSI0_BASE);

    /* 4) Ӳ����λ: RST ���� 50ms, ������ */
    GPIOPinWrite(LCD_RST_PORT, LCD_RST_PIN, 0);
    delay_ms(50);
    GPIOPinWrite(LCD_RST_PORT, LCD_RST_PIN, LCD_RST_PIN);
    delay_ms(50);

    /* 5) ��ʼ���������� (���� ST7735 �����ֲ�) */
    lcd_write_cmd(0x01); delay_ms(150);              // SWRESET ������λ
    lcd_write_cmd(0x11); delay_ms(120);              // SLPOUT �˳�˯��

    lcd_write_cmd(0xB1);                             // FRMCTR1 ֡�ʿ���
    lcd_write_data(0x05); lcd_write_data(0x3C); lcd_write_data(0x3C);

    lcd_write_cmd(0xB2);                             // FRMCTR2
    lcd_write_data(0x05); lcd_write_data(0x3C); lcd_write_data(0x3C);

    lcd_write_cmd(0xB3);                             // FRMCTR3
    lcd_write_data(0x05); lcd_write_data(0x3C); lcd_write_data(0x3C);
    lcd_write_data(0x05); lcd_write_data(0x3C); lcd_write_data(0x3C);

    lcd_write_cmd(0xB4); lcd_write_data(0x03);       // INVCTR

    lcd_write_cmd(0xC0);                             // PWCTR1 ��Դ����
    lcd_write_data(0xA2); lcd_write_data(0x02); lcd_write_data(0x84);

    lcd_write_cmd(0xC1); lcd_write_data(0xC5);       // PWCTR2

    lcd_write_cmd(0xC2);                             // PWCTR3
    lcd_write_data(0x0A); lcd_write_data(0x00);

    lcd_write_cmd(0xC3);                             // PWCTR4
    lcd_write_data(0x8A); lcd_write_data(0x2A);

    lcd_write_cmd(0xC4);                             // PWCTR5
    lcd_write_data(0x8A); lcd_write_data(0xEE);

    lcd_write_cmd(0xC5); lcd_write_data(0x0E);       // VMCTR1

    lcd_write_cmd(0xC6); lcd_write_data(0x00);       // VMCTR2

    lcd_write_cmd(0x36); lcd_write_data(0x00);       // MADCTL ɨ�跽��
    /* ������ߵ�/����, ������� 0x00 �ĳ� 0xC0 �� 0xC8 ���� */

    lcd_write_cmd(0x3A); lcd_write_data(0x05);       // COLMOD RGB565 (16λɫ)

    lcd_write_cmd(0xE0);                             // GMCTRP1 ��Gamma
    lcd_write_data(0x02); lcd_write_data(0x1C); lcd_write_data(0x07); lcd_write_data(0x12);
    lcd_write_data(0x37); lcd_write_data(0x32); lcd_write_data(0x29); lcd_write_data(0x2D);
    lcd_write_data(0x29); lcd_write_data(0x25); lcd_write_data(0x2B); lcd_write_data(0x39);
    lcd_write_data(0x00); lcd_write_data(0x01); lcd_write_data(0x03); lcd_write_data(0x10);

    lcd_write_cmd(0xE1);                             // GMCTRN1 ��Gamma
    lcd_write_data(0x03); lcd_write_data(0x1D); lcd_write_data(0x07); lcd_write_data(0x06);
    lcd_write_data(0x2E); lcd_write_data(0x2C); lcd_write_data(0x29); lcd_write_data(0x2D);
    lcd_write_data(0x2E); lcd_write_data(0x2E); lcd_write_data(0x37); lcd_write_data(0x3F);
    lcd_write_data(0x00); lcd_write_data(0x00); lcd_write_data(0x02); lcd_write_data(0x10);

    lcd_write_cmd(0x29); delay_ms(100);              // DISPON ����ʾ

    st7735_fill_screen(COLOR_BLACK);                 // ����
}

// ========== ������� ==========
void st7735_fill_screen(uint16_t color)
{
    st7735_fill_rect(0, 0, ST7735_W, ST7735_H, color);
}

// ========== ������ (���Ļ�ͼ����) ==========
void st7735_fill_rect(int x0, int y0, int w, int h, uint16_t color)
{
    uint32_t n = (uint32_t)w * (uint32_t)h;

    if (x0 < 0) { w += x0; x0 = 0; }
    if (y0 < 0) { h += y0; y0 = 0; }
    if (w <= 0 || h <= 0) return;

    lcd_set_window(x0, y0, x0 + w - 1, y0 + h - 1);

    /* ���������, ����������д���� (CS ȫ������, һ��д��) */
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, 0);
    GPIOPinWrite(LCD_DC_PORT, LCD_DC_PIN, LCD_DC_PIN);
    {
        uint32_t i;                 /* ����������ǰ��, C89/C99 ������ */
        for (i = 0; i < n; i++) {
            spi_write8((uint8_t)(color >> 8));    // RGB565: ���ֽ��ȷ�
            spi_write8((uint8_t)(color & 0xFF));
        }
    }
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, LCD_CS_PIN);
}

// ========== ��һ���� ==========
static void draw_pixel(int x, int y, uint16_t color)
{
    if (x < 0 || x >= ST7735_W || y < 0 || y >= ST7735_H) return;
    lcd_set_window(x, y, x, y);
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, 0);
    GPIOPinWrite(LCD_DC_PORT, LCD_DC_PIN, LCD_DC_PIN);
    spi_write8((uint8_t)(color >> 8));
    spi_write8((uint8_t)(color & 0xFF));
    GPIOPinWrite(LCD_CS_PORT, LCD_CS_PIN, LCD_CS_PIN);
}

// ========== ��һ���ַ� (5x7 ����) ==========
void st7735_draw_char(int x, int y, char c, uint16_t fg, uint16_t bg)
{
    const unsigned char (*glyph)[7];
    int row, col;

    if (x < 0 || (x + 5) > ST7735_W || y < 0 || (y + 7) > ST7735_H) return;
    if ((unsigned char)c < 32) return;

    glyph = &font5x7[(unsigned char)c - 32];

    for (row = 0; row < 7; row++) {
        unsigned char line = (*glyph)[row];
        for (col = 0; col < 5; col++) {
            uint16_t color = (line & (1u << col)) ? fg : bg;
            draw_pixel(x + col, y + row, color);
        }
    }
}

// ========== ��һ���ַ� ==========
void st7735_draw_string(int x, int y, const char *s, uint16_t fg, uint16_t bg)
{
    while (*s != '\0') {
        st7735_draw_char(x, y, *s, fg, bg);
        x += 6;              // �ַ���5 + ���1
        s++;
    }
}

// ========== ��ֱ�� (DDA �㷨, 1 ����) ==========
void st7735_draw_line(int x0, int y0, int x1, int y1, uint16_t color)
{
    int dx, dy, steps, i;
    float x, y, xinc, yinc;

    dx = x1 - x0; if (dx < 0) dx = -dx;
    dy = y1 - y0; if (dy < 0) dy = -dy;
    steps = (dx > dy) ? dx : dy;
    if (steps == 0) { draw_pixel(x0, y0, color); return; }

    x = (float)x0;
    y = (float)y0;
    xinc = (float)(x1 - x0) / (float)steps;
    yinc = (float)(y1 - y0) / (float)steps;
    for (i = 0; i <= steps; i++) {
        draw_pixel((int)(x + 0.5f), (int)(y + 0.5f), color);
        x += xinc;
        y += yinc;
    }
}

// ========== ��Բ (�е㻭Բ��, 1 ����) ==========
void st7735_draw_circle(int cx, int cy, int r, uint16_t color)
{
    int x, y, d;

    if (r < 0) return;
    x = 0;
    y = r;
    d = 3 - 2 * r;
    while (x <= y) {
        draw_pixel(cx + x, cy + y, color);
        draw_pixel(cx - x, cy + y, color);
        draw_pixel(cx + x, cy - y, color);
        draw_pixel(cx - x, cy - y, color);
        draw_pixel(cx + y, cy + x, color);
        draw_pixel(cx - y, cy + x, color);
        draw_pixel(cx + y, cy - x, color);
        draw_pixel(cx - y, cy - x, color);
        if (d < 0) {
            d = d + 4 * x + 6;
        } else {
            d = d + 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}
