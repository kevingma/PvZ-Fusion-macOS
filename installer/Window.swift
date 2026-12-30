// The installer's window. "--install-to <folder>" does the same without a window.
import SwiftUI

@MainActor final class Progress: ObservableObject {
    enum Step { case ready, working(Double, String), failed(String), done(URL) }
    @Published var step = Step.ready
    var folder: URL? // Applications, unless a test says otherwise

    func install() {
        step = .working(0, "Getting ready…")
        Task {
            do { step = .done(try await Setup(folder: folder) { self.step = .working($0, $1) }.run()) }
            catch { step = .failed(error.localizedDescription) }
        }
    }
}

struct InstallView: View {
    @ObservedObject var progress: Progress

    var body: some View {
        VStack(spacing: 0) {
            Image(nsImage: NSApp.applicationIconImage).resizable().frame(width: 96, height: 96)
            Text("PvZ Fusion 4.2").font(.title2.weight(.semibold)).padding(.top, 8)
            content.frame(maxWidth: .infinity, maxHeight: .infinity)
            Text("Unofficial fan project, not affiliated with EA or PopCap.").font(.footnote).foregroundColor(.secondary)
        }
        .padding(24)
        .frame(width: 440, height: 360)
    }

    @ViewBuilder private var content: some View {
        switch progress.step {
        case .ready:
            message("This downloads the game (about 730 MB) and puts it in your Applications folder.")
            button("Install", action: progress.install)
        case .working(let done, let text):
            VStack(spacing: 8) {
                ProgressView(value: done)
                Text(text).monospacedDigit().foregroundColor(.secondary)
            }
        case .failed(let text):
            message(text)
            button("Try Again", action: progress.install)
        case .done(let app):
            message("PvZ Fusion is in your Applications folder. You can throw this installer away.")
            button("Play") {
                NSWorkspace.shared.openApplication(at: app, configuration: .init()) { _, _ in DispatchQueue.main.async { NSApp.terminate(nil) } }
            }
        }
    }

    private func message(_ text: String) -> some View {
        Text(text).multilineTextAlignment(.center).fixedSize(horizontal: false, vertical: true).padding(.top, 8)
    }

    private func button(_ title: String, action: @escaping () -> Void) -> some View {
        Button(action: action) { Text(title).frame(minWidth: 96) }.controlSize(.large).keyboardShortcut(.defaultAction).padding(.top, 16)
    }
}

@MainActor final class Delegate: NSObject, NSApplicationDelegate {
    let progress = Progress()
    private(set) var window: NSWindow!

    func applicationDidFinishLaunching(_ notification: Notification) {
        let menu = NSMenu(), item = NSMenuItem()
        item.submenu = NSMenu()
        item.submenu!.addItem(withTitle: "Quit Install PvZ Fusion", action: #selector(NSApplication.terminate), keyEquivalent: "q")
        menu.addItem(item)
        NSApp.mainMenu = menu
        window = NSWindow(contentViewController: NSHostingController(rootView: InstallView(progress: progress)))
        window.title = "Install PvZ Fusion"
        window.styleMask = [.titled, .closable, .miniaturizable]
        #if WINDOW_TEST
        testWindow(self)
        #else
        window.center()
        window.makeKeyAndOrderFront(nil)
        NSApp.activate(ignoringOtherApps: true)
        #endif
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }
}

@main struct Main {
    @MainActor static func main() {
        let words = CommandLine.arguments
        if let i = words.firstIndex(of: "--install-to"), i + 1 < words.count {
            install(to: URL(fileURLWithPath: words[i + 1]))
            RunLoop.main.run()
        }
        let delegate = Delegate()
        NSApplication.shared.delegate = delegate
        NSApp.setActivationPolicy(.regular)
        NSApp.run()
    }

    @MainActor static func install(to folder: URL) {
        setvbuf(stdout, nil, _IOLBF, 0)
        Task {
            var last = ""
            do {
                let app = try await Setup(folder: folder) { _, text in if text != last { last = text; print(text) } }.run()
                print("Installed: \(app.path)")
                exit(0)
            } catch {
                print("Failed: \(error.localizedDescription)")
                exit(1)
            }
        }
    }
}
