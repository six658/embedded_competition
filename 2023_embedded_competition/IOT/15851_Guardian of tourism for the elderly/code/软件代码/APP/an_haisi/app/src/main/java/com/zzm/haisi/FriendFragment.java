package com.zzm.haisi;
import android.app.Activity;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.os.AsyncTask;
import android.os.Bundle;
import android.util.Log;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;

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
import com.baidu.mapapi.search.core.SearchResult;
import com.baidu.mapapi.search.geocode.GeoCodeResult;
import com.baidu.mapapi.search.geocode.GeoCoder;
import com.baidu.mapapi.search.geocode.OnGetGeoCoderResultListener;
import com.baidu.mapapi.search.geocode.ReverseGeoCodeOption;
import com.baidu.mapapi.search.geocode.ReverseGeoCodeResult;
import com.github.mikephil.charting.charts.BarChart;
import com.github.mikephil.charting.charts.LineChart;
import com.github.mikephil.charting.charts.PieChart;
import com.github.mikephil.charting.components.Description;
import com.github.mikephil.charting.components.XAxis;
import com.github.mikephil.charting.components.YAxis;
import com.github.mikephil.charting.data.BarData;
import com.github.mikephil.charting.data.BarDataSet;
import com.github.mikephil.charting.data.BarEntry;
import com.github.mikephil.charting.data.Entry;
import com.github.mikephil.charting.data.LineData;
import com.github.mikephil.charting.data.LineDataSet;
import com.github.mikephil.charting.data.PieData;
import com.github.mikephil.charting.data.PieDataSet;
import com.github.mikephil.charting.data.PieEntry;
import com.github.mikephil.charting.formatter.ValueFormatter;
import com.github.mikephil.charting.interfaces.datasets.IBarDataSet;
import com.github.mikephil.charting.utils.ColorTemplate;

import org.json.JSONException;
import org.json.JSONObject;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.TimeZone;

import io.reactivex.disposables.CompositeDisposable;
import io.reactivex.disposables.Disposable;
import ua.naiksoftware.stomp.Stomp;
import ua.naiksoftware.stomp.StompClient;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.fragment.app.Fragment;

public class FriendFragment extends Fragment {
    private double currentHeight;
    private BarChart chart;
    MapView mMapView = null;
    private LineChart lineChart;
    private LineDataSet dataSet;
    private long firstTimestamp = -1;
    private TextView heartbeatText;

    BaiduMap mBaiduMap = null;
    Polyline mPolyline = null;
    List<LatLng> mPoints = new ArrayList<>(); // 创建一个列表用于存储所有的点
    Marker mMarker = null; // 新增：用于显示当前位置的标记

    private StompClient mStompClient;
    private CompositeDisposable compositeDisposable; // 新增：用于管理订阅

    private static final String TAG = "MessageActivity";
    private PieChart pieChart;

