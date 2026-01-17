package com.android.jld.myesp;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;

import android.annotation.SuppressLint;
import android.app.Dialog;
import android.content.Context;
import android.net.DhcpInfo;
import android.net.wifi.WifiConfiguration;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;
import android.text.format.Formatter;
import android.util.Log;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.EditText;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

//import com.android.jld.myesp.Utils.CurveView;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Method;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.util.Arrays;
import java.util.Calendar;
import java.util.Date;
import java.util.List;
import java.util.regex.Pattern;

public class MainActivity extends AppCompatActivity {
    /************************************控件********************************************/
    private TextView data_PH, data_Dian, data_Rong, data_Hun, data_SZ, link_show;
    private Button ph, rong, hun, dian, send, link, close;
    private View_Init viewInit;
    private ScrollView ls_scr;
    private TextView ls_data;
    /************************************控件********************************************/
    /************************************数据全局变量********************************************/
    private static final String TAG = "MainActivity";
    private String IP = "0.0.0.0";
    private int PORT = 6000;
    String DataBuf = "";
    private boolean link_start, link_flag;
    private String yz_data = "";
    private Handler handler;//主线程
    private Socket socket;
    private InputStream in;
    private OutputStream out;
    private String esp_data;
    private String ESP_IP = "";

    /************************************数据全局变量********************************************/
    @SuppressLint("MissingInflatedId")
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        getWindow().setStatusBarColor(getResources().getColor(R.color.white));//设置状态栏颜色
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);//实现状态栏文字颜色为暗色
        getSupportActionBar().hide();//隐藏项目标题栏
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        link_flag = true;
        link_start = false;
        view_init();
        handler = new Handler() {//开启线程接收TCP服务器的消息并且处理
            @Override
            public void handleMessage(@NonNull Message msg) {
                super.handleMessage(msg);
                switch (msg.what) {
                    case 1:
                        link_show.setText("已连接设备");
                        break;
                    case 2:
                        link_show.setText("断开连接");
                        break;
                    case 3:
                        String espdata = msg.obj.toString();
                        msg_esp(espdata);
                        break;
                }
            }
        };
    }

    public void view_init() {//控件初始化
        data_PH = findViewById(R.id.PH);
        data_Dian = findViewById(R.id.diandata);
        data_Rong = findViewById(R.id.rongdata);
        data_Hun = findViewById(R.id.hundata);
        data_SZ = findViewById(R.id.shui);
        link = findViewById(R.id.link);
        close = findViewById(R.id.close);
        link_show = findViewById(R.id.link_show);
        send = findViewById(R.id.send);
        ph = findViewById(R.id.ph);
        dian = findViewById(R.id.dian);
        rong = findViewById(R.id.rong);
        hun = findViewById(R.id.hun);

        ls_data = findViewById(R.id.lssj_data);
        ls_scr = findViewById(R.id.lssj_scr);

        viewInit = new View_Init();//处理事件类

        send.setOnClickListener(viewInit);
        link.setOnClickListener(viewInit);
        close.setOnClickListener(viewInit);
        ph.setOnClickListener(viewInit);
        dian.setOnClickListener(viewInit);
        rong.setOnClickListener(viewInit);
        hun.setOnClickListener(viewInit);
        ls_data.setOnLongClickListener(viewInit);
    }

    class View_Init implements View.OnClickListener, View.OnLongClickListener {
        @Override
        public void onClick(View v) {
            if (link_start) {
                switch (v.getId()) {
                    case R.id.send:
                        if (yz_data.length() > 0) {
                            socket_send_mess(yz_data);
                            Toast.makeText(MainActivity.this, "阈值设置指令已发送：" + yz_data, Toast.LENGTH_SHORT).show();
                        } else {
                            Toast.makeText(MainActivity.this, "未设置阈值", Toast.LENGTH_SHORT).show();
                        }
                        break;
                    case R.id.ph:
                        windows_new_set("FPH");//PH值
                        break;
                    case R.id.hun:
                        windows_new_set("FTU");//浑浊度
                        break;
                    case R.id.rong:
                        windows_new_set("FEC");//固体溶解度
                        break;
                    case R.id.dian:
                        windows_new_set("FTD");//电导率
                        break;
                    case R.id.close:
                        socket_close();
                        break;
                }
            } else if (v.getId() == R.id.link) {
                ESP_IP = getIp();
                Toast.makeText(MainActivity.this, "ESP_IP:" + ESP_IP, Toast.LENGTH_SHORT).show();
                socket_link();
            } else {
                Toast.makeText(MainActivity.this, "未连接设备", Toast.LENGTH_SHORT).show();
            }
        }

        @Override
        public boolean onLongClick(View v) {
            if (link_start) {
                switch (v.getId()) {
                    case R.id.lssj_data:
                        lssjdata_clear();
                        break;
                }
            } else {
                Toast.makeText(MainActivity.this, "未连接设备", Toast.LENGTH_SHORT).show();
            }
            return false;
        }
    }

    private void lssjdata_clear() {
        DataBuf = "";
        lssjdata_show("", "");
    }

    public void lssjdata_show(String string, String num) {
        Calendar calendar = Calendar.getInstance();
        int hour = calendar.get(Calendar.HOUR_OF_DAY);
        int minute = calendar.get(Calendar.MINUTE);
        if (string.length() > 0 && num.length() > 0) {
            string= hour + ":" + minute + ":" +string;
            DataBuf =DataBuf + string + "\n";
        } else {
            DataBuf =DataBuf + string;
        }
        ls_data.setText(DataBuf);
        ls_scr.fullScroll(ScrollView.FOCUS_DOWN);
    }

    public void msg_esp(String data) {
        if (data.contains("PH")) {
            String[] split = data.split(":");
            data_print(data_PH, split[1]);
            String datapro = data.replace("PH","PH值");
            lssjdata_show(datapro,"end");
        } else if (data.contains("TU")) {
            String[] split = data.split(":");
            data_print(data_Hun, split[1]);
            String datapro = data.replace("TU","浑浊度");
            lssjdata_show(datapro,"end");
        } else if (data.contains("EC")) {
            String[] split = data.split(":");
            data_print(data_Dian, split[1]);
            String datapro = data.replace("EC","固体溶解度");
            lssjdata_show(datapro,"end");
        } else if (data.contains("TDS")) {
            String[] split = data.split(":");
            data_print(data_Rong, split[1]);
            String datapro = data.replace("TDS", "电导率");
            lssjdata_show(datapro,"end");
        }
    }

    private String getIp() {
        WifiManager mWifiManager = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
        if (mWifiManager != null) {
            DhcpInfo dhcpinfo = mWifiManager.getDhcpInfo();
            IP = Formatter.formatIpAddress(dhcpinfo.gateway);
        } else {
            IP = "192.168.4.1";
        }
        return IP;
    }

    public void socket_link() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                try {
                    link_flag = true;
                    socket = new Socket(ESP_IP, PORT);//创建TCP对象
                    if (socket != null) {
                        out = socket.getOutputStream();//获取输出流
                        in = socket.getInputStream();//获取输入流
                        if (out != null) {
                            out.write("ok".getBytes("UTF-8"));
                        }
                        while (link_flag) {
                            if (in != null) {
                                in = socket.getInputStream();//获取输入流
                                Message message = new Message();
                                byte buff[] = new byte[1024];
                                int len = in.read(buff);
                                if (len > 0) {
                                    esp_data = new String(buff, 0, len);
                                }
                                esp_data = esp_data.replaceAll("\\s+", "");//去除多余的空字符
                                if (esp_data.contains("ok")) {
                                    link_start = true;
                                    message.what = 1;
                                    String data_esp = esp_data;
                                    esp_data = "";
                                    message.obj = data_esp;
                                    handler.sendMessage(message);
                                } else if (esp_data != null && esp_data != "") {
                                    message.what = 3;
                                    String data_esp = esp_data;
                                    esp_data = "";
                                    message.obj = data_esp;
                                    handler.sendMessage(message);
                                }
                            }
                        }
                    }
                } catch (IOException e) {
                    e.printStackTrace();
                }
            }
        }).start();
    }

    public void socket_send_mess(String data) {
        new Thread(new Runnable() {
            @Override
            public void run() {
                try {
                    if (out != null) {
                        out.write(data.getBytes("UTF-8"));
                    }
                } catch (IOException e) {
                    throw new RuntimeException(e);
                }
            }
        }).start();
    }

    private void socket_close() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                link_flag = false;
                link_start = false;
                Message message = new Message();
                message.what = 2;
                handler.sendMessage(message);
                if (in != null && out != null && socket != null) {
                    try {
                        in.close();
                        socket.close();
                        out.close();
                    } catch (IOException e) {
                        e.printStackTrace();
                    }
                }
            }
        }).start();
    }

    /**
     * 创建小窗口设置
     */
    public void windows_new_set(String str) {
        Dialog dialog_set = new Dialog(MainActivity.this);
        dialog_set.setContentView(R.layout.windows_new_set);
        Window window = dialog_set.getWindow();
        if (window != null) {
            WindowManager.LayoutParams layoutParams = window.getAttributes();
            layoutParams.width = 1000;
            layoutParams.height = 700;
            window.setAttributes(layoutParams);
        }
        EditText max_value = dialog_set.findViewById(R.id.max_value);
        EditText min_value = dialog_set.findViewById(R.id.min_value);
        Button set_but = dialog_set.findViewById(R.id.set);
        set_but.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                String str_show = str.replace("F", "");
                String min_text = min_value.getText().toString();
                String min = min_text.replaceAll("\\s", "");
                String max_text = max_value.getText().toString();
                String max = max_text.replaceAll("\\s", "");
                float min_int = Integer.parseInt(min);
                String min_str = String.valueOf(min_int);
                float max_int = Integer.parseInt(max);
                String max_str = String.valueOf(max_int);
                if (min_text.length() > 0 && max_text.length() > 0) {
                    if (isNumber(min.toString()) && isNumber(max.toString())) {
                        if (min_int < max_int) {
                            yz_data = str + min_str + ":" + max_str;
                            Toast.makeText(MainActivity.this, "设置阈值：" + str_show + "最小" + min_text + "最大" + max_text, Toast.LENGTH_SHORT).show();
                        } else {
                            Toast.makeText(MainActivity.this, "请输入阈值的大小按照规则输入", Toast.LENGTH_SHORT).show();
                        }
                    } else {
                        Toast.makeText(MainActivity.this, "设置失败请输入数字", Toast.LENGTH_SHORT).show();
                    }
                } else {
                    Toast.makeText(MainActivity.this, "设置失败请输入数字", Toast.LENGTH_SHORT).show();
                }
                dialog_set.dismiss();
            }
        });
        dialog_set.show();
    }

    public boolean isNumber(String str) {
        String regex = "-?\\d+(\\.\\d+)?";
        return Pattern.matches(regex, str);
    }

    /**
     * 设置数据显示函数
     */
    public void data_print(TextView view, String data) {
        switch (view.getId()) {
            case R.id.PH:
                view.setText("PH值：" + data);
                break;
            case R.id.diandata:
                view.setText("电导率：" + data);
                break;
            case R.id.rongdata:
                view.setText("固体溶解度：" + data);
                break;
            case R.id.hundata:
                view.setText("污浊程度：" + data);
                break;
            case R.id.shui:
                view.setText("水质：" + data);
                break;
        }
    }
}