package com.example.speakandlisten.Activity;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanResult;
import android.content.BroadcastReceiver;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.ServiceConnection;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.graphics.Camera;
import android.graphics.Color;
import android.location.LocationManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.StrictMode;
import android.provider.MediaStore;
import android.util.Log;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.BaseAdapter;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;

import androidx.annotation.Nullable;
import androidx.annotation.RequiresApi;
import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;
import androidx.core.content.FileProvider;
import androidx.recyclerview.widget.LinearLayoutManager;
import androidx.recyclerview.widget.RecyclerView;

import com.example.speakandlisten.network.ServiceGenerator;
import com.example.speakandlisten.Database.Dao;
import com.example.speakandlisten.Database.DatabaseHelper;
import com.example.speakandlisten.Database.Dijktra_Date;
import com.example.speakandlisten.R;
import com.example.speakandlisten.adapter.DiscernResultAdapter;
import com.example.speakandlisten.model.GetDiscernResultResponse;
import com.example.speakandlisten.model.GetTokenResponse;
import com.example.speakandlisten.network.ApiService;
import com.example.speakandlisten.network.NetCallBack;
import com.example.speakandlisten.service.BluetoothLeService;
import com.example.speakandlisten.toolkit.DictationResult;
import com.example.speakandlisten.toolkit.BluetoothMessage;
import com.example.speakandlisten.toolkit.ParseLeAdvData;
import com.example.speakandlisten.util.Base64Util;
import com.example.speakandlisten.util.Constant;
import com.example.speakandlisten.util.FileUtil;
import com.example.speakandlisten.util.GsonUtils;
import com.example.speakandlisten.util.HttpUtil;
import com.example.speakandlisten.util.SPUtils;
import com.google.android.material.bottomsheet.BottomSheetDialog;
import com.google.gson.Gson;
import com.google.gson.JsonArray;
import com.google.gson.JsonObject;
import com.google.gson.reflect.TypeToken;
import com.iflytek.cloud.RecognizerListener;
import com.iflytek.cloud.RecognizerResult;
import com.iflytek.cloud.SpeechConstant;
import com.iflytek.cloud.SpeechError;
import com.iflytek.cloud.SpeechRecognizer;
import com.iflytek.cloud.SpeechSynthesizer;
import com.iflytek.cloud.SpeechUtility;
import com.iflytek.cloud.SynthesizerListener;
import com.tbruyelle.rxpermissions2.RxPermissions;

import org.json.JSONObject;

import java.io.File;
import java.io.IOException;
import java.io.UnsupportedEncodingException;
import java.lang.reflect.Array;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.Vector;
import java.util.concurrent.locks.ReentrantLock;

import retrofit2.Call;
import retrofit2.Response;

import static java.lang.Thread.sleep;
import static org.json.JSONObject.*;


public class MainActivity extends BasActivity {
    private boolean daoda = false;
    private boolean wancheng;
    private boolean kaiqi;


    private String jsonString = "";
    private String myparam = "";
    private String mytoken = "";
    private String obj_result = "";
    private Button photo_btn;
    private static final String TAG = "MainActivity";
    private static final int RFID = 12;//RFID数据长度
    private static final int DISTANCE = 9;//距离数据长度
    private int distance = 99999;//障碍距离
    private String bluedata;
    boolean takephoto = false;
    private ReentrantLock lock = new ReentrantLock();
    private ReentrantLock lock1 = new ReentrantLock();
    private boolean hasPhotoTakenAtCurrentDistance = false;
    /**
     * 打开相册
     */
    private static final int OPEN_ALBUM_CODE = 100;
    /**
     * 打开相机
     */
    private static final int TAKE_PHOTO_CODE = 101;
    /**
     * Api服务
     */
    private ApiService service;
    /**
     * 鉴权Toeken
     */
    private String accessToken;
    /**
     * 显示图片
     */
    private ImageView ivPicture;
    /**
     * 进度条
     */
    private ProgressBar pbLoading;
    /**
     * 底部弹窗
     */
    private BottomSheetDialog bottomSheetDialog;
    /**
     * 弹窗视图
     */
    private View bottomView;
    private RxPermissions rxPermissions;
    private File outputImage;

    /**
     * @Author ChenSen
     * @Description 语音识别合成模块定义
     */
    Boolean LongPress_Flag = false;  //标示是长按还是短按
    static String now_rfid;
    static boolean isfirst = false;//用于多个前继点进行判断踩到的第一个点是否在路径上
    static String finallocation = "";
    static Dijktra_Date dijktra_date = new Dijktra_Date()   ;
    DatabaseHelper helper = new DatabaseHelper(this);
    Dao dao = new Dao(this);
    protected static int my_i;//局部参数
    Vector<Integer> path = new Vector<Integer>();//规划的路线
    private static String APPID = "3f6ccfa0";//在科大讯飞申请的APPID
    private boolean isSpeak = false;
    String welcome = "智慧行走辅助系统已为您启动服务,若您对本系统操作流程尚不熟悉，可对我说使用说明,若需要进行路线导航，请对我说导航";//欢迎语 盲人导航系统正在为您服务，如果不熟悉本系统，您可以对我说使用说明，如需导航，请对我说导航

    // 听写结果字符串（多个Json的列表字符串）
    private String dictationResultStr = "[";

    public static String HEART_RATE_MEASUREMENT = "0000ffe1-0000-1000-8000-00805f9b34fb";
    // 扫描蓝牙按钮
    private Button scan_btn;
    // 蓝牙适配器
    private BluetoothAdapter mBluetoothAdapter;

    //21以上的扫描回调
    private ScanCallback mScanCallback;

    //蓝牙连接状态
    private boolean mConnected = false;

    //扫描装置
    private BluetoothLeScanner mBluetoothLeScanner;

    //蓝牙service,负责后台的蓝牙服务
    private static BluetoothLeService mBluetoothLeService;

    //蓝牙地址
    private String mDeviceAddress = "DF:59:E8:FB:BE:60";

    //文本框，显示接受的内容
    private TextView rev_tv;
    //全屏按钮，用于退出导航
    private Button exit;

    Intent gattServiceIntent;

    // 自定义Adapter
    LeDeviceListAdapter mleDeviceListAdapter;
    // listview显示扫描到的蓝牙信息
    //ListView lv;
    // 描述扫描蓝牙的状态
    private boolean mScanning;
    private boolean scan_flag;
    private Handler mHandler;
    int REQUEST_ENABLE_BT = 1;
    // 蓝牙扫描时间
    private static final long SCAN_PERIOD = 10000;

    private String rfid = "";

    private ArrayList<ArrayList<BluetoothGattCharacteristic>> mGattCharacteristics = new ArrayList<ArrayList<BluetoothGattCharacteristic>>();
    //蓝牙特征值
    private static BluetoothGattCharacteristic target_chara = null;
    public static  byte[] revDataForCharacteristic;
    private Handler mhandler = new Handler();

    private boolean receptionHex = true;

    /**
     * --------------------------------------------onCreate方法-----------------------------------------------------
     */
    @Override
    public void onCreate(Bundle savedInstanceState)
    {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        //建立物体识别服务连接
        service = ServiceGenerator.createService(ApiService.class);
        bottomSheetDialog = new BottomSheetDialog(this);
        bottomView = getLayoutInflater().inflate(R.layout.dialog_bottom, null);
        rxPermissions = new RxPermissions(this);
        //申请位置权限
        initPermissions();
        // 初始化蓝牙
        init_ble();

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
            setScanCallBack();
        scan_flag = true;
        // 自定义适配器
        mleDeviceListAdapter = new LeDeviceListAdapter();

        //主界面控件定义
        scan_btn = (Button) this.findViewById(R.id.scan_dev_btn);
        rev_tv = (TextView) this.findViewById(R.id.rev_tv);
        exit = (Button)this.findViewById(R.id.exit);
        photo_btn = (Button) this.findViewById(R.id.photo_btn);

        //监听exit按钮长按事件
        btn_listener b1 = new btn_listener();//长按按钮监听
        exit.setOnLongClickListener(b1);
        //监听exit按钮短按事件
        btn_shortlistener b2 = new btn_shortlistener();//断案按钮监听
        exit.setOnClickListener(b2);

        /* 启动蓝牙service */
        gattServiceIntent = new Intent(this, BluetoothLeService.class);
        //模拟按键点击事件触发蓝牙连接
        rev_tv.post(new Runnable() {
            @Override
            public void run() {
                scan_btn.performClick();
            }
        });

        //监听scan_btn
        scan_btn.setOnClickListener(new View.OnClickListener(){
            @Override
            public void onClick(View v){
                if (scan_flag)
                {
                    mleDeviceListAdapter = new LeDeviceListAdapter();
                    //lv.setAdapter(mleDeviceListAdapter);
                    scanLeDevice(true);
                } else {
                    scanLeDevice(false);
                    scan_btn.setText("扫描设备");
                }
                if (mScanning) {
                    /* 停止扫描设备 */
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                        mBluetoothLeScanner.stopScan(mScanCallback);
                    else
                        mBluetoothAdapter.stopLeScan(mLeScanCallback);
                    mScanning = false;
                }
                bindService(gattServiceIntent, mServiceConnection, BIND_AUTO_CREATE);
            }
        });
        mHandler = new Handler();
        /**
         * @Author ChenSen
         * @Description 语音识别合成方法定义
         */
        dijktra_date.insert(dijktra_date.dijktra);
        helper.getWritableDatabase();
        speakText(welcome);
    }

