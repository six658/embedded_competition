package com.zzm.haisi.chart;


import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.os.AsyncTask;
import android.os.Bundle;
import android.util.Log;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;

import com.github.mikephil.charting.charts.LineChart;
import com.github.mikephil.charting.components.XAxis;
import com.github.mikephil.charting.data.Entry;
import com.github.mikephil.charting.data.LineData;
import com.github.mikephil.charting.data.LineDataSet;
import com.github.mikephil.charting.formatter.ValueFormatter;
import com.zzm.haisi.R;

import org.json.JSONException;
import org.json.JSONObject;
import org.json.JSONTokener;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.Locale;
import java.util.Objects;
import java.util.TimeZone;
import java.util.concurrent.TimeUnit;

import io.reactivex.disposables.CompositeDisposable;
import ua.naiksoftware.stomp.Stomp;
import ua.naiksoftware.stomp.StompClient;
//public class LineChartActivity extends AppCompatActivity {
//
//    private LineChart lineChart;
//    private LineDataSet dataSet;
//    private CompositeDisposable compositeDisposable;
//    private StompClient mStompClient;
//
//    @Override
//    protected void onCreate(Bundle savedInstanceState) {
//        super.onCreate(savedInstanceState);
//        setContentView(R.layout.activity_linechart);
//
//        compositeDisposable = new CompositeDisposable();
//        String stompUrl = "http://10.0.2.2:8080/ws/websocket";
//        mStompClient = Stomp.over(Stomp.ConnectionProvider.OKHTTP, stompUrl);
//
//        initChart();
//        initWebSocket();
//    }
//
//    private void initChart() {
//        lineChart = findViewById(R.id.chart);
//
//        ArrayList<Entry> heartbeatData = new ArrayList<>();
//        dataSet = new LineDataSet(heartbeatData, "Heartbeat");
//        dataSet.setLineWidth(2.5f);
//        dataSet.setDrawCircles(true);
//        dataSet.setCircleHoleRadius(4.5f);
//        dataSet.setHighLightColor(Color.rgb(244,0,0));
//        dataSet.setDrawValues(true);
//
//        LineData lineData = new LineData(dataSet);
//        lineChart.setData(lineData);
//        lineChart.getDescription().setEnabled(false);
//        XAxis xAxis = lineChart.getXAxis();
//        xAxis.setEnabled(true);
//        xAxis.setTextColor(Color.BLACK);
//        xAxis.setValueFormatter(new ValueFormatter() {
//            private final SimpleDateFormat mFormat = new SimpleDateFormat("HH:mm", Locale.getDefault());
//
//            {
//                mFormat.setTimeZone(TimeZone.getTimeZone("Asia/Shanghai"));
//            }
//            @Override
//            public String getFormattedValue(float value) {
//                long millis = ((long) value)*1000;
//                return mFormat.format(new Date(millis));
//            }
//        });
//    }
//
//    private void initWebSocket() {
//        mStompClient.lifecycle().subscribe(lifecycleEvent -> {
//            switch (lifecycleEvent.getType()) {
//                case OPENED:
//                    mStompClient.send("/app/iotdata", "{\"test\":\"test\"}").subscribe();
//                    break;
//            }
//        });
//
//        mStompClient.topic("/topic/iotdata").subscribe(topicMessage -> {
//            new JSONParseTask().execute(topicMessage.getPayload());
//        });
//
//        mStompClient.connect();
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
//                return null;
//            }
//        }
//
//        @Override
//        protected void onPostExecute(JSONObject jsonObject) {
//            super.onPostExecute(jsonObject);
//            try {
//                if (jsonObject.has("heartbeat")) {
//                    float heartbeat = (float) jsonObject.getDouble("heartbeat");
//                    long timestamp = System.currentTimeMillis();
//                    dataSet.addEntry(new Entry((float)timestamp/1000, heartbeat));
//// 直接使用系统当前时间作为x轴的值
//
//                    if (dataSet.getEntryCount() > 1000) {
//                        dataSet.removeFirst();
//                    }
//                    lineChart.getData().notifyDataChanged();
//                    lineChart.notifyDataSetChanged();
//                    lineChart.invalidate();
//
//                    lineChart.setVisibleXRangeMinimum(60 * 60 * 1000);  // 设定x轴最小可视范围为1小时
//                    lineChart.setVisibleXRangeMaximum(24 * 60 * 60 * 1000);  // 设定x轴最大可视范围为24小时
//
//                    // 当数据点超过可视范围时，将视图滚动到最新的数据点
//                    if (dataSet.getEntryCount() > 60) {
//                        lineChart.moveViewToX(dataSet.getEntryForIndex(dataSet.getEntryCount() - 1).getX());
//                    }
//                }
//            } catch (JSONException e) {
//                e.printStackTrace();
//            }
//        }
//    }
//
//    @Override
//    protected void onDestroy() {
//        mStompClient.disconnect();
//        if (compositeDisposable != null) {
//            compositeDisposable.dispose();
//        }
//        super.onDestroy();
//    }
//}

public class LineChartActivity extends AppCompatActivity {

    private LineChart lineChart;
    private LineDataSet dataSet;
    private CompositeDisposable compositeDisposable;
    private StompClient mStompClient;
    private long firstTimestamp = -1;
    private TextView heartbeatText;
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_linechart);
        heartbeatText = findViewById(R.id.heartbeat_text);
        compositeDisposable = new CompositeDisposable();
        String stompUrl = "http://10.0.2.2:8080/ws/websocket";
        mStompClient = Stomp.over(Stomp.ConnectionProvider.OKHTTP, stompUrl);

        initChart();
        initWebSocket();
    }

    private void initChart() {
        lineChart = findViewById(R.id.chart);

        ArrayList<Entry> heartbeatData = new ArrayList<>();
        dataSet = new LineDataSet(heartbeatData, "Heartbeat");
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

    private void initWebSocket() {
        mStompClient.lifecycle().subscribe(lifecycleEvent -> {
            switch (lifecycleEvent.getType()) {
                case OPENED:
                    mStompClient.send("/app/iotdata", "{\"test\":\"test\"}").subscribe();
                    break;
            }
        });

        mStompClient.topic("/topic/iotdata").subscribe(topicMessage -> {
            new JSONParseTask().execute(topicMessage.getPayload());
        });

        mStompClient.connect();
    }

    private class JSONParseTask extends AsyncTask<String, Void, JSONObject> {
        @Override
        protected JSONObject doInBackground(String... strings) {
            String text = strings[0];
            try {
                return new JSONObject(text);
            } catch (JSONException e) {
                e.printStackTrace();
                return null;
            }
        }

        @Override
        protected void onPostExecute(JSONObject jsonObject) {
            super.onPostExecute(jsonObject);
            try {
                if (jsonObject.has("heartbeat")) {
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
                }
            } catch (JSONException e) {
                e.printStackTrace();
            }
        }
    }

    @Override
    protected void onDestroy() {
        mStompClient.disconnect();
        if (compositeDisposable != null) {
            compositeDisposable.dispose();
        }
        super.onDestroy();
    }
}



