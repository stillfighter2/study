<!-- 本教材由 GPT 设计、Gemini 审核并适配本机环境（Ubuntu 24.04 / GCC 13.3.0） -->
> **本地环境与审核提示：**
> - 所有示例源码已预置在 `/home/jim/maya/work/day01/examples/`，作业骨架在 `/home/jim/maya/work/day01/homework/`（建议亲手敲一遍或独立补全，不要直接复制）。
> - 本机已就绪：`gcc`/`g++` 13.3.0、`make`、`cmake`、`git`。
> - **注意：本机暂未安装 `gdb`**。进入 2.5 和 3.2.3 调试环节前，推荐先执行 `sudo apt update && sudo apt install -y gdb`；若暂时不方便安装，可先用 `gcc -fsanitize=address,undefined` 配合打印十六进制/二进制日志完成排错。

# Day 01｜从一个字节开始，认识嵌入式软件开发

> **学习主线：在 Linux 下，使用 C 语言控制一个模拟车灯寄存器，再用 C++ 将它封装成一个易于使用的控制模块，最后通过 GDB 观察程序运行过程。**

| 项目 | 内容 |
|---|---|
| 学习阶段 | 三个月嵌入式软件实习准备 · 第 1 天 |
| 目标方向 | 吉利等车企嵌入式软件、域控制器系统软件开发实习 |
| 学习基础 | 有少量 Python、C++ 基础，尚未系统学习底层开发 |
| 总计时长 | 6 小时（360 分钟，包含 40 分钟休息） |
| 开发环境 | Linux / Ubuntu / WSL2 Ubuntu |
| 使用工具 | Bash、GCC、G++、GDB、任意文本编辑器 |
| 实践场景 | 模拟汽车车灯控制寄存器 |
| 今日关键词 | 内存、地址、指针、位运算、引用、类、RAII、编译、调试 |

## 今天结束时，你应该能做到什么？

- [ ] 在 Linux 终端创建目录、编辑源文件、编译并运行程序。
- [ ] 解释变量、内存地址、指针、解引用之间的关系。
- [ ] 理解 `uint8_t`、`uint16_t`、`uint32_t` 的含义。
- [ ] 使用位运算独立完成某一位的设置、清除、翻转和读取。
- [ ] 使用 C 指针修改函数外部的变量。
- [ ] 理解 C++ 引用和指针的基本区别。
- [ ] 编写一个带有构造函数、私有成员和成员函数的 C++ 类。
- [ ] 理解 RAII 为什么能够帮助管理资源。
- [ ] 使用 GDB 设置断点、单步执行、观察变量、检查内存。
- [ ] 独立完成两个小型车载软件编程练习。

今天不追求记住所有语法。最重要的是建立一条完整的开发过程。

```text
理解需求
    ↓
设计数据表示方式
    ↓
编写 C / C++ 源代码
    ↓
在 Linux 下编译
    ↓
运行并检查结果
    ↓
使用 GDB 找到问题
    ↓
修改代码并重新验证
```

## 今日时间安排

下面以 09:00 开始为例。如果你从下午或晚上开始，整体顺延即可。

| 时间 | 时长 | 学习内容 | 对应章节 |
|---|---:|---|---|
| 09:00–09:25 | 25 分钟 | Linux 终端、开发环境、编译流程 | ① 1.1、② 2.1 |
| 09:25–10:05 | 40 分钟 | C 数据类型、内存、地址、指针 | ① 1.2–1.3、② 2.2 |
| 10:05–10:15 | 10 分钟 | ☕ 休息 | 离开屏幕 |
| 10:15–10:55 | 40 分钟 | 二进制、十六进制、位运算、寄存器 | ① 1.4–1.5、② 2.3 |
| 10:55–11:30 | 35 分钟 | 手写 C 车灯控制程序、GDB 调试 | ② 2.4–2.5 |
| 11:30–11:45 | 15 分钟 | ☕ 休息 | 喝水、走动 |
| 11:45–12:15 | 30 分钟 | C 指针到 C++ 引用 | ① 1.6、② 2.6 |
| 12:15–12:55 | 40 分钟 | C++ 类封装、构造与析构、RAII | ① 1.7–1.8、② 2.7–2.8 |
| 12:55–13:10 | 15 分钟 | ☕ 休息 | 离开屏幕 |
| 13:10–13:55 | 45 分钟 | 独立作业 A，C 模拟车身状态寄存器 | ③ 3.1 |
| 13:55–14:35 | 40 分钟 | 独立作业 B，C++ 封装与 Linux 调试 | ③ 3.2 |
| 14:35–15:00 | 25 分钟 | 综合验收、面试题、复盘 | ③ 3.3–3.5 |
| **合计** | **360 分钟** | **学习与实践 320 分钟，休息 40 分钟** | |

**教材使用方式：** 教材按知识、例子、作业组织。实际学习时请按照上面的时间表交叉阅读，学完一个知识点就立即敲对应代码。

---

# ① 知识

## 1.1 Linux 是今天的开发平台

### 1.1.1 为什么做汽车嵌入式软件需要学习 Linux？

汽车电子系统中，不同控制器承担着不同职责。例如：

| 系统 | 可能承担的任务 |
|---|---|
| 车身控制器 BCM | 车灯、车窗、门锁、雨刷 |
| 电池管理系统 BMS | 电池状态监测、电压与温度采集 |
| 车辆控制器 VCU | 整车控制策略与状态协调 |
| 智能座舱 | 多媒体、仪表、人机交互 |
| 智驾域控制器 | 传感器数据处理、算法运行、模块通信 |

实际项目可能使用裸机、RTOS、AUTOSAR Classic、Linux、QNX 等不同的软件环境。

即使你的目标控制器本身不运行 Linux，Linux 也可以作为日常编译、交叉编译、测试和调试的平台。

今天先建立一个基础能力：

**拿到一份 C/C++ 源代码，能够在 Linux 终端独立完成编译、运行和调试。**

### 1.1.2 今天需要掌握的 Linux 命令

| 命令 | 含义 | 示例 |
|---|---|---|
| `pwd` | 查看当前所在目录 | `pwd` |
| `ls` | 查看目录内容 | `ls -l` |
| `cd` | 切换目录 | `cd /home/jim/maya/work/day01` |
| `mkdir` | 创建目录 | `mkdir -p /home/jim/maya/work/day01` |
| `cat` | 输出文件内容 | `cat hello.c` |
| `nano` | 在终端编辑文件 | `nano hello.c` |
| `gcc` | 编译 C 程序 | `gcc hello.c -o hello` |
| `g++` | 编译、链接 C++ 程序 | `g++ hello.cpp -o hello_cpp` |
| `./` | 指定当前目录下的路径 | `./hello` |
| `gdb` | 启动调试器 | `gdb ./hello` |
| `echo` | 输出数据 | `echo $?` |
| `man` | 查看命令手册 | `man gcc` |

今天不需要专门背命令。反复使用就能记住。

### 1.1.3 一份 C 代码如何变成可执行程序？

你在 Python 中可能习惯了：

```bash
python3 main.py
```

今天的 C 程序需要先编译：

```bash
gcc main.c -o main
./main
```

典型的编译过程如下：

```text
main.c         C 源文件
  │
  │ 预处理，处理 #include、宏等
  ↓
main.i         预处理后的文件
  │
  │ 编译
  ↓
main.s         汇编代码
  │
  │ 汇编
  ↓
main.o         目标文件
  │
  │ 链接其他目标文件与库
  ↓
main           可执行文件
```

今天先记住四个阶段：

> 预处理 → 编译 → 汇编 → 链接

后续学习 Makefile、CMake、交叉编译时会再次用到。

### 1.1.4 今天统一使用的编译参数

C：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 main.c -o main
```

C++：

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 main.cpp -o main
```

| 参数 | 用途 |
|---|---|
| `-std=c11` | 使用 C11 语言标准 |
| `-std=c++17` | 使用 C++17 语言标准 |
| `-Wall` | 启用一组常用警告 |
| `-Wextra` | 启用额外警告 |
| `-Wpedantic` | 提示部分偏离所选语言标准的写法 |
| `-g` | 添加调试信息，方便 GDB 定位源代码 |
| `-O0` | 关闭大部分优化，方便初学者观察执行过程 |
| `-o` | 指定输出文件名 |

从今天开始养成一个习惯：

**编译成功后，仍然要检查有没有 warning。**

许多类型错误、格式化输出错误和潜在逻辑问题，都可以通过编译器警告提前发现。

---

## 1.2 C 语言的数据类型与内存

### 1.2.1 一个变量到底是什么？

先看下面的代码：

```c
int speed = 60;
```

从程序员的角度，你创建了一个名叫 `speed` 的整数变量，值为 60。

从内存的角度，可以把它理解成程序拥有了一块用来存储整数的空间。

假设当前平台上 `int` 占 4 字节，并且使用小端字节序：

```text
变量名：speed
变量值：60

内存地址（示意）       内容（十六进制）
0x1000                0x3C
0x1001                0x00
0x1002                0x00
0x1003                0x00
```

为什么是 `0x3C`？

```text
十进制：60
十六进制：0x3C
二进制：0011 1100
```

同一个数可以使用不同进制表示。

今天先理解三个概念：

