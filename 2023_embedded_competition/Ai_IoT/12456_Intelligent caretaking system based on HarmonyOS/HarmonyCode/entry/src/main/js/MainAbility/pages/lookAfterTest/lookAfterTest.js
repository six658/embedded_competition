import router from '@ohos.router';
export default {
    data: {
        importance:[
            {name:"人体行为识别",isCheck:false},
            {name:"人体健康检测",isCheck:false},
            {name:"实时状态跟踪",isCheck:false},
            {name:"危险信息预警",isCheck:false}
        ],
        reimportance:[
            {name:"人体行为识别",isCheck:false},
            {name:"人体健康检测",isCheck:false},
            {name:"实时状态跟踪",isCheck:false},
            {name:"危险信息预警",isCheck:false}
        ],
        suggest:"",
        result:""

    },

    onInit() {

    }
    ,
    setImportance(val,e){
        this.importance[val].isCheck=e.checked
        if(this.importance[val].isCheck){
            for(var index=0;index<this.importance.length;index++){
                if(index!=val){
                    this.importance[index].isCheck=false;
                }
            }
        }
    },
    setRe(val,e){
        this.reimportance[val].isCheck=e.checked
    },
    onChangetxt(e)
    {
        this.suggest=e.value
    },
    onSubmit(){
        var q1="您在家庭智能看护系统中最注重："
        for(var index=0;index<this.importance.length;index++)
        {
            if(this.importance[index].isCheck){
                q1=q1+" "+this.importance[index].name
            }
        }
        var q2="您建议我们优化的模块是："
        for(var index=0;index<this.reimportance.length;index++)
        {
            if(this.reimportance[index].isCheck){
                q2=q2+" "+this.importance[index].name
            }
        }
        q2=q2+"\n"+this.suggest
        this.result=q1+"\n"+q2
        router.push({
            url:"pages/result/result",
            params:{
                "result":this.result,
            }
        })

    },
}
