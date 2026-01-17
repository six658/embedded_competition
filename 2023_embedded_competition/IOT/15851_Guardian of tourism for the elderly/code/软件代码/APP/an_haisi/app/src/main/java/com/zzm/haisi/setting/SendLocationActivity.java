package com.zzm.haisi.setting;

import android.os.Bundle;
import android.view.View;
import android.widget.Button;

import androidx.appcompat.app.AppCompatActivity;

import com.zzm.haisi.R;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.SocketException;
import java.net.UnknownHostException;

public class SendLocationActivity extends AppCompatActivity {
    private Button sendButton;
    private DatagramSocket socket;
    private InetAddress serverAddress;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_send_location);

        // 找到发送按钮控件
        sendButton = findViewById(R.id.button_send_location);

        // 初始化 socket 和 serverAddress，以便在发送数据报时使用
        try {
            socket = new DatagramSocket();
            serverAddress = InetAddress.getByName("192.168.10.1");
        } catch (SocketException | UnknownHostException e) {
            e.printStackTrace();
        }

        // 设置发送按钮点击事件监听器
        sendButton.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                sendData();
            }
        });
    }
    private void sendData() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                try {
                    // 构造 JSON 对象
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put("location", "savelocation");

                    // 将 JSON 对象转换为字符串
                    String jsonString = jsonObject.toString();

                    // 构造 UDP 数据报
                    byte[] buf = jsonString.getBytes();
                    DatagramPacket packet = new DatagramPacket(buf, buf.length,
                            serverAddress, 50001);

                    // 发送数据报
                    socket.send(packet);
                } catch (IOException | JSONException e) {
                    e.printStackTrace();
                }
            }
        }).start();
    }
}
//    private void sendData() {
//        new Thread(new Runnable() {
//            @Override
//            public void run() {
//                try {
//                    // 构造 UDP 数据报
//                    byte[] buf = "safelocation".getBytes();
//                    DatagramPacket packet = new DatagramPacket(buf, buf.length,
//                            serverAddress, 50001);
//
//                    // 发送数据报
//                    socket.send(packet);
//                } catch (IOException e) {
//                    e.printStackTrace();
//                }
//            }
//        }).start();
//    }
//}