    /**
     * @Author ChenSen
     * @Description 语音识别合成方法定义
     */
    /*首页语音识别*/
    protected void Speech(){
        dictationResultStr = "[";
        // 语音配置对象初始化
        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        // 1.创建SpeechRecognizer对象，第2个参数：本地听写时传InitListener
        SpeechRecognizer mIat = SpeechRecognizer.createRecognizer(
                MainActivity.this, null);
        //设置语法ID和 SUBJECT 为空，以免因之前有语法调用而设置了此参数；或直接清空所有参数，具体可参考 DEMO 的示例。
        mIat.setParameter( SpeechConstant.CLOUD_GRAMMAR, null );
        mIat.setParameter( SpeechConstant.SUBJECT, null );
//设置返回结果格式，目前支持json,xml以及plain 三种格式，其中plain为纯听写文本内容
        mIat.setParameter(SpeechConstant.RESULT_TYPE, "json");
//此处engineType为“cloud”
        mIat.setParameter( SpeechConstant.ENGINE_TYPE, "cloud" );
//设置语音输入语言，zh_cn为简体中文
        mIat.setParameter(SpeechConstant.LANGUAGE, "zh_cn");
//设置结果返回语言
        mIat.setParameter(SpeechConstant.ACCENT, "mandarin");
// 设置语音前端点:静音超时时间，单位ms，即用户多长时间不说话则当做超时处理
//取值范围{1000～10000}
        mIat.setParameter(SpeechConstant.VAD_BOS, "5000");
//设置语音后端点:后端点静音检测时间，单位ms，即用户停止说话多长时间内即认为不再输入， 
//自动停止录音，范围{0~10000}
        mIat.setParameter(SpeechConstant.VAD_EOS, "1800");
//设置标点符号,设置为"0"返回结果无标点,设置为"1"返回结果有标点
        mIat.setParameter(SpeechConstant.ASR_PTT,"0");
        
        
        // 开始听写
        mIat.startListening(mRecognizerListener);
    }
    private RecognizerListener mRecognizerListener = new RecognizerListener() {

        @Override
        public void onBeginOfSpeech() {
        }
        @Override
        public void onError(SpeechError error) {
            Log.e(TAG, "语音识别错误: " + error.getPlainDescription(true));
        }

        @Override
        public void onEndOfSpeech() {
        }
        @Override
        public void onResult(RecognizerResult results, boolean isLast) {
            Log.d(TAG, "语音识别到: " +results.getResultString());
            // TODO 自动生成的方法存根
            // Log.d("Result", results.getResultString());
            // contentTv.setText(results.getResultString());
            if (!isLast) {
                dictationResultStr += results.getResultString() + ",";
            } else {
                dictationResultStr += results.getResultString() + "]";
            }
            if (isLast) {
                // 解析Json列表字符串
                Gson gson = new Gson();
                List<DictationResult> dictationResultList = gson
                        .fromJson(dictationResultStr,
                                new TypeToken<List<DictationResult>>() {
                                }.getType());
                String finalResult = "";
                for (int i = 0; i < dictationResultList.size() - 1; i++) {
                    finalResult += dictationResultList.get(i)
                            .toString();
                }
                if(rfid.equals(""))speakText("请您先尝试感应盲道上的电子标签点位，以便我们精准定位您的当前位置。");// 请先尝试识别到盲道上的电子标签点，以便我们确认您的位置。
                else if(finalResult.equals("导航"))
                {
                  speakText4("智慧行走辅助系统已为您开启导航进程，是否需要启动路况识别功能");// 盲人导航系统正在为您导航,是否启动路况识别功能
                }
                else if(finalResult.equals(""))
                {
                    Speech();
                }
                else if(finalResult.equals("当前位置"))
                {
                    String now_position = dao.curPositionQuery(rfid);
                    speakText("当前，您所处的位置已精准定位为"+ now_position);// 您当前的位置是
                }
                else if(finalResult.equals("使用说明")){
                    speakText("您只需说出导航，即可获取导航指引服务。在导航过程中，您可自主选择开启或不启动路况识别功能，若开启该功能，系统将对行进途中的障碍物进行实时检测并语音播报。未开启导航时，您只需说出当前位置，即可精准确认当前所在位置。");
                }// 您可以通过说，导航，来获取导航服务，在导航服务中，你可以选择启动或者不启动路况识别功能，若启动路况识别功能，则会对行走过程中的障碍物进行识别播报，在非导航过程中，您可以通过说，当前位置，来确定自己所在的位置
                else
                {
                    speakText("当前未检测到有效指令，请重新表述您需要执行的操作");// 未识别到正确指令，请重复您想进行的操作
                }
            }
        }

        @Override
        public void onVolumeChanged(int volume, byte[] data) {
        }

        @Override
        public void onEvent(int eventType, int arg1, int arg2, Bundle obj) {

        }
    };

    protected void Speech2(){
        dictationResultStr = "[";
        // 语音配置对象初始化
        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        // 1.创建SpeechRecognizer对象，第2个参数：本地听写时传InitListener
        SpeechRecognizer mIat = SpeechRecognizer.createRecognizer(
                MainActivity.this, null);
        //设置语法ID和 SUBJECT 为空，以免因之前有语法调用而设置了此参数；或直接清空所有参数，具体可参考 DEMO 的示例。
        mIat.setParameter( SpeechConstant.CLOUD_GRAMMAR, null );
        mIat.setParameter( SpeechConstant.SUBJECT, null );
//设置返回结果格式，目前支持json,xml以及plain 三种格式，其中plain为纯听写文本内容
        mIat.setParameter(SpeechConstant.RESULT_TYPE, "json");
//此处engineType为“cloud”
        mIat.setParameter( SpeechConstant.ENGINE_TYPE, "cloud" );
//设置语音输入语言，zh_cn为简体中文
        mIat.setParameter(SpeechConstant.LANGUAGE, "zh_cn");
//设置结果返回语言
        mIat.setParameter(SpeechConstant.ACCENT, "mandarin");
// 设置语音前端点:静音超时时间，单位ms，即用户多长时间不说话则当做超时处理
//取值范围{1000～10000}
        mIat.setParameter(SpeechConstant.VAD_BOS, "5000");
//设置语音后端点:后端点静音检测时间，单位ms，即用户停止说话多长时间内即认为不再输入，
//自动停止录音，范围{0~10000}
        mIat.setParameter(SpeechConstant.VAD_EOS, "1800");
//设置标点符号,设置为"0"返回结果无标点,设置为"1"返回结果有标点
        mIat.setParameter(SpeechConstant.ASR_PTT,"0");


        // 开始听写
        mIat.startListening(mRecognizerListener2);
    }
    private RecognizerListener mRecognizerListener2 = new RecognizerListener() {

        @Override
        public void onBeginOfSpeech() {
        }
        @Override
        public void onError(SpeechError error) {
        }

        @Override
        public void onEndOfSpeech() {
        }
        @Override
        public void onResult(RecognizerResult results, boolean isLast) {
            Log.d(TAG, results.getResultString());
            // TODO 自动生成的方法存根
            // Log.d("Result", results.getResultString());
            // contentTv.setText(results.getResultString());
            if (!isLast) {
                dictationResultStr += results.getResultString() + ",";
            } else {
                dictationResultStr += results.getResultString() + "]";
            }
            if (isLast) {
                // 解析Json列表字符串
                Gson gson = new Gson();
                List<DictationResult> dictationResultList = gson
                        .fromJson(dictationResultStr,
                                new TypeToken<List<DictationResult>>() {
                                }.getType());
                String finalResult = "";
                for (int i = 0; i < dictationResultList.size() - 1; i++) {
                    finalResult += dictationResultList.get(i)
                            .toString();
                }
                if(finalResult.equals("启动"))
                {
                    kaiqi = true;
                    speakText1("路况识别功能已成功启动，请告知您的目标地点");// 路况识别功能已启动，请说出您想到达的目的地
                }
                else if(finalResult.equals("不启动"))
                {
                    kaiqi = false;
                    speakText1("路况识别功能暂未启动，请告知您的目标地点");// 路况识别功能未启动，请说出您想到达的目的地
                }
                else
                {
                    speakText4("当前未检测到有效指令，若需要启用路况识别功能，请说出启动，无需启用则请说不启动");//未识别到正确指令，如需路况识别功能，请说启动，无需请说不启动
                }
            }
        }

        @Override
        public void onVolumeChanged(int volume, byte[] data) {
        }

        @Override
        public void onEvent(int eventType, int arg1, int arg2, Bundle obj) {

        }
    };


