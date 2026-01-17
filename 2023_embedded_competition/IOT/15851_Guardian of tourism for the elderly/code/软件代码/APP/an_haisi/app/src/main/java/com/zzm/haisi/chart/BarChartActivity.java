package com.zzm.haisi.chart;

import android.os.AsyncTask;
import android.os.Bundle;
import android.util.Log;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;



import org.json.JSONException;
import org.json.JSONObject;

import java.util.ArrayList;

import io.reactivex.disposables.CompositeDisposable;
import io.reactivex.disposables.Disposable;

import ua.naiksoftware.stomp.Stomp;
import ua.naiksoftware.stomp.StompClient;

import com.github.mikephil.charting.charts.BarChart;
import com.github.mikephil.charting.components.XAxis;
import com.github.mikephil.charting.components.YAxis;
import com.github.mikephil.charting.data.BarData;
import com.github.mikephil.charting.data.BarEntry;
import com.github.mikephil.charting.data.BarDataSet;
import com.github.mikephil.charting.formatter.ValueFormatter;
import com.github.mikephil.charting.interfaces.datasets.IBarDataSet;
import com.zzm.haisi.R;

public class BarChartActivity extends AppCompatActivity {
    private double currentHeight; // 添加这个新的类成员变量
    private BarChart chart;
    private StompClient mStompClient;
    private CompositeDisposable compositeDisposable;
    private static final String TAG = "BarChartActivity";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_barchart);

        chart = (BarChart) findViewById(R.id.bar_chart);
        chart.getAxisRight().setEnabled(false); // 右侧Y轴不显示
//        chart.getXAxis().setEnabled(false); // X轴不显示
        chart.getLegend().setEnabled(true); // 图例不显示
        chart.getDescription().setEnabled(false); // 描述不显示
        chart.setAutoScaleMinMaxEnabled(true); // 添加这一行
        XAxis xAxis = chart.getXAxis();
        xAxis.setPosition(XAxis.XAxisPosition.BOTTOM);
        xAxis.setDrawGridLines(false);
        xAxis.setGranularity(1f); // 设置X轴的最小间隔
        xAxis.setValueFormatter(new ValueFormatter() {
            @Override
            public String getFormattedValue(float value) {
                return value == 0 ? "海拔" : ""; // 只有在第一个位置绘制 "海拔" 标签
            }
        });

        ArrayList<BarEntry> entries = new ArrayList<>();
        entries.add(new BarEntry(0, 0));  // 在创建图表时添加一个条目

        BarDataSet dataSet = new BarDataSet(entries, "海拔");

        dataSet.setBarBorderWidth(0.4f); // 设置柱形的宽度
        dataSet.setDrawValues(false); // 不在柱形上绘制数值

        ArrayList<IBarDataSet> dataSets = new ArrayList<>();
        dataSets.add(dataSet);

        BarData data = new BarData(dataSets);
        data.setBarWidth(0.3f); // 设置柱形的宽度
        chart.setData(data);
        chart.invalidate(); // refresh
        compositeDisposable = new CompositeDisposable();
        String stompUrl = "http://10.0.2.2:8080/ws/websocket";
        mStompClient = Stomp.over(Stomp.ConnectionProvider.OKHTTP, stompUrl);

        Disposable dispLifecycle = mStompClient.lifecycle().subscribe(lifecycleEvent -> {
            switch (lifecycleEvent.getType()) {
                case OPENED:
                    mStompClient.send("/app/iotdata", "{\"test\":\"test\"}").subscribe();
                    break;
            }
        });

        compositeDisposable.add(dispLifecycle);

        Disposable dispTopic = mStompClient.topic("/topic/iotdata").subscribe(topicMessage -> {
            new JSONParseTask().execute(topicMessage.getPayload());
        });

        compositeDisposable.add(dispTopic);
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
            if (jsonObject != null) {
                try {
                    currentHeight = jsonObject.getDouble("height");
                    Log.d(TAG, "海拔值: " +currentHeight );
                    TextView tvCurrentHeight = findViewById(R.id.tvCurrentHeight);
                    tvCurrentHeight.setText(String.format("当前海拔：%.1f", currentHeight));
                    addEntry((float) currentHeight);
                } catch (JSONException e) {
                    e.printStackTrace();
                }
            }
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
    @Override
    protected void onDestroy() {
        super.onDestroy();
        mStompClient.disconnect();
        compositeDisposable.dispose();
    }

}

//    public void addEntry(float value) {
//        BarData data = chart.getData();
//
//        if (data != null) {
//            IBarDataSet set = data.getDataSetByIndex(0);
//
//            if (set == null) {
//                ArrayList<BarEntry> entries = new ArrayList<>();
//                entries.add(new BarEntry(0, value));
//                set = new BarDataSet(entries, "");
//                set.setDrawValues(false); // 不在柱形上绘制数值
//                data.addDataSet(set);
//            } else {
//                BarEntry entry = set.getEntryForIndex(0);
//                entry.setY(value);
//            }
//
//            YAxis leftAxis = chart.getAxisLeft();
//            leftAxis.setAxisMinimum(0);
//            leftAxis.setAxisMaximum(value);
//
//            data.notifyDataChanged();
//            chart.notifyDataSetChanged();
//            chart.invalidate();
//        }
//
//    }

//    public void addEntry(float value) {
//        BarData data = chart.getData();
//
//        if(data != null) {
//            IBarDataSet set = data.getDataSetByIndex(0);
//
//            // 检查数据集是否为null
//            if(set == null) {
//                ArrayList<BarEntry> entries = new ArrayList<>();
//                entries.add(new BarEntry(0, value)); // 创建一个新的条形
//                set = new BarDataSet(entries, "Label");
//                data.addDataSet(set);
//            } else {
//                // 更新现有条形的高度
//                BarEntry entry = set.getEntryForIndex(0);
//                entry.setY(value);
//            }
//
//            data.notifyDataChanged();
//            chart.invalidate(); // 刷新图表
//        }
//    }


