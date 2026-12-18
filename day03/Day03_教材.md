<!-- 本教材由 GPT 设计、Gemini 审核并完成本机全量实测（Ubuntu 24.04 / GCC 13.3.0 / Bash / ASan+LSan），适合离线自学 -->
> **本地环境与审核提示：**
> - 全部 6 个示例源码（含可执行权限的 `run_tests.sh`）已预置在 `/home/jim/maya/work/day03/examples/`，均已实测 0 警告编译通过；
> - 作业目录 `/home/jim/maya/work/day03/homework/A_robot_fsm/` 和 `/home/jim/maya/work/day03/homework/B_sensor/`（已拷贝原始 `memory_fixed.c` 及 `debug_notes.md`）均已建好，核心实现与 `Makefile` 留给你独立完成；
> - 教材末尾附有 **10 条离线排错指南**，明天回家断网也能顺畅排查。

# Day 03｜机器人状态机、回调机制、内存安全与 C++ 多态

**日期：2026 年 12 月 19 日，星期六**  
**学习时长：6 小时，包含 40 分钟休息**  
**开发环境：Ubuntu 24.04 + GCC/G++ 13.3.0**  
**工作目录：`/home/jim/maya/work/day03/`**

---

## ① 知识

### 1. 今天要解决什么问题？

假设你正在开发一台人形机器人的底层控制程序。

机器人上电后，最初处于空闲状态。收到启动指令后开始运行。如果关节电机过热，机器人需要进入故障状态，同时通知日志模块记录故障、通知控制模块停止运动。故障解除后，机器人还需要经过恢复流程才能重新工作。

与此同时，机器人上存在很多不同类型的传感器。

- IMU 负责采集姿态信息。
- 关节编码器负责采集关节角度。
- 力传感器负责采集接触力。

你需要设计一个统一的程序来管理它们。

今天，我们围绕这个场景学习四个核心问题。

| 工程问题 | 对应技术 |
|---|---|
| 怎样管理机器人的运行状态？ | 有限状态机 FSM |
| 状态变化时，怎样通知其他模块？ | 函数指针与回调机制 |
| 怎样保证程序长期运行时内存安全？ | 动态内存管理、ASan、LSan、RAII |
| 怎样统一管理不同类型的传感器？ | C++ 继承、多态、智能指针 |

最后，再使用 Shell 脚本把编译和测试自动化。

这些知识会在后续学习 Linux 多线程、消息队列、事件循环、ROS2 节点和传感器驱动时反复出现。

### 2. 今日学习时间表

建议采用下面的时间安排。回家后可以整体平移开始时间，保持各阶段时长即可。

| 时间 | 时长 | 学习内容 | 阶段成果 |
|---|---:|---|---|
| 09:00–09:15 | 15 分钟 | 复习 Day 02、搭建目录 | 明确今天的工程结构 |
| 09:15–09:50 | 35 分钟 | C 函数指针、回调机制 | 独立写出回调注册与调用 |
| 09:50–10:25 | 35 分钟 | 有限状态机 FSM | 能根据状态转移表编程 |
| 10:25–10:35 | 10 分钟 | 休息 | 离开屏幕 |
| 10:35–11:15 | 40 分钟 | 动态内存、snprintf、ASan/LSan | 能定位两类内存错误 |
| 11:15–11:40 | 25 分钟 | Bash 脚本与自动化测试 | 一条命令运行多组测试 |
| 11:40–12:00 | 20 分钟 | 休息、加餐 | 补充体力 |
| 12:00–12:45 | 45 分钟 | C++ 继承、多态、智能指针 | 实现统一的传感器接口 |
| 12:45–13:45 | 60 分钟 | 独立作业 A | 完成 C 状态机工程 |
| 13:45–13:55 | 10 分钟 | 休息 | 活动身体 |
| 13:55–14:45 | 50 分钟 | 独立作业 B | 修复内存错误并实现调度器 |
| 14:45–15:00 | 15 分钟 | 面试题、自测、复盘 | 形成自己的学习记录 |
| **合计** | **360 分钟** | **学习 320 分钟，休息 40 分钟** | |

建议学习每个知识点后，立即运行第二部分对应的示例。

今天的优先顺序是：

1. 理解状态机和回调。
2. 看懂内存错误报告并完成修复。
3. 理解 C++ 多态和对象生命周期。
4. 独立完成两个小工程。
5. 时间充足时再完成选做题。

---

### 3. 学习环境与目录

#### 3.1 推荐目录结构

```text
/home/jim/maya/work/day03/
├── README.md
├── examples/
│   ├── 01_callback/
│   │   └── callback.c
│   ├── 02_fsm/
│   │   └── fsm.c
│   ├── 03_memory/
│   │   └── memory.c
│   ├── 04_sanitizer/
│   │   └── memory_bug.c
│   ├── 05_shell/
│   │   └── run_tests.sh
│   └── 06_sensor/
│       └── sensor.cpp
├── homework/
│   ├── A_robot_fsm/
│   └── B_sensor/
└── notes/
    └── review.md
```

示例代码放在 `examples/`，你自己编写的代码放在 `homework/`。

不要直接修改故意带有 Bug 的原始示例。作业 B 会要求你复制一份再修复。

#### 3.2 环境检查

打开终端。

```bash
cd /home/jim/maya/work/day03/

pwd

gcc --version
g++ --version
make --version
bash --version

gcc -print-file-name=libasan.so
gcc -print-file-name=liblsan.so
```

如果最后两条命令返回实际的库文件路径，说明编译器能够找到对应的运行库。第二部分的实际编译和运行是进一步验证。

今天的学习不需要联网下载第三方代码，也不依赖 GDB。

#### 3.3 今日统一编译规范

C 程序：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 main.c -o app
```

C++ 程序：

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 main.cpp -o app
```

进行内存错误检测时，额外添加：

```bash
-fsanitize=address -fno-omit-frame-pointer
```

参数复习：

| 参数 | 作用 |
|---|---|
| `-std=c11` | 使用 C11 标准 |
| `-std=c++17` | 使用 C++17 标准 |
| `-Wall` | 开启常用警告 |
| `-Wextra` | 开启更多警告 |
| `-Wpedantic` | 检查部分偏离语言标准的用法 |
| `-g` | 生成调试信息，帮助定位源码行 |
| `-O0` | 关闭大部分优化，便于学习和调试 |
| `-fsanitize=address` | 插入内存访问检查 |
| `-fno-omit-frame-pointer` | 帮助生成更清晰的调用栈 |

**今日质量底线：正常程序和故意带 Bug 的教学程序都应做到编译零警告。**

零警告并不意味着程序没有运行时错误。今天的内存实验会让你亲眼看到这一点。

---

### 4. C 函数指针与回调机制

> 对应示例：`examples/01_callback/callback.c`

#### 4.1 从 Day 02 的指针开始

昨天你学过：

```c
int value = 42;
int *p = &value;
```

`p` 保存了一个 `int` 对象的地址。

C 语言还允许指针指向函数。

假设有一个函数：

```c
int add(int a, int b)
{
    return a + b;
}
```

可以定义一个指向它的函数指针：

```c
int (*operation)(int, int) = add;
```

调用方式：

```c
int result = operation(3, 5);
```

结果为 `8`。

下面两种调用方式都合法：

```c
operation(3, 5);
(*operation)(3, 5);
```

日常工程中通常使用第一种。

#### 4.2 怎样读懂函数指针？

观察：

```c
int (*operation)(int, int);
```

从变量名向外读：

1. `operation` 是变量名。
2. `*operation` 表示它是指针。
3. `(int, int)` 表示它指向的函数接收两个 `int` 参数。
4. 最左边的 `int` 表示函数返回 `int`。

特别注意括号。

```c
int (*operation)(int, int);
```

这是函数指针。

```c
int *operation(int, int);
```

这是一个返回 `int *` 的函数声明。

二者含义完全不同。

#### 4.3 使用 typedef 简化声明

复杂的函数指针直接写起来不方便。

```c
typedef int (*Operation)(int, int);
```

现在 `Operation` 就是一个类型名。

```c
Operation op = add;
int result = op(3, 5);
```

可以把它理解成：

> `Operation` 代表所有接收两个 int 并返回一个 int 的兼容函数指针类型。

后面设计回调接口时，会大量使用这种写法。

#### 4.4 什么是回调？

假设你正在开发机器人温度监控模块。

温度过高时，可能希望执行不同操作：

- 打印日志。
- 记录故障次数。
- 提交故障事件。
- 请求控制模块停止运动。

如果把所有操作都直接写进温度监控函数，这个模块就需要知道很多其他模块的内部细节。

我们可以让外部模块提前提供一个函数。

当温度模块检测到异常时，调用这个提前注册的函数。

这就是回调机制。

```text
主程序
  │
  ├── 注册回调函数
  │       ↓
  │   温度监控模块保存函数指针
  │
  ├── 提交温度数据
  │       ↓
  │   检测到温度异常
  │       ↓
  └── 温度监控模块调用回调函数
```

回调的核心是把具体行为交给调用者配置。

#### 4.5 机器人回调接口设计

定义回调类型：

```c
typedef void (*AlarmCallback)(int temperature);
```

定义一个监控模块：

```c
typedef struct {
    int threshold;
    AlarmCallback callback;
} Monitor;
```

注册回调：

```c
monitor.callback = print_alarm;
```

触发回调：

```c
if (monitor.callback != NULL) {
    monitor.callback(temperature);
}
```

为什么要检查 `NULL`？

因为回调可能尚未注册，也可能已经被取消注册。

通过空函数指针调用函数属于未定义行为。

#### 4.6 为什么工程中的回调经常带有 void *？

看下面的接口：

```c
typedef void (*AlarmCallback)(int temperature, void *user_data);
```

其中：

- `temperature` 是本次事件的数据。
- `user_data` 是注册回调时由调用者提供的上下文。

例如，回调需要记录故障次数：

```c
typedef struct {
    int alarm_count;
} Statistics;
```

注册时传入：

```c
Statistics stats = {0};

monitor.user_data = &stats;
```

回调内部恢复具体类型：

```c
Statistics *stats = user_data;
stats->alarm_count++;
```

这样就可以让回调访问额外数据，避免依赖全局变量。

需要记住三个约束：

1. `void *` 本身不携带具体类型信息。
2. 调用者和回调函数必须约定真实类型。
3. 上下文对象必须在回调可能被调用期间始终有效。

第三点尤其重要。

如果回调保存了一个已经结束生命周期的局部变量地址，就会产生悬空指针。

#### 4.7 回调是否意味着多线程？

不一定。

下面的调用完全可以发生在同一个线程：

```text
main()
  └── monitor_check()
        └── alarm_callback()
```

此时回调属于同步执行。

异步回调需要额外的事件循环、线程、任务队列或其他调度机制。

今天所有示例都采用单线程同步调用，便于集中理解接口和生命周期。

#### 4.8 对应岗位中的应用

| 场景 | 回调的作用 |
|---|---|
| 串口通信 | 收到完整数据帧后通知业务模块 |
| CAN 通信 | 收到特定报文后执行处理函数 |
| 机器人故障管理 | 状态变化后通知日志或控制模块 |
| Linux 事件处理 | 事件到达后调用处理逻辑 |
| ROS2 | 消息到达时执行订阅回调 |

**立即实践：运行第二部分的例子 1。**

---

### 5. 有限状态机 FSM

> 对应示例：`examples/02_fsm/fsm.c`

#### 5.1 为什么机器人需要状态机？

假设程序保存了几个变量：

```c
int is_running;
int has_fault;
int is_recovering;
```

如果某个时刻出现：

```text
is_running    = 1
has_fault     = 1
is_recovering = 1
```

程序究竟应该继续运动、停止运动，还是执行恢复？

多个布尔变量可能组合出许多不符合业务规则的情况。

对于具有明确互斥运行模式的系统，可以使用有限状态机。

FSM 是 Finite State Machine 的缩写。

它包含：

- 一组有限的状态。
- 一组输入事件。
- 一组状态转移规则。
- 状态转移时执行的动作。

#### 5.2 定义机器人状态

今天使用四个状态。

```c
typedef enum {
    IDLE,
    RUNNING,
    FAULT,
    RECOVERY
} RobotState;
```

| 状态 | 含义 | 本课程中的行为 |
|---|---|---|
| `IDLE` | 空闲 | 等待启动 |
| `RUNNING` | 运行 | 执行正常任务 |
| `FAULT` | 故障 | 禁止启动，等待故障确认 |
| `RECOVERY` | 恢复 | 执行恢复检查 |

这里采用简化的软件教学模型。实际机器人中的急停、执行器断使能、故障检查和安全联锁需要单独设计。

#### 5.3 定义事件

```c
typedef enum {
    EVENT_START,
    EVENT_STOP,
    EVENT_ERROR,
    EVENT_RESET,
    EVENT_READY
} RobotEvent;
```

| 事件 | 含义 |
|---|---|
| `EVENT_START` | 启动机器人 |
| `EVENT_STOP` | 正常停止 |
| `EVENT_ERROR` | 检测到故障 |
| `EVENT_RESET` | 请求进入恢复流程 |
| `EVENT_READY` | 恢复检查通过 |

注意状态和事件的区别。

`RUNNING` 是当前处于什么模式。

`EVENT_START` 是发生了什么事情。

#### 5.4 状态转移图

```text
                   START
          IDLE ──────────────→ RUNNING
           ↑  ←───────────────    │
           │        STOP          │ ERROR
           │                      ↓
           │                    FAULT
           │                      │
           │                      │ RESET
           │                      ↓
           └────── READY ───── RECOVERY
                                  │
                                  │ ERROR
                                  └────────→ FAULT

          IDLE ───── ERROR ────────────────→ FAULT
```

#### 5.5 完整状态转移表

建议把这张表作为今天作业 A 的需求文档。

| 当前状态 | START | STOP | ERROR | RESET | READY |
|---|---|---|---|---|---|
| IDLE | RUNNING | 拒绝 | FAULT | 拒绝 | 拒绝 |
| RUNNING | 拒绝 | IDLE | FAULT | 拒绝 | 拒绝 |
| FAULT | 拒绝 | 拒绝 | 拒绝 | RECOVERY | 拒绝 |
| RECOVERY | 拒绝 | 拒绝 | FAULT | 拒绝 | IDLE |