    /**
     * @Author ChenSen
     * @Description 导航听写
     */
    //导航语音识别
    protected void vitSpeech(){
        dictationResultStr = "[";
        // 语音配置对象初始化
        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        // 1.创建SpeechRecognizer对象，第2个参数：本地听写时传InitListener
        SpeechRecognizer mIat = SpeechRecognizer.createRecognizer(
                MainActivity.this, null);
        //设置语法ID和 SUBJECT 为空，以免因之前有语法调用而设置了此参数；或直接清空所有参数，具体可参考 DEMO 的示例。
        mIat.setParameter( SpeechConstant.CLOUD_GRAMMAR, null );
        mIat.setParameter( SpeechConstant.SUBJECT, null );
//设置返回结果格式，目前支持json,xml以及plain 三种格式，其中plain为纯听写文本内容
        mIat.setParameter(SpeechConstant.RESULT_TYPE, "json");
//此处engineType为“cloud”
        mIat.setParameter( SpeechConstant.ENGINE_TYPE, "cloud" );
//设置语音输入语言，zh_cn为简体中文
        mIat.setParameter(SpeechConstant.LANGUAGE, "zh_cn");
//设置结果返回语言
        mIat.setParameter(SpeechConstant.ACCENT, "mandarin");
// 设置语音前端点:静音超时时间，单位ms，即用户多长时间不说话则当做超时处理
//取值范围{1000～10000}
        mIat.setParameter(SpeechConstant.VAD_BOS, "5000");
//设置语音后端点:后端点静音检测时间，单位ms，即用户停止说话多长时间内即认为不再输入，
//自动停止录音，范围{0~10000}
        mIat.setParameter(SpeechConstant.VAD_EOS, "1800");
//设置标点符号,设置为"0"返回结果无标点,设置为"1"返回结果有标点
        mIat.setParameter(SpeechConstant.ASR_PTT,"0");
        // 开始听写
        mIat.startListening(mRecognizerListener1);
    }
    private RecognizerListener mRecognizerListener1 = new RecognizerListener() {
        @Override
        public void onBeginOfSpeech() {
        }
        @Override
        public void onError(SpeechError error) {
        }
        @Override
        public void onEndOfSpeech() {
        }
        @Override
        public void onResult(RecognizerResult results, boolean isLast) {
            Log.d(TAG, results.getResultString());
            // TODO 自动生成的方法存根
            // Log.d("Result", results.getResultString());
            // contentTv.setText(results.getResultString());
            if (!isLast) {
                dictationResultStr += results.getResultString() + ",";
            } else {
                dictationResultStr += results.getResultString() + "]";
            }
            if (isLast) {
                // 解析Json列表字符串
                Gson gson = new Gson();
                List<DictationResult> dictationResultList = gson
                        .fromJson(dictationResultStr,
                                new TypeToken<List<DictationResult>>() {
                                }.getType());
                String finalResult2 = "";



                for (int i = 0; i < dictationResultList.size() - 1; i++) {
                    finalResult2 += dictationResultList.get(i)
                            .toString();
                }
                if(rfid.equals("") )speakText1("请您先尝试感应盲道上的电子标签点位，以便我们精准定位您的当前位置。");// 请先尝试识别到盲道上的电子标签点，以便我们确认您的位置。
                    else if (!finalResult2.equals("") && dao.destinationQuery(finalResult2)) {

                        finallocation = finalResult2;
                        my_i = 0;
                        path = dao.pathQuery(rfid, finallocation, dijktra_date);
                        isfirst = true;
                        now_rfid = rfid;
                        speakText2("当前正为您规划至" + finalResult2 + "的行进路线，若需中途退出导航，长按屏幕即可。请沿当前方向直行");// 正在规划前往 的路线,如需中途退出导航，请常按屏幕，请直行

                    } else if (finalResult2.equals("退出导航")) {
                        speakText("当前正在执行导航退出操作。" + welcome);// 正在退出导航。
                    } else if (finalResult2.equals("当前位置")) {
                        String now_position = dao.curPositionQuery(rfid);
                        speakText1("当前已定位您的位置为，" + now_position + "。请告知您的目标地点");// 您当前的位置是, 请说出你想到达的目的地
                    } else {
                        speakText1("未能清晰捕捉到您的目标地点，请重新表述");// 未听清您想到达的目的地，请再说一遍
                    }
                }
        }

        @Override
        public void onVolumeChanged(int volume, byte[] data) {
        }

        @Override
        public void onEvent(int eventType, int arg1, int arg2, Bundle obj) {
        }
    };






    //导向方法
    private  void route() {
        Thread s1 = new Thread(s1run);
        s1.start();
    }
    private Runnable s1run = new Runnable() {
        Object obj = new Object();
        @Override
        public synchronized void run() {
            while(!daoda){
                try {
                    lock.lock();
                    String a = "";
                    Log.d("qweasdzxc", Integer.toString(my_i));
                    for (int j = 0; j < path.size(); j++) {
                        a += path.elementAt(j);
                    }
                    if (!takephoto && distance <= 50) {
                        wancheng = true;
                        takephoto = true;
                        try {
                            speakText2("前方检测到障碍物，当前正在识别中，请稍作等待！");// 识别到前方有障碍物。正在识别中，请稍候！
                            sleep(1000);
                        } catch (InterruptedException e) {
                            e.printStackTrace();
                        } finally {
                           // turnOnCamera();
                            //rev_tv.post(new Runnable() {
                              //  @Override
                                //public void run() {
                                //    photo_btn.performClick();
                             //  }
                          // });
                        }
                        while(wancheng){

                        }
                    }
                    if (my_i <= path.size() - 1 && !now_rfid.equals(rfid)) {
                        //判断下一个点是否踩对
                        if (dao.rfidQuery(dao.detination_noQuery(finallocation)).equals(rfid)) {
                            daoda = true;
                            speakText1(finallocation + "已抵达目的地，本次导航已结束。您可选择说出退出导航，或告知下一个目标地点的名称。");// 到了，本次导航到此结束，你可以说退出导航或者说出下一个目的地的名称
                        } else {
                            now_rfid = rfid;
                            if (path.indexOf(dao.rfid_noQuery(rfid)) != -1 && path.indexOf(dao.rfid_noQuery(rfid)) >= my_i) {
                                my_i = path.indexOf(dao.rfid_noQuery(rfid));
                                if (dao.constructionQuery(rfid)) {
                                    String now_position = dao.curPositionQuery(rfid);
                                    speakText2("当前正途经" + now_position);// 正在经过
                                    try {
                                        sleep(4000);
                                    } catch (InterruptedException e) {
                                        e.printStackTrace();
                                    }
                                }
                                speakText2(dao.directionQuery(path.elementAt(my_i - 1), path.elementAt(my_i), path.elementAt(my_i + 1)));
                                my_i++;
                            } else {
                                if (dao.constructionQuery(rfid)) {
                                    String now_position = dao.curPositionQuery(rfid);
                                    speakText2("当前正途经" + now_position);// 正在经过
                                    try {
                                        sleep(4000);
                                    } catch (InterruptedException e) {
                                        e.printStackTrace();
                                    }
                                }
                                if (my_i < path.size() - 1 && !dao.directionQuery(dao.rfid_noQuery(rfid), path.elementAt(my_i), path.elementAt(my_i + 1)).equals("")) {

                                    path.add(my_i, dao.rfid_noQuery(rfid));
//                                        temp = dao.query6(path);
                                    speakText2("当前行进方向有误，请立即掉头。");// 方向错误，请掉头

                                } else if (my_i > 0 && !dao.directionQuery(dao.rfid_noQuery(rfid), path.elementAt(my_i - 1), path.elementAt(my_i)).equals("")) {
                                    path.add(my_i - 1, dao.rfid_noQuery(rfid));
                                    speakText2("当前行进方向有误，请立即掉头。");// 方向错误，请掉头
                                    my_i--;
                                } else {
                                    my_i = 0;
                                    path = dao.pathQuery(rfid, finallocation, dijktra_date);
                                    isfirst = true;
                                    now_rfid = rfid;
                                    speakText2("当前行进方向有误，正重新规划至" + finallocation + "的路线。请沿当前方向直行。");// 方向错误，正在重新规划前往 的路线。请直行
                                }
                            }
                        }
                    } else {
                        if (my_i > path.size()) {
                            speakText1("当前路线导航已退出，请稍作等待。您可告知下一个目标地点的名称。");// 已退出当前路线导航,请稍后。您可以说出下一个目的地的名称。
                        }
//                        else {
//                            route();
//                        }
                    }
                } finally {
                    lock.unlock();
                }
            }
        }
    };

