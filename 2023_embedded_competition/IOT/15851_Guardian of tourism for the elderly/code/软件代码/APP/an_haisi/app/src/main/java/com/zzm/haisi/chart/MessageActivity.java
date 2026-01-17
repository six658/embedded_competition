package com.zzm.haisi.chart;
import android.Manifest;
import android.content.pm.PackageManager;
import android.os.AsyncTask;
import android.os.Bundle;
import android.app.Activity;
import android.util.Log;

import com.baidu.mapapi.SDKInitializer;
import com.baidu.mapapi.map.BaiduMap;
import com.baidu.mapapi.map.BitmapDescriptor;
import com.baidu.mapapi.map.BitmapDescriptorFactory;
import com.baidu.mapapi.map.MapStatusUpdate;
import com.baidu.mapapi.map.MapStatusUpdateFactory;
import com.baidu.mapapi.map.MapView;
import com.baidu.mapapi.map.Marker;
import com.baidu.mapapi.map.MarkerOptions;
import com.baidu.mapapi.map.OverlayOptions;
import com.baidu.mapapi.map.Polyline;
import com.baidu.mapapi.map.PolylineOptions;
import com.baidu.mapapi.model.LatLng;

import io.reactivex.disposables.CompositeDisposable;
import io.reactivex.disposables.Disposable;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.WebSocket;
import okhttp3.WebSocketListener;
import okhttp3.Response;
import ua.naiksoftware.stomp.Stomp;
import ua.naiksoftware.stomp.StompClient;

import org.json.JSONException;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

//public class MessageActivity extends Activity {
//    MapView mMapView = null;
//    BaiduMap mBaiduMap = null;
//    Polyline mPolyline = null;
//
//    private StompClient mStompClient;
//
//    private static final String TAG = "MessageActivity";
//
//    @Override
//    protected void onCreate(Bundle savedInstanceState) {
//        super.onCreate(savedInstanceState);
//
//        SDKInitializer.setAgreePrivacy(getApplicationContext(), true);
//        SDKInitializer.initialize(getApplicationContext());
//        Log.d(TAG, "SDK initialized");
//        setContentView(R.layout.activity_message);
//
//        mStompClient = Stomp.over(Stomp.ConnectionProvider.OKHTTP, "ws://10.0.2.2:8080/ws");
//
//        mStompClient.lifecycle().subscribe(lifecycleEvent -> {
//            switch (lifecycleEvent.getType()) {
//                case OPENED:
//                    Log.d(TAG, "Stomp connection opened");
//                    mStompClient.send("/app/test", "{\"test\":\"test\"}").subscribe();
//                    break;
//                case ERROR:
//                    Log.e(TAG, "Error", lifecycleEvent.getException());
//                    break;
//                case CLOSED:
//                    Log.d(TAG, "Stomp connection closed");
//                    break;
//            }
//        });
//
//        mStompClient.topic("/topic/test").subscribe(topicMessage -> {
//            Log.d(TAG, "Received " + topicMessage.getPayload());
//            new JSONParseTask().execute(topicMessage.getPayload());
//        });
//
//        mStompClient.connect();
//
//        mMapView = (MapView) findViewById(R.id.bmapView);
//        mBaiduMap = mMapView.getMap();
//    }
//
//    private class JSONParseTask extends AsyncTask<String, Void, JSONObject> {
//        @Override
//        protected JSONObject doInBackground(String... strings) {
//            String text = strings[0];
//            try {
//                return new JSONObject(text);
//            } catch (JSONException e) {
//                e.printStackTrace();
//                Log.e(TAG, "JSON error", e);
//                return null;
//            }
//        }
//
//        @Override
//        protected void onPostExecute(JSONObject jsonObject) {
//            super.onPostExecute(jsonObject);
//            if (jsonObject != null) {
//                try {
//                    double latitude = jsonObject.getDouble("latitude");
//                    double longitude = jsonObject.getDouble("longitude");
//                    Log.d(TAG, "Latitude: " + latitude + ", Longitude: " + longitude);
//                    updateMap(latitude, longitude);
//                } catch (JSONException e) {
//                    e.printStackTrace();
//                    Log.e(TAG, "JSON error", e);
//                }
//            }
//        }
//    }
//
//    private void updateMap(double latitude, double longitude) {
//        LatLng point = new LatLng(latitude, longitude);
//
//        if (mPolyline == null) {
//            List<LatLng> points = new ArrayList<>();
//            points.add(point);
//            OverlayOptions polylineOptions = new PolylineOptions().points(points).width(10).color(0xAAFF0000);
//            mPolyline = (Polyline) mBaiduMap.addOverlay(polylineOptions);
//        } else {
//            List<LatLng> points = mPolyline.getPoints();
//            points.add(point);
//            mPolyline.setPoints(points);
//        }
//
//        MapStatusUpdate mapStatusUpdate = MapStatusUpdateFactory.newLatLng(point);
//        mBaiduMap.setMapStatus(mapStatusUpdate);
//    }
//
//    @Override
//    protected void onDestroy() {
//        super.onDestroy();
//        if (mMapView != null) {
//            mMapView.onDestroy();
//        }
//        if (mStompClient != null) {
//            mStompClient.disconnect();
//        }
//    }
//
//    @Override
//    protected void onResume() {
//        super.onResume();
//        if (mMapView != null) {
//            mMapView.onResume();
//        }
//    }
//
//    @Override
//    protected void onPause() {
//        super.onPause();
//        if (mMapView != null) {
//            mMapView.onPause();
//        }
//    }
//}


