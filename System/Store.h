#ifndef __STORE_H
#define __STORE_H

#define STORE_START_ADDRESS		0x08020000		//存储的起始地址
#define STORE_COUNT				1024		    //存储数据的个数

extern uint16_t Store_Data[];

void Store_Init(void);
void Store_Save(void);
void Store_Clear(void);

#endif