    @Nullable
    @Override
    public View onCreateView(@NonNull LayoutInflater inflater, @Nullable ViewGroup container,
                             @Nullable Bundle savedInstanceState) {
        View view = inflater.inflate(R.layout.chart_union, container, false);

//        SDKInitializer.setAgreePrivacy(requireContext(), true);
//        SDKInitializer.initialize(requireContext());
        Log.d(TAG, "SDK initialized");

        compositeDisposable = new CompositeDisposable();

        // Add headers to STOMP client
        Map<String, String> headers = new HashMap<>();
        headers.put("accept-version", "1.1,1.0");
        headers.put("heart-beat", "10000,10000");

        // Create STOMP over WebSocket with headers
        String stompUrl = "http://192.168.255.136:8080/ws/websocket";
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
            new JSONParseTask(this).execute(topicMessage.getPayload());
        }, error -> {
            Log.e(TAG, "Error in topic", error);
            Log.e(TAG, "Error in topic Details: " + error.getMessage());
        });

        compositeDisposable.add(dispTopic);

        mStompClient.connect();

        mMapView = view.findViewById(R.id.bmapView);
        mBaiduMap = mMapView.getMap();
        // 在onCreate方法中，添加以下代码来启用缩放控件
        mBaiduMap.getUiSettings().setZoomGesturesEnabled(true);
        // Initialize BarChart
        chart = view.findViewById(R.id.bar_chart);
        chart.getAxisRight().setEnabled(false);
        chart.getLegend().setEnabled(true);
        chart.getDescription().setEnabled(false);
        chart.setAutoScaleMinMaxEnabled(true);
        XAxis xAxis = chart.getXAxis();
        xAxis.setPosition(XAxis.XAxisPosition.BOTTOM);
        xAxis.setDrawGridLines(false);
        xAxis.setGranularity(1f);
        xAxis.setValueFormatter(new ValueFormatter() {
            @Override
            public String getFormattedValue(float value) {
                return value == 0 ? "海拔" : "";
            }
        });

        ArrayList<BarEntry> entries = new ArrayList<>();
        entries.add(new BarEntry(0, 0));
        BarDataSet dataSet = new BarDataSet(entries, "海拔");
        dataSet.setBarBorderWidth(0.4f);
        dataSet.setDrawValues(false);
        ArrayList<IBarDataSet> dataSets = new ArrayList<>();
        dataSets.add(dataSet);
        BarData data = new BarData(dataSets);
        data.setBarWidth(0.3f);
        chart.setData(data);
        chart.invalidate();
        pieChart = view.findViewById(R.id.pie_chart);
        lineChart = view.findViewById(R.id.line_chart);


        heartbeatText = view.findViewById(R.id.heartbeat_text);
        initChart();
        return view;
    }
    private void initChart() {

        ArrayList<Entry> heartbeatData = new ArrayList<>();
        dataSet = new LineDataSet(heartbeatData, "心率");
        dataSet.setLineWidth(2.5f);
        dataSet.setDrawCircles(true);
        dataSet.setCircleHoleRadius(4.5f);
//        dataSet.setHighLightColor(Color.rgb(244,0,0));
        dataSet.setDrawValues(true);

        dataSet.setColor(Color.RED); // Set line color
        dataSet.setCircleColor(Color.RED); // Set dot color
        dataSet.setDrawFilled(true); // Enable fill area under the line
        dataSet.setFillDrawable(new GradientDrawable(
                GradientDrawable.Orientation.BOTTOM_TOP,
                new int[] { Color.TRANSPARENT, Color.RED })); // Set fill gradient


        LineData lineData = new LineData(dataSet);
        lineChart.setData(lineData);
        lineChart.getDescription().setEnabled(false);
        // Disable grid lines
        lineChart.getAxisLeft().setDrawGridLines(false);
        lineChart.getXAxis().setDrawGridLines(false);


        XAxis xAxis = lineChart.getXAxis();
        xAxis.setEnabled(true);
        xAxis.setDrawLabels(false);
        xAxis.setTextColor(Color.BLACK);
        xAxis.setValueFormatter(new ValueFormatter() {
            private final SimpleDateFormat mFormat = new SimpleDateFormat("HH:mm", Locale.getDefault());

            {
                mFormat.setTimeZone(TimeZone.getTimeZone("UTC"));
            }
            @Override
            public String getFormattedValue(float value) {
                long millis = ((long) value);
                return mFormat.format(new Date(millis));
            }
        });
    }

    private FriendFragment fragment;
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
        public void addEntry(float value) {
            BarData data = chart.getData();

            if (data != null) {
                IBarDataSet set = data.getDataSetByIndex(0);

                if (set == null) {
                    ArrayList<BarEntry> entries = new ArrayList<>();
                    entries.add(new BarEntry(0, value));
                    set = new BarDataSet(entries, "");
                    set.setDrawValues(true); // 更改此处以在柱形上绘制数值
//                set.setValueTextSize(10f); // 可以通过这个方法设置数值的字体大小
//                set.setValueFormatter(heightValueFormatter); // 使用 heightValueFormatter
                    data.addDataSet(set);
                } else {
                    BarEntry entry = set.getEntryForIndex(0);
                    entry.setY(value);
                }

                data.notifyDataChanged();
                chart.notifyDataSetChanged();
                chart.invalidate();
            }
        }

        public JSONParseTask(FriendFragment fragment1) {
            fragment = fragment1;
        }

        @Override
        protected void onPostExecute(JSONObject jsonObject) {
            super.onPostExecute(jsonObject);
            if (jsonObject != null) {
                try {
                    if (jsonObject.has("name") && !jsonObject.getString("name").equals("suxiaoge")) {
                        // 如果 "name" 字段的值不等于 "suxiaoge"，则返回并不处理该条数据
                        return;
                    }
                    double latitude = jsonObject.getDouble("latitude");
                    double longitude = jsonObject.getDouble("longitude");
                    Log.d(TAG, "Latitude: " + latitude + ", Longitude: " + longitude);
                    updateMap(latitude, longitude);
                    currentHeight = jsonObject.getDouble("height");
                    Log.d(TAG, "海拔值: " + currentHeight);
                    TextView tvCurrentHeight = fragment.getView().findViewById(R.id.tvCurrentHeight);
                    tvCurrentHeight.setText(String.format("当前海拔：%.1f", currentHeight));
                    addEntry((float) currentHeight);

                    float heartbeat = (float) jsonObject.getDouble("heartbeat");
                    long timestamp = System.currentTimeMillis();
                    if (firstTimestamp < 0) {
                        firstTimestamp = timestamp;
                    }
                    long relativeTimestamp = timestamp - firstTimestamp;
                    dataSet.addEntry(new Entry(relativeTimestamp, heartbeat));

                    if (dataSet.getEntryCount() > 1000) {
                        dataSet.removeFirst();
                    }
                    lineChart.getData().notifyDataChanged();
                    lineChart.notifyDataSetChanged();
                    lineChart.invalidate();
                    lineChart.setVisibleXRangeMaximum(60000);
                    lineChart.moveViewToX(dataSet.getEntryForIndex(dataSet.getEntryCount() - 1).getX());
                    heartbeatText.setText("苏晓格当前心率: " + heartbeat);
                } catch (JSONException e) {
                    e.printStackTrace();
                    Log.e(TAG, "JSON error", e);
                }
            }
            if (jsonObject.has("bo")) {
                float bloodOxygen = 0;
                String boString = jsonObject.optString("bo");
                if (boString != null) {
                    try {
                        bloodOxygen = Float.parseFloat(boString);
                        pieChart.setCenterText("当前血氧溶度: " + boString + "%");
                    } catch (NumberFormatException e) {
                        e.printStackTrace();
                        // Handle the exception...
                    }
                }
                pieChart.setCenterTextSize(10f); // 根据需要调整大小
                Log.d(TAG, "blood_oxygen: " + bloodOxygen);
                ArrayList<PieEntry> entries = new ArrayList<>();
                entries.add(new PieEntry(bloodOxygen, "Oxygen"));
                entries.add(new PieEntry(100.0f - bloodOxygen, "Non-Oxygen"));
                Description description = new Description();
                description.setText("");
                pieChart.setDescription(description);
                PieDataSet dataSet = new PieDataSet(entries, "血氧溶度");
                dataSet.setColors(ColorTemplate.COLORFUL_COLORS);
                PieData data = new PieData(dataSet);

                pieChart.setData(data);
                pieChart.invalidate();
            }
        }
    }

    private void updateTimestampChart(long timestamp) {
        long deltaTimestamp = timestamp - firstTimestamp;
        Log.d(TAG, "Delta Timestamp: " + deltaTimestamp);
        Entry entry = new Entry(deltaTimestamp, 1);
        dataSet.addEntry(entry);
        lineChart.getData().notifyDataChanged();
        lineChart.notifyDataSetChanged();
        lineChart.invalidate();
    }

    private void updateHeartbeatChart(double heartbeat) {
        Entry entry = new Entry(0, (float) heartbeat);
        dataSet.addEntry(entry);
        lineChart.getData().notifyDataChanged();
        lineChart.notifyDataSetChanged();
        lineChart.invalidate();
    }

    private void updateHeightChart(double height) {
        currentHeight = height;
        ArrayList<BarEntry> entries = new ArrayList<>();
        entries.add(new BarEntry(0, (float) height));
        BarDataSet dataSet = new BarDataSet(entries, "海拔");
        dataSet.setBarBorderWidth(0.4f);
        dataSet.setDrawValues(false);
        ArrayList<IBarDataSet> dataSets = new ArrayList<>();
        dataSets.add(dataSet);
        BarData data = new BarData(dataSets);
        data.setBarWidth(0.3f);
        chart.setData(data);
        chart.invalidate();
    }

    private void updateMap(double latitude, double longitude) {
        LatLng latLng = new LatLng(latitude, longitude);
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
                    TextView tvLocation = fragment.getView().findViewById(R.id.tv_location);
                    tvLocation.setText("苏晓格当前位置: " + result.getAddress());
                }
                // 在接收到结果后销毁mSearch
                mSearch.destroy();
            }

        });
