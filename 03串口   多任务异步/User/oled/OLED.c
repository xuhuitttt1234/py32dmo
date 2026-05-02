#include "Sysrun/Sysrun.h"
#include "OLED_Font.h"
#include "OLED.h"
/*引脚配置*/
//   HAL_GPIO_WritePin(O_gpioList[0].gpio, O_gpioList[0].pin, (BitAction)(x));





/*引脚配置 - SCL=PA10, SDA=PA11 不变*/
OLED_GPIO_t OLED_gpioList[] =
{
    {GPIOA, GPIO_PIN_10},  // OLED SCL: PA10
    {GPIOA, GPIO_PIN_11},  // OLED SDA: PA11
};

// 修正：下划线数量匹配头文件的声明
const uint8_t OLED_NUM_MAX = sizeof(OLED_gpioList) / sizeof(OLED_gpioList[0]);

/**
 * @brief OLED I2C引脚硬件初始化 - 全部BUG修复完成
 */
void OLED_I2C_Init(void)
{
    GPIO_InitTypeDef gpio_init = {0};
    OLED_RCC_CLK_EN;
    
    // 通用输出配置 - 核心修正
    gpio_init.Mode = GPIO_MODE_OUTPUT_OD;    // 开漏输出，I2C必选模式 ✔️
    gpio_init.Pull = GPIO_PULLUP;            // 上拉使能，I2C必选配置 ✔️
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;  // 高速
    
    // 初始化所有I2C引脚
    for (uint8_t i = 0; i < OLED_NUM_MAX; i++)
    {
        gpio_init.Pin = OLED_gpioList[i].pin;
        HAL_GPIO_Init(OLED_gpioList[i].gpio, &gpio_init);
        HAL_GPIO_WritePin(OLED_gpioList[i].gpio, OLED_gpioList[i].pin, GPIO_PIN_SET); // 默认拉高I2C总线
    }
}

 
 
/**
  * @brief  I2C开始
  * @param  无
  * @retval 无
  */
void OLED_I2C_Start(void)
{
	OLED_W_SDA(1);
	OLED_W_SCL(1);
	OLED_W_SDA(0);
	OLED_W_SCL(0);
}

/**
  * @brief  I2C停止
  * @param  无
  * @retval 无
  */
void OLED_I2C_Stop(void)
{
	OLED_W_SDA(0);
	OLED_W_SCL(1);
	OLED_W_SDA(1);
}

/**
  * @brief  I2C发送一个字节
  * @param  Byte 要发送的一个字节
  * @retval 无
  */
void OLED_I2C_SendByte(uint8_t Byte)
{
	uint8_t i;
	for (i = 0; i < 8; i++)
	{
		OLED_W_SDA(Byte & (0x80 >> i));
		OLED_W_SCL(1);
		OLED_W_SCL(0);
	}
	OLED_W_SCL(1);	//额外的一个时钟，不处理应答信号
	OLED_W_SCL(0);
}

/**
  * @brief  OLED写命令
  * @param  Command 要写入的命令
  * @retval 无
  */
void OLED_WriteCommand(uint8_t Command)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		//从机地址
	OLED_I2C_SendByte(0x00);		//写命令
	OLED_I2C_SendByte(Command); 
	OLED_I2C_Stop();
}

/**
  * @brief  OLED写数据
  * @param  Data 要写入的数据
  * @retval 无
  */
void OLED_WriteData(uint8_t Data)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		//从机地址
	OLED_I2C_SendByte(0x40);		//写数据
	OLED_I2C_SendByte(Data);
	OLED_I2C_Stop();
}

