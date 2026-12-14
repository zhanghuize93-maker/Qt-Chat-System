# Qt Chat & File Management System

**基于 Qt / C++ 的客户端-服务器（C/S）即时通信与文件管理项目。**  
**A Qt/C++ client-server application for communication and remote file management.**

本项目采用 TCP Socket 进行客户端与服务端通信，通过自定义应用层协议交换控制消息和文件数据。项目包含用户注册与登录、在线用户查询、文件目录管理、文件上传及文件分享等功能。

This project uses TCP sockets for client-server communication and a custom application-layer protocol for control messages and file data. It includes account registration and login, online-user lookup, remote file management, file uploads, and file sharing.

---

## 软件展示 | Screenshots

### 1. 用户登录 | User Login
用户通过账号和密码登录文件客户端。  
Users can log in to the file client using their account credentials.

![User Login](Screenshots/login.png)

### 2. 文件管理主界面 | File Management Interface
客户端提供文件浏览、刷新、新建文件夹、重命名、删除、上传及分享等操作。  
The client provides file browsing, refreshing, folder creation, renaming, deletion, uploading, and sharing.

![File Management](Screenshots/main-window.png)

### 3. 用户查找 | User Search
支持通过用户名查找其他用户，并根据查询结果提示用户状态。  
Users can search for other accounts by username and view the returned user status.

![User Search](Screenshots/user-search.png)

### 4. 文件夹管理 | Folder Management
客户端支持在服务端文件目录中创建文件夹等管理操作。  
The client supports folder creation and other management operations in the server-side file directory.

![Folder Management](Screenshots/folder-management.png)

### 5. 文件上传 | File Upload
客户端支持向服务端上传文件，并在操作完成后显示状态提示。  
The client supports uploading files to the server and displays a status message when the operation completes.

![File Upload](Screenshots/file-upload.png)

---

## 项目功能 | Features

- **用户管理 | Account Management**
  - 用户注册与登录。
  - 基于 SQLite 保存账户信息。
  - 使用随机盐值和 PBKDF2-HMAC-SHA256 派生密码摘要。

- **在线用户 | Online Users**
  - 查询在线用户。
  - 查询指定用户及其状态。

- **远程文件管理 | Remote File Management**
  - 浏览用户文件和目录。
  - 创建文件夹、删除文件或目录、重命名文件或目录。
  - 服务端为用户维护独立的文件存储目录。

- **文件传输 | File Transfer**
  - 支持文件上传。
  - 文件内容通过 TCP 连接传输。

- **文件分享 | File Sharing**
  - 向其他用户发送文件分享邀请。
  - 接收方可以处理分享请求。

## 技术栈 | Tech Stack

- **Language:** C++
- **Framework:** Qt 5.14.2
- **Build System:** qmake
- **UI:** Qt Widgets
- **Networking:** Qt Network (`QTcpServer`, `QTcpSocket`)
- **Database:** Qt SQL + SQLite
- **Protocol:** Custom TCP application-layer protocol

## 项目结构 | Project Structure

```text
Qt-Chat-System/
├── Client/
│   ├── Client.pro
│   └── ...                 # Client source, headers, forms and resources
├── Server/
│   ├── Server.pro
│   └── ...                 # Server source, headers, forms and resources
├── Screenshots/
│   ├── login.png
│   ├── main-window.png
│   ├── user-search.png
│   ├── folder-management.png
│   └── file-upload.png
├── protocol.h              # Shared protocol definition
├── .gitignore
└── README.md
```

`protocol.h` 位于仓库根目录，由客户端和服务端共同使用。  
`protocol.h` is located in the repository root and is shared by the client and server.

## 编译与运行 | Build & Run

### 环境要求 | Requirements

- Qt 5.14.2（建议使用项目原有的 Qt 5.14.2 MinGW 64-bit Kit）
- Qt Creator
- MinGW 64-bit toolchain
- Qt modules: Widgets, Network, SQL
- SQLite driver (`QSQLITE`)

### 编译步骤 | Build Steps

1. Clone the repository:

   ```bash
   git clone https://github.com/zhanghuize93-maker/Qt-Chat-System.git
   ```

2. 使用 Qt Creator 打开 `Server/Server.pro`，选择兼容的 Qt Kit，构建并启动服务端。  
   Open `Server/Server.pro` in Qt Creator, select a compatible Qt Kit, then build and run the server.

3. 使用 Qt Creator 打开 `Client/Client.pro`，使用相同或兼容的 Qt Kit，构建并启动客户端。  
   Open `Client/Client.pro` in Qt Creator, use the same or a compatible Qt Kit, then build and run the client.

4. 默认连接地址及端口以项目配置文件为准。若客户端和服务端运行在同一台电脑上，可使用本机地址；跨设备运行时请按实际网络环境调整配置。  
   Use the endpoint configured in the project configuration files. For separate machines, update the address according to your network environment.

### 配置说明 | Configuration

- `Client/client.config`：客户端连接服务端所需的配置。
- `Server/server.config`：服务端监听及相关配置。

配置文件通过 Qt Resource System（`.qrc`）打包进程序。修改配置后，需要重新构建对应项目。  
The configuration files are embedded through the Qt Resource System (`.qrc`). Rebuild the corresponding application after changing them.

## 协议说明 | Protocol Notes

客户端与服务端通过 TCP 字节流交换数据。接收端需要依据协议中的长度信息组装完整消息，不能假设一次读取操作就对应一个完整数据包。

The client and server exchange data over a TCP byte stream. The receiver must use the protocol's length information to assemble complete messages; one read operation is not assumed to contain exactly one complete packet.

## Git 提交说明 | Git Notes

Qt Creator 的个人配置文件、构建目录、编译产物及运行时生成的数据不应提交到仓库。本项目通过 `.gitignore` 排除常见的本地构建文件和临时文件。

Qt Creator user-specific settings, build directories, compiled artifacts, and runtime-generated data should not be committed. The `.gitignore` excludes common local build and temporary files.

## 资源与许可 | Assets & Licensing

本项目未指定开源许可证。若项目包含第三方资源或依赖，请在重新分发前确认其许可证及使用条款。

No open-source license has been specified for this project. Check the licenses and terms of any third-party assets or dependencies before redistribution.

## 项目状态 | Project Status

这是一个个人学习与实践项目。项目功能和实现可能在后续持续完善。  
This is a personal learning and development project. Features and implementation may evolve over time.
