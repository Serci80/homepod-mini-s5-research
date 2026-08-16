import Foundation

struct PrecheckSnapshot {
    var macvdmtoolOK: Bool
    var udids: [String]
    var accessoryUDIDs: [String]
    var productTypes: [String: String]
    var ideviceIdRaw: String
    var ioregRaw: String
    var hasAppleUVDMHomePod: Bool
    var appleUSBProductNames: [String]
    var alreadyDFU: IRecoveryInfo?
}

enum DeviceProbe {
    static func macvdmtoolAvailable() -> Bool {
        let fm = FileManager.default
        guard fm.isExecutableFile(atPath: ToolPaths.macvdmtool) else { return false }
        return true
    }

    static func refresh() -> PrecheckSnapshot {
        let toolOK = macvdmtoolAvailable()

        let idOut = ProcessRunner.run(ToolPaths.ideviceId, arguments: ["-l"])
        let udids = idOut.stdout
            .split(whereSeparator: \.isNewline)
            .map { $0.trimmingCharacters(in: .whitespaces) }
            .filter { !$0.isEmpty }

        var productTypes: [String: String] = [:]
        var accessory: [String] = []
        for udid in udids {
            let info = ProcessRunner.run(
                ToolPaths.ideviceInfo,
                arguments: ["-u", udid, "-k", "ProductType"]
            )
            let pt = info.stdout.trimmingCharacters(in: .whitespacesAndNewlines)
            if !pt.isEmpty {
                productTypes[udid] = pt
                if pt == "AudioAccessory5,1" {
                    accessory.append(udid)
                }
            }
        }

        let ioreg = ProcessRunner.run(ToolPaths.ioreg, arguments: ["-p", "IOUSB", "-l", "-w0"], timeoutSeconds: 20)
        let uvdmIoreg = ProcessRunner.run(
            ToolPaths.ioreg,
            arguments: ["-r", "-c", "IOPortTransportProtocolAppleUVDM", "-l", "-w0"],
            timeoutSeconds: 20
        )
        let combinedReg = ioreg.combined + "\n" + uvdmIoreg.combined
        let hasUVDMHomePod =
            combinedReg.contains("IOPortTransportProtocolAppleUVDM")
            && (combinedReg.contains("\"Product\" = \"HomePod\"")
                || combinedReg.contains("HomePod")
                || combinedReg.contains("30464") // 0x7700
                || combinedReg.contains("0x7700"))

        var productNames: [String] = []
        let pattern = "\"USB Product Name\"\\s*=\\s*\"([^\"]+)\""
        if let regex = try? NSRegularExpression(pattern: pattern) {
            let range = NSRange(combinedReg.startIndex..., in: combinedReg)
            for match in regex.matches(in: combinedReg, range: range) {
                if let r = Range(match.range(at: 1), in: combinedReg) {
                    productNames.append(String(combinedReg[r]))
                }
            }
        }

        let ir = ProcessRunner.run(ToolPaths.irecovery, arguments: ["-q"], timeoutSeconds: 10)
        let irInfo = IRecoveryInfo.parse(ir.combined)
        let already = (irInfo.mode?.uppercased() == "DFU") ? irInfo : nil

        return PrecheckSnapshot(
            macvdmtoolOK: toolOK,
            udids: udids,
            accessoryUDIDs: accessory,
            productTypes: productTypes,
            ideviceIdRaw: idOut.combined,
            ioregRaw: combinedReg,
            hasAppleUVDMHomePod: hasUVDMHomePod,
            appleUSBProductNames: productNames,
            alreadyDFU: already
        )
    }

    static func status(from snap: PrecheckSnapshot) -> AppStatus {
        if !snap.macvdmtoolOK { return .toolMissing }
        if let dfu = snap.alreadyDFU, dfu.isConfirmedDFU { return .dfuSuccess }
        if snap.accessoryUDIDs.count > 1 {
            return .multipleDevices(snap.accessoryUDIDs)
        }
        if snap.accessoryUDIDs.count == 1 {
            let u = snap.accessoryUDIDs[0]
            return .bootedOS(udids: [u], productType: snap.productTypes[u])
        }
        // BootedOS USB without ProductType match, but idevice present
        if snap.udids.count > 1 {
            return .multipleDevices(snap.udids)
        }
        if snap.udids.count == 1 {
            return .bootedOS(udids: snap.udids, productType: snap.productTypes[snap.udids[0]])
        }
        if snap.hasAppleUVDMHomePod {
            return .appleUVDM
        }
        return .idleNoDevice
    }

    static func hostInfo() -> (model: String, os: String) {
        let model = ProcessRunner.run(ToolPaths.sysctl, arguments: ["-n", "hw.model"]).stdout
            .trimmingCharacters(in: .whitespacesAndNewlines)
        let ver = ProcessRunner.run(ToolPaths.swVers, arguments: ["-productVersion"]).stdout
            .trimmingCharacters(in: .whitespacesAndNewlines)
        let build = ProcessRunner.run(ToolPaths.swVers, arguments: ["-buildVersion"]).stdout
            .trimmingCharacters(in: .whitespacesAndNewlines)
        let os = build.isEmpty ? ver : "\(ver) (\(build))"
        return (model.isEmpty ? "unknown" : model, os.isEmpty ? "unknown" : os)
    }
}