本课程中，拒绝事件的行为统一规定为：

- 保持原状态。
- 返回失败结果。
- 不触发状态变化回调。
- 可以由上层打印拒绝日志。

共有 `4 × 5 = 20` 种状态与事件组合。

其中 7 种允许转移，13 种拒绝。

#### 5.6 使用 switch 实现状态机

最容易理解的写法是根据当前状态分类。

```c
switch (state) {
case IDLE:
    if (event == EVENT_START) {
        state = RUNNING;
    }
    break;

case RUNNING:
    if (event == EVENT_STOP) {
        state = IDLE;
    }
    break;

case FAULT:
    break;

case RECOVERY:
    break;

default:
    break;
}
```

这个片段仅展示结构，完整规则见第二部分。

当状态和事件数量较少时，`switch` 的可读性非常好。

未来也可以使用状态转移表、函数指针数组或分层状态机组织更复杂的逻辑。

#### 5.7 将状态机与回调结合

状态机负责决定是否允许转移。

日志模块负责记录发生了什么。

可以设计如下回调接口：

```c
typedef void (*StateCallback)(
    RobotState old_state,
    RobotState new_state,
    void *user_data
);
```

处理事件的基本流程：

```text
接收事件
    ↓
保存旧状态
    ↓
判断事件是否合法
    ├── 否 → 返回失败
    ↓ 是
计算新状态
    ↓
更新当前状态
    ↓
调用已注册的回调
    ↓
返回成功
```

为什么先更新状态，再调用回调？

因为回调内部可能需要读取机器人对象的当前状态。更新完成后再通知，可以让回调看到已经生效的新状态。

今天还约定回调只负责观察和记录，不在回调内部再次调用状态机处理函数，避免出现递归状态转移。

#### 5.8 状态机与实时性的关系

机器人控制系统中，状态变化可能发生在周期任务中。

如果状态机每次处理事件时都做大量工作，例如：

- 动态申请大量内存。
- 执行文件写入。
- 等待网络响应。
- 在回调中长时间阻塞。

就可能影响任务完成时间。

后续学习实时系统时，要进一步考虑：

- 预分配内存。
- 控制执行路径长度。
- 把耗时工作交给其他任务处理。
- 测量最坏情况下的执行时间。

今天使用 `printf` 是为了观察程序行为。实际实时控制路径中的日志策略需要专门设计。

**立即实践：运行第二部分的例子 2。**

---

### 6. C 动态内存管理

> 对应示例：`examples/03_memory/memory.c`

#### 6.1 局部对象和动态分配对象

先看普通局部数组：

```c
int data[100];
```

这个局部数组具有自动存储期，通常位于线程栈中。离开它所属的作用域后，对象生命周期结束。

再看动态分配：

```c
int *data = malloc(100 * sizeof *data);
```

这块内存通常来自堆分配器。它会一直保留到程序显式释放或者进程结束。

| 对比项 | 普通局部数组 | 动态分配的内存 |
|---|---|---|
| 常见存储位置 | 栈 | 堆 |
| 生命周期 | 所属作用域 | 从成功分配到释放 |
| 释放方式 | 自动结束 | 需要显式管理 |
| 容量选择 | 可使用固定大小等方式 | 可以运行时决定 |
| 常见问题 | 越界、返回局部地址 | 泄漏、重复释放、释放后使用 |

注意：

```c
int *data = malloc(100 * sizeof *data);
```

这里的指针变量 `data` 自身是局部变量，而它指向的动态内存具有独立的生命周期。

指针变量离开作用域，不会自动调用 `free`。

#### 6.2 malloc

```c
#include <stdlib.h>

int *data = malloc(10 * sizeof *data);

if (data == NULL) {
    return 1;
}
```

`malloc` 的参数是所需字节数。

成功时返回一块可供使用的内存，失败时返回 `NULL`。

使用前必须完成初始化。

```c
for (size_t i = 0; i < 10; ++i) {
    data[i] = (int)i;
}
```

为什么推荐写：

```c
malloc(10 * sizeof *data)
```

因为当 `data` 指向的类型发生变化时，`sizeof *data` 会自动跟随变化。

在 C 语言中，包含 `<stdlib.h>` 后，通常无需为 `malloc` 的返回值添加类型转换。

如果元素数量来自外部输入，还需要检查乘法是否溢出。

```c
if (count > SIZE_MAX / sizeof *data) {
    return 1;
}
```

`SIZE_MAX` 可以通过 `<stdint.h>` 获得。

今天示例采用固定的小容量。

#### 6.3 calloc

```c
int *data = calloc(10, sizeof *data);
```

`calloc` 接收两个参数：

1. 元素数量。
2. 单个元素的字节数。

成功时，所分配的字节全部初始化为零。

对于本课程使用的整数数组，初始值就是 `0`。

| 函数 | 用法 | 初始内容 |
|---|---|---|
| `malloc` | `malloc(n * sizeof *p)` | 未初始化 |
| `calloc` | `calloc(n, sizeof *p)` | 所有字节清零 |

#### 6.4 free

使用结束后：

```c
free(data);
data = NULL;
```

`free` 释放动态分配的内存。

`data = NULL` 清空当前指针变量，便于识别它已经不指向有效对象。

以下用法合法：

```c
free(NULL);
```

但是下面这些行为都存在错误：

- 释放普通局部数组。
- 释放同一块内存两次。
- 释放指向已分配块内部的地址。
- 释放后继续访问原来的对象。

#### 6.5 内存泄漏 Memory Leak

错误示意：

```c
void collect_data(void)
{
    int *data = malloc(100 * sizeof *data);

    if (data == NULL) {
        return;
    }

    data[0] = 42;
}
```

函数返回后，局部指针变量 `data` 消失。

动态分配的内存仍然存在，而程序已经失去了访问这块内存的指针。

这就是一种典型的内存泄漏。

假设一个任务每秒运行 100 次，每次泄漏 1 KiB。

```text
每秒泄漏：100 KiB
每分钟泄漏：约 5.86 MiB
每小时泄漏：约 351.56 MiB
```

一个只运行几秒钟的程序可能看起来完全正常。

一个持续运行数小时的机器人系统可能逐渐耗尽可用内存。

#### 6.6 悬空指针 Dangling Pointer

观察：

```c
int *p = malloc(sizeof *p);

if (p != NULL) {
    *p = 42;
    free(p);
}
```

释放后，原对象已经结束生命周期，`p` 不再指向一个可以合法访问的动态对象。

这种情况通常称为悬空指针。

安全习惯：

```c
free(p);
p = NULL;
```

但要特别注意别名问题。

```c
int *p = malloc(sizeof *p);

if (p != NULL) {
    int *q = p;

    free(p);
    p = NULL;

    /* q 也已经失效，不能再通过 q 访问原对象。 */
    q = NULL;
}
```

修改 `p` 不会自动修改其他保存了同一地址的指针。

#### 6.7 Use-After-Free

Use-After-Free，简称 UAF，即释放后使用。

```text
分配内存
    ↓
使用对象
    ↓
释放内存
    ↓
再次读取或写入原对象  ← 错误
```

这种错误可能表现为：

- 看似正常。
- 打印随机数据。
- 程序崩溃。
- 修改其他对象的数据。
- 在完全无关的位置出现异常。

根本原因是未定义行为。

不要根据某一次执行结果推断这段程序是安全的。

#### 6.8 内存所有权

从今天开始，每次写动态内存代码，都先问自己三个问题。

1. 谁负责申请？
2. 谁可以使用？
3. 谁负责释放？

例如：

```text
main()
  │
  ├── malloc()          main 拥有内存
  │
  ├── process(data)     process 临时借用
  │
  └── free(data)        main 负责释放
```

如果 `process` 内部也偷偷释放内存，那么 `main` 继续使用或者再次释放就会发生错误。

建议在函数接口中明确表达所有权约定：

```c
/* 借用 data，只读取，不负责释放。 */
void print_data(const int *data, size_t count);
```

`const` 有助于表达读取意图，但它本身不能完整表达生命周期和所有权规则。

后面学习 C++ 的 `std::unique_ptr`，就是要把这种所有权约定进一步交给类型系统管理。

---

### 7. 安全字符串格式化 snprintf

#### 7.1 为什么机器人程序也需要字符串处理？

机器人系统经常需要生成：

- 传感器采样日志。
- 设备状态信息。
- 故障报告。
- 调试输出。
- 通信协议中的文本字段。

例如：

```text
sensor=IMU value=123
```

假设使用固定长度缓冲区：

```c
char buffer[32];
```

我们需要保证格式化后的字符串不会写出数组边界。

#### 7.2 snprintf 的基本用法

```c
char buffer[64];

int n = snprintf(
    buffer,
    sizeof buffer,
    "sensor=%s value=%d",
    "IMU",
    123
);
```

参数含义：

| 参数 | 含义 |
|---|---|
| `buffer` | 目标缓冲区 |
| `sizeof buffer` | 目标缓冲区容量，单位为字节 |
| `"sensor=%s value=%d"` | 格式字符串 |
| 后续参数 | 需要格式化的数据 |

当容量大于零时，正常的格式化过程最多写入 `容量 - 1` 个内容字节，并留出字符串结束符 `'\0'` 的空间。

#### 7.3 为什么必须检查返回值？

`snprintf` 成功时返回如果空间充足，本应生成的内容长度，不包含末尾的 `'\0'`。

推荐写法：

```c
int n = snprintf(buffer, sizeof buffer, "value=%d", value);

if (n < 0) {
    /* 格式化错误 */
} else if ((size_t)n >= sizeof buffer) {
    /* 发生截断 */
} else {
    /* 成功，内容完整 */
}
```

假设缓冲区容量是 8：

| 内容 | 所需内容长度 | 返回值 | 是否完整 |
|---|---:|---:|---|
| `ABC` | 3 | 3 | 是 |
| `1234567` | 7 | 7 | 是 |
| `12345678` | 8 | 8 | 否 |
| `123456789` | 9 | 9 | 否 |

为什么长度等于容量也会截断？

因为还需要一个字节保存字符串结束符。

#### 7.4 与 Day 02 的数组退化联系起来

错误思路：

```c
void build_log(char *buffer)
{
    /* sizeof buffer 获得的是指针大小。 */
}
```

正确的接口应该显式传递容量：

```c
int build_log(char *buffer, size_t capacity, int value)
{
    return snprintf(buffer, capacity, "value=%d", value);
}
```

调用时：

```c
char buffer[64];

int n = build_log(buffer, sizeof buffer, 123);
```

另一个重要规则：

```c
snprintf(buffer, capacity, "%s", text);
```

外部输入 `text` 应当作为数据传入，格式字符串由程序控制。

**立即实践：运行第二部分的例子 3。**

---

### 8. 使用 ASan 和 LSan 定位错误

> 对应示例：`examples/04_sanitizer/memory_bug.c`

#### 8.1 编译器警告和运行时检查有什么区别？

编译器可以发现很多可疑代码，但无法在编译阶段识别所有执行路径中的内存错误。

下面是今天掌握的两种工具。

| 工具 | 全称 | 主要作用 |
|---|---|---|
| ASan | AddressSanitizer | 检测越界访问、释放后使用、部分非法释放等 |
| LSan | LeakSanitizer | 检测进程退出时仍存在的不可达动态分配 |

在今天使用的 Linux/GCC 环境中，可以通过 ASan 集成的泄漏检测功能运行 LSan。

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address \
    -fno-omit-frame-pointer \
    memory_bug.c -o memory_bug
```

运行时显式开启泄漏检测：

```bash
ASAN_OPTIONS=detect_leaks=1 ./memory_bug leak
```

也可以单独使用：

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=leak \
    memory_bug.c -o memory_lsan
```

#### 8.2 如何阅读 Use-After-Free 报告？

你可能看到类似内容：

```text
ERROR: AddressSanitizer: heap-use-after-free

READ of size 4 ...

    #0 ... in run_uaf .../memory_bug.c:...

freed by thread T0 here:
    #0 ... in free ...
    #1 ... in release_buffer .../memory_bug.c:...

previously allocated by thread T0 here:
    #0 ... in malloc ...
    #1 ... in run_uaf .../memory_bug.c:...

SUMMARY: AddressSanitizer: heap-use-after-free ...
```

第一次阅读报告时，不需要研究所有十六进制地址。

重点找三个位置：

1. **错误访问发生在哪里？** 找 `READ` 或 `WRITE` 后面的源码位置。
2. **这块内存在哪里被释放？** 找 `freed by`。
3. **这块内存在哪里被申请？** 找 `previously allocated by`。

把三者串起来，你就还原了对象生命周期。

```text
malloc → free → 非法访问
```

#### 8.3 如何阅读内存泄漏报告？

```text
ERROR: LeakSanitizer: detected memory leaks

Direct leak of 64 byte(s) in 1 object(s) allocated from:
    #0 ... in malloc ...
    #1 ... in run_leak .../memory_bug.c:...

SUMMARY: AddressSanitizer: 64 byte(s) leaked in 1 allocation(s).
```

重点看：

- 泄漏了多少字节？
- 泄漏了多少块内存？
- 内存在哪里申请？
- 哪条返回路径遗漏了释放？

LSan 主要根据分配对象是否仍可达来识别泄漏。仍被全局指针等引用的对象可能不会被报告，因此检测通过仍需结合所有权检查。

#### 8.4 为什么要把两个 Bug 分开运行？

发生 UAF 后，ASan 通常会立即终止程序。

如果程序提前终止，进程退出时的泄漏检查可能无法执行。

因此今天使用两个独立模式：

```bash
./memory_bug leak
./memory_bug uaf
```

分别观察、分别修复、分别复测。

#### 8.5 标准调试流程

```text
复现错误
    ↓
记录错误类型
    ↓
定位源码行
    ↓
还原对象生命周期
    ↓
修改代码
    ↓
重新编译
    ↓
运行原测试
    ↓
运行其他测试，检查是否引入新问题
```

