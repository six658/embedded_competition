import SwiftUI
import HealthKit
import Foundation

@main
struct HealthSyncApp: App {
    var body: some Scene {
        WindowGroup {
            ContentView()
        }
    }
}

struct ContentView: View {
    @StateObject private var healthManager = HealthKitManager()
    @StateObject private var dataSender = DataSender()
    
    var body: some View {
        VStack(spacing: 20) {
            Text("健康数据同步")
                .font(.largeTitle)
                .fontWeight(.bold)
            
            if healthManager.isAuthorized {
                VStack(spacing: 15) {
                    HStack {
                        Text("当前心率:")
                        Text("\(healthManager.currentHeartRate) BPM")
                            .fontWeight(.semibold)
                            .foregroundColor(.red)
                    }
                    
                    HStack {
                        Text("步数:")
                        Text("\(healthManager.stepCount)")
                            .fontWeight(.semibold)
                    }
                    
                    HStack {
                        Text("活动能量:")
                        Text("\(healthManager.activeEnergy) 千卡")
                            .fontWeight(.semibold)
                    }
                    
                    HStack {
                        Text("连接状态:")
                        Text(dataSender.isConnected ? "已连接" : "未连接")
                            .foregroundColor(dataSender.isConnected ? .green : .red)
                    }
                    
                    HStack {
                        Text("自动发送:")
                        Text(dataSender.isAutoSending ? "开启" : "关闭")
                            .foregroundColor(dataSender.isAutoSending ? .green : .orange)
                    }
                    
                    // IP地址输入
                    HStack {
                        Text("Mac IP:")
                        TextField("172.20.10.3", text: $dataSender.macIP)
                            .textFieldStyle(RoundedBorderTextFieldStyle())
                            .keyboardType(.numbersAndPunctuation)
                    }
                }
                .padding()
                .background(Color.gray.opacity(0.1))
                .cornerRadius(10)
                
                VStack(spacing: 10) {
                    Button(action: {
                        dataSender.sendHealthData(healthManager.getHealthData())
                    }) {
                        Text("手动发送数据")
                            .foregroundColor(.white)
                            .padding()
                            .background(Color.blue)
                            .cornerRadius(8)
                    }
                    .disabled(!dataSender.isConnected)
                    
                    Button(action: {
                        dataSender.connectToMac()
                    }) {
                        Text("连接Mac")
                            .foregroundColor(.white)
                            .padding()
                            .background(Color.green)
                            .cornerRadius(8)
                    }
                    
                    Button(action: {
                        // 手动刷新健康数据
                        healthManager.fetchLatestHeartRate()
                        healthManager.fetchStepCount()
                        healthManager.fetchActiveEnergy()
                        print("手动刷新健康数据")
                    }) {
                        Text("刷新健康数据")
                            .foregroundColor(.white)
                            .padding()
                            .background(Color.orange)
                            .cornerRadius(8)
                    }
                    
                    Button(action: {
                        dataSender.toggleAutoSend(healthManager: healthManager)
                    }) {
                        Text(dataSender.isAutoSending ? "停止自动发送" : "开始自动发送")
                            .foregroundColor(.white)
                            .padding()
                            .background(dataSender.isAutoSending ? Color.red : Color.orange)
                            .cornerRadius(8)
                    }
                    .disabled(!dataSender.isConnected)
                }
                
            } else {
                VStack {
                    Text("需要健康数据权限")
                        .font(.headline)
                    
                    Button("请求权限") {
                        healthManager.requestAuthorization()
                    }
                    .foregroundColor(.white)
                    .padding()
                    .background(Color.blue)
                    .cornerRadius(8)
                }
            }
        }
        .padding()
        .onAppear {
            healthManager.requestAuthorization()
        }
    }
}

class HealthKitManager: ObservableObject {
    private let healthStore = HKHealthStore()
    
    @Published var isAuthorized = false
    @Published var currentHeartRate = 0
    @Published var stepCount = 0
    @Published var activeEnergy = 0.0
    
    private var heartRateQuery: HKObserverQuery?
    private var stepCountQuery: HKObserverQuery?
    private var activeEnergyQuery: HKObserverQuery?
    private var backgroundDeliveryQuery: HKObserverQuery?
    private var heartRateTimer: Timer?
    
    func requestAuthorization() {
        guard HKHealthStore.isHealthDataAvailable() else {
            print("HealthKit不可用")
            return
        }
        
        let typesToRead: Set<HKObjectType> = [
            HKObjectType.quantityType(forIdentifier: .heartRate)!,
            HKObjectType.quantityType(forIdentifier: .stepCount)!,
            HKObjectType.quantityType(forIdentifier: .activeEnergyBurned)!
        ]
        
        healthStore.requestAuthorization(toShare: nil, read: typesToRead) { success, error in
            DispatchQueue.main.async {
                self.isAuthorized = success
                if success {
                    print("HealthKit权限获取成功")
                    self.startObservingHealthData()
                    // 立即获取一次数据
                    self.fetchLatestHeartRate()
                    self.fetchStepCount()
                    self.fetchActiveEnergy()
                } else {
                    print("HealthKit权限获取失败: \(error?.localizedDescription ?? "未知错误")")
                }
            }
        }
    }
    
