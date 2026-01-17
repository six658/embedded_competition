using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using System.IO;
using UnityEngine.UI;

public class click : MonoBehaviour
{
    public GameObject menuPrefab;
    public GameObject signinPrefab;
    private GameObject signin;
    public GameObject chatPrefab;
    private GameObject menu;
    private GameObject chatObject;
    public GameObject carListPrefab;
    private GameObject carList;
    public GameObject CarPrefab;
    private GameObject Car;
    public GameObject dakafab;
    private GameObject daka;


    // Start is called before the first frame update
    void Start()
    {
        
    }

    // Update is called once per frame
    void Update()
    {
        
    }
    //弹出工程车列表
    public void CarListOpen()
    {
        if (carList == null)
        {
            if(signin!=null)
            {
                Destroy(signin);
            }
            carList = Instantiate(carListPrefab);
            carList.transform.SetParent(GameObject.Find("background").transform);
            carList.transform.localPosition = new Vector3(-290, 0, 0);

        }
        else
        {
            Destroy(carList);
        }

    }
    //关闭工程车列表
    public void CarListOut()
    {
       Destroy(carList);
    }

    //弹出聊天界面
    public void chat()
    {
        if (chatObject == null)
        {
            chatObject = Instantiate(chatPrefab);
            chatObject.transform.SetParent(GameObject.Find("map").transform);
            chatObject.transform.localPosition = new Vector3(286, 0, 0);
        }
        else
        {
            Destroy(chatObject);
        }
        GameObject menuObject = GameObject.Find("menu(Clone)");

        if (menuObject != null)
        {
            Destroy(menuObject);
        }
    }
    //关闭聊天界面
    public void outchat()
    {
        Destroy(chatObject);
    }
    //弹出注册菜单
    public void signinOpen()
    {
        if (signin == null)
        {
            Destroy(carList);
            signin = Instantiate(signinPrefab);
            signin.transform.SetParent(GameObject.Find("background").transform);
            signin.transform.localPosition = new Vector3(-290, 0, 0);
        }

    }
    //关闭注册菜单
    public void signinout()
    {
        Destroy(signin);

    }
    //弹出打卡记录
    public void dakaOpen()
    {
        if (daka == null)
        {
            daka = Instantiate(dakafab);
            daka.transform.SetParent(GameObject.Find("background").transform);
            daka.transform.localPosition = new Vector3(286, 0, 0);
        }
        else
        {
            Destroy(daka);
        }
        GameObject menuObject = GameObject.Find("menu(Clone)");

        if (menuObject != null)
        {
            Destroy(menuObject);
        }

    }
    //关闭打卡记录
    public void dakaout()
    {
        Destroy(daka);

    }
    //发送指令
    public void sendchat()
    {
        
    }
    //语音对讲
    public void saycaht()
    {
        
    }
}
