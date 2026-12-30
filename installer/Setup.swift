// What the installer does: downloads the game, patches it, checks every file and puts the app in Applications.
import AppKit
import Compression
import CryptoKit

struct Source: Decodable { // one file of the game: where it is downloaded from, and what it becomes in the app
    let path: String, url: URL, offset: Int, length: Int, deflate: Bool, size: Int, sha256: String
    let patch: String?, result: String
}

struct Problem: LocalizedError {
    let errorDescription: String?
    init(_ text: String) { errorDescription = text }
}

final class Setup {
    static let appName = "PvZ Fusion 4.2.app", bundleID = "local.pvzf-macos.42"
    private static let part = 8 << 20, spaceNeeded = 2_200_000_000

    private let files = FileManager.default
    private let resources = Bundle.main.resourceURL!
    private let folder: URL?
    private let report: @MainActor (Double, String) -> Void
    private let session: URLSession

    init(folder: URL? = nil, report: @escaping @MainActor (Double, String) -> Void) {
        self.folder = folder
        self.report = report
        let options = URLSessionConfiguration.ephemeral
        options.httpMaximumConnectionsPerHost = 6
        options.timeoutIntervalForRequest = 60
        session = URLSession(configuration: options)
    }

    func run() async throws -> URL {
        let sources = try JSONDecoder().decode([Source].self, from: Data(contentsOf: resources.appendingPathComponent("files.json")))
        let app = try applications().appendingPathComponent(Self.appName)
        let firstTime = !files.fileExists(atPath: app.path)
        try checkClosed()

        let cache = try files.url(for: .cachesDirectory, in: .userDomainMask, appropriateFor: nil, create: true).appendingPathComponent("PvZ Fusion Installer")
        let downloads = cache.appendingPathComponent("downloads"), staged = cache.appendingPathComponent(Self.appName)
        try files.createDirectory(at: downloads, withIntermediateDirectories: true)
        try checkSpace(at: cache)

        await report(0, "Getting ready…")
        if files.fileExists(atPath: staged.path) { try files.removeItem(at: staged) }
        try files.copyItem(at: resources.appendingPathComponent("app"), to: staged)

        // An update keeps the game files that haven't changed.
        var missing: [Source] = []
        for source in sources {
            let old = app.appendingPathComponent("Contents/Resources/" + source.path), new = place(source, in: staged)
            if try checksum(of: old) == source.result {
                try files.createDirectory(at: new.deletingLastPathComponent(), withIntermediateDirectories: true)
                try files.copyItem(at: old, to: new)
            } else {
                missing.append(source)
            }
        }
        if !missing.isEmpty { try await download(missing, to: downloads) }
        for (i, source) in missing.enumerated() {
            await report(0.95 + 0.05 * Double(i) / Double(missing.count), "Setting up the game…")
            try build(source, from: name(source, in: downloads), to: place(source, in: staged))
        }

        try checkClosed()
        if firstTime { try backUpSaves() }
        clearDownloadMark(staged)
        if !firstTime {
            do { try files.trashItem(at: app, resultingItemURL: nil) }
            catch { throw Problem("The older PvZ Fusion 4.2 couldn't be replaced. Move it from Applications to the Trash, then try again.") }
        }
        try files.moveItem(at: staged, to: app)
        CFPreferencesSetAppValue("CheckForUpdates" as CFString, kCFBooleanFalse, Self.bundleID as CFString) // it would offer the original port
        CFPreferencesAppSynchronize(Self.bundleID as CFString)
        try? files.removeItem(at: cache)
        await report(1, "Done")
        return app
    }

    // MARK: Checks

    private func applications() throws -> URL {
        if let folder { return folder }
        let shared = URL(fileURLWithPath: "/Applications")
        if files.isWritableFile(atPath: shared.path) { return shared }
        return try files.url(for: .applicationDirectory, in: .userDomainMask, appropriateFor: nil, create: true)
    }

