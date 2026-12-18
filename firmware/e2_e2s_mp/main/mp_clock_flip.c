/* mp_clock_flip.c — 锁屏时钟样式 6「翻页时钟」（Flip Clock，1-bit 墨水屏版）。
 *
 * 画面（250x122，1 = 墨）：
 *   y 0..15   顶栏：AM/PM、月/日、星期（12 px 点阵）+ 右上电池图标
 *   y 17..98  两张 112x82 黑色圆角翻页卡片：左「时」右「分」，
 *             中缝白线 + 左右铰链缺口 + 白色 78 px 数字（无秒针）
 *   gap       两卡之间两颗 4x4 翻页冒号点
 *   y 105..   非预览时底部一行操作提示
 * 只在小时/分钟变化时整屏重绘，墨水屏零刷新负担。
 */
#include "mp_clock_flip.h"

#include <stdio.h>

#include "gfx.h"
#include "mp_font.h"

#define FLIP_CARD_Y      17
#define FLIP_CARD_H      82
#define FLIP_CARD_W      112
#define FLIP_CARD_X0     7
#define FLIP_CARD_X1     131
#define FLIP_SEAM_Y      (FLIP_CARD_Y + FLIP_CARD_H / 2)

/* 数字基线：让 78 px 数字的墨迹（约 59 px 高）在卡片里上下居中。 */
#define FLIP_DIGIT_BASE  (FLIP_CARD_Y + 69)
/* 78 px 等宽数字：单字 advance = 52 px；两个字 = 104 px，卡片内左右各留 4 px。 */
#define FLIP_DIGIT_ADV   52
#define FLIP_DIGIT_X(card_x)  ((card_x) + ((FLIP_CARD_W) - (FLIP_DIGIT_ADV) * 2) / 2)

/* 轻量圆角矩形填充（与 mp_custom.c 中 rrect_fill 同形，避免跨文件静态依赖）。 */
static void flip_rrect_fill(uint8_t *fb, int x, int y, int w, int h, int black)
{
    if (w <= 0 || h <= 0) {
        return;
    }
    if (w < 4 || h < 4) {
        gfx_rect(fb, x, y, w, h, black);
        return;
    }
    gfx_hline(fb, x + 1, x + w - 2, y, black);
    for (int j = 1; j < h - 1; j++) {
        gfx_hline(fb, x, x + w - 1, y + j, black);
    }
    gfx_hline(fb, x + 1, x + w - 2, y + h - 1, black);
}

/* 顶栏右侧电池：24x12 描边 + 2x5 正极帽 + 按比例黑芯。 */
static void flip_battery(uint8_t *fb, int x, int y, uint8_t pct, uint8_t valid)
{
    gfx_frame(fb, x, y, 24, 12, 1);
    gfx_rect(fb, x + 24, y + 4, 2, 5, 1);
    if (!valid) {
        return;
    }
    if (pct > 100u) {
        pct = 100u;
    }
    int inner_w = 24 - 4;
    int fill_w = (inner_w * (int)pct + 50) / 100;
    if (pct > 0u && fill_w == 0) {
        fill_w = 1;
    }
    if (fill_w > 0) {
        gfx_rect(fb, x + 2, y + 2, fill_w, 12 - 4, 1);
    }
}

/* 一张翻页卡片：黑色圆角实心 + 白色数字 + 白色铰链缝与缺口。 */
static void flip_card(uint8_t *fb, int card_x, uint8_t value)
{
    char digits[3];
    snprintf(digits, sizeof(digits), "%02u", (unsigned)(value % 100u));

    flip_rrect_fill(fb, card_x, FLIP_CARD_Y, FLIP_CARD_W, FLIP_CARD_H, 1);

    /* 白色大数字（在黑色卡片上以 white=0 反白绘制）。 */
    mp_gfx_text_color(fb, &Inter_Flip_78, FLIP_DIGIT_X(card_x), FLIP_DIGIT_BASE,
                      digits, 0);

    /* 中央铰链缝：一条 1 px 白线贯穿卡片，两侧各留 2 px 缺口模拟转轴。 */
    gfx_hline(fb, card_x, card_x + FLIP_CARD_W - 1, FLIP_SEAM_Y, 0);
    gfx_rect(fb, card_x, FLIP_SEAM_Y - 1, 2, 3, 0);
    gfx_rect(fb, card_x + FLIP_CARD_W - 2, FLIP_SEAM_Y - 1, 2, 3, 0);

    /* 卡片底部再点两处白点，像翻页卡片下方的托脚（更接近实体翻页钟）。 */
    gfx_rect(fb, card_x + 10, FLIP_CARD_Y + FLIP_CARD_H - 3, 8, 1, 0);
    gfx_rect(fb, card_x + FLIP_CARD_W - 18, FLIP_CARD_Y + FLIP_CARD_H - 3, 8, 1, 0);
}

void mp_clock_flip_render(uint8_t *fb, uint8_t hour, uint8_t min,
                          uint16_t year, uint8_t month, uint8_t day, uint8_t week,
                          uint8_t battery, uint8_t battery_valid, uint8_t charging,
                          bool hour12, bool is_preview)
{
    (void)year;
    (void)charging;
    static const char *const k_wk[8] = {
        "", "周一", "周二", "周三", "周四", "周五", "周六", "周日"
    };
    uint8_t hh = hour % 24u;
    uint8_t mi = min % 60u;
    uint8_t show_h = hh;                 /* 时钟显示小时（12 小时制下 1..12） */
    const char *ampm = "24H";
    if (hour12) {
        uint8_t h12 = (uint8_t)(hh % 12u);
        show_h = (h12 == 0u) ? 12u : h12;
        ampm = (hh < 12u) ? "AM" : "PM";
    }
    uint8_t mo = (month >= 1u && month <= 12u) ? month : 1u;
    uint8_t dy = (day >= 1u && day <= 31u) ? day : 1u;
    uint8_t wk = (week >= 1u && week <= 7u) ? week : 1u;

    /* ---------- 顶栏：AM/PM + 月/日 + 星期 + 电池 ---------- */
    char top[40];
    snprintf(top, sizeof(top), "%s %02u/%02u %s",
             ampm, (unsigned)mo, (unsigned)dy, k_wk[wk]);
    mp_utf8_draw_px(fb, 8, 2, top, 12, 180, 1);
    flip_battery(fb, 214, 3, battery, battery_valid);

    /* ---------- 两张翻页卡片：时 / 分 ---------- */
    flip_card(fb, FLIP_CARD_X0, show_h);
    flip_card(fb, FLIP_CARD_X1, mi);

    /* ---------- 中间两颗翻页冒号点 ---------- */
    gfx_rect(fb, 123, 44, 4, 4, 1);
    gfx_rect(fb, 123, 64, 4, 4, 1);

    /* ---------- 底部提示（预览时由设置页覆盖条盖住底部） ---------- */
    if (!is_preview) {
        mp_utf8_draw_center_px(fb, 106, "◀换表盘 ▶壁纸 长按▶解锁", 10, 1);
    }
}
