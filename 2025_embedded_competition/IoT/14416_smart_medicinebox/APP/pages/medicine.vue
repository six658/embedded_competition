<template>
  <scroll-view scroll-y="true" class="scroll-container">
    <!-- 搜索栏 -->
    <view class="search-bar">
      <view class="search-input-container">
        <uni-icons type="search" size="24" color="#999" />
        <input 
          v-model="searchKeyword" 
          placeholder="搜索药品名称" 
          @input="onSearchInput"
          class="search-input"
        />
      </view>
      <button @click="clearSearch" class="clear-btn">
        清除
      </button>
    </view>
    
	 <!-- 新增：已保存药品模块 -->
	  <view class="saved-medicines-section" v-if="!searchKeyword">
	    <view class="section-header">
	      <uni-icons type="star-filled" size="20" color="#FFA726" />
	      <text class="section-title">已存药品</text>
	    </view>
	    <view class="saved-medicines-list">
	      <view 
	        v-for="(medicine, index) in savedMedicinesList" 
	        :key="'saved-'+index"
	        class="saved-medicine-item"
	        @click="openSavedMedicineDetail(medicine)"
	      >
	        <view class="medicine-info">
	          <text class="medicine-name">{{ medicine.name }}</text>
	          <view class="medicine-meta">
	            <text class="meta-item">{{ medicine.storageLocation }}</text>
	            <text class="meta-divider">|</text>
	            <text class="meta-item">剩余{{ medicine.quantity }}片</text>
	            <text class="meta-divider">|</text>
	            <text class="meta-item" :class="getExpiryStatus(medicine.expiryDate)">
	              有效期至{{ formatDate(medicine.expiryDate) }}
	            </text>
	          </view>
	        </view>
	        <uni-icons type="arrowright" size="20" color="#999" />
	      </view>
	      <view v-if="savedMedicinesList.length === 0" class="empty-saved">
	        <uni-icons type="box" size="60" color="#ccc" />
	        <text class="empty-text">暂无已存药品</text>
	      </view>
	    </view>
	  </view>
	
	  <!-- 原有药品列表修改为搜索结果列表 -->
	  <view class="search-results-section" v-if="searchKeyword">
	    <view class="section-header">
	      <uni-icons type="search" size="20" color="#007AFF" />
	      <text class="section-title">搜索结果</text>
	      <text class="result-count">（{{ filteredMedicines.length }}条）</text>
	    </view>
	    <!-- 原有medicine-list代码保持不变 -->
	  </view>
    <!-- 药品列表 -->
    <view class="medicine-list">
      <view 
        v-for="(medicine, index) in filteredMedicines" 
        :key="index" 
        class="medicine-item"
        @click="openMedicineModal(medicine)"
      >
        <view class="medicine-info">
          <text class="medicine-name">{{ medicine.name }}</text>
          <text class="medicine-desc">{{ medicine.description || '无描述' }}</text>
        </view>
        <uni-icons type="arrowright" size="24" color="#999" />
      </view>
    </view>
    
    <!-- 空状态 -->
    <view v-if="filteredMedicines.length === 0" class="empty-state">
      <uni-icons type="search" size="80" color="#cccccc" />
      <text class="empty-text">未找到匹配的药品</text>
    </view>
    
    <!-- 药品详情和储存表单模态框 -->
    <view class="modal-mask" v-if="showMedicineModal" @click="closeModal">
      <view class="modal-container" @click.stop>
        <view class="modal-header">
          <button @click="closeModal" class="close-modal-btn">
            <uni-icons type="close" size="32" color="#666" />
          </button>
          <text class="modal-title">{{ selectedMedicine.name }}</text>
        </view>
        
        <view class="modal-content">
          <view class="detail-info">
            <text class="detail-desc">{{ selectedMedicine.description || '无描述信息' }}</text>
            <view class="info-row">
              <text class="info-label">规格:</text>
              <text class="info-value">{{ selectedMedicine.specification || '未知' }}</text>
            </view>
            <view class="info-row">
              <text class="info-label">用途:</text>
              <text class="info-value">{{ selectedMedicine.usage || '未知' }}</text>
            </view>
          </view>
          
          <view class="storage-form">
            <text class="form-title">储存信息</text>
            
            <view class="form-item">
              <label>保质期</label>
              <picker 
                mode="date" 
                :value="expiryDate" 
                @change="onExpiryDateChange"
                class="date-picker"
              >
                <view class="picker-input">
                  {{ expiryDate || '选择日期' }}
                  <uni-icons type="arrowdown" size="16" color="#999" />
                </view>
              </picker>
            </view>
            
            <view class="form-item">
              <label>储存位置</label>
              <input 
                v-model="storageLocation" 
                placeholder="例如：主卧药箱" 
                class="input-field"
              />
            </view>
            
            <!-- 新增的药品数量输入项 -->
            <view class="form-item">
              <label>药品数量</label>
              <view class="flex items-center flex-1">
                <input 
                  v-model.number="medicineQuantity" 
                  type="digit" 
                  placeholder="请输入数量" 
                  class="input-field w-full"
                  style="margin-right: 10rpx;"
                />
                <text class="text-gray-500">粒</text>
              </view>
            </view>
            
            <button 
              @click="saveMedicineStorage" 
              class="save-btn"
              :disabled="!expiryDate || !storageLocation || !medicineQuantity"
            >
              保存药品
            </button>
          </view>
        </view>
      </view>
    </view>
    
    <!-- 新增：保存成功提示组件 -->
    <view 
      class="success-toast" 
      :class="{ 'show': saveSuccess }"
      :style="{ top: toastPosition + 'px' }"
    >
      <view class="toast-content">
        <uni-icons type="checkmarkcircle" size="40" color="#fff" class="toast-icon" />
        <text class="toast-message">药品保存成功</text>
      </view>
    </view>
  </scroll-view>
</template>

<script>
import medicineData from '@/utils/medicinedata.js'; 

