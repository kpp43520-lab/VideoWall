
# HPlayer - 基于Qt+FFmpeg+OpenCV的视频播放器

## 项目概述

HPlayer是一个基于Qt框架、FFmpeg和OpenCV开发的跨平台视频播放器，具有高性能、高扩展性和丰富的功能特性。该项目适合作为学习Qt GUI开发、多媒体处理和计算机视觉应用的参考资料。

## 技术栈

| 技术 | 版本 | 用途 |
|------|------|------|
| Qt | 5.12+ | GUI框架，界面设计和事件处理 |
| FFmpeg | 4.2.2 | 音视频解码、编码和处理 |
| OpenCV | 4.10 | 计算机视觉功能，如人脸检测 |
| SDL2 | 2.0+ | 音频输出和视频渲染 |
| C++ | C++11 | 主要开发语言 |

## 项目结构

```
hplayer-master/
├── 3rd/              # 第三方库头文件和静态库
│   ├── include/      # 第三方库头文件（SDL2、FFmpeg等）
│   └── lib/          # 第三方库静态库
├── bin/              # 编译输出目录
│   └── msvc2015_x64/ # Windows 64位编译结果
├── opencv4.10/       # OpenCV库文件
├── rc/               # 资源文件
│   ├── image/        # 图标和图片资源
│   ├── lang/         # 多语言支持
│   └── skin/         # 皮肤主题
├── src/              # 源代码
│   ├── gl/           # OpenGL相关代码
│   ├── hv/           # 自定义工具库
│   ├── qt/           # Qt相关封装
│   ├── ui/           # 界面组件
│   ├── video/        # 视频播放核心
│   ├── win32/        # Windows平台相关
│   ├── util/         # 工具函数
│   └── main.cpp      # 程序入口
├── hplayer.pro       # Qt项目文件
└── README.md         # 项目说明文档
```

## 核心功能

### 1. 视频播放
- 支持多种视频格式（MP4、AVI、MKV、FLV等）
- 支持本地文件和网络流播放
- 支持播放控制（播放/暂停、快进/快退、音量调节）
- 支持全屏播放和多窗口播放

### 2. 计算机视觉
- 集成OpenCV，支持实时人脸检测
- 支持视频帧处理和分析

### 3. 界面设计
- 可自定义皮肤主题
- 支持多语言切换
- 可调整字体大小和调色板
- 现代化的UI设计

### 4. 配置管理
- INI格式配置文件
- 支持运行时配置调整
- 配置自动保存

### 5. 日志系统
- 支持多级别日志记录
- 日志文件自动管理
- 支持日志文件大小限制和自动清理

## 编译运行
## 运行截图
<img width="884" height="556" alt="image" src="https://github.com/user-attachments/assets/8b780d94-009c-43b5-b629-c9a599fb6cba" />
<img width="626" height="349" alt="image" src="https://github.com/user-attachments/assets/533bc479-5b07-4270-8ef5-f8f4e6727200" />
<img width="582" height="327" alt="image" src="https://github.com/user-attachments/assets/6495424e-115f-4cbc-bc30-91b18a59084d" />
<img width="594" height="328" alt="image" src="https://github.com/user-attachments/assets/e9765490-bb44-414d-9d88-214396772193" />
<img width="633" height="488" alt="image" src="https://github.com/user-attachments/assets/5ffbc51a-a596-460c-864d-4e47a483c83d" />
<img width="711" height="496" alt="image" src="https://github.com/user-attachments/assets/3f04c366-fd40-48f0-bc6b-da6b8c74d722" />










### 环境要求
- Windows 10/11 (64位)
- Visual Studio 2015+ 或 MinGW 64位
- Qt 5.12+ 开发环境

### 编译步骤

1. **打开项目**
   - 使用Qt Creator打开 `hplayer.pro` 文件
   - 或使用命令行：`qmake hplayer.pro`

2. **选择构建配置**
   - 建议使用 Release 配置以获得更好的性能
   - 如需调试功能，可选择 Debug 配置

3. **编译项目**
   - 在Qt Creator中点击"构建"按钮
   - 或使用命令行：`nmake release` (Visual Studio) 或 `mingw32-make release` (MinGW)

4. **运行程序**
   - 编译完成后，在 `bin/msvc2015_x64/` 目录下找到 `hplayer.exe`
   - 直接双击运行或使用命令行：`./hplayer.exe`

### 运行注意事项

