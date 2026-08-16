import SwiftUI

@main
struct HomePodDFUToolApp: App {
    var body: some Scene {
        WindowGroup {
            ContentView()
        }
        .defaultSize(width: 720, height: 640)
        .commands {
            CommandGroup(replacing: .newItem) {}
        }
    }
}
