---
description: 将指定源文件添加到 eide.yml 和 Project.uvprojx 的指定分组中
---

用户要求将文件加入工程，参数为：$ARGUMENTS
（格式：相对路径 组名，例如 `../User/tasks/task_foo.c Tasks` 或 `../User/adc/bsp_adc.c BSP`）

请完成以下步骤：

## 步骤 1：解析参数
- 参数1：文件相对路径（相对于 eide.yml 中的格式，如 `../User/tasks/task_foo.c`）
- 参数2：组名（`Tasks` / `BSP` / `User` / `OS` / `Common` / `proto` 或其他已有组）
- 从路径推导文件名（取最后一段，如 `task_foo.c`）
- 将正斜杠路径转换为反斜杠供 uvprojx 使用（`../` → `..\`）

## 步骤 2：读取并修改 eide.yml
文件：`d:\BaiduSyncdisk\PY32Dmo\串口   多任务异步\MDK-Project\.eide\eide.yml`

- 如果 `name: <组名>` 的组已存在，在其 `files:` 列表末尾追加：
  ```yaml
          - path: <文件路径>
  ```
- 如果组不存在，在 `virtualFolder.folders` 末尾（PY32F0xx_HAL_Driver 组之前）新增：
  ```yaml
      - name: <组名>
        files:
          - path: <文件路径>
        folders: []
  ```
注意：先检查文件路径是否已存在，避免重复添加。

## 步骤 3：读取并修改 Project.uvprojx
文件：`d:\BaiduSyncdisk\PY32Dmo\串口   多任务异步\MDK-Project\Project.uvprojx`

- 如果 `<GroupName><组名></GroupName>` 已存在，在其 `<Files>` 内末尾追加：
  ```xml
              <File>
                <FileName><文件名></FileName>
                <FileType>1</FileType>
                <FilePath><反斜杠路径></FilePath>
              </File>
  ```
- 如果组不存在，在 BSP 组的 `<Group>` 标签之前插入整个新组：
  ```xml
          <Group>
            <GroupName><组名></GroupName>
            <Files>
              <File>
                <FileName><文件名></FileName>
                <FileType>1</FileType>
                <FilePath><反斜杠路径></FilePath>
              </File>
            </Files>
          </Group>
  ```
注意：先检查文件是否已存在，避免重复添加。

## 步骤 4：输出结果
确认两个文件均已修改，提示用户在 Keil 和 VS Code（EIDE）中重新编译。