- 确保所有依赖DLL文件与可执行文件在同一目录
- Debug版本需要Debug版的Qt DLL（带d后缀），Release版本需要Release版的Qt DLL
- 首次运行会自动创建配置文件

## 功能使用指南

### 基本操作

| 功能 | 操作方式 |
|------|----------|
| 打开文件 | 点击"文件"菜单 → "打开"，或使用快捷键 Ctrl+O |
| 播放/暂停 | 点击播放按钮或使用空格键 |
| 快进/快退 | 使用进度条或快捷键 ← → |
| 音量调节 | 使用音量滑块或快捷键 ↑ ↓ |
| 全屏播放 | 点击全屏按钮或使用快捷键 F11 |
| 截图 | 点击截图按钮或使用快捷键 Ctrl+S |

### 高级功能

1. **人脸检测**
   - 在配置文件中启用：`face_detection=1`
   - 播放视频时会自动检测并标记人脸

2. **皮肤切换**
   - 在配置文件中设置：`skin=dark`
   - 支持自定义皮肤主题

3. **语言切换**
   - 在配置文件中设置：`language=zh_CN`
   - 支持多语言切换

## 配置文件说明

配置文件位于 `bin/msvc2015_x64/conf/hplayer.conf`，主要配置项如下：

```ini
# 日志设置
logfile=logs/hplayer.log
loglevel=info
log_filesize=10M
log_remain_days=7
log_fsync=false

# UI设置
skin=dark
palette=0x2c3e50
language=zh_CN
fontsize=10

# 视频设置
face_detection=0
video_cache_size=10

# 窗口设置
main_window_state=0
main_window_rect=rect(100,100,800,600)
mv_fullscreen=false
```

## 学习资源

### 核心模块学习

1. **视频解码模块** (`src/video/hffplayer.cpp`)
   - 学习FFmpeg的使用
   - 音视频同步原理
   - 视频帧处理

2. **界面设计** (`src/ui/`)
   - Qt Widgets的使用
   - 自定义控件开发
   - 布局管理

3. **OpenCV集成** (`src/util/`)
   - 人脸检测算法
   - 视频帧处理
   - 计算机视觉应用

4. **日志系统** (`src/hv/base/hlog.c`)
   - 日志设计模式
   - 多级别日志管理
   - 日志文件滚动

### 学习建议

1. 从 `main.cpp` 开始，了解程序的启动流程
2. 学习 `MainWindow` 类，了解主界面的构建
3. 深入 `HVideoPlayer` 类，学习视频播放核心逻辑
4. 研究 `hffplayer.cpp`，掌握FFmpeg的使用
5. 探索OpenCV集成部分，学习计算机视觉应用

## 扩展开发

### 添加新功能

1. **添加新的视频解码器**
   - 在 `src/video/` 目录下创建新的解码器类
   - 实现 `HVideoPlayer` 接口
   - 在 `HVideoPlayerFactory` 中注册新解码器

2. **添加新的UI组件**
   - 在 `src/ui/` 目录下创建新的组件类
   - 继承自Qt Widgets类
   - 在主界面中使用新组件

3. **添加新的计算机视觉算法**
   - 在 `src/util/` 目录下创建新的算法类
   - 集成OpenCV相关函数
   - 在视频播放流程中调用新算法

### 跨平台移植

项目支持跨平台编译，主要修改点：

1. 修改 `hplayer.pro` 文件，适配不同平台的编译选项
2. 调整平台相关代码（如 `win32/` 目录下的代码）
3. 确保第三方库在目标平台上可用

## 常见问题

### Q: 运行时提示缺少Qt DLL文件
A: 确保Qt DLL文件与可执行文件在同一目录，Debug版本需要带d后缀的DLL，Release版本不需要

### Q: 无法播放某些视频格式
A: 检查FFmpeg是否支持该格式，或更新FFmpeg版本

### Q: 人脸检测功能不工作
A: 确保OpenCV库正确配置，在配置文件中启用face_detection=1

### Q: 编译失败
A: 检查Qt版本是否符合要求，确保所有第三方库路径正确

## 许可证

本项目采用MIT许可证，可自由用于学习和商业用途。

## 贡献

欢迎提交Issue和Pull Request，共同完善项目。

## 联系方式

如有问题或建议，可通过以下方式联系：
- 项目地址：https://github.com/yourusername/hplayer
- 邮箱：your.email@example.com

## 更新日志

### v1.0.0
- 初始版本发布
- 支持基本视频播放功能
- 集成OpenCV人脸检测
- 支持多皮肤和多语言

---

**学习愉快！** 🎉