    private  void route1() {
        Thread s1 = new Thread(s1run1);
        s1.start();
    }
    private Runnable s1run1 = new Runnable() {
        Object obj = new Object();
        @Override
        public synchronized void run() {
            while(!daoda){
                try {
                    lock.lock();
                    String a = "";
                    Log.d("qweasdzxc", Integer.toString(my_i));
                    for (int j = 0; j < path.size(); j++) {
                        a += path.elementAt(j);
                    }
                    if (my_i <= path.size() - 1 && !now_rfid.equals(rfid)) {
                        //判断下一个点是否踩对
                        if (dao.rfidQuery(dao.detination_noQuery(finallocation)).equals(rfid)) {
                            daoda = true;
                            speakText1(finallocation + "已抵达目的地，本次导航已结束。您可选择说出退出导航，或告知下一个目标地点的名称。");// 到了，本次导航到此结束，你可以说退出导航或者说出下一个目的地的名称
                        } else {
                            now_rfid = rfid;
                            if (path.indexOf(dao.rfid_noQuery(rfid)) != -1 && path.indexOf(dao.rfid_noQuery(rfid)) >= my_i) {
                                my_i = path.indexOf(dao.rfid_noQuery(rfid));
                                if (dao.constructionQuery(rfid)) {
                                    String now_position = dao.curPositionQuery(rfid);
                                    speakText2("正在经过" + now_position);
                                    try {
                                        sleep(4000);
                                    } catch (InterruptedException e) {
                                        e.printStackTrace();
                                    }
                                }
                                speakText2(dao.directionQuery(path.elementAt(my_i - 1), path.elementAt(my_i), path.elementAt(my_i + 1)));
                                my_i++;
                            } else {
                                if (dao.constructionQuery(rfid)) {
                                    String now_position = dao.curPositionQuery(rfid);
                                    speakText2("当前正途经" + now_position);// 正在经过
                                    try {
                                        sleep(4000);
                                    } catch (InterruptedException e) {
                                        e.printStackTrace();
                                    }
                                }
                                if (my_i < path.size() - 1 && !dao.directionQuery(dao.rfid_noQuery(rfid), path.elementAt(my_i), path.elementAt(my_i + 1)).equals("")) {

                                    path.add(my_i, dao.rfid_noQuery(rfid));
//                                        temp = dao.query6(path);
                                    speakText2("当前行进方向有误，请立即掉头。");// 方向错误，请掉头

                                } else if (my_i > 0 && !dao.directionQuery(dao.rfid_noQuery(rfid), path.elementAt(my_i - 1), path.elementAt(my_i)).equals("")) {
                                    path.add(my_i - 1, dao.rfid_noQuery(rfid));
                                    speakText2("当前行进方向有误，请立即掉头。");// 方向错误，请掉头
                                    my_i--;
                                } else {
                                    my_i = 0;
                                    path = dao.pathQuery(rfid, finallocation, dijktra_date);
                                    isfirst = true;
                                    now_rfid = rfid;
                                    speakText2("当前行进方向有误，正重新规划至" + finallocation + "的路线。请沿当前方向直行。");// 方向错误，正在重新规划前往 的路线。请直行
                                }
                            }
                        }
                    } else {
                        if (my_i > path.size()) {
                            speakText1("当前路线导航已退出，请稍作等待。您可告知下一个目标地点的名称。");// 已退出当前路线导航,请稍后。您可以说出下一个目的地的名称。
                        }
                    }
                    if (!takephoto && distance <= 50) {
                        takephoto = true;
                        try {
                            speakText2("前方检测到障碍物，请小心前行。");// 识别到前方有障碍物，请小心前行
                            sleep(5000);
                        } catch (InterruptedException e) {
                            e.printStackTrace();
                        }
                    }
                } finally {
                    lock.unlock();
                }
            }
        }
    };



    //读完听写的语音合成
    private void speakText(String textBeSpeak) {

        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        //1. 创建 SpeechSynthesizer 对象 , 第二个参数： 本地合成时传 InitListener
        SpeechSynthesizer mTts = SpeechSynthesizer.createSynthesizer( this, null);
        //2.合成参数设置，详见《 MSC Reference Manual》 SpeechSynthesizer 类
        //设置发音人（更多在线发音人，用户可参见)
        mTts.setParameter(SpeechConstant. VOICE_NAME, "x4_yezi" ); // 设置发音人
        mTts.setParameter(SpeechConstant. SPEED, "40" );// 设置语速
        mTts.setParameter(SpeechConstant. VOLUME, "80" );// 设置音量，范围 0~100
        mTts.setParameter(SpeechConstant. ENGINE_TYPE, SpeechConstant. TYPE_CLOUD); //设置云端
        //设置合成音频保存位置（可自定义保存位置），保存在 “./sdcard/iflytek.pcm”
        //保存在 SD 卡需要在 AndroidManifest.xml 添加写 SD 卡权限
        //仅支持保存为 pcm 和 wav 格式， 如果不需要保存合成音频，注释该行代码
        //mTts.setParameter(SpeechConstant. TTS_AUDIO_PATH, "./sdcard/iflytek.pcm" );
        //3.开始合成
        mTts.startSpeaking( textBeSpeak, new MySynthesizerListener()) ;
    }
    class MySynthesizerListener implements SynthesizerListener {

        @Override
        public void onSpeakBegin() {
            // Log.d(TAG," 开始播放 ");
        }

        @Override
        public void onSpeakPaused() {
            // showTip(" 暂停播放 ");
        }

        @Override
        public void onSpeakResumed() {
            // showTip(" 继续播放 ");
        }

        @Override
        public void onBufferProgress(int percent, int beginPos, int endPos ,
                                     String info) {
            // 合成进度
        }

        @Override
        public void onSpeakProgress(int percent, int beginPos, int endPos) {
            // 播放进度
        }

        @Override
        public void onCompleted(SpeechError error) {
            if (error == null) {
                Speech();
            } else if (error != null ) {
                // showTip(error.getPlainDescription( true));
            }
        }

        @Override
        public void onEvent(int eventType, int arg1 , int arg2, Bundle obj) {

        }
    }

    private void speakText1(String textBeSpeak) {

        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        //1. 创建 SpeechSynthesizer 对象 , 第二个参数： 本地合成时传 InitListener
        SpeechSynthesizer mTts = SpeechSynthesizer.createSynthesizer( this, null);
        //2.合成参数设置，详见《 MSC Reference Manual》 SpeechSynthesizer 类
        //设置发音人（更多在线发音人，用户可参见)
        mTts.setParameter(SpeechConstant. VOICE_NAME, "x4_yezi" ); // 设置发音人
        mTts.setParameter(SpeechConstant. SPEED, "40" );// 设置语速
        mTts.setParameter(SpeechConstant. VOLUME, "80" );// 设置音量，范围 0~100
        mTts.setParameter(SpeechConstant. ENGINE_TYPE, SpeechConstant. TYPE_CLOUD); //设置云端
        //设置合成音频保存位置（可自定义保存位置），保存在 “./sdcard/iflytek.pcm”
        //保存在 SD 卡需要在 AndroidManifest.xml 添加写 SD 卡权限
        //仅支持保存为 pcm 和 wav 格式， 如果不需要保存合成音频，注释该行代码
        //mTts.setParameter(SpeechConstant. TTS_AUDIO_PATH, "./sdcard/iflytek.pcm" );
        //3.开始合成
        mTts.startSpeaking( textBeSpeak, new MySynthesizerListener1()) ;
    }
    class MySynthesizerListener1 implements SynthesizerListener {

        @Override
        public void onSpeakBegin() {
            // Log.d(TAG," 开始播放 ");
        }

        @Override
        public void onSpeakPaused() {
            // showTip(" 暂停播放 ");
        }

        @Override
        public void onSpeakResumed() {
            // showTip(" 继续播放 ");
        }

        @Override
        public void onBufferProgress(int percent, int beginPos, int endPos ,
                                     String info) {
            // 合成进度
        }

        @Override
        public void onSpeakProgress(int percent, int beginPos, int endPos) {
            // 播放进度
        }

        @Override
        public void onCompleted(SpeechError error) {
            if (error == null) {
                daoda = false;
                vitSpeech();
            }
            else if (error != null ) {
                // showTip(error.getPlainDescription( true));
            }
        }
        @Override
        public void onEvent(int eventType, int arg1 , int arg2, Bundle obj) {
        }
    }

