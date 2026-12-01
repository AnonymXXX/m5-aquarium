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
- 12 种鱼轮流游进游出，同时只有 3～5 个，大鱼占两个名额，颜色和水层错开，画面不乱。
- 每种鱼有自己的习性：神仙鱼贴着水草慢游，小丑鱼守着海葵，河豚受惊会鼓起来，海龟会浮上水面换气，鲨鱼一直巡游……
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
  crowd.*                              每帧所有动物的位置框，用来互相避让
  food.*                               鱼食：落水、下沉、化掉
  food_jar.*                           单机时屏幕上的鱼食罐（歪机身 / 摇 / 点屏幕）
  device_pose.*                        机身倾斜、摇晃、屏幕翻转（装棱镜用）
  scenery.*                            水面、沙地、水草、海葵、气泡、波纹
  ble_link.*                           蓝牙接收手机倒来的鱼食
  stats.*                              串口状态行
```

## 编译烧录固件

用 [PlatformIO](https://platformio.org/)：

```bash
pio run -t upload
pio device monitor
```

CoreS3 的原生 USB 在默认的高速烧录下会失败（`No serial data received`），所以 `platformio.ini` 里用了 `upload_speed = 115200` 加 `--no-stub`。

串口每 2 秒打印一行状态（帧率、鱼食数、吃饱的鱼、手机是否连着、内存等），调东西时看这行就够了。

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
| 数据 | 3 字节：`[0x01, 这次倒出的粒数, 落点角度 int8]` |

落点角度：鱼缸里落在 `160 + sin(角度) × 110` 像素处，正数往右。网页没东西倒时每秒发一次（粒数为 0），当作心跳，连续写失败两次就当作断开并自动重连。

想做别的「鱼食罐」（比如另一块带 IMU 的板子），按这个协议写就行。

## 致谢

- [three.js](https://threejs.org/)（MIT）
- [M5Unified](https://github.com/m5stack/M5Unified)、[NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino)
- 分光棱镜做「全息」显示的思路，来自稚晖君的 HoloCubic

## 许可证

[MIT](LICENSE)。`web/vendor/three/` 是 three.js，按它自己的 MIT 许可证（见该目录下的 LICENSE）。
