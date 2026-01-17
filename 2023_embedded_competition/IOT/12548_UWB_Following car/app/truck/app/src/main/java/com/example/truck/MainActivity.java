package com.example.truck;

import androidx.appcompat.app.AppCompatActivity;

import android.content.Intent;
import android.content.res.AssetManager;
import android.graphics.Color;
import android.graphics.Typeface;
import android.os.Build;
import android.os.Bundle;
import android.os.Message;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.TextView;
import android.widget.Toast;


public class MainActivity extends AppCompatActivity {

    String status="";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);


        Button BtSlip = findViewById(R.id.bt_slip);
        TextView tvHead = findViewById(R.id.tv_head);




        //从asset 读取字体
        //得到AssetManager
        AssetManager mgr = getAssets();
        //根据路径得到Typeface
        Typeface tf = Typeface.createFromAsset(mgr, "fonts/DancingScript-Bold.ttf");
        //设置字体
        tvHead.setTypeface(tf);


        final Thread t = new Thread() {
            @Override
            public void run() {
                try {

                    HuaweiIOT hwiot=new HuaweiIOT();
                    System.out.println("获取状态");

                    status=hwiot.getAtt("","status");
                    if(status.equals("OFFLINE")) {
                        status = "设备离线";
                        System.out.println(status);
                    }
                    else if(status.equals("ONLINE"))
                    {
                        status="设备在线";
                        System.out.println(status);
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



    public void next(View view) {


        final Thread t = new Thread() {
            @Override
            public void run() {
                try {

                    HuaweiIOT hwiot=new HuaweiIOT();
                    System.out.println("获取状态");

                    status=hwiot.getAtt("","status");
                    if(status.equals("OFFLINE")) {
                        status = "设备离线";
                        System.out.println(status);
                    }
                    else if(status.equals("ONLINE"))
                    {
                        status="设备在线";
                        System.out.println(status);
                        try {
                            System.out.println("命令下发");
//                            System.out.println("获取温度");
//                           String str=hwiot.getAtt("LED","shadow");
                          // System.out.println(str);
                            hwiot.setCom("start","ON");
                        }
                        catch (Exception e) {
                            e.printStackTrace();
                            System.out.println("下发失败："+e.toString());
                        }
                    }

                }
                catch (Exception e) {
                    e.printStackTrace();
                    System.out.println("获取失败："+e.toString());
                }
            }
        };
        t.start();

        if(status == "设备在线") {

                Intent intent = new Intent();
                //前一个（MainActivity.this）是目前页面，后面一个是要跳转的下一个页面
                intent.setClass(MainActivity.this,info.class);
                startActivity(intent);

        } else {
            Toast.makeText(MainActivity.this, "小车不在状态",Toast.LENGTH_LONG ).show();
        }

    }
}