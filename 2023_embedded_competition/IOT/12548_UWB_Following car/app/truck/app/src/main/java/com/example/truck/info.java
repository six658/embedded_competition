package com.example.truck;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;

import android.annotation.SuppressLint;
import android.content.Intent;
import android.content.res.AssetManager;
import android.graphics.Typeface;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Message;
import android.view.View;
import android.widget.Button;
import android.widget.TextView;
import android.widget.Toast;

public class info extends AppCompatActivity {

    private TextView get_weight;
    private TextView get_battery;
    private TextView get_status;
    private Button btFollow;


    private Handler mHandler = new Handler(Looper.myLooper()){
        @Override
        public void handleMessage(@NonNull Message msg) {
            super.handleMessage(msg);
            if(msg.what == 0) {
                String truck_Status = (String) msg.obj;
                get_status.setText(truck_Status);
            } else if(msg.what == 1) {
                String truck_battery = (String) msg.obj;
                get_battery.setText(truck_battery);
            } else if(msg.what == 2) {
                String truck_weight = (String) msg.obj;
                get_weight.setText(truck_weight);
            }
        }
    };



    @SuppressLint("MissingInflatedId")
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_info);

        get_weight = findViewById(R.id.tv_weight);
        get_status = findViewById(R.id.tv_status);
        get_battery = findViewById(R.id.tv_battery);
        btFollow = findViewById(R.id.bt_follow);
        TextView tvTitle = findViewById(R.id.tv_head);
//        //从asset 读取字体
//        //得到AssetManager
//        AssetManager mgr = getAssets();
//        //根据路径得到Typeface
//        Typeface tf = Typeface.createFromAsset(mgr, "fonts/DancingScript-Bold.ttf");
////        //设置字体
//        tvTitle.setTypeface(tf);

        final Thread t = new Thread() {
            @Override
            public void run() {
                try {

                    while(true)
                    {
                        String status;

                        Message mg_status = new Message();
                        mg_status.what = 0;

                        Message  mg_battery = new Message();
                        mg_battery.what = 1;

                        Message mg_weight = new Message();
                        mg_weight.what = 2;

                        HuaweiIOT hwiot=new HuaweiIOT();
                        System.out.println("获取状态");

                        status=hwiot.getAtt("","status");
                        if(status.equals("OFFLINE")) {
//                            Toast.makeText(info.this, "小车断开",Toast.LENGTH_LONG ).show();
//                            Intent intent = new Intent();
//                            //前一个（MainActivity.this）是目前页面，后面一个是要跳转的下一个页面
//                            intent.setClass(info.this,MainActivity.class);
//                            startActivity(intent);
                            status = "设备离线";
                            System.out.println(status);

                            mg_status.obj = status;
                            mHandler.sendMessage(mg_status);

                            status ="0";
                            mg_battery.obj = status;
                            mHandler.sendMessage(mg_battery);

                            status = "0";
                            mg_weight.obj = status;
                            mHandler.sendMessage(mg_weight);

                        }
                        else if(status.equals("ONLINE"))
                        {
                            status="小车就绪";
                            System.out.println(status);

                            mg_status.obj = status;
                            mHandler.sendMessage(mg_status);

                            status =hwiot.getAtt("Battery","shadow");
                            mg_battery.obj = status;
                            mHandler.sendMessage(mg_battery);

                            status = hwiot.getAtt("Weight","shadow");
                            mg_weight.obj = status;
                            mHandler.sendMessage(mg_weight);
                        }
                        else
                        {
                            System.out.println("产品未激活");
                        }


                        Thread.sleep(1000);
                    }

                }
                catch (Exception e) {
                    e.printStackTrace();
                    System.out.println("获取失败："+e.toString());
                }
            }
        };
        t.start();
    }

    public void end(View view) {
            final Thread t = new Thread() {
            @Override
            public void run() {
                try {
                    HuaweiIOT hwiot=new HuaweiIOT();
                    hwiot.setCom("start","OFF");
                }
                catch (Exception e) {
                    e.printStackTrace();
                    System.out.println("断开失败："+e.toString());
                }
            }
        };
        t.start();
        Intent intent = new Intent();
        //前一个（MainActivity.this）是目前页面，后面一个是要跳转的下一个页面
        intent.setClass(info.this,MainActivity.class);
        startActivity(intent);
//        final Thread t = new Thread() {
//            @Override
//            public void run() {
//                try {
//                    HuaweiIOT hwiot=new HuaweiIOT();
//                    hwiot.setCom("start","OFF");
//                  //  Toast.makeText(info.this, "用车结束",Toast.LENGTH_LONG ).show();
//                    Intent intent = new Intent();
//                    //前一个（MainActivity.this）是目前页面，后面一个是要跳转的下一个页面
//                    intent.setClass(info.this,MainActivity.class);
//                    startActivity(intent);
//                }
//                catch (Exception e) {
//                    e.printStackTrace();
//                    System.out.println("断开失败："+e.toString());
//                }
//            }
//        };
//        t.start();
    }

    public void follow(View view) {
        if (btFollow.getText().equals("One-Tap Follow"))
        {
            btFollow.setText("Stop Following");
            final Thread t = new Thread() {
                @Override
                public void run() {
                    try {
                        HuaweiIOT hwiot=new HuaweiIOT();
                        hwiot.setCom2("readyGo","ON");
                    }
                    catch (Exception e) {
                        e.printStackTrace();
                        System.out.println("断开失败："+e.toString());
                    }
                }
            };
            t.start();
        }
        else
        {
            btFollow.setText("One-Tap Follow");
            final Thread t = new Thread() {
                @Override
                public void run() {
                    try {
                        HuaweiIOT hwiot=new HuaweiIOT();
                        hwiot.setCom2("readyGo","OFF");
                    }
                    catch (Exception e) {
                        e.printStackTrace();
                        System.out.println("断开失败："+e.toString());
                    }
                }
            };
            t.start();
        }

    }
}