不要为了让报告消失而关闭检测选项。

ASan 和 LSan 会增加运行开销，检测版本适合开发和测试。后续测量真实周期性能时，需要另外构建合适的性能测试版本。

**立即实践：运行第二部分的例子 4。**

---

### 9. Bash Shell 脚本基础

> 对应示例：`examples/05_shell/run_tests.sh`

#### 9.1 为什么系统软件工程师需要 Shell？

昨天你已经学习了 Makefile。

今天进一步把这些操作串起来：

```text
编译程序
    ↓
运行测试 1
    ↓
运行测试 2
    ↓
运行测试 3
    ↓
检查输出和退出码
    ↓
生成测试结果
```

Makefile 擅长描述构建目标和文件依赖。

Shell 脚本适合组织命令、准备参数、运行程序和判断测试结果。

两者可以共同使用。

#### 9.2 脚本第一行

```bash
#!/usr/bin/env bash
```

这一行称为 shebang。

它表示直接执行该脚本时，通过环境中的 `bash` 解释器运行。

赋予执行权限：

```bash
chmod +x run_tests.sh
```

执行：

```bash
./run_tests.sh
```

也可以显式指定解释器：

```bash
bash run_tests.sh
```

本课程使用 Bash 的专有语法，避免使用 `sh run_tests.sh` 启动。

#### 9.3 set -euo pipefail

今天所有自动化测试脚本以此开头：

```bash
#!/usr/bin/env bash
set -euo pipefail
```

| 选项 | 含义 |
|---|---|
| `-e` | 普通命令失败时，通常立即退出 |
| `-u` | 使用未设置的变量时报告错误 |
| `pipefail` | 管道中的命令失败能够反映到管道退出状态中 |

需要注意，`-e` 存在例外，例如 `if` 判断中的命令、部分 `&&` 和 `||` 列表等场景。

因此，预期某个测试失败时，应显式捕获它的退出码。

#### 9.4 变量

```bash
name="robot"
count=3

echo "$name"
echo "$count"
```

赋值时等号两边不能加空格。

推荐对变量展开加双引号：

```bash
cd "$project_dir"
```

这样路径包含空格时也能作为一个参数传给命令。

#### 9.5 命令替换

```bash
output=$(./robot START STOP)
```

含义是执行程序，将标准输出保存到变量 `output`。

注意，命令替换会移除输出末尾的换行符。

测试完整的多行文本时，需要明确是否允许这种差异。

#### 9.6 条件判断

字符串比较：

```bash
if [[ "$output" == "IDLE" ]]; then
    echo "PASS"
else
    echo "FAIL"
fi
```

数值比较：

```bash
if [[ "$count" -eq 3 ]]; then
    echo "OK"
fi
```

常见条件：

| 表达式 | 含义 |
|---|---|
| `[[ "$a" == "$b" ]]` | 字符串相等 |
| `[[ "$a" != "$b" ]]` | 字符串不相等 |
| `[[ "$a" -eq "$b" ]]` | 整数相等 |
| `[[ "$a" -ne "$b" ]]` | 整数不等 |
| `[[ -f "$file" ]]` | 普通文件存在 |
| `[[ -d "$dir" ]]` | 目录存在 |
| `[[ -x "$program" ]]` | 文件可执行 |

#### 9.7 退出码与 `$?`

C 程序：

```c
return 0;
```

通常表示成功。

```c
return 1;
```

通常表示发生错误。

Shell 使用 `$?` 获取上一条命令的退出码。

```bash
./robot START
echo "$?"
```

注意，`$?` 会随着下一条命令的执行而更新。

需要保存时：

```bash
./robot START
status=$?
```

但如果启用了 `set -e`，并且程序返回非零，脚本可能在保存状态前就退出。

更可靠的测试写法：

```bash
if output=$(./robot BAD_EVENT 2>&1); then
    status=0
else
    status=$?
fi
```

`2>&1` 将标准错误合并到标准输出，因此错误信息也会被保存。

特别注意下面的写法：

```bash
if ! ./robot BAD_EVENT; then
    status=$?
fi
```

这里的 `$?` 是逻辑取反后的状态，已经丢失了程序原本的非零退出码。

#### 9.8 脚本参数与函数

```bash
print_message()
{
    local message="$1"
    echo "$message"
}

print_message "robot started"
```

常用符号：

| 符号 | 含义 |
|---|---|
| `$0` | 脚本名称 |
| `$1` | 第一个参数 |
| `$2` | 第二个参数 |
| `$#` | 参数数量 |
| `"$@"` | 保持参数边界地展开全部参数 |
| `$?` | 上一条命令的退出状态 |

例如：

```bash
run_case()
{
    local expected="$1"

    shift

    local actual

    actual=$(./robot "$@")

    if [[ "$actual" == "$expected" ]]; then
        echo "PASS"
    else
        echo "FAIL"
        return 1
    fi
}
```

调用：

```bash
run_case "IDLE" START STOP
```

执行 `shift` 后，剩下的参数是 `START STOP`。

#### 9.9 一个容易忽略的路径问题

如果脚本中直接写：

```bash
gcc ../02_fsm/fsm.c -o fsm
```

这个相对路径依赖当前终端所在目录。

更稳妥的方式：

```bash
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

cd "$script_dir"
```

这样从其他目录执行脚本时，也能定位到脚本所在目录。

**立即实践：运行第二部分的例子 5。**

---

### 10. C++ 继承与多态

> 对应示例：`examples/06_sensor/sensor.cpp`

#### 10.1 从机器人的多种传感器开始

假设有两个类：

```cpp
class Imu {
public:
    int read() const
    {
        return 98;
    }
};
```

```cpp
class Encoder {
public:
    int read() const
    {
        return 2048;
    }
};
```

如果只有两个传感器，可以直接调用：

```cpp
Imu imu;
Encoder encoder;

imu.read();
encoder.read();
```

但是随着传感器数量增加，可能需要很多重复逻辑。

我们希望统一处理：

```text
遍历所有传感器
    ↓
获取名称
    ↓
读取采样值
    ↓
打印或分发数据
```

具体如何读取，由各个传感器自己决定。

这就引出了继承与多态。

#### 10.2 基类与派生类

设计抽象接口：

```cpp
class Sensor {
public:
    virtual ~Sensor() = default;

    virtual const char *name() const = 0;
    virtual int read() const = 0;
};
```

定义派生类：

```cpp
class Imu : public Sensor {
public:
    const char *name() const override
    {
        return "IMU";
    }

    int read() const override
    {
        return 98;
    }
};
```

其中：

```cpp
class Imu : public Sensor
```

表示 `Imu` 公有继承 `Sensor`。

一个 `Imu` 对象可以通过 `Sensor` 的引用或指针访问。

#### 10.3 virtual 是什么？

看一个函数：

```cpp
void sample(const Sensor &sensor)
{
    std::cout << sensor.read() << '\n';
}
```

调用：

```cpp
Imu imu;
Encoder encoder;

sample(imu);
sample(encoder);
```

虽然 `sample` 的参数类型都是 `const Sensor &`，运行时调用的 `read()` 可以不同。

这就是运行时多态。

```text
const Sensor &sensor
        │
        ├── 实际对象是 Imu
        │       └── Imu::read()
        │
        └── 实际对象是 Encoder
                └── Encoder::read()
```

常见 C++ 实现使用虚函数表等机制完成动态分派。语言标准规定的是调用行为，具体实现细节由编译器决定。

#### 10.4 什么是纯虚函数？

```cpp
virtual int read() const = 0;
```

末尾的 `= 0` 表示这是纯虚函数。

包含未实现纯虚函数的类是抽象类。

抽象类不能直接实例化：

```cpp
// Sensor sensor;  // 编译错误
```

但可以使用它的指针和引用：

```cpp
Sensor *p = nullptr;
```

派生类需要完成所有仍然为纯虚的接口，才能直接创建对象。

#### 10.5 为什么要写 override？

基类：

```cpp
virtual int read() const = 0;
```

派生类如果错误地写成：

```cpp
int read();
```

就遗漏了 `const`，函数签名并不匹配。

正确写法：

```cpp
int read() const override;
```

`override` 会要求编译器检查该函数是否真的重写了基类虚函数。

写错时，编译器会直接指出问题。

今天的规则：

> 派生类重写虚函数时，始终写 `override`。

#### 10.6 为什么基类需要虚析构函数？

这是今天最重要的 C++ 面试问题之一。

考虑下面的继承关系：

```text
Sensor
   ↑
  Imu
```

`Imu` 可能拥有自己的资源：

- 动态分配的采样缓冲区。
- 文件描述符。
- 驱动连接。
- 其他 RAII 对象。

如果通过 `Sensor *` 删除实际类型为 `Imu` 的对象，在今天使用的普通多态所有权模型中，基类需要有可访问的虚析构函数。

```cpp
virtual ~Sensor() = default;
```

正确的销毁顺序：

```text
Imu 析构
   ↓
Sensor 析构
   ↓
释放对象存储
```

如果基类析构函数没有声明为虚函数，通过基类指针删除派生类对象通常会导致未定义行为。

可能出现资源泄漏，也可能出现其他异常。

即使使用了 `std::unique_ptr<Sensor>`，这个要求仍然存在，因为默认删除器最终仍会通过 `Sensor *` 删除对象。

今天的工程规则：

> 对于用于多态接口、并允许通过基类指针销毁派生对象的基类，提供 public virtual 析构函数。

并非所有 C++ 类都必须使用虚析构函数。例如不支持通过基类指针删除的接口，也可以采用其他明确限制销毁方式的设计。

#### 10.7 避免对象切片

对于可以实例化的基类，如果把派生对象按值复制为基类对象，派生类特有的部分会被舍弃。

这叫对象切片。

在今天的设计中，`Sensor` 本身是抽象类，因此下面的容器无法直接用于保存传感器对象：

```cpp
// std::vector<Sensor> sensors;
```

我们将通过智能指针保存多态对象：

```cpp
std::vector<std::unique_ptr<Sensor>> sensors;
```

---

### 11. C++ 智能指针与 RAII

#### 11.1 从昨天的 RAII 出发

RAII 的基本思想：

- 对象构造时获取资源。
- 对象析构时释放资源。
- 利用作用域和对象生命周期管理资源。

昨天你已经见过：

```cpp
std::vector<int> data(100);
```

离开作用域后，`vector` 会管理自己的资源释放。

今天继续学习专门管理动态对象所有权的智能指针。

#### 11.2 std::unique_ptr

```cpp
#include <memory>

auto p = std::make_unique<int>(42);
```

这里：

- 创建了一个动态分配的 `int` 对象。
- 初始值为 `42`。
- `p` 独占这个对象的所有权。

访问：

```cpp
std::cout << *p << '\n';
```

当 `p` 被销毁时，它会自动释放管理的对象，除非所有权已被转移或显式释放。

#### 11.3 为什么 unique_ptr 不能复制？

错误代码：

```cpp
auto p1 = std::make_unique<int>(42);

// auto p2 = p1;  // 编译错误
```

如果两个独立的所有者都负责销毁同一个对象，就可能发生重复释放。

`std::unique_ptr` 禁止复制。

需要转移所有权时：

```cpp
auto p1 = std::make_unique<int>(42);

auto p2 = std::move(p1);
```

转移后：

```text
p1 → nullptr

p2 → int(42)
```

这里 `std::move` 将表达式转换为可用于移动的形式，实际所有权转移由 `unique_ptr` 的移动构造完成。

使用 `std::move` 时应包含：

```cpp
#include <utility>
```

#### 11.4 使用 unique_ptr 管理传感器

```cpp
std::unique_ptr<Sensor> sensor =
    std::make_unique<Imu>();
```

访问方式：

```cpp
sensor->name();
sensor->read();
```

这里的对象实际类型是 `Imu`，所有者类型是 `std::unique_ptr<Sensor>`。

因此既需要虚函数实现多态，又需要虚析构保证正确销毁。

#### 11.5 使用 vector 统一调度

```cpp
std::vector<std::unique_ptr<Sensor>> sensors;

sensors.push_back(std::make_unique<Imu>());
sensors.push_back(std::make_unique<Encoder>());
```

统一遍历：

```cpp
for (const auto &sensor : sensors) {
    std::cout << sensor->name()
              << ": "
              << sensor->read()
              << '\n';
}
```

逐层理解：

```text
vector
  │
  ├── unique_ptr<Sensor> ──→ Imu 对象
  │
  └── unique_ptr<Sensor> ──→ Encoder 对象
```

为什么使用 `const auto &`？

因为：

- 避免按值复制智能指针。
- 只借用容器中的所有者。
- 避免在遍历时意外转移所有权。

需要注意，`const std::unique_ptr<Sensor> &` 限制的是智能指针本身的修改。它不会自动把指向的传感器变为 `const Sensor`。

今天 `read()` 使用 `const`，因为模拟读取不需要修改对象状态。真实驱动如果需要更新缓存、序列号等，可以根据接口语义使用非 `const` 成员函数。

#### 11.6 unique_ptr 与 shared_ptr

| 特点 | `std::unique_ptr` | `std::shared_ptr` |
|---|---|---|
| 所有权 | 独占 | 共享 |
| 复制 | 禁止 | 允许 |
| 移动 | 支持 | 支持 |
| 对象释放 | 所有者销毁或重置时 | 最后一个共享所有者释放时 |
| 管理成本 | 通常较低 | 需要共享控制块和引用计数 |
| 常见场景 | 管理驱动、设备、模块实例 | 多个模块确实需要共享生命周期 |

`shared_ptr` 示例：

```cpp
auto p1 = std::make_shared<int>(42);
auto p2 = p1;
```

此时两个智能指针共享同一个对象。

不过共享所有权也可能遇到循环引用问题，需要时可以通过 `std::weak_ptr` 打破循环。

今天优先使用 `std::unique_ptr`。

其他模块只需要临时使用对象时，可以传递引用，例如：

```cpp
void sample(const Sensor &sensor);
```

#### 11.7 实时系统中的智能指针

