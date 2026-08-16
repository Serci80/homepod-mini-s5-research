import Foundation

enum VDMAckParser {
    static func isPerformAck(_ text: String) -> Bool {
        let lower = text
        if lower.contains("Header:     0x05ac8052")
            || lower.contains("Header: 0x05ac8052")
        {
            if lower.contains("Command ID: 0x12") || lower.contains("Command ID: 0x12\n") {
                if lower.contains("Reply type: ACK") { return true }
            }
        }
        // Fallback: Perform path reported ACK
        if lower.contains("Reply type: ACK") &&
            (lower.contains("Command ID: 0x12") || lower.contains("0x05ac8012") || lower.contains("Perform ACK"))
        {
            return true
        }
        // dfu via DoVDM prints "OK" after ACK; still require Reply type ACK for safety
        if lower.contains("Reply type: ACK") && lower.contains("0x00000106") {
            return true
        }
        return lower.contains("Reply type: ACK")
    }

    static func classifyFailure(_ text: String) -> DFUErrorKind {
        let t = text
        if t.contains("Reply type: NAK") || t.contains("0x05ac8092") { return .vdmNak }
        if t.contains("Reply type: BUSY") { return .vdmBusy }
        if t.localizedCaseInsensitiveContains("No matching devices")
            || t.localizedCaseInsensitiveContains("No RID")
        {
            return .noHPMPort
        }
        if t.localizedCaseInsensitiveContains("No connection detected") {
            return .noSourceConnection
        }
        if t.localizedCaseInsensitiveContains("Failed to enter DBMa")
            || t.localizedCaseInsensitiveContains("Failed to unlock")
        {
            return .dbmaFailed
        }
        if t.localizedCaseInsensitiveContains("Did not get a reply")
            || t.localizedCaseInsensitiveContains("Empty VDM reply")
        {
            return .noVdmReply
        }
        if t.localizedCaseInsensitiveContains("User canceled")
            || t.localizedCaseInsensitiveContains("User cancelled")
            || t.contains("-128")
        {
            return .userCancelled
        }
        return .unknown
    }
}

final class LogSession {
    let directory: URL
    private(set) var console: String = ""

    init() throws {
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "yyyyMMdd_HHmmss"
        let stamp = formatter.string(from: Date())
        let base = FileManager.default.homeDirectoryForCurrentUser
            .appendingPathComponent("Desktop/HomePod_DFU_Logs", isDirectory: true)
            .appendingPathComponent(stamp, isDirectory: true)
        try FileManager.default.createDirectory(at: base, withIntermediateDirectories: true)
        directory = base
        append("Log directory: \(base.path)\n")
    }

    func append(_ text: String) {
        console += text
        if !text.hasSuffix("\n") { console += "\n" }
    }

    func write(_ name: String, contents: String) {
        let url = directory.appendingPathComponent(name)
        try? contents.write(to: url, atomically: true, encoding: .utf8)
        append("Wrote \(name) (\(contents.count) bytes)")
    }

    func writeResult(_ result: RunResult) {
        let enc = JSONEncoder()
        enc.outputFormatting = [.prettyPrinted, .sortedKeys]
        if let data = try? enc.encode(result), let s = String(data: data, encoding: .utf8) {
            write("result.json", contents: s)
        }
    }
}

enum DFUWorkflow {
    static func verifyDFU(timeoutSeconds: TimeInterval = 20) -> IRecoveryInfo {
        let deadline = Date().addingTimeInterval(timeoutSeconds)
        var last = IRecoveryInfo(raw: "")
        while Date() < deadline {
            let out = ProcessRunner.run(ToolPaths.irecovery, arguments: ["-q"], timeoutSeconds: 5)
            last = IRecoveryInfo.parse(out.combined)
            if last.isConfirmedDFU { return last }
            Thread.sleep(forTimeInterval: 0.5)
        }
        return last
    }

    static func openConfigurator() {
        _ = ProcessRunner.run(ToolPaths.open, arguments: ["-a", "Apple Configurator"])
    }
}
