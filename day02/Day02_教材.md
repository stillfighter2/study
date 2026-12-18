<!-- 本教材由 GPT 设计、Gemini 审核并适配本机环境（Ubuntu 24.04 / GCC 13.3.0 / Make / ASan+UBSan） -->
> **本地环境与审核提示：**
> - 4 个完整示例已预置在 `/home/jim/maya/work/day02/examples/`（已实测 0 警告编译与 ASan/UBSan 通过）；
> - 作业 A 的接口头文件（`ring_buffer.h`、`frame.h`）和作业 B 的 `buggy.cpp`、`sensor_queue.hpp`、`bug_report.md` 骨架已预置在 `/home/jim/maya/work/day02/homework/`，`.c`/`.cpp` 实现和 `Makefile` 留给你独立完成；
> - 今日复盘模板放在 `/home/jim/maya/work/day02/homework/notes.md`。

# Day 02｜从一串字节到机器人传感器数据

**日期：2026-12-18（星期五）**  
**学习时长：6 小时，含 40 分钟休息**  
**技术栈：C11 / C++17 / Linux / Makefile / ASan / UBSan**  
**工作目录：`/home/jim/maya/work/day02/`**

---

## 今日任务

假设你正在开发一台人形机器人的系统软件。

机器人上的关节编码器、IMU、力矩传感器不断产生数据。底层驱动收到的是一串二进制字节，上层控制程序需要的是有意义的传感器数据。

例如，底层收到：

```text
AA 01 34 12 47
```

控制程序希望得到：

```text
传感器 ID = 1
采样值 = 4660
校验结果 = 正确
```

这中间需要解决几个问题：

- 数据一次没有接收完整怎么办？
- 连续收到多帧数据怎么办？
- 如何避免数组越界？
- 如何处理不同机器的字节序？
- 怎样组织多个源文件？
- 修改代码后，如何通过一个命令完成编译？
- 程序发生非法内存访问时，如何在 Linux 上定位问题？

今天，你将亲手实现这个数据处理过程的基础组件。

```text
传感器产生数据
       │
       ▼
  二进制字节流
       │
       ▼
  Ring Buffer          ← C：数组、指针、结构体
       │
       ▼
    数据帧解析          ← C：位运算、大小端、校验
       │
       ▼
   SensorFrame         ← C：结构体
       │
       ▼
  传感器数据处理        ← C++：array、vector、拷贝
       │
       ▼
  上层机器人应用
```

今天使用模拟数据，不需要真实传感器、开发板或 ROS 2 环境。

后续学习串口、Socket、IPC、线程和 ROS 2 时，可以继续复用这里的设计思想。

---

## 时间安排

以下以 09:00 开始为例，可以整体平移。

| 时间 | 时长 | 学习内容 | 对应章节 |
|---|---:|---|---|
| 09:00—09:35 | 35 分钟 | 数组、指针算术、const | ① 1～2 |
| 09:35—10:05 | 30 分钟 | 结构体、内存对齐、大小端、二进制协议 | ① 3～4 |
| 10:05—10:15 | 10 分钟 | 休息 | |
| 10:15—10:50 | 35 分钟 | 环形缓冲区与多文件工程 | ① 5～6 |
| 10:50—11:20 | 30 分钟 | Makefile、ASan、UBSan | ① 7～8 |
| 11:20—11:30 | 10 分钟 | 休息 | |
| 11:30—12:00 | 30 分钟 | C++ 容器、引用、拷贝与资源管理 | ① 9～10 |
| 12:00—12:45 | 45 分钟 | 动手运行 C、C++ 示例 | ② |
| 12:45—13:05 | 20 分钟 | 休息 | |
| 13:05—14:05 | 60 分钟 | 独立作业 A | ③ A |
| 14:05—14:45 | 40 分钟 | 独立作业 B | ③ B |
| 14:45—15:00 | 15 分钟 | 验收、面试题、复盘 | ③ C～E |
| **合计** | **360 分钟** | **学习 320 分钟，休息 40 分钟** | |

> **今天的学习方法**
>
> 知识部分先理解原理，例子部分必须亲自编译运行。进入作业后，尽量关闭示例代码，根据接口和需求独立实现。
>
> 作业遇到问题时，优先观察编译器和 Sanitizer 的输出。

---

# ① 知识

## 1. 数组与指针

### 1.1 数组在内存中是什么样的？

```c
int data[4] = {10, 20, 30, 40};
```

假设当前平台一个 `int` 占 4 字节，数组首地址为 `0x1000`。

```text
地址         数组元素       内容
0x1000       data[0]       10
0x1004       data[1]       20
0x1008       data[2]       30
0x100C       data[3]       40
```

数组中的元素连续存放。

```c
int *p = data;
```

在这里，数组名转换为指向第一个元素的指针。

下面几种访问方式等价：

```c
data[0]
*(data + 0)
*p
```

同理：

```c
data[2]
*(data + 2)
*(p + 2)
p[2]
```

C 语言的数组下标访问建立在指针算术之上。

### 1.2 指针加一，地址增加多少？

```c
int data[4] = {10, 20, 30, 40};
int *p = data;

p++;
```

执行后，`p` 指向 `data[1]`。

如果 `sizeof(int) == 4`，那么地址增加 4 字节。

| 指针类型 | `p + 1` 跨越的字节数 |
|---|---:|
| `uint8_t *` | 1 |
| `uint16_t *` | 2 |
| `uint32_t *` | 4 |
| `int *` | `sizeof(int)` |
| `SensorFrame *` | `sizeof(SensorFrame)` |

指针算术的单位是其指向的对象。

这也是为什么解析通信数据时，通常喜欢使用：

```c
const uint8_t *data;
```

因为每移动一个元素，就移动一个字节，容易对应协议中的字节位置。

### 1.3 合法边界

```c
int data[4] = {10, 20, 30, 40};
```

```text
data + 0     合法，可解引用
data + 1     合法，可解引用
data + 2     合法，可解引用
data + 3     合法，可解引用
data + 4     合法的尾后指针，不可解引用
data + 5     已经超出允许的指针算术范围
```

因此，下面的循环有问题：

```c
for (size_t i = 0; i <= 4; ++i) {
    printf("%d\n", data[i]);
}
```

正确写法：

```c
for (size_t i = 0; i < 4; ++i) {
    printf("%d\n", data[i]);
}
```

记住半开区间：

```text
[0, length)
```

包含左端点，不包含右端点。

昨天的 `bit < 7` 问题也是边界问题。一个 8 位整数的合法位编号是 `0～7`，因此判断应该是：

```c
bit < 8
```

如果 `bit` 是有符号整数，还需要检查它是否小于零。

### 1.4 数组名和指针变量有什么区别？

观察：

```c
int data[4] = {10, 20, 30, 40};
int *p = data;
```

在常见的 64 位 Linux 环境中：

```c
sizeof(data)    // 通常为 16
sizeof(p)       // 通常为 8
```

`sizeof(data)` 得到整个数组的字节数。

`sizeof(p)` 得到指针变量自身的字节数。

计算数组元素数量的常用写法：

```c
size_t count = sizeof(data) / sizeof(data[0]);
```

结果为：

```text
16 / 4 = 4
```

但是，这个方法不能直接用于已经转换为指针的函数参数。

```c
void process(const int data[])
{
    /* 此处 data 的参数类型实际为 const int * */
}
```

因此，C 语言处理数组时通常显式传递长度。

```c
void process(const int *data, size_t len);
```

调用时：

```c
int values[] = {10, 20, 30, 40};

process(values, sizeof(values) / sizeof(values[0]));
```

### 1.5 再次区分字节数和位数

```c
#include <limits.h>
#include <stdint.h>
```

```c
uint32_t value = 0;
```

```c
sizeof(value)                 // 字节数
sizeof(value) * CHAR_BIT      // 位数
```

在今天的 Linux 环境中：

```text
CHAR_BIT = 8
sizeof(uint32_t) = 4
4 × 8 = 32 位
```

常见错误：

```c
if (bit < sizeof(value)) {
    /* 误把 4 字节当成 4 位 */
}
```

如果 `bit` 是无符号类型，可以写成：

```c
if (bit < sizeof(value) * CHAR_BIT) {
    value |= UINT32_C(1) << bit;
}
```

同时注意：

```c
value << 1;
```

这个表达式本身不会修改 `value`。

要保存结果，需要：

```c
value = value << 1;
```

或者：

```c
value <<= 1;
```

---

## 2. const 指针

在机器人系统中，许多函数只需要读取收到的数据。

例如：

```c
bool parse_frame(const uint8_t *data, size_t len);
```

这里的 `const` 表达了一个重要约定：解析函数通过 `data` 读取数据，不通过它修改原始数据。

### 2.1 三种常见写法

```c
int a = 10;
int b = 20;
```

#### 第一种：指向只读数据的指针

```c
const int *p = &a;
```

```c
p = &b;       // 可以
/* *p = 30; */ // 不可以
```

指针可以换方向，不能通过它修改所指内容。

#### 第二种：指针本身不可修改

```c
int *const p = &a;
```

```c
*p = 30;      // 可以
/* p = &b; */ // 不可以
```

#### 第三种：两者都不可修改

```c
const int *const p = &a;
```

```c
/* *p = 30; */
/* p = &b; */
```

两种操作都不允许。

### 2.2 在工程中怎么选择？

| 函数用途 | 推荐参数 |
|---|---|
| 读取二进制数据 | `const uint8_t *data` |
| 向缓冲区写入数据 | `uint8_t *data` |
| 查询队列状态 | `const RingBuffer *rb` |
| 修改队列状态 | `RingBuffer *rb` |
| 输出解析结果 | `SensorFrame *out` |

例如：

```c
bool frame_parse(const uint8_t *data,
                 size_t len,
                 SensorFrame *out);
```

可以从接口直接判断：

- `data` 是输入；
- `len` 是输入长度；
- `out` 是输出；
- 返回值表示解析成功与否。

### 2.3 空指针检查必须覆盖所有访问

错误示意：

```c
if (out != NULL) {
    out->id = 1;
}

out->value = 100;
```

即使前面判断过，最后一行依然可能解引用空指针。

推荐提前返回：

```c
if (out == NULL) {
    return false;
}

out->id = 1;
out->value = 100;

return true;
```

多个参数也可以一起检查：

```c
if (data == NULL || out == NULL || len != 5) {
    return false;
}
```

检查通过后，再访问 `data[0]` 等内容。

**今天所有涉及外部指针的作业接口，都要考虑空指针行为。**

---

## 3. struct、内存布局与对齐

### 3.1 为什么需要结构体？

假设一个机器人系统需要保存：

