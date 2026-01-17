import featureAbility from '@ohos.ability.featureAbility'
import data_storage from '@ohos.data.storage';
import data_rdb from '@ohos.data.rdb';

import router from '@ohos.router';
export default {
    data: {
        userName:"",
        action:"",
        msg:"",
        rdbStore:null
    },
    onInit() {
        this.createDB()
    },
    getUserName(e){
        this.userName=e.value
    },
    getAction(e)
    {
        this.action=e.value
    },
    /*创建数据库*/
    createDB(){
    var context=featureAbility.getContext()
        const StoreConfig={
            name:"test.db"
        }
     let promise=   data_rdb.getRdbStore(context,StoreConfig,1)
        promise.then((rdbStore)=>{
            this.rdbStore=rdbStore
            var sql='create table if not exists user(id integer primary key autoincrement,userName text,action text)'
            rdbStore.executeSql(sql)
            this.msg="创建数据库成功"
        }).catch((arr)=>{
            this.msg="创建数据库失败"
        })
    }

    ,
    writeData(){
        var valueBucket={
            userName:this.userName,
            action:this.action
        }
       let promise= this.rdbStore.insert("user",valueBucket)
        promise.then((number)=>{
            this.msg="插入数据成功"+number
        }).catch((err)=>{
            this.msg="插入数据失败"
        })
    },
    readData(){
        let predicates=new data_rdb.RdbPredicates("user")
       let promise= this.rdbStore.query(predicates,["id","userName","action"])
        promise.then((dataSet)=>{
            var msg=""
            while(dataSet.goToNextRow()){
                msg+=dataSet.getInt(0)+","
                msg+=dataSet.getString(1)+","
                msg+=dataSet.getString(2)+"\r\n"
            }
            this.msg=msg
        }).catch((err)=>{
        this.msg="读取数据失败"+err
        })
    },
    onTest(){
        router.replace(
            {
                url:"pages/webview/webview"
            }
        )
    },
    onLookAfter()
    {
        router.push({
            url:"pages/lookAfterTest/lookAfterTest"
        })
    },
    onRequestData(){
        router.push({
            url:"pages/requestdatapage/requestdatapage"
        })
    },
    onClickGupiao()
    {
        router.push({
            url:"pages/gupia/gupiao/gupiao"
        })
    },
    onClickVid()
    {
        router.push({
            url:"pages/vid/vid"
        })
    }
}
