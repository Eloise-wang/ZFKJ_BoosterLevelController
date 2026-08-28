 ZFKJ_BoosterLevelController是目前我本身工作的项目，是智能增压控制器，该功能已经全部实现；LNG_Level_Transmitter是液位
  计项目；二者项目的芯片使用的不同。引脚也不一样。目前是想在前者的基础上增加液位计的功能，相当于增加一个采集电容转化为
  液位的功能。具体的引脚文件在D:\Git_workplace\ZFKJ_BoosterLevelController\doc\板载描述.md。目前只考虑在 ZFKJ_BoosterLe
  velController的项目上增加一个PCAP01用于采集电容转化为液位的功能。蓝牙和CAN后续再考虑。你评估一下可不可以。关于采集电
  容和电容转化为液位的代码都写在LNG_Level_Transmitter这个项目上。你顺便看一下如果要加上去的话，根据 ZFKJ_BoosterLevelCo
  ntroller这个项目本来的项目结构风格，该怎么加入新的文件？后续还需要加入蓝牙通信的功能以及CAN通信的功能



 需要你确认/处理的 3 件事

  1. 引脚复用 ALT 值是占位符（最重要）。pcap01_hal.c 里 SPI0 四个引脚暂写
    PORT_MUX_ALT2，并标了 TODO。我翻遍了工程里的
    SVD/SFD/ddf，都没有引脚复用表，这个值只在数据手册里。编译不受影响，但上机前必须对照
    AC7840x 数据手册改成正确的 ALT 值，否则 SPI 不通。四个引脚：PD15(SCK) PD16(SIN)
    PB4(SOUT) PB5(PCS2)。
  2. 我无法在这里实际跑 Keil 编译。代码是按驱动 API 严格对齐写的，但"正常编译"要你在
    MDK 里打开工程点编译验证。若报错把信息发我即可。
  3. IAR 工程（.ewp）我没动。你如果也用 IAR，需要手动把这 6+1 个 .c 和 2 个 include
    路径加进去（MDK 已加好）。

  两个说明

  - pcap01_intn_hal.c 是占位：第一版用 DRDY 状态位轮询采集，不依赖 PE9 中断（PE9 只配成
      GPIO 输入）。INTN 中断作为 v2 再加。
  - 移植的算法文件头部注释还写着 S32K142，纯属注释，不影响编译，需要的话我可以批量改成
    AC7840x。

  另外提醒一个运行时注意点：液位采集在 100ms 任务槽里做 SPI 阻塞读取，正常 PCAP01
  响应时一次采集约几百 µs～几 ms，没问题；但如果 PCAP01 没接好，DRDY 轮询会阻塞到 200ms
   超时。等硬件调通后可以考虑把超时调小或改成非阻塞状态机。

  要我现在把 IAR 工程也一起配上吗？或者先帮你把引脚 ALT
  值那段做成更醒目的配置宏（方便你对照手册改一处即可）？