```c
uint8_t sensor_id;
uint16_t sensor_value;
uint32_t timestamp;
```

如果同时处理 20 个传感器，单独管理这些变量会变得不方便。

可以将相关数据组合在一起：

```c
typedef struct {
    uint8_t id;
    uint16_t value;
    uint32_t timestamp;
} SensorData;
```

创建对象：

```c
SensorData sensor = {0};

sensor.id = 1;
sensor.value = 4660;
sensor.timestamp = 1000;
```

`= {0}` 可以将成员初始化为零，避免读取未初始化的局部变量。

### 3.2 `.` 和 `->`

对象使用 `.`：

```c
sensor.value = 100;
```

指针使用 `->`：

```c
SensorData *p = &sensor;

p->value = 100;
```

等价于：

```c
(*p).value = 100;
```

注意括号。

`*p.value` 会优先计算成员访问，含义不同。

### 3.3 结构体有多大？

观察这个结构体：

```c
typedef struct {
    uint8_t id;
    uint32_t timestamp;
    uint16_t value;
} SensorA;
```

成员大小之和：

```text
1 + 4 + 2 = 7 字节
```

那么：

```c
sizeof(SensorA)
```

一定等于 7 吗？

在常见的 x86-64 Linux ABI 下，它通常等于 12。

```text
偏移量    内容
0         id
1         padding
2         padding
3         padding
4         timestamp 第 1 字节
5         timestamp 第 2 字节
6         timestamp 第 3 字节
7         timestamp 第 4 字节
8         value 第 1 字节
9         value 第 2 字节
10        padding
11        padding
```

编译器会根据平台的对齐要求插入填充字节。

这样可以让结构体中的成员位于合适的地址边界，并让结构体数组中的下一项继续满足对齐要求。

### 3.4 调整成员顺序

```c
typedef struct {
    uint32_t timestamp;
    uint16_t value;
    uint8_t id;
} SensorB;
```

在同一常见平台上，布局通常为：

```text
偏移量    内容
0～3      timestamp
4～5      value
6         id
7         padding
```

总大小通常为 8 字节。

| 结构体 | 成员有效字节 | 常见实际大小 |
|---|---:|---:|
| `SensorA` | 7 | 12 |
| `SensorB` | 7 | 8 |

如果有 10 万个元素，按照上述布局，调整成员顺序可以节省约 400 KB。

实际大小取决于编译器、平台 ABI 和对齐设置，应该在目标环境中验证。

### 3.5 如何查看结构体布局？

```c
#include <stddef.h>
```

使用：

```c
sizeof(SensorA)
_Alignof(SensorA)
offsetof(SensorA, timestamp)
```

分别得到：

- 结构体总字节数；
- 结构体的对齐要求；
- 成员相对于结构体起始位置的字节偏移。

### 3.6 为什么不能直接把网络数据强转成结构体？

有一种看起来很方便的写法：

```c
const SensorData *sensor = (const SensorData *)buffer;
```

这种写法存在多种风险：

1. 结构体可能存在填充字节。
2. 接收到的数据地址可能不满足结构体的对齐要求。
3. 发送端和接收端可能采用不同的字节序。
4. 实际收到的数据可能不足一个结构体。
5. C 语言的对象访问规则也可能不允许这样读取。

即使某次在自己的电脑上运行成功，也不能据此证明代码可移植。

今天统一采用显式读取字节、组合字段的方式解析通信协议。

---

## 4. 大小端与二进制数据帧

### 4.1 什么是大小端？

假设一个 16 位整数：

```c
uint16_t value = 0x1234;
```

它由两个字节组成：

```text
高字节：0x12
低字节：0x34
```

如果从低地址到高地址依次观察：

| 存储方式 | 低地址 | 高地址 |
|---|---|---|
| 小端 Little Endian | `34` | `12` |
| 大端 Big Endian | `12` | `34` |

常用的 x86-64 Linux 主机采用小端序。

网络协议中也经常使用大端序。实际开发时必须遵循具体协议的定义。

### 4.2 如何解析小端整数？

假设收到：

```text
34 12
```

```c
uint8_t low = 0x34;
uint8_t high = 0x12;
```

希望组合成：

```text
0x1234
```

代码：

```c
uint16_t value =
    (uint16_t)((uint16_t)low | ((uint16_t)high << 8));
```

过程：

```text
low           = 00000000 00110100
high << 8     = 00010010 00000000
按位或结果     = 00010010 00110100
              = 0x1234
              = 4660
```

昨天学习的位移、按位或，在这里承担了真正的通信协议解析工作。

解析大端序时：

```c
uint16_t value =
    (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
```

### 4.3 如何拆分一个整数？

```c
uint16_t value = 0x1234;

uint8_t low = (uint8_t)(value & 0xFFu);
uint8_t high = (uint8_t)(value >> 8);
```

得到：

```text
low  = 0x34
high = 0x12
```

这个过程在发送数据、序列化和构造通信协议时很常见。

### 4.4 今天统一使用的传感器协议

为了集中学习基础知识，今天定义一个固定长度的教学协议。

每帧 **5 字节**。

| 字节偏移 | 字段 | 长度 | 说明 |
|---:|---|---:|---|
| 0 | SOF | 1 | 固定帧头 `0xAA` |
| 1 | ID | 1 | 传感器编号 |
| 2 | VALUE_LOW | 1 | 采样值低 8 位 |
| 3 | VALUE_HIGH | 1 | 采样值高 8 位 |
| 4 | CHECKSUM | 1 | 字段 1～3 的和取低 8 位 |

数据示例：

```text
AA 01 34 12 47
```

逐项解析：

```text
帧头       AA
ID         01
低字节     34
高字节     12
校验       47
```

采样值：

```text
0x1234 = 4660
```

校验值：

```text
0x01 + 0x34 + 0x12 = 0x47
```

C 语言计算：

```c
uint8_t checksum =
    (uint8_t)(data[1] + data[2] + data[3]);
```

转换为 `uint8_t` 后，只保留低 8 位。

再看一个进位的例子：

```text
AA 02 FF 00 01
```

因为：

```text
0x02 + 0xFF + 0x00 = 0x101
```

保留低 8 位后：

```text
0x01
```

### 4.5 解析函数应具备哪些能力？

```c
bool frame_parse(const uint8_t *data,
                 size_t len,
                 SensorFrame *out);
```

建议执行顺序：

```text
检查指针
    ↓
检查长度
    ↓
检查帧头
    ↓
检查校验值
    ↓
组合采样值
    ↓
写入输出结构体
    ↓
返回成功
```

所有检查通过以后再修改 `out`。

这样解析失败时，调用者原来的数据仍然有效。

> 今天的校验算法用于学习，无法检测所有数据损坏。真实项目中还可能使用 CRC、长度字段、序列号和超时机制。

---

## 5. 定长环形缓冲区 Ring Buffer

这是今天最重要的数据结构。

### 5.1 为什么需要 Ring Buffer？

假设传感器每隔一段时间发送一帧数据。

理想情况下：

```text
第一次读取：AA 01 34 12 47
第二次读取：AA 02 FF 00 01
```

但真实的字节流可能表现为：

```text
第一次读取：AA 01
第二次读取：34 12 47 AA 02
第三次读取：FF 00 01
```

第一次读取时，一帧还没有收完整。

第二次读取时，既包含第一帧的剩余数据，也包含第二帧的开头。

需要一个缓冲区保存尚未处理的数据。

### 5.2 普通数组队列的问题

假设队列中有：

```text
[10][20][30][40][  ][  ]
```

弹出 `10` 后，如果每次都把剩余元素向前移动：

```text
[20][30][40][  ][  ][  ]
```

可能需要移动大量数据。

这种出队方式的时间复杂度为：

```text
O(n)
```

在持续接收数据的系统中，我们希望每次入队、出队都只需要少量固定操作。

### 5.3 环形数组

声明：

```c
#define RB_CAPACITY 4

typedef struct {
    uint8_t data[RB_CAPACITY];
    size_t head;
    size_t tail;
    size_t count;
} RingBuffer;
```

今天统一约定：

| 成员 | 含义 |
|---|---|
| `data` | 存储数据 |
| `head` | 下一次读取的位置 |
| `tail` | 下一次写入的位置 |
| `count` | 当前有效数据的数量 |

注意，其他项目中 `head` 和 `tail` 的命名可能相反。以具体接口约定为准。

初始状态：

```text
下标     0    1    2    3
数据    [ ]  [ ]  [ ]  [ ]

head = 0
tail = 0
count = 0
```

写入 `10、20、30`：

```text
下标     0    1    2    3
数据    [10] [20] [30] [ ]

head = 0
tail = 3
count = 3
```

读取两个元素：

```text
返回     10、20

下标     0    1    2    3
数据    [10] [20] [30] [ ]

head = 2
tail = 3
count = 1
```

原来的 `10` 和 `20` 可能仍然存在于数组中，但已经不属于有效数据。

继续写入 `40、50、60`：

```text
下标     0    1    2    3
数据    [50] [60] [30] [40]

head = 2
tail = 2
count = 4
```

实际读取顺序：

```text
30 → 40 → 50 → 60
```

物理数组的位置发生了回绕，逻辑顺序依旧符合 FIFO。

### 5.4 回绕公式

关键代码：

```c
index = (index + 1) % RB_CAPACITY;
```

容量为 4 时：

```text
0 → 1 → 2 → 3 → 0 → 1 → ...
```

特别注意：

```c
(index + 1) % RB_CAPACITY;
```

仅计算表达式并不会更新 `index`。

这与昨天忘记保存左移结果属于同一类问题。

### 5.5 如何判断队列为空或已满？

采用 `count` 方案：

```c
rb->count == 0
```

表示空。

```c
rb->count == RB_CAPACITY
```

表示满。

为什么不能只判断：

```c
rb->head == rb->tail
```

因为在今天的设计中，空队列和满队列都可能满足这个条件。

```text
空队列：head = 0, tail = 0, count = 0
满队列：head = 0, tail = 0, count = 4
```

另外一种常见设计会保留一个空槽位，用它区分满和空。

今天使用 `count`，使所有数组位置都可以存放有效数据。

### 5.6 入队、出队的基本逻辑

入队：

```text
检查 rb 是否有效
检查队列是否已满
在 tail 位置写入数据
更新 tail
增加 count
返回成功
```

出队：

```text
检查 rb 和 out 是否有效
检查队列是否为空
读取 head 位置的数据
更新 head
减少 count
返回成功
```

### 5.7 必须始终成立的条件

这些条件称为不变量。

```text
0 <= head < RB_CAPACITY
0 <= tail < RB_CAPACITY
0 <= count <= RB_CAPACITY
```