智能指针解决了很多资源生命周期管理问题，但动态分配本身仍然有成本。

机器人软件中一种常见的组织方式：

```text
初始化阶段
  ├── 创建传感器对象
  ├── 分配缓冲区
  └── 注册回调

周期运行阶段
  ├── 遍历已有传感器
  ├── 读取数据
  └── 处理状态事件

退出阶段
  └── 自动释放资源
```

尽量避免在时间敏感的周期中反复创建和销毁动态对象。

今天示例展示的是顺序遍历调度。它没有实现实时线程、固定周期或者操作系统层面的实时调度。

**立即实践：运行第二部分的例子 6。**

---

### 12. 把今天的知识串起来

C 语言的回调和 C++ 的多态有一个共同目标：让上层模块能够调用统一接口，同时允许不同的具体实现。

| 设计问题 | C 实现 | C++ 实现 |
|---|---|---|
| 保存行为 | 函数指针 | 虚函数 |
| 保存上下文 | `void *user_data` | 对象的成员变量 |
| 统一接口 | `typedef` 定义函数签名 | 抽象基类 |
| 调用具体实现 | 调用函数指针 | 虚函数动态分派 |
| 管理生命周期 | 明确申请和释放责任 | RAII、智能指针 |
| 批量管理对象 | 结构体数组 | `std::vector` |

你可以把今天的课程理解为一个小型机器人软件架构：

```text
              传感器调度器（C++）
                      │
             读取 IMU、编码器
                      │
                判断异常事件
                      ↓
                状态机（C）
                      │
                 状态变化
                      ↓
              回调通知其他模块
                 ┌────┴────┐
                 ↓         ↓
              日志模块   控制模块

          Makefile 负责构建
          Bash 负责自动验证
          ASan/LSan 负责检查内存错误
```

今天通过两个独立作业掌握这些模块。C/C++ 混合链接和真正的跨线程通信留待后续学习。

---

## ② 例子

以下示例均包含完整源码、编译方式和预期输出。

建议采用下面的学习顺序：

1. 阅读代码。
2. 不运行程序，先预测输出。
3. 编译运行。
4. 对比预测和实际输出。
5. 修改一个参数或一条规则，再次运行。

---

### 例子 1：函数指针与温度报警回调

**文件：`/home/jim/maya/work/day03/examples/01_callback/callback.c`**

#### 完整代码

```c
#include <stdio.h>

typedef int (*Operation)(int, int);

typedef void (*AlarmCallback)(int temperature, void *user_data);

typedef struct {
    int threshold;
    AlarmCallback callback;
    void *user_data;
} Monitor;

typedef struct {
    int alarm_count;
} Statistics;

static int add(int a, int b)
{
    return a + b;
}

static int multiply(int a, int b)
{
    return a * b;
}

static void register_alarm(
    Monitor *monitor,
    AlarmCallback callback,
    void *user_data
)
{
    monitor->callback = callback;
    monitor->user_data = user_data;
}

static void print_alarm(int temperature, void *user_data)
{
    Statistics *stats = user_data;

    if (stats == NULL) {
        return;
    }

    ++stats->alarm_count;

    printf(
        "[ALARM] temperature=%d count=%d\n",
        temperature,
        stats->alarm_count
    );
}

static void check_temperature(
    const Monitor *monitor,
    int temperature
)
{
    printf("[SAMPLE] temperature=%d\n", temperature);

    if (temperature >= monitor->threshold &&
        monitor->callback != NULL) {
        monitor->callback(temperature, monitor->user_data);
    }
}

int main(void)
{
    Operation op = add;

    printf("add=%d\n", op(3, 5));

    op = multiply;

    printf("multiply=%d\n", op(3, 5));

    Monitor monitor = {
        .threshold = 80,
        .callback = NULL,
        .user_data = NULL
    };

    Statistics stats = {0};

    register_alarm(&monitor, print_alarm, &stats);

    check_temperature(&monitor, 65);
    check_temperature(&monitor, 80);
    check_temperature(&monitor, 91);

    register_alarm(&monitor, NULL, NULL);

    check_temperature(&monitor, 95);

    printf("total alarms=%d\n", stats.alarm_count);

    return 0;
}
```

#### 编译运行

```bash
cd /home/jim/maya/work/day03/examples/01_callback/

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    callback.c -o callback

./callback
```

#### 预期输出

```text
add=8
multiply=15
[SAMPLE] temperature=65
[SAMPLE] temperature=80
[ALARM] temperature=80 count=1
[SAMPLE] temperature=91
[ALARM] temperature=91 count=2
[SAMPLE] temperature=95
total alarms=2
```

#### 重点观察

为什么温度 `95` 没有触发报警？

因为此前执行了：

```c
register_alarm(&monitor, NULL, NULL);
```

回调已经取消注册。

为什么 `stats.alarm_count` 可以在回调内部修改？

因为注册时传入的是 `stats` 的地址，回调通过这个地址访问同一个对象。

#### 随堂练习

尝试完成以下修改：

1. 将报警阈值改为 `90`。
2. 增加一个只记录温度、不打印报警信息的回调函数。
3. 在程序运行过程中切换回调函数。
4. 预测回调被调用多少次，并验证。

---

### 例子 2：机器人状态机

**文件：`/home/jim/maya/work/day03/examples/02_fsm/fsm.c`**

这个示例先单独实现状态机和命令行事件解析。

作业 A 需要你进一步完成多文件拆分、回调注册、上下文管理与自动化测试。

#### 完整代码

```c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    IDLE,
    RUNNING,
    FAULT,
    RECOVERY
} RobotState;

typedef enum {
    EVENT_START,
    EVENT_STOP,
    EVENT_ERROR,
    EVENT_RESET,
    EVENT_READY
} RobotEvent;

static const char *state_name(RobotState state)
{
    switch (state) {
    case IDLE:
        return "IDLE";

    case RUNNING:
        return "RUNNING";

    case FAULT:
        return "FAULT";

    case RECOVERY:
        return "RECOVERY";

    default:
        return "UNKNOWN";
    }
}

static bool parse_event(const char *text, RobotEvent *event)
{
    if (strcmp(text, "START") == 0) {
        *event = EVENT_START;
    } else if (strcmp(text, "STOP") == 0) {
        *event = EVENT_STOP;
    } else if (strcmp(text, "ERROR") == 0) {
        *event = EVENT_ERROR;
    } else if (strcmp(text, "RESET") == 0) {
        *event = EVENT_RESET;
    } else if (strcmp(text, "READY") == 0) {
        *event = EVENT_READY;
    } else {
        return false;
    }

    return true;
}

static bool handle_event(RobotState *state, RobotEvent event)
{
    RobotState next = *state;

    switch (*state) {
    case IDLE:
        if (event == EVENT_START) {
            next = RUNNING;
        } else if (event == EVENT_ERROR) {
            next = FAULT;
        }
        break;

    case RUNNING:
        if (event == EVENT_STOP) {
            next = IDLE;
        } else if (event == EVENT_ERROR) {
            next = FAULT;
        }
        break;

    case FAULT:
        if (event == EVENT_RESET) {
            next = RECOVERY;
        }
        break;

    case RECOVERY:
        if (event == EVENT_READY) {
            next = IDLE;
        } else if (event == EVENT_ERROR) {
            next = FAULT;
        }
        break;

    default:
        return false;
    }

    if (next == *state) {
        return false;
    }

    *state = next;

    return true;
}

int main(int argc, char *argv[])
{
    RobotState state = IDLE;

    printf("INITIAL %s\n", state_name(state));

    for (int i = 1; i < argc; ++i) {
        RobotEvent event;

        if (!parse_event(argv[i], &event)) {
            fprintf(stderr, "UNKNOWN %s\n", argv[i]);
            return 2;
        }

        RobotState old_state = state;

        if (handle_event(&state, event)) {
            printf(
                "%s -> %s\n",
                state_name(old_state),
                state_name(state)
            );
        } else {
            printf(
                "REJECT %s at %s\n",
                argv[i],
                state_name(state)
            );
        }
    }

    printf("FINAL %s\n", state_name(state));

    return 0;
}
```

#### 编译

```bash
cd /home/jim/maya/work/day03/examples/02_fsm/

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    fsm.c -o fsm
```

#### 测试 1：正常启停

```bash
./fsm START STOP
```

预期输出：

```text
INITIAL IDLE
IDLE -> RUNNING
RUNNING -> IDLE
FINAL IDLE
```

#### 测试 2：故障和恢复

```bash
./fsm START ERROR RESET READY
```

预期输出：

```text
INITIAL IDLE
IDLE -> RUNNING
RUNNING -> FAULT
FAULT -> RECOVERY
RECOVERY -> IDLE
FINAL IDLE
```

#### 测试 3：故障状态禁止启动

```bash
./fsm START ERROR START
```

预期输出：

```text
INITIAL IDLE
IDLE -> RUNNING
RUNNING -> FAULT
REJECT START at FAULT
FINAL FAULT
```

#### 测试 4：恢复过程中再次发生故障

```bash
./fsm ERROR RESET ERROR
```

预期输出：

```text
INITIAL IDLE
IDLE -> FAULT
FAULT -> RECOVERY
RECOVERY -> FAULT
FINAL FAULT
```

#### 测试 5：未知输入

```bash
./fsm JUMP
echo "$?"
```

预期标准输出：

```text
INITIAL IDLE
```

预期标准错误：

```text
UNKNOWN JUMP
```

预期退出码：

```text
2
```

标准输出和标准错误在重定向后可能因缓冲机制出现不同的显示顺序，因此自动化测试应根据需要分别捕获。

#### 重点观察

程序区分了两类异常输入。

| 输入情况 | 示例 | 处理方式 |
|---|---|---|
| 已知事件，但当前状态不允许 | `FAULT` 收到 `START` | 拒绝，继续处理，最终退出码为 0 |
| 无法识别的事件名称 | `JUMP` | 打印错误，立即返回 2 |

这样的约定让脚本能够区分业务规则拒绝和命令行输入错误。

#### 随堂练习

先在纸上写出下列命令的结果，再实际执行。

```bash
./fsm
./fsm START START STOP
./fsm STOP RESET READY
./fsm ERROR RESET START READY
./fsm START ERROR ERROR RESET READY START
```

---

### 例子 3：动态内存与安全日志格式化

**文件：`/home/jim/maya/work/day03/examples/03_memory/memory.c`**

#### 完整代码

```c
#include <stdio.h>
#include <stdlib.h>

static int build_log(
    char *buffer,
    size_t capacity,
    const char *name,
    int value
)
{
    return snprintf(
        buffer,
        capacity,
        "sensor=%s value=%d",
        name,
        value
    );
}

static void show_log(
    char *buffer,
    size_t capacity,
    const char *name,
    int value
)
{
    int n = build_log(buffer, capacity, name, value);

    if (n < 0) {
        puts("FORMAT ERROR");
        return;
    }

    if ((size_t)n >= capacity) {
        printf(
            "TRUNCATED required=%d capacity=%zu\n",
            n,
            capacity
        );
        return;
    }

    printf("LOG %s\n", buffer);
}

int main(void)
{
    const size_t count = 4;

    int *samples = malloc(count * sizeof *samples);

    if (samples == NULL) {
        fputs("malloc failed\n", stderr);
        return 1;
    }

    int *errors = calloc(count, sizeof *errors);

    if (errors == NULL) {
        fputs("calloc failed\n", stderr);
        free(samples);
        return 1;
    }

    for (size_t i = 0; i < count; ++i) {
        samples[i] = (int)(i + 1) * 10;
    }

    for (size_t i = 0; i < count; ++i) {
        printf(
            "sample[%zu]=%d errors[%zu]=%d\n",
            i,
            samples[i],
            i,
            errors[i]
        );
    }

    char normal_buffer[64];
    char small_buffer[12];

    show_log(
        normal_buffer,
        sizeof normal_buffer,
        "IMU",
        123
    );

    show_log(
        small_buffer,
        sizeof small_buffer,
        "IMU",
        123
    );

    free(errors);
    errors = NULL;

    free(samples);
    samples = NULL;

    puts("memory released");

    return 0;
}
```

#### 编译运行

```bash
cd /home/jim/maya/work/day03/examples/03_memory/

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    memory.c -o memory

./memory
```

#### 预期输出

```text
sample[0]=10 errors[0]=0
sample[1]=20 errors[1]=0
sample[2]=30 errors[2]=0
sample[3]=40 errors[3]=0
LOG sensor=IMU value=123
TRUNCATED required=20 capacity=12
memory released
```

#### 使用 ASan 再检查一次

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address \
    -fno-omit-frame-pointer \
    memory.c -o memory_asan

ASAN_OPTIONS=detect_leaks=1 ./memory_asan
```

预期输出与普通版本相同，且没有 Sanitizer 错误报告。

#### 重点观察 1：错误路径也要释放内存

```c
if (errors == NULL) {
    fputs("calloc failed\n", stderr);
    free(samples);
    return 1;
}
```

如果第二次分配失败，第一次成功申请的 `samples` 仍然需要释放。

很多真实的内存泄漏都隐藏在错误处理路径中。

#### 重点观察 2：容量和内容长度不同

字符串：

```text
sensor=IMU value=123
```

内容长度为 20 字节。

要完整保存为 C 字符串，需要至少 21 字节空间。

#### 随堂练习

依次把 `small_buffer` 的容量改成：

```c
char small_buffer[20];
```

以及：

```c
char small_buffer[21];
```

预测哪一个可以完整保存日志。

然后使用实际输出验证。

---

### 例子 4：亲手抓出内存泄漏和 Use-After-Free

**文件：`/home/jim/maya/work/day03/examples/04_sanitizer/memory_bug.c`**

> 本示例故意包含两个运行时内存错误，仅用于本地教学实验。请在开启 Sanitizer 的情况下分别执行两个模式。

#### 完整代码

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void release_buffer(int *buffer)
{
    free(buffer);
}

static int run_leak(void)
{
    unsigned char *buffer = malloc(64);

    if (buffer == NULL) {
        fputs("allocation failed\n", stderr);
        return 1;
    }

    buffer[0] = 42;

    printf("leak sample=%u\n", (unsigned int)buffer[0]);

    return 0;
}

static int run_uaf(void)
{
    int *buffer = malloc(4 * sizeof *buffer);

    if (buffer == NULL) {
        fputs("allocation failed\n", stderr);
        return 1;
    }

    buffer[0] = 2026;

    release_buffer(buffer);

    printf("uaf sample=%d\n", buffer[0]);

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s leak|uaf\n", argv[0]);
        return 2;
    }

    if (strcmp(argv[1], "leak") == 0) {
        return run_leak();
    }

    if (strcmp(argv[1], "uaf") == 0) {
        return run_uaf();
    }

    fprintf(stderr, "Unknown mode: %s\n", argv[1]);

    return 2;
}
```