// 反Geo搜索
        mSearch.reverseGeoCode(new ReverseGeoCodeOption()
                .location(latLng)
                .newVersion(1));

        mPoints.add(latLng);

        // 若是第一次运行，设置地图中心点为当前位置
        if (mPoints.size() == 1) {
            MapStatusUpdate u = MapStatusUpdateFactory.newLatLng(latLng);
            mBaiduMap.setMapStatus(u);
        }

        // 画线
        if (mPolyline != null) {
            mPolyline.remove();
        }
        if (mPoints.size() >= 2) { // 确保有至少两个点
            PolylineOptions polylineOptions = new PolylineOptions().points(mPoints).width(5).color(Color.RED);
            mPolyline = (Polyline) mBaiduMap.addOverlay(polylineOptions);
        }

        // 设置地图中心点为当前位置
        MapStatusUpdate u = MapStatusUpdateFactory.newLatLng(latLng);
        mBaiduMap.setMapStatus(u);

        // 添加标记
        if (mMarker != null) {
            mMarker.remove();
        }
        BitmapDescriptor bitmap = BitmapDescriptorFactory.fromResource(R.drawable.icon_marker);
        OverlayOptions options = new MarkerOptions().position(latLng).icon(bitmap);
        mMarker = (Marker) mBaiduMap.addOverlay(options);
        MapStatusUpdate zoomUpdate = MapStatusUpdateFactory.zoomTo(21);
        mBaiduMap.setMapStatus(zoomUpdate);
    }

//    @Override
//    public void onDestroy() {
//        super.onDestroy();
//        mMapView.onDestroy();
//        compositeDisposable.dispose();
//    }
//
//    @Override
//    public void onResume() {
//        super.onResume();
//        mMapView.onResume();
//    }
//
//    @Override
//    public void onPause() {
//        super.onPause();
//        mMapView.onPause();
//    }
}