    private func checkClosed() throws {
        if folder == nil, !NSRunningApplication.runningApplications(withBundleIdentifier: Self.bundleID).isEmpty {
            throw Problem("PvZ Fusion is open. Quit it, then try again.")
        }
    }

    private func checkSpace(at url: URL) throws {
        let free = try url.resourceValues(forKeys: [.volumeAvailableCapacityForImportantUsageKey]).volumeAvailableCapacityForImportantUsage ?? .max
        if free < Self.spaceNeeded {
            throw Problem("This needs about 2 GB of free space, and your Mac has \(ByteCountFormatter.string(fromByteCount: free, countStyle: .file)). Free up some space, then try again.")
        }
    }

    private func checksum(of url: URL) throws -> String? {
        guard files.fileExists(atPath: url.path) else { return nil }
        var hash = SHA256()
        try eachPiece(of: Data(contentsOf: url, options: .alwaysMapped)) { hash.update(data: $0) }
        return hash.finalize().hex
    }

    // MARK: Downloading

    private func download(_ sources: [Source], to folder: URL) async throws {
        struct Part { let source: Source, index: Int, start: Int, length: Int }
        var parts: [Part] = []
        let total = sources.reduce(0) { $0 + $1.length }
        var done = 0
        for source in sources {
            // Finished parts are listed beside the file, so an interrupted download carries on where it stopped.
            let file = name(source, in: folder), list = file.appendingPathExtension("parts")
            if !files.fileExists(atPath: file.path) {
                files.createFile(atPath: file.path, contents: nil)
                try Data().write(to: list)
            }
            let finished = Set(((try? String(contentsOf: list, encoding: .utf8)) ?? "").split(separator: "\n").compactMap { Int($0) })
            for (index, start) in stride(from: 0, to: source.length, by: Self.part).enumerated() {
                let length = min(Self.part, source.length - start)
                if finished.contains(index) { done += length } else { parts.append(Part(source: source, index: index, start: start, length: length)) }
            }
        }
        func show() async { await report(0.95 * Double(done) / Double(max(total, 1)), "Downloading the game: \(done / 1_000_000) of \(total / 1_000_000) MB") }
        await show()
        try await withThrowingTaskGroup(of: (Part, Data).self) { group in
            var next = parts.makeIterator()
            func add() {
                guard let part = next.next() else { return }
                group.addTask { (part, try await self.fetch(part.source.url, from: part.source.offset + part.start, count: part.length)) }
            }
            for _ in 0..<6 { add() }
            while let (part, data) = try await group.next() {
                let file = name(part.source, in: folder)
                let handle = try FileHandle(forWritingTo: file)
                try handle.seek(toOffset: UInt64(part.start))
                try handle.write(contentsOf: data)
                try handle.close()
                let list = try FileHandle(forWritingTo: file.appendingPathExtension("parts"))
                try list.seekToEnd()
                try list.write(contentsOf: Data("\(part.index)\n".utf8))
                try list.close()
                done += part.length
                await show()
                add()
            }
        }
    }

    private func fetch(_ url: URL, from start: Int, count: Int) async throws -> Data {
        var request = URLRequest(url: url)
        request.setValue("bytes=\(start)-\(start + count - 1)", forHTTPHeaderField: "Range")
        for attempt in 0..<5 {
            if attempt > 0 { try await Task.sleep(nanoseconds: 1_000_000_000 << (attempt - 1)) }
            guard let (data, response) = try? await session.data(for: request), let status = (response as? HTTPURLResponse)?.statusCode else {
                try Task.checkCancellation()
                continue
            }
            if data.count == count, status == 206 || (status == 200 && start == 0) { return data }
            if status == 404 { throw Problem("The game's download has moved. Look for a newer installer at github.com/kevingma/PvZ-Fusion-macOS.") }
        }
        throw Problem("The download stopped. Check your internet connection, then try again. It carries on from where it stopped.")
    }