#### 第一步：编译

```bash
cd /home/jim/maya/work/day03/examples/04_sanitizer/

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address \
    -fno-omit-frame-pointer \
    memory_bug.c -o memory_bug
```

这里使用独立释放函数模拟跨函数的对象生命周期管理。

即使编译器没有给出警告，运行时检查仍能发现问题。

#### 第二步：运行内存泄漏模式

```bash
ASAN_OPTIONS=detect_leaks=1 ./memory_bug leak
```

预期报告包含以下关键内容：

```text
ERROR: LeakSanitizer: detected memory leaks

Direct leak of 64 byte(s) in 1 object(s) allocated from:
    ...
    ... run_leak ...
    ...

SUMMARY: AddressSanitizer: 64 byte(s) leaked in 1 allocation(s).
```

实际报告中的地址、进程号、行号和部分文字可能不同。

观察退出码：

```bash
echo "$?"
```

默认检测配置下，应为非零。

#### 第三步：运行 UAF 模式

```bash
ASAN_OPTIONS=detect_leaks=1 ./memory_bug uaf
```

预期报告包含：

```text
ERROR: AddressSanitizer: heap-use-after-free

READ of size 4
    ...
    ... run_uaf ...

freed by thread T0 here:
    ...
    ... release_buffer ...

previously allocated by thread T0 here:
    ...
    ... run_uaf ...

SUMMARY: AddressSanitizer: heap-use-after-free ...
```

重点找到 `run_uaf()` 和 `release_buffer()` 对应的源码行。

#### 第四步：保存错误报告

```bash
ASAN_OPTIONS=detect_leaks=1 \
    ./memory_bug leak > leak.before.log 2>&1
```

```bash
ASAN_OPTIONS=detect_leaks=1 \
    ./memory_bug uaf > uaf.before.log 2>&1
```

查看报告：

```bash
cat leak.before.log
cat uaf.before.log
```

只筛选关键内容：

```bash
grep -nE 'ERROR:|SUMMARY:|memory_bug.c:' leak.before.log

grep -nE 'ERROR:|SUMMARY:|memory_bug.c:' uaf.before.log
```

以上命令适合在普通交互式终端逐条执行。如果将它们放入启用了 `set -e` 的脚本，需要使用前面学过的 `if` 结构捕获预期非零退出码。

#### 第五步：单独体验 LSan

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=leak \
    memory_bug.c -o memory_lsan

./memory_lsan leak
```

预期看到：

```text
ERROR: LeakSanitizer: detected memory leaks
```

单独使用 LSan 时，不要指望它完成 ASan 的全部非法访问检查。

#### 现在先不要修改原文件

把下面两道题写进笔记：

1. `run_leak()` 在哪条路径上失去了对动态内存的管理？
2. `run_uaf()` 中，数据的最后一次合法访问应该安排在什么时间？

作业 B 会要求你独立完成修复。

---

### 例子 5：Bash 一键编译和自动化测试

**文件：`/home/jim/maya/work/day03/examples/05_shell/run_tests.sh`**

这个脚本会直接编译例子 2 的 `fsm.c`，并自动执行多组测试。

#### 完整代码

```bash
#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

cd "$script_dir"

source_file="../02_fsm/fsm.c"
program="./fsm_test"

passed=0
failed=0

echo "[BUILD] compiling fsm.c"

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    "$source_file" -o "$program"

run_case()
{
    local name="$1"
    local expected_status="$2"
    local expected_output="$3"

    shift 3

    local actual
    local status

    if actual=$("$program" "$@" 2>&1); then
        status=0
    else
        status=$?
    fi

    if [[ "$status" -eq "$expected_status" &&
          "$actual" == "$expected_output" ]]; then
        printf '[PASS] %s\n' "$name"
        passed=$((passed + 1))
    else
        printf '[FAIL] %s\n' "$name"

        printf 'Expected exit: %s\n' "$expected_status"
        printf 'Actual exit:   %s\n' "$status"

        printf 'Expected output:\n%s\n' "$expected_output"
        printf 'Actual output:\n%s\n' "$actual"

        failed=$((failed + 1))
    fi
}

run_case \
    "initial state" \
    0 \
    $'INITIAL IDLE\nFINAL IDLE'

run_case \
    "start and stop" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nRUNNING -> IDLE\nFINAL IDLE' \
    START STOP

run_case \
    "fault and recovery" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nRUNNING -> FAULT\nFAULT -> RECOVERY\nRECOVERY -> IDLE\nFINAL IDLE' \
    START ERROR RESET READY

run_case \
    "reject start in fault" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nRUNNING -> FAULT\nREJECT START at FAULT\nFINAL FAULT' \
    START ERROR START

run_case \
    "fault during recovery" \
    0 \
    $'INITIAL IDLE\nIDLE -> FAULT\nFAULT -> RECOVERY\nRECOVERY -> FAULT\nFINAL FAULT' \
    ERROR RESET ERROR

run_case \
    "reject duplicate start" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nREJECT START at RUNNING\nFINAL RUNNING' \
    START START

if unknown_output=$("$program" JUMP 2>&1 >/dev/null); then
    unknown_status=0
else
    unknown_status=$?
fi

if [[ "$unknown_status" -eq 2 &&
      "$unknown_output" == "UNKNOWN JUMP" ]]; then
    echo "[PASS] unknown event"
    passed=$((passed + 1))
else
    echo "[FAIL] unknown event"
    printf 'Exit: %s\n' "$unknown_status"
    printf 'Error: %s\n' "$unknown_output"
    failed=$((failed + 1))
fi

printf 'SUMMARY passed=%d failed=%d\n' "$passed" "$failed"

if [[ "$failed" -ne 0 ]]; then
    exit 1
fi

exit 0
```

#### 执行脚本

```bash
cd /home/jim/maya/work/day03/examples/05_shell/

chmod +x run_tests.sh

./run_tests.sh
```

#### 预期输出

```text
[BUILD] compiling fsm.c
[PASS] initial state
[PASS] start and stop
[PASS] fault and recovery
[PASS] reject start in fault
[PASS] fault during recovery
[PASS] reject duplicate start
[PASS] unknown event
SUMMARY passed=7 failed=0
```

查看脚本退出码：

```bash
echo "$?"
```

预期输出：

```text
0
```

#### 知识补充 1：多行字符串

```bash
$'INITIAL IDLE\nFINAL IDLE'
```

是 Bash 支持的一种字符串写法。

`\n` 会被解析为实际的换行符。

因此能够与程序产生的多行输出进行比较。

#### 知识补充 2：为什么未知事件单独检查？

```bash
"$program" JUMP 2>&1 >/dev/null
```

Shell 按顺序处理重定向。

这里先让标准错误指向原本用于捕获输出的位置，再将标准输出重定向到 `/dev/null`。

结果是只捕获标准错误，避免普通输出和错误输出因缓冲机制产生顺序差异。

如果只想把两种输出一起保存到文件，常见写法是：

```bash
./fsm_test JUMP > result.log 2>&1
```

#### 知识补充 3：为什么计数不用 `((passed++))`？

启用 `set -e` 时：

```bash
((passed++))
```

在原值为 `0` 时，算术表达式的退出状态可能为非零，从而导致脚本提前退出。

今天统一使用：

```bash
passed=$((passed + 1))
```

#### 随堂练习：验证脚本真的能够发现错误

临时将第一组测试中的：

```bash
$'INITIAL IDLE\nFINAL IDLE'
```

改为：

```bash
$'INITIAL IDLE\nFINAL RUNNING'
```

重新执行脚本。

预期：

```text
[FAIL] initial state
...
SUMMARY passed=6 failed=1
```

脚本退出码应为 `1`。

然后恢复正确的预期输出，再运行一次，确认全部通过。

一个自动化测试脚本也需要验证它自身的失败路径。

---

### 例子 6：C++ 多态传感器调度器

**文件：`/home/jim/maya/work/day03/examples/06_sensor/sensor.cpp`**

这个例子展示：

- 抽象基类。
- 纯虚函数。
- `override`。
- 虚析构函数。
- `std::unique_ptr`。
- `std::move`。
- `std::vector`。
- 统一遍历传感器。

#### 完整代码

```cpp
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

class Sensor {
public:
    virtual ~Sensor() = default;

    virtual const char *name() const = 0;

    virtual int read() const = 0;
};

class Imu final : public Sensor {
public:
    const char *name() const override
    {
        return "IMU";
    }

    int read() const override
    {
        return 98;
    }
};

class Encoder final : public Sensor {
public:
    const char *name() const override
    {
        return "ENCODER";
    }

    int read() const override
    {
        return 2048;
    }
};

static void sample_sensor(const Sensor &sensor)
{
    std::cout << sensor.name()
              << " value="
              << sensor.read()
              << '\n';
}

int main()
{
    std::vector<std::unique_ptr<Sensor>> sensors;

    sensors.reserve(2);

    auto imu = std::make_unique<Imu>();

    sensors.push_back(std::move(imu));

    if (!imu) {
        std::cout << "IMU ownership transferred\n";
    }

    sensors.push_back(std::make_unique<Encoder>());

    std::cout << "sensor count=" << sensors.size() << '\n';

    for (int round = 1; round <= 2; ++round) {
        std::cout << "round=" << round << '\n';

        for (const auto &sensor : sensors) {
            sample_sensor(*sensor);
        }
    }

    std::cout << "shutdown\n";

    return 0;
}
```

#### 编译运行

```bash
cd /home/jim/maya/work/day03/examples/06_sensor/

g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 \
    sensor.cpp -o sensor

./sensor
```

#### 预期输出

```text
IMU ownership transferred
sensor count=2
round=1
IMU value=98
ENCODER value=2048
round=2
IMU value=98
ENCODER value=2048
shutdown
```

#### 使用 ASan 和 LSan 检查

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address \
    -fno-omit-frame-pointer \
    sensor.cpp -o sensor_asan

ASAN_OPTIONS=detect_leaks=1 ./sensor_asan
```

预期正常退出，没有内存错误报告。

#### 逐行理解

##### 1. 为什么使用 reserve？

```cpp
sensors.reserve(2);
```

提前为两个容器元素准备容量。

在这次构建过程中，后续插入两个智能指针不需要再次扩展这个 `vector` 的底层存储。

传感器对象本身仍由 `make_unique` 单独创建。

##### 2. 为什么使用 std::move？

```cpp
auto imu = std::make_unique<Imu>();

sensors.push_back(std::move(imu));
```

最初，局部变量 `imu` 拥有传感器对象。

插入容器后，所有权转移给容器中的智能指针。

原来的 `imu` 变为空，可以重新赋值，但不能再直接解引用。

##### 3. 为什么调用 `sample_sensor(*sensor)`？

```cpp
for (const auto &sensor : sensors) {
    sample_sensor(*sensor);
}
```

其中：

- `sensor` 是对智能指针的引用。
- `*sensor` 获得它管理的传感器对象。
- `sample_sensor` 使用 `const Sensor &` 借用对象。
- `read()` 通过虚函数机制调用具体的派生类实现。

##### 4. 为什么整个程序没有 delete？

因为所有传感器对象都有明确的拥有者。

当 `main` 结束：

```text
sensors 析构
    ↓
容器元素 unique_ptr 析构
    ↓
通过虚析构机制销毁传感器对象
    ↓
释放相关存储
```

##### 5. final 是什么？

```cpp
class Imu final : public Sensor
```

表示不允许其他类继续继承 `Imu`。

这里使用 `final` 是为了表达该具体模拟传感器的继承层次到此结束。

`final` 与 `override` 是两个不同的概念。

#### 随堂实验 1：观察析构顺序

临时在 `Imu` 的 `public` 区域加入：

```cpp
~Imu() override
{
    std::cout << "~Imu\n";
}
```

在 `Encoder` 中加入：

```cpp
~Encoder() override
{
    std::cout << "~Encoder\n";
}
```

把 `Sensor` 中的默认虚析构函数改为：

```cpp
virtual ~Sensor()
{
    std::cout << "~Sensor\n";
}
```

重新编译运行。

观察：

- 程序打印 `shutdown` 后开始对象销毁。
- 每个派生对象都会先执行自己的析构，再执行对应的基类析构。
- 不要把多个不同容器元素之间的销毁先后顺序写成程序依赖。

#### 随堂实验 2：添加力传感器

尝试独立编写：

```cpp
class ForceSensor final : public Sensor {
    // 自行完成
};
```

要求：

- `name()` 返回 `"FORCE"`。
- `read()` 返回 `500`。
- 使用 `std::make_unique` 加入容器。
- 把 `reserve(2)` 调整为 `reserve(3)`。
- 不修改 `sample_sensor()` 的逻辑。

如果能够做到，说明你已经理解了统一接口的实际价值。

---

### 例子 7：今天的快速检查清单

完成六个示例后，尝试不看教材执行以下检查。

```bash
cd /home/jim/maya/work/day03/examples/01_callback/
./callback
```

```bash
cd /home/jim/maya/work/day03/examples/02_fsm/
./fsm START ERROR RESET READY
```

```bash
cd /home/jim/maya/work/day03/examples/03_memory/
ASAN_OPTIONS=detect_leaks=1 ./memory_asan
```

```bash
cd /home/jim/maya/work/day03/examples/05_shell/
./run_tests.sh
```

