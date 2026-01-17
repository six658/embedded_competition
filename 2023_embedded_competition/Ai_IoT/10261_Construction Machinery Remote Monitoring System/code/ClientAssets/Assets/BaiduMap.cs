using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using System.IO;
using UnityEngine.UI;

public class BaiduMap : MonoBehaviour
{
    public GameObject menuPrefab;
    private GameObject menu;
    public GameObject CarPrefab;
    private GameObject Car;
    public Sprite nopeopleSprite;
    [Header("Baidu Map API Access Key")]
    public string accessKey = "ekLREVik3Nm1Rr2uhEs0vLhHPGlNfVrb";

    [Header("Baidu Map API Parameters")]

    public int zoomLevel = 15; // 地图缩放等级，1-19
    public string markerLocation = "116.381192,39.882582"; // 标注点位置
    public int width = 400; // 地图宽度，范围为1-1024
    public int height = 300; // 地图高度，范围为1-1024

    [Header("Local File Path")]
    public string outputPath = "map.png"; // 图片保存路径

    private Button button; // 存储按钮组件引用

    [Header("属性")]
    public string centerLocation; // 中心点位置
    public string car_type;
    public string car_ID;
    public string car_active;
    public string car_driver;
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
        StartCoroutine(LoadMapImage());
        //Debug.Log(centerLocation);
        GameObject.Find("map").GetComponent<BaiduMapUpdate>().centerLocation = centerLocation;
        GameObject.Find("map").GetComponent<BaiduMapUpdate>().markerLocation = markerLocation;
        if (menu == null)
        {
            GameObject menuObject = GameObject.Find("menu(Clone)");
            if (menuObject != null)
            {
                Destroy(menuObject);
            }
            menu = Instantiate(menuPrefab);
            StartCoroutine(LoadPeopleImage());
            menu.transform.SetParent(GameObject.Find("background").transform);
            menu.transform.localPosition = new Vector3(286, 0, 0);
            menu.transform.Find("tiltle").GetComponent<Text>().text = car_ID;
            menu.transform.Find("CardActive/CardActiveText").GetComponent<Text>().text = car_active;
            menu.transform.Find("CardDriver/CardDriverText").GetComponent<Text>().text = car_driver;
            menu.transform.Find("CardPosition/CardPositionText").GetComponent<Text>().text = centerLocation;
            menu.transform.Find("CarType/CarTypeText").GetComponent<Text>().text = car_type;

        }
        else
        {
            Destroy(menu);
        }
        
    }
    //请求地图图片
    IEnumerator LoadMapImage()
    {

        string baseURL = "http://api.map.baidu.com/staticimage"; // API基本地址

        //组合请求参数
        string url = string.Format("{0}?width={5}&height={6}&center={2}&zoom={3}&markers={4}", baseURL, accessKey, centerLocation, zoomLevel, markerLocation, width, height);
        //Debug.Log(url);
        //string url = "http://api.map.baidu.com/staticimage?width=400&height=300&center=116.381192,39.882582&zoom=11";

        // 请求图片
        WWW www = new WWW(url);
        yield return www;

        // 检查请求是否成功
        if (string.IsNullOrEmpty(www.error))
        {
            // 保存图片到本地
            File.WriteAllBytes(outputPath, www.bytes);
            
        }
        else
        {
            Debug.LogError("Failed to load map image: " + www.error);
        }
        Image mapImage = GameObject.Find("map").GetComponent<Image>();

        if (mapImage != null)
        {
            // 从本地文件中读取图片
            Texture2D mapTexture = LoadTextureFromFile(outputPath);

            // 将图片设置为精灵
            Sprite mapSprite = Sprite.Create(mapTexture, new Rect(0, 0, mapTexture.width, mapTexture.height), Vector2.zero);
            mapImage.sprite = mapSprite;

            //Debug.Log("Map image set as sprite");
        }

    }
    //请求打卡图片
    IEnumerator LoadPeopleImage()
    {
        
        Image peopleImage = menu.transform.Find("CardDriver/Image").GetComponent<Image>();
        string url = "http://121.36.195.184:9596/get_image?filename="+ car_driver;
        string PepolePath = "people.png";
        // 请求图片
        WWW www = new WWW(url);
        yield return www;

        // 检查请求是否成功
        if (string.IsNullOrEmpty(www.error))
        {
            // 保存图片到本地
            File.WriteAllBytes(PepolePath, www.bytes);
            // 从本地文件中读取图片
            Texture2D peopleTexture = LoadTextureFromFile(PepolePath);

            // 将图片设置为精灵
            Sprite peopleSprite = Sprite.Create(peopleTexture, new Rect(0, 0, peopleTexture.width, peopleTexture.height), Vector2.zero);
            peopleImage.sprite = peopleSprite;
        }
        else
        {
            peopleImage.sprite = nopeopleSprite;
            Debug.Log("Failed to load people image: " + www.error);
        }
        

    }
    Texture2D LoadTextureFromFile(string Path)
    {
        // 读取本地文件
        byte[] fileData = System.IO.File.ReadAllBytes(Path);

        // 创建新的Texture2D并从文件数据中加载它
        Texture2D texture = new Texture2D(2, 2);
        texture.LoadImage(fileData);

        return texture;
    }



}