    private void speakText2(String textBeSpeak) {

        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        //1. 创建 SpeechSynthesizer 对象 , 第二个参数： 本地合成时传 InitListener
        SpeechSynthesizer mTts = SpeechSynthesizer.createSynthesizer( this, null);
        //2.合成参数设置，详见《 MSC Reference Manual》 SpeechSynthesizer 类
        //设置发音人（更多在线发音人，用户可参见)
        mTts.setParameter(SpeechConstant. VOICE_NAME, "x4_yezi" ); // 设置发音人
        mTts.setParameter(SpeechConstant. SPEED, "40" );// 设置语速
        mTts.setParameter(SpeechConstant. VOLUME, "80" );// 设置音量，范围 0~100
        mTts.setParameter(SpeechConstant. ENGINE_TYPE, SpeechConstant. TYPE_CLOUD); //设置云端
        //设置合成音频保存位置（可自定义保存位置），保存在 “./sdcard/iflytek.pcm”
        //保存在 SD 卡需要在 AndroidManifest.xml 添加写 SD 卡权限
        //仅支持保存为 pcm 和 wav 格式， 如果不需要保存合成音频，注释该行代码
        //mTts.setParameter(SpeechConstant. TTS_AUDIO_PATH, "./sdcard/iflytek.pcm" );
        //3.开始合成
        mTts.startSpeaking( textBeSpeak, new MySynthesizerListener2()) ;
    }
    class MySynthesizerListener2 implements SynthesizerListener {

        @Override
        public void onSpeakBegin() {
            // Log.d(TAG," 开始播放 ");
        }

        @Override
        public void onSpeakPaused() {
            // showTip(" 暂停播放 ");
        }

        @Override
        public void onSpeakResumed() {
            // showTip(" 继续播放 ");
        }

        @Override
        public void onBufferProgress(int percent, int beginPos, int endPos ,
                                     String info) {
            // 合成进度
        }

        @Override
        public void onSpeakProgress(int percent, int beginPos, int endPos) {
            // 播放进度
        }

        @Override
        public void onCompleted(SpeechError error) {
            if (error == null) {
                if(kaiqi){
                    route();
                }else{
                    route1();
                }
            }
            else if (error != null ) {
            }
        }
        @Override
        public void onEvent(int eventType, int arg1 , int arg2, Bundle obj) {
        }
    }

    private void speakText4(String textBeSpeak) {

        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        //1. 创建 SpeechSynthesizer 对象 , 第二个参数： 本地合成时传 InitListener
        SpeechSynthesizer mTts = SpeechSynthesizer.createSynthesizer( this, null);
        //2.合成参数设置，详见《 MSC Reference Manual》 SpeechSynthesizer 类
        //设置发音人（更多在线发音人，用户可参见)
        mTts.setParameter(SpeechConstant. VOICE_NAME, "x4_yezi" ); // 设置发音人
        mTts.setParameter(SpeechConstant. SPEED, "40" );// 设置语速
        mTts.setParameter(SpeechConstant. VOLUME, "80" );// 设置音量，范围 0~100
        mTts.setParameter(SpeechConstant. ENGINE_TYPE, SpeechConstant. TYPE_CLOUD); //设置云端
        //设置合成音频保存位置（可自定义保存位置），保存在 “./sdcard/iflytek.pcm”
        //保存在 SD 卡需要在 AndroidManifest.xml 添加写 SD 卡权限
        //仅支持保存为 pcm 和 wav 格式， 如果不需要保存合成音频，注释该行代码
        //mTts.setParameter(SpeechConstant. TTS_AUDIO_PATH, "./sdcard/iflytek.pcm" );
        //3.开始合成
        mTts.startSpeaking( textBeSpeak, new MySynthesizerListener4()) ;
    }
    class MySynthesizerListener4 implements SynthesizerListener {

        @Override
        public void onSpeakBegin() {
            // Log.d(TAG," 开始播放 ");
        }

        @Override
        public void onSpeakPaused() {
            // showTip(" 暂停播放 ");
        }

        @Override
        public void onSpeakResumed() {
            // showTip(" 继续播放 ");
        }

        @Override
        public void onBufferProgress(int percent, int beginPos, int endPos ,
                                     String info) {
            // 合成进度
        }

        @Override
        public void onSpeakProgress(int percent, int beginPos, int endPos) {
            // 播放进度
        }

        @Override
        public void onCompleted(SpeechError error) {
            if (error == null) {
                Speech2();
            } else if (error != null ) {
                // showTip(error.getPlainDescription( true));
            }
        }

        @Override
        public void onEvent(int eventType, int arg1 , int arg2, Bundle obj) {

        }
    }

    private void speakText3(String textBeSpeak) {

        SpeechUtility.createUtility(MainActivity.this, SpeechConstant.APPID
                + "=" + APPID);
        //1. 创建 SpeechSynthesizer 对象 , 第二个参数： 本地合成时传 InitListener
        SpeechSynthesizer mTts = SpeechSynthesizer.createSynthesizer( this, null);
        //2.合成参数设置，详见《 MSC Reference Manual》 SpeechSynthesizer 类
        //设置发音人（更多在线发音人，用户可参见)
        mTts.setParameter(SpeechConstant. VOICE_NAME, "x4_yezi" ); // 设置发音人
        mTts.setParameter(SpeechConstant. SPEED, "40" );// 设置语速
        mTts.setParameter(SpeechConstant. VOLUME, "80" );// 设置音量，范围 0~100
        mTts.setParameter(SpeechConstant. ENGINE_TYPE, SpeechConstant. TYPE_CLOUD); //设置云端
        //设置合成音频保存位置（可自定义保存位置），保存在 “./sdcard/iflytek.pcm”
        //保存在 SD 卡需要在 AndroidManifest.xml 添加写 SD 卡权限
        //仅支持保存为 pcm 和 wav 格式， 如果不需要保存合成音频，注释该行代码
        //mTts.setParameter(SpeechConstant. TTS_AUDIO_PATH, "./sdcard/iflytek.pcm" );
        //3.开始合成
        mTts.startSpeaking( textBeSpeak, new MySynthesizerListener2()) ;
    }
    class MySynthesizerListener3 implements SynthesizerListener {

        @Override
        public void onSpeakBegin() {
            // Log.d(TAG," 开始播放 ");
            try {
                wait();
            } catch (InterruptedException e) {
                e.printStackTrace();
            }
        }

        @Override
        public void onSpeakPaused() {
            // showTip(" 暂停播放 ");
        }

        @Override
        public void onSpeakResumed() {
            // showTip(" 继续播放 ");
        }

        @Override
        public void onBufferProgress(int percent, int beginPos, int endPos ,
                                     String info) {
            // 合成进度
        }

        @Override
        public void onSpeakProgress(int percent, int beginPos, int endPos) {
            // 播放进度
        }

        @Override
        public void onCompleted(SpeechError error) {
            if (error == null) {
               notifyAll();
            }
            else if (error != null ) {
            }
        }
        @Override
        public void onEvent(int eventType, int arg1 , int arg2, Bundle obj) {
        }
    }

    @Override
    protected void onDestroy()
    {
        super.onDestroy();
        //解除广播接收器
        unregisterReceiver(mGattUpdateReceiver);
        mBluetoothLeService = null;
    }

    // Activity出来时候，绑定广播接收器，监听蓝牙连接服务传过来的事件
    @Override
    protected void onResume()
    {
        super.onResume();
        //绑定广播接收器
        registerReceiver(mGattUpdateReceiver, makeGattUpdateIntentFilter());
        if (mBluetoothLeService != null)
        {
            //根据蓝牙地址，建立连接
            final boolean result = mBluetoothLeService.connect(mDeviceAddress);
        }
    }

    /* 意图过滤器 */
    private static IntentFilter makeGattUpdateIntentFilter()
    {
        final IntentFilter intentFilter = new IntentFilter();
        intentFilter.addAction(BluetoothLeService.ACTION_GATT_CONNECTED);
        intentFilter.addAction(BluetoothLeService.ACTION_GATT_DISCONNECTED);
        intentFilter
                .addAction(BluetoothLeService.ACTION_GATT_SERVICES_DISCOVERED);
        intentFilter.addAction(BluetoothLeService.ACTION_DATA_AVAILABLE);
        return intentFilter;
    }
    /* BluetoothLeService绑定的回调函数 */
    private final ServiceConnection mServiceConnection = new ServiceConnection()
    {

        @Override
        public void onServiceConnected(ComponentName componentName,
                                       IBinder service)
        {
            mBluetoothLeService = ((BluetoothLeService.LocalBinder) service)
                    .getService();
            if (!mBluetoothLeService.initialize())
            {
                //Log.e(TAG, "Unable to initialize Bluetooth");
                finish();
            }
            mBluetoothLeService.connect(mDeviceAddress);
        }
        @Override
        public void onServiceDisconnected(ComponentName componentName)
        {
            mBluetoothLeService = null;
        }
    };