```bash
cd /home/jim/maya/work/day03/examples/06_sensor/
ASAN_OPTIONS=detect_leaks=1 ./sensor_asan
```

逐项确认：

- [ ] 温度报警回调触发次数为 2。
- [ ] 状态机能够从运行进入故障，再恢复到空闲。
- [ ] 动态内存示例正常退出。
- [ ] 能识别被截断的日志。
- [ ] 已分别看到泄漏报告和 UAF 报告。
- [ ] 自动化测试全部通过。
- [ ] 传感器调度器能够统一读取两类传感器。
- [ ] 能解释所有传感器对象由谁释放。

全部完成后进入独立作业。

---

## ③ 作业

今天的作业分为两个工程。

| 作业 | 内容 | 建议时间 | 难度 |
|---|---|---:|---|
| A | C 机器人状态机与自动化测试 | 60 分钟 | ★★★☆☆ |
| B | 内存错误修复与 C++ 传感器调度器 | 50 分钟 | ★★★★☆ |

允许查阅前面的语法和编译命令。

建议第一次实现时不要整段复制示例。优先自己写接口、组织文件和设计测试。

以下内容提供需求、接口建议和验收方法，完整作业实现由你独立完成。

---

### 作业 A：机器人状态机与回调通知系统

**工作目录：`/home/jim/maya/work/day03/homework/A_robot_fsm/`**

#### A.1 项目背景

你负责实现一个机器人运行状态管理模块。

其他模块可以向状态机提交事件，并通过注册回调获得状态变化通知。

程序需要支持命令行输入、非法事件处理、状态变化计数，以及自动化回归测试。

#### A.2 工程目录

```text
A_robot_fsm/
├── robot.h
├── robot.c
├── main.c
├── Makefile
└── run_tests.sh
```

创建目录和空文件：

```bash
mkdir -p /home/jim/maya/work/day03/homework/A_robot_fsm/

cd /home/jim/maya/work/day03/homework/A_robot_fsm/

touch robot.h robot.c main.c Makefile run_tests.sh
```

#### A.3 文件职责

| 文件 | 职责 |
|---|---|
| `robot.h` | 状态、事件、结构体、回调类型、函数声明 |
| `robot.c` | 状态机逻辑、回调注册、状态名称转换 |
| `main.c` | 命令行参数解析、日志回调、统计输出 |
| `Makefile` | 编译、链接、清理、检测版本构建 |
| `run_tests.sh` | 自动构建并执行多组测试 |

约束：

- `robot.c` 中不直接打印业务日志。
- 状态变化日志由 `main.c` 注册的回调负责。
- 不使用全局变量保存机器人状态或回调计数。
- 不允许在 `.c` 文件中直接包含另一个 `.c` 文件。
- 头文件必须有防止重复包含的机制。

#### A.4 第一级：完成数据结构与接口

建议在 `robot.h` 中设计以下类型。

```c
typedef enum {
    IDLE,
    RUNNING,
    FAULT,
    RECOVERY
} RobotState;
```

```c
typedef enum {
    EVENT_START,
    EVENT_STOP,
    EVENT_ERROR,
    EVENT_RESET,
    EVENT_READY
} RobotEvent;
```

```c
typedef void (*StateCallback)(
    RobotState old_state,
    RobotState new_state,
    void *user_data
);
```

```c
typedef struct {
    RobotState state;
    StateCallback callback;
    void *user_data;
} Robot;
```

至少提供下面四个函数：

```c
void robot_init(Robot *robot);
```

```c
void robot_register_callback(
    Robot *robot,
    StateCallback callback,
    void *user_data
);
```

```c
bool robot_handle_event(
    Robot *robot,
    RobotEvent event
);
```

```c
const char *robot_state_name(RobotState state);
```

需要自行决定包含哪些标准头文件。

接口约定：

- `robot_init()` 初始化为 `IDLE`，回调和上下文初始化为空。
- `robot_register_callback()` 保存回调和用户上下文。
- 传入空回调时允许取消注册。
- `robot_handle_event()` 合法转移返回 `true`，否则返回 `false`。
- `robot_handle_event(NULL, event)` 应安全返回 `false`。
- `robot_state_name()` 对未知状态返回 `"UNKNOWN"`。

建议其他接收 `Robot *` 的接口也进行空指针检查。

#### A.5 第二级：独立实现完整状态转移

严格实现下面的需求表。

| 当前状态 | START | STOP | ERROR | RESET | READY |
|---|---|---|---|---|---|
| IDLE | RUNNING | 拒绝 | FAULT | 拒绝 | 拒绝 |
| RUNNING | 拒绝 | IDLE | FAULT | 拒绝 | 拒绝 |
| FAULT | 拒绝 | 拒绝 | 拒绝 | RECOVERY | 拒绝 |
| RECOVERY | 拒绝 | 拒绝 | FAULT | 拒绝 | IDLE |

要求：

1. 初始化后当前状态固定为 `IDLE`。
2. 合法事件修改状态。
3. 每次合法转移恰好触发一次已注册的回调。
4. 拒绝事件不修改状态。
5. 拒绝事件不触发回调。
6. 未注册回调时，合法状态变化仍然允许发生。
7. 先完成状态更新，再执行回调。

#### A.6 第三级：注册日志回调和状态变化统计

在 `main.c` 定义一个上下文结构体。

例如：

```c
typedef struct {
    unsigned int transitions;
} Statistics;
```

设计一个回调函数：

```c
static void on_state_change(
    RobotState old_state,
    RobotState new_state,
    void *user_data
);
```

它需要完成两项工作：

1. 将 `transitions` 增加 1。
2. 生成并输出状态变化日志。

日志格式规定为：

```text
CHANGE IDLE -> RUNNING
```

必须使用 `snprintf` 生成状态变化日志，并检查它的返回值。

建议使用：

```c
char line[64];
```

用于保存日志。

如果格式化失败或者内容被截断，应打印明确的错误信息，不能把截断后的日志当作正常日志输出。

#### A.7 第四级：实现命令行接口

程序名统一为：

```text
robot
```

支持命令：

```bash
./robot START STOP ERROR RESET READY
```

具体约定如下。

**初始输出**

```text
INITIAL IDLE
```

**合法状态转移**

```text
CHANGE IDLE -> RUNNING
```

**拒绝事件**

```text
REJECT START at FAULT
```

**最终统计**

```text
FINAL IDLE transitions=2
```

**未知事件**

向标准错误输出：

```text
UNKNOWN JUMP
```

立即返回退出码 `2`，不打印 `FINAL`。

正常处理完所有已知事件后返回 `0`，即使其中存在被业务规则拒绝的事件。

#### A.8 手动验收用例

##### 测试 A1：空输入

```bash
./robot
```

预期输出：

```text
INITIAL IDLE
FINAL IDLE transitions=0
```

##### 测试 A2：正常启停

```bash
./robot START STOP
```

预期输出：

```text
INITIAL IDLE
CHANGE IDLE -> RUNNING
CHANGE RUNNING -> IDLE
FINAL IDLE transitions=2
```

##### 测试 A3：完整故障恢复

```bash
./robot START ERROR RESET READY
```

预期输出：

```text
INITIAL IDLE
CHANGE IDLE -> RUNNING
CHANGE RUNNING -> FAULT
CHANGE FAULT -> RECOVERY
CHANGE RECOVERY -> IDLE
FINAL IDLE transitions=4
```

##### 测试 A4：故障状态拒绝启动

```bash
./robot ERROR START
```

预期输出：

```text
INITIAL IDLE
CHANGE IDLE -> FAULT
REJECT START at FAULT
FINAL FAULT transitions=1
```

##### 测试 A5：重复启动

```bash
./robot START START STOP
```

预期输出：

```text
INITIAL IDLE
CHANGE IDLE -> RUNNING
REJECT START at RUNNING
CHANGE RUNNING -> IDLE
FINAL IDLE transitions=2
```

##### 测试 A6：恢复时再次故障

```bash
./robot START ERROR RESET ERROR
```

预期输出：

```text
INITIAL IDLE
CHANGE IDLE -> RUNNING
CHANGE RUNNING -> FAULT
CHANGE FAULT -> RECOVERY
CHANGE RECOVERY -> FAULT
FINAL FAULT transitions=4
```

##### 测试 A7：全部事件被拒绝

```bash
./robot STOP RESET READY
```

预期输出：

```text
INITIAL IDLE
REJECT STOP at IDLE
REJECT RESET at IDLE
REJECT READY at IDLE
FINAL IDLE transitions=0
```

##### 测试 A8：未知事件

```bash
./robot JUMP
echo "$?"
```

预期标准输出：

```text
INITIAL IDLE
```

预期标准错误：

```text
UNKNOWN JUMP
```

预期退出码：

```text
2
```

#### A.9 第五级：编写 Makefile

必须支持：

```bash
make
```

生成普通可执行文件：

```text
robot
```

支持：

```bash
make asan
```

生成：

```text
robot_asan
```

支持：

```bash
make clean
```

清理生成的可执行文件与目标文件。

编译参数必须包含：

```makefile
CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -g -O0
```

检测参数：

```makefile
SANFLAGS := -fsanitize=address -fno-omit-frame-pointer
```

建议采用下面的目标依赖关系：

```text
robot
  ├── main.o
  │     ├── main.c
  │     └── robot.h
  └── robot.o
        ├── robot.c
        └── robot.h
```

注意两点：

1. Makefile 命令前需要使用真正的 Tab 字符。
2. 检测版本要对源文件进行带检测参数的编译，同时在链接阶段加入相应参数。

可以让 `robot_asan` 直接使用两个 `.c` 文件一次性编译链接，避免复用未插入检测代码的普通目标文件。

#### A.10 第六级：编写自动化测试脚本

文件：

```text
run_tests.sh
```

必须包含：

```bash
#!/usr/bin/env bash
set -euo pipefail
```

脚本要求：

1. 能从其他工作目录执行。
2. 使用 `make` 构建普通版本。
3. 自动运行 A1 至 A8 共 8 组测试。
4. 正常用例检查完整输出和退出码。
5. 未知事件检查标准错误及退出码 `2`。
6. 每组测试打印 `[PASS]` 或 `[FAIL]`。
7. 最后输出通过数和失败数。
8. 任意测试失败时，脚本最终返回非零。
9. 全部通过时，脚本返回 `0`。

建议输出：

```text
[PASS] A1 initial
[PASS] A2 start-stop
[PASS] A3 recovery
[PASS] A4 reject-start
[PASS] A5 duplicate-start
[PASS] A6 recovery-error
[PASS] A7 invalid-events
[PASS] A8 unknown-event
SUMMARY passed=8 failed=0
```

额外进行一次检测版本验证：

```bash
make asan

ASAN_OPTIONS=detect_leaks=1 \
    ./robot_asan START ERROR RESET READY
```

#### A.11 推荐时间分配

| 时间 | 工作 |
|---|---|
| 0–8 分钟 | 完成类型、头文件和接口 |
| 8–23 分钟 | 完成状态机 |
| 23–35 分钟 | 完成命令行解析、回调与统计 |
| 35–43 分钟 | 完成 Makefile |
| 43–56 分钟 | 完成自动化测试 |
| 56–60 分钟 | 重新构建、检测和整理 |

如果在 Bash 的多行字符串上耗时过多，先完成几组最核心的用例，再补齐其他测试。

#### A.12 验收标准

- [ ] 工程至少包含指定的 5 个文件。
- [ ] `make clean && make` 成功。
- [ ] 编译零警告。
- [ ] 完整覆盖 7 种合法转移规则。
- [ ] 拒绝事件保持原状态。
- [ ] 回调次数与成功转移次数严格一致。
- [ ] 回调上下文通过 `void *` 传递。
- [ ] 不使用全局状态变量。
- [ ] `snprintf` 检查错误和截断。
- [ ] 未注册回调时状态机仍能正常工作。
- [ ] 自动化脚本 8 组测试全部通过。
- [ ] 脚本能正确反映测试失败。
- [ ] 检测版本无 ASan/LSan 报告。
- [ ] 能口头解释 `robot.c` 和 `main.c` 的职责。

#### A.13 选做挑战

时间充足时，任选一项。

**挑战 1：覆盖完整的 20 种状态与事件组合。**

增加独立的 `test_robot.c`，使用 `<assert.h>` 验证每个组合的返回值、新状态与回调次数。

**挑战 2：多回调注册。**

允许机器人同时注册日志模块和故障统计模块，最多保存 4 个回调。

使用固定长度数组，避免每次状态变化时进行动态分配。

**挑战 3：与 Day 02 环形缓冲区结合。**

把每次成功状态变化保存为一条结构化记录，使用定长环形缓冲区保存最近 8 条记录。

---

### 作业 B：内存错误修复与 C++ 多态传感器调度器

**工作目录：`/home/jim/maya/work/day03/homework/B_sensor/`**

#### B.1 项目背景

你接手了一个存在内存错误的旧版采样程序。

首先要使用检测工具定位错误并修复，然后用现代 C++ 设计一个支持多种传感器的统一调度器。

整个项目分为两个阶段。

- B1：内存错误定位与修复。
- B2：独立实现 C++ 多态传感器工程。

#### B.2 工程目录

```text
B_sensor/
├── memory_fixed.c
├── sensor.hpp
├── sensor.cpp
├── main.cpp
├── Makefile
├── debug_notes.md
└── logs/
    ├── leak.before.log
    ├── uaf.before.log
    ├── leak.after.log
    └── uaf.after.log
```

准备工作：

```bash
mkdir -p /home/jim/maya/work/day03/homework/B_sensor/logs/

cd /home/jim/maya/work/day03/homework/B_sensor/

cp ../../examples/04_sanitizer/memory_bug.c memory_fixed.c

touch sensor.hpp sensor.cpp main.cpp Makefile debug_notes.md
```

---

### B1. 内存错误定位与修复

**建议时间：15 分钟。**

#### B1.1 首先保留错误证据

在修改 `memory_fixed.c` 之前编译它。

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address \
    -fno-omit-frame-pointer \
    memory_fixed.c -o memory_before