| 概念 | 示例 | 含义 |
|---|---|---|
| 变量名 | `speed` | 程序中访问对象的名字 |
| 变量值 | `60` | 对象当前存储的数据 |
| 变量地址 | `&speed` | 对象在内存中的位置 |

### 1.2.2 bit 和 Byte

```text
1 bit  = 一个二进制位，只能为 0 或 1
1 Byte = 一个字节，在今天的 Linux 环境中为 8 bit
```

一个 8 位无符号整数：

```text
0000 0000 = 0
0000 0001 = 1
0000 0010 = 2
1111 1111 = 255
```

因此，8 位无符号整数有：

```text
2^8 = 256 种组合
取值范围为 0～255
```

### 1.2.3 常见 C 数据类型

以下是常见 64 位 Linux 环境中的典型结果，具体大小应当使用 `sizeof` 验证。

| 类型 | 常见大小 | 典型用途 |
|---|---:|---|
| `char` | 1 字节 | 字符、字节数据 |
| `short` | 2 字节 | 较小整数 |
| `int` | 4 字节 | 一般整数 |
| `long` | 8 字节 | 较大整数，大小依赖平台 |
| `float` | 4 字节 | 单精度浮点数 |
| `double` | 8 字节 | 双精度浮点数 |
| `int *` | 8 字节 | 指向 `int` 的指针 |

注意：

- C 语言没有规定所有平台上的 `int` 都是 4 字节。
- 很多 32 位 MCU 上的指针占 4 字节。
- 今天在电脑上测量出的结果不能直接套用到所有车载芯片上。

### 1.2.4 为什么嵌入式开发经常使用 `uint8_t`？

假设你正在设计车载通信数据：

```text
第 0 字节：车灯状态
第 1 字节：车门状态
第 2～3 字节：车速原始值
```

此时，数据宽度就是接口的一部分。

C 语言可以通过以下头文件使用固定宽度整数类型：

```c
#include <stdint.h>
```

| 类型 | 位数 | 取值范围 |
|---|---:|---|
| `uint8_t` | 8 | 0～255 |
| `int8_t` | 8 | -128～127 |
| `uint16_t` | 16 | 0～65535 |
| `int16_t` | 16 | -32768～32767 |
| `uint32_t` | 32 | 0～4294967295 |

这些精确宽度类型在平台支持对应整数表示时提供，今天的常规 Linux 环境均可使用。

例如：

```c
uint8_t light_status = 0;
uint16_t vehicle_speed = 100;
uint32_t timestamp = 100000;
```

仅从变量声明就能看出每个字段需要多少位。

**今日动手任务：完成例子 2.2，亲自测量数据类型的大小。**

---

## 1.3 C 指针：通过地址访问数据

这是今天最重要的知识点之一。

### 1.3.1 什么是指针？

```c
int speed = 60;
int *p = &speed;
```

逐行理解：

```c
int speed = 60;
```

定义一个整数变量，值为 60。

```c
int *p;
```

定义一个指针变量 `p`，它可以指向 `int` 类型的对象。

```c
p = &speed;
```

取得 `speed` 的地址，保存到 `p` 中。

假设：

```text
变量 speed 的地址 = 0x1000
变量 p 的地址     = 0x2000
```

那么内存关系可以画成：

```text
        p                            speed
  地址 0x2000                     地址 0x1000
┌─────────────┐                 ┌─────────────┐
│   0x1000    │ ──────────────→ │     60      │
└─────────────┘                 └─────────────┘
```

指针变量自己也有内存空间，它保存的是一个地址值。

### 1.3.2 `&` 和 `*` 分别是什么？

```c
int speed = 60;
int *p = &speed;
```

| 表达式 | 示例结果 | 含义 |
|---|---|---|
| `speed` | `60` | 变量的值 |
| `&speed` | `0x1000` | 变量的地址 |
| `p` | `0x1000` | 指针保存的地址 |
| `*p` | `60` | 访问该地址对应的对象 |
| `&p` | `0x2000` | 指针变量自身的地址 |

两个符号先记住：

```text
&变量名  → 取地址
*指针    → 解引用，访问指针指向的对象
```

注意 `*` 在不同位置含义不同：

```c
int *p;       // 声明指针
*p = 80;      // 解引用并写入数据
```

### 1.3.3 为什么修改 `*p` 会改变 `speed`？

```c
int speed = 60;
int *p = &speed;

*p = 80;
```

因为 `p` 指向的就是 `speed`。

```text
修改前：

p ─────→ speed = 60

执行 *p = 80 后：

p ─────→ speed = 80
```

此时：

```c
printf("%d\n", speed);
```

输出：

```text
80
```

### 1.3.4 为什么函数需要指针？

观察下面的函数：

```c
void set_speed(int value)
{
    value = 100;
}
```

调用：

```c
int speed = 60;
set_speed(speed);
```

调用完成后，`speed` 依然是 60。

原因是 C 语言采用值传递，函数参数 `value` 得到的是原值的副本。

想修改外面的 `speed`，可以传入它的地址：

```c
void set_speed(int *value)
{
    *value = 100;
}
```

调用：

```c
int speed = 60;
set_speed(&speed);
```

此时 `speed` 变成了 100。

严格来说，传指针时依然是值传递。被复制到函数参数中的是地址值，函数通过这个地址找到了原来的对象。

### 1.3.5 指针在嵌入式开发中的用途

| 场景 | 指针的作用 |
|---|---|
| 外设寄存器访问 | 访问硬件映射的地址 |
| 通信数据处理 | 访问接收缓冲区 |
| 驱动接口 | 将结果写回调用方 |
| 大型数据结构 | 减少不必要的数据复制 |
| 动态内存管理 | 访问分配得到的内存 |

### 1.3.6 今天必须避免的三个错误

**错误一：使用未初始化的指针。**

```c
int *p;
*p = 100;  // 错误，p 没有指向已知有效对象
```

正确写法：

```c
int speed = 0;
int *p = &speed;
*p = 100;
```

**错误二：解引用空指针。**

```c
int *p = NULL;
*p = 100;  // 错误
```

如果函数允许调用者传入空指针，应在解引用之前检查：

```c
if (p != NULL)
{
    *p = 100;
}
```

**错误三：混淆地址和值。**

```c
int speed = 60;
int *p = &speed;

p = 80;   // 错误，试图将普通整数作为地址赋给指针
```

应该写成：

```c
*p = 80;
```

未初始化指针、空指针解引用等错误可能导致程序崩溃，也可能出现其他不可预测的结果。

> 今天学习指针时，每次看到一个指针，都问自己三个问题：它指向谁？那个对象还有效吗？我现在需要地址还是对象的值？

---

## 1.4 二进制、十六进制和位运算

### 1.4.1 为什么汽车软件需要位运算？

假设要记录以下车灯的状态：

- 近光灯是否开启。
- 远光灯是否开启。
- 左转向灯是否开启。
- 右转向灯是否开启。

每个状态只有开启、关闭两种情况，用一个二进制位就能表示。

我们可以把四个状态放进同一个字节中。

```text
位编号    bit7 bit6 bit5 bit4 bit3 bit2 bit1 bit0
          ┌────┬────┬────┬────┬────┬────┬────┬────┐
状态      │ 0  │ 0  │ 0  │ 0  │ 0  │ 1  │ 0  │ 1  │
          └────┴────┴────┴────┴────┴────┴────┴────┘
                                │    │    │    │
                                │    │    │    └── 近光灯
                                │    │    └─────── 远光灯
                                │    └──────────── 左转向灯
                                └───────────────── 右转向灯
```

当前状态：

```text
0000 0101 = 0x05 = 5
```

表示近光灯和左转向灯同时开启。

这是今天自行定义的教学协议，实际车型的信号布局由具体硬件手册和通信协议决定。

### 1.4.2 位编号从 0 开始

```text
bit      7    6    5    4    3    2    1    0
权重    128   64   32   16    8    4    2    1
```

例如：

```text
0000 0101

= 2^2 + 2^0
= 4 + 1
= 5
```

常用对应关系：

| 二进制 | 十六进制 | 十进制 |
|---|---|---:|
| `0000 0001` | `0x01` | 1 |
| `0000 0010` | `0x02` | 2 |
| `0000 0100` | `0x04` | 4 |
| `0000 1000` | `0x08` | 8 |
| `0001 0000` | `0x10` | 16 |
| `1000 0000` | `0x80` | 128 |
| `1111 1111` | `0xFF` | 255 |

一个十六进制数字对应四个二进制位，所以一个字节可以用两位十六进制数字表示。

### 1.4.3 六种常用位运算

| 运算符 | 名称 | 示例 | 结果 |
|---|---|---|---|
| `&` | 按位与 | `5 & 3` | `1` |
| `\|` | 按位或 | `5 \| 3` | `7` |
| `^` | 按位异或 | `5 ^ 3` | `6` |
| `~` | 按位取反 | `(uint8_t)~0x05u` | `0xFA` |
| `<<` | 左移 | `1u << 3` | `8` |
| `>>` | 右移 | `8u >> 2` | `2` |

#### 按位与 `&`

两个位均为 1，结果才为 1。

```text
  0000 0101    5
& 0000 0011    3
-----------
  0000 0001    1
```

常用于检查某一位。

#### 按位或 `|`

两个位中至少一个为 1，结果就为 1。

