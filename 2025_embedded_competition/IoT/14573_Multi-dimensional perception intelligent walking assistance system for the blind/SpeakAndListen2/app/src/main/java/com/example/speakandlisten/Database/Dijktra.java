package com.example.speakandlisten.Database;

import android.util.Log;

import java.util.Vector;

class Dis {
//    Vector temp;
    String path;
    int value;
    boolean visit;
    Dis() {
    visit = false;
    value = 0;
    path = "";
    }
};

public class Dijktra {
    private static final String TAG = "Dao";
    private int vexnum;   //图的顶点个数


//        int edge;     //图的边数
    private int[][] arc;   //邻接矩阵
    private Dis[] dis;   //记录各个顶点最短路径的信息

    public Dijktra(){

    }

    public Dijktra(int vexnum){
        this.vexnum = vexnum;
//        this.edge = edge;
        arc = new int[vexnum][vexnum];
        dis = new Dis[vexnum];
        for(int i = 0;i < vexnum;i++){
            for(int j = 0;j < vexnum;j++){
                arc[i][j] = 2147483647;
            }
        }
    }

    void createGraph(int start,int end) {
        arc[start-1][end-1] = 1;
        arc[end-1][start-1] = 1;
    }

    //求最短路径
    void get_Dijktra(int begin){
        int i;
        for (i = 0; i < this.vexnum; i++) {
            dis[i] = new Dis();
            //设置当前的路径

            dis[i].path = "" + begin + "-" + (i+1);
//            dis[i].temp = new Vector<Integer>();
//            dis[i].temp.addElement(new Integer(begin));
//            dis[i].temp.addElement(new Integer(i+1));

            dis[i].value = arc[begin - 1][i];
        }
        //设置起点的到起点的路径为0
        dis[begin - 1].value = 0;
        dis[begin - 1].visit = true;

        int count = 1;
        //计算剩余的顶点的最短路径（剩余this->vexnum-1个顶点）
        while (count != this.vexnum) {
            //temp用于保存当前dis数组中最小的那个下标
            //min记录的当前的最小值
            int temp = 0;
            int min = 2147483647;
            for (i = 0; i < this.vexnum; i++) {
                if (!dis[i].visit && dis[i].value < min) {
                    min = dis[i].value;
                    temp = i;
                }
            }
            //把temp对应的顶点加入到已经找到的最短路径的集合中
            dis[temp].visit = true;
            ++count;
            for (i = 0; i < this.vexnum; i++) {
                //注意这里的条件arc[temp][i]!=INT_MAX必须加，不然会出现溢出，从而造成程序异常
                if (!dis[i].visit && arc[temp][i] != 2147483647 && (dis[temp].value + arc[temp][i]) < dis[i].value) {
                    //如果新得到的边可以影响其他为访问的顶点，那就就更新它的最短路径和长度
                    dis[i].value = dis[temp].value + arc[temp][i];
                    dis[i].path = dis[temp].path + "-" + (i + 1);
//                    dis[i].temp = dis[temp].temp;
//                    dis[i].temp.addElement(new Integer(i+1));
                }
            }
        }
    }

    Vector<Integer> print_path(int end){//路径规划，返回数组
        Vector<Integer> v = new Vector<Integer>();
        String str;
//        str = "v" + begin;
//        Log.d(TAG,"以" + str +"为起点的图的最短路径为：");
//        Log.d(TAG,dis[end-1].path + "=" + dis[end-1].value);
        str = "";
        for(int j = 0;j < dis[end-1].path.length();j++){
            Log.d(TAG,dis[end-1].path);
            if(dis[end-1].path.charAt(j) != '-'){
                str += dis[end-1].path.charAt(j);
            }else{
                v.addElement(Integer.parseInt(str));
                Log.d(TAG,str);
                str = "";
            }
        }
//        Log.d(TAG,str);
        v.addElement(Integer.parseInt(str));
        for(int j = 0;j < v.size();j++){
            Log.d(TAG,v.toString());
        }
        return v;
    }

}