    func startObservingHealthData() {
        // 观察心率数据 - 更频繁的更新
        if let heartRateType = HKQuantityType.quantityType(forIdentifier: .heartRate) {
            // 启用后台数据传递
            healthStore.enableBackgroundDelivery(for: heartRateType, frequency: .immediate) { success, error in
                if success {
                    print("心率后台数据传递已启用")
                } else {
                    print("心率后台数据传递启用失败: \(error?.localizedDescription ?? "未知错误")")
                }
            }
            
            // 创建观察查询
            heartRateQuery = HKObserverQuery(sampleType: heartRateType, predicate: nil) { _, _, error in
                if error == nil {
                    print("检测到心率数据变化")
                    self.fetchLatestHeartRate()
                } else {
                    print("心率观察查询错误: \(error?.localizedDescription ?? "未知错误")")
                }
            }
            healthStore.execute(heartRateQuery!)
            
            // 启动更频繁的定时器 - 每2秒获取一次
            heartRateTimer = Timer.scheduledTimer(withTimeInterval: 2.0, repeats: true) { _ in
                self.fetchLatestHeartRate()
            }
        }
        
        // 观察步数数据
        if let stepCountType = HKQuantityType.quantityType(forIdentifier: .stepCount) {
            stepCountQuery = HKObserverQuery(sampleType: stepCountType, predicate: nil) { _, _, error in
                if error == nil {
                    self.fetchStepCount()
                }
            }
            healthStore.execute(stepCountQuery!)
        }
        
        // 观察活动能量数据
        if let activeEnergyType = HKQuantityType.quantityType(forIdentifier: .activeEnergyBurned) {
            activeEnergyQuery = HKObserverQuery(sampleType: activeEnergyType, predicate: nil) { _, _, error in
                if error == nil {
                    self.fetchActiveEnergy()
                }
            }
            healthStore.execute(activeEnergyQuery!)
        }
    }
    
    func fetchLatestHeartRate() {
        guard let heartRateType = HKQuantityType.quantityType(forIdentifier: .heartRate) else { return }
        // 查询最近24小时
        let predicate = HKQuery.predicateForSamples(withStart: Date().addingTimeInterval(-24*3600), end: Date(), options: .strictEndDate)
        let sortDescriptor = NSSortDescriptor(key: HKSampleSortIdentifierEndDate, ascending: false)
        let query = HKSampleQuery(sampleType: heartRateType, predicate: predicate, limit: 10, sortDescriptors: [sortDescriptor]) { _, samples, error in
            if let error = error {
                print("获取心率数据失败: \(error.localizedDescription)")
                return
            }
            guard let samples = samples, !samples.isEmpty else {
                print("没有找到心率数据")
                return
            }
            print("找到\(samples.count)条心率数据")
            for (i, sample) in samples.enumerated() {
                if let s = sample as? HKQuantitySample {
                    let heartRate = Int(s.quantity.doubleValue(for: HKUnit.count().unitDivided(by: .minute())))
                    let date = s.endDate
                    let formatter = DateFormatter()
                    formatter.dateFormat = "yyyy-MM-dd HH:mm:ss"
                    print("第\(i+1)条: \(heartRate) BPM at \(formatter.string(from: date))")
                }
            }
            // 取最新一条
            if let latestSample = samples.first as? HKQuantitySample {
                let heartRate = Int(latestSample.quantity.doubleValue(for: HKUnit.count().unitDivided(by: .minute())))
                DispatchQueue.main.async {
                    if self.currentHeartRate != heartRate {
                        print("心率数据更新: \(self.currentHeartRate) → \(heartRate) BPM")
                        self.currentHeartRate = heartRate
                    }
                }
            }
        }
        healthStore.execute(query)
    }
    
    func fetchStepCount() {
        guard let stepCountType = HKQuantityType.quantityType(forIdentifier: .stepCount) else { return }
        
        let calendar = Calendar.current
        let now = Date()
        let startOfDay = calendar.startOfDay(for: now)
        let predicate = HKQuery.predicateForSamples(withStart: startOfDay, end: now, options: .strictStartDate)
        
        let query = HKStatisticsQuery(quantityType: stepCountType, quantitySamplePredicate: predicate, options: .cumulativeSum) { _, result, error in
            guard let result = result, let sum = result.sumQuantity() else { return }
            
            DispatchQueue.main.async {
                self.stepCount = Int(sum.doubleValue(for: HKUnit.count()))
            }
        }
        healthStore.execute(query)
    }
    
    func fetchActiveEnergy() {
        guard let activeEnergyType = HKQuantityType.quantityType(forIdentifier: .activeEnergyBurned) else { return }
        
        let calendar = Calendar.current
        let now = Date()
        let startOfDay = calendar.startOfDay(for: now)
        let predicate = HKQuery.predicateForSamples(withStart: startOfDay, end: now, options: .strictStartDate)
        
        let query = HKStatisticsQuery(quantityType: activeEnergyType, quantitySamplePredicate: predicate, options: .cumulativeSum) { _, result, error in
            guard let result = result, let sum = result.sumQuantity() else { return }
            
            DispatchQueue.main.async {
                self.activeEnergy = sum.doubleValue(for: HKUnit.kilocalorie())
            }
        }
        healthStore.execute(query)
    }
    