```text
  0000 0101    5
| 0000 0011    3
-----------
  0000 0111    7
```

常用于设置某一位。

#### 按位异或 `^`

两个位不同，结果为 1。

```text
  0000 0101    5
^ 0000 0011    3
-----------
  0000 0110    6
```

常用于翻转某一位。

#### 按位取反 `~`

将每一位的 0 和 1 互换。

只观察低 8 位时：

```text
  0000 0101
~
-----------
  1111 1010
```

C 的整数提升规则可能导致取反操作实际发生在更宽的整数类型上。今天处理一个字节时，显式转换为 `uint8_t` 可以保留需要的低 8 位。

#### 左移 `<<`

```c
1u << 0   // 0000 0001
1u << 1   // 0000 0010
1u << 2   // 0000 0100
1u << 3   // 0000 1000
```

`1u` 表示无符号整数 1。

通过左移可以方便地构造只包含一个目标位的掩码。

### 1.4.4 什么是掩码 Mask？

假设想操作第 2 位：

```c
uint8_t mask = (uint8_t)(1u << 2);
```

得到：

```text
0000 0100
```

这个数用来选中目标位，因此称为掩码。

可以给它定义一个有意义的名字：

```c
#define LEFT_SIGNAL (1u << 2)
```

之后看到：

```c
reg |= LEFT_SIGNAL;
```

就可以直接理解为开启左转向灯。

### 1.4.5 今天必须掌握的四个公式

假设：

```c
uint8_t reg = 0;
uint8_t mask = (uint8_t)(1u << n);
```

其中 `n` 在 0～7 范围内。

| 目的 | 写法 | 含义 |
|---|---|---|
| 置 1 | `reg \|= mask;` | 开启目标位 |
| 清 0 | `reg &= (uint8_t)~mask;` | 关闭目标位 |
| 翻转 | `reg ^= mask;` | 0 变 1，1 变 0 |
| 读取 | `(reg & mask) != 0u` | 判断目标位是否为 1 |

#### 例一：开启左转向灯

原有近光灯已开启：

```text
  0000 0001    当前状态
| 0000 0100    左转向灯掩码
-----------
  0000 0101    新状态
```

代码：

```c
reg |= (1u << 2);
```

#### 例二：关闭近光灯

```text
  0000 0101    当前状态
& 1111 1110    近光灯掩码取反
-----------
  0000 0100    新状态
```

代码：

```c
reg &= (uint8_t)~(1u << 0);
```

#### 例三：判断左转向灯是否开启

```c
if ((reg & (1u << 2)) != 0u)
{
    printf("Left signal is ON\n");
}
```

注意：

```c
(reg & (1u << 2)) == 1u
```

这种判断通常是错误的。

第 2 位开启时，按位与得到的是 `4`，而非 `1`。因此通常判断结果是否非零。

### 1.4.6 区分位运算和逻辑运算

| 位运算 | 逻辑运算 |
|---|---|
| `&` | `&&` |
| `\|` | `\|\|` |
| `~` | `!` |

例如：

```c
5 & 2    // 结果为 0
5 && 2   // 结果为 1
```

因为：

```text
5 = 0101
2 = 0010
```

按位与的结果为 0，但两个数作为逻辑条件都为真。

---

## 1.5 从普通变量理解硬件寄存器

### 1.5.1 什么是寄存器？

在嵌入式开发中，许多外设通过一组寄存器提供控制和状态接口。

例如，一个教学用车灯控制寄存器可能具有以下定义：

| 位 | 名称 | 功能 |
|---|---|---|
| bit0 | LOW_BEAM | 近光灯 |
| bit1 | HIGH_BEAM | 远光灯 |
| bit2 | LEFT_SIGNAL | 左转向灯 |
| bit3 | RIGHT_SIGNAL | 右转向灯 |
| bit4～7 | RESERVED | 保留位，操作其他位时保持原值 |

今天使用一个普通变量来模拟它：

```c
uint8_t light_reg = 0;
```

操作方式：

```c
light_reg |= (1u << 0);
```

含义是把最低位置为 1。

实际 MCU 上，部分硬件寄存器会映射至特定地址，软件通过芯片厂商提供的寄存器定义访问它们。

### 1.5.2 为什么要保留其他位？

假设现在寄存器是：

```text
1010 0001
```

想开启左转向灯。

错误写法：

```c
reg = (1u << 2);
```

结果：

```text
0000 0100
```

之前的其他状态全部丢失。

正确写法：

```c
reg |= (1u << 2);
```

结果：

```text
1010 0101
```

只改变需要设置的位。

这种先读取原值、修改目标位、再写回的过程称为 **Read-Modify-Write（读—改—写）**。

### 1.5.3 初步认识 `volatile`

以后阅读嵌入式代码时，你可能会见到：

```c
volatile uint32_t status_reg;
```

`volatile` 提示编译器，该对象可能受到程序当前执行路径之外的因素影响，需要按照语言实现的要求保留相关访问。

例如，硬件可能主动更新某个状态寄存器。

今天先记住：

- `volatile` 常用于硬件寄存器等特殊对象。
- 它不能自动保证原子性。
- 它不能代替线程同步机制。

本课使用普通变量模拟寄存器，不需要添加 `volatile`。真实硬件还可能有只读、写 1 清零等特殊规则，需要按照芯片手册操作，不能直接照搬所有模拟代码。

---

## 1.6 从 C 指针过渡到 C++ 引用

### 1.6.1 同一个需求，两种写法

需求：通过函数将外部变量修改为 100。

C 指针：

```c
void set_speed(int *speed)
{
    *speed = 100;
}
```

调用：

```c
set_speed(&speed);
```

C++ 引用：

```cpp
void set_speed(int& speed)
{
    speed = 100;
}
```

调用：

```cpp
set_speed(speed);
```

C++ 引用可以先理解成一个已有对象的别名。

### 1.6.2 引用示意

```cpp
int speed = 60;
int& ref = speed;

ref = 80;
```

此时：

```text
speed ──┐
        ├──→ 同一个 int 对象，值为 80
ref   ──┘
```

因此：

```cpp
std::cout << speed;
```

输出：

```text
80
```

### 1.6.3 指针和引用的区别

| 对比项 | 指针 | 引用 |
|---|---|---|
| 定义 | `int* p = &x;` | `int& r = x;` |
| 修改对象 | `*p = 10;` | `r = 10;` |
| 表示空值 | 可以为 `nullptr` | 合法引用必须绑定有效对象 |
| 重新指向其他对象 | 可以 | 初始化后不能重新绑定 |
| 常见用途 | 可选对象、缓冲区、底层接口 | 参数传递、对象别名 |

注意：

```cpp
int a = 10;
int b = 20;

int& r = a;
r = b;
```

这里发生的是：

```text
a 被赋值为 20
r 仍然引用 a
```

引用不会因此改为引用 `b`。

### 1.6.4 初步认识 `const`

```cpp
void print_speed(const int& speed)
{
    std::cout << speed << '\n';
}
```

`const` 表示不能通过这个引用修改所引用的对象。

以后经常遇到：

```cpp
void process_data(const Data& data);
```

当对象较大时，这种方式可以避免复制整个对象，同时限制函数通过该引用修改数据。

对于 `int`、`uint8_t` 这样的小型数据，直接按值传递通常就足够了。

---

## 1.7 C++ 类：把状态和操作组织在一起

### 1.7.1 C 语言写法

在 C 中，我们可能这样设计：

```c
uint8_t light_reg = 0;

light_on(&light_reg, LOW_BEAM);
light_off(&light_reg, LOW_BEAM);
```

状态变量与操作函数分开存在。

如果其他代码直接写：

```c
light_reg = 255;
```

就可能破坏原有的状态管理约定。

### 1.7.2 C++ 类的写法

可以使用一个类把状态与操作放在一起：

```cpp
class LightController
{
private:
    std::uint8_t reg_;

public:
    LightController();

    void turn_on(std::uint8_t mask);
    void turn_off(std::uint8_t mask);
};
```

使用时：

```cpp
LightController light;

light.turn_on(1u);
light.turn_off(1u);
```

类主要包含：

| 概念 | 示例 | 作用 |
|---|---|---|
| 类 | `LightController` | 描述一种对象的结构和行为 |
| 对象 | `light` | 类的具体实例 |
| 成员变量 | `reg_` | 保存对象状态 |
| 成员函数 | `turn_on()` | 提供对象操作 |
| `private` | 私有区域 | 限制外部直接访问 |
| `public` | 公有区域 | 提供可调用接口 |

变量名末尾的 `_` 是一种常见的成员变量命名习惯。

### 1.7.3 构造函数

```cpp
LightController() : reg_(0)
{
}
```

创建对象时自动调用：

```cpp
LightController light;
```

`reg_(0)` 表示在初始化阶段把 `reg_` 初始化为 0。

构造函数有两个特点：

- 名字和类名相同。
- 没有返回类型。

在嵌入式程序中，明确初始化很重要。一个状态变量如果初始值不确定，后续控制逻辑就可能出现意外结果。

### 1.7.4 `const` 成员函数

```cpp
std::uint8_t value() const
{
    return reg_;
}
```

末尾的 `const` 表明这个函数不会通过当前对象修改普通成员变量。

