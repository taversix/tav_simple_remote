#include <tav/third_party/httplib.h>// HTTP 封装库
#include <iostream>     // required by std::cout std::endl
#include <cmath>        // required by std::sqrt
#include <string>       // required by std::string
#include <ros/ros.h>
#include <geometry_msgs/Twist.h>
#include <std_msgs/Int32.h>
#include <std_msgs/String.h>

int const PORT = 8081;

// void handler(const httplib::Request& req, httplib::Response& res); 

int main(int argc, char **argv) {
    // 初始化节点
    ros::init(argc, argv, "tav_simple_remote");
    // 人民政府
    ros::NodeHandle nh;
    // 买办政府
    ros::NodeHandle pnh("~");
    // 速度话题发布
    ros::Publisher velocity_pub = nh.advertise<geometry_msgs::Twist>("/cmd_vel", 1);
    // 按钮话题发布
    ros::Publisher button_pub = pnh.advertise<std_msgs::Int32>("~button", 8);
    // 文本话题发布
    ros::Publisher text_pub = pnh.advertise<std_msgs::String>("~text", 8);

    // 创建 HTTP 服务端对象
    httplib::Server server;
    server.new_task_queue = [] { return new httplib::ThreadPool(1); };
    // 遥控状态
    bool is_active = false;
    // 上一次运动数据
    double old_linear_x = 0.0;
    double old_linear_y = 0.0;
    double old_angular_z = 0.0;

    //# 注册路由：POST /start
    server.Get("/start", [&](const httplib::Request& req, httplib::Response& res) {
        // 设置状态码
        res.status = 200;
        // 内容
        std::cout << "[" << req.remote_addr << "] Remote control is activated." << std::endl;
        // 设置响应正文
        res.set_content("Remote control is activated", "text/plain");
        is_active = true;
    });

    //# 注册路由：POST /control - lx, ly, az, lspeed, aspeed
    server.Post("/control", [&](const httplib::Request& req, httplib::Response& res) {
        if(!is_active) {
            res.status = 400;
            std::cout << "[" << req.remote_addr << "] Failed to control when inactive." << std::endl;
            res.set_content("Inactivated", "text/plain");
            return;
        }
        // 校验参数存在
        if(!req.has_param("lx") || !req.has_param("ly") || !req.has_param("az") || !req.has_param("lspeed") || !req.has_param("aspeed")) {
            std::cout << "[" << req.remote_addr << "] Failed to control with invalid parameters: " << !req.has_param("lx") << !req.has_param("ly") << !req.has_param("az") << !req.has_param("lspeed") << !req.has_param("aspeed") << std::endl;
            res.set_content("Invalid parameters", "text/plain");
            res.status = 400;
            return;
        }
        // 设置响应状态值
        res.status = 200;
        // 获取参数
        int lx = std::stoi(req.get_param_value("lx"));
        int ly = std::stoi(req.get_param_value("ly"));
        int az = std::stoi(req.get_param_value("az"));
        double lspeed = std::stod(req.get_param_value("lspeed"));
        double aspeed = std::stod(req.get_param_value("aspeed"));
        // 计算方向向量的模长
        double len = std::hypot(lx, ly); // 计算斜边
        // 计算线速度
        double linear_x = 0.0;
        double linear_y = 0.0;
        if (len > 0.0) {
            linear_x = lx / len * lspeed;
            linear_y = ly / len * lspeed;
        }
        // 计算角速度
        double angular_z = az * aspeed;
        // 速度更新才打印日志
        if(linear_x != old_linear_x || linear_y != old_linear_y || angular_z != old_angular_z) {
            std::cout << "[" << req.remote_addr << "] linear.x = " << linear_x << " linear.y = " << linear_y << " angular.z = " << angular_z << std::endl;
            old_linear_x = linear_x;
            old_linear_y = linear_y;
            old_angular_z = angular_z;
        }
        // 但是 ROS 消息继续更新
        geometry_msgs::Twist msg;
        msg.linear.x = linear_x;
        msg.linear.y = linear_y;
        msg.angular.z = angular_z;

        velocity_pub.publish(msg);
        // 线速度唯一，实际直接除以 Sqrt(2) 即可
    });

    // 注册路由：POST /button - id
    server.Post("/button", [&](const httplib::Request& req, httplib::Response& res) {
        // 必要参数
        if(!req.has_param("id")) {
            res.status = 400;
            res.set_content("Invalid parameters", "text/plain");
            return;
        }
        // 获得按钮 ID
        int id = std::stoi(req.get_param_value("id"));
        // 判断 ID 是否合法
        if((id<1) || (id>3)) {
            res.status = 400;
            res.set_content("Invalid parameters", "text/plain");
            return;
        }
        // 创建消息对象
        std_msgs::Int32 msg;
        msg.data = id;
        // 发布消息
        button_pub.publish(msg);
        // 响应
        res.status = 200;        
    });

    //# 注册路由：POST /text - t
    server.Post("/text", [&](const httplib::Request& req, httplib::Response& res) {
        // 必要参数
        if(!req.has_param("t")) {
            res.status = 400;
            res.set_content("Invalid parameters", "text/plain");
            return;
        }
        // 创建消息对象
        std_msgs::String msg;
        msg.data = req.get_param_value("t");
        // 发布消息
        text_pub.publish(msg);
        // 响应
        res.status = 200;
        res.set_content("Send successfully", "text/plain");
        return;
    });

    //# 注册路由：GET /stop
    server.Get("/stop", [&](const httplib::Request& req, httplib::Response& res) {
        res.status = 200;
        std::cout << "[" << req.remote_addr << "] Remote control stopped." << std::endl;
        res.set_content("Stopped", "text/plain");
        is_active = false;
        velocity_pub.publish(geometry_msgs::Twist());
        old_linear_x = 0.0;
        old_linear_y = 0.0;
        old_angular_z = 0.0;
    });

    //# 开始监听
    server.listen("0.0.0.0", PORT);

    return 0;
}