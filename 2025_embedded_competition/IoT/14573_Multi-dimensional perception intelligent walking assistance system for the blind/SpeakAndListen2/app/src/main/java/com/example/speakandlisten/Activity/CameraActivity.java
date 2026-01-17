package com.example.speakandlisten.Activity;

import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.hardware.Camera;
import android.os.Bundle;
import android.os.Environment;
import android.provider.MediaStore;
import android.util.Log;
import android.view.View;
import android.widget.ImageView;
import android.widget.Toast;

import androidx.appcompat.app.AppCompatActivity;

import com.example.speakandlisten.Activity.CameraSurfaceView;
import com.example.speakandlisten.R;

import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.UUID;

import static java.lang.Thread.sleep;

public class CameraActivity extends AppCompatActivity {
    private boolean isClick = true;
    private CameraSurfaceView mCameraSurfaceView;
    private Camera.ShutterCallback mShutterCallback = new Camera.ShutterCallback() {
        @Override
        public void onShutter() {

        }
    };
    private Camera.PictureCallback rawPictureCallback = new Camera.PictureCallback() {
        @Override
        public void onPictureTaken(byte[] data, Camera camera) {

        }
    };
    private Camera.PictureCallback jpegPictureCallback = new Camera.PictureCallback() {
        @Override
        public void onPictureTaken(byte[] data, Camera camera) {

            mCameraSurfaceView.startPreview();

            saveFile(data);

            Toast.makeText(CameraActivity.this, "拍照成功", Toast.LENGTH_SHORT).show();
            isClick = true;

        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.camera);
        ImageView img_take_photo = (ImageView) findViewById(R.id.img_take_photo);
        mCameraSurfaceView = (CameraSurfaceView) findViewById(R.id.sv_camera);
        img_take_photo.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                takePhoto();
            }
        });
        img_take_photo.post(new Runnable() {
            @Override
            public void run() {
                img_take_photo.performClick();
            }
        });
    }

    public void takePhoto() {
        if (isClick) {
            isClick = false;
            mCameraSurfaceView.takePicture(mShutterCallback, rawPictureCallback, jpegPictureCallback);
        }
    }

    public void saveFile(byte[] data) {

        SimpleDateFormat timeStampFormat = new SimpleDateFormat("HH_mm_ss");
        File file = null;
        String filename = timeStampFormat.format(new Date());
        //创建File对象
        FileOutputStream outputStream = null;
        if (!Environment.getExternalStorageState().equals(Environment.MEDIA_MOUNTED)) {
            Log.d("CameraData","SD卡不可用");
        }
        try {
            File dir = new File(getExternalFilesDir(null).getPath()+"/takePhoto");
            if (!dir.exists()) {
                dir.mkdir();
                Log.d("CameraData", "文件路径创建成功");
            }
            file = new File(dir+ "/"+ filename + ".jpg");
            if (!file.exists()) {
                file.createNewFile();
                Log.d("CameraData", "文件创建成功");
            }
            outputStream = new FileOutputStream(file);
            Log.d("CameraData","创建字节流成功");
            BufferedOutputStream bufferedOutputStream = new BufferedOutputStream(outputStream);
            bufferedOutputStream.write(data, 0, data.length);
        } catch (Exception e) {
            e.printStackTrace();
        } finally {
            try {
                if(outputStream != null)outputStream.close();
            } catch (IOException e) {
                e.printStackTrace();
            }
        }

    // 其次把文件插入到系统图库
//        try {
//            MediaStore.Images.Media.insertImage(getContentResolver(),
//                    file.getAbsolutePath(), filename, null);
//        } catch (FileNotFoundException e) {
//            e.printStackTrace();
//        }
        Intent img = new Intent();
        img.putExtra("photo", file.getAbsolutePath());
        this.setResult(-1,img);
        finish();
    }
}
