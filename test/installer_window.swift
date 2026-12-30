// Runs the installer's real window off screen and saves a picture of each step. test/installer.sh builds and starts it.
// WINDOW_TEST_FOLDER is where it installs to and where the pictures go; WINDOW_TEST_LOOK is light or dark.
import AppKit

@MainActor func testWindow(_ delegate: Delegate) {
    let folder = URL(fileURLWithPath: ProcessInfo.processInfo.environment["WINDOW_TEST_FOLDER"]!)
    let look = NSAppearance(named: ProcessInfo.processInfo.environment["WINDOW_TEST_LOOK"] == "dark" ? .darkAqua : .aqua)!
    delegate.window.appearance = look
    let progress = delegate.progress, view = delegate.window.contentView!
    progress.folder = folder
    func picture(_ name: String) {
        view.layoutSubtreeIfNeeded()
        let image = view.bitmapImageRepForCachingDisplay(in: view.bounds)!
        view.cacheDisplay(in: view.bounds, to: image)
        NSGraphicsContext.saveGraphicsState()
        NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: image)
        look.performAsCurrentDrawingAppearance {
            NSColor.windowBackgroundColor.setFill()
            view.bounds.fill(using: .destinationOver)
        }
        NSGraphicsContext.restoreGraphicsState()
        try! image.representation(using: .png, properties: [:])!.write(to: folder.appendingPathComponent(name + ".png"))
    }
    Task {
        try? await Task.sleep(nanoseconds: 500_000_000)
        picture("ready")
        progress.install()
        var half = false
        while true {
            try? await Task.sleep(nanoseconds: 200_000_000)
            switch progress.step {
            case .working(let done, let text):
                if done > 0.4, !half { half = true; print(text); picture("working") }
            case .failed(let text): print(text); picture("failed"); exit(1)
            case .done(let app): print(app.path); picture("done"); exit(0)
            case .ready: break
            }
        }
    }
}