每次执行完入队、出队后，这些关系都应该成立。

如果出现：

```text
head = 4
RB_CAPACITY = 4
```

就意味着下一次访问可能越界。

### 5.8 缓冲区满了怎么办？

真实项目存在不同策略。

| 策略 | 适用情况 |
|---|---|
| 拒绝新数据 | 已经缓存的数据不能被覆盖 |
| 覆盖最旧数据 | 更关心最新状态 |
| 等待可用空间 | 允许生产者阻塞 |
| 记录丢包并报警 | 需要监控通信可靠性 |

今天统一采用：

```text
队列已满 → 返回 false → 保持原有数据不变
```

### 5.9 和机器人实时系统的关系

定长环形缓冲区具有几个适合嵌入式开发的特点：

- 初始化后无需动态扩容；
- 内存占用可以提前确定；
- 单个元素入队、出队时间复杂度为 `O(1)`；
- 避免反复搬移所有元素。

但今天实现的是**单线程版本**。

如果一个线程负责接收数据，另一个线程负责处理数据，直接同时使用这个结构体可能发生数据竞争。

后续学习线程、互斥锁、原子变量和 SPSC 队列时，再解决这个问题。

---

## 6. C 多文件工程

### 6.1 为什么要拆分 `.h` 和 `.c`？

如果所有功能都写在 `main.c` 中：

```text
main.c
├── 数据结构
├── 队列函数
├── 校验函数
├── 解析函数
├── 测试代码
└── main
```

随着项目扩大，代码会变得难以维护。

更常见的组织方式：

```text
project/
├── main.c
├── ring_buffer.h
├── ring_buffer.c
├── frame.h
├── frame.c
└── Makefile
```

每个文件负责不同内容。

| 文件 | 职责 |
|---|---|
| `ring_buffer.h` | 队列类型、常量、公开函数声明 |
| `ring_buffer.c` | 队列函数实现 |
| `frame.h` | 数据帧类型、协议常量、公开接口 |
| `frame.c` | 校验和解析实现 |
| `main.c` | 调用各模块、执行测试 |
| `Makefile` | 描述编译和链接规则 |

### 6.2 声明与定义

头文件中的函数声明：

```c
bool rb_push(RingBuffer *rb, uint8_t value);
```

告诉编译器这个函数的名称、返回值和参数类型。

源文件中的函数定义：

```c
bool rb_push(RingBuffer *rb, uint8_t value)
{
    /* 具体实现 */
}
```

提供实际执行的代码。

### 6.3 头文件保护

```c
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* 类型与函数声明 */

#endif
```

这样可以防止同一个头文件在同一个翻译单元中被重复展开。

建议头文件自己包含它依赖的标准头文件。

例如，公开接口使用了 `size_t`，就应该在相应头文件中包含：

```c
#include <stddef.h>
```

### 6.4 编译和链接

一个 C 多文件项目可以分两步构建。

第一步，将源文件编译为目标文件：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 -c main.c -o main.o
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 -c ring_buffer.c -o ring_buffer.o
```

第二步，将目标文件链接成可执行程序：

```bash
gcc main.o ring_buffer.o -o app
```

过程：

```text
main.c          → main.o          ┐
                                 ├── 链接 → app
ring_buffer.c   → ring_buffer.o   ┘
```

这里的 `-c` 表示只编译，不进行最终链接。

### 6.5 如何理解常见错误？

| 报错信息 | 优先排查 |
|---|---|
| `unknown type name` | 类型声明、头文件 |
| `implicit declaration of function` | 是否包含函数声明 |
| `undefined reference to ...` | 函数是否实现、对应目标文件是否参与链接 |
| `multiple definition of ...` | 是否重复定义函数或全局变量 |
| `No such file or directory` | 文件路径和头文件位置 |

不要通过下面的写法解决链接问题：

```c
#include "ring_buffer.c"
```

通常应包含 `.h` 文件，并让 `.c` 文件独立参与编译、链接。

---

## 7. Linux 工具链：Makefile

### 7.1 为什么学习 Makefile？

如果项目只有一个文件：

```bash
gcc main.c -o app
```

还比较简单。

当工程包含十几个模块，每次手动输入编译命令就非常容易遗漏文件或参数。

Makefile 可以将构建流程保存下来。

以后只需要：

```bash
make
```

清理构建结果：

```bash
make clean
```

### 7.2 一条规则的结构

```makefile
目标: 依赖文件
	执行命令
```

例如：

```makefile
app: main.o ring_buffer.o
	gcc main.o ring_buffer.o -o app
```

含义：

- 想生成 `app`；
- 需要 `main.o` 和 `ring_buffer.o`；
- 使用下面的命令完成链接。

**命令前必须使用真正的 Tab 制表符。**

如果用空格代替 Tab，GNU Make 可能报错：

```text
missing separator
```

### 7.3 变量

```makefile
CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -g -O0
TARGET := app
OBJS := main.o ring_buffer.o
```

使用：

```makefile
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)
```

这样修改编译选项时，只需要修改变量定义。

### 7.4 自动变量

Makefile 中最常用的三个自动变量：

| 变量 | 含义 |
|---|---|
| `$@` | 当前目标文件 |
| `$<` | 第一个依赖文件 |
| `$^` | 全部依赖文件，去除重复项 |

例如：

```makefile
main.o: main.c ring_buffer.h
	$(CC) $(CFLAGS) -c $< -o $@
```

等价于：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 -c main.c -o main.o
```

链接阶段：

```makefile
app: main.o ring_buffer.o
	$(CC) $^ -o $@
```

### 7.5 模式规则

```makefile
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
```

可以用于：

```text
main.c         → main.o
ring_buffer.c  → ring_buffer.o
frame.c        → frame.o
```

但仅有这条规则无法准确描述头文件变化。

今天的示例会手动写出头文件依赖，方便理解。

后续可学习 `-MMD -MP` 自动生成依赖关系。

### 7.6 clean 和伪目标

```makefile
.PHONY: all clean

all: app

clean:
	rm -f main.o ring_buffer.o app
```

`.PHONY` 表示这些目标代表操作。

即使目录里碰巧存在一个名为 `clean` 的文件，执行 `make clean` 时也会运行相应命令。

### 7.7 make 为什么能加快编译？

Make 会检查目标文件及其依赖文件的时间戳。

例如：

```text
main.c         没有变化
ring_buffer.c  已经修改
```

依赖关系正确时，重新执行 `make` 通常只需要：

```text
重新编译 ring_buffer.c
重新链接 app
```

如果修改了两个源文件共同依赖的头文件，则两个源文件都应该重新编译。

练习时观察终端打印了哪些编译命令，这有助于理解增量构建。

---

## 8. Linux 内存调试：ASan 与 UBSan

今天不依赖 GDB。

先学会通过编译器提供的 Sanitizer 检查内存和未定义行为问题。

### 8.1 什么是未定义行为？

下面的 C 代码存在越界访问：

```c
int data[4] = {0};

data[4] = 100;
```

合法下标只有：

```text
0、1、2、3
```

错误代码可能：

- 立即崩溃；
- 修改其他变量；
- 看起来正常运行；
- 在不同编译优化级别下表现不同。

C/C++ 标准不保证越界访问会得到什么结果。

程序没有崩溃，也无法证明程序正确。

### 8.2 AddressSanitizer

AddressSanitizer，简称 ASan。

常用于检测：

- 栈上数组越界；
- 堆内存越界；
- 全局数组越界；
- 释放后使用；
- 重复释放；
- 部分对象生命周期错误。

启用参数：

```bash
-fsanitize=address
```

### 8.3 UndefinedBehaviorSanitizer

UndefinedBehaviorSanitizer，简称 UBSan。

可以检测多种未定义行为，例如：

- 某些数组越界；
- 有符号整数溢出；
- 非法移位；
- 整数除零；
- 不满足对齐要求的访问。

启用参数：

```bash
-fsanitize=undefined
```

### 8.4 今天统一使用的调试参数

C：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address,undefined \
    -fno-omit-frame-pointer \
    main.c -o app
```

C++：

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address,undefined \
    -fno-omit-frame-pointer \
    main.cpp -o app
```

参数含义：

| 参数 | 作用 |
|---|---|
| `-Wall -Wextra -Wpedantic` | 开启常用编译警告 |
| `-g` | 生成调试信息 |
| `-O0` | 关闭常规优化，便于学习调试 |
| `-fsanitize=address,undefined` | 开启 ASan 和 UBSan |
| `-fno-omit-frame-pointer` | 有助于保留调用栈信息 |

多文件项目中，编译阶段和最终链接阶段都需要正确使用 Sanitizer 参数。

### 8.5 如何阅读 ASan 报告？

可能看到类似内容：

```text
ERROR: AddressSanitizer: stack-buffer-overflow
WRITE of size 1 at 0x...
    #0 ... in main .../main.c:12
```

重点看四件事：

| 报告内容 | 含义 |
|---|---|
| `stack-buffer-overflow` | 栈内存越界 |
| `WRITE` | 发生了非法写入 |
| `size 1` | 尝试写入 1 字节 |
| `main.c:12` | 出错源文件和行号 |

另一种常见报告：

```text
ERROR: AddressSanitizer: heap-buffer-overflow
READ of size 4
```

表示读取了超出堆对象边界的 4 字节数据。

正确的排查顺序：

1. 确认是读取错误还是写入错误。
2. 找到报告中自己的源文件和行号。
3. 检查数组容量、下标和循环条件。
4. 检查指针所指对象是否仍然有效。
5. 修改代码。
6. 使用相同输入重新运行。
7. 增加边界测试，防止再次出现。

### 8.6 Sanitizer 的能力边界

Sanitizer 并不能检测所有错误。

例如：

```c
rb->head = (rb->head + 2) % RB_CAPACITY;
```

这里可能把队列中的某个元素跳过去。

所有数组访问仍可能位于合法范围，因此 ASan 不一定报告任何错误。

同样，ASan 和 UBSan 不能可靠地发现所有未初始化变量读取。

所以今天的验收需要同时满足：

```text
编译无警告
功能测试通过
边界测试通过
Sanitizer 无异常报告
```

---

## 9. C++：std::array 与 std::vector

昨天已经学习了 C++ 的引用、类和 RAII。

今天继续学习如何使用标准库管理一组数据。

### 9.1 C 风格数组

```cpp
int data[4] = {10, 20, 30, 40};
```

特点：

- 容量固定；
- 内存连续；
- 作为函数参数时容易丢失数组长度信息；
- 不支持直接进行整个数组的赋值。

### 9.2 std::array

