# tav_simple_remote

一个基于 ROS1 和 cpp-httplib 的轻量级 HTTP 局域网遥控节点，支持运动控制、自定义按钮和文本消息发送。

## 依赖

- `roscpp`
- `geometry_msgs`
- `std_msgs`
- `tav_lib`（提供 `tav/httplib.h`）

## HTTP 接口

服务端默认监听 `0.0.0.0:8081`。

| 请求方法 | 请求地址 | 请求参数 | 说明 |
|---|---|---|---|
| GET | `/start` | 无 | 启用遥控 |
| POST | `/control` | `lx`, `ly`, `az`, `lspeed`, `aspeed` | 控制机器人运动 |
| GET | `/stop` | 无 | 停止运动并禁用遥控 |
| POST | `/button` | `id` | 发送自定义按钮事件 |
| POST | `/text` | `t` | 发送自定义文本消息 |

### 参数说明

- `lx`：X 轴运动方向，取值为 -1、0、1。
- `ly`：Y 轴运动方向，取值为 -1、0、1。
- `az`：旋转方向，取值为 -1、0、1。
- `lspeed`：线速度，单位 m/s。
- `aspeed`：角速度，单位 rad/s。
- `id`：按钮编号，取值为 1、2、3。
- `t`：待发送的文本内容。

POST 参数采用 `application/x-www-form-urlencoded` 格式传递。

## ROS 话题

### 发布的话题

| 话题名 | 消息类型 | 说明 |
|---|---|---|
| `/cmd_vel` | `geometry_msgs/Twist` | 运动速度指令 |
| `~button` | `std_msgs/Int32` | 自定义按钮编号 |
| `~text` | `std_msgs/String` | 自定义文本消息 |

默认节点名称为 `tav_simple_remote`。

## 自定义拓展

支持 3 个自定义按钮和 1 个文本接口，独立于运动控制状态。用户可以通过订阅 `~button` 和 `~text` 对应的实际话题，添加自己的业务，无需修改遥控节点源码。

## 简明使用方法

1. 拉取本项目到本地 ROS 工作目录，以 `catkin_ws` 为例
```bash
cd ~/catkin_ws/src
git clone https://github.com/taversix/tav_simple_remote.git
```
2. 编译
```bash
cd ~/catkin_ws
catkin_make
source ~/catkin_ws/devel/setup.bash
```
4. 运行 `tav_simple_remote` 节点，启动服务
```bash
rosrun tav_simple_remote simple_remote
```
5. 确保客户端与服务端在同一个局域网下，查看本机 IP 地址，使用安卓客户端连接服务器，默认端口 `8081`
