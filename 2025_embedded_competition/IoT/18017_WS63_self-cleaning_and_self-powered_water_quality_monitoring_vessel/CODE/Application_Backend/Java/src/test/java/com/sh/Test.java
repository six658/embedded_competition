package com.sh;

import java.net.*;
import java.util.Arrays;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicReference;

public class Test {
    private static final int RECEIVE_PORT = 8888; // 接收端口固定
    private static final String TARGET_IP = "192.168.45.65";
    private static volatile boolean isRunning = true;
    private static DatagramSocket receiveSocket;  // 接收专用Socket
    private static DatagramSocket sendSocket;     // 发送专用Socket

    public static void main(String[] args) {
        try {
            // 初始化接收Socket（绑定固定端口）
            receiveSocket = new DatagramSocket(RECEIVE_PORT);
            // 初始化发送Socket（不绑定端口，系统自动分配）
            sendSocket = new DatagramSocket();

            // 启动接收线程
            ExecutorService receiver = Executors.newSingleThreadExecutor();
            receiver.submit(Test::receiveData);

            // 定时发送任务（每3秒发送）
            ScheduledExecutorService sender = Executors.newScheduledThreadPool(1);
            sender.scheduleAtFixedRate(Test::sendData, 0, 3, TimeUnit.SECONDS);

            // 注册优雅关闭钩子
            Runtime.getRuntime().addShutdownHook(new Thread(() -> {
                isRunning = false;
                receiver.shutdownNow();
                sender.shutdownNow();
                closeSockets();
            }));
        } catch (SocketException e) {
            handlePortConflict(e); // 端口冲突处理
        }
    }

    private static void sendData() {
        try {
            byte[] data = "111".getBytes("UTF-8");
            InetAddress targetAddress = InetAddress.getByName(TARGET_IP);
            DatagramPacket packet = new DatagramPacket(
                    data, data.length, targetAddress, RECEIVE_PORT
            );
            sendSocket.send(packet);
            System.out.println("成功发送数据至 " + TARGET_IP + ":" + RECEIVE_PORT);
        } catch (Exception e) {
            System.err.println("发送异常: " + e.getMessage());
        }
    }

    private static void receiveData() {
        byte[] buffer = new byte[1024];
        while (isRunning && !receiveSocket.isClosed()) {
            try {
                DatagramPacket packet = new DatagramPacket(buffer, buffer.length);
                receiveSocket.receive(packet);

                String msg = new String(
                        packet.getData(), 0, packet.getLength(), "UTF-8"
                );
                System.out.printf("来自 %s:%d 的数据: %s%n",
                        packet.getAddress().getHostAddress(),
                        packet.getPort(),
                        msg);

                Arrays.fill(buffer, (byte)0); // 清空缓冲区
            } catch (SocketException e) {
                if (e.getMessage().contains("Socket closed")) {
                    System.out.println("接收线程正常退出");
                }
            } catch (Exception e) {
                System.err.println("接收异常: " + e.getMessage());
            }
        }
    }

    private static void closeSockets() {
        if (receiveSocket != null && !receiveSocket.isClosed()) {
            receiveSocket.close();
        }
        if (sendSocket != null && !sendSocket.isClosed()) {
            sendSocket.close();
        }
    }

    // 端口冲突处理逻辑
    private static void handlePortConflict(SocketException e) {
        System.err.println("端口冲突！解决方案：");
        System.out.println("1. 查找占用端口进程：netstat -ano | findstr " + RECEIVE_PORT);
        System.out.println("2. 终止进程：taskkill /pid [进程ID] /f");
        System.out.println("或修改接收端口号：RECEIVE_PORT = 其他未占用端口");
        e.printStackTrace();
    }
}