#pragma once
/* mp_clock_flip.h — 锁屏时钟样式 6「翻页时钟」（Flip Clock，1-bit 墨水屏版）。
 *
 * 参考 FlipFlow 翻页时钟的视觉语言：两张黑色圆角翻页卡片（时 / 分），
 * 卡片中央一道白色铰链缝把数字上下一分为二，数字用白色大字反向绘出。
 * 墨水屏特性适配：
 *   - 不显示秒针（只在分钟变化时重绘，天然省电）；
 *   - 纯 1-bit 高对比：实心黑卡 + 白字 + 白色铰链缝，无灰阶、无动效；
 *   - 顶栏小字显示 AM/PM、月/日、星期与电池，底部提示条与其它表盘一致。
 */
#include <stdbool.h>
#include <stdint.h>

/* 把翻页时钟画进 250x122 逻辑帧（调用方保证帧缓冲为空白）。 */
void mp_clock_flip_render(uint8_t *fb, uint8_t hour, uint8_t min,
                          uint16_t year, uint8_t month, uint8_t day, uint8_t week,
                          uint8_t battery, uint8_t battery_valid, uint8_t charging,
                          bool hour12, bool is_preview);
