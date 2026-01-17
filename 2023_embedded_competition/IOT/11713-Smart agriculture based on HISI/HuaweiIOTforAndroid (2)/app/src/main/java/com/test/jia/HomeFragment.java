package com.test.jia;

import android.os.Bundle;
import android.util.Log;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.CompoundButton;
import android.widget.ImageView;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.fragment.app.Fragment;

import org.jetbrains.annotations.NotNull;

public class HomeFragment extends Fragment {

    private Switch mOpenFan;
    private Switch mOpenAlarm;
    private Switch mOpenLight;
    private Switch mOpenPump;
    private TextView panduanAlarm;
    private TextView panduanFan;
    private TextView panduanLight;
    private TextView panduanPump;



    @Nullable
    @org.jetbrains.annotations.Nullable
    @Override
    public View onCreateView(@NonNull @NotNull LayoutInflater inflater, @Nullable @org.jetbrains.annotations.Nullable ViewGroup container, @Nullable @org.jetbrains.annotations.Nullable Bundle savedInstanceState) {
        View view=  LayoutInflater.from(getContext()).inflate(R.layout.home_fragment,container,false);
        mOpenFan = view.findViewById(R.id.openFan);
        mOpenAlarm = view.findViewById(R.id.openAlarm);
        mOpenLight = view.findViewById(R.id.openLight);
        mOpenPump = view.findViewById(R.id.openPump);
        panduanAlarm=view.findViewById(R.id.panduanAlarm);
        panduanFan=view.findViewById(R.id.panduanFan);
        panduanLight=view.findViewById(R.id.panduanLight);
        panduanPump=view.findViewById(R.id.panduanPump);

        initListener();


        return view;
    }

    private void initListener() {
        mOpenLight.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton compoundButton, boolean b) {
                if (b){
                    panduanLight.setText("ON");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.openLight();
                                Log.d("MainActivity", "run:成功返回 ");
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }else {
                    panduanLight.setText("OFF");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.CloseLight();
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }
            }
        });
        mOpenPump.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton compoundButton, boolean b) {
                if (b){
                    panduanPump.setText("ON");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.openPump();
                                Log.d("MainActivity", "run:成功返回 ");
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }else {
                    panduanPump.setText("OFF");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.ClosePump();
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }
            }
        });
        mOpenAlarm.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton compoundButton, boolean b) {
                if (b){
                    panduanAlarm.setText("ON");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.openBEEP();
                                Log.d("MainActivity", "run:成功返回 ");
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }else {
                    panduanAlarm.setText("OFF");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.closeBEEP();
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }
            }
        });
        mOpenFan.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton compoundButton, boolean b) {
                if (b){
                    panduanFan.setText("ON");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.openMotor();
                                Log.d("MainActivity", "run:成功返回 ");
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }else {
                    panduanFan.setText("OFF");
                    Thread t = new Thread() {
                        @Override
                        public void run() {
                            try {
                                HuaweiIOT hwiot=new HuaweiIOT();
                                System.out.println("命令下发");
                                hwiot.CloseMotor();
                            }
                            catch (Exception e) {
                                e.printStackTrace();
                                System.out.println("下发失败："+e.toString());
                            }
                        }
                    };
                    t.start();
                    Toast.makeText(getContext(), "命令下发中",Toast.LENGTH_SHORT ).show();
                }
            }
        });



    }
}