export default {
	onShow() {
	    this.loadSavedMedicines(); // 每次进入页面都刷新已存药品列表
	   
	  },
  data() {
    return {
      medicineDatabase:  [
         { id: 1, name: "布洛芬缓释胶囊", specification: "0.3g*20粒", description: "用于缓解轻至中度疼痛如头痛、关节痛，及普通感冒或流行性感冒引起的发热", usage: "口服，成人一次1粒，一日2次" },
         { id: 2, name: "对乙酰氨基酚片", specification: "0.5g*12片", description: "用于普通感冒或流行性感冒引起的发热，也用于缓解轻至中度疼痛", usage: "口服，成人一次1片，若持续发热或疼痛，可间隔4-6小时重复用药一次，24小时内不超过4次" },
         { id: 3, name: "复方氨酚烷胺片", specification: "12片", description: "用于缓解普通感冒及流行性感冒引起的发热、头痛、四肢酸痛、打喷嚏、流鼻涕等症状", usage: "口服，成人一次1片，一日2次" },
         { id: 4, name: "奥美拉唑肠溶胶囊", specification: "20mg*14粒", description: "用于胃溃疡、十二指肠溃疡、反流性食管炎", usage: "口服，不可咀嚼，一次20mg，一日1-2次" },
         { id: 5, name: "多潘立酮片", specification: "10mg*30片", description: "用于消化不良、腹胀、嗳气、恶心、呕吐", usage: "口服，成人一次1片，一日3次，餐前15-30分钟服用" },
         { id: 6, name: "蒙脱石散", specification: "3g*10袋", description: "用于成人及儿童急、慢性腹泻", usage: "口服，成人一次1袋，一日3次；1岁以下儿童一日1袋，分3次服" },
         { id: 7, name: "氯雷他定片", specification: "10mg*6片", description: "用于缓解过敏性鼻炎有关的症状及慢性荨麻疹、瘙痒性皮肤病", usage: "口服，成人及12岁以上儿童一次1片，一日1次" },
         { id: 8, name: "盐酸左西替利嗪片", specification: "5mg*12片", description: "用于治疗过敏性鼻炎、荨麻疹", usage: "口服，成人及6岁以上儿童一次1片，一日1次" },
         { id: 9, name: "氢溴酸右美沙芬片", specification: "15mg*24片", description: "用于干咳（包括上呼吸道感染、支气管炎引起的咳嗽）", usage: "口服，成人一次1-2片，一日3-4次" },
         { id: 10, name: "盐酸氨溴索口服溶液", specification: "100ml:0.6g", description: "用于痰液粘稠不易咳出者", usage: "口服，成人一次10ml，一日2次" },
       
         // 二、高频率用药（心脑血管、糖尿病、外用药）
         { id: 11, name: "硝苯地平缓释片", specification: "10mg*30片", description: "用于高血压、冠心病的治疗", usage: "口服，一次10-20mg，一日2次" },
         { id: 12, name: "阿司匹林肠溶片", specification: "100mg*30片", description: "用于预防心肌梗死复发、中风的二级预防", usage: "口服，一日75-100mg，饭前用温水送服" },
         { id: 13, name: "二甲双胍片", specification: "0.5g*20片", description: "用于2型糖尿病的治疗", usage: "口服，初始一次0.5g，一日2次" },
         { id: 14, name: "红霉素软膏", specification: "1%*10g", description: "用于脓疱疮等化脓性皮肤病、小面积烧伤", usage: "局部外用，取适量涂于患处，一日2次" },
         { id: 15, name: "莫匹罗星软膏", specification: "2%*5g", description: "用于革兰阳性球菌引起的皮肤感染", usage: "局部外用，取适量涂于患处，一日3次" },
         { id: 16, name: "碘伏消毒液", specification: "100ml", description: "用于皮肤、黏膜的消毒", usage: "外用，涂擦于患处" },
         { id: 17, name: "风油精", specification: "3ml", description: "用于蚊虫叮咬及伤风感冒引起的头痛、头晕", usage: "外用，涂擦于患处" },
         { id: 18, name: "清凉油", specification: "3g", description: "用于感冒头痛、中暑、晕车、蚊虫叮咬", usage: "外用，需要时涂于太阳穴或患处" },
         { id: 19, name: "藿香正气水", specification: "10ml*10支", description: "用于外感风寒、内伤湿滞或夏伤暑湿所致的感冒", usage: "口服，一次5-10ml，一日2次" },
         { id: 20, name: "开塞露", specification: "20ml/支", description: "用于便秘", usage: "将药液挤入直肠内，成人一次1支" },
       
         // 三、中频率用药（妇科、儿科、维生素、止咳化痰）
         { id: 21, name: "乌鸡白凤丸", specification: "6g*10袋", description: "用于气血两虚，身体瘦弱，腰膝酸软，月经不调", usage: "口服，一次6g，一日2次" },
         { id: 22, name: "妇科千金片", specification: "0.32g*12片*3板", description: "用于湿热瘀阻所致的带下病、腹痛", usage: "口服，一次6片，一日3次" },
         { id: 23, name: "小儿氨酚黄那敏颗粒", specification: "10袋", description: "用于儿童普通感冒及流行性感冒引起的发热、头痛", usage: "口服，1-3岁一次0.5-1袋，一日3次" },
         { id: 24, name: "布洛芬混悬液", specification: "100ml:2g", description: "用于儿童普通感冒或流行性感冒引起的发热", usage: "口服，1-3岁一次4ml，若持续疼痛或发热，可间隔4-6小时重复用药1次" },
         { id: 25, name: "维生素C片", specification: "0.1g*100片", description: "用于预防坏血病，也可用于各种急慢性传染疾病的辅助治疗", usage: "口服，成人一次1-2片，一日3次" },
         { id: 26, name: "葡萄糖酸钙口服液", specification: "10ml:1g*12支", description: "用于预防和治疗钙缺乏症", usage: "口服，成人一次1-2支，一日3次" },
         { id: 27, name: "川贝枇杷膏", specification: "150ml", description: "用于风热犯肺、痰热内阻所致的咳嗽痰黄", usage: "口服，一次10ml，一日3次" },
         { id: 28, name: "复方丹参片", specification: "0.32g*60片", description: "用于气滞血瘀所致的胸痹，症见胸闷、心前区刺痛", usage: "口服，一次3片，一日3次" },
         { id: 29, name: "银杏叶片", specification: "9.6mg*12片*2板", description: "用于瘀血阻络引起的胸痹、心痛", usage: "口服，一次2片，一日3次" },
         { id: 30, name: "沙丁胺醇气雾剂", specification: "14g:200揿", description: "用于预防和治疗支气管哮喘或喘息型支气管炎", usage: "喷雾吸入，有哮喘发作预兆或发作时使用" },
       
         // 四、低频率用药（专科疾病、罕见病、特殊剂型）
         { id: 31, name: "氧氟沙星滴耳液", specification: "5ml:15mg", description: "用于治疗敏感菌引起的中耳炎、外耳道炎", usage: "滴耳，成人一次6-10滴，一日2-3次" },
         { id: 32, name: "珍视明滴眼液", specification: "15ml", description: "用于缓解眼疲劳、减轻结膜充血症状", usage: "滴于眼睑内，一次1-2滴，一日3-5次" },
         { id: 33, name: "西瓜霜含片", specification: "2g*24片", description: "用于咽喉肿痛，声音嘶哑，口疮溃疡", usage: "含服，一次2片，每隔2小时1次，一日6次" },
         { id: 34, name: "氯己定含漱液", specification: "200ml:0.2g", description: "用于牙龈炎、冠周炎、口腔黏膜炎等引致的牙龈出血", usage: "含漱，一次10-15ml，一日2-3次" },
         { id: 35, name: "云南白药胶囊", specification: "0.25g*16粒", description: "用于跌打损伤，瘀血肿痛，吐血、咳血、便血", usage: "口服，一次1-2粒，一日4次" },
         { id: 36, name: "伤湿止痛膏", specification: "7cm*10cm*8片", description: "用于风湿性关节炎、肌肉疼痛，关节肿痛", usage: "外用，贴于患处" },
         { id: 37, name: "三金片", specification: "0.29g*54片", description: "用于下焦湿热所致的热淋、小便短赤", usage: "口服，一次3片，一日3-4次" },
         { id: 38, name: "碳酸氢钠片", specification: "0.5g*100片", description: "用于碱化尿液及酸血症，也可用于胃酸过多", usage: "口服，一次0.5-2g，一日3次" },
         { id: 39, name: "甲钴胺片", specification: "0.5mg*20片", description: "用于周围神经病", usage: "口服，通常成人一次1片，一日3次" },
         { id: 40, name: "谷维素片", specification: "10mg*100片", description: "用于神经官能症、经前期紧张综合征、更年期综合征的镇静助眠", usage: "口服，一次10-30mg，一日3次" },
       
         // 五、极低频率用药（罕见病、特殊用药、实验性药物）
         { id: 41, name: "硫唑嘌呤片", specification: "50mg*60片", description: "用于急慢性白血病、后天性溶血性贫血等", usage: "口服，每日1.5-4mg/kg，一日1次或分次口服" },
         { id: 42, name: "青霉胺片", specification: "0.125g*100片", description: "用于重金属中毒、肝豆状核变性", usage: "口服，成人一日1g，分4次服用" },
         { id: 43, name: "沙利度胺片", specification: "25mg*20片", description: "用于控制瘤型麻风反应症", usage: "口服，一次25-50mg，一日100-200mg" },
         { id: 44, name: "苯丁酸氮芥片", specification: "2mg*25片", description: "用于慢性淋巴细胞白血病、恶性淋巴瘤", usage: "口服，每日0.1-0.2mg/kg" },
         { id: 45, name: "别嘌醇片", specification: "0.1g*100片", description: "用于原发性和继发性高尿酸血症", usage: "口服，成人初始剂量一次50mg，一日1-2次" },
         { id: 46, name: "秋水仙碱片", specification: "0.5mg*20片", description: "用于治疗痛风性关节炎的急性发作", usage: "口服，急性期一次1mg，以后每2小时0.5mg" },
         { id: 47, name: "丙磺舒片", specification: "0.25g*100片", description: "用于高尿酸血症伴慢性痛风性关节炎及痛风石", usage: "口服，开始一次0.25g，一日2次" },
         { id: 48, name: "柳氮磺吡啶肠溶片", specification: "0.25g*60片", description: "用于溃疡性结肠炎、类风湿性关节炎", usage: "口服，成人初始剂量一日2-3g，分3-4次服用" },
         { id: 49, name: "氯喹片", specification: "0.25g*100片", description: "用于治疗对氯喹敏感的恶性疟、间日疟及三日疟", usage: "口服，成人控制疟疾发作，首剂1g，第2、3日各0.5g" },
         { id: 50, name: "伯氨喹片", specification: "13.2mg*100片", description: "主要用于根治间日疟和控制疟疾传播", usage: "口服，成人一次13.2mg，一日3次" },
       
         // 六、新增至200种（按频率续接）
         { id: 51, name: "阿苯达唑片", specification: "0.2g*10片", description: "用于蛔虫病、蛲虫病", usage: "口服，成人一次0.4g，一日1次" },
         { id: 52, name: "吡喹酮片", specification: "0.2g*100片", description: "用于血吸虫病、华支睾吸虫病、肺吸虫病", usage: "口服，治疗吸虫病，一次10mg/kg，一日3次" },
         { id: 53, name: "枸橼酸哌嗪糖浆", specification: "16%*100ml", description: "用于蛔虫和蛲虫感染", usage: "口服，驱蛔虫，一日3-3.5g，睡前一次服" },
         { id: 54, name: "盐酸左旋咪唑片", specification: "25mg*100片", description: "用于蛔虫、钩虫、蛲虫和粪类圆线虫病", usage: "口服，驱蛔虫，成人一次1.5-2.5mg/kg" },
         { id: 55, name: "喷托维林片", specification: "25mg*100片", description: "用于各种原因引起的干咳", usage: "口服，成人一次25mg，一日3-4次" },
         { id: 56, name: "可待因桔梗片", specification: "12片", description: "用于感冒及流行性感冒引起的急、慢性支气管炎", usage: "口服，成人一次2片，一日3次" },
         { id: 57, name: "羧甲司坦口服溶液", specification: "10ml:0.5g*10支", description: "用于慢性支气管炎、支气管哮喘等疾病引起的痰液粘稠", usage: "口服，成人一次0.5g，一日3次" },
         { id: 58, name: "乙酰半胱氨酸颗粒", specification: "0.1g*10袋", description: "用于慢性支气管炎等咳嗽有粘痰而不易咳出的患者", usage: "口服，成人一次0.2g，一日3次" },
         { id: 59, name: "氨茶碱缓释片", specification: "0.1g*24片", description: "适用于支气管哮喘、喘息型支气管炎", usage: "口服，成人一次0.1-0.2g，一日0.3-0.6g" },
         { id: 60, name: "色甘酸钠粉雾剂", specification: "0.7g", description: "用于预防支气管哮喘", usage: "喷雾吸入，一次20mg，一日4次" },
       
         // 七、新增至200种（专科用药续接）
         { id: 61, name: "布地奈德鼻喷雾剂", specification: "64μg*120喷", description: "用于季节性和常年性的过敏性鼻炎", usage: "鼻腔喷入，成人和6岁以上儿童每个鼻孔2喷，一日1次" },
         { id: 62, name: "糠酸莫米松鼻喷雾剂", specification: "50μg*60喷", description: "用于治疗成人、青少年和3至11岁儿童季节性或常年性鼻炎", usage: "鼻腔喷入，成人和青少年每个鼻孔2喷，一日1次" },
         { id: 63, name: "丙酸氟替卡松吸入气雾剂", specification: "125μg*60揿", description: "用于哮喘的预防性治疗", usage: "口腔吸入，成人和16岁以上青少年一次100-250μg，一日2次" },
         { id: 64, name: "沙丁胺醇雾化吸入溶液", specification: "20ml:0.1g", description: "用于治疗及预防支气管哮喘", usage: "雾化吸入，成人一次2.5-5mg，一日4次" },
         { id: 65, name: "异丙托溴铵气雾剂", specification: "20μg*200揿", description: "用于慢性阻塞性肺部疾病引起的支气管痉挛的维持治疗", usage: "吸入，一次40-80μg，一日3-4次" },
         { id: 66, name: "噻托溴铵粉雾剂", specification: "18μg*10粒", description: "用于慢性阻塞性肺疾病的维持治疗", usage: "吸入，一次18μg，一日1次" },
         { id: 67, name: "孟鲁司特钠咀嚼片", specification: "5mg*5片", description: "用于2-14岁儿童哮喘的预防和长期治疗", usage: "口服，2-5岁儿童一次4mg，一日1次，睡前服用" },
         { id: 68, name: "扎鲁司特片", specification: "20mg*14片", description: "用于哮喘的预防和长期治疗", usage: "口服，成人一次20mg，一日2次" },
         { id: 69, name: "茶碱缓释片", specification: "0.1g*24片", description: "用于支气管哮喘、喘息型支气管炎", usage: "口服，成人一次0.1-0.2g，一日0.3-0.6g" },
         { id: 70, name: "多索茶碱片", specification: "0.2g*12片", description: "用于支气管哮喘、喘息型慢性支气管炎", usage: "口服，成人一次0.2-0.4g，一日2次" },
       
         // 八、新增至200种（心脑血管续接）
         { id: 71, name: "硝酸甘油片", specification: "0.5mg*100片", description: "用于冠心病心绞痛的治疗及预防", usage: "成人一次用0.25-0.5mg舌下含服" },
         { id: 72, name: "单硝酸异山梨酯缓释片", specification: "40mg*24片", description: "用于冠心病的长期治疗、预防血管痉挛型和混合型心绞痛", usage: "口服，一次40-60mg，一日1次" },
         { id: 73, name: "美托洛尔缓释片", specification: "47.5mg*7片", description: "用于高血压、心绞痛、伴有左心室收缩功能异常的症状稳定的慢性心力衰竭", usage: "口服，一日1次，最好在早晨服用" },
         { id: 74, name: "比索洛尔片", specification: "5mg*10片", description: "用于高血压、冠心病（心绞痛）", usage: "口服，一日1次，起始剂量2.5mg" },
         { id: 75, name: "卡托普利片", specification: "12.5mg*100片", description: "用于高血压、心力衰竭", usage: "口服，成人一次12.5mg，一日2-3次" },
         { id: 76, name: "依那普利片", specification: "10mg*16片", description: "用于治疗高血压、心力衰竭", usage: "口服，开始剂量为一日5-10mg，分1-2次服" },
         { id: 77, name: "缬沙坦胶囊", specification: "80mg*7粒", description: "用于治疗轻、中度原发性高血压", usage: "口服，一次80mg，一日1次" },
         { id: 78, name: "氯沙坦钾片", specification: "50mg*7片", description: "用于治疗原发性高血压", usage: "口服，一次50mg，一日1次" },
         { id: 79, name: "硝苯地平控释片", specification: "30mg*7片", description: "用于高血压、冠心病的治疗", usage: "口服，一次30mg，一日1次" },
         { id: 80, name: "氨氯地平片", specification: "5mg*7片", description: "用于高血压、冠心病（慢性稳定型心绞痛）", usage: "口服，一次5mg，一日1次" },
       
         // 九、新增至200种（糖尿病续接）
         { id: 81, name: "格列美脲片", specification: "2mg*15片", description: "用于控制饮食、运动疗法及减轻体重均不能充分控制血糖的2型糖尿病", usage: "口服，初始剂量一次1mg，一日1次" },
         { id: 82, name: "格列齐特片", specification: "80mg*60片", description: "用于2型糖尿病", usage: "口服，开始用量40-80mg，一日1-2次" },
         { id: 83, name: "格列吡嗪片", specification: "5mg*30片", description: "用于经饮食控制及体育锻炼2-3个月疗效不满意的轻、中度2型糖尿病", usage: "口服，一般推荐剂量一日2.5-20mg，早餐前30分钟服用" },
         { id: 84, name: "瑞格列奈片", specification: "1mg*30片", description: "用于饮食控制、减轻体重及运动锻炼不能有效控制其高血糖的2型糖尿病患者", usage: "口服，一次0.5-4mg，一日3次" },
         { id: 85, name: "那格列奈片", specification: "60mg*12片", description: "用于2型糖尿病", usage: "口服，一次60-120mg，一日3次" },
         { id: 86, name: "阿卡波糖片", specification: "50mg*30片", description: "配合饮食控制治疗2型糖尿病", usage: "口服，一次50-100mg，一日3次" },
         { id: 87, name: "伏格列波糖片", specification: "0.2mg*30片", description: "用于改善糖尿病餐后高血糖", usage: "口服，成人一次0.2mg，一日3次" },
         { id: 88, name: "罗格列酮片", specification: "4mg*7片", description: "用于2型糖尿病", usage: "口服，一次4mg，一日1次" },
         { id: 89, name: "吡格列酮片", specification: "15mg*7片", description: "用于2型糖尿病", usage: "口服，一次15-30mg，一日1次" },
         { id: 90, name: "胰岛素注射液", specification: "10ml:400单位", description: "用于1型糖尿病、2型糖尿病有严重感染等情况", usage: "皮下注射，剂量根据血糖水平调整" },
       
         // 十、新增至200种（抗生素续接）
         { id: 91, name: "头孢克洛胶囊", specification: "0.25g*6粒", description: "用于敏感菌所致的呼吸系统、泌尿系统、耳鼻喉科及皮肤、软组织感染等", usage: "口服，成人一次0.25g，一日3次" },
         { id: 92, name: "头孢克肟片", specification: "0.1g*6片", description: "用于对头孢克肟敏感的链球菌属、肺炎球菌等引起的感染", usage: "口服，成人一次50-100mg，一日2次" },
         { id: 93, name: "阿奇霉素片", specification: "0.25g*6片", description: "用于化脓性链球菌引起的急性咽炎、急性扁桃体炎", usage: "口服，成人一次0.5g，一日1次" },
         { id: 94, name: "克拉霉素片", specification: "0.25g*6片", description: "用于对其敏感的致病菌引起的感染", usage: "口服，成人一次0.25g，一日2次" },
         { id: 95, name: "左氧氟沙星片", specification: "0.5g*7片", description: "用于敏感菌引起的呼吸系统、泌尿系统、生殖系统等感染", usage: "口服，成人一次0.5g，一日1次" },
         { id: 96, name: "氧氟沙星片", specification: "0.1g*24片", description: "用于敏感菌引起的泌尿生殖系统感染、呼吸道感染等", usage: "口服，成人一次0.2-0.3g，一日2次" },
         { id: 97, name: "诺氟沙星胶囊", specification: "0.1g*24粒", description: "用于敏感菌所致的尿路感染、淋病、前列腺炎等", usage: "口服，成人一次0.4g，一日2次" },
         { id: 98, name: "环丙沙星片", specification: "0.25g*10片", description: "用于敏感菌引起的泌尿生殖系统感染、呼吸道感染等", usage: "口服，成人一次0.25g，一日2次" },
         { id: 99, name: "克林霉素胶囊", specification: "0.15g*20粒", description: "用于由链球菌属、葡萄球菌属及厌氧菌等敏感菌株所致的感染", usage: "口服，成人一次0.15-0.3g，一日4次" },
         { id: 100, name: "甲硝唑栓", specification: "0.5g*10粒", description: "用于治疗阴道毛滴虫病", usage: "阴道给药，一次0.5g，每晚1次" },
       
         // 十一、新增至200种（妇科续接）
         { id: 101, name: "克霉唑栓", specification: "0.5g*1粒", description: "用于念珠菌性外阴阴道病", usage: "阴道给药，睡前1粒" },
         { id: 102, name: "制霉素阴道栓", specification: "10万单位*14粒", description: "用于念珠菌性外阴阴道病", usage: "阴道给药，一次1粒，一日1次" },
         { id: 103, name: "聚甲酚磺醛栓", specification: "90mg*6粒", description: "用于治疗宫颈糜烂、宫颈炎等", usage: "阴道给药，一次1粒，隔日1次" },
         { id: 104, name: "雌二醇贴片", specification: "4mg*4片", description: "用于治疗雌激素缺乏引起的潮热、盗汗等", usage: "外用，一周1-2片" },
         { id: 105, name: "黄体酮软胶囊", specification: "0.1g*30粒", description: "用于先兆流产和习惯性流产、经前期紧张综合征等", usage: "口服，一次0.1-0.2g，一日2-3次" },
         { id: 106, name: "米非司酮片", specification: "25mg*6片", description: "用于终止早期妊娠", usage: "口服，停经≤49天之健康早孕妇女，空腹或进食2小时后，口服25-50mg米非司酮片，一日2次" },
         { id: 107, name: "米索前列醇片", specification: "0.2mg*3片", description: "与米非司酮序贯合并使用，可用于终止停经49天内的早期妊娠", usage: "在服用米非司酮36-72小时后，单次空腹口服米索前列醇0.6mg" },
         { id: 108, name: "左炔诺孕酮片", specification: "0.75mg*2片", description: "用于女性紧急避孕", usage: "口服，在无防护性生活或避孕失败72小时内服用第1片，隔12小时后服第2片" },
         { id: 109, name: "去氧孕烯炔雌醇片", specification: "21片", description: "用于女性避孕", usage: "口服，从月经第1天开始服用，一日1片，连服21天" },
         { id: 110, name: "复方醋酸甲地孕酮片", specification: "21片", description: "用于女性避孕", usage: "口服，于每次月经第5天开始，一日1片，连服22天" },
       
         // 十二、新增至200种（儿科续接）
         { id: 111, name: "小儿肺热咳喘颗粒", specification: "3g*12袋", description: "用于感冒、支气管炎属痰热壅肺证者", usage: "开水冲服，3岁以下一次3g，一日3次" },
         { id: 112, name: "小儿豉翘清热颗粒", specification: "2g*6袋", description: "用于小儿风热感冒挟滞证", usage: "开水冲服，6个月-1岁一次1-2g，一日3次" },
         { id: 113, name: "蒙脱石散（儿童型）", specification: "3g*10袋", description: "用于儿童急、慢性腹泻", usage: "口服，1岁以下一日1袋，分3次服" },
         { id: 114, name: "口服补液盐散", specification: "13.95g*5袋", description: "用于治疗和预防急、慢性腹泻造成的脱水", usage: "临用前，将一袋溶于500ml温水中，随时口服" },
         { id: 115, name: "葡萄糖酸锌口服液", specification: "10ml*12支", description: "用于治疗缺锌引起的营养不良、厌食症等", usage: "口服，1-3岁一次10ml，一日2次" },
         { id: 116, name: "维生素AD滴剂", specification: "10ml", description: "用于预防和治疗维生素A及D的缺乏症", usage: "口服，将软囊滴嘴开口后，内容物滴入婴儿口中" },
         { id: 117, name: "碳酸钙D3颗粒", specification: "1.5g*10袋", description: "用于儿童、妊娠和哺乳期妇女、更年期妇女等的钙补充剂", usage: "口服，一次1袋，一日1-2次" },
         { id: 118, name: "小儿七星茶颗粒", specification: "7g*10袋", description: "用于小儿消化不良，不思饮食，二便不畅", usage: "开水冲服，一次3.5-7g，一日3次" },
         { id: 119, name: "健儿清解液", specification: "100ml", description: "用于咳嗽咽痛，食欲不振，脘腹胀满", usage: "口服，一次10-15ml，一日3次" },
         { id: 120, name: "婴儿健脾散", specification: "0.5g*10袋", description: "用于消化不良，乳食不进，腹胀，大便次数增多", usage: "口服，1岁以下一次0.5g，一日2次" },
       
         // 十三、新增至200种（五官科续接）
         { id: 121, name: "氧氟沙星滴眼液", specification: "5ml:15mg", description: "用于治疗眼睑炎、睑腺炎、泪囊炎等", usage: "滴于眼睑内，一次1-2滴，一日3-5次" },
         { id: 122, name: "氯霉素滴眼液", specification: "8ml:20mg", description: "用于治疗由大肠杆菌、流感嗜血杆菌等引起的眼部感染", usage: "滴于眼睑内，一次1-2滴，一日3-5次" },
         { id: 123, name: "阿昔洛韦滴眼液", specification: "8ml:8mg", description: "用于单纯疱疹病毒性角膜炎", usage: "滴于眼睑内，一次1-2滴，每2小时1次" },
         { id: 124, name: "玻璃酸钠滴眼液", specification: "5ml:5mg", description: "用于干眼症，缓解干眼症状", usage: "滴于眼睑内，一次1滴，一日5-6次" },
         { id: 125, name: "色甘酸钠滴眼液", specification: "8ml:0.16g", description: "用于预防春季过敏性结膜炎", usage: "滴于眼睑内，一次1-2滴，一日4次" },
         { id: 126, name: "妥布霉素地塞米松滴眼液", specification: "5ml", description: "用于对肾上腺皮质激素有反应的眼科炎性病变", usage: "滴于眼睑内，一次1-2滴，一日4-6次" },
         { id: 127, name: "盐酸萘甲唑啉滴鼻液", specification: "10ml:10mg", description: "用于过敏性及炎症性鼻充血、急慢性鼻炎", usage: "滴鼻，一次1-2滴，一日4-6次" },
         { id: 128, name: "布地奈德鼻喷雾剂", specification: "64μg*120喷", description: "用于季节性和常年性的过敏性鼻炎", usage: "鼻腔喷入，成人和6岁以上儿童每个鼻孔2喷，一日1次" },
         { id: 129, name: "通窍鼻炎颗粒", specification: "2g*12袋", description: "用于鼻渊，鼻塞，流涕，前额头痛", usage: "开水冲服，一次2g，一日3次" },
         { id: 130, name: "氯雷他定糖浆", specification: "60ml:60mg", description: "用于缓解过敏性鼻炎、慢性荨麻疹等", usage: "口服，成人及12岁以上儿童一次10ml，一日1次" },
       
         // 十四、新增至200种（骨科续接）
         { id: 131, name: "双氯芬酸二乙胺乳胶剂", specification: "20g", description: "用于缓解肌肉、软组织和关节的轻至中度疼痛", usage: "外用，按痛处面积大小，适量涂于患处，一日3-4次" },
         { id: 132, name: "云南白药膏", specification: "6.5cm*10cm*5片", description: "用于跌打损伤，瘀血肿痛，风湿疼痛", usage: "贴患处，一日1次" },
         { id: 133, name: "活血止痛胶囊", specification: "0.25g*24粒", description: "用于跌打损伤，瘀血肿痛", usage: "口服，一次4粒，一日3次" },
         { id: 134, name: "接骨七厘片", specification: "0.3g*60片", description: "用于跌打损伤，续筋接骨，血瘀疼痛", usage: "口服，一次5片，一日2次" },
         { id: 135, name: "骨肽片", specification: "0.3g*24片", description: "用于骨性关节炎，风湿、类风湿关节炎", usage: "口服，一次1-2片，一日3次" },
         { id: 136, name: "仙灵骨葆胶囊", specification: "0.5g*40粒", description: "用于骨质疏松和骨质疏松症，骨折，骨关节炎", usage: "口服，一次3粒，一日2次" },
         { id: 137, name: "布洛芬乳膏", specification: "20g:0.8g", description: "用于缓解局部软组织疼痛", usage: "外用，按照痛处大小，使用本品适量轻轻揉搓，一日3-4次" },
         { id: 138, name: "伤湿止痛膏", specification: "7cm*10cm*8片", description: "用于风湿性关节炎、肌肉疼痛，关节肿痛", usage: "外用，贴于患处" },
         { id: 139, name: "消痛贴膏", specification: "9cm*12cm*5贴", description: "用于急慢性扭挫伤、跌打瘀痛等", usage: "外用，直接贴于患处或穴位，每贴敷24小时" },
         { id: 140, name: "辣椒碱乳膏", specification: "10g:2.5mg", description: "用于缓解由关节炎、肌肉拉伤等引起的疼痛", usage: "外用，成人及2岁以上儿童取适量涂于疼痛部位，一日3-4次" },
       
         // 十五、新增至200种（皮肤科续接）
         { id: 141, name: "卤米松乳膏", specification: "15g:7.5mg", description: "用于对皮质类固醇治疗有效的非感染性炎症性皮肤病", usage: "外用，一日1-2次，涂于患处并轻轻揉搓" },
         { id: 142, name: "地奈德乳膏", specification: "15g:15mg", description: "用于对皮质类固醇治疗有效的各种皮肤病", usage: "外用，均匀涂搽于患处，一日2-4次" },
         { id: 143, name: "丁酸氢化可的松乳膏", specification: "10g:10mg", description: "用于过敏性皮炎、脂溢性皮炎等", usage: "外用，一日2次，涂于患处" },
         { id: 144, name: "曲咪新乳膏", specification: "10g", description: "用于湿疹、接触性皮炎、脂溢性皮炎等", usage: "外用，直接涂搽于洗净的患处，一日2-3次" },
         { id: 145, name: "联苯苄唑乳膏", specification: "15g:0.15g", description: "用于皮肤真菌病，如手癣、足癣、体癣等", usage: "外用，一日1次，涂患处并搓揉几分钟" },
         { id: 146, name: "硝酸咪康唑乳膏", specification: "20g:0.4g", description: "用于由皮真菌、酵母菌及其他真菌引起的皮肤感染", usage: "外用，涂搽于洗净的患处，一日2次" },
         { id: 147, name: "特比萘芬乳膏", specification: "10g:0.1g", description: "用于治疗手癣、足癣、体癣等", usage: "外用，一日2次，涂患处并轻揉片刻" },
         { id: 148, name: "维A酸乳膏", specification: "15g:15mg", description: "用于寻常痤疮、扁平苔疣等", usage: "外用，每晚1次，睡前将药轻轻涂于患处" },
        // 可继续添加更多药品...
        // { id: 27, name: "新药品名称", specification: "规格信息", description: "药品描述", usage: "用法用量" },
      ],
  // 新增保存药品列表
      savedMedicinesList: [],
      // 搜索和过滤相关
      searchKeyword: '',
      filteredMedicines: [],
      
      // 选中的药品和储存信息
      selectedMedicine: null,
      expiryDate: '',
      storageLocation: '',
      medicineQuantity: '', // 新增：药品数量
      
      // 模态框控制
      showMedicineModal: false,
      
      // 加载和保存状态
      isLoading: false,
      saveSuccess: false,
      
      // 新增：提示框位置和动画控制
      toastPosition: -100,
      toastTimer: null
    };
  },
  created() {
    // 初始化时加载所有药品
    this.filteredMedicines = [...this.medicineDatabase];
	this.loadSavedMedicines();
  },
  methods: {
    // 搜索相关方法
    onSearchInput() {
      if (!this.searchKeyword.trim()) {
        // 搜索词为空时显示全部
        this.filteredMedicines = [...this.medicineDatabase];
        return;
      }
      
      // 过滤药品列表
      const keyword = this.searchKeyword.trim().toLowerCase();
      this.filteredMedicines = this.medicineDatabase.filter(medicine => 
        medicine.name.toLowerCase().includes(keyword)
      );
    },
    
    clearSearch() {
      this.searchKeyword = '';
      this.filteredMedicines = [...this.medicineDatabase];
    },
    
    // 打开药品详情模态框
    openMedicineModal(medicine) {
      this.selectedMedicine = medicine;
      // 重置表单
      this.expiryDate = '';
      this.storageLocation = '';
      this.medicineQuantity = ''; // 新增：重置药品数量
      // 显示模态框
      this.showMedicineModal = true;
    },
    
    // 关闭模态框
    closeModal() {
      this.showMedicineModal = false;
    },
    
    // 日期选择
    onExpiryDateChange(e) {
      this.expiryDate = e.detail.value;
    },
    
    async saveMedicineStorage() {
      if (!this.expiryDate || !this.storageLocation || !this.medicineQuantity) {
        uni.showToast({ title: '请填写完整信息', icon: 'none' });
        return;
      }
      
      this.isLoading = true;
      
      try {
        // 模拟API调用保存数据
        await new Promise(resolve => setTimeout(resolve, 1500));
        
        // 创建要保存的药品对象（包含新增的数量信息）
         const savedMedicine = {
              ...this.selectedMedicine,
              expiryDate: this.expiryDate,
              storageLocation: this.storageLocation,
              quantity: this.medicineQuantity,
              savedAt: new Date().toISOString()
            };
        // 使用数据模块保存药品信息
        medicineData.addSavedMedicine(savedMedicine);
          this.loadSavedMedicines(); // 保存后刷新列表
        // 显示美化后的保存成功提示
        this.showSuccessToast();
        
        // 延迟后关闭模态框
        setTimeout(() => {
          this.closeModal();
        }, 2500);
      } catch (error) {
        uni.showToast({ title: '保存失败，请重试', icon: 'none' });
      } finally {
        this.isLoading = false;
      }
    },
    
    // 新增：显示成功提示的方法
    showSuccessToast() {
      // 清除之前的定时器
      if (this.toastTimer) {
        clearTimeout(this.toastTimer);
      }
      
      // 设置提示框初始位置（屏幕上方隐藏）
      this.toastPosition = -100;
      
      // 显示提示框
      this.saveSuccess = true;
      
      // 动画显示提示框
      setTimeout(() => {
        this.toastPosition = 100; // 移动到屏幕中央
      }, 10);
      
      // 设置自动隐藏
      this.toastTimer = setTimeout(() => {
        this.toastPosition = -100; // 移回屏幕上方
        setTimeout(() => {
          this.saveSuccess = false;
        }, 300); // 等待动画完成后隐藏
      }, 2000);
    },
	 // 新增方法：加载已保存药品
	    loadSavedMedicines() {
	      this.savedMedicinesList = medicineData.getSavedMedicines();
	    },
	    
		 

	    // 修改保存成功后的回调
	    async saveMedicineStorage() {
			const savedMedicine = {
		      ...this.selectedMedicine,
		      expiryDate: this.expiryDate,
		      storageLocation: this.storageLocation,
		      quantity: this.medicineQuantity,
		      savedAt: new Date().toISOString()
		    };
	      // ...原有保存逻辑
	      medicineData.addSavedMedicine(savedMedicine);
	      this.loadSavedMedicines(); // 保存后刷新列表
	      // ...后续逻辑
	    },
	    
	    // 新增方法：格式化日期
	    formatDate(dateStr) {
	      return dateStr.split('-').slice(1).join('-'); // 显示为 MM-DD 格式
	    },
	    
	    // 新增方法：有效期状态判断
	    getExpiryStatus(expiryDate) {
	      const today = new Date();
	      const expiry = new Date(expiryDate);
	      const diffDays = Math.ceil((expiry - today) / (1000 * 60 * 60 * 24));
	      
	      if (diffDays < 0) return 'expired';
	      if (diffDays <= 30) return 'expiring-soon';
	      return '';
	    },
	    
	    // 新增方法：打开已存药品详情
	    openSavedMedicineDetail(medicine) {
	      uni.navigateTo({
	        url: `/pages/medicineDetail/index?id=${medicine.id}`
	      });
	    }
  }
};
</script>

