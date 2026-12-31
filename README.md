# miao_zty_tgu_work
## 目录
1. 项目概述
2. 注意事项
3. 代码参考
4. MOTOR电机使用说明
5. 陀螺仪（含姿态解算）使用说明
6. ws2812使用说明
7. 串口驱动使用说明
8. dbus协议接收使用说明（遥控器）
9. 其他
## 1 项目概述
本项目使用dm-mc02开发板，其中.cfg文件已将其更改为h7
此项目未启用IMU温控
串口驱动已封装阻塞/中断/DMA
本项目给予一个例程实现：[miao_test](./miao_test)
项目包括：
>1. 上位机通过 UART7 发送 @命令\n（如 @1\n、@0\n）给 MCU；MCU 通过 UART7 上报数据
>2. ws2812灯语
>3. 陀螺仪姿态解算并用串口打印
>4. FreeRTOS系统控制多任务
>5. dbus协议信号接收

另外给予一个模板项目作为参考,该项目不包含任何应用层任务、队列和初始化调用，但仍设置了部分引脚，具体查看.ioc（FreeRTOS为默认参数）可根据自身需求更改或查看例程，已通过编译：[miao_test_pure](./miao_test_pure)
## 2 注意事项
- 若要实现串口打印需要在.txt里添加-u _printf_float，位置如下

<img width="573" height="143" alt="image" src="https://github.com/user-attachments/assets/f4d1a256-3ed6-4c84-b85e-bfcedfaea4c5" />

- GM6020 与 C620/C610 挂同一条总线时，C620/C610 只能用 ID 1~4（否则反馈 ID 会重叠）

相关文档https://bbs.robomaster.com/wiki/20204847/814536

- ws2812灯使用SPI6驱动（阻塞）任务不要放在中断里

- 电机代码与本项目PID文件高度耦合，使用电机时需要包含本项目PID文件，或自行更改。

- dbus协议解读与串口驱动耦合，
## 3 代码参考
电机驱动和can通信代码是参考中科大项目https://github.com/yssickjgd/damiao_mc02_bsp  后改编而成

陀螺仪读取代码https://gitee.com/kit-miao/dm-mc02

ws2812来自官方例程https://gitee.com/kit-miao/dm-mc02
## 4 MOTOR电机使用说明
初始化部分
>定义一个Motor_DJI类型的电机，如下
>
><img width="283" height="39" alt="image" src="https://github.com/user-attachments/assets/1badbf77-68ab-4707-ae30-d2126e7ffffd" />
>
>定义一个CAN接收回调，以CAN1为例如下
>
><img width="768" height="91" alt="image" src="https://github.com/user-attachments/assets/7715f461-2144-4de9-a055-c7c8e6c97256" />
>
>CAN通道初始化，放入上面的接收回调函数，如下
>
><img width="394" height="34" alt="image" src="https://github.com/user-attachments/assets/1598bb0f-7f97-4e88-b7be-ac7cb21539ac" />
>
>电机初始化，需要输入定义的电机地址以及对应的id和型号，以GM6020为例如下，当初始化返回0时说明初始化成功
>
><img width="687" height="88" alt="image" src="https://github.com/user-attachments/assets/35d000a0-d70b-423c-8302-3bebb159bb7d" />
>
>电机的注册，选择电机的模式(1.力矩Torque 2.角速度Omega 3.角度Angle)，目标(需要与选择的模式相对应)在初始化阶段必须设置为0，以防上电后直接开启，以Omega模式为例如下
>
><img width="1105" height="111" alt="image" src="https://github.com/user-attachments/assets/135b107b-1cf6-4451-9633-e26c321803cb" />
>
>启动中断，作为电机控制的节拍，例程中使用tim6，1ms控制一次(旨在中断周期性触发PID计算)，必须放在电机注册之后，如下
>
><img width="335" height="29" alt="image" src="https://github.com/user-attachments/assets/22438470-2637-4f76-a992-b7d5c81aac8a" />
>
>在初始化全部完成后将判断标志改为true，需写在所有初始化的最后一步，如下
>
><img width="189" height="37" alt="image" src="https://github.com/user-attachments/assets/ad39f666-4d7f-4178-9893-254948182a43" />
>
>在自动生成的HAL_TIM_PeriodElapsedCallback里添加tim6的判断逻辑，放入1ms函数(计算PID,将数据写入缓冲区，达到多个电机统一发帧)，以及100ms的判断失联函数
>
><img width="651" height="531" alt="image" src="https://github.com/user-attachments/assets/35c3c0e9-cf2f-4d0d-bb91-621a683c2a50" />
>
>至此关于电机的初始化完成
>
使用时，重新调用上文中设置为0的电机目标函数，将参数修改为所需，模式依旧需要与选择的对应
## 5 陀螺仪（含姿态解算）使用说明
陀螺仪初始化
>main.c中加入，启动陀螺仪，如下
>
><img width="226" height="47" alt="image" src="https://github.com/user-attachments/assets/1fe28ef1-bb94-4a26-8b38-50f3243394b3" />
>
>在任务中获取指针，如下
>
><img width="361" height="79" alt="image" src="https://github.com/user-attachments/assets/148245ff-4d9b-402b-bd51-e68500da054e" />
>
>在循环中更新数据，如下
>
><img width="187" height="71" alt="image" src="https://github.com/user-attachments/assets/a3af6554-2e9d-4ce7-878d-c51e18ee6c65" />
## 6 ws2812使用说明
使用时调用函数WS2812_Ctrl(uint8_t r, uint8_t g, uint8_t b)，分别对应红绿蓝三个颜色，参数范围在0~255
## 7 串口驱动使用说明
在usart.c中加入下面三个函数，否则串口驱动无法正常使用

<img width="820" height="411" alt="image" src="https://github.com/user-attachments/assets/e400d7d6-2389-437d-beec-4b14933fb0f0" />

初始化，第二参数为接收到数据后需要执行的函数，若只注册不接收（或自定义），写法可以如下图

<img width="402" height="62" alt="image" src="https://github.com/user-attachments/assets/e940972b-ce37-4999-a514-1dd3b3a71063" />

mode 只决定接收方式：MODE_DMA 或 MODE_IT

发送方式（阻塞/中断/DMA)已作为函数封装好，请自行查看串口驱动库
## 8 dbus协议接收使用说明（遥控器）
初始化

<img width="214" height="44" alt="image" src="https://github.com/user-attachments/assets/b1816646-d8e6-4f06-a408-d873e4dbf2e9" />

- 通道范围 364~1684，中位 1024；
- 通道对应：ch0 = 右摇杆左右，ch1 = 右摇杆上下，ch2 = 左摇杆左右，ch3 = 左摇杆上下；
- s1 = 左拨杆，s2 = 右拨杆；取值 1 = 上，2 = 下，3 = 中
  
具体使用方法可参考例程，例程已实现使用s2切换电机使能状态，并用ch0控制电机转速

## 9 其他
关于例程中未使用的command.c，此代码只实现了将数据写入环形缓冲区，可以作为裸机使用，不依靠FreeRTOS

但由于代码内容较少且注释足够，不再过多说明，如有需要自行查看