```

运行泄漏测试：

```bash
if ASAN_OPTIONS=detect_leaks=1 \
    ./memory_before leak > logs/leak.before.log 2>&1; then
    echo "unexpected success"
else
    echo "leak exit=$?"
fi
```

运行 UAF 测试：

```bash
if ASAN_OPTIONS=detect_leaks=1 \
    ./memory_before uaf > logs/uaf.before.log 2>&1; then
    echo "unexpected success"
else
    echo "uaf exit=$?"
fi
```

检查错误报告：

```bash
grep -nE 'ERROR:|SUMMARY:|memory_fixed.c:' \
    logs/leak.before.log

grep -nE 'ERROR:|SUMMARY:|memory_fixed.c:' \
    logs/uaf.before.log
```

#### B1.2 独立分析两个 Bug

在 `debug_notes.md` 记录：

```markdown
# Memory Debug Notes

## Bug 1

- 错误类型：
- 分配位置：
- 泄漏字节数：
- 根本原因：
- 修复方案：

## Bug 2

- 错误类型：
- 内存申请位置：
- 内存释放位置：
- 非法访问位置：
- 根本原因：
- 修复方案：
```

#### B1.3 修复要求

修改 `memory_fixed.c`。

要求：

1. 保留 `leak` 和 `uaf` 两种命令行模式。
2. 保留程序原本需要输出的采样数据。
3. 每块动态分配的内存都有明确的释放责任。
4. 不允许在释放后访问原对象。
5. 不允许重复释放。
6. 不允许通过删除整个测试逻辑规避错误。
7. 不允许关闭 ASan 或 LSan。
8. 不允许把原本的动态分配全部替换成全局静态数组。

修复后的预期行为：

```bash
./memory_fixed leak
```

```text
leak sample=42
```

```bash
./memory_fixed uaf
```

```text
uaf sample=2026
```

#### B1.4 复测

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=address \
    -fno-omit-frame-pointer \
    memory_fixed.c -o memory_fixed
```

```bash
ASAN_OPTIONS=detect_leaks=1 \
    ./memory_fixed leak > logs/leak.after.log 2>&1

echo "$?"
```

```bash
ASAN_OPTIONS=detect_leaks=1 \
    ./memory_fixed uaf > logs/uaf.after.log 2>&1

echo "$?"
```

两次退出码都应该为 `0`。

检查输出：

```bash
cat logs/leak.after.log
cat logs/uaf.after.log
```

预期：

```text
leak sample=42
uaf sample=2026
```

检查有无新的错误报告：

```bash
if grep -nE 'ERROR:|SUMMARY:.*Sanitizer' \
    logs/leak.after.log logs/uaf.after.log; then
    echo "FAIL: sanitizer error found"
else
    echo "PASS: no sanitizer error found"
fi
```

同时确认原始运行的退出码和预期输出，避免把空日志或异常终止误判为成功。

#### B1.5 验收标准

- [ ] 修复前成功复现 64 字节内存泄漏。
- [ ] 修复前成功复现 `heap-use-after-free`。
- [ ] 保存两份修复前的错误报告。
- [ ] 能指出申请、释放和非法访问的位置。
- [ ] 修复后两种模式都正常输出。
- [ ] 两种模式都返回 `0`。
- [ ] 修复后没有 Sanitizer 错误。
- [ ] 保留两份修复后的日志。
- [ ] `debug_notes.md` 说明根因和修复方式。

---

### B2. 独立完成传感器调度器

**建议时间：35 分钟。**

#### B2.1 基本需求

实现一个模拟传感器管理程序。

必须包含：

```text
Sensor
  ├── ImuSensor
  └── EncoderSensor

SensorManager
  └── std::vector<std::unique_ptr<Sensor>>
```

与前面示例相比，作业增加：

- 独立的管理器类。
- 构造函数初始化采样参数。
- 采样值随轮次变化。
- 多文件组织。
- Makefile 构建。
- 内存检测版本。

#### B2.2 第一级：设计 Sensor 抽象基类

文件：

```text
sensor.hpp
```

基类至少提供以下接口：

```cpp
class Sensor {
public:
    virtual ~Sensor() = default;

    virtual const char *name() const = 0;

    virtual int read() = 0;
};
```

这次 `read()` 会修改对象内部的模拟采样值，因此不使用 `const`。

要求你能够解释它与前面示例中 `read() const` 的区别。

#### B2.3 第二级：实现两个派生类

##### ImuSensor

要求：

- 公有继承 `Sensor`。
- 使用构造函数接收初始采样值。
- 名称固定为 `"IMU"`。
- 初始值为 `100`。
- 每次 `read()` 返回当前值，然后将内部值增加 `1`。

连续三次读取：

```text
100
101
102
```

##### EncoderSensor

要求：

- 公有继承 `Sensor`。
- 使用构造函数接收初始采样值。
- 名称固定为 `"ENCODER"`。
- 初始值为 `2000`。
- 每次 `read()` 返回当前值，然后将内部值增加 `10`。

连续三次读取：

```text
2000
2010
2020
```

两个派生类都必须：

- 使用 `override`。
- 使用私有成员保存当前采样值。
- 使用构造函数初始化列表初始化成员变量。

本题只运行三轮模拟采样，不涉及无限累加和真实硬件访问。

#### B2.4 第三级：设计 SensorManager

建议提供以下接口：

```cpp
class SensorManager {
public:
    bool add(std::unique_ptr<Sensor> sensor);

    void poll_once();

    std::size_t size() const;

private:
    std::vector<std::unique_ptr<Sensor>> sensors_;
};
```

要求：

**`add()`**

- 接收传感器所有权。
- 对于空智能指针，返回 `false`。
- 对于有效对象，将其移入容器并返回 `true`。

**`poll_once()`**

- 遍历所有已注册传感器。
- 对每个传感器恰好调用一次 `read()`。
- 输出名称和采样值。
- 不根据具体传感器类型写 `if/else`。
- 不使用 `dynamic_cast` 区分传感器类型。

**`size()`**

- 返回已注册传感器数量。
- 不能修改管理器状态。

建议自行思考这个问题：

为什么 `add()` 需要接收所有权，而普通打印函数只需要借用对象？

#### B2.5 第四级：编写 main.cpp

主程序需要：

1. 创建 `SensorManager`。
2. 使用 `std::make_unique` 创建 IMU。
3. 使用 `std::make_unique` 创建编码器。
4. 将传感器所有权交给管理器。
5. 输出已注册传感器数量。
6. 连续调用三次 `poll_once()`。
7. 正常退出。

不得直接使用：

```cpp
new
delete
malloc
free
```

这里的限制适用于 B2 的 C++ 传感器工程。B1 仍然需要使用 C 的动态内存接口完成修复。

#### B2.6 预期程序输出

可执行文件统一命名为：

```text
sensor_app
```

运行：

```bash
./sensor_app
```

预期输出：

```text
sensor count=2
round=1
IMU value=100
ENCODER value=2000
round=2
IMU value=101
ENCODER value=2010
round=3
IMU value=102
ENCODER value=2020
shutdown
```

注意：

每次调用 `read()` 都会改变下一轮的结果，因此不能为了打印同一条采样记录而调用两次 `read()`。

#### B2.7 第五级：编写 Makefile

要求支持：

```bash
make
```

构建：

```text
sensor_app
```

要求支持：

```bash
make asan
```

构建：

```text
sensor_app_asan
```

要求支持：

```bash
make memory
```

构建带 ASan 检测的：

```text
memory_fixed
```

要求支持：

```bash
make clean
```

清理：

- `.o` 文件。
- `sensor_app`。
- `sensor_app_asan`。
- `memory_before`。
- `memory_fixed`。

保留 `logs/` 中的调试记录和 `debug_notes.md`。

统一参数：

```makefile
CC := gcc
CXX := g++

CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -g -O0

CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -O0

SANFLAGS := -fsanitize=address -fno-omit-frame-pointer
```

注意使用 `g++` 链接 C++ 可执行文件。

#### B2.8 最终验收命令

```bash
cd /home/jim/maya/work/day03/homework/B_sensor/

make clean
make

./sensor_app
```

```bash
make asan

ASAN_OPTIONS=detect_leaks=1 ./sensor_app_asan
```

```bash
make memory

ASAN_OPTIONS=detect_leaks=1 ./memory_fixed leak

ASAN_OPTIONS=detect_leaks=1 ./memory_fixed uaf
```

建议进一步执行精确输出对比：

```bash
cat > expected.txt <<'EOF'
sensor count=2
round=1
IMU value=100
ENCODER value=2000
round=2
IMU value=101
ENCODER value=2010
round=3
IMU value=102
ENCODER value=2020
shutdown
EOF
```

```bash
./sensor_app > actual.txt

diff -u expected.txt actual.txt
```

如果输出完全一致，`diff` 不会打印差异，退出码为 `0`。

#### B2.9 验收标准

- [ ] `Sensor` 是抽象基类。
- [ ] 基类具有公开虚析构函数。
- [ ] 至少存在两个具体派生类。
- [ ] 派生类重写虚函数时使用 `override`。
- [ ] 派生类具有独立的内部采样状态。
- [ ] 派生类使用构造函数初始化列表。
- [ ] `SensorManager` 使用 `std::vector<std::unique_ptr<Sensor>>`。
- [ ] 使用 `std::make_unique` 创建对象。
- [ ] 使用移动语义完成所有权转移。
- [ ] 管理器拒绝空智能指针。
- [ ] 调度循环没有具体类型判断。
- [ ] 所有采样结果与预期一致。
- [ ] C++ 部分没有显式 `new` 和 `delete`。
- [ ] `make clean && make` 成功且零警告。
- [ ] ASan/LSan 检测通过。
- [ ] 能解释整个程序的对象销毁过程。

#### B2.10 选做挑战

**挑战 1：添加第三种传感器。**

实现 `ForceSensor`：

```text
初始值 500
每次增加 5
```

只允许新增派生类和注册语句，不修改 `poll_once()`。

**挑战 2：验证空传感器处理。**

在 `main()` 中尝试：

```cpp
manager.add(nullptr);
```

确认返回 `false`，同时已注册数量保持不变。

**挑战 3：观察所有权转移。**

先使用具名变量创建智能指针，再将其移动给管理器。

验证移动后的原智能指针为空，同时管理器仍然可以继续读取传感器。

**挑战 4：增加统一的传感器编号。**

为传感器增加 `id()` 接口，注册时禁止重复编号。

思考如果传感器数量达到几百个，应如何组织查找和注册过程。

---

### 今日作业评分表

总分 100 分。

#### 作业 A，共 50 分

| 项目 | 分值 |
|---|---:|
| 多文件组织与接口设计 | 6 |
| 完整状态转移规则 | 12 |
| 回调注册与上下文管理 | 10 |
| 命令行解析和错误处理 | 5 |
| `snprintf` 安全使用 | 4 |
| Makefile | 5 |
| Bash 自动化测试 | 8 |
| **合计** | **50** |

#### 作业 B，共 50 分

| 项目 | 分值 |
|---|---:|
| 复现和分析内存泄漏 | 5 |
| 复现和分析 UAF | 5 |
| 正确修复两个内存错误 | 8 |
| 抽象基类与虚析构函数 | 6 |
| 两个派生类及采样逻辑 | 7 |
| `unique_ptr` 与移动语义 | 7 |
| `SensorManager` 统一调度 | 6 |
| Makefile 与检测版本 | 4 |
| 调试记录 | 2 |
| **合计** | **50** |

自评建议：

| 分数 | 学习情况 |
|---|---|
| 90–100 | 已经能独立组织今天的两个工程 |
| 80–89 | 核心知识掌握，少量工程细节需要巩固 |
| 70–79 | 能理解主要机制，独立实现仍需练习 |
| 60–69 | 建议重新手写状态机、回调和智能指针示例 |
| 60 以下 | 优先补齐指针、生命周期和基本编译操作 |

无论分数多少，只要正常版本仍存在已知 UAF、内存泄漏或错误状态转移，都应先修复，再进入后续课程。

---

### 面试题

建议先合上教材口述答案，再展开参考内容。

#### 第一组：C 语言与回调

**问题 1：什么是函数指针？怎样声明一个接收两个 int 并返回 int 的函数指针？**

<details>
<summary>参考答案</summary>

函数指针保存兼容函数的地址，可以通过它间接调用函数。

```c
int (*operation)(int, int);
```

也可以定义类型别名：

```c
typedef int (*Operation)(int, int);
```

</details>

**问题 2：回调函数有什么作用？为什么常见回调接口带 `void *user_data`？**

<details>
<summary>参考答案</summary>

回调允许模块在特定事件发生时执行外部注册的行为，降低模块之间对具体实现的依赖。

`void *user_data` 用于携带调用者提供的上下文，例如统计信息、对象地址或者配置数据。

调用双方需要约定真实类型，并保证上下文生命周期覆盖所有可能的回调调用。

</details>

**问题 3：注册回调以后，回调是否一定运行在另一个线程？**

<details>
<summary>参考答案</summary>

不一定。回调可以在当前调用栈中同步执行。

具体运行在哪个线程，取决于触发回调的代码以及相应的线程或事件调度机制。

</details>

**问题 4：如果回调函数内部执行耗时操作，会有什么影响？**

<details>
<summary>参考答案</summary>

同步回调会延长调用者的执行时间。

如果它运行在时间敏感的周期任务中，可能导致周期抖动或超时。

一种常见设计是让回调只完成必要的数据记录、状态更新或事件投递，把耗时工作交给其他任务处理。

</details>

---

#### 第二组：状态机与机器人系统

**问题 5：有限状态机由哪些部分构成？**

<details>
<summary>参考答案</summary>

通常包括有限状态集合、输入事件集合、初始状态、状态转移规则，以及转移时执行的相应动作。

本课程中机器人从 `IDLE` 开始，根据 `START`、`ERROR` 等事件转移到对应状态。

</details>

**问题 6：为什么使用枚举状态机比使用多个布尔变量更适合描述互斥运行模式？**

<details>
<summary>参考答案</summary>

多个布尔变量能够组合出许多无效或者难以解释的状态。

