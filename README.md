# 霓虹鱼缸 Neon Aquarium

一台 M5Stack CoreS3 做的霓虹线条鱼缸，再配一个手机网页当「鱼食罐」：歪手机把鱼食倒出来，鱼食通过蓝牙落进鱼缸，鱼游过来抢着吃。

A neon line-art aquarium on an M5Stack CoreS3, fed from your phone: tilt the 3D food jar in the browser and the food drops into the tank over Bluetooth.

<p align="center">
  <img src="docs/images/aquarium.jpg" height="420" alt="CoreS3 上的霓虹鱼缸：鱼、海马、鮟鱇鱼、螃蟹">
  &nbsp;
  <img src="docs/images/food-jar.jpg" height="420" alt="手机网页上的 3D 鱼食罐，正在倒鱼食">
</p>
<p align="center">左：CoreS3 上的鱼缸 · 右：手机上的鱼食罐，歪过来正在往鱼缸里倒</p>

## 有什么

**鱼缸（CoreS3 固件）**
- 鱼缸是一扇看向海底的窗，窗前是你的一小片礁石。礁石上的「家」会随天数慢慢长出来：第一天有海葵和左边的水草，之后第 1、3、5、7 天依次长出珊瑚、贝壳沙地、礁石洞、右边的水草，每个新家要几个小时才从小长到完整大小。
- 路过的鱼是访客。同一种鱼来过 3 次、在这里吃过 5 口鱼食，而且礁石上有它喜欢的空家（小丑鱼要海葵，神仙鱼、斑马鱼、灯鱼要水草，蓝鱼、刺尾鲷要珊瑚，金鱼要沙地，鮟鱇和河豚要礁石洞），那么某次它该走的时候就不走了，游回家住下，身边会亮起一圈光。
- 住下的鱼是常驻鱼，断电重启也还在。它们在缸里待 10～25 分钟，然后有时出门逛 15～60 分钟；同时最多 3 条在缸里，其余的在外面逛。一投鱼食，在外面逛的常驻鱼会很快回来。没有饥饿、生病和死亡，不喂也不会有任何损失。
- 一开始只有小丑鱼住在海葵里。
- 缸里的 9 种小鱼，访客和常驻同时只有 4～6 个，颜色和水层错开，画面不乱。
- 鲨鱼、海龟、蝠鲼这些大家伙只在礁石后面的远处游过：画得小、暗、慢，一次一只，不吃鱼食，也不会住下。远处还有一道很暗的礁石轮廓。远景只用暗线条，底色保持纯黑，不影响分光棱镜。
- 每种鱼有自己的习性：神仙鱼贴着水草慢游，小丑鱼守着海葵，河豚被摇晃或鮟鱇扑食吓到会鼓起来，刺尾鲷整缸来回游……
- 水母、海马、螃蟹也会来来去去；海马卷在水草上，螃蟹在沙地上捡鱼食。
- 鱼会吃饱：吃够了不理鱼食、肚子变圆，消化一阵才重新饿。平时互相让开，抢食时才挤在一起。
- 鱼食落水后 10～16 秒化掉。
- 黑底霓虹线条，以后放上分光棱镜就是「全息」鱼缸。
- 没连手机时，歪机身、摇一摇或点屏幕也能撒食（屏幕顶上会出现一个小鱼食罐）。

<p align="center"><img src="docs/images/standalone.jpg" width="420" alt="不连手机时屏幕顶上有个小鱼食罐，缸里有鲨鱼、水母、海马、金鱼和霓虹灯鱼群"><br>单机玩：屏幕顶上有个小鱼食罐，歪 CoreS3 就能倒</p>

**鱼食罐（网页，three.js）**
- 3D 玻璃罐：透光玻璃、霓虹灯环、泛光、全息底座、赛博网格背景。
- 歪手机就倒，盖子自动翻开；瓶口一次只漏几粒，歪得越狠漏得越快，一满罐倒空约 8 秒；立起来自动装满（一罐装到 2/3）。
- 点罐子任意位置就连接鱼缸，「鱼食」标签下面一行显示连接状态；鱼缸重启后自动重连。
- 每次连上都会把手机的时间同步给鱼缸（写进 CoreS3 的 RTC），礁石按真实天数长。
- 只能歪手机倒；读不到传感器时会显示原因。

## 需要的东西

| 东西 | 说明 |
|---|---|
| M5Stack CoreS3 | 要带 IMU 的普通版（SE 版没有 IMU，只是不能靠歪机身撒食） |
| 安卓手机 + Chrome | 网页用 Web Bluetooth 连鱼缸。iPhone 的浏览器不支持 Web Bluetooth |
| 分光棱镜（可选） | 约 40mm 的半透半反立方体，压在屏幕上做全息效果。不要买偏振分光棱镜（PBS） |

## 目录

```
web/                                   鱼食罐网页（纯静态，ES modules，无需构建）
  index.html
  src/
    config.js                          可调参数：容量、颜色、蓝牙 UUID…
    physics/jar-shape.js               罐子剖面和墙
    physics/food-sim.js                鱼食 2D 物理：倾倒、瓶口限流、盖子、自动装满
    input/tilt.js                      手机倾斜 → 一个角度
    link/aquarium-link.js              Web Bluetooth：连接、重连、发送队列
    render/                            three.js：舞台、玻璃罐、鱼食、标签、背景
    ui/diagnostics.js                  读不到传感器时的诊断信息
    main.js                            把上面接起来
  vendor/three/                        three.js r187（MIT），随项目一起发布，不依赖 CDN
```

