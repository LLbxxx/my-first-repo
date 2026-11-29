# 错误迷宫（error-maze）

一个需要旋转、翻转、交换地块才能通关的迷宫解谜游戏，提供网页版和 C 语言终端版。

## 文件

- `error-maze.html`：网页版，双击即可在浏览器中游玩
- `error_maze.c`：C 语言终端版源码（C99）
- `bin/error_maze.exe`：Windows 下已编译好的终端版程序

## 网页版玩法

- 点击地块：顺时针旋转 90°
- 右键地块：水平翻转
- 拖动地块：交换两块地
- 方向键 / WASD：移动小人到终点
- 5 个递进关卡：旋转 → 交换 → 冰块滑行 → 弹簧传送 → 综合
- 每关隐藏彩蛋，进度保存在浏览器 `localStorage`

## 终端版操作

| 按键 | 动作 |
| --- | --- |
| WASD / 方向键 | 移动 |
| R + 行 + 列 | 旋转该地块 |
| F + 行 + 列 | 翻转该地块 |
| X + 行1 + 列1 + 行2 + 列2 | 交换两块地 |
| H | 提示 |
| P | 重玩 |
| , / . | 切换已解锁关卡 |
| Q | 退出 |

终端版会在同目录生成 `error_maze_save.txt` 保存进度，该文件已被 `.gitignore` 排除。

## 编译与运行

环境：C99（gcc / MinGW / clang 均可）。

```bash
# 编译
gcc -std=c99 -O2 -fexec-charset=UTF-8 error_maze.c -o error_maze

# 运行（Windows 下为 error_maze.exe）
./error_maze
```

也可以直接运行 `bin/error_maze.exe`（Windows 已编译好的版本，无需编译）。