对于读取状态的函数，这是一种很有用的接口约定。

---

## 1.8 RAII：资源的获取和释放

### 1.8.1 什么是资源？

常见资源包括：

- 动态分配的内存。
- 打开的文件。
- 网络连接。
- 互斥锁。
- 设备句柄。

很多资源在使用完后都需要释放。

例如，C 语言打开文件：

```c
FILE *fp = fopen("vehicle.log", "w");
```

使用结束后需要：

```c
fclose(fp);
```

如果函数中间有多个提前返回的位置，就有可能忘记关闭文件。

### 1.8.2 析构函数

C++ 中可以定义析构函数：

```cpp
~LightController()
{
    std::cout << "Destroyed\n";
}
```

析构函数在对象生命周期结束时执行。

例如：

```cpp
{
    LightController light;
}   // 离开作用域，light 的析构函数执行
```

### 1.8.3 什么是 RAII？

RAII 全称为 Resource Acquisition Is Initialization，通常译为资源获取即初始化。

核心思路是将资源的生命周期与对象的生命周期绑定。

```text
进入作用域
    ↓
构造对象，获取资源
    ↓
使用资源
    ↓
离开作用域
    ↓
析构对象，释放资源
```

例如：

```cpp
{
    std::ofstream log("vehicle.log");
    log << "Light ON\n";
}
```

`std::ofstream` 对象离开作用域后，会负责关闭它管理的文件。

即使函数在正常执行过程中提前 `return`，已经构造完成的局部对象也会执行析构。

### 1.8.4 为什么域控制器系统软件需要它？

在长期运行的软件中，如果文件句柄、内存、锁等资源没有正确释放，可能逐渐影响系统运行。

RAII 可以帮助开发者减少遗漏释放资源的情况，使资源所有权和释放时机更加清晰。

今天理解文件资源这一种情况就够了。后续再学习智能指针、互斥锁和线程管理。

---

# ② 例子

> **实践要求：先预测输出，再手敲代码，最后运行验证。**  
> 每个例子至少主动修改一个参数，观察程序结果如何变化。

建议所有文件放在同一个目录：

```text
/home/jim/maya/work/day01/
├── hello.c
├── memory.c
├── bits.c
├── light.c
├── reference.cpp
├── light.cpp
├── log_c.c
├── log_cpp.cpp
├── homework_a.c
├── homework_b.cpp
└── notes.md
```

其中后两个源文件和 `notes.md` 由你独立完成。

---

## 2.1 例子一：在 Linux 下运行第一个 C 程序

**对应学习时间：09:00–09:25**

### 第一步：检查环境

打开 Linux 终端：

```bash
pwd
uname -m
gcc --version
g++ --version
gdb --version
```

如果 Ubuntu 或 WSL2 Ubuntu 中缺少相关工具，可以安装：

```bash
sudo apt update
sudo apt install -y build-essential gdb nano
```

安装完成后重新执行上面的版本检查。

### 第二步：创建学习目录

```bash
mkdir -p /home/jim/maya/work/day01
cd /home/jim/maya/work/day01
pwd
```

如果当前用户名为 `jim`，预期输出：

```text
/home/jim/work/day01
```

如果课程文件已经统一放在 `/home/jim/maya/work/day01/`，则直接使用：

```bash
cd /home/jim/maya/work/day01
```

后续所有命令在同一个学习目录执行。

### 第三步：编写第一个 C 程序

```bash
nano hello.c
```

输入：

```c
#include <stdio.h>

int main(void)
{
    int speed = 60;

    printf("Hello, Embedded Linux!\n");
    printf("Vehicle speed: %d km/h\n", speed);

    return 0;
}
```

Nano 的基本操作：

```text
Ctrl + O    保存
Enter       确认文件名
Ctrl + X    退出
```

也可以使用 VS Code 等熟悉的编辑器。

### 第四步：编译

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 hello.c -o hello
```

编译成功时通常不会输出信息。

查看目录：

```bash
ls -l
```

应该能看到：

```text
hello
hello.c
```

### 第五步：运行

```bash
./hello
```

预期输出：

```text
Hello, Embedded Linux!
Vehicle speed: 60 km/h
```

立即执行：

```bash
echo $?
```

预期输出：

```text
0
```

`$?` 保存上一条命令的退出状态。程序正常完成并返回 0，是 Linux 环境中常见的成功约定。

### 第六步：主动制造一次编译错误

把：

```c
int speed = 60;
```

改为：

```c
int speed = 60
```

故意删掉分号，然后重新编译。

你可能会看到类似：

```text
error: expected ',' or ';' before 'printf'
```

观察错误信息中的文件名、行号和原因。

修复分号后再次编译运行。

推荐使用：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 hello.c -o hello && ./hello
```

`&&` 表示前一条命令成功后才执行后一条，可以避免编译失败后误运行之前生成的旧程序。

### 有余力时观察编译过程

```bash
gcc -E hello.c -o hello.i
gcc -S hello.c -o hello.s
gcc -c hello.c -o hello.o
gcc hello.o -o hello
ls -lh
```

不要求看懂汇编代码。今天只需确认编译过程确实可以拆成多个阶段。

**本例验收：**

- [ ] 独立编译并运行 `hello.c`。
- [ ] 把车速改成 88，重新编译后看到正确结果。
- [ ] 能够解释 `hello.c` 与 `hello` 的区别。
- [ ] 能够看懂一次缺少分号的错误提示。

---

## 2.2 例子二：亲眼观察变量、地址和指针

**对应学习时间：09:25–10:05**

文件名：`memory.c`

```c
#include <stdint.h>
#include <stdio.h>

static void change_by_value(int value)
{
    value = 100;
    printf("Inside change_by_value: %d\n", value);
}

static void change_by_pointer(int *value)
{
    if (value != NULL)
    {
        *value = 100;
    }
}

int main(void)
{
    int speed = 60;
    int *p = &speed;

    printf("=== Type sizes ===\n");

    printf("sizeof(char)     = %zu\n", sizeof(char));
    printf("sizeof(int)      = %zu\n", sizeof(int));
    printf("sizeof(long)     = %zu\n", sizeof(long));
    printf("sizeof(uint8_t)  = %zu\n", sizeof(uint8_t));
    printf("sizeof(uint16_t) = %zu\n", sizeof(uint16_t));
    printf("sizeof(uint32_t) = %zu\n", sizeof(uint32_t));
    printf("sizeof(p)        = %zu\n", sizeof(p));

    printf("\n=== Pointer ===\n");

    printf("speed  = %d\n", speed);
    printf("&speed = %p\n", (void *)&speed);
    printf("p      = %p\n", (void *)p);
    printf("*p     = %d\n", *p);
    printf("&p     = %p\n", (void *)&p);

    *p = 80;

    printf("\nAfter *p = 80: speed = %d\n", speed);

    change_by_value(speed);
    printf("After value call: speed = %d\n", speed);

    change_by_pointer(&speed);
    printf("After pointer call: speed = %d\n", speed);

    return 0;
}
```

这里的 `static` 用于限制函数的链接可见范围，使这些辅助函数仅在本源文件内使用。今天先照着写即可。

### 编译运行

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 memory.c -o memory
./memory
```

### 典型输出

以下以常见 64 位 Linux 环境为例，地址仅为示意。

```text
=== Type sizes ===
sizeof(char)     = 1
sizeof(int)      = 4
sizeof(long)     = 8
sizeof(uint8_t)  = 1
sizeof(uint16_t) = 2
sizeof(uint32_t) = 4
sizeof(p)        = 8

=== Pointer ===
speed  = 60
&speed = 0x7ffd1234567c
p      = 0x7ffd1234567c
*p     = 60
&p     = 0x7ffd12345670

After *p = 80: speed = 80
Inside change_by_value: 100
After value call: speed = 80
After pointer call: speed = 100
```

### 重点观察

**观察一：`&speed` 和 `p` 相同。**

```text
&speed = 0x7ffd1234567c
p      = 0x7ffd1234567c
```

说明指针保存了 `speed` 的地址。

**观察二：`&p` 和 `p` 不同。**

```text
p  = 指针保存的地址
&p = 指针变量自己的地址
```

**观察三：两次函数调用的结果不同。**

```text
After value call: speed = 80
After pointer call: speed = 100
```

一个修改副本，另一个通过地址修改原对象。

### 今天认识三个格式说明符

| 写法 | 含义 |
|---|---|
| `%d` | 输出 `int` |
| `%zu` | 输出 `sizeof` 所返回的 `size_t` |
| `%p` | 输出指针地址，参数转换为 `void *` |

### 动手修改

增加一个新变量：

```c
int rpm = 1500;
```

然后让 `p` 指向 `rpm`：

```c
p = &rpm;
*p = 2000;
```

在程序最后打印：

```c
printf("speed = %d\n", speed);
printf("rpm = %d\n", rpm);
```

先预测结果，再运行。

预期：

```text
speed = 100
rpm = 2000
```

**本例验收：**

合上教材后，能够自己写出以下三行，并解释每一行：

```c
int x = 10;
int *p = &x;
*p = 20;
```

---

## 2.3 例子三：用一个字节控制四个车灯状态

**对应学习时间：10:15–10:55**

文件名：`bits.c`

```c
#include <stdint.h>
#include <stdio.h>

