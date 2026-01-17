package com.zzm.haisi.setting;

import android.os.Bundle;
import android.view.View;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.Spinner;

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

public class UserInfoActivity extends AppCompatActivity {

    private Spinner slaveSpinner;
    private EditText nameEditText;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_user_info);

        // 找到下拉框控件并填充数据
        slaveSpinner = findViewById(R.id.spinner_slave);
        ArrayAdapter<CharSequence> adapter = ArrayAdapter.createFromResource(this, R.array.slave_list, android.R.layout.simple_spinner_item);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        slaveSpinner.setAdapter(adapter);

        // 找到编辑框控件
        nameEditText = findViewById(R.id.editText_name);

        // 找到确认按钮控件
        Button confirmButton = findViewById(R.id.button_confirm);

        // 设置确认按钮点击事件监听器
        confirmButton.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                String name = nameEditText.getText().toString();
                String slave = slaveSpinner.getSelectedItem().toString();

                // 根据输入的从机和用户姓名构造 JSONObject 对象
                JSONObject jsonObject = new JSONObject();
                try {
                    jsonObject.put("slave", slave);
                    jsonObject.put("name", name);
                } catch (JSONException e) {
                    e.printStackTrace();
                }

                // 发送数据到指定服务器
                sendData(jsonObject.toString(), "192.168.10.1", 50002);
            }
        });
    }

    private void sendData(final String data, final String serverAddress, final int serverPort) {
        new Thread(new Runnable() {
            @Override
            public void run() {
                DatagramSocket socket = null;
                try {
                    socket = new DatagramSocket();
                    InetAddress address = InetAddress.getByName(serverAddress);
                    byte[] bytes = data.getBytes();
                    DatagramPacket packet = new DatagramPacket(bytes, bytes.length, address, serverPort);
                    socket.send(packet);
                } catch (SocketException | UnknownHostException e) {
                    e.printStackTrace();
                } catch (IOException e) {
                    e.printStackTrace();
                } finally {
                    if (socket != null) {
                        socket.close();
                    }
                }
            }
        }).start();
    }
}
