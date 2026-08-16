import Foundation
import AppKit
import SwiftUI
import UniformTypeIdentifiers

@MainActor
final class AppViewModel: ObservableObject {
    @Published var status: AppStatus = .idleNoDevice
    @Published var logText: String = ""
    @Published var isBusy: Bool = false
    @Published var showConfirm: Bool = false
    @Published var plannedCommandDisplay: String = ToolPaths.dfuCommandLine
    @Published var lastSnapshot: PrecheckSnapshot?
    @Published var confirmMessage: String = ""

    private var activeLog: LogSession?

    func appendLog(_ line: String) {
        let stamp = ISO8601DateFormatter().string(from: Date())
        logText += "[\(stamp)] \(line)\n"
    }

    func refreshStatus() {
        appendLog("Status aktualisieren…")
        let snap = DeviceProbe.refresh()
        lastSnapshot = snap
        status = DeviceProbe.status(from: snap)
        appendLog("macvdmtool: \(snap.macvdmtoolOK ? "OK" : "FEHLT")")
        appendLog("idevice_id: \(snap.udids.isEmpty ? "(leer)" : snap.udids.joined(separator: ", "))")
        for (u, pt) in snap.productTypes {
            appendLog("ProductType \(u): \(pt)")
        }
        appendLog("AppleUVDM HomePod: \(snap.hasAppleUVDMHomePod)")
        if let dfu = snap.alreadyDFU {
            appendLog("irecovery bereits MODE=\(dfu.mode ?? "?") PRODUCT=\(dfu.product ?? "?") MODEL=\(dfu.model ?? "?")")
        }
        appendLog("Status: \(status.label)")
        appendLog("Geplanter Befehl (einziger Perform-Pfad): \(ToolPaths.dfuCommandLine)")
    }

    func dryTest() {
        guard !isBusy else { return }
        isBusy = true
        defer { isBusy = false }

        appendLog("=== DRY-TEST (kein DFU, kein sudo) ===")
        refreshStatus()
        if case .toolMissing = status {
            appendLog("Abbruch Dry-Test: macvdmtool fehlt")
            return
        }
        do {
            let session = try LogSession()
            activeLog = session
            if let snap = lastSnapshot {
                session.write("pre_idevice_id.txt", contents: snap.ideviceIdRaw)
                session.write("pre_ioreg.txt", contents: snap.ioregRaw)
            }
            session.write(
                "macvdmtool_dfu.txt",
                contents: "DRY-RUN — not executed\nCommand would be:\n\(ToolPaths.dfuCommandLine)\n"
            )
            session.write("irecovery_verify.txt", contents: "DRY-RUN — not executed\n")
            let host = DeviceProbe.hostInfo()
            let udid: String? = {
                if case .bootedOS(let u, _) = status { return u.first }
                return lastSnapshot?.accessoryUDIDs.first ?? lastSnapshot?.udids.first
            }()
            let pt: String? = {
                if case .bootedOS(_, let p) = status { return p }
                return nil
            }()
            let result = RunResult(
                timestamp: ISO8601DateFormatter().string(from: Date()),
                macModel: host.model,
                macOSVersion: host.os,
                udidBefore: udid,
                productTypeBefore: pt,
                plannedCommand: ToolPaths.dfuCommandLine,
                dryRun: true,
                vdmAck: false,
                irecoveryModeDFU: false,
                cpid: nil,
                ecid: nil,
                product: nil,
                model: nil,
                overallSuccess: false,
                errorKind: "dry_run",
                logDirectory: session.directory.path
            )
            session.writeResult(result)
            session.write("app_console.txt", contents: logText)
            appendLog("Dry-Test Log: \(session.directory.path)")
            appendLog("Geplanter Befehl: \(ToolPaths.dfuCommandLine)")
            appendLog("Kein macvdmtool dfu ausgeführt.")
        } catch {
            appendLog("Dry-Test Log-Fehler: \(error.localizedDescription)")
        }
    }

    func requestDFU() {
        refreshStatus()
        switch status {
        case .toolMissing:
            appendLog("Abbruch: macvdmtool fehlt")
            return
        case .multipleDevices:
            appendLog("Abbruch: mehrere Geräte")
            return
        case .dfuSuccess:
            appendLog("Gerät scheint bereits in DFU — kein erneutes Senden")
            return
        case .idleNoDevice:
            appendLog("Warnung: kein BootedOS/idevice — Fortsetzen nur wenn HPM/Source trotzdem passt")
        case .appleUVDM:
            appendLog("Hinweis: nur AppleUVDM erkannt (kein idevice_id) — macvdmtool dfu kann trotzdem HPM nutzen")
        case .bootedOS, .dfuRequesting, .dfuFailed, .cancelled:
            break
        }

        plannedCommandDisplay = ToolPaths.dfuCommandLine
        confirmMessage = """
        Der HomePod wird in den DFU-Modus versetzt.
        Währenddessen nicht abziehen.

        Es wird genau einmal ausgeführt:
        \(ToolPaths.dfuCommandLine)

        (Action 0x0106 via bestehendem dfu-Befehl — kein Retry, kein dfuusb.)
        """
        showConfirm = true
    }

    func confirmDFU() {
        showConfirm = false
        Task { await executeDFUOnce() }
    }

    func cancelConfirm() {
        showConfirm = false
        status = .cancelled
        appendLog("Benutzerabbruch (Bestätigung)")
    }