#define LOW_BEAM     (1u << 0)
#define HIGH_BEAM    (1u << 1)
#define LEFT_SIGNAL  (1u << 2)
#define RIGHT_SIGNAL (1u << 3)

static void print_bits(uint8_t value)
{
    for (int i = 7; i >= 0; --i)
    {
        printf("%u", ((unsigned)value >> i) & 1u);

        if (i == 4)
        {
            putchar(' ');
        }
    }
}

static void show_status(uint8_t reg)
{
    printf("0x%02X | ", (unsigned)reg);
    print_bits(reg);
    putchar('\n');
}

int main(void)
{
    uint8_t reg = 0;

    printf("Initial:       ");
    show_status(reg);

    reg |= LOW_BEAM;
    printf("Low beam ON:   ");
    show_status(reg);

    reg |= LEFT_SIGNAL;
    printf("Left ON:       ");
    show_status(reg);

    reg &= (uint8_t)~LOW_BEAM;
    printf("Low beam OFF:  ");
    show_status(reg);

    reg ^= RIGHT_SIGNAL;
    printf("Right toggle:  ");
    show_status(reg);

    if ((reg & LEFT_SIGNAL) != 0u)
    {
        printf("Left signal is ON\n");
    }

    return 0;
}
```

### 编译运行

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 bits.c -o bits
./bits
```

### 预期输出

```text
Initial:       0x00 | 0000 0000
Low beam ON:   0x01 | 0000 0001
Left ON:       0x05 | 0000 0101
Low beam OFF:  0x04 | 0000 0100
Right toggle:  0x0C | 0000 1100
Left signal is ON
```

### 如何理解 `print_bits()`？

核心语句是：

```c
((unsigned)value >> i) & 1u
```

假设：

```text
value = 0000 0101
```

现在想读取 bit2：

```text
0000 0101 >> 2
= 0000 0001
```

再与 1：

```text
0000 0001 & 0000 0001
= 0000 0001
```

得到目标位的值 1。

循环从 bit7 开始，依次输出到 bit0，就获得了完整的二进制表示。

### 动手修改一

继续执行：

```c
reg ^= RIGHT_SIGNAL;
```

再打印状态。

预测：

```text
0x04 | 0000 0100
```

这说明同一个位连续翻转两次会回到原始状态。

### 动手修改二

把初始值改为：

```c
uint8_t reg = 0xA0;
```

重新编译运行。

应该得到以下状态变化：

```text
0xA0
0xA1
0xA5
0xA4
0xAC
```

观察高四位是否始终保持为 `1010`。

### 动手修改三

试着完成下面三个操作：

1. 开启远光灯。
2. 关闭左转向灯。
3. 判断远光灯是否开启。

要求每一步均打印十六进制和二进制。

---

## 2.4 例子四：把 C 指针与寄存器操作结合

**对应学习时间：10:55–11:30，与下一节调试共用 35 分钟**

前面的 `bits.c` 直接在 `main()` 中修改变量。

现在将每一种操作提取为函数，让调用者能够重复使用。

文件名：`light.c`

```c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define LOW_BEAM     (1u << 0)
#define HIGH_BEAM    (1u << 1)
#define LEFT_SIGNAL  (1u << 2)
#define RIGHT_SIGNAL (1u << 3)

static void light_on(uint8_t *reg, uint8_t mask)
{
    *reg |= mask;
}

static void light_off(uint8_t *reg, uint8_t mask)
{
    *reg &= (uint8_t)~mask;
}

static void light_toggle(uint8_t *reg, uint8_t mask)
{
    *reg ^= mask;
}

static bool light_is_on(uint8_t reg, uint8_t mask)
{
    return (reg & mask) != 0u;
}

static void show_status(uint8_t reg)
{
    printf("Register = 0x%02X\n", (unsigned)reg);
}

int main(void)
{
    uint8_t light_reg = 0;

    show_status(light_reg);

    light_on(&light_reg, LOW_BEAM);
    show_status(light_reg);

    light_on(&light_reg, LEFT_SIGNAL);
    show_status(light_reg);

    light_off(&light_reg, LOW_BEAM);
    show_status(light_reg);

    light_toggle(&light_reg, RIGHT_SIGNAL);
    show_status(light_reg);

    printf("Left signal: %s\n",
           light_is_on(light_reg, LEFT_SIGNAL) ? "ON" : "OFF");

    return 0;
}
```

本例约定修改函数的调用者必须传入有效的非空指针，并且读取函数使用单个位的掩码。

### 编译运行

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 light.c -o light
./light
```

### 预期输出

```text
Register = 0x00
Register = 0x01
Register = 0x05
Register = 0x04
Register = 0x0C
Left signal: ON
```

### 核心理解

下面这行是今天 C 语言部分的重点：

```c
light_on(&light_reg, LEFT_SIGNAL);
```

假设当前状态：

```text
light_reg = 0000 0001
```

调用时：

```text
&light_reg ───────────→ reg
LEFT_SIGNAL = 0x04 ───→ mask
```

进入函数：

```c
*reg |= mask;
```

等价于：

```c
*reg = (uint8_t)(*reg | mask);
```

也就是：

```text
读取原来的值     0000 0001
按位或           0000 0100
                -----------
写回新的值       0000 0101
```

由于 `reg` 指向 `main()` 中的 `light_reg`，函数结束后修改仍然存在。

### 为什么查询函数没有传指针？

```c
static bool light_is_on(uint8_t reg, uint8_t mask)
```

查询函数只需要读取一个字节，无须修改原变量。

直接按值传入即可。

这是开始设计函数接口时需要养成的思维：

- 函数需要修改调用方的数据吗？
- 函数只需要读取数据吗？
- 数据复制的成本高吗？
- 参数是否允许为空？

---

## 2.5 例子五：第一次使用 GDB 调试 C 程序

### 2.5.1 启动 GDB

确保编译时使用了 `-g -O0`。

```bash
gdb -q ./light
```

进入后会看到：

```text
(gdb)
```

接下来的命令在 GDB 内输入。

### 2.5.2 设置断点

```gdb
break light_on
run
```

程序将在第一次进入 `light_on()` 时暂停。

可能看到：

```text
Register = 0x00

Breakpoint 1, light_on (reg=0x..., mask=1)
    at light.c:...
```

断点的作用是让程序在指定位置暂停，方便观察当前状态。

### 2.5.3 查看变量

```gdb
print reg
print *reg
print mask
```

典型结果：

```text
$1 = (uint8_t *) 0x...
$2 = 0 '\000'
$3 = 1 '\001'
```

部分 GDB 版本会把 `uint8_t` 同时显示为数字和字符。

如果想明确看到十进制数值：

```gdb
print (unsigned int)*reg
```

使用十六进制查看：

```gdb
print/x *reg
print/x mask
```

预期分别为：

```text
0x0
0x1
```

使用二进制查看：

```gdb
print/t *reg
```

### 2.5.4 直接观察内存

```gdb
x/1xb reg
```

含义：

```text
x     examine，检查内存
1     查看一个单位
x     使用十六进制显示
b     单位是一个字节
```

预期：

```text
0x...: 0x00
```

请注意，此处使用的是 `reg`，因为它本身已经是地址。

### 2.5.5 单步执行

执行：

```gdb
next
```

当前的：

```c
*reg |= mask;
```

在常见的调试环境下执行完成后，查看：

```gdb
print/x *reg
x/1xb reg
```

预期可以观察到：

```text
0x01
```

如果当前停在函数结束位置，也可以通过 `finish` 回到调用方后查看 `light_reg`。

### 2.5.6 继续执行到第二次断点

```gdb
continue
```

程序再次进入 `light_on()`。

执行：

```gdb
print/x *reg
print/x mask
```

现在应该是：

```text
*reg = 0x01
mask = 0x04
```

执行：

```gdb
next
print/x *reg
```

预期：

```text
0x05
```

你刚刚通过调试器亲眼观察到了：

```text
0x01 | 0x04 = 0x05
```

### 2.5.7 查看函数调用关系

断点暂停期间输入：

```gdb
backtrace
```

可能看到：

```text
#0  light_on (...) at light.c:...
#1  main () at light.c:...
```

表明当前正在 `light_on()` 中执行，该函数由 `main()` 调用。

之后可以使用：

```gdb
finish
print/x light_reg
continue
quit
```

### 今日 GDB 速查表

| 命令 | 缩写 | 用途 |
|---|---|---|
| `break main` | `b main` | 在函数入口设置断点 |
| `run` | `r` | 启动程序 |
| `next` | `n` | 执行下一行，通常跳过函数内部 |
| `step` | `s` | 执行下一步，可以进入函数 |
| `print x` | `p x` | 查看变量 |
| `print/x x` | `p/x x` | 十六进制查看 |
| `print/t x` | `p/t x` | 二进制查看 |
| `continue` | `c` | 继续运行 |
| `backtrace` | `bt` | 查看调用栈 |
| `finish` | — | 执行到当前函数返回 |
| `list` | `l` | 查看附近源代码 |
| `x/1xb addr` | — | 查看指定地址的一个字节 |
| `quit` | `q` | 退出调试器 |

**本例验收：**

- [ ] 能在 `light_on()` 设置断点。
- [ ] 能够通过 GDB 查看指针地址及其指向的数据。
- [ ] 能够观察寄存器从 `0x01` 变成 `0x05`。
- [ ] 能够说出 `next` 和 `step` 的区别。

---

## 2.6 例子六：对比 C++ 的值传递、指针和引用

**对应学习时间：11:45–12:15**

文件名：`reference.cpp`

```cpp
#include <iostream>

