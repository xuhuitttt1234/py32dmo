#ifndef __OS_ASSERT_H__
#define __OS_ASSERT_H__

/*
 * os_assert.h — 断言宏
 *
 * 独立模块，无任何平台依赖。
 * os_list.h / os_port.h / mic_os.h 均可单独引用。
 *
 * Error_Handler() 由各平台的 os_port.c 实现，此处仅做前向声明。
 */

void Error_Handler(void);   /* 实现在 os_port.c，链接时解析 */

/**
 * OS_ASSERT(expr)
 * expr 为假时调用 Error_Handler()，触发复位或死机。
 * 建议用于：
 *   - ringbuf size 必须是 2 的幂
 *   - 定时器/任务指针非空检查
 *   - 移植层初始化返回值检查
 */
#define OS_ASSERT(expr) \
    do { if (!(expr)) { Error_Handler(); } } while(0)

#endif /* __OS_ASSERT_H__ */
