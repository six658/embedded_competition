package com.zzm.haisi.chart;

import static android.content.ContentValues.TAG;

import android.os.Bundle;
import android.util.Log;

import androidx.appcompat.app.AppCompatActivity;

import com.github.mikephil.charting.charts.PieChart;
import com.github.mikephil.charting.components.Description;
import com.github.mikephil.charting.data.PieData;
import com.github.mikephil.charting.data.PieDataSet;
import com.github.mikephil.charting.data.PieEntry;
import com.github.mikephil.charting.utils.ColorTemplate;
import com.zzm.haisi.R;

import org.json.JSONException;
import org.json.JSONObject;

import java.util.ArrayList;

import io.reactivex.android.schedulers.AndroidSchedulers;
import io.reactivex.disposables.CompositeDisposable;
import io.reactivex.schedulers.Schedulers;
import ua.naiksoftware.stomp.Stomp;
import ua.naiksoftware.stomp.StompClient;

public class PieChartActivity extends AppCompatActivity {

    private CompositeDisposable compositeDisposable;
    private StompClient mStompClient;
    private PieChart pieChart;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_piechart);

        pieChart = findViewById(R.id.pie_chart);

        setupStompClient();
    }

    private void setupStompClient() {
        compositeDisposable = new CompositeDisposable();
        String stompUrl = "http://10.0.2.2:8080/ws/websocket";
        mStompClient = Stomp.over(Stomp.ConnectionProvider.OKHTTP, stompUrl);

        mStompClient.lifecycle()
                .subscribeOn(Schedulers.io())
                .observeOn(AndroidSchedulers.mainThread())
                .subscribe(lifecycleEvent -> {
                    switch (lifecycleEvent.getType()) {
                        case OPENED:
                            mStompClient.send("/app/iotdata", "{\"test\":\"test\"}")
                                    .subscribeOn(Schedulers.io())
                                    .observeOn(AndroidSchedulers.mainThread())
                                    .subscribe();
                            break;
                    }
                });

        mStompClient.topic("/topic/iotdata")
                .subscribeOn(Schedulers.io())
                .observeOn(AndroidSchedulers.mainThread())
                .subscribe(topicMessage -> {
                    try {
                        JSONObject jsonObject = new JSONObject(topicMessage.getPayload());
                        float bloodOxygen = Float.parseFloat(jsonObject.getString("bo"));
                        pieChart.setCenterText("当前血氧溶度: " + jsonObject.getString("bo")+"%");
                        pieChart.setCenterTextSize(20f); // you can adjust the size as needed
                        Log.d(TAG, "blood_oxygen: "+bloodOxygen);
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
                    } catch (JSONException e) {
                        e.printStackTrace();
                    }
                });

        mStompClient.connect();
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        mStompClient.disconnect();
        if (compositeDisposable != null) compositeDisposable.dispose();
    }
}

