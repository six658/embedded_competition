package com.example.speakandlisten.Database;

import android.content.Context;
import android.database.sqlite.SQLiteDatabase;
import android.database.sqlite.SQLiteOpenHelper;
import android.util.Log;

public class DatabaseHelper extends SQLiteOpenHelper {


    private static final String TAG = "DatabaseHelper";


    public DatabaseHelper(Context context) {
        super(context, Constants.DATABASE_NAME, null, Constants.VERSOIN_CODE);
    }

    @Override
    public void onCreate(SQLiteDatabase db) {
        Log.d(TAG,"创建数据库...");

        String sql = "create table " + Constants.TABLE_NAME + "(Prompbf integer,Prompno integer,Prompend integer,Prompts vharchar,Tips vharchar,RFID vharchar,Istrue integer not null,primary key(Prompbf,Prompno,Prompend))";
        db.execSQL(sql);
        String sql1 = "insert into " + Constants.TABLE_NAME + "(Prompbf,Prompno,Prompend,Prompts,Tips,RFID,Istrue) values(?,?,?,?,?,?,?)";
        db.execSQL(sql1,new Object[]{2,1,2,"北苑宿舍南面","请直行","E4 4D E1 D1 ",0});

        db.execSQL(sql1,new Object[]{1,2,3,"北苑宿舍","请直行","24 4E E1 D1 ",1});
        db.execSQL(sql1,new Object[]{3,2,1,"北苑宿舍","请直行","24 4E E1 D1 ",1});

        db.execSQL(sql1,new Object[]{2,3,4,"北苑宿舍南面","请直行","64 4E E1 D1 ",0});
        db.execSQL(sql1,new Object[]{4,3,2,"北苑宿舍南面","请直行","64 4E E1 D1 ",0});

        db.execSQL(sql1,new Object[]{3,4,5,"北苑宿舍南面","请左拐","A4 4E E1 D1 ",0});
        db.execSQL(sql1,new Object[]{5,4,3,"北苑宿舍南面","请右拐","A4 4E E1 D1 ",0});

        db.execSQL(sql1,new Object[]{4,5,6,"北苑篮球场","请直行","E4 4E E1 D1 ",1});
        db.execSQL(sql1,new Object[]{6,5,4,"北苑篮球场","请直行","E4 4E E1 D1 ",1});

        db.execSQL(sql1,new Object[]{5,6,7,"体育馆","请右拐","24 4F E1 D1 ",1});
        db.execSQL(sql1,new Object[]{7,6,5,"体育馆","请左拐","24 4F E1 D1 ",1});
        db.execSQL(sql1,new Object[]{5,6,27,"体育馆","请直行","24 4F E1 D1 ",1});
        db.execSQL(sql1,new Object[]{27,6,5,"体育馆","请直行","24 4F E1 D1 ",1});
        db.execSQL(sql1,new Object[]{7,6,27,"体育馆","请右拐","24 4F E1 D1 ",1});
        db.execSQL(sql1,new Object[]{27,6,7,"体育馆","请左拐","24 4F E1 D1 ",1});

        db.execSQL(sql1,new Object[]{6,7,8,"北苑篮球场南面","请直行","64 4F E1 D1 ",0});
        db.execSQL(sql1,new Object[]{8,7,6,"北苑篮球场南面","请直行","64 4F E1 D1 ",0});

        db.execSQL(sql1,new Object[]{7,8,9,"北苑篮球场南面","请直行","64 6B E1 D1 ",0});
        db.execSQL(sql1,new Object[]{9,8,7,"北苑篮球场南面","请直行","64 6B E1 D1 ",0});

        db.execSQL(sql1,new Object[]{8,9,10,"北苑篮球场南面","请直行","A4 6B E1 D1 ",0});
        db.execSQL(sql1,new Object[]{10,9,8,"北苑篮球场南面","请直行","A4 6B E1 D1 ",0});

        db.execSQL(sql1,new Object[]{9,10,11,"北苑篮球场南面","请右拐","A4 A7 E2 D1 ",0});
        db.execSQL(sql1,new Object[]{11,10,9,"北苑篮球场南面","请左拐","A4 A7 E2 D1 ",0});
        db.execSQL(sql1,new Object[]{9,10,37,"北苑篮球场南面","请左拐","A4 A7 E2 D1 ",0});
        db.execSQL(sql1,new Object[]{37,10,9,"北苑篮球场南面","请右拐","A4 A7 E2 D1 ",0});
        db.execSQL(sql1,new Object[]{11,10,37,"北苑篮球场南面","请直行","A4 A7 E2 D1 ",0});
        db.execSQL(sql1,new Object[]{37,10,11,"北苑篮球场南面","请直行","A4 A7 E2 D1 ",0});

        db.execSQL(sql1,new Object[]{10,11,12,"田家炳楼北面","请左拐","74 85 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{12,11,10,"田家炳楼北面","请右拐","74 85 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{11,12,13,"田家炳楼北面","请直行","B4 85 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{13,12,11,"田家炳楼北面","请直行","B4 85 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{12,13,14,"田家炳楼北面","请直行","F4 85 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{14,13,12,"田家炳楼北面","请直行","F4 85 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{13,14,15,"田家炳楼北面","请直行","C4 BC E4 D1 ",0});
        db.execSQL(sql1,new Object[]{15,14,13,"田家炳楼北面","请直行","C4 BC E4 D1 ",0});

        db.execSQL(sql1,new Object[]{14,15,16,"田家炳楼北面","请左拐","04 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{16,15,14,"田家炳楼北面","请右拐","04 BD E4 D1 ",0});

        db.execSQL(sql1,new Object[]{15,16,17,"田家炳楼西面","请直行","44 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{17,16,15,"田家炳楼西面","请直行","44 BD E4 D1 ",0});

        db.execSQL(sql1,new Object[]{16,17,18,"化工楼北面","请右拐","84 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{18,17,16,"化工楼北面","请左拐","84 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{16,17,43,"化工楼北面","请直行","84 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{43,17,16,"化工楼北面","请直行","84 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{18,17,43,"化工楼北面","请右拐","84 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{43,17,18,"化工楼北面","请左拐","84 BD E4 D1 ",0});

        db.execSQL(sql1,new Object[]{17,18,19,"化工楼北面","请直行","C4 BD E4 D1 ",0});
        db.execSQL(sql1,new Object[]{19,18,17,"化工楼北面","请直行","C4 BD E4 D1 ",0});

        db.execSQL(sql1,new Object[]{18,19,20,"化工楼北面","请直行","04 BE E4 D1 ",0});
        db.execSQL(sql1,new Object[]{20,19,18,"化工楼北面","请直行","04 BE E4 D1 ",0});

        db.execSQL(sql1,new Object[]{19,20,21,"化工楼北面","请直行","44 BE E4 D1 ",0});
        db.execSQL(sql1,new Object[]{21,20,19,"化工楼北面","请直行","44 BE E4 D1 ",0});

        db.execSQL(sql1,new Object[]{20,21,22,"化工楼北面","请右拐","84 BE E4 D1 ",0});
        db.execSQL(sql1,new Object[]{22,21,20,"化工楼北面","请左拐","84 BE E4 D1 ",0});
        db.execSQL(sql1,new Object[]{20,21,49,"化工楼北面","请左拐","84 BE E4 D1 ",0});
        db.execSQL(sql1,new Object[]{49,21,20,"化工楼北面","请右拐","84 BE E4 D1 ",0});
        db.execSQL(sql1,new Object[]{49,21,22,"化工楼北面","请直行","84 BE E4 D1 ",0});
        db.execSQL(sql1,new Object[]{22,21,49,"化工楼北面","请直行","84 BE E4 D1 ",0});

        db.execSQL(sql1,new Object[]{23,22,21,"服装楼西面","请直行","04 B5 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{21,22,23,"服装楼西面","请直行","04 B5 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{22,23,22,"服装楼","请直行","44 B5 E5 D1 ",1});

        db.execSQL(sql1,new Object[]{25,24,25,"音乐楼北面","请直行","84 B5 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{24,25,26,"音乐楼北面","请直行","64 D1 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{26,25,24,"音乐楼北面","请直行","64 D1 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{25,26,27,"音乐楼北面","请直行","A4 D1 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{27,26,25,"音乐楼北面","请直行","A4 D1 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{26,27,28,"音乐楼北面","请左拐","E4 D1 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{28,27,26,"音乐楼北面","请右拐","E4 D1 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{6,27,28,"音乐楼北面","请直行","E4 D1 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{28,27,6,"音乐楼北面","请直行","E4 D1 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{26,27,6,"音乐楼北面","请右拐","E4 D1 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{6,27,26,"音乐楼北面","请左拐","E4 D1 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{27,28,29,"电子楼","请直行","34 D2 E5 D1 ",1});
        db.execSQL(sql1,new Object[]{29,28,27,"电子楼","请直行","34 D2 E5 D1 ",1});

        db.execSQL(sql1,new Object[]{28,29,30,"音乐楼","请直行","74 D2 E5 D1 ",1});
        db.execSQL(sql1,new Object[]{30,29,28,"音乐楼","请直行","74 D2 E5 D1 ",1});

        db.execSQL(sql1,new Object[]{29,30,31,"科技楼西面","请右拐","B4 D2 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{31,30,29,"科技楼西面","请左拐","B4 D2 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{29,30,54,"科技楼西面","请直行","B4 D2 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{54,30,29,"科技楼西面","请直行","B4 D2 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{54,30,31,"科技楼西面","请左拐","B4 D2 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{31,30,54,"科技楼西面","请右拐","B4 D2 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{30,31,32,"电子楼南面","请直行","F4 D2 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{32,31,30,"电子楼南面","请直行","F4 D2 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{31,32,33,"电子楼南面","请直行","34 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{33,32,31,"电子楼南面","请直行","34 D3 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{32,33,34,"电子楼南面","请直行","84 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{34,33,32,"电子楼南面","请直行","84 D3 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{33,34,35,"电子楼南面","请右拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{35,34,33,"电子楼南面","请左拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{33,34,38,"电子楼南面","请直行","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{38,34,33,"电子楼南面","请直行","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{33,34,63,"电子楼南面","请左拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{63,34,33,"电子楼南面","请右拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{38,34,35,"电子楼南面","请左拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{35,34,38,"电子楼南面","请右拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{38,34,63,"电子楼南面","请右拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{63,34,38,"电子楼南面","请左拐","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{35,34,63,"电子楼南面","请直行","C4 D3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{63,34,35,"电子楼南面","请直行","C4 D3 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{34,35,36,"电子楼西面","请直行","04 D4 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{36,35,34,"电子楼西面","请直行","04 D4 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{35,36,37,"电子楼西面","请直行","F4 AA E3 D1 ",0});
        db.execSQL(sql1,new Object[]{37,36,35,"电子楼西面","请直行","F4 AA E3 D1 ",0});

        db.execSQL(sql1,new Object[]{36,37,10,"电子楼西面","请直行","E4 A2 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{10,37,36,"电子楼西面","请直行","E4 A2 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{37,38,39,"田家炳楼南面","请直行","24 A3 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{39,38,37,"田家炳楼南面","请直行","24 A3 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{38,39,40,"田家炳楼","请直行","94 7F E4 D1 ",1});
        db.execSQL(sql1,new Object[]{40,39,38,"田家炳楼","请直行","94 7F E4 D1 ",1});

        db.execSQL(sql1,new Object[]{39,40,41,"田家炳楼南面","请直行","D4 7F E4 D1 ",0});
        db.execSQL(sql1,new Object[]{41,40,39,"田家炳楼南面","请直行","D4 7F E4 D1 ",0});

        db.execSQL(sql1,new Object[]{40,41,42,"运动场北面","请右拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{42,41,40,"运动场北面","请左拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{40,41,44,"运动场北面","请直行","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{44,41,40,"运动场北面","请直行","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{40,41,81,"运动场北面","请左拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{81,41,40,"运动场北面","请右拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{44,41,42,"运动场北面","请左拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{42,41,44,"运动场北面","请右拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{44,41,81,"运动场北面","请右拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{81,41,44,"运动场北面","请左拐","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{81,41,42,"运动场北面","请直行","14 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{42,41,81,"运动场北面","请直行","14 80 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{41,42,43,"化工楼东面","请直行","54 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{43,42,41,"化工楼东面","请直行","54 80 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{42,43,17,"化工楼","请直行","94 80 E4 D1 ",1});
        db.execSQL(sql1,new Object[]{17,43,42,"化工楼","请直行","94 80 E4 D1 ",1});

        db.execSQL(sql1,new Object[]{43,44,45,"运动场北面","请直行","D4 80 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{45,44,43,"运动场北面","请直行","D4 80 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{44,45,46,"运动场北面","请直行","14 81 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{46,45,44,"运动场北面","请直行","14 81 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{45,46,47,"运动场北面","请直行","54 81 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{47,46,45,"运动场北面","请直行","54 81 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{46,47,48,"后山南面","请右拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{48,47,46,"后山南面","请左拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{46,47,50,"后山南面","请直行","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{50,47,46,"后山南面","请直行","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{46,47,90,"后山南面","请左拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{90,47,46,"后山南面","请右拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{50,47,48,"后山南面","请左拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{48,47,50,"后山南面","请右拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{50,47,90,"后山南面","请右拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{90,47,50,"后山南面","请左拐","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{90,47,48,"后山南面","请直行","C4 C8 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{48,47,90,"后山南面","请直行","C4 C8 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{47,48,49,"化工楼西面","请直行","04 C9 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{49,48,47,"化工楼西面","请直行","04 C9 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{48,49,21,"化工楼西面","请直行","44 C9 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{21,49,48,"化工楼西面","请直行","44 C9 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{47,50,51,"后山南面","请直行","E4 F2 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{51,50,47,"后山南面","请直行","E4 F2 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{50,51,52,"后山南面","请直行","74 7E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{52,51,50,"后山南面","请直行","74 7E E4 D1 ",0});

        db.execSQL(sql1,new Object[]{51,52,53,"后山南面","请直行","B4 7E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{53,52,51,"后山南面","请直行","B4 7E E4 D1 ",0});

        db.execSQL(sql1,new Object[]{52,53,52,"后山","请直行","F4 7E E4 D1 ",1});

        db.execSQL(sql1,new Object[]{30,54,55,"科技楼","请直行","34 7F E4 D1 ",1});
        db.execSQL(sql1,new Object[]{55,54,30,"科技楼","请直行","34 7F E4 D1 ",1});

        db.execSQL(sql1,new Object[]{54,55,56,"科技楼西面","请直行","94 5B E4 D1 ",0});
        db.execSQL(sql1,new Object[]{56,55,54,"科技楼西面","请直行","94 5B E4 D1 ",0});

        db.execSQL(sql1,new Object[]{55,56,57,"教工食堂","请直行","D4 5B E4 D1 ",1});
        db.execSQL(sql1,new Object[]{57,56,55,"教工食堂","请直行","D4 5B E4 D1 ",1});

        db.execSQL(sql1,new Object[]{56,57,58,"教工食堂西面","请右拐","14 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{58,57,56,"教工食堂西面","请左拐","14 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{56,57,64,"教工食堂西面","请直行","14 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{64,57,56,"教工食堂西面","请直行","14 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{58,57,64,"教工食堂西面","请右拐","14 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{64,57,58,"教工食堂西面","请左拐","14 5C E4 D1 ",0});

        db.execSQL(sql1,new Object[]{57,58,59,"人工湖南面","请直行","54 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{59,58,57,"人工湖南面","请直行","54 5C E4 D1 ",0});

        db.execSQL(sql1,new Object[]{58,59,60,"人工湖南面","请直行","24 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{60,59,58,"人工湖南面","请直行","24 E3 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{59,60,61,"人工湖南面","请直行","64 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{61,60,59,"人工湖南面","请直行","64 E3 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{60,61,62,"人工湖南面","请右拐","A4 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{62,61,60,"人工湖南面","请左拐","A4 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{60,61,72,"人工湖南面","请左拐","A4 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{72,61,60,"人工湖南面","请右拐","A4 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{72,61,62,"人工湖南面","请直行","A4 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{62,61,72,"人工湖南面","请直行","A4 E3 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{63,62,61,"人工湖西面","请直行","E4 E3 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{61,62,63,"人工湖西面","请直行","E4 E3 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{34,63,62,"人工湖","请直行","24 E4 E3 D1 ",1});
        db.execSQL(sql1,new Object[]{62,63,34,"人工湖","请直行","24 E4 E3 D1 ",1});

        db.execSQL(sql1,new Object[]{57,64,65,"学术交流中心西面","请直行","64 E4 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{65,64,57,"学术交流中心西面","请直行","64 E4 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{64,65,66,"学术交流中心西面","请直行","F4 5D E4 D1 ",0});
        db.execSQL(sql1,new Object[]{66,65,64,"学术交流中心西面","请直行","F4 5D E4 D1 ",0});

        db.execSQL(sql1,new Object[]{65,66,67,"学术交流中心南面","请右拐","34 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{67,66,65,"学术交流中心南面","请左拐","34 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{65,66,93,"学术交流中心南面","请左拐","34 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{93,66,65,"学术交流中心南面","请右拐","34 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{93,66,67,"学术交流中心南面","请直行","34 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{67,66,93,"学术交流中心南面","请直行","34 5E E4 D1 ",0});

        db.execSQL(sql1,new Object[]{68,67,66,"行政楼","请直行","74 5E E4 D1 ",1});
        db.execSQL(sql1,new Object[]{66,67,68,"行政楼","请直行","74 5E E4 D1 ",1});

        db.execSQL(sql1,new Object[]{69,68,67,"行政楼南面","请直行","B4 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{67,68,69,"行政楼南面","请直行","B4 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{95,68,67,"行政楼南面","请右拐","B4 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{67,68,95,"行政楼南面","请左拐","B4 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{95,68,69,"行政楼南面","请左拐","B4 5E E4 D1 ",0});
        db.execSQL(sql1,new Object[]{69,68,95,"行政楼南面","请右拐","B4 5E E4 D1 ",0});

        db.execSQL(sql1,new Object[]{68,69,70,"图书馆","请直行","F4 5E E4 D1 ",1});
        db.execSQL(sql1,new Object[]{70,69,68,"图书馆","请直行","F4 5E E4 D1 ",1});

        db.execSQL(sql1,new Object[]{69,70,71,"图书馆北面","请右拐","34 5F E4 D1 ",0});
        db.execSQL(sql1,new Object[]{71,70,69,"图书馆北面","请左拐","34 5F E4 D1 ",0});
        db.execSQL(sql1,new Object[]{69,70,73,"图书馆北面","请直行","34 5F E4 D1 ",0});
        db.execSQL(sql1,new Object[]{73,70,69,"图书馆北面","请直行","34 5F E4 D1 ",0});
        db.execSQL(sql1,new Object[]{73,70,71,"图书馆北面","请左拐","34 5F E4 D1 ",0});
        db.execSQL(sql1,new Object[]{71,70,73,"图书馆北面","请右拐","34 5F E4 D1 ",0});

        db.execSQL(sql1,new Object[]{70,71,72,"行政楼西面","请直行","74 5F E4 D1 ",0});
        db.execSQL(sql1,new Object[]{72,71,70,"行政楼西面","请直行","74 5F E4 D1 ",0});

        db.execSQL(sql1,new Object[]{71,72,61,"行政楼西面","请直行","E4 3B E4 D1 ",0});
        db.execSQL(sql1,new Object[]{61,72,71,"行政楼西面","请直行","E4 3B E4 D1 ",0});

        db.execSQL(sql1,new Object[]{72,73,74,"旭日楼南面","请直行","64 13 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{74,73,72,"旭日楼南面","请直行","64 13 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{73,74,75,"旭日楼","请直行","24 13 E6 D1 ",1});
        db.execSQL(sql1,new Object[]{75,74,73,"旭日楼","请直行","24 13 E6 D1 ",1});

        db.execSQL(sql1,new Object[]{74,75,76,"旭日楼南面","请直行","E4 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{76,75,74,"旭日楼南面","请直行","E4 12 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{75,76,77,"旭日楼南面","请右拐","A4 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{77,76,75,"旭日楼南面","请左拐","A4 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{75,76,82,"旭日楼南面","请直行","A4 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{82,76,75,"旭日楼南面","请直行","A4 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{82,76,77,"旭日楼南面","请左拐","A4 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{77,76,82,"旭日楼南面","请右拐","A4 12 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{76,77,78,"运动场东面","请直行","64 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{78,77,76,"运动场东面","请直行","64 12 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{77,78,79,"运动场东面","请直行","24 12 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{79,78,77,"运动场东面","请直行","24 12 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{78,79,80,"运动场东面","请直行","E4 11 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{80,79,78,"运动场东面","请直行","E4 11 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{79,80,81,"运动场东面","请直行","A4 11 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{81,80,79,"运动场东面","请直行","A4 11 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{41,81,80,"运动场","请直行","B4 5D E4 D1 ",1});
        db.execSQL(sql1,new Object[]{80,81,41,"运动场","请直行","B4 5D E4 D1 ",1});

        db.execSQL(sql1,new Object[]{76,82,83,"中苑食堂北面","请直行","74 5D E4 D1 ",0});
        db.execSQL(sql1,new Object[]{83,82,76,"中苑食堂北面","请直行","74 5D E4 D1 ",0});

        db.execSQL(sql1,new Object[]{82,83,84,"中苑食堂","请直行","34 5D E4 D1 ",1});
        db.execSQL(sql1,new Object[]{84,83,82,"中苑食堂","请直行","34 5D E4 D1 ",1});

        db.execSQL(sql1,new Object[]{83,84,85,"中苑食堂北面","请直行","F4 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{85,84,83,"中苑食堂北面","请直行","F4 5C E4 D1 ",0});

        db.execSQL(sql1,new Object[]{84,85,86,"中苑宿舍东面","请右拐","B4 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{86,85,84,"中苑宿舍东面","请左拐","B4 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{84,85,97,"中苑宿舍东面","请左拐","B4 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{97,85,84,"中苑宿舍东面","请右拐","B4 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{97,85,86,"中苑宿舍东面","请直行","B4 5C E4 D1 ",0});
        db.execSQL(sql1,new Object[]{86,85,97,"中苑宿舍东面","请直行","B4 5C E4 D1 ",0});

        db.execSQL(sql1,new Object[]{85,86,87,"中苑宿舍东面","请直行","44 10 E6 D1 ",0});
        db.execSQL(sql1,new Object[]{87,86,85,"中苑宿舍东面","请直行","44 10 E6 D1 ",0});

        db.execSQL(sql1,new Object[]{86,87,88,"中苑宿舍","请直行","04 10 E6 D1 ",1});
        db.execSQL(sql1,new Object[]{88,87,86,"中苑宿舍","请直行","04 10 E6 D1 ",1});

        db.execSQL(sql1,new Object[]{87,88,89,"中苑宿舍东面","请直行","84 F4 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{89,88,87,"中苑宿舍东面","请直行","84 F4 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{88,89,90,"中苑宿舍东面","请直行","44 F4 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{90,89,88,"中苑宿舍东面","请直行","44 F4 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{89,90,47,"中苑宿舍东面","请直行","04 F4 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{47,90,89,"中苑宿舍东面","请直行","04 F4 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{92,91,92,"学术交流中心南面","请直行","C4 F3 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{91,92,93,"学术交流中心","请直行","84 F3 E5 D1 ",1});
        db.execSQL(sql1,new Object[]{93,92,91,"学术交流中心","请直行","84 F3 E5 D1 ",1});

        db.execSQL(sql1,new Object[]{92,93,66,"学术交流中心南面","请直行","44 F3 E5 D1 ",0});
        db.execSQL(sql1,new Object[]{66,93,92,"学术交流中心南面","请直行","44 F3 E5 D1 ",0});

        db.execSQL(sql1,new Object[]{95,94,95,"跳水馆","请直行","04 F3 E5 D1 ",1});

        db.execSQL(sql1,new Object[]{94,95,68,"跳水馆西面","请直行","64 C9 E3 D1 ",0});
        db.execSQL(sql1,new Object[]{68,95,94,"跳水馆西面","请直行","64 C9 E3 D1 ",0});

        db.execSQL(sql1,new Object[]{97,96,97,"中苑宿舍东面","请直行","F4 81 E4 D1 ",0});

        db.execSQL(sql1,new Object[]{96,97,85,"中苑宿舍东面","请直行","B4 81 E4 D1 ",0});
        db.execSQL(sql1,new Object[]{85,97,96,"中苑宿舍东面","请直行","B4 81 E4 D1 ",0});


    }

    @Override
    public void onUpgrade(SQLiteDatabase db, int oldVersion, int newVersion) {
        Log.d(TAG,"升级数据库...");
    }
}
