package com.zzm.haisi;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.os.AsyncTask;
import android.os.Bundle;
import android.util.Log;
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

public class ChartUnion extends Activity {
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

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);



        SDKInitializer.setAgreePrivacy(getApplicationContext(), true);
        SDKInitializer.initialize(getApplicationContext());
        Log.d(TAG, "SDK initialized");
        setContentView(R.layout.chart_union);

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
            new com.zzm.haisi.ChartUnion.JSONParseTask().execute(topicMessage.getPayload());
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
        // Initialize BarChart
        chart = (BarChart) findViewById(R.id.bar_chart);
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
        pieChart = findViewById(R.id.pie_chart);
        lineChart = findViewById(R.id.line_chart);


        heartbeatText = findViewById(R.id.heartbeat_text);
        initChart();
    }
    private void initChart() {




        ArrayList<Entry> heartbeatData = new ArrayList<>();
        dataSet = new LineDataSet(heartbeatData, "Heartbeat");
        dataSet.setLineWidth(2.5f);
        dataSet.setDrawCircles(true);
        dataSet.setCircleHoleRadius(4.5f);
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

        YAxis rightYAxis = lineChart.getAxisRight();
        rightYAxis.setEnabled(false);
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
                    currentHeight = jsonObject.getDouble("height");
                    Log.d(TAG, "海拔值: " + currentHeight);
                    TextView tvCurrentHeight = findViewById(R.id.tvCurrentHeight);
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
                    heartbeatText.setText("Current Heartbeat: " + heartbeat);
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
                pieChart.setCenterTextSize(20f); // 根据需要调整大小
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

        private void updateMap(double latitude, double longitude) {
            LatLng point = new LatLng(latitude, longitude);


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
    }
}