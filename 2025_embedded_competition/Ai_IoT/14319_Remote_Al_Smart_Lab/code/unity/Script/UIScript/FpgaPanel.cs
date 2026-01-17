using UnityEngine;
using UnityEngine.UI;
using System.Runtime.InteropServices;
public class FpgaPanel : BasePanel
{
    // Start is called before the first frame update
    public Button lookfpga;
    public Button upfile;
    public Button exit;
    public Button submit;
    private GameObject player;
    private Camera camera;
    public Text filename;

    
    [DllImport("__Internal")]
    private static extern void HelloWeb();
    [DllImport("__Internal")]
    private static extern void Submitfile();

    public override void Init()
    {
        player = GameObject.FindGameObjectWithTag("Player");
        camera = Camera.main;
        
        upfile.onClick.AddListener(()=>
        {
            HelloWeb();
            
        });
        exit.onClick.AddListener(() =>
        {
            raycheckscript.Instance.starthidepanel("FPGAPanel");
        });
        submit.onClick.AddListener(() =>
        {
            Submitfile();
        });
    }

    public void ChangeFileName(string file_name)
    {
        filename.text = file_name;
    }
    
    
}