    /**
     * 广播接收器，负责接收BluetoothLeService类发送的数据
     */
    private final BroadcastReceiver mGattUpdateReceiver = new BroadcastReceiver()
    {
        @Override
        public void onReceive(Context context, Intent intent)
        {
            final String action = intent.getAction();
            if (BluetoothLeService.ACTION_GATT_CONNECTED.equals(action))//Gatt连接成功
            {
                mConnected = true;
                //status = "connected";
                //更新连接状态
                //updateConnectionState(status);
                System.out.println("BroadcastReceiver :" + "device connected");

            } else if (BluetoothLeService.ACTION_GATT_DISCONNECTED//Gatt连接失败
                    .equals(action))
            {
                mConnected = false;
                //status = "disconnected";
                //更新连接状态
                //updateConnectionState(status);
                System.out.println("BroadcastReceiver :"
                        + "device disconnected");

            } else if (BluetoothLeService.ACTION_GATT_SERVICES_DISCOVERED//发现GATT服务器
                    .equals(action))
            {
                // Show all the supported services and characteristics on the
                // user interface.
                //获取设备的所有蓝牙服务
                displayGattServices(mBluetoothLeService
                        .getSupportedGattServices());
                System.out.println("BroadcastReceiver :"
                        + "device SERVICES_DISCOVERED");
            } else if (BluetoothLeService.ACTION_DATA_AVAILABLE.equals(action))//有效数据
            {
                //处理发送过来的数据
                try {
                    if (intent.getExtras().getString(
                            BluetoothLeService.EXTRA_DATA)!=null) {
                        displayData(intent.getExtras().getString(
                                BluetoothLeService.EXTRA_DATA), intent);
                        System.out.println("BroadcastReceiver onData:"
                                + intent.getStringExtra(BluetoothLeService.EXTRA_DATA));
                    }
                }catch (Exception e){
                    e.printStackTrace();
                }
            }
        }
    };

    /**
     * @Title: init_ble
     * @Description: TODO(初始化蓝牙)
     * @param
     * @return void
     * @throws
     */
    private void init_ble()
    {
        // 手机硬件支持蓝牙
        if (!getPackageManager().hasSystemFeature(
                PackageManager.FEATURE_BLUETOOTH_LE))
        {
            Toast.makeText(this, "不支持BLE", Toast.LENGTH_SHORT).show();
            finish();
        }
        // Initializes Bluetooth adapter.
        // 获取手机本地的蓝牙适配器
        final BluetoothManager bluetoothManager = (BluetoothManager) getSystemService(Context.BLUETOOTH_SERVICE);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
            mBluetoothAdapter = BluetoothAdapter.getDefaultAdapter();
        else
            mBluetoothAdapter = bluetoothManager.getAdapter();
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
            mBluetoothLeScanner = mBluetoothAdapter.getBluetoothLeScanner();
        // 打开蓝牙权限
        if (mBluetoothAdapter == null || !mBluetoothAdapter.isEnabled()) {
            Intent enableBtIntent = new Intent(
                    BluetoothAdapter.ACTION_REQUEST_ENABLE);
            startActivityForResult(enableBtIntent, REQUEST_ENABLE_BT);
        }

    }

    /**
     * @Title: scanLeDevice
     * @Description: TODO(扫描蓝牙设备 )
     * @param enable
     *            (扫描使能，true:扫描开始,false:扫描停止)
     * @return void
     * @throws
     */
    private void scanLeDevice(final boolean enable) {

        if (mBluetoothAdapter == null){
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                mBluetoothAdapter = BluetoothAdapter.getDefaultAdapter();
            else {
                BluetoothManager bluetoothManager = (BluetoothManager) getSystemService(Context.BLUETOOTH_SERVICE);
                mBluetoothAdapter = bluetoothManager.getAdapter();
            }
        }
        if (mBluetoothLeScanner == null){
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                mBluetoothLeScanner = mBluetoothAdapter.getBluetoothLeScanner();
        }
        if (enable) {
            // Stops scanning after a pre-defined scan period.
            mHandler.postDelayed(new Runnable()
            {
                @Override
                public void run()
                {
                    mScanning = false;
                    scan_flag = true;
                    scan_btn.setText("扫描设备");
                    Log.i("SCAN", "stop.....................");
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                        mBluetoothLeScanner.stopScan(mScanCallback);
                    else
                        mBluetoothAdapter.stopLeScan(mLeScanCallback);
                }
            }, SCAN_PERIOD);
            /* 开始扫描蓝牙设备，带mLeScanCallback 回调函数 */
            Log.i("SCAN", "begin.....................");
            mScanning = true;
            scan_flag = false;
            scan_btn.setText("停止扫描");
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                mBluetoothLeScanner.startScan(mScanCallback);
            else
                mBluetoothAdapter.startLeScan(mLeScanCallback);
        } else {
            Log.i("Stop", "stoping................");
            mScanning = false;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                mBluetoothLeScanner.stopScan(mScanCallback);
            else
                mBluetoothAdapter.stopLeScan(mLeScanCallback);
            scan_flag = true;
        }
    }

    /**
     * 蓝牙扫描回调函数 实现扫描蓝牙设备，回调蓝牙BluetoothDevice，可以获取name MAC等信息
     *
     * **/
    private BluetoothAdapter.LeScanCallback mLeScanCallback = new BluetoothAdapter.LeScanCallback()
    {

        @Override
        public void onLeScan(final BluetoothDevice device, final int rssi,
                             byte[] scanRecord)
        {
            // TODO Auto-generated method stub

            runOnUiThread(new Runnable()
            {
                @Override
                public void run()
                {
                    // 讲扫描到设备的信息输出到listview的适配器
                    BluetoothMessage bluetoothMessage = new BluetoothMessage(device);
                    mleDeviceListAdapter.addDevice(bluetoothMessage);
                    mleDeviceListAdapter.notifyDataSetChanged();
                }
            });

        }
    };

    @RequiresApi(api = Build.VERSION_CODES.LOLLIPOP)
    private void setScanCallBack(){
        mScanCallback = new ScanCallback() {
            @Override
            public void onScanResult(int callbackType, final ScanResult result) {
                final BluetoothDevice device = result.getDevice();
                final BluetoothMessage bluetoothMessage = new BluetoothMessage(device);
                if(null != device && null != result.getScanRecord()) {
                    try {
                        if (device.getName()!=null) {
                            byte[] name = ParseLeAdvData.adv_report_parse(ParseLeAdvData.BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME,result.getScanRecord().getBytes());
                            if (name != null)
                                bluetoothMessage.setName(new String(name, "GBK"));
                        }
                    } catch (UnsupportedEncodingException e) {
                        e.printStackTrace();
                    }
                }
                runOnUiThread(new Runnable()
                {
                    @Override
                    public void run()
                    {
                        /* 讲扫描到设备的信息输出到listview的适配器 */
                        mleDeviceListAdapter.addDevice(bluetoothMessage);
                        mleDeviceListAdapter.notifyDataSetChanged();
                    }
                });

            }
            @Override
            public void onScanFailed(final int errorCode) {
                super.onScanFailed(errorCode);
                runOnUiThread(new Runnable()
                {
                    @Override
                    public void run()
                    {
                        Toast.makeText(MainActivity.this, "扫描出错:"+errorCode, Toast.LENGTH_SHORT).show();
                    }
                });
            }
        };
    }

    /**
     * @Description: TODO<自定义适配器Adapter,作为listview的适配器>
     */
    private class LeDeviceListAdapter extends BaseAdapter {
        private ArrayList<BluetoothMessage> mLeDevices;

        private LayoutInflater mInflator;

        public LeDeviceListAdapter()
        {
            super();
            //rssis = new ArrayList<Integer>();
            mLeDevices = new ArrayList<BluetoothMessage>();
            mInflator = getLayoutInflater();
        }

        public void addDevice(BluetoothMessage device)
        {

            for (BluetoothMessage mLeDevice : mLeDevices) {
                if(mLeDevice.getDevice().getAddress().equals(device.getDevice().getAddress())){
                    return;
                }
            }
            mLeDevices.add(device);
            //rssis.add(rssi);
        }

        public BluetoothMessage getDevice(int position)
        {
            return mLeDevices.get(position);
        }

        public void clear()
        {
            mLeDevices.clear();
            //rssis.clear();
        }

        @Override
        public int getCount()
        {
            return mLeDevices.size();
        }

        @Override
        public Object getItem(int i)
        {
            return mLeDevices.get(i);
        }

        @Override
        public long getItemId(int i)
        {
            return i;
        }

