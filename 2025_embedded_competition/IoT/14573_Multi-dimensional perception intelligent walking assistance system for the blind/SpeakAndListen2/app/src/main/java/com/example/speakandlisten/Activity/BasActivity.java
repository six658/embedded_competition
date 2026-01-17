package com.example.speakandlisten.Activity;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.view.View;
import android.widget.TextView;

public class BasActivity extends Activity {

    private String ERROR = "exception";
    public String AS = "AppRunTime";
    private Context context;
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
    }

    public void getContext(Context context){
        this.context = context;
    }

    public TextView setTextButton(int view){
        TextView textView = findViewById(view);
        textView.setOnClickListener((View.OnClickListener) context);
        return textView;
    }
    public void setButton(int view){
        View textView = findViewById(view);
        textView.setOnClickListener((View.OnClickListener) context);
    }
    public void setText(int view, String string){
        TextView textView = findViewById(view);
        textView.setText(string);
    }

}
