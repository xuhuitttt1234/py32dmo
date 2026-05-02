---
description: 生成工业级软件定时器任务模块（头文件 + 源文件），并自动注册到工程文件和 main.c
---

用户要求创建一个新的任务模块，参数为：$ARGUMENTS
（格式：任务名 [周期ms]，例如 `uart3 500` 或 `sensor`）

请严格按照以下工业级规范完成所有步骤：

## 步骤 1：解析参数
- 第一个参数：任务名（如 `uart3`、`sensor`、`modbus`）
- 第二个参数（可选）：定时周期 ms，默认 1000

## 步骤 2：生成头文件
路径：`d:\BaiduSyncdisk\PY32Dmo\系统心跳 + 多任务并行基础\User\tasks\task_<名称>.h`
```c
#ifndef __TASK_<NAME>_H
#define __TASK_<NAME>_H
void task_<名称>_init(void);
#endif
```

## 步骤 3：生成源文件
路径：`d:\BaiduSyncdisk\PY32Dmo\系统心跳 + 多任务并行基础\User\tasks\task_<名称>.c`

工业级规范：
- 顶部配置区：`#define <NAME>_INTERVAL_MS  <周期>U`
- 使用 `os_timer_t`（软件定时器），不使用 Protothread 任务
- 变量命名：`static os_timer_t s_timer;` / `static char s_buf[N];`
- 回调命名：`static void on_timer(void *t, void *ptr)`
- 周期使用 `OS_MS_TO_TICK(<NAME>_INTERVAL_MS)`
- `init` 函数：`os_timer_create` + `os_timer_start(..., 1, 0)`（循环，不立即触发）
- `on_timer` 中留 `/* TODO: 在此添加业务逻辑 */` 注释

## 步骤 4：注册到 eide.yml
在 `Tasks` 组追加：`- path: ../User/tasks/task_<名称>.c`

## 步骤 5：注册到 Project.uvprojx
在 `<GroupName>Tasks</GroupName>` 组内追加对应 `<File>` 节点。

## 步骤 6：注册到 main.c
在 `d:\BaiduSyncdisk\PY32Dmo\系统心跳 + 多任务并行基础\User\main.c` 中：
- 添加 `#include "tasks/task_<名称>.h"`
- 在 `os_init()` 之后添加 `task_<名称>_init();`

## 步骤 7：输出摘要
列出所有新建和修改的文件，提示用户在 `on_timer` 中填写业务逻辑。