        /**
         * 重写getview
         *
         * **/
        @Override
        public View getView(int i, View view, ViewGroup viewGroup)
        {

            // General ListView optimization code.
            // 加载listview每一项的视图
            BluetoothMessage bluetoothMessage = mLeDevices.get(i);
            return view;
        }
    }
    /**
     * @Title: displayData
     * @Description: TODO(接收到的数据在scrollview上显示)
     * @param @param rev_string(接受的数据)
     * @return void
     * @throws
     */
    private void displayData(String rev_string, Intent intent)
    {
        try {
            byte[] data = intent.getByteArrayExtra("BLE_BYTE_DATA");
            if(data==null)
                System.out.println("data is null!!!!!!");
            if (receptionHex)
                rev_string = bytesToHexString(data);
            else
                rev_string = new String(data, 0, data.length, "GB2312");//GB2312编码
        } catch (UnsupportedEncodingException e) {
            // TODO Auto-generated catch block
            e.printStackTrace();
        }
        bluedata = rev_string;
        //更新UI
        runOnUiThread(new Runnable()
        {
            @Override
            public void run()
            {
//                rev_tv.setText(bluedata);
                if(bluedata.length() == RFID )
                {
                    rfid = bluedata;
                    rev_tv.setText(rfid);

                }
                else if(bluedata.length() == DISTANCE )
                {
                    Log.d("data","*"+bluedata+"*");
                    int a = bluedata.charAt(1) - '0';
                    int b = bluedata.charAt(4) - '0';
                    int c = bluedata.charAt(7) - '0';
                    distance = a * 100 + b * 10 + c;
                    int newDistance = a * 100 + b * 10 + c;

                    // 当距离大于50cm时重置拍照标记，允许下次小于50cm时拍照
                    if(newDistance > 50) {
                        hasPhotoTakenAtCurrentDistance = false;
                    }

                    // 只有当距离小于等于50cm且之前没拍过照时才拍照
                    if(newDistance <= 50 && !hasPhotoTakenAtCurrentDistance && kaiqi) {
                        hasPhotoTakenAtCurrentDistance = true; // 标记已经拍照
                        takephoto = true;
                        // 在UI线程执行拍照操作
                        runOnUiThread(new Runnable() {
                            @Override
                            public void run() {
                                IdentifyTakePhotoImage(null);
                            }
                        });
                    }
                    distance = newDistance;
                    //else if(distance>100 && distance < 500 )takephoto = false;
                    rev_tv.setText(new Integer(distance).toString());
                }
            }
        });

    }

    /**
     * @Title: displayGattServices
     * @Description: TODO(处理蓝牙服务)
     * @param
     * @return void
     * @throws
     */
    private void displayGattServices(List<BluetoothGattService> gattServices)
    {

        if (gattServices == null)
            return;
        String uuid = null;
        String unknownServiceString = "unknown_service";
        String unknownCharaString = "unknown_characteristic";


        ArrayList<HashMap<String, String>> gattServiceData = new ArrayList<HashMap<String, String>>();

        // 特征数据（隶属于某一级服务下面的特征值集合）
        ArrayList<ArrayList<HashMap<String, String>>> gattCharacteristicData = new ArrayList<ArrayList<HashMap<String, String>>>();

        // 部分层次，所有特征值集合
        mGattCharacteristics = new ArrayList<ArrayList<BluetoothGattCharacteristic>>();

        // Loops through available GATT Services.
        for (BluetoothGattService gattService : gattServices)
        {

            // 获取服务列表
            HashMap<String, String> currentServiceData = new HashMap<String, String>();
            uuid = gattService.getUuid().toString();

            // 查表，根据该uuid获取对应的服务名称。SampleGattAttributes这个表需要自定义。

            gattServiceData.add(currentServiceData);

            System.out.println("Service uuid:" + uuid);

            ArrayList<HashMap<String, String>> gattCharacteristicGroupData = new ArrayList<HashMap<String, String>>();

            // 从当前循环所指向的服务中读取特征值列表
            List<BluetoothGattCharacteristic> gattCharacteristics = gattService
                    .getCharacteristics();

            ArrayList<BluetoothGattCharacteristic> charas = new ArrayList<BluetoothGattCharacteristic>();

            // Loops through available Characteristics.
            // 对于当前循环所指向的服务中的每一个特征值
            for (final BluetoothGattCharacteristic gattCharacteristic : gattCharacteristics)
            {
                charas.add(gattCharacteristic);
                HashMap<String, String> currentCharaData = new HashMap<String, String>();
                uuid = gattCharacteristic.getUuid().toString();

                if (gattCharacteristic.getUuid().toString()
                        .equals(HEART_RATE_MEASUREMENT))
                {
                    // 测试读取当前Characteristic数据，会触发mOnDataAvailable.onCharacteristicRead()
                    mhandler.postDelayed(new Runnable()
                    {

                        @Override
                        public void run()
                        {
                            // TODO Auto-generated method stub
                            mBluetoothLeService
                                    .readCharacteristic(gattCharacteristic);
                        }
                    }, 200);

                    // 接受Characteristic被写的通知,收到蓝牙模块的数据后会触发mOnDataAvailable.onCharacteristicWrite()
                    mBluetoothLeService.setCharacteristicNotification(
                            gattCharacteristic, true);
                    target_chara = gattCharacteristic;
                    // 设置数据内容
                    // 往蓝牙模块写入数据
                    // mBluetoothLeService.writeCharacteristic(gattCharacteristic);
                }
                List<BluetoothGattDescriptor> descriptors = gattCharacteristic
                        .getDescriptors();
                for (BluetoothGattDescriptor descriptor : descriptors)
                {
                    System.out.println("---descriptor UUID:"
                            + descriptor.getUuid());
                    // 获取特征值的描述
                    mBluetoothLeService.getCharacteristicDescriptor(descriptor);
                    // mBluetoothLeService.setCharacteristicNotification(gattCharacteristic,
                    // true);
                }

                gattCharacteristicGroupData.add(currentCharaData);
            }
            // 按先后顺序，分层次放入特征值集合中，只有特征值
            mGattCharacteristics.add(charas);
            // 构件第二级扩展列表（服务下面的特征值）
            gattCharacteristicData.add(gattCharacteristicGroupData);

        }

    }

    /**
     * 将数据分包
     *
     * **/
    public int[] dataSeparate(int len)
    {
        int[] lens = new int[2];
        lens[0]=len/20;
        lens[1]=len%20;
        return lens;
    }

    /**
     * 将16进制字符串转换为byte[]
     */
    public static byte[] hexString2ByteArray(String bs) {
        if (bs == null) {
            return null;
        }
        int bsLength = bs.length();
        if (bsLength % 2 != 0) {
            bs = "0"+bs;
            bsLength = bs.length();
        }
        byte[] cs = new byte[bsLength / 2];
        String st;
        for (int i = 0; i < bsLength; i = i + 2) {
            st = bs.substring(i, i + 2);
            cs[i / 2] = (byte) Integer.parseInt(st, 16);
        }
        return cs;
    }

    //byte数组转String
    public static String bytesToHexString(byte[] bArray) {
        StringBuffer sb = new StringBuffer(bArray.length);
        String sTemp;
        for (int i = 0; i < bArray.length; i++) {
            sTemp = Integer.toHexString(0xFF & bArray[i]);
            if (sTemp.length() < 2)
                sb.append(0);
            sb.append(sTemp.toUpperCase());
        }
        int length = sb.length();
        if (length == 1||length == 0){
            return sb.toString();
        }
        if (length%2==1){
            sb.insert(length-1," ");
            length= length-1;
        }
        for (int i = length;i>0;i=i-2){
            sb.insert(i," ");
        }
        return sb.toString();
    }

    /**
     * 权限申请
     */
    private void initPermissions() {
        if (ContextCompat.checkSelfPermission(this, Manifest.permission_group.LOCATION)!= PackageManager.PERMISSION_GRANTED){
            // 获取wifi连接需要定位权限,没有获取权限
            ActivityCompat.requestPermissions((Activity) this,new String[]{
                    Manifest.permission.ACCESS_FINE_LOCATION,
                    Manifest.permission.ACCESS_COARSE_LOCATION,
                    Manifest.permission.ACCESS_WIFI_STATE,
                    Manifest.permission.READ_EXTERNAL_STORAGE,
                    Manifest.permission.WRITE_EXTERNAL_STORAGE,
                    Manifest.permission.CAMERA,
                    Manifest.permission.RECORD_AUDIO
            },1);
        }
    }

    //判断GPS是否开启，GPS或者AGPS开启一个就认为是开启的
    public static boolean isOpenGPS(final Context context) {
        LocationManager locationManager
                = (LocationManager) context.getSystemService(Context.LOCATION_SERVICE);
        // GPS定位
        boolean gps = locationManager.isProviderEnabled(LocationManager.GPS_PROVIDER);
        // 网络服务定位
        boolean network = locationManager.isProviderEnabled(LocationManager.NETWORK_PROVIDER);
        if (gps || network) {
            return true;
        } return false;
    }

    //长按按钮的处理

    class btn_listener implements View.OnLongClickListener

    {

        @Override

        public boolean onLongClick(View v) {

//            Toast.makeText(MainActivity.this, "长按事件", Toast.LENGTH_SHORT).show();

            LongPress_Flag = true;
            my_i = path.size() + 1;
            return false;

        }

    }

//短按按钮的处理，注意是在按钮释放时执行