import android.app.Activity;
import android.os.AsyncTask;
import android.os.Bundle;
import android.util.Log;
import android.widget.TextView;
import android.widget.Toast;

import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;

import com.baidu.mapapi.SDKInitializer;
import com.baidu.mapapi.map.BaiduMap;
import com.baidu.mapapi.map.MapStatusUpdate;
import com.baidu.mapapi.map.MapStatusUpdateFactory;
import com.baidu.mapapi.map.MapView;
import com.baidu.mapapi.map.OverlayOptions;
import com.baidu.mapapi.map.Polyline;
import com.baidu.mapapi.map.PolylineOptions;
import com.baidu.mapapi.model.LatLng;
import com.baidu.mapapi.search.core.SearchResult;
import com.baidu.mapapi.search.geocode.GeoCodeResult;
import com.baidu.mapapi.search.geocode.GeoCoder;
import com.baidu.mapapi.search.geocode.OnGetGeoCoderResultListener;
import com.baidu.mapapi.search.geocode.ReverseGeoCodeOption;
import com.baidu.mapapi.search.geocode.ReverseGeoCodeResult;
import com.zzm.haisi.R;

import org.json.JSONException;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.List;

import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.Response;
import okhttp3.WebSocket;
import okhttp3.WebSocketListener;

//public class MessageActivity extends Activity {
//    MapView mMapView = null;
//    BaiduMap mBaiduMap = null;
//    Polyline mPolyline = null;
//
//    private WebSocket webSocket;
//    private OkHttpClient client;
//
//    private static final String TAG = "MessageActivity";
//
//    @Override
//    protected void onCreate(Bundle savedInstanceState) {
//        super.onCreate(savedInstanceState);
//        SDKInitializer.setAgreePrivacy(this.getApplicationContext(), true);
//        SDKInitializer.initialize(getApplicationContext());
//        Log.d(TAG, "SDK initialized");
//        setContentView(R.layout.activity_message);
//
//        client = new OkHttpClient();
//        Request request = new Request.Builder().url("ws://10.0.2.2:8080/ws/websocket").build();
//        webSocket = client.newWebSocket(request, new WebSocketListener() {
//            @Override
//            public void onOpen(WebSocket webSocket, Response response) {
//                Log.d(TAG, "WebSocket connection opened");
//                webSocket.send("{\"test\":\"test\"}");
//            }
//
//            @Override
//            public void onMessage(WebSocket webSocket, String text) {
//                new JSONParseTask().execute(text);
//            }
//
//            @Override
//            public void onFailure(WebSocket webSocket, Throwable t, Response response) {
//                Log.e(TAG, "Error in WebSocket", t);
//                Log.e(TAG, "Error Details: " + t.getMessage());
//            }
//        });
//
//        mMapView = (MapView) findViewById(R.id.bmapView);
//        mBaiduMap = mMapView.getMap();
//    }
//
//    private class JSONParseTask extends AsyncTask<String, Void, JSONObject> {
//        @Override
//        protected JSONObject doInBackground(String... strings) {
//            String text = strings[0];
//            try {
//                return new JSONObject(text);
//            } catch (JSONException e) {
//                e.printStackTrace();
//                Log.e(TAG, "JSON error", e);
//                return null;
//            }
//        }
//
//        @Override
//        protected void onPostExecute(JSONObject jsonObject) {
//            super.onPostExecute(jsonObject);
//            if (jsonObject != null) {
//                try {
//                    double latitude = jsonObject.getDouble("latitude");
//                    double longitude = jsonObject.getDouble("longitude");
//                    Log.d(TAG, "Latitude: " + latitude + ", Longitude: " + longitude);
//                    updateMap(latitude, longitude);
//                } catch (JSONException e) {
//                    e.printStackTrace();
//                    Log.e(TAG, "JSON error", e);
//                }
//            }
//        }
//    }
//
//    private void updateMap(double latitude, double longitude) {
//        LatLng point = new LatLng(latitude, longitude);
//
//        if (mPolyline == null) {
//            List<LatLng> points = new ArrayList<>();
//            points.add(point);
//            OverlayOptions polylineOptions = new PolylineOptions().points(points).width(10).color(0xAAFF0000);
//            mPolyline = (Polyline) mBaiduMap.addOverlay(polylineOptions);
//        } else {
//            List<LatLng> points = mPolyline.getPoints();
//            points.add(point);
//            mPolyline.setPoints(points);
//        }
//
//        MapStatusUpdate mapStatusUpdate = MapStatusUpdateFactory.newLatLng(point);
//        mBaiduMap.setMapStatus(mapStatusUpdate);
//    }
//
//    @Override
//    protected void onDestroy() {
//        super.onDestroy();
//        if (mMapView != null) {
//            mMapView.onDestroy();
//        }
//        if (webSocket != null) {
//            webSocket.close(1000, "Activity destroyed");
//        }
//    }
//
//    @Override
//    protected void onResume() {
//        super.onResume();
//        if (mMapView != null) {
//            mMapView.onResume();
//        }
//    }
//
//    @Override
//    protected void onPause() {
//        super.onPause();
//        if (mMapView != null) {
//            mMapView.onPause();
//        }
//    }
//}
public class MessageActivity extends Activity {
    MapView mMapView = null;
    BaiduMap mBaiduMap = null;
    Polyline mPolyline = null;
    List<LatLng> mPoints = new ArrayList<>(); // 创建一个列表用于存储所有的点
    Marker mMarker = null; // 新增：用于显示当前位置的标记