单一枚举变量能够明确表达当前运行模式，配合状态转移表可以集中描述合法转移、非法事件和相关动作，也方便设计测试用例。

</details>

**问题 7：本课程为什么不允许 FAULT 直接通过 START 进入 RUNNING？**

<details>
<summary>参考答案</summary>

因为当前设计要求故障后必须通过恢复流程。

程序先接收 `RESET` 进入 `RECOVERY`，完成检查并收到 `READY` 后进入 `IDLE`，最后才允许重新启动。

真实系统还需要根据具体设备的安全需求实施故障确认和启动条件检查。

</details>

**问题 8：如何系统性地测试一个有 4 个状态、5 个事件的状态机？**

<details>
<summary>参考答案</summary>

至少覆盖 20 种状态与事件组合。

对每种组合分别检查：

- 函数返回值。
- 新状态。
- 回调是否触发。
- 回调中的旧状态和新状态。
- 非法事件是否保持状态不变。

除此之外，还应测试连续的事件序列、初始化、空回调和无效参数等场景。

</details>

---

#### 第三组：内存管理与工具链

**问题 9：malloc 和 calloc 有什么区别？**

<details>
<summary>参考答案</summary>

`malloc` 接收所需的总字节数，分配的内存没有初始化。

`calloc` 接收元素数量与单个元素大小，成功分配后将全部字节初始化为零。

两者返回的动态分配都应通过 `free` 释放。

</details>

**问题 10：什么是内存泄漏？什么是 Use-After-Free？**

<details>
<summary>参考答案</summary>

内存泄漏表示程序已经不再需要某块动态内存，却没有正确释放它。典型情况是失去最后一个可用指针。

Use-After-Free 表示对象已经被释放，程序仍然继续访问原对象。

前者可能逐渐消耗内存，后者属于未定义行为，可能导致崩溃、数据损坏等问题。

</details>

**问题 11：执行 `free(p); p = NULL;` 后，是否彻底消除了悬空指针问题？**

<details>
<summary>参考答案</summary>

没有。

它清除了变量 `p` 保存的地址。如果其他指针也指向同一块内存，那些指针仍然处于失效状态。

解决此类问题需要明确所有权和借用对象的生命周期。

</details>

**问题 12：如何判断 snprintf 是否发生了截断？**

<details>
<summary>参考答案</summary>

先检查返回值是否小于零，再将非负返回值转换为 `size_t`，与目标缓冲区容量进行比较。

```c
if (n < 0) {
    /* 格式化失败 */
} else if ((size_t)n >= capacity) {
    /* 截断 */
}
```

返回值表示如果空间充足，本应生成的内容长度，不包含字符串结束符。

</details>

**问题 13：ASan 和 LSan 分别用来做什么？**

<details>
<summary>参考答案</summary>

ASan 用于检测多种非法内存访问，例如堆越界、栈越界和释放后使用。

LSan 主要用于检测不可达的动态内存分配。

Linux 下可以使用 GCC 的 `-fsanitize=address` 并设置 `ASAN_OPTIONS=detect_leaks=1` 运行集成的泄漏检查。

</details>

**问题 14：如何从 ASan 报告中定位 UAF？**

<details>
<summary>参考答案</summary>

重点查看三个调用栈：

1. 非法读取或写入的位置。
2. 内存被释放的位置。
3. 内存最初被申请的位置。

结合源代码还原对象生命周期，然后调整释放时机或者修正错误的所有权设计。

</details>

---

#### 第四组：Linux 与 Shell

**问题 15：`set -euo pipefail` 有什么作用？**

<details>
<summary>参考答案</summary>

`-e` 使许多普通命令在失败后导致脚本退出。

`-u` 检查未设置变量的使用。

`pipefail` 使管道中较早命令的失败也能影响整个管道的退出状态。

对于预期返回非零的测试，需要显式使用 `if` 等结构捕获和检查状态。

</details>

**问题 16：怎样在启用 `set -e` 时获取一个预期失败程序的退出码？**

<details>
<summary>参考答案</summary>

```bash
if output=$(./robot JUMP 2>&1); then
    status=0
else
    status=$?
fi
```

将命令放进条件判断，避免 `set -e` 在预期失败时直接终止脚本。

</details>

**问题 17：Makefile 和 Shell 测试脚本分别解决什么问题？**

<details>
<summary>参考答案</summary>

Makefile 负责描述构建目标、依赖关系和编译链接命令，支持按依赖进行增量构建。

Shell 脚本用于组织操作流程，例如调用 Makefile、执行多个测试、捕获输出、判断退出码和汇总结果。

</details>

---

#### 第五组：C++ 继承、多态与智能指针

**问题 18：什么是运行时多态？**

<details>
<summary>参考答案</summary>

通过基类指针或引用调用虚函数时，根据对象的实际动态类型选择对应的最终重写实现。

例如通过 `Sensor &` 调用 `read()`，实际对象为 `ImuSensor` 时执行 IMU 的读取逻辑，实际对象为 `EncoderSensor` 时执行编码器的读取逻辑。

</details>

**问题 19：virtual、override 和纯虚函数分别有什么作用？**

<details>
<summary>参考答案</summary>

`virtual` 使成员函数支持虚函数动态分派。

`override` 要求编译器检查派生类成员函数是否正确重写了基类虚函数。

纯虚函数使用 `= 0` 声明，用于表达抽象接口。具有未实现纯虚函数的类是抽象类，不能直接实例化。

</details>

**问题 20：为什么通过基类指针管理派生对象时通常需要虚析构函数？**

<details>
<summary>参考答案</summary>

在普通多态删除场景中，虚析构函数保证通过基类指针删除派生对象时能够执行完整的析构流程。

如果缺少需要的虚析构函数，通过基类指针删除派生对象会导致未定义行为。

`std::unique_ptr<Sensor>` 使用默认删除器时也需要满足这个条件。

</details>

**问题 21：unique_ptr 为什么不能复制？如何转移所有权？**

<details>
<summary>参考答案</summary>

`unique_ptr` 表达独占所有权，禁止复制可以防止多个独立所有者重复销毁同一个对象。

使用移动构造或移动赋值转移所有权。

```cpp
auto p1 = std::make_unique<int>(42);
auto p2 = std::move(p1);
```

转移完成后，`p1` 为空，`p2` 拥有对象。

</details>

**问题 22：unique_ptr 和 shared_ptr 应该怎样选择？**

<details>
<summary>参考答案</summary>

对象具有明确的单一拥有者时，优先选择 `unique_ptr`。

多个模块确实需要共同决定对象生存时间时，可以选择 `shared_ptr`。

如果某个函数只在调用期间使用对象，可以通过引用或受约束的非拥有指针借用对象。

</details>

**问题 23：为什么不直接使用 `std::vector<Sensor>` 保存各类传感器？**

<details>
<summary>参考答案</summary>

今天的 `Sensor` 是抽象类，无法直接实例化。

即使基类可以实例化，按值保存派生对象也可能发生对象切片。

`std::vector<std::unique_ptr<Sensor>>` 能够保留不同派生对象的实际类型，并统一管理所有权。

</details>

**问题 24：智能指针解决了内存管理问题后，实时控制循环中是否就可以随意动态创建对象？**

<details>
<summary>参考答案</summary>

不可以据此推断执行时间可控。

智能指针能够简化资源的释放和所有权管理，动态分配、释放和容器扩容仍然可能引入额外开销与时间波动。

时间敏感的控制循环通常需要预分配资源、限制运行路径并通过实际测量验证周期性能。

</details>

---

### 今日复盘模板

**建议保存位置：`/home/jim/maya/work/day03/notes/review.md`**

学习结束前，用 10–15 分钟填写。

不需要写长篇心得，重点记录自己能否独立实现和解释。

```markdown
# Day 03 学习复盘

日期：2026-12-19

实际学习时间：
实际休息时间：

## 一、今日完成情况

- [ ] 函数指针
- [ ] 回调注册与取消注册
- [ ] void *user_data
- [ ] 有限状态机
- [ ] malloc / calloc / free
- [ ] 内存泄漏
- [ ] 悬空指针
- [ ] Use-After-Free
- [ ] snprintf
- [ ] ASan / LSan
- [ ] Bash 脚本
- [ ] 自动化测试
- [ ] C++ 继承
- [ ] virtual / override
- [ ] 纯虚函数
- [ ] 虚析构函数
- [ ] unique_ptr
- [ ] std::move
- [ ] vector 管理多态对象

## 二、用自己的话解释

### 1. 什么是回调函数？

我的解释：

我能想到的机器人应用：

### 2. 什么是状态机？

我的解释：

今天的四个状态：

七种合法转移：

### 3. 什么是内存所有权？

我的解释：

申请方：

使用方：

释放方：

### 4. 什么是运行时多态？

我的解释：

为什么 Sensor 可以统一管理 IMU 和编码器？

### 5. 为什么需要虚析构函数？

我的解释：

### 6. unique_ptr 与 shared_ptr 有什么区别？

我的解释：

## 三、作业 A

是否独立完成：

编译警告数量：

自动化测试通过数量：

总测试数量：

ASan 检查结果：

我遇到的最大问题：

问题原因：

解决过程：

目前仍未解决的问题：

## 四、作业 B

### 内存泄漏

泄漏大小：

申请位置：

遗漏释放的位置：

修复方法：

### Use-After-Free

申请位置：

释放位置：

非法访问位置：

修复方法：

### C++ 传感器调度器

传感器数量：

所有权由谁管理：

所有权如何转移：

程序退出时对象如何销毁：

ASan / LSan 检查结果：

## 五、今天遇到的三个错误

### 错误 1

现象：

根本原因：

解决方式：

### 错误 2

现象：

根本原因：

解决方式：

### 错误 3

现象：

根本原因：

解决方式：

## 六、面试题自测

不看答案能独立回答的题数：

回答不完整的题号：

完全不会的题号：

最值得重新复习的三个问题：

1.
2.
3.

## 七、今日自评分

作业 A：____ / 50

作业 B：____ / 50

总分：____ / 100

## 八、明天开始前需要复习的内容

1.
2.
3.

## 九、今天最重要的一句话

我今天真正理解了：
```

---

### 离线学习常见问题

#### 问题 1：出现 `Permission denied`

执行脚本时：

```bash
chmod +x run_tests.sh

./run_tests.sh
```

也可以直接：

```bash
bash run_tests.sh
```

#### 问题 2：出现 `bad interpreter` 或 bash 后面带 `\r`

可能是脚本使用了 Windows 的 CRLF 换行格式。

可以执行：

```bash
sed -i 's/\r$//' run_tests.sh
```

#### 问题 3：Makefile 出现 `missing separator`

通常是命令行前使用了空格。

Makefile 规则中的命令默认需要 Tab 缩进。

检查：

```bash
cat -A Makefile
```

Tab 通常显示为：

```text
^I
```

#### 问题 4：C 程序出现 `unknown type name 'bool'`

检查是否包含：

```c
#include <stdbool.h>
```

#### 问题 5：C++ 找不到 unique_ptr 或 make_unique

检查是否包含：

```cpp
#include <memory>
```

并使用：

```bash
g++ -std=c++17
```

#### 问题 6：出现 `use of deleted function`，并提到 unique_ptr

很可能尝试复制了智能指针。

检查是否写成：

```cpp
sensors.push_back(sensor);
```

如果确实需要转移所有权，应该使用：

```cpp
sensors.push_back(std::move(sensor));
```

如果只是遍历，应该使用引用：

```cpp
for (const auto &sensor : sensors) {
    // ...
}
```

#### 问题 7：出现 `marked override, but does not override`

检查基类和派生类的函数签名。

特别注意：

- 函数名称。
- 参数类型。
- 参数数量。
- 成员函数末尾的 `const`。
- 返回类型是否符合重写要求。

#### 问题 8：出现 `undefined reference`

常见原因：

- 忘记链接某个 `.o` 文件。
- 只写了函数声明，没有实现。
- C++ 成员函数定义遗漏类名和 `::`。
- 使用 `gcc` 链接需要 C++ 标准库的程序。
- 检测版本链接时遗漏 `-fsanitize=address`。

先执行：

```bash
make clean
make
```

然后检查实际的编译、链接命令。

#### 问题 9：内存泄漏没有显示出来

检查：

1. 是否使用了带检测参数编译的可执行文件。
2. 是否进入了 `leak` 模式。
3. 是否显式开启了泄漏检测。
4. 是否正常运行到进程退出。
5. 是否在调试器或限制进程检查的环境中执行。

尝试：

```bash
cd /home/jim/maya/work/day03/examples/04_sanitizer/

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    -fsanitize=leak \
    memory_bug.c -o memory_lsan

./memory_lsan leak
```

如果看到类似 `LeakSanitizer has encountered a fatal error`，应区分工具运行环境错误和程序本身的泄漏报告。优先在本机普通终端中直接运行。

#### 问题 10：脚本只执行了一组测试就退出

检查：

- `set -e` 是否遇到预期的非零退出码。
- 是否直接使用了 `((count++))`。
- 是否存在没有处理的 `grep` 无匹配结果。
- 是否访问了未设置的变量。

可以使用 Bash 自带的执行跟踪功能：

```bash
bash -x run_tests.sh
```

逐条观察脚本实际执行了哪些命令。

---

### Day 03 结束前的最终自测

合上教材，确认自己能否回答以下 6 个问题。

1. 怎样声明一个函数指针并注册一个带上下文的回调？
2. 怎样根据一张状态转移表实现机器人状态机？
3. 怎样通过 ASan 报告找到分配、释放和非法访问的位置？
4. 怎样编写 Bash 脚本自动比较程序的输出与退出码？
5. 为什么 `std::unique_ptr<Sensor>` 所管理的 `Sensor` 基类需要虚析构函数？
6. 怎样在不修改调度循环的前提下增加第三种传感器？

如果能够独立回答，并且两个作业通过验收，你就已经具备继续学习 Linux 线程、互斥锁、条件变量、生产者消费者模型和周期任务调度所需的重要基础。

**今天最重要的三个习惯：用状态转移表明确行为，用所有权明确资源责任，用自动化测试验证程序。**