<style scoped>
.scroll-container {
  height: 100vh;
  background-color: #f8f8f8;
  padding: 20rpx;
}

/* 搜索栏样式 */
.search-bar {
  display: flex;
  align-items: center;
  padding: 10rpx 0;
  margin-bottom: 20rpx;
}

.search-input-container {
  flex: 1;
  display: flex;
  align-items: center;
  background-color: #ffffff;
  border-radius: 12rpx;
  padding: 0 20rpx;
  height: 88rpx;
}

.search-input {
  flex: 1;
  height: 80rpx;
  padding: 0 20rpx;
  font-size: 28rpx;
}

.clear-btn {
  width: 160rpx;
  height: 88rpx;
  line-height: 88rpx;
  text-align: center;
  background-color: #007aff;
  color: white;
  border-radius: 12rpx;
  margin-left: 20rpx;
  font-size: 28rpx;
}

/* 药品列表样式 */
.medicine-list {
  background-color: #ffffff;
  border-radius: 16rpx;
  margin-bottom: 30rpx;
  box-shadow: 0 2rpx 12rpx rgba(0, 0, 0, 0.05);
}

.medicine-item {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 30rpx;
  border-bottom: 1rpx solid #eee;
}

.medicine-info {
  flex: 1;
}

.medicine-name {
  font-size: 32rpx;
  color: #333;
  font-weight: 500;
  margin-bottom: 10rpx;
}