```cpp
#include <array>
#include <cstdint>

std::array<std::uint8_t, 5> frame{
    0xAA, 0x01, 0x34, 0x12, 0x47
};
```

访问：

```cpp
frame[0];
frame.size();
frame.data();
```

分别表示：

- 第一个元素；
- 数组元素数量；
- 指向底层连续数据的指针。

`std::array` 很适合表示长度确定的通信帧。

```cpp
std::array<std::uint8_t, 5> copy = frame;
```

对于这里的字节数组，`copy` 拥有独立的数据。

修改：

```cpp
copy[0] = 0x55;
```

不会改变 `frame[0]`。

### 9.3 `operator[]` 和 `at()`

```cpp
frame[5];
```

对于长度为 5 的数组，这属于越界访问。

```cpp
frame.at(5);
```

会执行边界检查，并抛出 `std::out_of_range` 异常。

| 操作 | 是否保证检查下标 |
|---|---|
| `frame[i]` | 否 |
| `frame.at(i)` | 是 |

在学习和调试过程中，`at()` 有助于定位下标问题。

实际实时控制代码中，还需要根据异常处理策略和时延要求选择访问方式。

### 9.4 std::vector

```cpp
#include <vector>

std::vector<int> values;

values.push_back(10);
values.push_back(20);
values.push_back(30);
```

此时：

```cpp
values.size()
```

等于 3。

`std::vector` 可以动态改变元素数量，元素连续存储，容器负责管理底层内存。

常用操作：

| 操作 | 含义 |
|---|---|
| `push_back(x)` | 末尾添加元素 |
| `pop_back()` | 删除最后一个元素，要求非空 |
| `size()` | 当前有效元素数量 |
| `capacity()` | 当前能够容纳的元素数量 |
| `empty()` | 是否为空 |
| `reserve(n)` | 提前准备至少 n 个元素的容量 |
| `resize(n)` | 调整有效元素数量 |
| `clear()` | 清空有效元素 |
| `data()` | 获取底层数据指针 |

### 9.5 `reserve()` 和 `resize()` 的区别

这是 C++ 新手非常容易踩的坑。

```cpp
std::vector<int> values;

values.reserve(10);
```

此时：

```text
size = 0
capacity >= 10
```

下面的代码仍然错误：

```cpp
values[0] = 100;
```

因为当前没有任何有效元素。

正确方式一：

```cpp
values.push_back(100);
```

正确方式二：

```cpp
values.resize(10);
values[0] = 100;
```

对比：

```text
reserve(10)

有效元素：[]
预留空间：[ ][ ][ ][ ][ ][ ][ ][ ][ ][ ]

resize(10)

有效元素：[0][0][0][0][0][0][0][0][0][0]
```

还要注意，访问 `size()` 之外但仍位于已分配容量中的位置，普通 ASan 配置未必能够发现。

所以必须理解容器接口的语义。

### 9.6 vector 扩容与指针失效

```cpp
std::vector<int> values{10, 20};

const int *p = values.data();

values.push_back(30);
```

如果 `push_back()` 导致重新分配内存，原来的 `p` 就会失效。

此时继续解引用旧指针可能触发释放后使用错误。

这也是为什么在嵌入式实时路径中，需要关注动态分配和扩容行为。

### 9.7 如何选择容器？

| 场景 | 推荐方案 |
|---|---|
| 固定 5 字节通信帧 | `std::array<std::uint8_t, 5>` |
| 固定 6 个关节的位置 | `std::array<double, 6>` |
| 离线读取数量未知的采样数据 | `std::vector<SensorFrame>` |
| 固定容量实时接收队列 | 环形缓冲区 |
| 初始化时知道数据规模 | 根据需求预分配 `vector` 或使用固定数组 |

---

## 10. const 引用、拷贝构造与资源管理

### 10.1 按值传参

```cpp
void print_values(std::vector<int> values);
```

当调用者传入一个普通左值 `vector` 时，函数参数会复制这个容器。

如果容器有 100 万个元素，就可能产生明显的复制和分配开销。

### 10.2 const 引用传参

```cpp
void print_values(const std::vector<int>& values);
```

这里直接引用原对象，并限制函数通过该引用修改对象。

常见选择：

| 场景 | 参数形式 |
|---|---|
| 小型整数、编号 | `int value` |
| 只读大型对象 | `const T& value` |
| 需要修改调用者对象 | `T& value` |
| 允许没有对象 | 根据接口约定使用指针 |

例如：

```cpp
void process_frame(const SensorFrame& frame);
```

### 10.3 范围 for 中的复制

```cpp
for (auto frame : frames) {
    /* 每次复制一个 frame */
}
```

只需要读取时：

```cpp
for (const auto& frame : frames) {
    /* 直接读取当前元素 */
}
```

需要修改时：

```cpp
for (auto& frame : frames) {
    frame.value = 0;
}
```

### 10.4 什么是拷贝构造？

```cpp
SensorFrame a{1, 100};
SensorFrame b = a;
```

第二行使用已有对象初始化新对象，属于拷贝构造的使用场景。

另一个写法：

```cpp
SensorFrame b(a);
```

而下面属于拷贝赋值：

```cpp
SensorFrame a{1, 100};
SensorFrame b{};

b = a;
```

区别在于目标对象是否已经存在。

### 10.5 浅拷贝的风险

假设存在一个管理裸指针的类：

```cpp
struct RawBuffer {
    int* data;
};
```

```cpp
int value = 100;

RawBuffer a{&value};
RawBuffer b = a;
```

复制后的结果：

```text
a.data ──────┐
             ├──→ 同一个 int 对象
b.data ──────┘
```

修改：

```cpp
*b.data = 200;
```

通过 `a.data` 读到的值也变成 200。

这是指针成员的浅拷贝。

如果两个对象都认为自己拥有同一块动态内存，并且都尝试释放它，就可能发生重复释放。

### 10.6 使用标准容器管理资源

```cpp
struct SafeBuffer {
    std::vector<int> data;
};
```

```cpp
SafeBuffer a{{10, 20, 30}};
SafeBuffer b = a;

b.data[0] = 999;
```

结果：

```text
a.data = [10, 20, 30]
b.data = [999, 20, 30]
```

`std::vector<int>` 的复制会获得独立的元素存储。

而如果元素本身是裸指针，例如 `std::vector<int*>`，复制容器后，各指针依然可能指向相同对象。

所以需要明确区分：

```text
容器本身拥有的存储
容器元素指向的外部资源
```

### 10.7 Rule of Zero：零法则

如果一个类的资源由标准容器或合适的 RAII 成员管理，通常可以让编译器生成默认的复制、移动和析构操作。

例如：

```cpp
class SensorHistory {
private:
    std::vector<int> values_;
};
```

今天不要求自己实现：

```cpp
new
delete
拷贝构造函数
拷贝赋值运算符
析构函数
```

先理解什么时候需要考虑它们，以及标准容器帮我们解决了什么问题。

---

# ② 例子

## 0. 准备工作目录

打开 Linux 终端。

```bash
mkdir -p /home/jim/maya/work/day02/examples/01_memory
mkdir -p /home/jim/maya/work/day02/examples/02_ring
mkdir -p /home/jim/maya/work/day02/examples/03_frame
mkdir -p /home/jim/maya/work/day02/examples/04_cpp
mkdir -p /home/jim/maya/work/day02/homework/A
mkdir -p /home/jim/maya/work/day02/homework/B

cd /home/jim/maya/work/day02/
```

检查环境：

```bash
pwd
gcc --version
g++ --version
make --version
```

目录结构：

```text
/home/jim/maya/work/day02/
├── examples/
│   ├── 01_memory/
│   ├── 02_ring/
│   ├── 03_frame/
│   └── 04_cpp/
└── homework/
    ├── A/
    └── B/
```

下面所有示例都给出完整代码。

---

## 例 1：亲眼观察数组、指针和结构体内存布局

**建议时间：8 分钟**

文件：

```text
/home/jim/maya/work/day02/examples/01_memory/main.c
```

```c
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t id;
    uint32_t timestamp;
    uint16_t value;
} SensorA;

typedef struct {
    uint32_t timestamp;
    uint16_t value;
    uint8_t id;
} SensorB;

static void print_array(const int *data, size_t len)
{
    if (data == NULL) {
        return;
    }

    for (size_t i = 0; i < len; ++i) {
        printf("data[%zu] = %d\n", i, *(data + i));
    }
}

int main(void)
{
    int data[] = {10, 20, 30, 40};
    const int *p = data;

    const size_t count = sizeof(data) / sizeof(data[0]);

    printf("sizeof(data) = %zu\n", sizeof(data));
    printf("sizeof(p) = %zu\n", sizeof(p));
    printf("element count = %zu\n", count);
    printf("uint32_t bits = %zu\n",
           sizeof(uint32_t) * CHAR_BIT);

    print_array(data, count);

    printf("SensorA size = %zu, alignment = %zu\n",
           sizeof(SensorA), _Alignof(SensorA));

    printf("SensorA offsets: id=%zu timestamp=%zu value=%zu\n",
           offsetof(SensorA, id),
           offsetof(SensorA, timestamp),
           offsetof(SensorA, value));

    printf("SensorB size = %zu, alignment = %zu\n",
           sizeof(SensorB), _Alignof(SensorB));

    printf("SensorB offsets: timestamp=%zu value=%zu id=%zu\n",
           offsetof(SensorB, timestamp),
           offsetof(SensorB, value),
           offsetof(SensorB, id));

    uint16_t number = 0x1234;
    const unsigned char *bytes =
        (const unsigned char *)&number;

    printf("memory bytes: %02X %02X\n",
           (unsigned int)bytes[0],
           (unsigned int)bytes[1]);

    if (bytes[0] == 0x34) {
        puts("little endian");
    } else {
        puts("big endian");
    }

    return 0;
}
```

这里通过 `unsigned char` 观察对象的字节表示，这是 C 语言允许的访问方式。

### 编译运行

```bash
cd /home/jim/maya/work/day02/examples/01_memory/

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    main.c -o memory_demo

./memory_demo
```

### 预期输出

常见 x86-64 Linux 环境：

```text
sizeof(data) = 16
sizeof(p) = 8
element count = 4
uint32_t bits = 32
data[0] = 10
data[1] = 20
data[2] = 30
data[3] = 40
SensorA size = 12, alignment = 4
SensorA offsets: id=0 timestamp=4 value=8
SensorB size = 8, alignment = 4
SensorB offsets: timestamp=0 value=4 id=6
memory bytes: 34 12
little endian
```

### 动手修改

