using System;
using System.Collections;
using System.Collections.Generic;
using Unity.VisualScripting;
using UnityEditor;
using UnityEngine;
using Update = UnityEngine.PlayerLoop.Update;

public class raycheckscript : MonoBehaviour
{
    //单例
    private static raycheckscript instance;
    public static raycheckscript Instance => instance;
    private Outline outline;
    public GameObject player;
    private string panelname;
    public Transform lookpoint;
    private Camera cam;
    // public Transform campos;
    private Vector3 tempvector;
    private Quaternion temprotation;
    //临时记录玩家位置
    public Vector3 playerpos;
    private Collider collider;
    //是否正在观察模式
    public bool islook = false;
    //碰撞器是否进入了可互动物体
    void Start()
    {
        collider = GetComponent<Collider>();
        instance = this;
        cam = Camera.main;
        player = GameObject.FindGameObjectWithTag("Player");
    }

    
    // Update is called once per frame
    IEnumerator movecamera(Vector3 startpos , Vector3 targetpos , Quaternion startrot , Quaternion targetrot )
    {
        
        float timer = 0;
        
        while (true)
        {
            cam.transform.position = Vector3.Lerp(startpos, targetpos, 2 * timer);
            cam.transform.rotation = Quaternion.Slerp(startrot , targetrot , 2 * timer);
            
            
            
            timer += Time.deltaTime;
            //每帧执行
            yield return 1;
            
           
        }
    }
    IEnumerator showpanel(string panelname)
    {
        
        //主要负责 : 摄像头转移 面板延迟展现
        
        //此处处理转移摄像头
        Coroutine ie = StartCoroutine(movecamera(cam.transform.position , lookpoint.position , cam.transform.rotation , lookpoint.rotation));

        //此处展示面板
        yield return new WaitForSeconds(0.5f);
        switch (panelname)
        {
            
            case "FPGAPanel":
                UIManager.Instance.ShowPanel<FpgaPanel>();
                break;
        }
        //留点容错时间
        yield return new WaitForSeconds(0.1f);
        StopCoroutine(ie);
    }
    //给外界提供的开启协程的方法
    public void starthidepanel(string panelname)
    {
        //玩家位置微调
       
        StartCoroutine(hidepanel(panelname));
    }
    IEnumerator hidepanel(string panelname)
    {
        //解除鼠标锁定 
        Cursor.lockState = CursorLockMode.Locked;
        Cursor.visible = false;
        switch (panelname)
        {
            
            case "FPGAPanel":
                UIManager.Instance.HidePanel<FpgaPanel>();
                break;
        }
        Coroutine ie2 = StartCoroutine(movecamera(cam.transform.position , tempvector , cam.transform.rotation , temprotation));
        //等摄像机归位再移动
        yield return new WaitForSeconds(0.5f);
        UIManager.Instance.ShowPanel<MyPlayerPanel>();
        yield return new WaitForSeconds(0.1f);
        islook = false;
        StopCoroutine(ie2);
        
        //可以移动
        PlayerScript.Instace.moveable = true;
        PlayerScript.Instace.cameramover = true;
        collider.enabled = true;
    }
    void Update()
    {
        
       
        if (panelname == "FPGAPanel")
        {
            if (Input.GetKeyDown(KeyCode.E))
            {
                //微操
                Time.timeScale = 0;
                
                tempvector = cam.transform.position; 
                temprotation = cam.transform.rotation;
                
                Time.timeScale = 1;
                
                PlayerScript.Instace.moveable = false;
                PlayerScript.Instace.cameramover = false;
                //开始观察
                islook = true;
                collider.enabled = false;
               
                //记录当前状态
                
                //插值平滑过渡
                StartCoroutine(showpanel("FPGAPanel"));
                Cursor.lockState = CursorLockMode.None;
                Cursor.visible = true;
                
                UIManager.Instance.HidePanel<MyPlayerPanel>();
                panelname = null;
            }
        }
    }

    public void checkoutline(bool outlinebool)
    {
        if (outlinebool) outline.enabled = true;
        else outline.enabled = false;
    }
   

    private void OnTriggerEnter(Collider other)
    {
        
        if (other.tag == "Interactable")
        {
            outline = other.gameObject.GetComponent<Outline>();
            panelname = other.gameObject.name + "Panel";
            
            //获取此FPGA的LookPoint
            print( other.gameObject.name);
            lookpoint = other.gameObject.transform.GetChild(0);
            print("lookpoint:" + lookpoint.position);
            
            
            UIManager.Instance.GetPanel<MyPlayerPanel>().isShow2 = true;
        }
    }
    private void OnTriggerExit(Collider other)
    {
        if (other.tag == "Interactable")
        {
            panelname = null;
            UIManager.Instance.GetPanel<MyPlayerPanel>().isShow2 = false;
        }
    }

    
   
}