    private func executeDFUOnce() async {
        guard !isBusy else { return }
        isBusy = true
        status = .dfuRequesting
        defer { isBusy = false }

        let session: LogSession
        do {
            session = try LogSession()
            activeLog = session
        } catch {
            status = .dfuFailed("Log-Ordner")
            appendLog("Log-Ordner fehlgeschlagen: \(error.localizedDescription)")
            return
        }

        appendLog("=== DFU-Lauf (genau einmal) ===")
        let snap = DeviceProbe.refresh()
        lastSnapshot = snap
        session.write("pre_idevice_id.txt", contents: snap.ideviceIdRaw)
        session.write("pre_ioreg.txt", contents: snap.ioregRaw)

        if !snap.macvdmtoolOK {
            fail(session, snap: snap, kind: .macvdmtoolMissing, vdmAck: false, ir: nil, detail: "macvdmtool fehlt")
            return
        }
        if snap.accessoryUDIDs.count > 1 || snap.udids.count > 1 {
            fail(session, snap: snap, kind: .multipleDevices, vdmAck: false, ir: nil, detail: "mehrere Geräte")
            return
        }

        appendLog("Starte Administrator-Dialog für: \(ToolPaths.dfuCommandLine)")
        let out = ProcessRunner.runAdministratorShell(ToolPaths.dfuCommandLine)
        let combined = out.combined
        session.write("macvdmtool_dfu.txt", contents: combined)
        appendLog("--- macvdmtool stdout/stderr ---")
        appendLog(combined)
        appendLog("--- end macvdmtool ---")

        if out.exitCode != 0 {
            let kind = VDMAckParser.classifyFailure(combined)
            if kind == .userCancelled {
                status = .cancelled
                writeFinal(session, snap: snap, vdmAck: false, ir: nil, success: false, kind: .userCancelled)
                appendLog("Benutzerabbruch (Passwort-Dialog)")
                return
            }
            fail(session, snap: snap, kind: kind, vdmAck: false, ir: nil, detail: "macvdmtool exit \(out.exitCode)")
            return
        }

        let ack = VDMAckParser.isPerformAck(combined)
        appendLog("VDM ACK erkannt: \(ack)")
        if !ack {
            let kind = VDMAckParser.classifyFailure(combined)
            fail(session, snap: snap, kind: kind == .unknown ? .noVdmReply : kind, vdmAck: false, ir: nil, detail: "kein Perform-ACK")
            return
        }

        appendLog("Verifikation: irecovery -q (max 20 s)…")
        let ir = DFUWorkflow.verifyDFU(timeoutSeconds: 20)
        session.write("irecovery_verify.txt", contents: ir.raw)
        appendLog(ir.raw.isEmpty ? "(leere irecovery-Ausgabe)" : ir.raw)

        if ir.isConfirmedDFU {
            status = .dfuSuccess
            writeFinal(session, snap: snap, vdmAck: true, ir: ir, success: true, kind: nil)
            appendLog("DFU erfolgreich (MODE: DFU + PRODUCT + MODEL bestätigt)")
        } else {
            fail(
                session,
                snap: snap,
                kind: .ackButNoDFU,
                vdmAck: true,
                ir: ir,
                detail: "ACK aber irecovery nicht MODE: DFU / Product / Model"
            )
        }
    }

    private func fail(
        _ session: LogSession,
        snap: PrecheckSnapshot,
        kind: DFUErrorKind,
        vdmAck: Bool,
        ir: IRecoveryInfo?,
        detail: String
    ) {
        status = .dfuFailed(kind.rawValue)
        writeFinal(session, snap: snap, vdmAck: vdmAck, ir: ir, success: false, kind: kind)
        appendLog("FEHLER [\(kind.rawValue)]: \(detail)")
        appendLog("Kein automatischer Retry.")
    }

    private func writeFinal(
        _ session: LogSession,
        snap: PrecheckSnapshot,
        vdmAck: Bool,
        ir: IRecoveryInfo?,
        success: Bool,
        kind: DFUErrorKind?
    ) {
        let host = DeviceProbe.hostInfo()
        let udid = snap.accessoryUDIDs.first ?? snap.udids.first
        let pt = udid.flatMap { snap.productTypes[$0] }
        let result = RunResult(
            timestamp: ISO8601DateFormatter().string(from: Date()),
            macModel: host.model,
            macOSVersion: host.os,
            udidBefore: udid,
            productTypeBefore: pt,
            plannedCommand: ToolPaths.dfuCommandLine,
            dryRun: false,
            vdmAck: vdmAck,
            irecoveryModeDFU: ir?.isConfirmedDFU ?? false,
            cpid: ir?.cpid,
            ecid: ir?.ecid,
            product: ir?.product,
            model: ir?.model,
            overallSuccess: success,
            errorKind: kind?.rawValue,
            logDirectory: session.directory.path
        )
        session.writeResult(result)
        appendLog("result.json → \(session.directory.path)")
        // also dump console into log folder
        session.write("app_console.txt", contents: logText)
    }

    func copyLog() {
        NSPasteboard.general.clearContents()
        NSPasteboard.general.setString(logText, forType: .string)
        appendLog("Log in Zwischenablage kopiert")
    }

    func saveLog() {
        let panel = NSSavePanel()
        panel.nameFieldStringValue = "HomePod_DFU_Tool_log.txt"
        panel.allowedContentTypes = [.plainText]
        if panel.runModal() == .OK, let url = panel.url {
            try? logText.write(to: url, atomically: true, encoding: .utf8)
            appendLog("Log gespeichert: \(url.path)")
        }
    }

    func openConfigurator() {
        DFUWorkflow.openConfigurator()
        appendLog("Apple Configurator öffnen angefordert")
    }
}