    private StompClient mStompClient;
    private CompositeDisposable compositeDisposable; // 新增：用于管理订阅

    private static final String TAG = "MessageActivity";
    private static final int MY_PERMISSIONS_REQUEST_LOCATION = 100; // 新增：位置权限请求代码

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // Request permissions
        if (ContextCompat.checkSelfPermission(this, Manifest.permission.ACCESS_FINE_LOCATION)
                != PackageManager.PERMISSION_GRANTED) {
            ActivityCompat.requestPermissions(this,
                    new String[] {Manifest.permission.ACCESS_FINE_LOCATION},
                    MY_PERMISSIONS_REQUEST_LOCATION);
        } else {
            initializeApp();
        }
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        switch (requestCode) {
            case MY_PERMISSIONS_REQUEST_LOCATION: {
                if (grantResults.length > 0 && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                    // Permission was granted, initialize the app
                    initializeApp();
                } else {
                    // Permission was denied. Handle accordingly.
                    Toast.makeText(this, "Permission denied", Toast.LENGTH_SHORT).show();
                }
                return;
            }
            // Handle other permissions that might be needed
        }
    }

    private void initializeApp() {
        SDKInitializer.setAgreePrivacy(getApplicationContext(), true);
        SDKInitializer.initialize(getApplicationContext());
        Log.d(TAG, "SDK initialized");
        setContentView(R.layout.activity_message);

        compositeDisposable = new CompositeDisposable();

        // Add headers to STOMP client
        Map<String, String> headers = new HashMap<>();
        headers.put("accept-version", "1.1,1.0");
        headers.put("heart-beat", "10000,10000");

        // Create STOMP over WebSocket with headers
        String stompUrl = "http://10.0.2.2:8080/ws/websocket";
        Log.d(TAG, "StompClient is being created with URL: " + stompUrl);
        mStompClient = Stomp.over(Stomp.ConnectionProvider.OKHTTP, stompUrl, headers);

        Disposable dispLifecycle = mStompClient.lifecycle().subscribe(lifecycleEvent -> {
            switch (lifecycleEvent.getType()) {
                case OPENED:
                    Log.d(TAG, "Stomp connection opened");
                    mStompClient.send("/app/iotdata", "{\"test\":\"test\"}").subscribe();
                    break;
                case ERROR:
                    Log.e(TAG, "Error", lifecycleEvent.getException());
                    Log.e(TAG, "Error Details: " + lifecycleEvent.getException().getMessage());
                    break;
                case CLOSED:
                    Log.d(TAG, "Stomp connection closed");
                    break;
            }
        }, error -> {
            Log.e(TAG, "Error in lifecycle", error);
            Log.e(TAG, "Error in lifecycle Details: " + error.getMessage());
        });

        compositeDisposable.add(dispLifecycle);

        Disposable dispTopic = mStompClient.topic("/topic/iotdata").subscribe(topicMessage -> {
            Log.d(TAG, "Received " + topicMessage.getPayload());
            new JSONParseTask().execute(topicMessage.getPayload());
        }, error -> {
            Log.e(TAG, "Error in topic", error);
            Log.e(TAG, "Error in topic Details: " + error.getMessage());
        });

        compositeDisposable.add(dispTopic);

        mStompClient.connect();

        mMapView = (MapView) findViewById(R.id.bmapView);
        mBaiduMap = mMapView.getMap();
        // 在onCreate方法中，添加以下代码来启用缩放控件
        mBaiduMap.getUiSettings().setZoomGesturesEnabled(true);

    }

    // The rest of your class code...

    private class JSONParseTask extends AsyncTask<String, Void, JSONObject> {
        @Override
        protected JSONObject doInBackground(String... strings) {
            String text = strings[0];
            try {
                return new JSONObject(text);
            } catch (JSONException e) {
                e.printStackTrace();
                Log.e(TAG, "JSON error", e);
                return null;
            }
        }

        @Override
        protected void onPostExecute(JSONObject jsonObject) {
            super.onPostExecute(jsonObject);
            if (jsonObject != null) {
                try {
                    double latitude = jsonObject.getDouble("latitude");
                    double longitude = jsonObject.getDouble("longitude");
                    Log.d(TAG, "Latitude: " + latitude + ", Longitude: " + longitude);
                    updateMap(latitude, longitude);
                } catch (JSONException e) {
                    e.printStackTrace();
                    Log.e(TAG, "JSON error", e);
                }
            }
        }
    }

    private void updateMap(double latitude, double longitude) {

        LatLng point = new LatLng(latitude, longitude);
        GeoCoder mSearch = GeoCoder.newInstance();
        mSearch.setOnGetGeoCodeResultListener(new OnGetGeoCoderResultListener() {
            @Override
            public void onGetGeoCodeResult(GeoCodeResult geoCodeResult) {}


            @Override
            public void onGetReverseGeoCodeResult(ReverseGeoCodeResult result) {
                if (result == null || result.error != SearchResult.ERRORNO.NO_ERROR) {
                    //没有找到检索结果
                    Log.e(TAG, "Reverse GeoCode error: " + result.error);
                } else {
                    //获取反地理编码结果
                    TextView tvLocation = findViewById(R.id.tv_location);
                    tvLocation.setText("Location: " + result.getAddress());
                }
                // 在接收到结果后销毁mSearch
                mSearch.destroy();
            }

        });
// 反Geo搜索
        mSearch.reverseGeoCode(new ReverseGeoCodeOption()
                .location(point)
                .newVersion(1));

        // 使用所有的点来创建或更新多段线
        mPoints.add(point); // add the new point to the points list

        if (mPolyline == null && mPoints.size() > 1) { // check if the points list has at least two points
            OverlayOptions polylineOptions = new PolylineOptions().points(mPoints).width(10).color(0xAAFF0000);
            mPolyline = (Polyline) mBaiduMap.addOverlay(polylineOptions);
        } else if (mPolyline != null) {
            mPolyline.setPoints(mPoints);
        }

        if (mMarker == null) {
            // 创建新的标记

//            BitmapDescriptor bitmap = BitmapDescriptorFactory.fromResource(R.drawable.icon_mark); // 替换为你的标记图标
            BitmapDescriptor bitmap = BitmapDescriptorFactory.fromResource(R.drawable.icon_marker); // replace 'icon_marker' with your image resource name
            OverlayOptions markerOptions = new MarkerOptions().position(point).icon(bitmap);
            mMarker = (Marker) mBaiduMap.addOverlay(markerOptions);

        } else {
            // 移动已存在的标记
            mMarker.setPosition(point);
        }
        MapStatusUpdate mapStatusUpdate = MapStatusUpdateFactory.newLatLng(point);
        mBaiduMap.setMapStatus(mapStatusUpdate);
        MapStatusUpdate zoomUpdate = MapStatusUpdateFactory.zoomTo(21);
        mBaiduMap.setMapStatus(zoomUpdate);
    }


    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (mMapView != null) {
            mMapView.onDestroy();
        }
        if (mStompClient != null) {
            mStompClient.disconnect();
        }
        if (compositeDisposable != null) {
            compositeDisposable.dispose();
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (mMapView != null) {
            mMapView.onResume();
        }
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (mMapView != null) {
            mMapView.onPause();
        }
    }
}