package com.example.speakandlisten.Database;

import android.content.Context;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.util.Log;

import java.util.Vector;


public class Dao {

    private final DatabaseHelper helper;
    public Dao(Context context){

        helper = new DatabaseHelper(context);

    }
    public int detination_noQuery(String destination){//通过建筑物名称查对应道路标识码
        SQLiteDatabase db = helper.getWritableDatabase();
        Cursor cursor = db.query(Constants.TABLE_NAME,new String[]{"Prompno"},"Prompts = ?",new String[]{destination},null,null,null,null);
        int prompno = 0;
        while(cursor.moveToNext()){
            prompno = cursor.getInt(0);
            break;
        }
        cursor.close();
        return prompno;
    }
    public int rfid_noQuery(String rfid){//通过rfid查对应道路标识码
        SQLiteDatabase db = helper.getWritableDatabase();
        Log.d("rfid",rfid);
        Cursor cursor = db.query(Constants.TABLE_NAME,new String[]{"Prompno"},"RFID = ?",new String[]{rfid},null,null,null,null);
        int prompno = 0;
        while(cursor.moveToNext()){
            prompno = cursor.getInt(0);
            break;
        }
        cursor.close();
        return prompno;
    }
    public String rfidQuery(int prompno){//通过当前道路标识码查RFID标识码
        SQLiteDatabase db = helper.getWritableDatabase();
        Cursor cursor = db.query(Constants.TABLE_NAME,new String[]{"RFID"},"Prompno = ?",new String[]{Integer.toString(prompno)},null,null,null,null);
        String RFID = "";
        while(cursor.moveToNext()){
            RFID = cursor.getString(0);
            break;
        }
        cursor.close();
        return RFID;
    }
    public String curPositionQuery(String Rfid){//通过RFID标识码查询当前位置信息
        SQLiteDatabase db = helper.getWritableDatabase();
        //columns:要查询出来的列名  selection:查询条件子句    selectionArgs:对应于selection语句中占位符的值  limit:指定偏移量和获取的记录数
        Cursor cursor = db.query(Constants.TABLE_NAME,new String[]{"Prompts"},"RFID = ?",new String[]{Rfid},null,null,null,null);
        String prompts = "";
        while(cursor.moveToNext()){
            prompts = cursor.getString(0);
            break;
        }

        cursor.close();
//        db.close();
        return prompts;
    }
    public Vector<Integer> pathQuery(String Rfid, String destination, Dijktra_Date dijktra_date){//路径规划
        dijktra_date.dijktra.get_Dijktra(rfid_noQuery(Rfid));
        return dijktra_date.dijktra.print_path(detination_noQuery(destination));
    }
    public boolean destinationQuery(String destination){//判断目的地是否存在表中
        SQLiteDatabase db = helper.getWritableDatabase();
        Cursor cursor = db.query(Constants.TABLE_NAME,new String[]{"Prompts"},"Prompts = ?",new String[]{destination},null,null,null,null);
        String prompts = "";
        while(cursor.moveToNext()){
            prompts = cursor.getString(0);
            break;
        }
        if(prompts.equals(destination)){
            return true;
        } else{
            return false;
        }
    }

    public String directionQuery(int first_point, int second_point, int third_point) {//导向信息
        SQLiteDatabase db = helper.getWritableDatabase();
        Cursor cursor = db.query(Constants.TABLE_NAME,new String[]{"Tips"},"Prompbf = ? and Prompno = ? and Prompend = ?",new String[]{Integer.toString(first_point), Integer.toString(second_point), Integer.toString(third_point)},null,null,null,null);
        String Tips = "";
        while(cursor.moveToNext()) {
            Tips = cursor.getString(0);
            break;
        }
        cursor.close();
//        db.close();
        return Tips;
    }

    public boolean constructionQuery(String Rfid) {//特殊建筑物播报
        SQLiteDatabase db = helper.getWritableDatabase();
        Cursor cursor = db.query(Constants.TABLE_NAME,new String[]{"Istrue"},"RFID = ?",new String[]{Rfid},null,null,null,null);
        int Tips = 0;
        Log.d("rfid",Rfid);
        while(cursor.moveToNext()) {
            Tips = cursor.getInt(0);
            break;
        }
        cursor.close();
//        db.close();
        if(Tips == 1){
            return true;
        }else{
            return false;
        }
    }

}
