package com.test.jia;

import android.os.Bundle;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.ImageView;
import android.widget.TextView;
import android.widget.Toast;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.fragment.app.Fragment;

import org.jetbrains.annotations.NotNull;
import org.w3c.dom.Text;

public class FacilityFragment extends Fragment {

    private TextView mAccelx_data;
    private TextView mAccely_data;
    private TextView mAccelz_data;
    private TextView mBeep_data;
    private TextView mTemper_data;
    private TextView mSmokeData;
    private TextView mlight_data;
    private TextView humidity_data;
    private TextView bat_value;
    private TextView infrared_data;
    private TextView statis_data;
    private ImageView updateData;
    @Nullable
    @org.jetbrains.annotations.Nullable
    @Override
    public View onCreateView(@NonNull @NotNull LayoutInflater inflater, @Nullable @org.jetbrains.annotations.Nullable ViewGroup container, @Nullable @org.jetbrains.annotations.Nullable Bundle savedInstanceState) {
        View view=  LayoutInflater.from(getContext()).inflate(R.layout.facility_fragment,container,false);
        mAccelx_data = view.findViewById(R.id.accelx_data);
        mAccely_data=view.findViewById(R.id.accely_data);
        mAccelz_data=  view.findViewById(R.id.accelz_data);
        mBeep_data= view.findViewById(R.id.beep_data);
        mTemper_data= view.findViewById(R.id.temper_data);
        mSmokeData= view.findViewById(R.id.smole_data);
        mlight_data=view.findViewById(R.id.light_data);
        humidity_data=view.findViewById(R.id.humidity_data);
        bat_value=view.findViewById(R.id.bat_value);
        infrared_data=view.findViewById(R.id.infrared_data);
        statis_data=view.findViewById(R.id.statis_data);
        updateData= view.findViewById(R.id.updateData);
        initData();
        return view;
    }

    private void initData() {

        final Thread t = new Thread() {
            @Override
            public void run() {
                try {
                    HuaweiIOT hwiot=new HuaweiIOT();
                    System.out.println("获取状态");
                    String str="";
                    str=hwiot.getAtt("","status");
                    if(str.equals("OFFLINE")) {
                        str = "设备离线";
                    }
                    else if(str.equals("ONLINE"))
                    {
                        str="设备在线";
                    }
                    String finalStr = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            statis_data.setText(finalStr);
                        }
                    });

                    System.out.println("获取温度");
                    str=hwiot.getAtt("Temperature","shadow");
                    String finalStr1 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            mTemper_data.setText(finalStr1 +"℃");
                        }
                    });

                    System.out.println("获取成功，温度："+str);
                    str=hwiot.getAtt("Humidity","shadow");

                    String finalStr2 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            humidity_data.setText(finalStr2 +"%");
                        }
                    });
                    System.out.println("获取成功，湿度："+str);
                    str=hwiot.getAtt("Luminance","shadow");

                    String finalStr3 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            mlight_data.setText(finalStr3 +"lx");
                        }
                    });
                    System.out.println("获取成功，光照强度："+str);

                    str=  hwiot.getAtt("Accel_x","shadow");
                    String finalStr4 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            mAccelx_data.setText(finalStr4 +"");
                        }
                    });
                    str= hwiot.getAtt("Accel_y","shadow");
                    String finalStr5 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            mAccely_data.setText(finalStr5 +"");
                        }
                    });
                    str= hwiot.getAtt("Accel_z","shadow");
                    String finalStr6 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            mAccelz_data.setText(finalStr6 +"");
                        }
                    });
                    str= hwiot.getAtt("smokevalue","shadow");
                    String finalStr7 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            mSmokeData.setText(finalStr7 +"");
                        }
                    });
                    str= hwiot.getAtt("bat_value","shadow");
                    String finalStr8 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            bat_value.setText(finalStr8 +"");
                        }
                    });
                    str= hwiot.getAtt("Infrared_Status","shadow");
                    String finalStr9 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            infrared_data.setText(finalStr9 +"");
                        }
                    });
                    str= hwiot.getAtt("BEEPStatus","shadow");
                    String finalStr10 = str;
                    getActivity().runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            mBeep_data.setText(finalStr10 +"");
                        }
                    });
                }
                catch (Exception e) {
                    e.printStackTrace();
                    System.out.println("获取失败："+e.toString());
                }
            }
        };
        t.start();
        Toast.makeText(getContext(), "属性获取中",Toast.LENGTH_LONG ).show();


        updateData.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                final Thread t = new Thread() {
                    @Override
                    public void run() {
                        try {
                            HuaweiIOT hwiot=new HuaweiIOT();
                            System.out.println("获取状态");
                            String str="";
                            str=hwiot.getAtt("","status");
                            if(str.equals("OFFLINE")) {
                                str = "设备离线";
                            }
                            else if(str.equals("ONLINE"))
                            {
                                str="设备在线";
                            }
                            String finalStr = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    statis_data.setText(finalStr);
                                }
                            });

                            System.out.println("获取温度");
                            str=hwiot.getAtt("Temperature","shadow");
                            String finalStr1 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    mTemper_data.setText(finalStr1 +"℃");
                                }
                            });

                            System.out.println("获取成功，温度："+str);
                            str=hwiot.getAtt("Humidity","shadow");

                            String finalStr2 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    humidity_data.setText(finalStr2 +"%");
                                }
                            });
                            System.out.println("获取成功，湿度："+str);
                            str=hwiot.getAtt("Luminance","shadow");

                            String finalStr3 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    mlight_data.setText(finalStr3 +"lx");
                                }
                            });
                            System.out.println("获取成功，光照强度："+str);

                            str=  hwiot.getAtt("Accel_x","shadow");
                            String finalStr4 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    mAccelx_data.setText(finalStr4 +"");
                                }
                            });
                            str= hwiot.getAtt("Accel_y","shadow");
                            String finalStr5 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    mAccely_data.setText(finalStr5 +"");
                                }
                            });
                            str= hwiot.getAtt("Accel_z","shadow");
                            String finalStr6 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    mAccelz_data.setText(finalStr6 +"");
                                }
                            });
                            str= hwiot.getAtt("smokevalue","shadow");
                            String finalStr7 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    mSmokeData.setText(finalStr7 +"");
                                }
                            });
                            str= hwiot.getAtt("bat_value","shadow");
                            String finalStr8 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    bat_value.setText(finalStr8 +"");
                                }
                            });
                            str= hwiot.getAtt("Infrared_Status","shadow");
                            String finalStr9 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    infrared_data.setText(finalStr9 +"");
                                }
                            });
                            str= hwiot.getAtt("BEEPStatus","shadow");
                            String finalStr10 = str;
                            getActivity().runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    mBeep_data.setText(finalStr10 +"");
                                }
                            });
                        }
                        catch (Exception e) {
                            e.printStackTrace();
                            System.out.println("获取失败："+e.toString());
                        }
                    }
                };
                t.start();
                Toast.makeText(getContext(), "属性获取中",Toast.LENGTH_LONG ).show();
            }
        });
    }


}
