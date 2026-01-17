import App from './App'
import uView from "@/uni_modules/uview-ui";

import Vue from 'vue';
import './uni.promisify.adaptor';
import store from './Vuex/store.js';

Vue.prototype.$store = store
Vue.use(uView);
Vue.config.productionTip = false
App.mpType = 'app'
const app = new Vue({
	store,
  ...App
})
app.$mount() 



