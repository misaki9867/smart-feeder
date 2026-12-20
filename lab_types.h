// lab_types.h - 兼容定义 bool 类型 (C89 / C99 都能用)
//
// 原因: driverlib 的 gpio.h / ssi.h / sysctl.h 里用了 bool 类型,
//       而 TI 编译器在 C89 模式下 <stdbool.h> 不会定义 bool。
// 做法: 先尝试用标准 <stdbool.h>; 如果它没定义 bool (C89),
//       就自己 typedef 一个 bool。已加 ifndef 保护, 不会重复定义。
#ifndef LAB_TYPES_H
#define LAB_TYPES_H

#include <stdbool.h>
#include <stdint.h>           // 提供 uint32_t / uint16_t / uint8_t (driverlib 头文件要用)

#ifndef bool
typedef unsigned char bool;
#endif

#ifndef true
#define true 1
#endif

#ifndef false
#define false 0
#endif

#endif