    // MARK: Building the app

    private func name(_ source: Source, in folder: URL) -> URL { folder.appendingPathComponent(source.sha256) }
    private func place(_ source: Source, in app: URL) -> URL { app.appendingPathComponent("Contents/Resources/" + source.path) }

    private func build(_ source: Source, from file: URL, to output: URL) throws {
        var data = try Data(contentsOf: file, options: .alwaysMapped)
        if source.deflate {
            var plain = Data(count: source.size)
            let count = plain.withUnsafeMutableBytes { to in
                data.withUnsafeBytes { from in
                    compression_decode_buffer(to.bindMemory(to: UInt8.self).baseAddress!, source.size, from.bindMemory(to: UInt8.self).baseAddress!, data.count, nil, COMPRESSION_ZLIB)
                }
            }
            if count == source.size { data = plain }
        }
        try files.createDirectory(at: output.deletingLastPathComponent(), withIntermediateDirectories: true)
        files.createFile(atPath: output.path, contents: nil)
        let handle = try FileHandle(forWritingTo: output)
        var hash = SHA256()
        func write(_ piece: Data) throws {
            hash.update(data: piece)
            try handle.write(contentsOf: piece)
        }
        if let patch = source.patch {
            // A patch is a list of steps: copy this many bytes from here in the original, then add these new ones.
            let steps = try Data(contentsOf: resources.appendingPathComponent("patches/" + patch))
            var at = 0
            func number() -> Int { defer { at += 8 }; return steps[at..<at + 8].reversed().reduce(0) { $0 << 8 | Int($1) } }
            while at < steps.count {
                let from = number(), copied = number(), added = number()
                guard from + copied <= data.count, at + added <= steps.count else { break }
                try eachPiece(of: data[from..<from + copied], write)
                try write(steps[at..<at + added])
                at += added
            }
        } else {
            try eachPiece(of: data, write)
        }
        try handle.close()
        if hash.finalize().hex != source.result {
            try? files.removeItem(at: file)
            try? files.removeItem(at: file.appendingPathExtension("parts"))
            throw Problem("Part of the download is damaged. Try again to download that part once more.")
        }
        try files.removeItem(at: file)
        try files.removeItem(at: file.appendingPathExtension("parts"))
    }

    private func eachPiece(of data: Data, _ use: (Data) throws -> Void) rethrows {
        var at = data.startIndex
        while at < data.endIndex {
            let end = min(at + Self.part, data.endIndex)
            try autoreleasepool { try use(data[at..<end]) }
            at = end
        }
    }

    /// The browser marks the installer as downloaded, and copies of its files carry the mark. Whoever runs this has already
    /// allowed the installer, so macOS doesn't have to ask again about the app it makes.
    private func clearDownloadMark(_ app: URL) {
        let inside = files.enumerator(at: app, includingPropertiesForKeys: nil)?.compactMap { $0 as? URL } ?? []
        for file in [app] + inside { removexattr(file.path, "com.apple.quarantine", XATTR_NOFOLLOW) }
    }

    /// The original port's saves are used too, so they are copied before 4.2 first opens them.
    private func backUpSaves() throws {
        let support = try files.url(for: .applicationSupportDirectory, in: .userDomainMask, appropriateFor: nil, create: true)
        let saves = support.appendingPathComponent("pvzf/pvzf-macos")
        let day = DateFormatter()
        day.locale = Locale(identifier: "en_US_POSIX")
        day.dateFormat = "yyyy-MM-dd"
        let copy = support.appendingPathComponent("PvZ Fusion save backup \(day.string(from: Date()))")
        guard files.fileExists(atPath: saves.path), !files.fileExists(atPath: copy.path) else { return }
        try files.copyItem(at: saves, to: copy)
    }
}

private extension Sequence where Element == UInt8 {
    var hex: String { map { String(format: "%02x", $0) }.joined() }
}