1. 把 `int data[]` 改成 `int data[] = {11, 22, 33};`。
2. 观察 `sizeof(data)` 和元素数量。
3. 将 `SensorA` 的成员顺序改成与 `SensorB` 一样。
4. 将 `0x1234` 改成 `0xABCD`，预测内存字节顺序后再运行。

必须能解释：

```text
为什么数组大小会变化，指针大小却没有变化？
```

---

## 例 2：用 C 实现定长环形缓冲区，并使用 Makefile 构建

**建议时间：15 分钟**

目录：

```text
/home/jim/maya/work/day02/examples/02_ring/
├── ring_buffer.h
├── ring_buffer.c
├── main.c
└── Makefile
```

### 文件 1：`ring_buffer.h`

```c
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RB_CAPACITY 4u

typedef struct {
    uint8_t data[RB_CAPACITY];
    size_t head;
    size_t tail;
    size_t count;
} RingBuffer;

void rb_init(RingBuffer *rb);

bool rb_push(RingBuffer *rb, uint8_t value);

bool rb_pop(RingBuffer *rb, uint8_t *out);

size_t rb_size(const RingBuffer *rb);

#endif
```

### 文件 2：`ring_buffer.c`

```c
#include "ring_buffer.h"

void rb_init(RingBuffer *rb)
{
    if (rb == NULL) {
        return;
    }

    *rb = (RingBuffer){0};
}

bool rb_push(RingBuffer *rb, uint8_t value)
{
    if (rb == NULL || rb->count >= RB_CAPACITY) {
        return false;
    }

    rb->data[rb->tail] = value;

    rb->tail = (rb->tail + 1u) % RB_CAPACITY;
    rb->count++;

    return true;
}

bool rb_pop(RingBuffer *rb, uint8_t *out)
{
    if (rb == NULL || out == NULL || rb->count == 0u) {
        return false;
    }

    *out = rb->data[rb->head];

    rb->head = (rb->head + 1u) % RB_CAPACITY;
    rb->count--;

    return true;
}

size_t rb_size(const RingBuffer *rb)
{
    if (rb == NULL) {
        return 0u;
    }

    return rb->count;
}
```

注意初始化语句：

```c
*rb = (RingBuffer){0};
```

这里创建了一个零初始化的 `RingBuffer`，然后整体赋给 `*rb`。

### 文件 3：`main.c`

```c
#include "ring_buffer.h"

#include <stdio.h>

static void show_state(const RingBuffer *rb)
{
    if (rb == NULL) {
        return;
    }

    printf("head=%zu tail=%zu count=%zu\n",
           rb->head, rb->tail, rb_size(rb));
}

int main(void)
{
    RingBuffer rb = {0};
    uint8_t value = 0;

    rb_init(&rb);

    puts("initial:");
    show_state(&rb);

    for (unsigned int i = 1; i <= 4; ++i) {
        if (!rb_push(&rb, (uint8_t)(i * 10u))) {
            return 1;
        }
    }

    puts("after push 10 20 30 40:");
    show_state(&rb);

    if (!rb_push(&rb, 99)) {
        puts("push 99: full");
    }

    for (size_t i = 0; i < 2u; ++i) {
        if (!rb_pop(&rb, &value)) {
            return 1;
        }

        printf("pop %u\n", (unsigned int)value);
    }

    if (!rb_push(&rb, 50) || !rb_push(&rb, 60)) {
        return 1;
    }

    puts("after push 50 60:");
    show_state(&rb);

    while (rb_pop(&rb, &value)) {
        printf("pop %u\n", (unsigned int)value);
    }

    puts("final:");
    show_state(&rb);

    if (!rb_pop(&rb, &value)) {
        puts("pop: empty");
    }

    return 0;
}
```

### 文件 4：`Makefile`

下面命令行开头是 Tab。

```makefile
CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -g -O0
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer

TARGET := ring_demo
OBJS := main.o ring_buffer.o

.PHONY: all clean sanitize

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $^ -o $@

main.o: main.c ring_buffer.h
	$(CC) $(CFLAGS) -c $< -o $@

ring_buffer.o: ring_buffer.c ring_buffer.h
	$(CC) $(CFLAGS) -c $< -o $@

sanitize: main.c ring_buffer.c ring_buffer.h
	$(CC) $(CFLAGS) $(SANFLAGS) main.c ring_buffer.c -o ring_san

clean:
	rm -f $(OBJS) $(TARGET) ring_san
```

这里使用单独的 `ring_san` 保存带 Sanitizer 的程序，避免与普通构建的目标文件混用。

### 编译运行

```bash
cd /home/jim/maya/work/day02/examples/02_ring/

make clean
make
./ring_demo
```

### 预期输出

```text
initial:
head=0 tail=0 count=0
after push 10 20 30 40:
head=0 tail=0 count=4
push 99: full
pop 10
pop 20
after push 50 60:
head=2 tail=2 count=4
pop 30
pop 40
pop 50
pop 60
final:
head=2 tail=2 count=0
pop: empty
```

### 使用 Sanitizer

```bash
make sanitize
./ring_san
```

预期功能输出一致，并且没有 ASan 或 UBSan 错误。

### 观察增量编译

```bash
make
```

没有修改文件时，通常提示：

```text
make: Nothing to be done for 'all'.
```

接着：

```bash
touch ring_buffer.c
make
```

观察哪些文件被重新编译。

再执行：

```bash
touch ring_buffer.h
make
```

思考为什么两个 `.c` 文件都需要重新编译。

### 可选实验：复现回绕错误

先备份示例源文件：

```bash
cp ring_buffer.c ring_buffer.c.bak
```

临时将：

```c
rb->tail = (rb->tail + 1u) % RB_CAPACITY;
```

改成：

```c
rb->tail++;
```

重新运行：

```bash
make sanitize
./ring_san
```

观察错误报告和队列状态。

这里的数组属于结构体的一部分，越界后可能访问相邻成员。UBSan 有机会通过数组下标检查报告错误，ASan 未必能检测结构体内部的越界。

实验结束后恢复：

```bash
mv ring_buffer.c.bak ring_buffer.c
make clean
make sanitize
./ring_san
```

---

## 例 3：解析机器人传感器二进制数据帧

**建议时间：10 分钟**

文件：

```text
/home/jim/maya/work/day02/examples/03_frame/main.c
```

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define FRAME_SIZE 5u
#define FRAME_SOF 0xAAu

typedef struct {
    uint8_t id;
    uint16_t value;
} SensorFrame;

static bool frame_parse(const uint8_t *data,
                        size_t len,
                        SensorFrame *out)
{
    if (data == NULL || out == NULL || len != FRAME_SIZE) {
        return false;
    }

    if (data[0] != FRAME_SOF) {
        return false;
    }

    const uint8_t checksum =
        (uint8_t)(data[1] + data[2] + data[3]);

    if (checksum != data[4]) {
        return false;
    }

    const uint16_t value =
        (uint16_t)((uint16_t)data[2]
                   | ((uint16_t)data[3] << 8));

    out->id = data[1];
    out->value = value;

    return true;
}

static void test_frame(const char *name,
                       const uint8_t *data,
                       size_t len)
{
    SensorFrame frame = {0};

    if (frame_parse(data, len, &frame)) {
        printf("%s: OK id=%u value=%u\n",
               name,
               (unsigned int)frame.id,
               (unsigned int)frame.value);
    } else {
        printf("%s: INVALID\n", name);
    }
}

int main(void)
{
    const uint8_t valid[] = {
        0xAA, 0x01, 0x34, 0x12, 0x47
    };

    const uint8_t wrapped_checksum[] = {
        0xAA, 0x02, 0xFF, 0x00, 0x01
    };

    const uint8_t bad_header[] = {
        0x55, 0x01, 0x34, 0x12, 0x47
    };

    const uint8_t bad_checksum[] = {
        0xAA, 0x01, 0x34, 0x12, 0x00
    };

    test_frame("valid", valid, sizeof(valid));

    test_frame("wrapped checksum",
               wrapped_checksum,
               sizeof(wrapped_checksum));

    test_frame("bad header", bad_header, sizeof(bad_header));

    test_frame("bad checksum",
               bad_checksum,
               sizeof(bad_checksum));

    test_frame("short frame", valid, 3u);
    test_frame("null input", NULL, FRAME_SIZE);

    return 0;
}
```

### 编译运行

```bash
cd /home/jim/maya/work/day02/examples/03_frame/

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address,undefined \
    -fno-omit-frame-pointer \
    main.c -o frame_demo

./frame_demo
```

### 预期输出

```text
valid: OK id=1 value=4660
wrapped checksum: OK id=2 value=255
bad header: INVALID
bad checksum: INVALID
short frame: INVALID
null input: INVALID
```

### 动手练习

自己再构造两帧：

```text
ID = 3，value = 0
ID = 4，value = 65535
```

先在纸上写出完整的十六进制字节，再加入程序验证。

参考结果：

```text
AA 03 00 00 03
AA 04 FF FF 02
```

第二帧校验过程：

```text
0x04 + 0xFF + 0xFF = 0x202
```

保留低 8 位得到：

```text
0x02
```

---

## 例 4：用 C++ 封装传感器数据处理器

**建议时间：12 分钟**

本例实现一个传感器历史记录处理器。

它具有以下功能：

- 使用 `std::array` 表示定长数据帧；
- 使用 `const` 引用读取数据；
- 验证协议并解析数据；
- 使用 `std::vector` 保存解析后的记录；
- 设置最大记录数量；
- 验证复制后两个处理器的数据相互独立。

文件：

```text
/home/jim/maya/work/day02/examples/04_cpp/main.cpp
```

```cpp
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

using RawFrame = std::array<std::uint8_t, 5>;

struct SensorFrame {
    std::uint8_t id{};
    std::uint16_t value{};
};

class SensorHistory {
public:
    explicit SensorHistory(std::size_t limit)
        : limit_(limit)
    {
        frames_.reserve(limit_);
    }

    bool add(const RawFrame& raw)
    {
        if (frames_.size() >= limit_) {
            return false;
        }

        if (raw[0] != 0xAAu) {
            return false;
        }

        const auto checksum =
            static_cast<std::uint8_t>(
                raw[1] + raw[2] + raw[3]);

        if (checksum != raw[4]) {
            return false;
        }

        const auto value =
            static_cast<std::uint16_t>(
                static_cast<std::uint16_t>(raw[2])
                | (static_cast<std::uint16_t>(raw[3]) << 8));

        frames_.push_back(SensorFrame{raw[1], value});

        return true;
    }

    std::size_t size() const
    {
        return frames_.size();
    }

    bool update_first(std::uint16_t value)
    {
        if (frames_.empty()) {
            return false;
        }

        frames_.front().value = value;
        return true;
    }