    class btn_shortlistener implements View.OnClickListener

    {

        @Override

        public void onClick(View v) {

            if(LongPress_Flag == false) { //若是长按按键，则释放时不处理

//                Toast.makeText(MainActivity.this, "短按事件", Toast.LENGTH_SHORT).show();
            }

            LongPress_Flag = false;

        }

    }

    /**
     * 获取鉴权Token
     */
    private String getAccessToken() {
        String token = SPUtils.getString(Constant.TOKEN, null, this);
        if (token == null) {
            //访问API获取接口
            Log.d("Camera","执行至getAccessToken()");
            requestApiGetToken();
        } else {
            //则判断Token是否过期
            if (isTokenExpired()) {
                //过期
                requestApiGetToken();
            } else {
                accessToken = token;
            }
        }
        return accessToken;
    }

    /**
     * 访问API获取接口
     */
    private void requestApiGetToken() {
        String grantType = "client_credentials";
        String apiKey = "dL7fo653NN2HRokDLQftiGFv";
        String apiSecret = "rqLpVCXkltB22fnbBzw2ppPEmrjPW8nS";//应用匹配
        service.getToken(grantType, apiKey, apiSecret)
                .enqueue(new NetCallBack<GetTokenResponse>() {
                    @Override
                    public void onSuccess(Call<GetTokenResponse> call, Response<GetTokenResponse> response) {
                        if (response.body() != null) {
                            //鉴权Token
                            accessToken = response.body().getAccess_token();
                            //过期时间 秒
                            long expiresIn = response.body().getExpires_in();
                            //当前时间 秒
                            long currentTimeMillis = System.currentTimeMillis() / 1000;
                            //放入缓存

                            SPUtils.putString(Constant.TOKEN, accessToken, MainActivity.this);
                            SPUtils.putLong(Constant.GET_TOKEN_TIME, currentTimeMillis, MainActivity.this);
                            SPUtils.putLong(Constant.TOKEN_VALID_PERIOD, expiresIn, MainActivity.this);
                        }
                    }

                    @Override
                    public void onFailed(String errorStr) {
                        Log.d("Camera", "获取Token失败，失败原因：" + errorStr);
                        accessToken = null;
                    }
                });
    }

    /**
     * Token是否过期
     *
     * @return
     */
    private boolean isTokenExpired() {
        //获取Token的时间
        long getTokenTime = SPUtils.getLong(Constant.GET_TOKEN_TIME, 0, this);
        //获取Token的有效时间
        long effectiveTime = SPUtils.getLong(Constant.TOKEN_VALID_PERIOD, 0, this);
        //获取当前系统时间
        long currentTime = System.currentTimeMillis() / 1000;

        return (currentTime - getTokenTime) >= effectiveTime;
    }

    /**
     * 图像识别请求
     *
     * @param token       token
     * @param imageBase64 图片Base64
     */
    public void easydlObjectDetection(String token, String imageBase64) {
        try {
            Map<String, Object> map = new HashMap<>();
            map.put("image", imageBase64);
            map.put("top_num","1");
            String param = GsonUtils.toJson(map);
            // 注意这里仅为了简化编码每一次请求都去获取access_token，线上环境access_token有过期时间， 客户端可自行缓存，过期后重新获取。
            mytoken = token;
            myparam = param;
            Log.d("myresult","进入识别");
            Log.d("myresult",mytoken);
            Thread accessWebServiceThread = new Thread(new WebServiceHandler());
            accessWebServiceThread.start();
        } catch (Exception e) {
            e.printStackTrace();
        }
    }
    class WebServiceHandler implements Runnable {
        @Override
        public synchronized void run(){
            try {
                lock1.lock();
                String jsonString = HttpUtil.post("https://aip.baidubce.com/rpc/2.0/ai_custom/v1/detection/typhlosole2", mytoken, "application/json", myparam);
                Log.d("myresult",jsonString);
                Gson gson = new Gson();
                GetDiscernResultResponse getDiscernResultResponse = gson.fromJson(jsonString,GetDiscernResultResponse.class);
                List<GetDiscernResultResponse.ResultBean> results = getDiscernResultResponse.getResult();
                String name = results.get(0).getName();
                Log.d("myresult",name);
                speakText3("前方发现"+ name + "。请小心前行！");// 前方出现
                sleep(4000);
            } catch (Exception e) {
                try {
                    speakText3("目前尚未识别到前方障碍物，请小心前行！");// 暂时未能识别到前方障碍物，请小心前行！
                    sleep(4000);
                } catch (InterruptedException r) {
                    r.printStackTrace();
                }
            }finally {
                wancheng = false;
                lock1.unlock();
            }
        }
    }
    private void ImageDiscern(String token, String imageBase64) {
        easydlObjectDetection(token,imageBase64);

//            Log.d("myresult",jsonString);
//        Map<String, Object> map = new HashMap<>();
//        map.put("image", imageBase64);
//        map.put("top_num","1");
//        String param = GsonUtils.toJson(map);
//        Log.d("httpresponse",token);
//        Log.d("httpresponse",param);
//        service.getDiscernResult("https://aip.baidubce.com/rpc/2.0/ai_custom/v1/detection/typhlosole?access_token="+ token,param).enqueue(new NetCallBack<GetDiscernResultResponse>() {
//            @Override
//            public void onSuccess(Call<GetDiscernResultResponse> call, Response<GetDiscernResultResponse> response) {
//                Log.d("httpresponse",response.toString());
//                if(response.body() == null){
//                    speakText2("网络信号差，识别失败，请小心前行！");
//                    showMsg("未获得相应的识别结果1");
//                    return;
//                }
//                List<GetDiscernResultResponse.ResultBean> result = response.body().getResult();
//                if(result == null){
//                    showMsg("啥也没有，直接GG！！！");
//                    return;
//                }
//                if (result != null) {
//                    //显示识别结果
//                    obj_result = result.get(0).getName();
//                    speakText3("您面前的障碍为，"+ obj_result + "。请小心前行！");
//                    obj_result = "";
//                    showDiscernResult(result);
//                } else {
//                   // pbLoading.setVisibility(View.GONE);
//                    speakText2("暂时无法识别障碍类型，请小心前行！");
//                    showMsg("未获得相应的识别结果2");
//                }
//            }
//
//            @Override
//            public void onFailed(String errorStr) {
//                speakText2("网络信号不好，障碍识别失败！请小心前行!");
//                Log.e(TAG, "图像识别失败，失败原因：" + errorStr);
//            }
//        });
    }

    /**
     * 显示识别的结果列表===============================================================================================================进入适配器=================================
     *
     * @param result
     */
    private void showDiscernResult(List<GetDiscernResultResponse.ResultBean> result) {
        bottomSheetDialog.setContentView(bottomView);
        bottomSheetDialog.getWindow().findViewById(R.id.design_bottom_sheet).setBackgroundColor(Color.TRANSPARENT);
        RecyclerView rvResult = bottomView.findViewById(R.id.rv_result);
        DiscernResultAdapter adapter = new DiscernResultAdapter(R.layout.item_result_rv, result);
        rvResult.setLayoutManager(new LinearLayoutManager(this));
        rvResult.setAdapter(adapter);
        //隐藏加载
      //  pbLoading.setVisibility(View.GONE);
        //显示弹窗
        bottomSheetDialog.show();
    }

    /**
     * 识别拍照图片
     *
     * @param view
     */
    @SuppressLint("CheckResult")
    public void IdentifyTakePhotoImage(View view) {

            turnOnCamera();
    }

    /**
     * 打开相机
     */
    private void turnOnCamera() {
        //打开相机
        Intent intent = new Intent(MainActivity.this, CameraActivity.class);
        startActivityForResult(intent,TAKE_PHOTO_CODE);
    }

    /**
     * Toast提示
     *
     * @param msg 内容
     */
    private void showMsg(String msg) {
        Toast.makeText(this, msg, Toast.LENGTH_SHORT).show();
    }
    @Override
    protected void onActivityResult(int requestCode, int resultCode, @Nullable Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        Log.d("Camera","3-----");
        if (requestCode == TAKE_PHOTO_CODE) {
            //拍照返回
            String imagePath = data.getStringExtra("photo");
            //识别
            localImageDiscern(imagePath);
        }
        else {
            showMsg("什么都没有");
        }
    }
    /**
     * 本地图片识别
     */
    private void localImageDiscern(String imagePath) {
        try {
            String token = getAccessToken();
            //通过图片路径显示图片
            //Glide.with(this).load(imagePath).into(ivPicture);
            //按字节读取文件
            byte[] imgData = FileUtil.readFileByBytes(imagePath);
            //字节转Base64
            String imageBase64 = Base64Util.encode(imgData);
            //图像识别
            ImageDiscern(token, imageBase64);
        } catch (IOException e) {
            e.printStackTrace();
        }
    }
}


