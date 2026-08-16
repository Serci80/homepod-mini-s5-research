import SwiftUI

struct ContentView: View {
    @StateObject private var model = AppViewModel()

    var body: some View {
        VStack(alignment: .leading, spacing: 16) {
            Text("HomePod DFU Tool")
                .font(.system(size: 28, weight: .bold, design: .rounded))

            statusCard

            Text("Geplanter Befehl")
                .font(.headline)
            Text(model.plannedCommandDisplay)
                .font(.system(.body, design: .monospaced))
                .textSelection(.enabled)
                .padding(8)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(Color.secondary.opacity(0.12))
                .cornerRadius(8)

            Button(action: { model.requestDFU() }) {
                Text("HOMEPOD IN DFU VERSETZEN")
                    .font(.system(size: 18, weight: .bold))
                    .frame(maxWidth: .infinity)
                    .padding(.vertical, 14)
            }
            .buttonStyle(.borderedProminent)
            .tint(.red)
            .disabled(model.isBusy || model.status == .toolMissing || isMultiple)

            HStack(spacing: 10) {
                Button("Status aktualisieren") { model.refreshStatus() }
                    .disabled(model.isBusy)
                Button("Dry-Test (ohne DFU)") { model.dryTest() }
                    .disabled(model.isBusy)
                Button("Log kopieren") { model.copyLog() }
                Button("Log speichern") { model.saveLog() }
                Button("Apple Configurator öffnen") { model.openConfigurator() }
            }

            Text("Protokoll")
                .font(.headline)
            ScrollView {
                Text(model.logText.isEmpty ? "Noch keine Einträge." : model.logText)
                    .font(.system(.caption, design: .monospaced))
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .textSelection(.enabled)
            }
            .frame(minHeight: 220)
            .padding(8)
            .background(Color.black.opacity(0.06))
            .cornerRadius(8)

            Text("Nur Action 0x0106 über macvdmtool dfu. Kein Retry. Erfolg erst nach irecovery MODE: DFU.")
                .font(.caption)
                .foregroundStyle(.secondary)
        }
        .padding(20)
        .frame(minWidth: 640, minHeight: 560)
        .onAppear { model.refreshStatus() }
        .alert("DFU bestätigen", isPresented: $model.showConfirm) {
            Button("Abbrechen", role: .cancel) { model.cancelConfirm() }
            Button("DFU jetzt ausführen", role: .destructive) { model.confirmDFU() }
        } message: {
            Text(model.confirmMessage)
        }
    }

    private var isMultiple: Bool {
        if case .multipleDevices = model.status { return true }
        return false
    }

    private var statusCard: some View {
        VStack(alignment: .leading, spacing: 6) {
            Text("Status")
                .font(.headline)
            Text(model.status.label)
                .font(.title3.weight(.semibold))
                .foregroundStyle(statusColor)
        }
        .padding(12)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(statusColor.opacity(0.12))
        .cornerRadius(10)
    }

    private var statusColor: Color {
        switch model.status {
        case .dfuSuccess: return .green
        case .dfuFailed, .toolMissing, .multipleDevices: return .red
        case .dfuRequesting: return .orange
        case .bootedOS: return .blue
        case .appleUVDM: return .purple
        case .cancelled: return .gray
        case .idleNoDevice: return .secondary
        }
    }
}