void change_by_value(int value)
{
    value = 100;
    std::cout << "Inside value function: " << value << '\n';
}

void change_by_pointer(int* value)
{
    if (value != nullptr)
    {
        *value = 100;
    }
}

void change_by_reference(int& value)
{
    value = 100;
}

int main()
{
    int speed = 60;

    std::cout << "Initial: " << speed << '\n';

    change_by_value(speed);
    std::cout << "After value: " << speed << '\n';

    change_by_pointer(&speed);
    std::cout << "After pointer: " << speed << '\n';

    speed = 60;

    change_by_reference(speed);
    std::cout << "After reference: " << speed << '\n';

    int& ref = speed;

    std::cout << "&speed = " << &speed << '\n';
    std::cout << "&ref   = " << &ref << '\n';

    return 0;
}
```

### 编译运行

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 reference.cpp -o reference
./reference
```

### 预期输出

```text
Initial: 60
Inside value function: 100
After value: 60
After pointer: 100
After reference: 100
&speed = 0x...
&ref   = 0x...
```

最后两个地址应当相同。

### 重点对比

| 方式 | 函数参数 | 调用方式 | 能否修改原变量 |
|---|---|---|---|
| 值传递 | `int value` | `func(speed)` | 否 |
| 指针传递 | `int* value` | `func(&speed)` | 可以 |
| 引用传递 | `int& value` | `func(speed)` | 可以 |

### 动手修改

定义以下函数：

```cpp
void increase_speed(int& speed, int delta)
{
    speed += delta;
}
```

调用：

```cpp
int speed = 60;
increase_speed(speed, 15);
```

预期结果为 75。

再把 `int& speed` 改成 `int speed`，重新运行并观察调用方变量是否变化。

---

## 2.7 例子七：使用 C++ 封装车灯控制器

**对应学习时间：12:15–12:55，与 RAII 示例共用 40 分钟**

文件名：`light.cpp`

```cpp
#include <cstdint>
#include <cstdio>

class LightController
{
public:
    static constexpr std::uint8_t LOW_BEAM     = 1u << 0;
    static constexpr std::uint8_t HIGH_BEAM    = 1u << 1;
    static constexpr std::uint8_t LEFT_SIGNAL  = 1u << 2;
    static constexpr std::uint8_t RIGHT_SIGNAL = 1u << 3;

    LightController() : reg_(0)
    {
        std::puts("LightController created");
    }

    ~LightController()
    {
        std::puts("LightController destroyed");
    }

    void turn_on(std::uint8_t mask)
    {
        reg_ |= mask;
    }

    void turn_off(std::uint8_t mask)
    {
        reg_ &= static_cast<std::uint8_t>(~mask);
    }

    void toggle(std::uint8_t mask)
    {
        reg_ ^= mask;
    }

    bool is_on(std::uint8_t mask) const
    {
        return (reg_ & mask) != 0u;
    }

    std::uint8_t value() const
    {
        return reg_;
    }

    void show() const
    {
        std::printf("Register = 0x%02X\n",
                    static_cast<unsigned>(reg_));
    }

private:
    std::uint8_t reg_;
};

int main()
{
    std::puts("Program start");

    {
        LightController light;

        light.show();

        light.turn_on(LightController::LOW_BEAM);
        light.show();

        light.turn_on(LightController::LEFT_SIGNAL);
        light.show();

        light.turn_off(LightController::LOW_BEAM);
        light.show();

        light.toggle(LightController::RIGHT_SIGNAL);
        light.show();

        std::printf("Left signal: %s\n",
                    light.is_on(LightController::LEFT_SIGNAL)
                        ? "ON"
                        : "OFF");
    }

    std::puts("Program end");

    return 0;
}
```

### 编译运行

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 light.cpp -o light_cpp
./light_cpp
```

### 预期输出

```text
Program start
LightController created
Register = 0x00
Register = 0x01
Register = 0x05
Register = 0x04
Register = 0x0C
Left signal: ON
LightController destroyed
Program end
```

### 观察一：C 和 C++ 的寄存器结果完全一致

C：

```c
light_on(&light_reg, LEFT_SIGNAL);
```

C++：

```cpp
light.turn_on(LightController::LEFT_SIGNAL);
```

两者底层都在执行位运算。C++ 将寄存器状态保存在对象内部，用成员函数访问它。

### 观察二：构造与析构的执行顺序

```text
Program start
LightController created
...
LightController destroyed
Program end
```

为什么 `destroyed` 在 `Program end` 之前输出？

因为：

```cpp
{
    LightController light;
}
```

这对大括号创建了一个局部作用域。执行到右大括号时，`light` 的生命周期结束。

### 观察三：`private` 的意义

在 `main()` 中的对象作用域内临时添加：

```cpp
light.reg_ = 255;
```

重新编译。

预期编译失败，你会看到类似：

```text
error: 'uint8_t LightController::reg_' is private within this context
```

这说明外部代码不能直接访问私有成员。

删除刚才添加的语句，改用公开的成员函数。

### 三个暂时不需要深究的新语法

| 写法 | 今天的理解 |
|---|---|
| `static constexpr` | 可以通过类名访问的编译期常量 |
| `LightController::LOW_BEAM` | 访问类中定义的常量 |
| `static_cast<unsigned>(reg_)` | 显式地把数据转换成指定类型 |

本例的析构函数用于展示对象生命周期。车灯控制器本身没有持有必须手动释放的系统资源。下面通过真实文件操作理解 RAII。

---

## 2.8 例子八：用一个日志文件理解 RAII

### 场景

如果车灯状态变化，希望将事件写入日志文件：

```text
Low beam ON
Left signal ON
```

先用 C 实现，再用 C++ 实现。

### 2.8.1 C 语言版本

文件名：`log_c.c`

```c
#include <stdio.h>

int main(void)
{
    FILE *fp = fopen("vehicle_c.log", "w");

    if (fp == NULL)
    {
        perror("fopen");
        return 1;
    }

    if (fprintf(fp, "Low beam ON\nLeft signal ON\n") < 0)
    {
        perror("fprintf");
        fclose(fp);
        return 1;
    }

    if (fclose(fp) != 0)
    {
        perror("fclose");
        return 1;
    }

    printf("C log written\n");

    return 0;
}
```

编译运行：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 log_c.c -o log_c
./log_c
cat vehicle_c.log
```

预期输出：

```text
C log written
Low beam ON
Left signal ON
```

观察两个位置：

```c
fopen(...)
fclose(...)
```

程序需要在适当的执行路径中主动关闭文件。

### 2.8.2 C++ 版本

文件名：`log_cpp.cpp`

```cpp
#include <fstream>
#include <iostream>

int main()
{
    {
        std::ofstream log("vehicle_cpp.log");

        if (!log)
        {
            std::cerr << "Failed to open log\n";
            return 1;
        }

        log << "Low beam ON\n";
        log << "Left signal ON\n";
        log.flush();

        if (!log)
        {
            std::cerr << "Failed to write log\n";
            return 1;
        }
    }

    std::cout << "C++ log written\n";

    return 0;
}
```

编译运行：

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 log_cpp.cpp -o log_cpp
./log_cpp
cat vehicle_cpp.log
```

预期输出：

```text
C++ log written
Low beam ON
Left signal ON
```

比较两个文件：

```bash
diff vehicle_c.log vehicle_cpp.log
```

如果内容相同，`diff` 默认没有输出。

### 2.8.3 需要理解的核心区别

C 版本：

```text
调用 fopen 获取文件资源
       ↓
写入数据
       ↓
调用 fclose 关闭文件
```

C++ 版本：

```text
构造 ofstream 对象并打开文件
       ↓
写入数据
       ↓
