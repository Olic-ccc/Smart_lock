#ifndef __TASK_KEYPAD_H
#define __TASK_KEYPAD_H

#include "main.h"

// 任务入口函数
void KeyBoardTask(void *argument);

// 如果 Handle_Key_Action 需要被其他文件调用也可以放在这里
void Handle_Key_Action(char key);

#endif