.medicine-desc {
  font-size: 24rpx;
  color: #666;
}

/* 空状态样式 */
.empty-state {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  height: 400rpx;
  padding: 40rpx;
}

.empty-text {
  margin-top: 20rpx;
  font-size: 28rpx;
  color: #999;
  text-align: center;
}

/* 模态框样式 */
.modal-mask {
  position: fixed;
  z-index: 9998;
  top: 0;
  left: 0;
  width: 100%;
  height: 100%;
  background-color: rgba(0, 0, 0, 0.5);
  display: flex;
  justify-content: center;
  align-items: center;
}

.modal-container {
  width: 90%;
  max-height: 80vh;
  overflow-y: auto;
  background-color: #fff;
  border-radius: 20rpx;
  box-shadow: 0 4rpx 20rpx rgba(0, 0, 0, 0.1);
  position: relative;
}

.modal-header {
  display: flex;
  align-items: center;
  padding: 30rpx;
  border-bottom: 1rpx solid #eee;
}

.close-modal-btn {
  padding: 10rpx;
  z-index: 10;
}

.modal-title {
  flex: 1;
  text-align: center;
  font-size: 36rpx;
  color: #333;
  font-weight: 500;
  margin-left: -40rpx; /* 抵消关闭按钮的宽度 */
}