    void print() const
    {
        for (const auto& frame : frames_) {
            std::cout
                << "id=" << static_cast<unsigned int>(frame.id)
                << " value=" << frame.value
                << '\n';
        }
    }

private:
    std::size_t limit_;
    std::vector<SensorFrame> frames_;
};

int main()
{
    const RawFrame first{
        0xAA, 0x01, 0x34, 0x12, 0x47
    };

    const RawFrame second{
        0xAA, 0x02, 0xFF, 0x00, 0x01
    };

    const RawFrame invalid{
        0xAA, 0x01, 0x34, 0x12, 0x00
    };

    SensorHistory history(2);

    std::cout << std::boolalpha;

    std::cout << "add first: "
              << history.add(first) << '\n';

    std::cout << "add invalid: "
              << history.add(invalid) << '\n';

    std::cout << "add second: "
              << history.add(second) << '\n';

    std::cout << "add when full: "
              << history.add(first) << '\n';

    std::cout << "size=" << history.size() << '\n';

    SensorHistory backup = history;

    if (!backup.update_first(999)) {
        return 1;
    }

    std::cout << "original:\n";
    history.print();

    std::cout << "backup:\n";
    backup.print();

    return 0;
}
```

### 编译运行

```bash
cd /home/jim/maya/work/day02/examples/04_cpp/

g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address,undefined \
    -fno-omit-frame-pointer \
    main.cpp -o history_demo

./history_demo
```

### 预期输出

```text
add first: true
add invalid: false
add second: true
add when full: false
size=2
original:
id=1 value=4660
id=2 value=255
backup:
id=1 value=999
id=2 value=255
```

### 重点理解四处代码

#### 第一处

```cpp
using RawFrame = std::array<std::uint8_t, 5>;
```

帧长度成为类型的一部分。

传入其他长度的 `std::array` 时，编译器可以发现类型不匹配。

#### 第二处

```cpp
bool add(const RawFrame& raw);
```

避免复制输入帧，同时限制函数通过该引用修改数据。

#### 第三处

```cpp
frames_.reserve(limit_);
```

提前准备容量。

真正添加元素仍然使用：

```cpp
frames_.push_back(...);
```

#### 第四处

```cpp
SensorHistory backup = history;
```

这里使用编译器生成的拷贝构造函数。

其中的 `std::vector<SensorFrame>` 会复制元素，两个对象拥有独立的数据存储。

因此：

```cpp
backup.update_first(999);
```

不会改变原始的 `history`。

> 这个例子实现的是有容量上限的历史记录处理器，没有实现环形出队。作业 B 将要求你独立完成固定容量的 C++ FIFO 队列。

---

# ③ 作业

## 作业总要求

今天要独立完成两份作业。

| 作业 | 内容 | 难度 | 时间 |
|---|---|---|---:|
| A | C 多文件环形缓冲区与字节流解析 | ★★★☆☆ | 60 分钟 |
| B | C++ 传感器队列与 ASan 排错 | ★★★★☆ | 40 分钟 |

统一要求：

- 使用规定目录。
- 正常编译无警告。
- 不通过关闭警告解决问题。
- 不依赖 GDB。
- 必须运行 Sanitizer 测试。
- 保留有意义的错误处理。
- 每份作业都需要自己的 Makefile。
- 示例可以作为学习参考，提交代码需要自己理解并能够解释。

---

## 作业 A：C 语言实现机器人传感器字节流接收器

**建议时间：60 分钟**

### A.1 任务背景

你正在实现一个机器人传感器驱动的上层接收模块。

底层不保证每次返回完整的数据帧。接收的数据还可能包含噪声、损坏帧和连续多帧。

你需要完成：

```text
收到字节
    ↓
写入 Ring Buffer
    ↓
寻找帧头
    ↓
判断是否已收齐 5 字节
    ↓
校验并解析
    ↓
输出有效 SensorFrame
```

### A.2 文件结构

```text
/home/jim/maya/work/day02/homework/A/
├── ring_buffer.h
├── ring_buffer.c
├── frame.h
├── frame.c
├── main.c
└── Makefile
```

进入目录：

```bash
cd /home/jim/maya/work/day02/homework/A/
```

### A.3 第一级：实现固定容量的字节队列

**建议用时：20 分钟**

容量固定为 16 字节。

头文件接口要求：

```c
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RB_CAPACITY 16u

typedef struct {
    uint8_t data[RB_CAPACITY];
    size_t head;
    size_t tail;
    size_t count;
} RingBuffer;

void rb_init(RingBuffer *rb);

bool rb_push(RingBuffer *rb, uint8_t value);

bool rb_pop(RingBuffer *rb, uint8_t *out);

bool rb_peek(const RingBuffer *rb,
             size_t offset,
             uint8_t *out);

size_t rb_size(const RingBuffer *rb);

#endif
```

需要自行实现 `ring_buffer.c`。

与示例相比，新增了：

```c
bool rb_peek(const RingBuffer *rb,
             size_t offset,
             uint8_t *out);
```

它的功能是查看队列中指定位置的数据，同时保持队列状态不变。

假设队列逻辑内容为：

```text
10 20 30 40
```

调用结果：

| 调用 | 返回值 | 输出 |
|---|---|---|
| `rb_peek(&rb, 0, &x)` | `true` | 10 |
| `rb_peek(&rb, 2, &x)` | `true` | 30 |
| `rb_peek(&rb, 3, &x)` | `true` | 40 |
| `rb_peek(&rb, 4, &x)` | `false` | 保持不变 |

提示：

```text
逻辑偏移量需要以当前 head 为起点计算。
考虑跨越数组末尾的情况。
```

#### 接口约定

1. `rb_init(NULL)` 安全返回。
2. `rb_size(NULL)` 返回 0。
3. 其他函数遇到空指针返回 `false`。
4. 队列满时，拒绝写入新数据。
5. 队列空时，禁止读取。
6. `peek` 不得改变 `head`、`tail`、`count`。
7. 失败时不能修改输出参数和已有的队列内容。
8. 使用全部 16 个数组位置。

### A.4 第二级：实现单帧解析与字节流解析

**建议用时：25 分钟**

`frame.h` 接口：

```c
#ifndef FRAME_H
#define FRAME_H

#include "ring_buffer.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FRAME_SIZE 5u
#define FRAME_SOF 0xAAu

typedef struct {
    uint8_t id;
    uint16_t value;
} SensorFrame;

bool frame_parse(const uint8_t *data,
                 size_t len,
                 SensorFrame *out);

bool frame_next(RingBuffer *rb, SensorFrame *out);

#endif
```

#### 功能一：`frame_parse`

按照今天的协议，解析恰好 5 字节的数据。

```text
AA ID LOW HIGH CHECKSUM
```

要求：

- 检查输入、输出空指针。
- 检查长度。
- 检查帧头。
- 检查校验。
- 按小端序组合 16 位采样值。
- 失败时不修改 `out`。

#### 功能二：`frame_next`

从环形缓冲区中取出下一帧有效数据。

处理规则：

| 当前情况 | 应执行的操作 |
|---|---|
| 队列为空 | 返回 `false` |
| 第一个字节不是 `0xAA` | 丢弃一个字节，继续寻找帧头 |
| 已找到帧头，但不足 5 字节 | 保留半帧，返回 `false` |
| 已收齐 5 字节且校验通过 | 消费 5 字节，写入 `out`，返回 `true` |
| 已收齐 5 字节但校验失败 | 只丢弃当前帧头，继续寻找下一帧 |
| `rb` 或 `out` 为空指针 | 返回 `false`，不消费数据 |

为什么校验失败时只丢弃一个字节？

假设队列中有：

```text
AA 00 AA 01 34 12 47
```

第一个 `AA` 可能只是噪声。

真正的有效数据从第三个字节开始：

```text
AA 01 34 12 47
```

如果一次丢掉前五个字节，就会破坏后面的有效帧。

#### 设计提示

尝试组合使用：

```c
rb_size(...)
rb_peek(...)
rb_pop(...)
frame_parse(...)
```

可以准备一个局部数组：

```c
uint8_t candidate[FRAME_SIZE] = {0};
```

先查看候选帧，确认是否有效，再决定实际消费多少字节。

注意：

- 不要在数据不足时提前弹出帧头。
- 不要在校验失败后陷入无限循环。
- 返回 `false` 时，允许已经丢弃噪声或无效帧头，但不能破坏尚未收齐的候选帧。
- 不允许直接把原始字节强制转换成 `SensorFrame *`。

### A.5 第三级：完成测试与 Makefile

**建议用时：15 分钟**

在 `main.c` 中按照顺序输入三批数据。

第一批：

```c
const uint8_t chunk1[] = {
    0x00, 0x55, 0xAA, 0x01
};
```

第二批：

```c
const uint8_t chunk2[] = {
    0x34, 0x12, 0x47,
    0xAA, 0x02, 0xFF
};
```

第三批：

```c
const uint8_t chunk3[] = {
    0x00, 0x01,
    0xAA, 0x03, 0x10, 0x00, 0x00,
    0xAA, 0x04, 0xFF, 0xFF, 0x02
};
```

每输入一批数据后，重复调用：

```c
while (frame_next(&rb, &frame)) {
    /* 输出成功解析的帧 */
}
```

第一批包含：

```text
两个噪声字节 + 半帧
```

第二批包含：

```text
第一帧剩余部分 + 第二帧的一部分
```

第三批包含：

```text
第二帧剩余部分 + 一帧校验错误的数据 + 一帧有效数据
```

最终应该解析出三帧。

### A.6 预期输出

建议使程序打印以下内容：

```text
chunk 1
remaining=2
chunk 2
id=1 value=4660
remaining=3
chunk 3
id=2 value=255
id=4 value=65535
remaining=0
total valid frames=3
```

注意第三批中的：

```text
AA 03 10 00 00
```

正确校验值应为：

```text
0x03 + 0x10 + 0x00 = 0x13
```

因此必须被拒绝。

### A.7 Makefile 要求

必须提供：

```bash
make
make clean
make sanitize
```

普通构建生成：

```text
receiver
```

带 Sanitizer 的构建生成：

```text
receiver_san
```

统一编译参数：

```makefile
CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -g -O0
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer
```

要求普通构建分别编译：

```text
main.c
ring_buffer.c
frame.c
```

再链接生成最终程序。

### A.8 验收标准

执行：

```bash
cd /home/jim/maya/work/day02/homework/A/

make clean
make
./receiver

