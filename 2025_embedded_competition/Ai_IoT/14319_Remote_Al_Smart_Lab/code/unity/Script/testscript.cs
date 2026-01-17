using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using System.Runtime.InteropServices;

public class testscript : MonoBehaviour
{
    [DllImport("__Internal")]
    private static extern void HelloWeb();
    private void Start()
    {
        HelloWeb();
    }
}