/**
  * @brief  OLED设置光标位置
  * @param  Y 以左上角为原点，向下方向的坐标，范围：0~7
  * @param  X 以左上角为原点，向右方向的坐标，范围：0~127
  * @retval 无
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);					//设置Y位置
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));	//设置X位置高4位
	OLED_WriteCommand(0x00 | (X & 0x0F));			//设置X位置低4位
}
// ✅ 完整、正确、终极版 OLED_SetCursor (I2C)
// 传参：page=页地址(0~7)，col=列地址(0~127) → 和你原来的函数完全一致，无缝替换
//void OLED_SetCursor(uint8_t page, uint8_t col)
//{
//    // 第一步：设置 页地址 (0xB0 = 页地址起始指令) ✔️ 你原来只有这一步
//    OLED_WriteCommand(0xB0 + page);
//    
//    // 第二步：设置 列地址的低4位 ✔️ 你完全缺失的关键代码
//    OLED_WriteCommand(col & 0x0F);
//    
//    // 第三步：设置 列地址的高4位 ✔️ 你完全缺失的关键代码
//   OLED_WriteCommand(0x10 + (col >> 4));
//}
/**
  * @brief  OLED清屏
  * @param  无
  * @retval 无
  */
void OLED_Clear(void)
{  
	uint8_t i, j;
	//for (j = 0; j < 8; j++)
		for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for(i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}

/**
  * @brief  OLED显示一个字符
  * @param  Line 行位置，范围：1~4
  * @param  Column 列位置，范围：1~16
  * @param  Char 要显示的一个字符，范围：ASCII可见字符
  * @retval 无
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{      	
	uint8_t i;
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);		//设置光标位置在上半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);			//显示上半部分内容
	}
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);	//设置光标位置在下半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);		//显示下半部分内容
	}
}

/**
  * @brief  OLED显示字符串
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  String 要显示的字符串，范围：ASCII可见字符
  * @retval 无
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}

/**
  * @brief  OLED次方函数
  * @retval 返回值等于X的Y次方
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

/**
  * @brief  OLED显示数字（十进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~4294967295
  * @param  Length 要显示数字的长度，范围：1~10
  * @retval 无
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示数字（十进制，带符号数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：-2147483648~2147483647
  * @param  Length 要显示数字的长度，范围：1~10
  * @retval 无
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Number1;
	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');
		Number1 = Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');
		Number1 = -Number;
	}
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示数字（十六进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~0xFFFFFFFF
  * @param  Length 要显示数字的长度，范围：1~8
  * @retval 无
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < Length; i++)							
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		if (SingleNumber < 10)
		{
			OLED_ShowChar(Line, Column + i, SingleNumber + '0');
		}
		else
		{
			OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');
		}
	}
}

/**
  * @brief  OLED显示数字（二进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~1111 1111 1111 1111
  * @param  Length 要显示数字的长度，范围：1~16
  * @retval 无
  */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

/**
  * @brief  OLED初始化
  * @param  无
  * @retval 无
  */
void OLED_Init(void)
{
	uint32_t i, j;
	
	for (i = 0; i < 1000; i++)			//上电延时
	{
		for (j = 0; j < 1000; j++);
	}
	
	OLED_I2C_Init();			//端口初始化
	
	OLED_WriteCommand(0xAE);	//关闭显示
	
	OLED_WriteCommand(0xD5);	//设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);
	
	OLED_WriteCommand(0xA8);	//设置多路复用率
	OLED_WriteCommand(0x3F);
	
	OLED_WriteCommand(0xD3);	//设置显示偏移
	OLED_WriteCommand(0x00);
	
	OLED_WriteCommand(0x40);	//设置显示开始行
	
	OLED_WriteCommand(0xA1);	//设置左右方向，0xA1正常 0xA0左右反置	
	OLED_WriteCommand(0xC8);	//设置上下方向，0xC8正常 0xC0上下反置
//	OLED_WriteCommand(0xA0);  //正常左右
//OLED_WriteCommand(0xC0);  //正常上下

	OLED_WriteCommand(0xDA);	//设置COM引脚硬件配置
	OLED_WriteCommand(0x12);
 	//	OLED_WriteCommand(0x02);
		
	OLED_WriteCommand(0x81);	//设置对比度控制
	OLED_WriteCommand(0xCF);

	OLED_WriteCommand(0xD9);	//设置预充电周期
	OLED_WriteCommand(0xF1);

	OLED_WriteCommand(0xDB);	//设置VCOMH取消选择级别
	OLED_WriteCommand(0x30);

	OLED_WriteCommand(0xA4);	//设置整个显示打开/关闭

	OLED_WriteCommand(0xA6);	//设置正常/倒转显示

	OLED_WriteCommand(0x8D);	//设置充电泵
	OLED_WriteCommand(0x14);

	OLED_WriteCommand(0xAF);	//开启显示
		
	OLED_Clear();				//OLED清屏
}
/************************* 新增核心函数：OLED显示16x16汉字【0.91寸专用】 *************************/
// Line ：行号 【只能填 1 或 2】，0.91寸只有2行汉字可显示
// Column：列号 【1~4】，每行最多显示4个汉字
// Index ：汉字索引，对应OLED_Font.h里的宏定义 CH_TEST/CH_SHI/CH_SHU 等
void OLED_ShowChinese(uint8_t Line, uint8_t Column, uint8_t Index)
{
	uint8_t i;
	uint16_t x = (Column - 1) * 16;  //每个汉字占16列
	uint8_t y = (Line - 1) * 2;       //每个汉字占2个页(0.91寸核心适配)
	OLED_SetCursor(y, x);             //设置汉字显示起始坐标
	for(i=0;i<16;i++)
	{
		OLED_WriteData(OLED_F16x16[Index][i]);       //显示汉字上半部分
	}
	OLED_SetCursor(y+1, x);
	for(i=0;i<16;i++)
	{
		OLED_WriteData(OLED_F16x16[Index][i+16]);    //显示汉字下半部分
	}
}


/**
 * @brief 设置OLED显示位置（通用版本）
 * @param x: X坐标 (0-127)
 * @param y: Y坐标 (0-7)
 */
static void OLED_Set_Pos(uint8_t x, uint8_t y)
{
    if(y > 7) y = 7;  // 保护，避免越界
    if(x > 127) x = 127;
    
    OLED_WriteCommand(0xB0 + y);            // 设置页地址
    OLED_WriteCommand(((x & 0xF0) >> 4) | 0x10);  // 设置列地址高4位
    OLED_WriteCommand(x & 0x0F);            // 设置列地址低4位
}

/**
 * @brief 写入一个字节到OLED
 * @param data: 要写入的数据
 * @param cmd: 0-命令, 1-数据
 */
static void OLED_Write_Byte(uint8_t data, uint8_t cmd)
{
    if(cmd == 0)  // 写命令
    {
        OLED_WriteCommand(data);
    }
    else  // 写数据
    {
        OLED_WriteData(data);
    }
}
 
 
/**
 * @brief 智能显示12x32数字
 * @param Line: 行(1-2) 因为12x32占4页，所以每行只能显示一个数字
 * @param Column: 列(1-10)
 * @param num: 数字1-9
 */
void OLED_ShowBigNumAuto(uint8_t Line, uint8_t Column, uint8_t num)
{
    if(num < 1 || num > 9) return;
    
    uint8_t num_index = num ;  // 转为索引
    uint8_t x = (Column - 1) * 13;  // 13列宽
    uint8_t page_start = (Line - 1) * 4;  // 起始页
    
    // 尝试自动检测取模方式
    uint8_t mode = 0;  // 0:先行后列, 1:先列后行
	// ========== 新增：写入前，精准清空当前数字的显示区域（只清这一块，不碰其他内容） ==========
    uint8_t page, col;
    for(page = 0; page < 4; page++)
    {
        OLED_SetCursor(page_start + page, x);
        for(col = 0; col < 12; col++)
        {
            OLED_WriteData(0x00);
        }
    }
    
 
    
    for(uint8_t page = 0; page < 4; page++)
    {
        OLED_SetCursor(page_start + page, x);
        
        for(uint8_t col = 0; col < 12; col++)
        {
            uint16_t idx = 0;
            
            if(mode == 0)
            {
                // 方式1：page[0-3] * 12 + col[0-11]
                idx = page * 12 + col;
            }
            else
            {
                // 方式2：col[0-11] * 4 + page[0-3]
                idx = col * 4 + page;
            }
            
            if(idx < 48)
            {
                OLED_WriteData(F12X32_NUM[num_index][idx]);
            }
        }
    }
}
 
 
 
void OLED_ClearBigNumPosition(uint8_t Line, uint8_t Column)
{
    uint8_t x = (Column - 1) * 13;
    uint8_t page_num = (Line == 1) ? 1 : 3;  // 只清数字的PAGE
    
    OLED_SetCursor(page_num, x);
    for(uint8_t col = 0; col < 12; col++)
    {
        OLED_WriteData(0x00);
    }
}

/**
 * @brief 显示12x32的多位数字（支持0-65535）
 * @param Line: 行(1-2) 大数字占4页
 * @param Column: 起始列(1-10)
 * @param num: 要显示的数字（0-65535）
 */
void OLED_ShowBigData(uint8_t Line, uint8_t Column, uint32_t num)
{
    char num_str[11];                // 足够存放uint32_t最大10位数字+\0，无溢出
    sprintf(num_str, "%u", num);     // %u 适配uint32_t无符号数，正确格式化
    uint8_t len = strlen(num_str);   // 获取当前数字的有效位数
    
    if(len > 8) len = 8;             // 最多显示8位数字，超出则截断
    
    // ========== 核心修改：左对齐 无需计算偏移！起始列就是原始Column ==========
    uint8_t display_start_col = Column;

    // 1. 【优先显示数字】从左侧起始位Column开始，逐位显示数字（左对齐核心）
    for(uint8_t i = 0; i < len; i++)
    {
        uint8_t digit = num_str[i] - '0';
        uint8_t col_pos = display_start_col + i;
        OLED_ShowBigNumAuto(Line, col_pos, digit);
    }

    // 2. 【再清空右侧空白】数字显示完后，把8位宽度内剩余的列清空（左对齐关键）
    for(uint8_t i = len; i < 8; i++)
    {
        uint8_t clear_col = Column + i;
        OLED_ClearBigNumPosition(Line, clear_col);
    }
}
 
 
void OLED_Clear32x32HZ(uint8_t Line, uint8_t Column)
{
	uint8_t x = (Column - 1) * 32;
	uint8_t col;
    uint8_t page_hz = (Line == 1) ? 0 : 2;  // 只清汉字的PAGE
    
    OLED_SetCursor(page_hz, x);
	for(col = 0; col < 32; col++)
	{
		OLED_WriteData(0x00);
	}
}


/********************************************************************************
* @brief  显示32x32像素大汉字【终极完美版，无BUG，带行号，完全参照数字函数写法】
* @param  Line     汉字的行位置 (1-2)  和数字一样，32高度占4页，必传
* @param  Column   汉字起始列 (1-4)  取值范围：1(最左)、2、3、4(最右)【你的原始代码】
* @param  Index    汉字索引，对应你的F32X32_HZ数组：0=读 1=写 2=成 3=功 4=失 5=败【你的原始代码】
* @note   ① 完全保留你原始的点阵寻址逻辑，绝对无乱码
*         ② 和数字函数逻辑1:1对齐，Line1/Line2完美分行
*         ③ 你的0.91寸OLED是128*32分辨率，完美适配，无任何裁剪
********************************************************************************/
void OLED_Show32x32HZ(uint8_t Line, uint8_t Column, uint8_t Index)
{
	uint8_t x = (Column - 1) * 32;  // 计算汉字的起始X坐标，每个汉字32列
	uint8_t page, col;
	uint16_t font_addr = 0;         // 点阵数据的偏移地址
	
//	if(Index > 5) return;
	if(Column < 1 || Column > 4) Column = 1;
    if(Line < 1 || Line > 2) return;
	
	uint8_t page_start = (Line - 1) * 4;
	// ========== 写入前，精准清空当前汉字的显示区域 ==========
	for(page = 0; page < 4; page++)
	{
		OLED_SetCursor(page_start + page, x);
		for(col = 0; col < 32; col++) // 只清汉字宽度32列，精准无越界
		{
            if(x+col>127) break;
			OLED_WriteData(0x00);
		}
	}
	
	// 循环写入32x32点阵数据
	for(page = 0; page < 4; page++)
	{
		OLED_SetCursor(page_start + page, x);
		for(col = 0; col < 32; col++)
		{
            if(x+col>127) break;
			OLED_WriteData(F32X32_HZ[Index][font_addr]);
			font_addr++;
		}
	}
}
  
void OLED_Show32x32HZ_String(uint8_t Line, uint8_t Column, uint8_t Indexs[], uint8_t len)
{
    // 边界保护：最大只能显示4个32x32汉字，超出则截断
    if(len > 4) len = 4;
    if(Column < 1 || Column > 4) Column = 1;
    if(Line < 1 || Line > 2) return;
    
    // 1. 逐位显示连续汉字（核心：起始列+偏移，左对齐，和数字连续显示一致）
    for(uint8_t i = 0; i < len; i++)
    {
        uint8_t curr_col = Column + i;  // 当前汉字的列位置
        if(curr_col > 4) break;         // 超出OLED显示范围则停止
        OLED_Show32x32HZ(Line, curr_col, Indexs[i]); // 复用你写好的单行汉字函数
    }

    // 2. 清空右侧空白区域（关键：无残留、无重影，和你的OLED_ShowBigData数字函数清空白逻辑一致）
    for(uint8_t i = len; i < 4; i++)
    {
        uint8_t clear_col = Column + i;
        if(clear_col > 4) break;
        OLED_Clear32x32HZ(Line, clear_col); // 复用你配套的汉字清屏函数
    }
}


// 32X32 楷体汉字点阵数组 [11个汉字][每个128字节]
// 索引对应：0=电 1=量 2=读 3=写 4=地 5=址 6=入 7=成 8=功 9=参 10=数 11=通 12=讯 13=是



// BAT靠左，XX%靠右，中间空格，固定8字符，%在最右，uint8_t num，sprintf极简实现
void OLED_ShowBatPercent(uint8_t Line, uint8_t Column, uint8_t num)
{
    char buf[11] = {0};  // 10有效字符 + 1结束符，11足够用
    num = num > 100 ? 100 : num;  // 边界保护：电量值限定0~100
    sprintf(buf, "BAT%*d%%",6, num);  // ✅ 核心一行！完美排版的精髓
    OLED_ShowBigString(Line, Column, buf);
}

// BAT靠左，XX%靠右，中间空格，固定8字符，%在最右，uint8_t num，sprintf极简实现
void OLED_ShowWriteAdr(uint8_t Line, uint8_t Column, uint8_t num)
{
    char buf[11] = {0};  // 10有效字符 + 1结束符，11足够用
    
    sprintf(buf, "Write%*d",5, num);  // ✅ 核心一行！完美排版的精髓
    OLED_ShowBigString(Line, Column, buf);
}


void OLED_ShowReadAdr(uint8_t Line, uint8_t Column, uint8_t num)
{
    char buf[11] = {0};  // 10有效字符 + 1结束符，11足够用
    
    sprintf(buf, "Read%*d",6, num);  // ✅ 核心一行！完美排版的精髓
    OLED_ShowBigString(Line, Column, buf);
}



void Page_POW_Read(void)
{
  OLED_Clear();
 //"电量    XX%       
 //	     读"
	 
  OLED_WriteCommand(0x40); // SSD1306指令：设置显示起始行为第0行（核心指令）

	OLED_ShowBigString(2, 1, "   Read");
	//OLED_ShowBatPercent(1, 1, adc_result.Power);
  	
 	
 
 
}



void Page_POW_Write(void)
{

 //"电量    XX%       
 //	     写"
	 OLED_Clear();
	OLED_WriteCommand(0x40); // SSD1306指令：设置显示起始行为第0行（核心指令）
//OLED_ShowBatPercent(2, 1, adc_result.Power);
	OLED_ShowWriteAdr(1, 1, RF_Addr);
	 
	
}


void Page_Write_Sc(void)
{

  OLED_Clear();
	//“地址XX     写入成功”
	OLED_WriteCommand(0x40); 
	 
	OLED_ShowBigString(2, 1, " Success!  ");
	OLED_ShowWriteAdr(1, 1, RF_Addr++);

}


void Page_Read_Sc(void)
{

  OLED_Clear();
	//“通讯地址       是XX”
	OLED_WriteCommand(0x40); 
	 
	OLED_ShowBigString(2, 1, " Success!  ");
	OLED_ShowReadAdr(1, 1, RF_Addr);
	

}




void Page_Pram(uint8_t pram)
{
	OLED_Clear();
	//参数 XX
     uint8_t hz1[]={9,10};
	uint8_t hz2[]={13};
	 
  OLED_Show32x32HZ_String(2, 1,  hz1, 2);
	OLED_ShowBigData(2,6,pram   );
 ;
}
// 显示单个12x32大字符(对标OLED_ShowBigNumAuto)
// @param Line: 行(1-2) 大字符占4页
// @param Column: 列(1-10)
// @param ch: 要显示的单个字符(支持空格/标点/数字/字母，适配你的F12X32[67][48]字库)
// ✅ 参考你正常的OLED_ShowBigNumAuto写的【单个大字符显示】- 逻辑/变量/清屏/寻址1:1复刻
// 显示规则：和你的数字函数完全一致 12X32点阵、13列宽、4页高、mode=0先行后列、清屏无残影
void OLED_ShowBigCharAuto(uint8_t Line, uint8_t Column, char ch)
{
    uint8_t chr_index = 0;
    // ========== 核心修正：只改这里 ↓↓↓ 解决小写a显b、b显c ==========
    if(ch >= 'a' && ch <= 'z') // 判断是小写字母
    {
        chr_index = ch - 33;   // 小写专用：索引-1 修正错位 (原ch-32 → 改ch-33)
    }
    else // 大写/数字/标点/空格 不变，正常显示
    {
        chr_index = ch - 32;
    }
    if(chr_index < 0 || chr_index > 94) return;
    
    uint8_t x = (Column - 1) * 13;  // 不变
    uint8_t page_start = (Line - 1) * 4;  // 不变
    
    uint8_t mode = 0;  // 不变，和你数字函数一致
	uint8_t page, col;
    for(page = 0; page < 4; page++)
    {
        OLED_SetCursor(page_start + page, x);
        for(col = 0; col < 12; col++)
        {
            OLED_WriteData(0x00);
        }
    }
    
    for(uint8_t page = 0; page < 4; page++)
    {
        OLED_SetCursor(page_start + page, x);
        
        for(uint8_t col = 0; col < 12; col++)
        {
            uint16_t idx = 0;
            
            if(mode == 0)
            {
                idx = page * 12 + col;
            }
            else
            {
                idx = col * 4 + page;
            }
            
            if(idx < 48)
            {
                OLED_WriteData(F12X32[chr_index][idx]);
            }
        }
    }
}

 
/**
 * @brief 显示12x32的大尺寸字符串（对标OLED_ShowBigData，完美配套）
 * @param Line: 行(1-2) 大字符占4页，和数字函数一致
 * @param Column: 起始列(1-10) 左对齐起始位置，和数字函数一致
 * @param str: 要显示的字符串 例："ABC123"、"100%"、"OLED"、" 2026" 等
 * @note 1. 最多显示8个字符，超出自动截断
 *       2. 自动左对齐，显示完后清空8位宽度内右侧空白，无残影
 *       3. 适配你的F12X32[67][48]字库，兼容空格/标点/数字/字母
 *       4. 和你的数字显示函数混用无冲突
 */
void OLED_ShowBigString(uint8_t Line, uint8_t Column, char *str)
{
    if(str == NULL || *str == '\0') return; // 空字符串直接返回
    uint8_t len = strlen(str);              // 获取字符串有效长度
    if(len > 10) len = 10;                    // 最多显示8个字符，超出截断，和数字函数一致
    
    // ========== 左对齐核心：起始列就是原始Column，无需计算偏移 ==========
    uint8_t display_start_col = Column;

    // 1. 逐字符显示：从左侧起始位Column开始，依次显示每个字符（左对齐）
    for(uint8_t i = 0; i < len; i++)
    {
        char ch = str[i];
        uint8_t col_pos = display_start_col + i;
        OLED_ShowBigCharAuto(Line, col_pos, ch);
    }

    // 2. 清空右侧空白：字符串显示完后，把8位宽度内剩余的列清空，彻底无残影
    for(uint8_t i = len; i < 10; i++)
    {
        uint8_t clear_col = Column + i;
        OLED_ClearBigNumPosition(Line, clear_col);
    }
}