.modal-content {
  padding: 30rpx;
}

.detail-desc {
  font-size: 28rpx;
  color: #666;
  margin-bottom: 20rpx;
}

.info-row {
  display: flex;
  align-items: center;
  margin-bottom: 15rpx;
}

.info-label {
  width: 120rpx;
  font-size: 26rpx;
  color: #999;
}

.info-value {
  font-size: 26rpx;
  color: #333;
}

/* 储存表单样式 */
.form-title {
  display: block;
  font-size: 32rpx;
  font-weight: 500;
  color: #333;
  margin: 30rpx 0 20rpx;
  padding-bottom: 20rpx;
  border-bottom: 1rpx solid #eee;
}

.form-item {
  display: flex;
  align-items: center;
  margin-bottom: 30rpx;
}

.form-item label {
  width: 140rpx;
  font-size: 28rpx;
  color: #333;
}

.input-field {
  flex: 1;
  height: 80rpx;
  padding: 0 20rpx;
  border: 1rpx solid #e5e5e5;
  border-radius: 8rpx;
  font-size: 28rpx;
}

.date-picker {
  flex: 1;
}

.picker-input {
  height: 80rpx;
  padding: 0 20rpx;
  border: 1rpx solid #e5e5e5;
  border-radius: 8rpx;
  display: flex;
  align-items: center;
  justify-content: space-between;
  color: #333;
  font-size: 28rpx;
}