    func getHealthData() -> [String: Any] {
        return [
            "heartRate": currentHeartRate,
            "stepCount": stepCount,
            "activeEnergy": activeEnergy,
            "timestamp": Date().timeIntervalSince1970
        ]
    }
    
    deinit {
        heartRateTimer?.invalidate()
    }
}

class DataSender: ObservableObject {
    @Published var isConnected = false
    @Published var isAutoSending = false
    @Published var macIP = "192.168.110.29"
    
    private var session: URLSession
    private var baseURL: String
    private var autoSendTimer: Timer?
    private var connectionCheckTimer: Timer?
    
    init() {
        self.session = URLSession.shared
        self.baseURL = "http://192.168.110.29:4000" // 默认IP，需要根据实际情况修改
        startConnectionCheck()
    }
    
    func startConnectionCheck() {
        // 每5秒检查一次连接状态
        connectionCheckTimer = Timer.scheduledTimer(withTimeInterval: 5.0, repeats: true) { _ in
            self.checkConnection()
        }
    }
    
    func checkConnection() {
        guard let url = URL(string: "\(baseURL)/health") else { return }
        
        var request = URLRequest(url: url)
        request.timeoutInterval = 3.0
        
        let task = session.dataTask(with: request) { data, response, error in
            DispatchQueue.main.async {
                if let httpResponse = response as? HTTPURLResponse, httpResponse.statusCode == 200 {
                    self.isConnected = true
                } else {
                    self.isConnected = false
                }
            }
        }
        task.resume()
    }
    
    func connectToMac() {
        // 尝试多个常见的本地IP地址
        let possibleIPs = [
            "192.168.1.100",
            "192.168.1.101",
            "192.168.1.102",
            "192.168.0.100",
            "192.168.0.101",
            "10.0.0.100",
            "localhost"
        ]
        
        for ip in possibleIPs {
            testConnection(ip: ip) { success in
                if success {
                    DispatchQueue.main.async {
                        self.baseURL = "http://\(ip):4000"
                        self.isConnected = true
                        print("成功连接到Mac: \(self.baseURL)")
                    }
                    return
                }
            }
        }
    }
    
    func testConnection(ip: String, completion: @escaping (Bool) -> Void) {
        guard let url = URL(string: "http://\(ip):4000/health") else {
            completion(false)
            return
        }
        
        var request = URLRequest(url: url)
        request.timeoutInterval = 2.0
        
        let task = session.dataTask(with: request) { data, response, error in
            if let httpResponse = response as? HTTPURLResponse, httpResponse.statusCode == 200 {
                completion(true)
            } else {
                completion(false)
            }
        }
        task.resume()
    }
    
    func sendHealthData(_ data: [String: Any]) {
        guard isConnected, let url = URL(string: "\(baseURL)/health-data") else { return }
        
        var request = URLRequest(url: url)
        request.httpMethod = "POST"
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")
        request.timeoutInterval = 5.0
        
        do {
            let jsonData = try JSONSerialization.data(withJSONObject: data)
            request.httpBody = jsonData
            
            let task = session.dataTask(with: request) { data, response, error in
                if let error = error {
                    print("发送数据失败: \(error.localizedDescription)")
                    DispatchQueue.main.async {
                        self.isConnected = false
                    }
                } else if let httpResponse = response as? HTTPURLResponse {
                    if httpResponse.statusCode == 200 {
                        print("数据发送成功")
                    } else {
                        print("服务器响应错误: \(httpResponse.statusCode)")
                    }
                }
            }
            task.resume()
        } catch {
            print("JSON序列化失败: \(error.localizedDescription)")
        }
    }
    
    func toggleAutoSend(healthManager: HealthKitManager) {
        if isAutoSending {
            stopAutoSend()
        } else {
            startAutoSend(healthManager: healthManager)
        }
    }
    
    func startAutoSend(healthManager: HealthKitManager) {
        guard isConnected else {
            print("未连接到Mac，无法开始自动发送")
            return
        }
        
        isAutoSending = true
        
        // 立即发送一次
        sendHealthData(healthManager.getHealthData())
        
        // 每1秒发送一次数据
        autoSendTimer = Timer.scheduledTimer(withTimeInterval: 1.0, repeats: true) { _ in
            if self.isConnected {
                let data = healthManager.getHealthData()
                self.sendHealthData(data)
            } else {
                self.stopAutoSend()
            }
        }
        
        print("开始自动发送数据")
    }
    
    func stopAutoSend() {
        isAutoSending = false
        autoSendTimer?.invalidate()
        autoSendTimer = nil
        print("停止自动发送数据")
    }
    
    deinit {
        autoSendTimer?.invalidate()
        connectionCheckTimer?.invalidate()
    }
}
