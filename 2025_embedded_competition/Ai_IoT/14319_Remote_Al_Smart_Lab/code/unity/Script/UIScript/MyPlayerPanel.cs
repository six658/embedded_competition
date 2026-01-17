using System.Collections;
using System.Collections.Generic;
using System.Threading;
using TMPro;
using UnityEngine;
using UnityEngine.UI;

public class MyPlayerPanel : BasePanel
{
    public Image interact;
    //private float timer = 0;
    public bool isShow2 = false;
    private float alphaspeed2 = 10;
    private CanvasGroup interactcans;

    public TextMeshProUGUI Esc;
    public override void Init()
    {
        
    }
    protected override void Start()
    {
        base.Start();
        interactcans = interact.GetComponent<CanvasGroup>();
    }
   
    protected override void Update()
    {
        base.Update();
        if (isShow2 && interactcans.alpha != 1)
        {
            raycheckscript.Instance.checkoutline(true);
            interactcans.alpha += alphaspeed2 * Time.deltaTime;
            if (interactcans.alpha >= 1)
            {
                interactcans.alpha = 1;
                
            }
        }
        else if (!isShow2 && interactcans.alpha != 0)
        {
            raycheckscript.Instance.checkoutline(false);

            interactcans.alpha -= alphaspeed2 * Time.deltaTime;
            if (interactcans.alpha <= 0)
            {
                interactcans.alpha = 0;

            }
        }


    }

}
