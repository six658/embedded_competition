//
//  HealthCollectorApp.swift
//  HealthCollector
//
//  Created by 翁子滔 on 2025/6/28.
//

import SwiftUI

struct HealthCollectorApp: App {
    let persistenceController = PersistenceController.shared

    var body: some Scene {
        WindowGroup {
            ContentView()
                .environment(\.managedObjectContext, persistenceController.container.viewContext)
        }
    }
}
