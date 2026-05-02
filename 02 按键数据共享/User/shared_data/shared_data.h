#ifndef __SHARED_DATA_H
#define __SHARED_DATA_H

#include <stdint.h>

/* ================================================================
 * 共享变量
 *   g_val1 — 由 KEY1 / KEY2 控制
 *   g_val2 — 由 KEY3 / KEY4 控制
 * ================================================================ */
extern int16_t g_val1;
extern int16_t g_val2;

void SharedData_Init(void);

#endif /* __SHARED_DATA_H */