make sanitize
./receiver_san
```

逐项检查：

- [ ] C11 编译无警告。
- [ ] `make clean` 可以正确清理。
- [ ] 环形队列能保存全部 16 个字节。
- [ ] 第 17 次写入被拒绝，原有数据保持不变。
- [ ] 空队列读取返回 `false`。
- [ ] 回绕后仍然保持 FIFO。
- [ ] `peek` 可以跨越数组末尾读取。
- [ ] `peek` 不消耗数据。
- [ ] 三批数据的结果符合预期。
- [ ] 错误校验帧被拒绝。
- [ ] 半帧得到保留。
- [ ] 合法数据帧可以跨越环形数组末尾。
- [ ] 空指针输入不会导致崩溃。
- [ ] Sanitizer 没有错误报告。

#### 必做边界测试

除了给定三批数据，再自行测试：

| 测试 | 输入或操作 | 期待结果 |
|---|---|---|
| 空队列 | 直接 `pop` | 返回 `false` |
| 满队列 | 连续写入 17 字节 | 前 16 次成功 |
| 零采样值 | `AA 03 00 00 03` | `value=0` |
| 最大采样值 | `AA 04 FF FF 02` | `value=65535` |
| 重叠帧头 | `AA 00 AA 01 34 12 47` | 成功恢复 `id=1` |
| 跨边界 | 先写入并弹出 14 字节，再写入完整帧 | 正确解析 |
| 输出保护 | 无效帧，预先设置 `out` 的值 | 原值保持不变 |

推荐使用：

```c
#include <assert.h>
```

例如：

```c
RingBuffer rb = {0};
uint8_t value = 99;

rb_init(&rb);

assert(!rb_pop(&rb, &value));
assert(value == 99);
```

今天构建时不要定义 `NDEBUG`，确保断言生效。

---

## 作业 B：C++ 传感器帧队列与真实内存 Bug 排查

**建议时间：40 分钟**

### B.1 任务背景

你的同事提交了一份用于记录机器人关节数据的 C++ 调试程序。

普通运行时，它可能输出正确结果，也可能发生崩溃。

你需要先定位并修复已有的内存问题，然后把程序升级为一个固定容量的传感器队列。

目录：

```text
/home/jim/maya/work/day02/homework/B/
├── buggy.cpp
├── sensor_queue.hpp
├── main.cpp
├── Makefile
└── bug_report.md
```

进入目录：

```bash
cd /home/jim/maya/work/day02/homework/B/
```

### B.2 第一级：用 ASan 抓出故意留下的 Bug

**建议用时：10 分钟**

创建 `buggy.cpp`。

以下代码中故意保留了一个内存访问错误。

先不要修改，使用 Sanitizer 获取诊断报告。

```cpp
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>

struct SensorFrame {
    std::uint8_t id{};
    std::uint16_t value{};
};

static void initialize_frames(SensorFrame* frames,
                              std::size_t count)
{
    if (frames == nullptr) {
        return;
    }

    for (std::size_t i = 0; i <= count; ++i) {
        frames[i].id = static_cast<std::uint8_t>(i + 1);
        frames[i].value =
            static_cast<std::uint16_t>((i + 1) * 100);
    }
}

int main()
{
    constexpr std::size_t count = 4;

    auto frames = std::make_unique<SensorFrame[]>(count);

    initialize_frames(frames.get(), count);

    for (std::size_t i = 0; i < count; ++i) {
        std::cout
            << "id=" << static_cast<unsigned int>(frames[i].id)
            << " value=" << frames[i].value
            << '\n';
    }

    return 0;
}
```

这里的：

```cpp
std::make_unique<SensorFrame[]>(count)
```

申请一个包含 `count` 个对象的动态数组，并交给智能指针管理。

离开作用域后，内存自动释放。

`.get()` 可以取得底层的普通指针，用于传递给已有接口。

今天只需要理解上述用途。

#### 第一步：编译

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address,undefined \
    -fno-omit-frame-pointer \
    buggy.cpp -o buggy_san
```

#### 第二步：运行

```bash
./buggy_san
```

程序预计触发类似报告：

```text
ERROR: AddressSanitizer: heap-buffer-overflow
WRITE of size 1
    #0 ... in initialize_frames ...
```

地址、行号和完整调用栈可能因运行环境有所不同。

#### 第三步：记录并修复

可以将报告保存下来：

```bash
./buggy_san > asan_before.txt 2>&1
```

查看报告：

```bash
head -40 asan_before.txt
```

根据报告找到错误位置并修复。

禁止通过以下操作掩盖问题：

- 关闭 Sanitizer；
- 删除初始化逻辑；
- 增大申请的数组容量以容纳错误访问；
- 忽略报告继续完成后续任务。

修复后重新编译运行。

#### 修复后的预期输出

```text
id=1 value=100
id=2 value=200
id=3 value=300
id=4 value=400
```

并且没有 Sanitizer 错误。

#### `bug_report.md` 要求

用自己的话回答：

```markdown
# Day 02 Bug Report

## 1. 复现命令

## 2. Sanitizer 报告的错误类型

## 3. 报告中定位到的源文件和函数

## 4. 实际分配了多少个元素

## 5. 合法下标范围

## 6. 出错时访问了哪个下标

## 7. 根本原因

## 8. 修改方案

## 9. 修复后的验证结果

## 10. 为什么使用智能指针仍可能发生数组越界
```

---

### B.3 第二级：独立实现 C++ 固定容量队列

**建议用时：20 分钟**

在 `sensor_queue.hpp` 中完成一个类。

要求使用：

```cpp
std::array
```

保存队列内容。

队列最多保存 4 帧数据。

提供接口骨架：

```cpp
#ifndef SENSOR_QUEUE_HPP
#define SENSOR_QUEUE_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

struct SensorFrame {
    std::uint8_t id{};
    std::uint16_t value{};
};

class SensorQueue {
public:
    static constexpr std::size_t capacity = 4;

    bool push(const SensorFrame& frame);

    bool pop(SensorFrame& out);

    bool peek(SensorFrame& out) const;

    bool empty() const;

    bool full() const;

    std::size_t size() const;

    void clear();

    std::vector<SensorFrame> snapshot() const;

private:
    std::array<SensorFrame, capacity> data_{};

    std::size_t head_{0};
    std::size_t tail_{0};
    std::size_t count_{0};
};

#endif
```

可以直接在类定义中实现成员函数，也可以在头文件中使用 `inline` 定义。

#### 接口行为要求

| 函数 | 功能 |
|---|---|
| `push` | 将一帧数据加入队尾，满时返回 `false` |
| `pop` | 取出队首并删除，空时返回 `false` |
| `peek` | 查看队首，不删除 |
| `empty` | 是否为空 |
| `full` | 是否已满 |
| `size` | 当前有效帧数量 |
| `clear` | 恢复为空队列 |
| `snapshot` | 返回按 FIFO 顺序排列的独立副本 |

额外要求：

1. 所有成员必须正确初始化。
2. `push` 和 `pop` 不允许使用动态内存分配。
3. `push` 和 `pop` 的时间复杂度为 `O(1)`。
4. 不能使用移动全部元素的方式出队。
5. `snapshot` 可以使用 `std::vector`。
6. `snapshot` 不能修改原队列。
7. 不允许自定义裸指针来管理队列存储。
8. 不允许用 `std::queue`、`std::deque` 直接替代环形缓冲区实现。
9. 队列空时，`pop` 和 `peek` 不得修改输出对象。
10. 队列复制后，两个对象必须能够独立工作。

#### snapshot 示例

如果物理内存中的数组为：

```text
下标      0       1       2       3
数据    ID=5    ID=6    ID=3    ID=4
```

当前：

```text
head = 2
tail = 2
count = 4
```

则：

```cpp
auto result = queue.snapshot();
```

应该得到：

```text
ID=3
ID=4
ID=5
ID=6
```

请注意物理存储顺序和逻辑读取顺序之间的区别。

---

### B.4 第三级：编写 main.cpp 验证队列和拷贝

**建议用时：10 分钟**

自行编写测试代码，按如下步骤执行。

#### 测试 1：空队列

创建队列：

```cpp
SensorQueue queue;
```

验证：

```text
size = 0
empty = true
full = false
```

#### 测试 2：写满队列

依次写入：

```text
{1, 100}
{2, 200}
{3, 300}
{4, 400}
```

验证：

```text
size = 4
full = true
```

继续写入：

```text
{5, 500}
```

必须失败。

#### 测试 3：回绕

弹出两帧：

```text
{1, 100}
{2, 200}
```

再写入：

```text
{5, 500}
{6, 600}
```

调用：

```cpp
const auto snapshot = queue.snapshot();
```

应该得到：

```text
{3, 300}
{4, 400}
{5, 500}
{6, 600}
```

#### 测试 4：拷贝构造

```cpp
SensorQueue backup = queue;
```

从 `backup` 中弹出一帧。

验证：

```text
原队列 size = 4
副本 size = 3
```

查看两个队列的队首：

```text
原队列 front ID = 3
副本 front ID = 4
```

然后：

```cpp
backup.clear();
```

原队列仍然应该有 4 帧。

这个测试用于确认复制后的两个对象互相独立。

#### 测试 5：全部弹出

从原队列中依次取出所有数据。

应按如下顺序：

```text
3 4 5 6
```

再次调用 `pop`，应返回 `false`。

### B.5 建议输出格式

```text
initial size=0 empty=true full=false
after push size=4 full=true
push when full=false
pop id=1 value=100
pop id=2 value=200
snapshot:
id=3 value=300
id=4 value=400
id=5 value=500
id=6 value=600
original size=4
backup size=3
original front=3
backup front=4
after backup clear: original size=4
drain: 3 4 5 6
pop when empty=false
all tests passed
```

输出格式可以稍有不同，但结果必须一致。

建议配合：

```cpp
#include <cassert>
```

例如：

```cpp
assert(queue.empty());
assert(queue.size() == 0);
```

### B.6 Makefile 要求

支持：

```bash
make
make sanitize
make clean
```

普通构建产物：

```text
sensor_queue
```

带 Sanitizer 的构建产物：

```text
sensor_queue_san
```

使用变量：

```makefile
CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -O0
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer
```

`buggy.cpp` 和 `main.cpp` 都包含 `main()`，需要分别构建。

不要将它们链接到同一个可执行程序中。

可以为修复后的 `buggy.cpp` 额外提供：

```bash
make bug
```

### B.7 验收标准

执行：

```bash
cd /home/jim/maya/work/day02/homework/B/

make clean
make
./sensor_queue

make sanitize
./sensor_queue_san
```

逐项检查：