对象离开作用域，析构时关闭文件
```

这里的 `flush()` 用于主动刷新缓冲区并检查写入状态。RAII 负责资源释放，业务代码仍需要处理可能发生的 I/O 错误。

### 动手实验

在 C++ 版本中，成功写入和检查之后、内层大括号结束之前添加：

```cpp
return 0;
```

重新编译运行并执行：

```bash
cat vehicle_cpp.log
```

观察：

- 最后的 `C++ log written` 不再输出。
- 文件仍然能够正常写入。
- 提前正常返回时，局部对象的析构函数仍然会执行。

---

# ③ 作业

> **独立完成时间为 110 分钟，已包含在今天的 6 小时之内。**
>
> 可以查阅前面的知识和 Linux 命令。尽量先自己写函数，再回看例子。不要直接复制完整车灯程序后只替换变量名。

## 3.1 作业 A：实现汽车车身状态寄存器

**建议用时：45 分钟**

**难度：基础必做**

**语言：C**

**文件名：`homework_a.c`**

### 3.1.1 需求背景

假设你是车身控制软件实习生，需要实现一个简化的车身状态管理模块。

系统用一个 8 位无符号整数保存车辆状态。

| 位编号 | 信号名称 | 0 | 1 |
|---|---|---|---|
| bit0 | DRIVER_DOOR | 主驾驶车门关闭 | 主驾驶车门打开 |
| bit1 | PASSENGER_DOOR | 副驾驶车门关闭 | 副驾驶车门打开 |
| bit2 | SEAT_BELT | 安全带未系 | 安全带已系 |
| bit3 | ENGINE | 发动机停止 | 发动机运行 |
| bit4～7 | RESERVED | 保留 | 保持原值 |

### 3.1.2 一级任务：完成四个函数

建议用时 20 分钟。

请独立实现：

```c
void set_bit(uint8_t *reg, uint8_t bit);
```

功能：将指定位置为 1。

```c
void clear_bit(uint8_t *reg, uint8_t bit);
```

功能：将指定位清零。

```c
void toggle_bit(uint8_t *reg, uint8_t bit);
```

功能：将指定位翻转。

```c
bool get_bit(uint8_t reg, uint8_t bit);
```

功能：返回指定位是否为 1。

注意，这次参数传入的是**位编号**，例如 `2`，需要自己计算掩码。

```text
bit = 2
mask = 0000 0100
```

这与示例中直接传入掩码的方式有所区别。

基础版本约定：

- `bit` 为 0～7。
- `reg` 指针有效且非空。
- 只修改选中的位，其他位保持原样。

### 3.1.3 二级任务：模拟车辆状态变化

建议用时 15 分钟。

在 `main()` 中完成以下操作：

```text
1. 初始寄存器为 0x00。
2. 打开主驾驶车门。
3. 系好安全带。
4. 启动发动机。
5. 关闭主驾驶车门。
6. 翻转副驾驶车门状态。
7. 检查发动机是否运行。
8. 检查主驾驶车门是否打开。
```

每一步均打印寄存器状态。

### 3.1.4 代码骨架

可以从下面开始，自己完成所有 `TODO`：

```c
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define DRIVER_DOOR    0u
#define PASSENGER_DOOR 1u
#define SEAT_BELT      2u
#define ENGINE         3u

void set_bit(uint8_t *reg, uint8_t bit)
{
    /* TODO */
}

void clear_bit(uint8_t *reg, uint8_t bit)
{
    /* TODO */
}

void toggle_bit(uint8_t *reg, uint8_t bit)
{
    /* TODO */
}

bool get_bit(uint8_t reg, uint8_t bit)
{
    /* TODO: replace this placeholder */
    return false;
}

int main(void)
{
    uint8_t body_status = 0;

    /* TODO: perform and print each operation */

    return 0;
}
```

### 3.1.5 编译命令

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 homework_a.c -o homework_a
./homework_a
```

### 3.1.6 验收标准

状态必须按以下顺序变化：

| 操作 | 二进制 | 十六进制 |
|---|---|---|
| 初始状态 | `0000 0000` | `0x00` |
| 主驾驶车门打开 | `0000 0001` | `0x01` |
| 系好安全带 | `0000 0101` | `0x05` |
| 启动发动机 | `0000 1101` | `0x0D` |
| 主驾驶车门关闭 | `0000 1100` | `0x0C` |
| 翻转副驾驶车门 | `0000 1110` | `0x0E` |

最终查询结果：

```text
Engine: ON
Driver door: CLOSED
```

### 3.1.7 三级任务：验证是否误改了其他位

建议用时 10 分钟。

将初始值改为：

```c
uint8_t body_status = 0xA0;
```

重复相同操作。

预期结果：

```text
0xA0
0xA1
0xA5
0xAD
0xAC
0xAE
```

高四位必须始终保持为 `1010`。

如果你的程序输出：

```text
0x00
0x01
...
```

说明程序可能直接覆盖了整个寄存器。

检查是否写出了类似：

```c
*reg = mask;
```

### 3.1.8 提前完成后的挑战

只有完成前面任务且仍有剩余时间才做。

为函数增加参数检查：

- 指针为 `NULL` 时不执行写操作。
- `bit >= 8` 时不执行移位与修改。
- 无效位编号的查询返回 `false`。

增加三个测试：

```c
set_bit(NULL, 2);
set_bit(&body_status, 8);
clear_bit(&body_status, 255);
```

验证程序能够保持原状态并正常退出。

### 作业 A 自查表

- [ ] 四个函数均由自己编写。
- [ ] 正常编译，没有警告。
- [ ] 六个寄存器状态完全正确。
- [ ] 能够正确查询 bit3 和 bit0。
- [ ] 修改低四位时保留高四位。
- [ ] 能够解释为什么修改函数需要指针。

---

## 3.2 作业 B：使用 C++ 封装车身状态控制器，并通过 GDB 找到错误

**建议用时：40 分钟**

**难度：综合必做**

**语言：C++17**

**文件名：`homework_b.cpp`**

### 3.2.1 需求背景

现在你需要将作业 A 中的车身状态操作封装成 C++ 模块。

希望调用方可以这样使用：

```cpp
BodyController body;

body.set_bit(0);
body.set_bit(2);
body.set_bit(3);

body.show();
```

车身状态由对象自己管理，外部通过成员函数修改和查询。

### 3.2.2 一级任务：补全 C++ 类

建议用时 20 分钟。

下面的骨架中包含一个故意设计的逻辑错误。先补全所有 `TODO`，保留已有的 `clear_bit()` 实现，运行后再定位错误。

```cpp
#include <cstdint>
#include <cstdio>

class BodyController
{
public:
    BodyController() : status_(0)
    {
        std::puts("BodyController created");
    }

    ~BodyController()
    {
        std::puts("BodyController destroyed");
    }

    void set_bit(std::uint8_t bit)
    {
        /* TODO */
    }

    void clear_bit(std::uint8_t bit)
    {
        const auto mask =
            static_cast<std::uint8_t>(1u << bit);

        status_ &= mask;
    }

    void toggle_bit(std::uint8_t bit)
    {
        /* TODO */
    }

    bool get_bit(std::uint8_t bit) const
    {
        /* TODO: replace this placeholder */
        return false;
    }

    std::uint8_t value() const
    {
        /* TODO: replace this placeholder */
        return 0;
    }

    void show() const
    {
        std::printf("Status = 0x%02X\n",
                    static_cast<unsigned>(status_));
    }

private:
    std::uint8_t status_;
};

void start_vehicle(BodyController& body)
{
    /* TODO: set bit 3 */
}

int main()
{
    {
        BodyController body;

        body.set_bit(0);
        body.set_bit(2);

        start_vehicle(body);

        body.show();

        body.clear_bit(0);

        body.show();

        body.toggle_bit(1);

        body.show();

        std::printf("Engine: %s\n",
                    body.get_bit(3) ? "ON" : "OFF");
    }

    std::puts("Program finished");

    return 0;
}
```

### 要求

1. `status_` 必须保持 `private`。
2. 构造函数将状态初始化为 0。
3. `set_bit()`、`toggle_bit()` 和 `get_bit()` 功能正确。
4. `value()` 返回当前寄存器的值。
5. `start_vehicle()` 使用引用修改传入的对象。
6. 基础版本只需处理 0～7 的有效位编号。
7. 保留构造和析构时的打印信息。

### 3.2.3 二级任务：使用 GDB 定位错误

建议用时 15 分钟。

编译：

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 homework_b.cpp -o homework_b
./homework_b
```

正确程序应当在关闭主驾驶车门之后得到：

```text
0x0D → 0x0C
```

如果其余函数实现正确，骨架中的错误会导致：

```text
0x0D → 0x01
```

先不要立即修改代码。

启动 GDB：

```bash
gdb -q ./homework_b
```

设置断点：

```gdb
break BodyController::clear_bit
run
```

观察当前值：

```gdb
print/x this->status_
print (unsigned int)bit
```

预期：

```text
status_ = 0x0D
bit = 0
```

单步执行至 `mask` 完成初始化：

```gdb
next
print/x mask
```

预期：

```text
0x01
```

如果当前仍停留在初始化语句，继续使用 `next` 并通过 `list` 判断当前位置。

在执行状态修改语句前后分别观察：

```gdb
print/t this->status_
next
print/t this->status_
```

用纸写出当前错误运算：

```text
  0000 1101
& 0000 0001
-----------
  0000 0001
```

请回答：

1. 为什么 bit2 和 bit3 消失了？
2. 如果只想清除 bit0，应该使用什么样的掩码？
3. 如何修改现有表达式？

退出 GDB，修改源文件，重新编译运行。

### 3.2.4 三级任务：验证对象生命周期

建议用时 5 分钟。

最终正确输出：

```text
BodyController created
Status = 0x0D
Status = 0x0C
Status = 0x0E
Engine: ON
BodyController destroyed
Program finished
```

观察析构函数的输出位置，并回答：

为什么 `BodyController destroyed` 在 `Program finished` 前面？

### 3.2.5 提前完成后的挑战

尝试在 `main()` 中创建两个对象：

```cpp
BodyController car_a;
BodyController car_b;

car_a.set_bit(3);

