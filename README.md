# 我的游戏合集

这里收录了我做的 4 个游戏原型，按项目分目录整理。大部分是零依赖的单文件网页游戏，双击 `index.html` 就能玩；只有 3D 项目需要通过本地 HTTP 服务打开。

| 项目 | 类型 | 运行方式 |
| --- | --- | --- |
| [ball-battle](ball-battle/) | 网页版球球大作战 | 双击 `index.html` |
| [crossfire](crossfire/) | 网页版 FPS 生存战场 | 双击 `index.html` |
| [error-maze](error-maze/) | 迷宫解谜（网页版 + C 语言终端版） | 见目录内说明 |
| [gravity-arena](gravity-arena/) | 3D 方块引力竞技场原型 | 需本地 HTTP 服务 |

## 快速开始

```bash
# 网页游戏：直接用浏览器打开对应目录的 index.html

# gravity-arena 需要本地服务（ES Module 不支持 file://）
python -m http.server 8123 --directory gravity-arena
# 然后访问 http://127.0.0.1:8123/index.html
```

每个子目录都有自己的 `README.md`，包含玩法、操作和实现说明。
