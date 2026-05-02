# UART2 交互协议说明

**硬件**：PY32F030，UART2，波特率见 BSP 配置  
**协议类型**：Modbus RTU 从站  
**从站地址**：0x01  
**通信方式**：主机（Modbus Master）发请求，从站响应；从站不主动上报

---

## 1. 帧格式（Modbus RTU）

### 请求帧（主机 → 从站）

```
 偏移  字节数  字段
  0      1    ADDR   = 从站地址（0x01）
  1      1    FC     = 功能码
  2    N      DATA   = 数据区（长度由功能码决定）
 2+N    2    CRC    = CRC16-Modbus，小端序（低字节在前）
                      覆盖范围：ADDR ~ DATA 末字节
```

### 正常响应帧（从站 → 主机）

```
 偏移  字节数  字段
  0      1    ADDR   = 从站地址（回显）
  1      1    FC     = 功能码（回显）
  2    N      DATA   = 响应数据
 2+N    2    CRC    = CRC16-Modbus，小端序
```

### 异常响应帧（从站 → 主机）

当请求非法时，从站返回异常帧：

```
 偏移  字节数  字段
  0      1    ADDR      = 从站地址
  1      1    FC|0x80   = 功能码 OR 0x80（高位置 1 表示异常）
  2      1    EXC_CODE  = 异常码
  3      2    CRC
```

> **帧边界检测**：无帧头/帧尾，依靠 UART IDLE 中断判断帧结束。  
> **校验算法**：CRC16-Modbus，多项式 0x8005（反转 0xA001），初值 0xFFFF。

---

## 2. 寄存器表

从站维护 16 个保持寄存器（Holding Register），Modbus 地址 0x0000 ~ 0x000F。

| Modbus 地址 | 说明 | 初始值 |
|-------------|------|--------|
| 0x0000 | 寄存器 0 | 0x0000 |
| 0x0001 | 寄存器 1 | 0x0000 |
| ...    | ...       | ...    |
| 0x000F | 寄存器 15 | 0x0000 |

> 寄存器含义由上层业务定义；固件提供 `uart2_reg_get(idx)` / `uart2_reg_set(idx, val)` 供其他任务访问。

---

## 3. 功能码列表

| FC   | 名称 | 描述 |
|------|------|------|
| 0x03 | Read Holding Registers | 批量读保持寄存器 |
| 0x06 | Write Single Register  | 写单个保持寄存器 |

---

## 4. 功能码详解

### 0x03 — Read Holding Registers

**请求 DATA（4 字节）**：

```
 [StartAddr_H][StartAddr_L][Qty_H][Qty_L]
```

| 字段 | 说明 |
|------|------|
| StartAddr | 起始寄存器地址（0x0000 ~ 0x000F）|
| Qty       | 读取数量（1 ~ 16，且 StartAddr+Qty ≤ 16）|

**响应 DATA**：

```
 [ByteCount][Reg0_H][Reg0_L]...[RegN_H][RegN_L]
```

ByteCount = Qty × 2（字节数）

**示例**：读地址 0x0002 起的 3 个寄存器（值分别为 0x0001, 0x0002, 0x0003）

```
请求：01 03 00 02 00 03 [CRC_L CRC_H]
响应：01 03 06 00 01 00 02 00 03 [CRC_L CRC_H]
```

**异常条件**：

| 条件 | 异常码 |
|------|--------|
| Qty=0，或 Qty>16，或 StartAddr+Qty>16 | 0x02（非法数据地址）|

---

### 0x06 — Write Single Register

**请求 DATA（4 字节）**：

```
 [RegAddr_H][RegAddr_L][Value_H][Value_L]
```

| 字段 | 说明 |
|------|------|
| RegAddr | 寄存器地址（0x0000 ~ 0x000F）|
| Value   | 写入值（16 位无符号数）|

**响应 DATA（4 字节）**：回显请求 DATA（Modbus 标准）

**示例**：向地址 0x0005 写入 0x1234

```
请求：01 06 00 05 12 34 [CRC_L CRC_H]
响应：01 06 00 05 12 34 [CRC_L CRC_H]
```

**异常条件**：

| 条件 | 异常码 |
|------|--------|
| RegAddr ≥ 16 | 0x02（非法数据地址）|

---

## 5. 异常码速查

| 异常码 | Modbus 定义 | 触发条件 |
|--------|-------------|----------|
| 0x02   | Illegal Data Address | 地址越界 |
| 0x03   | Illegal Data Value   | 参数值非法（本实现暂未使用）|

---

## 6. 帧格式配置参数（ProtoCfg_t）

> 对应源文件：`User/protocol/uart2_protocol.c` → `s_cfg`

| 参数 | 值 | 说明 |
|------|----|------|
| `req_sof` | `0x00` | 无帧头（Modbus 标准）|
| `rsp_sof` | `0x00` | 无响应帧头 |
| `addr_pos` | `0` | 地址在帧首 |
| `fc_pos` | `1` | 功能码偏移 |
| `len_pos` | `0xFF` | **无长度字段**，帧长由 IDLE 中断决定 |
| `len_size` | — | len_pos=0xFF 时不生效 |
| `len_be` | — | len_pos=0xFF 时不生效 |
| `data_pos` | `2` | 数据区起始偏移 |
| `chk_type` | `CRC16` | CRC16-Modbus，小端序 |
| `chk_from` | `0` | 校验从 ADDR 起算 |
| `self_addr` | `0x01` | 从站地址 |
| `max_data` | `64` | 数据区最大字节数 |

---

## 7. CRC16 计算说明

Modbus RTU 使用 **CRC16-Modbus**：

- 多项式：0x8005（反转形式 0xA001）
- 初值：0xFFFF
- 输入/输出：不取反
- 字节序：**小端**（低字节在前传输）

Python 验证示例（读 3 个寄存器请求）：
```python
import struct
data = bytes([0x01, 0x03, 0x00, 0x02, 0x00, 0x03])
crc = 0xFFFF
for b in data:
    crc ^= b
    for _ in range(8):
        crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
print(hex(crc))         # CRC 值
print(struct.pack('<H', crc).hex())  # 小端字节序
```