- [ ] 成功复现原始 ASan 内存错误。
- [ ] 保留修复前的错误报告或关键内容。
- [ ] 完成 `bug_report.md`。
- [ ] 修复后的 `buggy.cpp` 正常运行。
- [ ] C++17 编译无警告。
- [ ] 使用 `std::array` 管理队列存储。
- [ ] 使用 `const SensorFrame&` 传入数据。
- [ ] 只读成员函数正确使用 `const`。
- [ ] 空队列、满队列处理正确。
- [ ] 回绕后 FIFO 顺序正确。
- [ ] `snapshot()` 使用 `std::vector` 返回独立数据。
- [ ] 队列拷贝后相互独立。
- [ ] 所有测试通过。
- [ ] Sanitizer 没有错误报告。

---

## C. 今日统一验收与评分

### C.1 作业 A：50 分

| 评分项 | 分值 |
|---|---:|
| 队列入队、出队与回绕 | 10 |
| `peek` 和边界条件 | 8 |
| 单帧解析与小端处理 | 8 |
| 半帧保留、噪声过滤与错误恢复 | 12 |
| 多文件拆分与 Makefile | 6 |
| 测试与 Sanitizer | 6 |

### C.2 作业 B：50 分

| 评分项 | 分值 |
|---|---:|
| ASan 复现、修复与 Bug 报告 | 12 |
| 固定容量 FIFO 实现 | 12 |
| `const`、引用与成员初始化 | 6 |
| `snapshot` 与逻辑顺序 | 8 |
| 拷贝独立性测试 | 6 |
| Makefile、编译警告与 Sanitizer | 6 |

### C.3 通过标准

| 得分 | 评价 |
|---|---|
| 90～100 | 掌握扎实，可以继续进阶 |
| 80～89 | 基本达到今天的目标 |
| 70～79 | 需要补齐边界处理或工具使用 |
| 70 以下 | 建议重点重做环形缓冲区和调试部分 |

以下情况即使总分达到 80，也需要修复后再通过：

- 仍存在能够复现的越界访问；
- 使用未初始化的队列状态；
- 环形队列回绕后破坏 FIFO；
- 通过修改测试输入掩盖错误；
- Sanitizer 报告未解决的内存错误。

### C.4 提交 Review 的内容

保留：

```text
homework/
├── A/
│   ├── ring_buffer.h
│   ├── ring_buffer.c
│   ├── frame.h
│   ├── frame.c
│   ├── main.c
│   └── Makefile
└── B/
    ├── buggy.cpp
    ├── sensor_queue.hpp
    ├── main.cpp
    ├── Makefile
    ├── bug_report.md
    └── asan_before.txt
```

提交前，可以运行：

```bash
cd /home/jim/maya/work/day02/homework/A/
make clean
make
./receiver
make sanitize
./receiver_san
```

```bash
cd /home/jim/maya/work/day02/homework/B/
make clean
make
./sensor_queue
make sanitize
./sensor_queue_san
```

最后查看文件：

```bash
cd /home/jim/maya/work/day02/

find homework -maxdepth 2 -type f | sort
```

---

## D. 面试题

建议先关掉教材，尝试口头回答，再查看参考要点。

今天重点要求能够独立回答前 8 题。

### 第 1 题：数组和指针有什么区别？

参考要点：

- 数组存储一组连续的元素。
- 指针变量保存地址。
- 数组在很多表达式中会转换为指向首元素的指针。
- `sizeof(array)` 和 `sizeof(pointer)` 含义不同。
- 数组作为普通函数参数时会调整为指针类型，通常需要额外传递长度。

### 第 2 题：为什么 `int *p` 执行 `p++` 后地址通常增加 4？

参考要点：

指针算术根据指向的元素类型计算步长。若当前平台 `sizeof(int) == 4`，则指针向后移动一个 `int` 对应 4 字节。

### 第 3 题：下面三个声明有什么区别？

```c
const int *p;
int *const p = &a;
const int *const p = &a;
```

参考要点：

1. 指向只读内容的指针。
2. 指针本身不可重新赋值。
3. 指针和通过它访问的内容都不可修改。

### 第 4 题：为什么结构体的大小可能超过所有成员大小之和？

参考要点：

编译器根据成员对齐要求和结构体整体对齐要求插入填充字节。成员排列顺序可能影响最终大小。

### 第 5 题：为什么不建议把接收到的网络数据直接强制转换为结构体？

参考要点：

- 字节序；
- 对齐要求；
- 填充字节；
- 数据长度；
- 类型访问规则；
- 跨平台兼容性。

### 第 6 题：如何解析小端字节序的 `34 12`？

参考要点：

```c
uint16_t value =
    (uint16_t)(0x34u | (0x12u << 8));
```

结果：

```text
0x1234 = 4660
```

### 第 7 题：Ring Buffer 为什么适合嵌入式系统？

参考要点：

- 固定容量，内存占用可提前确定。
- 单个元素入队、出队为 `O(1)`。
- 不需要反复移动所有剩余元素。
- 可以避免运行过程中动态扩容。
- 可以根据业务需求设计满队列策略。

### 第 8 题：如何区分环形队列为空和已满？

参考要点：

常见方案有：

- 维护有效元素数量 `count`；
- 保留一个空槽；
- 维护额外的满队列状态；
- 在合适的设计中使用单调递增的读写计数。

今天使用 `count`。

### 第 9 题：`std::vector::reserve()` 与 `resize()` 有什么区别？

参考要点：

`reserve()` 准备存储容量，不增加有效元素数量。

`resize()` 调整有效元素数量，必要时构造或销毁元素。

### 第 10 题：什么时候应该使用 `const T&`？

参考要点：

当函数需要读取一个已有对象，希望避免复制，并且不需要通过该参数修改对象时，通常可以考虑使用 `const T&`。

小型标量通常直接按值传递即可。

### 第 11 题：什么是浅拷贝？为什么它可能导致重复释放？

参考要点：

复制裸指针成员时，两个对象可能指向同一份资源。如果两个对象同时承担资源所有权，并在析构时都释放它，就可能产生重复释放。

### 第 12 题：Makefile 中 `$@`、`$<` 和 `$^` 分别表示什么？

参考要点：

```text
$@    当前目标
$<    第一个依赖
$^    全部去重后的依赖
```

### 第 13 题：ASan 和 UBSan 分别适合发现什么问题？

参考要点：

ASan 主要检查内存访问和部分对象生命周期错误。

UBSan 检查多种未定义行为，例如非法移位、有符号整数溢出、部分越界和未对齐访问。

### 第 14 题：为什么 Sanitizer 没有报错，程序仍然可能存在 Bug？

参考要点：

- 测试没有覆盖错误路径；
- 错误可能属于纯逻辑问题；
- 某些非法访问仍然处于已分配的内存区域；
- Sanitizer 的检测范围有限；
- 多线程问题需要其他分析方法。

### 第 15 题：机器人传感器接收线程和控制线程能否直接共享今天实现的 Ring Buffer？

参考要点：

不能直接假定线程安全。

两个线程对共享状态进行未同步的并发读写，可能产生数据竞争。后续需要根据需求引入互斥锁、原子操作或经过正确设计的无锁队列。

---

## E. 今日复盘模板

建议在以下位置记录：

```text
/home/jim/maya/work/day02/review.md
```

用自己的话填写。

```markdown
# Day 02 学习复盘

日期：2026-12-18

## 1. 时间记录

- 实际开始时间：
- 实际结束时间：
- 有效学习时间：
- 最耗时的部分：

## 2. 今天独立实现了什么

- [ ] 环形队列
- [ ] 非破坏性读取 peek
- [ ] 二进制帧解析
- [ ] 半帧保留
- [ ] 错误帧恢复
- [ ] C 多文件工程
- [ ] Makefile
- [ ] ASan 调试
- [ ] C++ 固定容量队列
- [ ] 数据快照与拷贝测试

## 3. 今天真正理解的三个知识点

### 知识点一

我的解释：

### 知识点二

我的解释：

### 知识点三

我的解释：

## 4. 今天遇到的 Bug

### Bug 1

现象：

根本原因：

如何定位：

如何修复：

如何防止再次发生：

### Bug 2

现象：

根本原因：

如何定位：

如何修复：

如何防止再次发生：

## 5. 昨天容易出错的地方，今天是否改善

- [ ] 位移和取模运算后保存了结果
- [ ] 空指针检查覆盖所有访问
- [ ] 能正确判断下标边界
- [ ] 局部变量进行了初始化
- [ ] 能够区分字节数、元素数量和位数

## 6. 今天使用过的 Linux 命令

写出每条命令的作用：

- make
- make clean
- make sanitize
- touch
- head
- find

## 7. 不看代码，画出 Ring Buffer 回绕过程

容量为 4：

依次写入 1、2、3、4；
弹出 1、2；
继续写入 5、6。

最终：

物理数组排列：
head：
tail：
count：
逻辑读取顺序：

## 8. 不看资料，回答以下问题

- 为什么结构体可能存在 padding？
- 为什么接收数据不能假设每次刚好一帧？
- 为什么 reserve(10) 后不能直接访问第一个元素？
- 为什么智能指针不能避免所有数组越界？
- 为什么当前的环形队列不能直接用于多线程？

## 9. 作业运行结果

### 作业 A

编译警告数量：
测试是否全部通过：
Sanitizer 是否通过：

### 作业 B

原始错误类型：
修复方式：
编译警告数量：
测试是否全部通过：
Sanitizer 是否通过：

## 10. 今天还不理解的问题

1.
2.
3.

## 11. 明天需要优先巩固的内容

1.
2.
3.
```

---

## 今日结束前的最后一次自测

现在关闭所有示例代码。

尝试用 60 秒向面试官解释：

> 你如何设计一个用于接收机器人传感器二进制数据的缓冲与解析模块？

一份合格的回答可以是：

> 我会使用定长环形缓冲区缓存接收到的字节，通过读写下标和有效数据数量管理队列，实现常数时间的单字节入队与出队。解析时先寻找帧头，如果数据长度不足，就保留当前半帧等待后续输入。收到完整候选帧后验证校验值，并按照协议规定的字节序组合传感器数据。校验失败时逐字节重新寻找帧头，避免丢失后续有效帧。工程上会把缓冲区和协议解析拆成独立模块，使用 Makefile 构建，通过边界测试与 ASan、UBSan 检查内存安全。如果接收与处理运行在不同线程，还需要进一步设计线程同步机制。

如果你能够不看教材解释这段话，并且两份作业都通过验收，那么今天的核心目标就达到了。

---

**Day 02 完成标志**

你已经能够把昨天学习的指针、位运算、引用和 RAII 用到一个具体的机器人通信场景中。

今天实现的缓冲区、数据帧解析器和 C++ 队列，后续可以逐步接入 Linux 文件描述符、串口、Socket、IPC 和多线程通信，为七周后的机器人实时通信中间件项目打下基础。