.save-btn {
  height: 88rpx;
  line-height: 88rpx;
  font-size: 32rpx;
  border-radius: 12rpx;
  margin-top: 20rpx;
  background: #007aff;
  color: white;
}

.save-btn[disabled] {
  background: #cccccc;
  color: #666;
}

/* 新增：保存成功提示样式 */
.success-toast {
  position: fixed;
  left: 50%;
  transform: translateX(-50%);
  z-index: 9999;
  transition: all 0.3s ease-out;
  opacity: 0;
  pointer-events: none;
}

.success-toast.show {
  opacity: 1;
}

.toast-content {
  background-color: rgba(0, 122, 255, 0.95);
  color: white;
  padding: 20rpx 40rpx;
  border-radius: 12rpx;
  display: flex;
  align-items: center;
  box-shadow: 0 6rpx 20rpx rgba(0, 122, 255, 0.3);
}

.toast-icon {
  margin-right: 20rpx;
}

.toast-message {
  font-size: 32rpx;
}

/* 已保存药品模块样式 */
.saved-medicines-section {
  background: #fff;
  border-radius: 16rpx;
  margin-bottom: 24rpx;
  box-shadow: 0 4rpx 12rpx rgba(0,0,0,0.05);
  
  .section-header {
    display: flex;
    align-items: center;
    padding: 24rpx;
    border-bottom: 1rpx solid #f5f5f5;
  }
  
  .section-title {
    font-size: 32rpx;
    color: #333;
    margin-left: 12rpx;
    font-weight: 500;
  }
}

