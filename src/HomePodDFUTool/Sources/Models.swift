import Foundation

enum AppStatus: Equatable {
    case idleNoDevice
    case bootedOS(udids: [String], productType: String?)
    case appleUVDM
    case dfuRequesting
    case dfuSuccess
    case dfuFailed(String)
    case multipleDevices([String])
    case toolMissing
    case cancelled

    var label: String {
        switch self {
        case .idleNoDevice:
            return "Kein HomePod erkannt"
        case .bootedOS:
            return "HomePod BootedOS erkannt"
        case .appleUVDM:
            return "AppleUVDM-Verbindung erkannt"
        case .dfuRequesting:
            return "DFU wird angefordert"
        case .dfuSuccess:
            return "DFU erfolgreich"
        case .dfuFailed(let reason):
            return "DFU fehlgeschlagen — \(reason)"
        case .multipleDevices:
            return "Mehrere mögliche Geräte angeschlossen"
        case .toolMissing:
            return "macvdmtool fehlt oder ist nicht ausführbar"
        case .cancelled:
            return "Benutzerabbruch"
        }
    }
}

enum DFUErrorKind: String, Codable {
    case macvdmtoolMissing = "macvdmtool_fehlt"
    case noHPMPort = "kein_hpm_port"
    case noSourceConnection = "keine_source_verbindung"
    case dbmaFailed = "dbma_fehlgeschlagen"
    case vdmNak = "vdm_nak"
    case vdmBusy = "vdm_busy"
    case noVdmReply = "keine_vdm_antwort"
    case ackButNoDFU = "ack_aber_kein_dfu"
    case multipleDevices = "mehrere_geraete"
    case userCancelled = "benutzerabbruch"
    case precheckFailed = "vorpruefung_fehlgeschlagen"
    case unknown = "unbekannt"
}

struct RunResult: Codable {
    var timestamp: String
    var macModel: String
    var macOSVersion: String
    var udidBefore: String?
    var productTypeBefore: String?
    var plannedCommand: String
    var dryRun: Bool
    var vdmAck: Bool
    var irecoveryModeDFU: Bool
    var cpid: String?
    var ecid: String?
    var product: String?
    var model: String?
    var overallSuccess: Bool
    var errorKind: String?
    var logDirectory: String
}

struct IRecoveryInfo {
    var raw: String
    var mode: String?
    var product: String?
    var model: String?
    var cpid: String?
    var ecid: String?

    var isConfirmedDFU: Bool {
        guard let mode, mode.uppercased() == "DFU" else { return false }
        guard let product, product == "AudioAccessory5,1" else { return false }
        guard let model else { return false }
        let normalized = model.lowercased()
        return normalized == "b520ap"
    }

    static func parse(_ text: String) -> IRecoveryInfo {
        var info = IRecoveryInfo(raw: text)
        for line in text.split(whereSeparator: \.isNewline) {
            let parts = line.split(separator: ":", maxSplits: 1).map {
                $0.trimmingCharacters(in: .whitespaces)
            }
            guard parts.count == 2 else { continue }
            let key = parts[0].uppercased()
            let value = parts[1]
            switch key {
            case "MODE": info.mode = value
            case "PRODUCT": info.product = value
            case "MODEL": info.model = value
            case "CPID": info.cpid = value
            case "ECID": info.ecid = value
            default: break
            }
        }
        return info
    }
}

enum ToolPaths {
    static let macvdmtool = "/Users/<USER>/Desktop/macvdmtool/macvdmtool"
    static let ideviceId = "/opt/homebrew/bin/idevice_id"
    static let ideviceInfo = "/opt/homebrew/bin/ideviceinfo"
    static let irecovery = "/opt/homebrew/bin/irecovery"
    static let ioreg = "/usr/sbin/ioreg"
    static let open = "/usr/bin/open"
    static let swVers = "/usr/bin/sw_vers"
    static let sysctl = "/usr/sbin/sysctl"

    static var dfuCommandLine: String {
        "\(macvdmtool) dfu"
    }
}
