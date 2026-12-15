# miao_zty_tgu_work
## 目录
1. 项目概述
2. 代码参考
3. MOTOR电机使用说明
4. CAN通信使用说明
5. 陀螺仪（含姿态解算）使用说明
## 1 项目概述
本项目使用dm-mc02开发板，其中.cfg文件已将其更改为h7
此项目未接入IMU温控
本项目给予一个例程实现：
1. 上位机can通信控制电机并用串口打印数据
2. ws2812灯语
3. 陀螺仪姿态解算并用串口打印
4. FreeRTOS系统控制多任务
5. 另外给予一个空工程作为参考
## 2 代码参考
电机驱动和can通信代码是参考中科大项目https://github.com/yssickjgd/damiao_mc02_bsp后改编而成
陀螺仪读取代码https://gitee.com/kit-miao/dm-mc02
## 3 MOTOR电机使用说明
## 4 CAN通信使用说明
## 5 陀螺仪（含姿态解算）使用说明