```
platformio.ini + src/                  CoreS3 鱼缸固件
  main.cpp                             setup / loop，把各模块接起来
  config.h                             鱼缸尺寸、可调参数、小工具函数
  neon.h                               霓虹配色（亮线色 + 暗光晕色）
  line_art.*                           画鱼用的线条小工具
  fish.*                               鱼的种类表、谁进谁出、习性和吃食
  fish_draw.*                          每种鱼的霓虹线稿
  visitors.* / visitor_draw.*          水母、海马、螃蟹的行为和线稿
  far.*                                远景：远处礁石轮廓，鲨鱼 / 海龟 / 蝠鲼远远游过
  crowd.*                              每帧所有动物的位置框，用来互相避让
  food.*                               鱼食：落水、下沉、化掉
  food_jar.*                           单机时屏幕上的鱼食罐（歪机身 / 摇 / 点屏幕）
  reef.*                               礁石：家的解锁天数、每种鱼的记录（来过几次、吃过几口、住哪）、存档
  clock.*                              真实时间：读 RTC，手机连上时校时
  device_pose.*                        机身倾斜、摇晃、屏幕翻转（装棱镜用）
  scenery.*                            水面、沙地、按天数长出的家（水草、珊瑚、海葵、贝壳、礁石洞）、气泡、波纹
  ble_link.*                           蓝牙接收手机倒来的鱼食
  stats.*                              串口状态行
  trace.h                              行为记录的格式
tools/
  analyze_trace.py                     分析行为记录
  sim/                                 在电脑上跑鱼的行为（run.sh、sim.cpp、stub/ 里是 Arduino / M5 的替身）
```

## 编译烧录固件

用 [PlatformIO](https://platformio.org/)：

```bash
pio run -t upload
pio device monitor
```

CoreS3 的原生 USB 在默认的高速烧录下会失败（`No serial data received`），所以 `platformio.ini` 里用了 `upload_speed = 115200` 加 `--no-stub`。

串口每 2 秒打印一行状态（帧率、鱼食数、吃饱的鱼、手机是否连着、常驻鱼 `res=在缸里/总数`、礁石天数 `age=`，带 `*` 表示还没校过时、内存等），调东西时看这行就够了。

串口还能输入几条测试命令（一行一条）：

| 命令 | 作用 |
|---|---|
| `reef` | 打印礁石：天数、每个家长到多大、每种鱼来过几次、吃过几口、住哪 |
| `age 7` | 假装礁石已经 7 天大，用来看后面的家 |
| `feed 15` | 往缸中间撒 15 粒鱼食 |
| `time 1796198400 480` | 像手机那样校时（UTC 秒数、时区分钟） |
| `speed 30` | 礁石时钟 30 倍速（停留、出门、家的生长），鱼游动不变；不保存 |
| `trace 1` | 打开行为记录：每秒每条鱼一行（位置、目标、状态、饱腹……），加上进出、住下、出门、吃食等事件；格式见 `src/trace.h` |
| `reset` | 从头开始一个新礁石（只剩小丑鱼）并重启 |

礁石存在 NVS 里，重新烧录固件不会清掉。没有校过时（RTC 没被手机设置过）时，鱼缸只在通电期间计时。

### 检查鱼的行为

把串口输出存成文件（打开 `trace 1`），用脚本逐条分析每条鱼：卡住不动、贴墙、常驻鱼离家太远、同时在缸里超过 3 条常驻、访客待太久、追食追不到、频繁掉头、互相重叠、住错家、刚走就回来……

```bash
python3 tools/analyze_trace.py serial.log
```

不想等真机实时跑，可以在电脑上跑同一份鱼的代码（画图换成空函数，虚拟时钟），2 天的内容几秒钟跑完，输出和真机的行为记录一样：

```bash
tools/sim/run.sh <随机种子> <秒数> [计划文件] > sim.log
python3 tools/analyze_trace.py sim.log
```

计划文件每行一条 `秒数:命令`，命令和上面的串口命令一样，例如 `28800:feed 15`。

## 运行网页

网页要在 **HTTPS** 下打开（Web Bluetooth 和手机传感器都要求安全页面）。它是纯静态文件，放到任何 HTTPS 静态托管上就行。本机调试：

```bash
cd web
python3 -m http.server 8000
```

电脑上打开 `http://localhost:8000`（localhost 也算安全页面）。加 `?debug` 会在 `window.__jar` 暴露内部对象，方便在控制台里测。

用手机：Chrome 打开网页 → 点一下罐子 → 选 `Aquarium-S3` → 歪手机倒。

## 蓝牙协议

| 项 | 值 |
|---|---|
| 设备名 | `Aquarium-S3` |
| Service | `a9a10001-7c3e-4f1a-9b8e-6d2f0c0a5e11` |
| Characteristic（write） | `a9a10002-7c3e-4f1a-9b8e-6d2f0c0a5e11` |
| 鱼食 | 3 字节：`[0x01, 这次倒出的粒数, 落点角度 int8]` |
| 校时 | 7 字节：`[0x02, UTC 秒数 uint32 小端, 时区分钟 int16 小端]`，连上时发一次 |

落点角度：鱼缸里落在 `160 + sin(角度) × 110` 像素处，正数往右。网页没东西倒时每秒发一次（粒数为 0），当作心跳，连续写失败两次就当作断开并自动重连。

想做别的「鱼食罐」（比如另一块带 IMU 的板子），按这个协议写就行。

## 致谢

- [three.js](https://threejs.org/)（MIT）
- [M5Unified](https://github.com/m5stack/M5Unified)、[NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino)
- 分光棱镜做「全息」显示的思路，来自稚晖君的 HoloCubic

## 许可证

[MIT](LICENSE)。`web/vendor/three/` 是 three.js，按它自己的 MIT 许可证（见该目录下的 LICENSE）。
