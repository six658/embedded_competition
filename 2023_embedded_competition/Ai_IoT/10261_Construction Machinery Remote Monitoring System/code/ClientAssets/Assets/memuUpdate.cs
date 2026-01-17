using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Networking;
using System;
using UnityEngine.UI;

public class memuUpdate : MonoBehaviour
{
    public GameObject CarPrefab;

    public string CarresponseText;
    [Header("属性")]
    public string car_type;
    public string car_ID;
    public string car_active;
    public string car_driver;
    public string car_position;
    public string car_markerLocation;
    private Button button; // 存储按钮组件引用


    void Start()
    {
        // 获取与此脚本关联的按钮组件
        button = GetComponent<Button>();

        // 添加按钮点击事件回调函数
        button.onClick.AddListener(OnClick);
    }

    void OnClick()
    {
        // 启动协程
        StartCoroutine(GetRequest("http://121.36.195.184:9596/b"));
    }

    IEnumerator GetRequest(string url)
    {
        using (UnityWebRequest request = UnityWebRequest.Get(url))
        {
            yield return request.SendWebRequest();

            if (request.result == UnityWebRequest.Result.ConnectionError || request.result == UnityWebRequest.Result.ProtocolError)
            {
                Debug.LogError("Networking error: " + request.error);
            }
            else
            {
                //从请求响应中获取字符串
                CarresponseText = request.downloadHandler.text;
                //按";"将字符串分成不同车的信息
                string[] allCar = CarresponseText.Split(';');                
                for(int i=0; i< allCar.Length; i++)
                {
                    //按不同车的信息生成不同车在菜单中的可视化
                    string[] CarMessage = allCar[i].Split('!');
                    car_type = CarMessage[0];
                    car_ID = CarMessage[1];
                    car_active = CarMessage[2];
                    car_driver = CarMessage[3];
                    car_position = CarMessage[4];
                    car_markerLocation = CarMessage[5];
                    if (GameObject.Find("CarList(Clone)")!=null)
                    {
                        GameObject Car = Instantiate(CarPrefab);
                        Car.transform.SetParent(GameObject.Find("CarList(Clone)").transform);
                        Car.transform.localPosition = new Vector3(-150 + 150 * (i % 3), 200-150*(i/3), 0);
                        Car.name = car_ID;
                        Car.GetComponent<BaiduMap>().centerLocation = car_position;
                        Car.GetComponent<BaiduMap>().car_type = car_type;
                        Car.GetComponent<BaiduMap>().car_active = car_active;
                        Car.GetComponent<BaiduMap>().car_driver = car_driver;
                        Car.GetComponent<BaiduMap>().car_ID = car_ID;
                        Car.GetComponent<BaiduMap>().markerLocation = car_markerLocation;
                    }

                }
            }
        }
    }
}