.saved-medicine-item {
  display: flex;
  align-items: center;
  padding: 24rpx;
  border-bottom: 1rpx solid #f5f5f5;
  
  &:last-child {
    border-bottom: none;
  }
  
  .medicine-meta {
    display: flex;
    align-items: center;
    margin-top: 12rpx;
    font-size: 24rpx;
    color: #666;
  }
  
  .meta-item {
    margin: 0 8rpx;
    
    &.expiring-soon {
      color: #E6A23C;
    }
    
    &.expired {
      color: #F56C6C;
    }
  }
  
  .meta-divider {
    color: #ddd;
    margin: 0 12rpx;
  }
}

.empty-saved {
  padding: 48rpx 0;
  display: flex;
  flex-direction: column;
  align-items: center;
  
  .empty-text {
    margin-top: 24rpx;
    color: #999;
    font-size: 28rpx;
  }
}

/* 搜索结果模块样式 */
.search-results-section {
  background: #fff;
  border-radius: 16rpx;
  box-shadow: 0 4rpx 12rpx rgba(0,0,0,0.05);
  
  .section-header {
    display: flex;
    align-items: center;
    padding: 24rpx;
  }
  
  .result-count {
    margin-left: 12rpx;
    color: #999;
    font-size: 24rpx;
  }
}
</style> 