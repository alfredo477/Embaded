#include "onewire.h"

/*
 * DS18B20 单总线驱动
 * 时序延时按 12MHz 晶振、12T 的 51 单片机(AT89C52 / STC89C52RC)编写，
 * while(--i) 每循环一次约 2us。若你的板子用 24MHz 晶振，把三个延时函数
 * 里的计数值翻一倍。
 */

sbit DQ = P3 ^ 7;			/* DS18B20 数据线，按实际板子连线修改 */

static void Delay_500us(void)
{
	unsigned char i = 247;
	while (--i);
}

static void Delay_70us(void)
{
	unsigned char i = 32;
	while (--i);
}

static void Delay_10us(void)
{
	unsigned char i = 2;
	while (--i);
}

/* 初始化(复位)：返回 0 表示器件应答(存在)，1 表示没有检测到器件 */
bit init_ds18b20(void)
{
	bit ack;

	DQ = 0;					/* 复位脉冲：低电平保持 > 480us */
	Delay_500us();
	DQ = 1;					/* 释放总线 */
	Delay_70us();			/* 等 DS18B20 拉低总线作为应答 */
	ack = DQ;				/* 读到 0 表示有器件应答 */
	Delay_500us();			/* 等应答结束，总线回到空闲高电平 */

	return ack;
}

/* 写一个字节，低位在前 */
void Write_DS18B20(unsigned char dat)
{
	unsigned char i;

	for (i = 0; i < 8; i++)
	{
		DQ = 0;				/* 拉低产生写时隙的下降沿 */
		Delay_10us();		/* 低电平 > 1us */
		DQ = dat & 0x01;	/* 写 1：立即释放总线；写 0：继续保持低 */
		Delay_70us();		/* 写 0 时低电平约 80us，在 60~120us 之内 */
		DQ = 1;				/* 时隙结束，释放总线 */
		Delay_10us();		/* 两个时隙之间留一点恢复时间 */
		dat >>= 1;
	}
}

/* 读一个字节，低位在前 */
unsigned char Read_DS18B20(void)
{
	unsigned char i, dat = 0;

	for (i = 0; i < 8; i++)
	{
		dat >>= 1;
		DQ = 0;				/* 拉低产生读时隙的下降沿 */
		Delay_10us();		/* 低电平 > 1us */
		DQ = 1;				/* 释放总线，让 DS18B20 输出数据 */
		if (DQ)				/* 下降沿后约 10us 采样，在 15us 有效窗口内 */
			dat |= 0x80;
		Delay_70us();		/* 补足本时隙，避免下一个时隙来得太早 */
	}

	return dat;
}

/* 读温度：返回 12 位原始值，实际温度 = 返回值 / 16 */
unsigned int rd_temperature(void)
{
	unsigned char low, high;

	init_ds18b20();
	Write_DS18B20(0xCC);	/* 跳过 ROM */
	Write_DS18B20(0x44);	/* 启动一次温度转换 */

	init_ds18b20();
	Write_DS18B20(0xCC);
	Write_DS18B20(0xBE);	/* 读暂存器：先低字节，后高字节 */
	low = Read_DS18B20();
	high = Read_DS18B20();

	return (high << 8) + low;
}