car_a.show();
car_b.show();
```

预期：

```text
Status = 0x08
Status = 0x00
```

思考为什么两个对象的成员变量相互独立。

### 作业 B 自查表

- [ ] 独立完成全部 `TODO`。
- [ ] 车身状态以私有成员保存。
- [ ] 使用引用参数修改对象。
- [ ] 在 GDB 中观察到 `0x0D` 变成错误的 `0x01`。
- [ ] 找到错误原因并修复。
- [ ] 修复后状态依次为 `0x0D`、`0x0C`、`0x0E`。
- [ ] 能够解释构造函数和析构函数的执行时机。

---

## 3.3 综合验收

**建议用时：10 分钟**

### 3.3.1 脱离编辑器完成编译

打开一个新的终端，进入今日学习目录。

确认文件存在：

```bash
pwd
ls -l
```

独立编译两个作业：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 homework_a.c -o homework_a
```

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 homework_b.cpp -o homework_b
```

运行：

```bash
./homework_a
./homework_b
```

### 3.3.2 保存运行结果

```bash
./homework_a > result_a.txt
./homework_b > result_b.txt
```

查看：

```bash
cat result_a.txt
cat result_b.txt
```

今天额外认识一个 Linux 功能：

```text
>     将标准输出重定向到文件，覆盖原有内容
>>    将标准输出追加到文件末尾
```

### 3.3.3 手算以下结果

先不要运行程序。

```c
uint8_t reg = 0xA5;

reg |= (1u << 1);
reg &= (uint8_t)~(1u << 2);
reg ^= (1u << 0);
```

请填写：

```text
初始值                  0xA5
设置 bit1 后             ______
清除 bit2 后             ______
翻转 bit0 后             ______
```

<details>
<summary>完成后展开核对答案</summary>

```text
初始值：

0xA5 = 1010 0101

设置 bit1：

1010 0101
0000 0010
---------
1010 0111 = 0xA7

清除 bit2：

1010 0111
1111 1011
---------
1010 0011 = 0xA3

翻转 bit0：

1010 0011
0000 0001
---------
1010 0010 = 0xA2
```

最终答案：

```text
0xA7 → 0xA3 → 0xA2
```

</details>

---

## 3.4 今日思考题与实习面试题

**建议用时：10 分钟**

第一次回答时不翻教材，尝试用自己的话说出答案。

### 第一组：C 与内存

#### Q1：指针是什么？指针变量也占用内存吗？

<details>
<summary>参考答案</summary>

指针是可以保存地址值的变量。它可以指向某个对象，通过解引用访问对应对象。

指针变量自身也是一个对象，通常占用内存空间，其大小与具体平台和指针类型有关。

常见 64 位 Linux 环境中的普通对象指针通常占 8 字节，许多 32 位 MCU 上占 4 字节。

</details>

#### Q2：以下代码执行后，`a` 的值是多少？

```c
int a = 10;
int *p = &a;
*p = 30;
```

<details>
<summary>参考答案</summary>

`a` 的值为 30。

`p` 保存 `a` 的地址，`*p` 访问的就是 `a` 本身。

</details>

#### Q3：C 语言中为什么传入指针可以修改函数外部的变量？

<details>
<summary>参考答案</summary>

C 语言采用值传递。传入指针时，函数参数获得地址值的副本。

虽然两个指针变量相互独立，但是它们可以指向同一个对象，因此函数内部通过解引用能够修改调用方的对象。

</details>

#### Q4：为什么嵌入式开发中喜欢使用 `uint8_t` 和 `uint32_t`？

<details>
<summary>参考答案</summary>

因为硬件寄存器、通信数据和存储格式通常对数据位宽有明确要求。

固定宽度整数类型能够更加清晰地表达数据宽度，降低不同平台之间普通整数宽度差异造成的问题。

</details>

### 第二组：位运算与嵌入式基础

#### Q5：如何在不影响其他位的情况下，将一个字节的 bit3 置 1？

<details>
<summary>参考答案</summary>

```c
reg |= (1u << 3);
```

掩码只有 bit3 为 1，按位或后该位变为 1，其他位保持原样。

</details>

#### Q6：如何清除 bit3、翻转 bit3、读取 bit3？

<details>
<summary>参考答案</summary>

```c
reg &= (uint8_t)~(1u << 3);
```

```c
reg ^= (1u << 3);
```

```c
bool state = (reg & (1u << 3)) != 0u;
```

</details>

#### Q7：`&` 和 `&&` 有什么区别？

<details>
<summary>参考答案</summary>

`&` 对两个整数的对应二进制位做按位与运算。

`&&` 对两个表达式做逻辑与判断，并且具有短路求值特性。第一个条件为假时，第二个条件不会执行。

例如：

```c
5 & 2    // 0
5 && 2   // 1
```

</details>

#### Q8：`volatile` 有什么作用？能够保证线程安全吗？

<details>
<summary>参考答案</summary>

`volatile` 用于需要保留相关访问的特殊对象，例如可能由硬件更新的寄存器。

它不能自动保证操作的原子性或线程安全。并发访问还需要根据情况使用原子操作、锁或其他同步机制。

</details>

### 第三组：C++

#### Q9：C++ 引用与指针有什么区别？

<details>
<summary>参考答案</summary>

指针保存地址值，可以重新指向其他对象，也可以为空。

引用是已有对象的别名，必须在初始化时绑定对象，正常使用时不能重新绑定。

两者都需要关注目标对象的生命周期。

</details>

#### Q10：为什么需要将类成员设置为 `private`？

<details>
<summary>参考答案</summary>

限制外部代码直接修改对象内部状态。

通过公开接口控制修改方式，可以集中处理参数检查、状态约束和后续维护。

例如，车身控制器可以只允许调用者修改合法的状态位。

</details>

#### Q11：构造函数、析构函数和 RAII 有什么关系？

<details>
<summary>参考答案</summary>

构造函数负责对象初始化，析构函数在对象生命周期结束时执行。

RAII 将资源的获取与释放绑定到对象生命周期。例如，文件流对象打开文件后，在析构时关闭所管理的文件。

</details>

### 第四组：Linux 工具链

#### Q12：怎样将一个 C 文件编译成可以使用 GDB 调试的程序？

<details>
<summary>参考答案</summary>

```bash
gcc -std=c11 -Wall -Wextra -g -O0 main.c -o main
gdb ./main
```

`-g` 添加调试信息，`-O0` 方便观察源代码与执行过程的对应关系。

</details>

#### Q13：程序运行结果错误时，你会如何使用 GDB 排查？

<details>
<summary>参考答案</summary>

先根据输入和预期结果缩小问题范围，在可疑函数处设置断点。

```gdb
break function_name
run
```

检查参数和状态：

```gdb
print variable
print/x variable
```

单步执行：

```gdb
next
step
```

对比关键语句执行前后的变量变化，必要时使用 `backtrace` 查看调用关系，定位错误后重新编译验证。

</details>

---

## 3.5 今日复盘与学习成果

**建议用时：5 分钟**

在学习目录创建笔记：

```bash
nano notes.md
```

建议按照下面的格式记录。

```markdown
# Day 01 学习复盘

## 今天独立完成的程序

- C 车身状态寄存器
- C++ 车身状态控制器

## 我对指针的理解

用自己的话写 2～3 句话。

## 我已经能够默写的四个位操作

- 置 1：
- 清 0：
- 翻转：
- 读取：

## 今天使用的 Linux 和 GDB 命令

写出至少 5 条，并说明用途。

## 今天遇到的一个 Bug

### 错误现象

### 如何使用 GDB 定位

### 错误原因

### 最终修复方式

## 今天仍然没弄懂的问题

1.
2.
```

### Day 1 自测评分表

这份评分表用于判断哪些知识需要复习。

| 能力 | 分值 | 得分 |
|---|---:|---:|
| 独立使用 Linux 编译运行 C/C++ 程序 | 10 | |
| 能够解释数据类型宽度与 `sizeof` | 5 | |
| 能够解释指针、地址和解引用 | 15 | |
| 能够独立写出四种位操作 | 20 | |
| 独立完成作业 A 并保留其他位 | 15 | |
| 能够解释引用与指针的区别 | 5 | |
| 独立完成 C++ 类封装 | 10 | |
| 能够使用 GDB 定位作业 B 的错误 | 10 | |
| 能够解释构造、析构与 RAII | 5 | |
| 完成学习复盘 | 5 | |
| **合计** | **100** | |

### 如何理解今天的成绩

| 得分 | 建议 |
|---|---|
| 85～100 | 已达到今天的预期，可以进入下一阶段 |
| 70～84 | 基础已建立，明天开始前复习薄弱项 |
| 50～69 | 优先重新独立完成指针和位运算练习 |
| 50 以下 | 缩小复习范围，先把 `memory.c` 和 `light.c` 敲明白 |

## 今天最值得记住的十行代码

如果六小时结束后觉得信息量很大，优先保证自己能看懂以下代码：

```c
uint8_t reg = 0;
uint8_t *p = &reg;

*p |= (1u << 2);
*p &= (uint8_t)~(1u << 2);
*p ^= (1u << 2);

bool state = (*p & (1u << 2)) != 0u;
```

以及 C++ 中：

```cpp
int speed = 60;
int& ref = speed;
ref = 80;
```

能够解释清楚它们，就已经迈出了从基础编程走向嵌入式软件开发的重要一步。

**Day 1 最终成果应该是一份你自己写出来、编译通过、运行正确，并且能够使用 GDB 解释执行过程的程序。**

明天可以沿着这条主线继续学习数组、指针与数组的关系、结构体以及模拟车载数据帧解析。
