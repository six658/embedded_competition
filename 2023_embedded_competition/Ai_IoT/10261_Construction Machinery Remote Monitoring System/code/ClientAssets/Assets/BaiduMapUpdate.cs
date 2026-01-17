using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using System.IO;
using UnityEngine.UI;

public class BaiduMapUpdate : MonoBehaviour
{
    public GameObject CarPrefab;
    private GameObject Car;
    [Header("Baidu Map API Access Key")]
    public string accessKey = "ekLREVik3Nm1Rr2uhEs0vLhHPGlNfVrb";

    [Header("Baidu Map API Parameters")]
    public string centerLocation = "116.381192,39.882582"; // 中心点位置
    public int zoomLevel = 15; // 地图缩放等级，1-19
    public string markerLocation = "116.381192,39.882582"; // 标注点位置
    public int width = 400; // 地图宽度，范围为1-1024
    public int height = 300; // 地图高度，范围为1-1024

    [Header("Local File Path")]
    public string outputPath = "map.png"; // 图片保存路径

    private Button button; // 存储按钮组件引用


    void Update()
    {
        float scrollWheel = Input.GetAxis("Mouse ScrollWheel"); // 获取鼠标滚轮输入

        if (scrollWheel < 0)
        {
            // 如果鼠标滚轮向下，对计数器减1
            if(zoomLevel>2)
                zoomLevel--;
            StartCoroutine(LoadMapImage());
        }
        if (scrollWheel > 0)
        {
            // 如果鼠标滚轮向下，对计数器减1
            if (zoomLevel < 19)
                zoomLevel++;
            StartCoroutine(LoadMapImage());
        }

    }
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
            //Debug.Log("Map image saved to " + outputPath);
        }
        else
        {
            Debug.LogError("Failed to load map image: " + www.error);
        }
        Image mapImage = GameObject.Find("map").GetComponent<Image>();

        if (mapImage != null)
        {
            // 从本地文件中读取图片
            Texture2D mapTexture = LoadTextureFromFile();

            // 将图片设置为精灵
            Sprite mapSprite = Sprite.Create(mapTexture, new Rect(0, 0, mapTexture.width, mapTexture.height), Vector2.zero);
            mapImage.sprite = mapSprite;

            //Debug.Log("Map image set as sprite");
        }

    }
    Texture2D LoadTextureFromFile()
    {
        // 读取本地文件
        byte[] fileData = System.IO.File.ReadAllBytes(outputPath);

        // 创建新的Texture2D并从文件数据中加载它
        Texture2D texture = new Texture2D(2, 2);
        texture.LoadImage(fileData);

        return texture;
    }
}