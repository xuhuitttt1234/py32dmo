---
description: 生成工业级 BSP 驱动模块（头文件 + 源文件），并自动注册到 eide.yml 和 Project.uvprojx
---

用户要求创建一个新的嵌入式 BSP 驱动模块，模块名为：$ARGUMENTS

请严格按照以下工业级规范完成所有步骤：

## 步骤 1：确定路径
- 头文件：`../User/<模块名>/bsp_<模块名>.h`
- 源文件：`../User/<模块名>/bsp_<模块名>.c`
- 路径基准：工作区根目录为 `d:\BaiduSyncdisk\PY32Dmo\系统心跳 + 多任务并行基础`

## 步骤 2：生成头文件
工业级头文件规范：
- 头文件保护宏 `#ifndef __BSP_<MODULE>_H`
- `#include "py32f0xx_hal.h"` + `#include <stdint.h>`
- 分节注释：配置区 / 类型定义 / 回调类型 / 公共 API
- 定义事件回调类型：`typedef void (*<MODULE>_EventCb_t)(uint8_t evt);`
- 声明：`BSP_<MODULE>_Init(void)` / `<MODULE>_RegisterCallback(cb)` / `<MODULE>_Process(void)`
- 所有宏加 `U` 后缀（`10U` 而非 `10`）

## 步骤 3：生成源文件
工业级源文件规范：
- 私有数据全部 `static`，不暴露任何全局变量
- 私有函数全部 `static`，命名用小写下划线
- 公共 API 放在文件末尾，与私有部分用注释分节
- 回调分发：`if (s_cb != NULL) { s_cb(evt); }`
- 不引用任何其他 BSP 模块（零横向依赖）
- 无 `ToggleLed`、无 `UART_Send_Data` 等业务代码

## 步骤 4：注册到 eide.yml
在 `d:\BaiduSyncdisk\PY32Dmo\系统心跳 + 多任务并行基础\MDK-Project\.eide\eide.yml` 的 `BSP` 组中追加：
```yaml
        - path: ../User/<模块名>/bsp_<模块名>.c
```

## 步骤 5：注册到 Project.uvprojx
在 `d:\BaiduSyncdisk\PY32Dmo\系统心跳 + 多任务并行基础\MDK-Project\Project.uvprojx` 的 `<Group><GroupName>BSP</GroupName>` 内追加：
```xml
            <File>
              <FileName>bsp_<模块名>.c</FileName>
              <FileType>1</FileType>
              <FilePath>..\User\<模块名>\bsp_<模块名>.c</FilePath>
            </File>
```

## 步骤 6：完成后输出
- 列出创建/修改的文件路径
- 告知用户：在 `task_xxx.c` 中调用 `<MODULE>_RegisterCallback(on_event)` 注册业务回调
- 告知用户：定时器中调用 `<MODULE>_Process()` 驱动扫描
