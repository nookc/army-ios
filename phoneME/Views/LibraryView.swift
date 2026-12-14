import SwiftUI
import UniformTypeIdentifiers
#if os(macOS)
import AppKit
#else
import UIKit
#endif

enum LibrarySort: String, CaseIterable, Identifiable {
    case name
    case date
    case vendor

    var id: String { rawValue }
    var title: String {
        switch self {
        case .name: return L10n.string("Name")
        case .date: return L10n.string("Date")
        case .vendor: return L10n.string("Vendor")
        }
    }

    var systemImage: String {
        switch self {
        case .name: return "textformat"
        case .date: return "calendar"
        case .vendor: return "building.2"
        }
    }
}

private struct LibrarySection: Identifiable {
    let title: String
    var games: [Game]

    var id: String { title }
}

#if DEBUG
@MainActor
private final class LibraryDebugAutolaunchGate {
    static let shared = LibraryDebugAutolaunchGate()

    private var hasHandledRequest = false

    func claimRequest() -> Bool {
        guard !hasHandledRequest else { return false }
        hasHandledRequest = true
        return true
    }
}
#endif

struct LibraryView: View {
    @EnvironmentObject private var library: GameLibrary
    @EnvironmentObject private var profiles: GameProfileStore
    @EnvironmentObject private var profileTemplates: ProfileTemplateStore
    @EnvironmentObject private var session: EmulatorSession
    @EnvironmentObject private var backgroundExecution: BackgroundExecutionController
    @ObservedObject private var catalog = GameCatalogStore.shared

    @AppStorage("keepScreenOn") private var keepScreenOn = false
    @AppStorage("librarySort") private var sortRawValue = LibrarySort.name.rawValue
    @AppStorage("librarySortDescending") private var sortDescending = false

    @State private var activeGame: Game?
    @State private var configuringGame: Game?
    @State private var pendingGameToLaunch: Game?
    @State private var renameGame: Game?
    @State private var renameText = ""
    @State private var deleteGame: Game?
    @State private var isImporting = false
    @State private var rmsImportGame: Game?
    @State private var isImportingRMS = false
    @State private var rmsExportDocument: RMSBackupDocument?
    @State private var isExportingRMS = false
    @State private var rmsExportFileName = L10n.string("RMS Backup")
    @State private var showSettings = false
    @State private var showProfiles = false
    @State private var searchText = ""
    @State private var showRunningOnly = false
    @State private var errorMessage: String?
    @State private var noticeMessage: String?

    private var jarType: UTType {
        UTType(filenameExtension: "jar") ?? .data
    }

    private var sort: LibrarySort {
        LibrarySort(rawValue: sortRawValue) ?? .name
    }

    private var visibleGames: [Game] {
        let query = searchText.trimmingCharacters(in: .whitespacesAndNewlines)

        return library.games
            .filter { game in
                guard !showRunningOnly || session.isRunning(game.id) else {
                    return false
                }
                guard !query.isEmpty else { return true }

                return [
                    game.title,
                    game.vendor,
                    game.version,
                    game.mainClass,
                    game.fileName
                ].contains { value in
                    value.localizedCaseInsensitiveContains(query)
                }
            }
            .sorted { lhs, rhs in
                let result: ComparisonResult
                switch sort {
                case .name:
                    result = lhs.title.localizedStandardCompare(rhs.title)
                case .date:
                    result = lhs.importedAt.compare(rhs.importedAt)
                case .vendor:
                    let vendorResult = lhs.vendor.localizedStandardCompare(rhs.vendor)
                    result = vendorResult == .orderedSame
                        ? lhs.title.localizedStandardCompare(rhs.title)
                        : vendorResult
                }
                return sortDescending
                    ? result == .orderedDescending
                    : result == .orderedAscending
            }
    }

    private var librarySections: [LibrarySection] {
        var sectionOrder: [String] = []
        var groupedGames: [String: [Game]] = [:]

        for game in visibleGames {
            let title = sectionTitle(for: game)
            if groupedGames[title] == nil {
                sectionOrder.append(title)
            }
            groupedGames[title, default: []].append(game)
        }

        return sectionOrder.map { title in
            LibrarySection(title: title, games: groupedGames[title] ?? [])
        }
    }

    var body: some View {
        libraryChromeContent
        .gamePresentation(item: $activeGame, onDismiss: {
            session.hideCurrent()
        }) { game in
            GameTabsHostView(
                initialGame: game,
                session: session,
                closeAll: {
                    activeGame = nil
                }
            )
        }
        .sheet(item: $configuringGame, onDismiss: launchPendingGame) { game in
            PhoneMENavigationStack {
                GameProfileEditorView(
                    game: game,
                    initialProfile: profiles.profile(for: game)
                ) {
                    pendingGameToLaunch = game
                    configuringGame = nil
                }
            }
        }
        .sheet(isPresented: $showSettings) {
            PhoneMENavigationStack {
                SettingsView()
                    .toolbar {
                        ToolbarItem(placement: .confirmationAction) {
                            Button("Done") { showSettings = false }
                        }
                    }
            }
        }
        .sheet(isPresented: $showProfiles) {
            PhoneMENavigationStack {
                ProfilesView()
                    .toolbar {
                        ToolbarItem(placement: .confirmationAction) {
                            Button("Done") { showProfiles = false }
                        }
                    }
            }
        }
        .phoneMETextInputAlert(
            isPresented: renameAlertBinding,
            title: "Rename",
            placeholder: "App name",
            text: $renameText,
            confirmTitle: "OK"
        ) {
            if let renameGame {
                library.rename(renameGame, to: renameText)
            }
        }
        .confirmationDialog(
            uninstallDialogTitle,
            isPresented: deleteDialogBinding,
            titleVisibility: .visible
        ) {
            Button("Uninstall App & Delete Data", role: .destructive) {
                guard let game = deleteGame else { return }
                deleteGame = nil
                remove(game, dataPolicy: .deleteData)
            }
            Button("Uninstall App Only", role: .destructive) {
                guard let game = deleteGame else { return }
                deleteGame = nil
                remove(game, dataPolicy: .keepData)
            }
            Button("Cancel", role: .cancel) {
                deleteGame = nil
            }
        } message: {
            Text("Keep data to restore saves and settings when the same JAR is imported again, or delete all RMS, files and app settings permanently.")
        }
        .alert("Error", isPresented: errorAlertBinding) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(errorMessage ?? "")
        }
        .alert("RMS", isPresented: noticeAlertBinding) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(noticeMessage ?? "")
        }
        .onOpenURL { url in
            do {
                let game = try library.importJar(from: url)
                prepareProfileAndLaunch(game)
            } catch {
                errorMessage = error.localizedDescription
            }
        }
#if DEBUG
        .task {
            let environment = ProcessInfo.processInfo.environment
            // SwiftUI may restart this task whenever the Library tab reappears.
            // Debug autolaunch must remain a one-shot action for this app process.
            guard environment["PHONEME_AUTOLAUNCH"] == "1",
                  activeGame == nil,
                  LibraryDebugAutolaunchGate.shared.claimRequest() else {
                return
            }

            let requestedID = environment["PHONEME_AUTOLAUNCH_GAME_ID"]
            let requestedTitle = environment["PHONEME_AUTOLAUNCH_GAME_TITLE"]
            let game = library.games.first { game in
                if let requestedID {
                    return game.id.uuidString.caseInsensitiveCompare(requestedID) == .orderedSame
                }
                if let requestedTitle {
                    return game.title.localizedCaseInsensitiveCompare(requestedTitle) == .orderedSame
                }
                return true
            }
            guard let game else { return }
            print("PHONEME_AUTOLAUNCH id=\(game.id.uuidString) title=\(game.title)")
            activeGame = game
        }
#endif
    }

    private var libraryChromeContent: some View {
        libraryNavigationContent
            .toolbar {
                libraryToolbar
            }
            .jarFileImporter(
                isPresented: $isImporting,
                contentTypes: [jarType],
                onCompletion: importFiles
            )
            .jarFileImporter(
                isPresented: $isImportingRMS,
                contentTypes: [.phoneMERMSBackup],
                onCompletion: importRMSFiles
            )
            .fileExporter(
                isPresented: $isExportingRMS,
                document: rmsExportDocument,
                contentType: .phoneMERMSBackup,
                defaultFilename: rmsExportFileName
            ) { result in
                rmsExportDocument = nil
                if case .failure(let error) = result {
                    errorMessage = error.localizedDescription
                }
            }
    }

    @ViewBuilder
    private var libraryNavigationContent: some View {
#if os(iOS)
        librarySurface
            .navigationTitle("Library")
#else
        librarySurface
            .navigationTitle("phoneME")
#endif
    }

    @ViewBuilder
    private var librarySurface: some View {
        if library.games.isEmpty && catalog.entries.isEmpty {
            PhoneMEEmptyStateView(
                title: "No Apps",
                message: "Import a J2ME JAR file to add it to your library.",
                systemImage: "square.stack.3d.up.slash",
                actionTitle: "Import JAR",
                action: { isImporting = true }
            )
            .task { await catalog.refreshIfNeeded() }
        } else {
            List {
                if !catalog.entries.isEmpty, searchText.isEmpty, !showRunningOnly {
                    GameCatalogSection(
                        catalog: catalog,
                        onPlay: { game in prepareProfileAndLaunch(game) }
                    )
                }

                if library.games.isEmpty {
                    Section {
                        Button {
                            isImporting = true
                        } label: {
                            Label("Import JAR", systemImage: "doc.badge.plus")
                        }
                    }
                } else if librarySections.isEmpty {
                    Section {
                        EmptyView()
                    } header: {
                        Text("No Apps")
                            .textCase(nil)
                    } footer: {
                        Text(emptyLibraryMessage)
                    }
                } else {
                    ForEach(librarySections) { section in
                        Section {
                            ForEach(section.games) { game in
                                Button {
                                    open(game)
                                } label: {
                                    GameRow(
                                        game: game,
                                        iconURL: library.iconURL(for: game),
                                        runningState: session.runningApplications[game.id]?.state,
                                        searchText: searchText
                                    )
                                    .contentShape(Rectangle())
                                }
                                .buttonStyle(.plain)
                                .contextMenu {
                                    contextMenu(for: game)
                                }
                            }
                        } header: {
                            Text(section.title)
                        } footer: {
                            if section.id == librarySections.last?.id {
                                Text(libraryCountTitle)
                            }
                        }
                    }
                }
            }
            .listStyle(.insetGrouped)
            .searchable(
                text: $searchText,
                placement: .navigationBarDrawer(displayMode: .automatic),
                prompt: showRunningOnly ? "Search Running Apps" : "Search Apps"
            )
            .refreshable {
                library.reloadFromStorage()
                await catalog.refresh()
            }
            .task { await catalog.refreshIfNeeded() }
        }
    }

    private var uninstallDialogTitle: String {
        guard let title = deleteGame?.title else {
            return L10n.string("Uninstall this app?")
        }
        return L10n.format("Uninstall %@?", title)
    }

    private var emptyLibraryMessage: String {
        if showRunningOnly {
            return L10n.string("No J2ME apps are currently running.")
        }
        return searchText.isEmpty
            ? L10n.string("No apps match the current filter.")
            : L10n.format("No apps match “%@”.", searchText)
    }

    private var libraryCountTitle: String {
        let count = library.games.count
        return count == 1
            ? L10n.format("%d App", count)
            : L10n.format("%d Apps", count)
    }

    private var sortAccessibilityValue: String {
        let order = sortDescending
            ? L10n.string("descending")
            : L10n.string("ascending")
        return L10n.format("%@, %@", sort.title, order)
    }

    private func sectionTitle(for game: Game) -> String {
        switch sort {
        case .date:
            return String(Calendar.current.component(.year, from: game.importedAt))
        case .vendor:
            return alphabeticalSectionTitle(
                for: game.vendor.isEmpty ? game.title : game.vendor
            )
        case .name:
            return alphabeticalSectionTitle(for: game.title)
        }
    }

    private func alphabeticalSectionTitle(for value: String) -> String {
        let latinValue = value
            .applyingTransform(.toLatin, reverse: false)?
            .folding(
                options: [.caseInsensitive, .diacriticInsensitive, .widthInsensitive],
                locale: .current
            ) ?? value

        guard let first = latinValue.first else { return "#" }
        let title = String(first).uppercased()
        return title.rangeOfCharacter(from: .letters) == nil ? "#" : title
    }

    @ToolbarContentBuilder
    private var libraryToolbar: some ToolbarContent {
        ToolbarItem(placement: .navigationBarLeading) {
            importToolbarButton
        }

        ToolbarItem(placement: .primaryAction) {
            runningFilterButton
        }

        ToolbarItem(placement: .primaryAction) {
            moreToolbarMenu
        }
    }

    private var runningFilterButton: some View {
        Button {
            withAnimation(.easeOut(duration: 0.2)) {
                showRunningOnly.toggle()
            }
        } label: {
            Image(
                systemName: showRunningOnly
                    ? "line.3.horizontal.decrease.circle.fill"
                    : "line.3.horizontal.decrease.circle"
            )
        }
        .accessibilityLabel("Show Running Apps Only")
        .accessibilityValue(
            showRunningOnly ? L10n.string("On") : L10n.string("Off")
        )
    }

    private var importToolbarButton: some View {
        Button {
            isImporting = true
        } label: {
            Image(systemName: "plus")
        }
        .accessibilityLabel("Import JAR")
    }

    private var moreToolbarMenu: some View {
        Menu {
            Picker("Sort by", selection: $sortRawValue) {
                ForEach(LibrarySort.allCases) { item in
                    Label(item.title, systemImage: item.systemImage)
                        .tag(item.rawValue)
                }
            }

            Picker("Order", selection: $sortDescending) {
                Label("Ascending", systemImage: "arrow.up")
                    .tag(false)
                Label("Descending", systemImage: "arrow.down")
                    .tag(true)
            }

            Divider()

#if os(iOS)
            Toggle(isOn: Binding(
                get: { backgroundExecution.isEnabled },
                set: { backgroundExecution.setEnabled($0) }
            )) {
                Label("Run in Background", systemImage: "moon.zzz")
            }
#endif
            Toggle(isOn: $keepScreenOn) {
                Label("Keep Screen Awake", systemImage: "sun.max")
            }

            Divider()

            Button {
                showSettings = true
            } label: {
                Label("Settings", systemImage: "gearshape")
            }
            Button {
                showProfiles = true
            } label: {
                Label("Profiles", systemImage: "slider.horizontal.3")
            }
        } label: {
            Image(systemName: "ellipsis.circle")
        }
        .accessibilityLabel("More options")
        .accessibilityValue(sortAccessibilityValue)
    }

    @ViewBuilder
    private func contextMenu(for game: Game) -> some View {
        if session.isRunning(game.id) {
            Button(role: .destructive) {
                session.terminate(gameID: game.id)
            } label: {
                Label("Stop", systemImage: "stop.circle")
            }
        }

        Button {
            exportRMS(for: game)
        } label: {
            Label("Export RMS", systemImage: "square.and.arrow.up")
        }
        .disabled(!session.runningApplications.isEmpty)

        Button {
            rmsImportGame = game
            isImportingRMS = true
        } label: {
            Label("Import RMS", systemImage: "square.and.arrow.down")
        }
        .disabled(!session.runningApplications.isEmpty)

        Divider()

        Button {
            beginRename(game)
        } label: {
            Label("Rename", systemImage: "pencil")
        }
        Button {
            configuringGame = game
        } label: {
            Label("Settings", systemImage: "gearshape")
        }
        Button(role: .destructive) {
            deleteGame = game
        } label: {
            Label("Uninstall", systemImage: "trash")
        }
    }

    private func open(_ game: Game) {
        if session.isRunning(game.id) || profiles.hasProfile(for: game) {
            activeGame = game
        } else {
            pendingGameToLaunch = nil
            configuringGame = game
        }
    }

    private func launchPendingGame() {
        guard let game = pendingGameToLaunch else { return }
        pendingGameToLaunch = nil
        activeGame = game
    }

    private func beginRename(_ game: Game) {
        renameText = game.title
        renameGame = game
    }

    private func importFiles(_ result: Result<[URL], Error>) {
        do {
            let urls = try result.get()
            guard let url = urls.first else { return }
            let game = try library.importJar(from: url)
            prepareProfileAndLaunch(game)
        } catch {
            errorMessage = error.localizedDescription
        }
    }

    private func remove(
        _ game: Game,
        dataPolicy: GameRemovalDataPolicy
    ) {
        let jarURL = library.fileURL(for: game)
        session.terminate(gameID: game.id)
        session.uninstallApplication(
            game,
            jarURL: jarURL,
            removeData: dataPolicy == .deleteData
        ) { _ in
            // Removing an app from the library must never depend on reinstalling
            // its JAR into the Core first. Broken legacy entries, missing JARs
            // and invalid manifests still need to remain uninstallable.
            if dataPolicy == .deleteData {
                profiles.removeProfile(for: game)
            }
            library.remove(game, dataPolicy: dataPolicy)
        }
    }

    private func exportRMS(for game: Game) {
        do {
            let jarURL = try library.prepareJarForLaunch(game)
            session.exportRMS(for: game, jarURL: jarURL) { result in
                switch result {
                case .success(let data):
                    rmsExportDocument = RMSBackupDocument(data: data)
                    rmsExportFileName = rmsBackupFileName(for: game)
                    isExportingRMS = true
                case .failure(let error):
                    errorMessage = error.localizedDescription
                }
            }
        } catch {
            errorMessage = error.localizedDescription
        }
    }

    private func importRMSFiles(_ result: Result<[URL], Error>) {
        guard let game = rmsImportGame else { return }
        rmsImportGame = nil

        do {
            let urls = try result.get()
            guard let sourceURL = urls.first else { return }
            let jarURL = try library.prepareJarForLaunch(game)
            session.importRMS(
                from: sourceURL,
                for: game,
                jarURL: jarURL
            ) { result in
                switch result {
                case .success:
                    noticeMessage = L10n.format(
                        "RMS data was imported for %@.",
                        game.title
                    )
                case .failure(let error):
                    errorMessage = error.localizedDescription
                }
            }
        } catch {
            errorMessage = error.localizedDescription
        }
    }

    private func rmsBackupFileName(for game: Game) -> String {
        let invalidCharacters = CharacterSet.alphanumerics.inverted
        let components = game.title.components(separatedBy: invalidCharacters)
        let safeTitle = components
            .filter { !$0.isEmpty }
            .joined(separator: "-")
        let baseName = safeTitle.isEmpty ? L10n.string("Game") : safeTitle
        return String(baseName.prefix(80)) + "-RMS"
    }

    /// Them jar xong la vao game ngay, khong hien man hinh cau hinh.
    /// - Jar Army (Army2.5.0 / Mobi Army): dung cau hinh man doc + ban phim 4x2.
    /// - Jar khac: dung mau cau hinh mac dinh (neu co) hoac cau hinh chuan.
    /// Game da co cau hinh tu truoc (nhap lai cung jar) thi giu nguyen.
    private func prepareProfileAndLaunch(_ game: Game) {
        GameProfileDefaults.ensureProfile(
            for: game,
            profiles: profiles,
            templates: profileTemplates
        )
        // Doi bang chon file dong han roi moi mo game (tranh 2 man hinh trinh bay cung luc).
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.45) {
            configuringGame = nil
            activeGame = game
        }
    }

    private func applyDefaultProfile(to game: Game) {
        guard let defaultID = profileTemplates.defaultTemplateID,
              let template = profileTemplates.templates.first(where: { $0.id == defaultID }) else {
            return
        }
        profiles.save(template.profile, for: game)
    }

    private func exitApplication() {
#if os(macOS)
        NSApplication.shared.terminate(nil)
#endif
    }

    private var renameAlertBinding: Binding<Bool> {
        Binding(
            get: { renameGame != nil },
            set: { if !$0 { renameGame = nil } }
        )
    }

    private var deleteDialogBinding: Binding<Bool> {
        Binding(
            get: { deleteGame != nil },
            set: { if !$0 { deleteGame = nil } }
        )
    }

    private var errorAlertBinding: Binding<Bool> {
        Binding(
            get: { errorMessage != nil },
            set: { if !$0 { errorMessage = nil } }
        )
    }

    private var noticeAlertBinding: Binding<Bool> {
        Binding(
            get: { noticeMessage != nil },
            set: { if !$0 { noticeMessage = nil } }
        )
    }
}

private struct GameRow: View {
    let game: Game
    let iconURL: URL?
    let runningState: RunningJ2MEApplication.State?
    let searchText: String

    var body: some View {
        HStack(spacing: 12) {
            GameIconView(iconURL: iconURL)
                .frame(width: 32, height: 32)

            VStack(alignment: .leading, spacing: 2) {
                HStack(spacing: 4) {
                    Text(highlighted(game.title))
                        .font(.headline)
                        .lineLimit(1)

                    statusIndicator
                }

                Text(highlighted(identifierTitle))
                    .font(.subheadline)
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
            }

            Spacer(minLength: 8)

            if !game.version.isEmpty {
                Text(game.version)
                    .font(.subheadline)
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
            }
        }
        .padding(.vertical, 2)
        .accessibilityElement(children: .ignore)
        .accessibilityLabel(game.title)
        .accessibilityValue(accessibilityDetails)
        .accessibilityHint("Opens the app")
    }

    private var identifierTitle: String {
        if !game.vendor.isEmpty {
            return game.vendor
        }
        return game.fileName
    }

    @ViewBuilder
    private var statusIndicator: some View {
        switch runningState {
        case .background, .foreground:
            Image(systemName: "play.circle.fill")
                .font(.subheadline)
                .foregroundStyle(.green)
                .accessibilityHidden(true)
        case .paused:
            Image(systemName: "pause.circle.fill")
                .font(.subheadline)
                .foregroundStyle(.orange)
                .accessibilityHidden(true)
        case .starting:
            ProgressView()
                .controlSize(.small)
                .accessibilityLabel("Starting")
        case .failed:
            Image(systemName: "exclamationmark.triangle.fill")
                .font(.subheadline)
                .foregroundStyle(.red)
                .accessibilityHidden(true)
        case nil:
            EmptyView()
        }
    }

    private func highlighted(_ value: String) -> AttributedString {
        var attributed = AttributedString(value)
        let query = searchText.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !query.isEmpty,
              let range = attributed.range(
                  of: query,
                  options: [.caseInsensitive, .diacriticInsensitive]
              ) else {
            return attributed
        }
        attributed[range].foregroundColor = .accentColor
        return attributed
    }

    private var accessibilityDetails: String {
        var details = [game.vendor, game.version]
            .filter { !$0.isEmpty }

        switch runningState {
        case .background:
            details.append(L10n.string("Running in background"))
        case .paused:
            details.append(L10n.string("Paused in background"))
        case .foreground:
            details.append(L10n.string("Currently open"))
        case .starting:
            details.append(L10n.string("Starting"))
        case .failed:
            details.append(L10n.string("Stopped with an error"))
        case nil:
            break
        }

        return details.joined(separator: ", ")
    }
}

private struct GameIconView: View {
    let iconURL: URL?

    var body: some View {
        Group {
            if let image = platformImage {
                image
                    .resizable()
                    .interpolation(.none)
                    .scaledToFit()
            } else {
                Image(systemName: "gamecontroller.fill")
                    .font(.system(size: 15, weight: .medium))
                    .foregroundStyle(.secondary)
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                    .background(Color.phoneMEIconBackground)
            }
        }
        .clipShape(RoundedRectangle(cornerRadius: 7, style: .continuous))
    }

    private var platformImage: Image? {
        guard let iconURL,
              let data = try? Data(contentsOf: iconURL) else { return nil }
#if os(macOS)
        guard let image = NSImage(data: data) else { return nil }
        return Image(nsImage: image)
#else
        guard let image = UIImage(data: data) else { return nil }
        return Image(uiImage: image)
#endif
    }
}

private extension UTType {
    static let phoneMERMSBackup = UTType(
        exportedAs: "dev.phoneme.rms-backup",
        conformingTo: .data
    )
}

private struct RMSBackupDocument: FileDocument {
    static var readableContentTypes: [UTType] {
        [.phoneMERMSBackup]
    }

    let data: Data

    init(data: Data) {
        self.data = data
    }

    init(configuration: ReadConfiguration) throws {
        guard let data = configuration.file.regularFileContents else {
            throw PhoneMERMSBackupError.invalidBackup
        }
        self.data = data
    }

    func fileWrapper(configuration: WriteConfiguration) throws -> FileWrapper {
        FileWrapper(regularFileWithContents: data)
    }
}

private struct JarFileImporterModifier: ViewModifier {
    @Binding var isPresented: Bool
    let contentTypes: [UTType]
    let onCompletion: (Result<[URL], Error>) -> Void

    @ViewBuilder
    func body(content: Content) -> some View {
#if os(iOS)
        content.sheet(isPresented: $isPresented) {
            JarDocumentPicker(
                contentTypes: contentTypes,
                onPicked: { urls in
                    isPresented = false
                    onCompletion(.success(urls))
                },
                onCancelled: {
                    isPresented = false
                }
            )
            .ignoresSafeArea()
        }
#else
        content.fileImporter(
            isPresented: $isPresented,
            allowedContentTypes: contentTypes,
            allowsMultipleSelection: false,
            onCompletion: onCompletion
        )
#endif
    }

}

#if os(iOS)
private struct JarDocumentPicker: UIViewControllerRepresentable {
    let contentTypes: [UTType]
    let onPicked: ([URL]) -> Void
    let onCancelled: () -> Void

    func makeCoordinator() -> Coordinator {
        Coordinator(onPicked: onPicked, onCancelled: onCancelled)
    }

    func makeUIViewController(context: Context) -> UIDocumentPickerViewController {
        let picker = UIDocumentPickerViewController(
            forOpeningContentTypes: contentTypes,
            asCopy: true
        )
        picker.delegate = context.coordinator
        picker.allowsMultipleSelection = false
        picker.shouldShowFileExtensions = true
        picker.modalPresentationStyle = .formSheet
        return picker
    }

    func updateUIViewController(
        _ uiViewController: UIDocumentPickerViewController,
        context: Context
    ) {}

    final class Coordinator: NSObject, UIDocumentPickerDelegate {
        private let onPicked: ([URL]) -> Void
        private let onCancelled: () -> Void

        init(
            onPicked: @escaping ([URL]) -> Void,
            onCancelled: @escaping () -> Void
        ) {
            self.onPicked = onPicked
            self.onCancelled = onCancelled
        }

        func documentPicker(
            _ controller: UIDocumentPickerViewController,
            didPickDocumentsAt urls: [URL]
        ) {
            onPicked(urls)
        }

        func documentPickerWasCancelled(_ controller: UIDocumentPickerViewController) {
            onCancelled()
        }
    }
}
#endif

private extension View {
    func jarFileImporter(
        isPresented: Binding<Bool>,
        contentTypes: [UTType],
        onCompletion: @escaping (Result<[URL], Error>) -> Void
    ) -> some View {
        modifier(
            JarFileImporterModifier(
                isPresented: isPresented,
                contentTypes: contentTypes,
                onCompletion: onCompletion
            )
        )
    }

    @ViewBuilder
    func gamePresentation<Content: View>(
        item: Binding<Game?>,
        onDismiss: @escaping () -> Void,
        @ViewBuilder content: @escaping (Game) -> Content
    ) -> some View {
#if os(macOS)
        sheet(item: item, onDismiss: onDismiss, content: content)
#else
        fullScreenCover(item: item, onDismiss: onDismiss, content: content)
#endif
    }
}

private extension Color {
    static var phoneMELibraryRow: Color {
#if os(macOS)
        Color(nsColor: .textBackgroundColor)
#else
        Color(uiColor: .systemBackground)
#endif
    }

    static var phoneMEIconBackground: Color {
#if os(macOS)
        Color(nsColor: .controlBackgroundColor)
#else
        Color(uiColor: .secondarySystemBackground)
#endif
    }
}

// MARK: - Cau hinh mac dinh khi them game

@MainActor
enum GameProfileDefaults {
    /// Chieu cao thanh tab tren cung (dung de tinh vua man hinh cho Army).
    static let tabBarHeight: CGFloat = 40

    static func isArmyJar(_ game: Game) -> Bool {
        if game.mainClass == "coreLG.TerrainMidlet" { return true }
        return [game.title, game.vendor, game.fileName].contains {
            $0.localizedCaseInsensitiveContains("army")
        }
    }

    /// Game chua co cau hinh thi tao cau hinh phu hop de vao choi ngay.
    static func ensureProfile(
        for game: Game,
        profiles: GameProfileStore,
        templates: ProfileTemplateStore
    ) {
        guard !profiles.hasProfile(for: game) else { return }
        if isArmyJar(game) {
            profiles.save(army250(), for: game)
        } else if let defaultID = templates.defaultTemplateID,
                  let template = templates.templates.first(where: { $0.id == defaultID }) {
            profiles.save(template.profile, for: game)
        } else {
            profiles.save(GameProfile(), for: game)
        }
    }

    /// Cau hinh mac dinh cho Army2.5.0: man doc, rong 320, cao vua phan tren ban phim 4x2
    /// (o vuong, chiem nua be rong man hinh), tru thanh tab tren cung.
    static func army250() -> GameProfile {
        var profile = GameProfile()
        let width = 320
        var height = 460
#if os(iOS)
        let bounds = UIScreen.main.bounds
        let shortSide = Double(max(min(bounds.width, bounds.height), 1))
        let longSide = Double(max(bounds.width, bounds.height))
        var insets = UIEdgeInsets.zero
        if let window = UIApplication.shared.connectedScenes
            .compactMap({ $0 as? UIWindowScene })
            .flatMap(\.windows)
            .first(where: \.isKeyWindow) {
            insets = window.safeAreaInsets
        }
        let largest = Double(max(insets.top, insets.bottom, insets.left, insets.right))
        let hasHomeIndicator = largest > 24
        let topInset = hasHomeIndicator ? max(largest, 47) : 20
        let bottomInset = hasHomeIndicator ? 34.0 : 0
        let keypadHeight = shortSide / 2
        let canvasPoints = longSide - topInset - bottomInset - keypadHeight - Double(tabBarHeight)
        var computed = Int((Double(width) * canvasPoints / shortSide).rounded())
        computed -= computed % 2
        height = min(max(computed, 360), 600)
#endif
        profile.screenWidth = width
        profile.screenHeight = height
        profile.orientation = .portrait
        profile.screenGravity = .top
        profile.scaleType = .fit
        profile.touchInput = true
        profile.showVirtualKeyboard = false
        profile.army2Keypad = true
        profile.showAppBar = false
        profile.showStatusBar = true
        return profile
    }
}

// MARK: - Nhieu tab game

/// Man choi co thanh tab tren cung: nhieu game chay cung luc, chuyen tab,
/// an tab (game van treo), ghi / phat lai thao tac, auto click, treo man den.
struct GameTabsHostView: View {
    @EnvironmentObject private var library: GameLibrary
    @EnvironmentObject private var profiles: GameProfileStore
    @EnvironmentObject private var profileTemplates: ProfileTemplateStore

    /// Khong theo doi session o day: man hinh tab khong ve lai moi khi game doi trang thai.
    let session: EmulatorSession
    let closeAll: () -> Void

    @StateObject private var macro = InputMacroController()
    @State private var current: Game
    @State private var showAddTab = false
    @State private var blackScreen = false
    @State private var closingTab: Game?
    @State private var setupRequest: GameSetupRequest?

    init(initialGame: Game, session: EmulatorSession, closeAll: @escaping () -> Void) {
        self.session = session
        self.closeAll = closeAll
        _current = State(initialValue: initialGame)
    }

    var body: some View {
        ZStack {
            VStack(spacing: 0) {
                GameTabBar(
                    session: session,
                    macro: macro,
                    current: current,
                    onSelect: switchTo,
                    onAdd: { showAddTab = true },
                    onClose: { closingTab = $0 },
                    onLibrary: closeAll,
                    onBlackScreen: { blackScreen = true },
                    onSetup: { setupRequest = GameSetupRequest(command: $0) }
                )

                EmulatorView(
                    game: current,
                    profile: profiles.profile(for: current),
                    setupRequest: $setupRequest,
                    closeAction: { [current] in handleClosed(current) }
                )
                .id(current.id)
                .overlay(alignment: .top) {
                    MacroStatusBanner(macro: macro)
                }
            }

            if blackScreen {
                BlackScreenOverlay(macro: macro) {
                    blackScreen = false
                }
                .transition(.opacity)
                .zIndex(10)
            }
        }
        .onAppear {
            macro.attach(session: session)
            macro.bind(gameID: current.id)
        }
        .onDisappear {
            macro.stop()
        }
        .onChange(of: current.id) { id in
            macro.bind(gameID: id)
        }
        .sheet(isPresented: $showAddTab) {
            AddTabSheet(
                session: session,
                currentID: current.id,
                onPick: { game in
                    showAddTab = false
                    // Doi sheet dong roi moi doi tab cho muot.
                    DispatchQueue.main.asyncAfter(deadline: .now() + 0.35) {
                        switchTo(game)
                    }
                }
            )
        }
        .confirmationDialog(
            closingTab?.title ?? "",
            isPresented: Binding(
                get: { closingTab != nil },
                set: { if !$0 { closingTab = nil } }
            ),
            titleVisibility: .visible
        ) {
            if let game = closingTab {
                Button("Hide tab (keeps running)") {
                    closingTab = nil
                    parkTab(game)
                }
                Button("Exit game", role: .destructive) {
                    closingTab = nil
                    exitTab(game)
                }
            }
            Button("Cancel", role: .cancel) { closingTab = nil }
        } message: {
            Text("A hidden tab keeps the game running and connected. Open it again with the + button.")
        }
    }

    private func visibleTabIDs(excluding excluded: UUID? = nil) -> [UUID] {
        session.tabOrder.filter { id in
            id != excluded
                && session.runningApplications[id] != nil
                && !session.parkedTabIDs.contains(id)
        }
    }

    private func switchTo(_ game: Game) {
        guard game.id != current.id else { return }
        session.hideCurrent()
        GameProfileDefaults.ensureProfile(
            for: game,
            profiles: profiles,
            templates: profileTemplates
        )
        session.unparkTab(game.id)
        var transaction = Transaction()
        transaction.disablesAnimations = true
        withTransaction(transaction) {
            current = game
        }
    }

    private func game(for id: UUID) -> Game? {
        session.runningApplications[id]?.game ?? library.games.first { $0.id == id }
    }

    /// An tab: game van chay ngam. Dang o tab do thi chuyen sang tab khac (hoac ve thu vien).
    private func parkTab(_ game: Game) {
        guard session.isRunning(game.id) else { return }
        if game.id == current.id {
            if let nextID = visibleTabIDs(excluding: game.id).first,
               let next = self.game(for: nextID) {
                switchTo(next)
                session.parkTab(game.id)
            } else {
                session.hideCurrent()
                session.parkTab(game.id)
                closeAll()
            }
        } else {
            session.parkTab(game.id)
        }
    }

    /// Thoat game. Neu la tab dang mo, EmulatorView tu dong khi game dung
    /// roi goi handleClosed de chuyen sang tab khac.
    private func exitTab(_ game: Game) {
        session.terminate(gameID: game.id)
    }

    /// Man choi cua `game` vua dong (thoat game, game tu dong, hoac "An ung dung").
    private func handleClosed(_ game: Game) {
        guard game.id == current.id else { return }
        if session.isRunning(game.id) {
            // "An ung dung": ve thu vien, game van chay.
            closeAll()
            return
        }
        if let nextID = visibleTabIDs(excluding: game.id).first,
           let next = self.game(for: nextID) {
            switchTo(next)
        } else {
            closeAll()
        }
    }
}

private struct GameTabBar: View {
    @EnvironmentObject private var library: GameLibrary
    @ObservedObject var session: EmulatorSession
    @ObservedObject var macro: InputMacroController

    let current: Game
    let onSelect: (Game) -> Void
    let onAdd: () -> Void
    let onClose: (Game) -> Void
    let onLibrary: () -> Void
    let onBlackScreen: () -> Void
    let onSetup: (GameSetupRequest.Command) -> Void

    private var tabs: [Game] {
        var result: [Game] = []
        for id in session.tabOrder {
            if id == current.id {
                result.append(current)
            } else if let app = session.runningApplications[id],
                      !session.parkedTabIDs.contains(id) {
                result.append(app.game)
            }
        }
        if !result.contains(where: { $0.id == current.id }) {
            result.append(current)
        }
        return result
    }

    var body: some View {
        HStack(spacing: 4) {
            ScrollViewReader { proxy in
                ScrollView(.horizontal, showsIndicators: false) {
                    HStack(spacing: 6) {
                        ForEach(tabs) { game in
                            tabChip(game)
                                .id(game.id)
                        }

                        Button(action: onAdd) {
                            Image(systemName: "plus")
                                .font(.system(size: 15, weight: .bold))
                                .frame(width: 30, height: 28)
                                .background(
                                    RoundedRectangle(cornerRadius: 8, style: .continuous)
                                        .fill(Color.secondary.opacity(0.14))
                                )
                        }
                        .buttonStyle(.plain)
                        .accessibilityLabel("New tab")
                        .id("add")
                    }
                    .padding(.horizontal, 8)
                }
                .onChange(of: current.id) { id in
                    withAnimation(.easeOut(duration: 0.2)) {
                        proxy.scrollTo(id, anchor: .center)
                    }
                }
            }

            speedButton

            macroButton

            Button(action: onBlackScreen) {
                Image(systemName: "moon.zzz")
                    .font(.system(size: 15, weight: .semibold))
                    .frame(width: 32, height: 30)
            }
            .buttonStyle(.plain)
            .accessibilityLabel("Black screen idle mode")

            setupMenu

            Button(action: onLibrary) {
                Image(systemName: "square.grid.2x2")
                    .font(.system(size: 15, weight: .semibold))
                    .frame(width: 32, height: 30)
            }
            .buttonStyle(.plain)
            .padding(.trailing, 6)
            .accessibilityLabel("Library")
        }
        .frame(height: GameProfileDefaults.tabBarHeight)
        .frame(maxWidth: .infinity)
        .background(Color.tabBarBackground.ignoresSafeArea(edges: .top))
        .overlay(alignment: .bottom) {
            Rectangle()
                .fill(Color.secondary.opacity(0.2))
                .frame(height: 0.5)
        }
    }

    @ViewBuilder
    private func tabChip(_ game: Game) -> some View {
        let selected = game.id == current.id
        let state = session.runningApplications[game.id]?.state
        HStack(spacing: 5) {
            GameIconView(iconURL: library.iconURL(for: game))
                .frame(width: 18, height: 18)
            Text(game.title)
                .font(.system(size: 13, weight: selected ? .semibold : .regular))
                .lineLimit(1)
                .frame(maxWidth: 110, alignment: .leading)
            if state == .starting {
                ProgressView()
                    .controlSize(.mini)
            } else if !selected, state != nil {
                Circle()
                    .fill(state == .paused ? Color.orange : Color.green)
                    .frame(width: 6, height: 6)
            }
            if selected {
                Button {
                    onClose(game)
                } label: {
                    Image(systemName: "xmark")
                        .font(.system(size: 10, weight: .bold))
                        .frame(width: 18, height: 18)
                        .contentShape(Rectangle())
                }
                .buttonStyle(.plain)
                .accessibilityLabel("Close tab")
            }
        }
        .padding(.leading, 6)
        .padding(.trailing, selected ? 3 : 8)
        .frame(height: 28)
        .background(
            RoundedRectangle(cornerRadius: 8, style: .continuous)
                .fill(selected ? Color.accentColor.opacity(0.2) : Color.secondary.opacity(0.12))
        )
        .overlay(
            RoundedRectangle(cornerRadius: 8, style: .continuous)
                .stroke(selected ? Color.accentColor.opacity(0.55) : Color.clear, lineWidth: 1)
        )
        .contentShape(Rectangle())
        .onTapGesture {
            onSelect(game)
        }
        .contextMenu {
            Button {
                onClose(game)
            } label: {
                Label("Close tab", systemImage: "xmark")
            }
        }
    }

    private var setupMenu: some View {
        Menu {
            Section("Virtual keyboard") {
                Button {
                    onSetup(.moveKeys)
                } label: {
                    Label("Move keys", systemImage: "arrow.up.and.down.and.arrow.left.and.right")
                }
                Button {
                    onSetup(.resizeKeys)
                } label: {
                    Label("Resize key groups", systemImage: "arrow.up.left.and.arrow.down.right")
                }
                Button {
                    onSetup(.hideKeys)
                } label: {
                    Label("Visible buttons", systemImage: "eye")
                }
                Button {
                    onSetup(.chooseLayout)
                } label: {
                    Label("Choose layout", systemImage: "keyboard")
                }
                Button {
                    onSetup(.toggleKeyboard)
                } label: {
                    Label("Show / hide virtual keyboard", systemImage: "keyboard.chevron.compact.down")
                }
                Button(role: .destructive) {
                    onSetup(.resetKeyboard)
                } label: {
                    Label("Reset keyboard", systemImage: "arrow.counterclockwise")
                }
            }
            Section {
                Button {
                    onSetup(.screenshot)
                } label: {
                    Label("Take screenshot", systemImage: "camera")
                }
                Button {
                    onSetup(.toggleRotationLock)
                } label: {
                    Label("Lock / unlock rotation", systemImage: "lock.rotation")
                }
            }
        } label: {
            Image(systemName: "slider.horizontal.3")
                .font(.system(size: 15, weight: .semibold))
                .frame(width: 30, height: 30)
        }
        .accessibilityLabel("Setup")
    }

    private var speedButton: some View {
        let factor = session.speedFactor
        let fast = factor > 1
        return Menu {
            ForEach(EmulatorSession.speedChoices, id: \.self) { choice in
                Button {
                    session.setSpeed(choice)
                } label: {
                    if choice == factor {
                        Label(speedTitle(choice), systemImage: "checkmark")
                    } else {
                        Text(speedTitle(choice))
                    }
                }
            }
        } label: {
            Text(speedTitle(factor))
                .font(.system(size: 13, weight: .bold))
                .monospacedDigit()
                .foregroundColor(fast ? .white : .primary)
                .padding(.horizontal, 7)
                .frame(height: 26)
                .background(
                    Capsule().fill(fast ? Color.orange : Color.secondary.opacity(0.14))
                )
                .frame(height: 30)
        }
        .accessibilityLabel("Game speed")
    }

    private func speedTitle(_ factor: Double) -> String {
        "x\(Int(factor.rounded()))"
    }

    @ViewBuilder
    private var macroButton: some View {
        switch macro.mode {
        case .idle:
            Menu {
                Button {
                    macro.startRecording()
                } label: {
                    Label("Record actions", systemImage: "record.circle")
                }

                Menu {
                    ForEach(InputMacroController.intervalChoices, id: \.self) { interval in
                        Button(intervalTitle(interval)) {
                            macro.beginAutoClick(interval: interval)
                        }
                    }
                } label: {
                    Label("Auto click", systemImage: "hand.tap")
                }

                if !macro.macros.isEmpty {
                    Section("Recorded actions") {
                        ForEach(macro.macros) { recorded in
                            Menu {
                                ForEach(InputMacroController.repeatChoices, id: \.self) { loops in
                                    Button(repeatTitle(loops)) {
                                        macro.play(recorded, loops: loops)
                                    }
                                }
                                Divider()
                                Button(role: .destructive) {
                                    macro.delete(recorded)
                                } label: {
                                    Label("Delete", systemImage: "trash")
                                }
                            } label: {
                                Label(
                                    "\(recorded.name) · \(durationTitle(recorded.duration))",
                                    systemImage: "play.circle"
                                )
                            }
                        }
                    }
                }
            } label: {
                Image(systemName: "record.circle")
                    .font(.system(size: 16, weight: .semibold))
                    .frame(width: 32, height: 30)
            }
            .accessibilityLabel("Record and auto click")

        case let .recording(_, startedAt):
            Button {
                macro.stopRecording()
            } label: {
                HStack(spacing: 4) {
                    Image(systemName: "stop.circle.fill")
                    TimelineView(.periodic(from: startedAt, by: 1)) { context in
                        Text(durationTitle(context.date.timeIntervalSince(startedAt)))
                            .monospacedDigit()
                    }
                }
                .font(.system(size: 13, weight: .semibold))
                .foregroundColor(.red)
                .padding(.horizontal, 6)
                .frame(height: 28)
            }
            .buttonStyle(.plain)
            .accessibilityLabel("Stop recording")

        case let .playing(_, _, loop, total):
            stopButton(
                icon: "play.fill",
                text: total.map { "\(loop)/\($0)" } ?? "\(loop)/∞"
            )

        case .capturingAutoTarget:
            stopButton(icon: "hand.tap.fill", text: "…")

        case let .autoClicking(_, _, _, count):
            stopButton(icon: "hand.tap.fill", text: "\(count)")
        }
    }

    private func stopButton(icon: String, text: String) -> some View {
        Button {
            macro.stop()
        } label: {
            HStack(spacing: 4) {
                Image(systemName: icon)
                Text(text)
                    .monospacedDigit()
                Image(systemName: "stop.fill")
                    .font(.system(size: 10, weight: .bold))
            }
            .font(.system(size: 13, weight: .semibold))
            .foregroundColor(.white)
            .padding(.horizontal, 8)
            .frame(height: 26)
            .background(Capsule().fill(Color.orange))
        }
        .buttonStyle(.plain)
        .accessibilityLabel("Stop")
    }

    private func intervalTitle(_ interval: Double) -> String {
        let seconds = interval < 1
            ? String(format: "%.1f", interval).replacingOccurrences(of: ".", with: ",")
            : String(Int(interval))
        return L10n.format("Every %@ s", seconds)
    }

    private func repeatTitle(_ loops: Int?) -> String {
        guard let loops else { return L10n.string("Repeat forever") }
        return loops == 1 ? L10n.string("Play once") : L10n.format("Repeat %d times", loops)
    }

    private func durationTitle(_ seconds: Double) -> String {
        let total = max(Int(seconds.rounded(.down)), 0)
        return String(format: "%d:%02d", total / 60, total % 60)
    }
}

/// Goi y / thong bao nho duoi thanh tab (chon diem auto click, ly do dung...).
private struct MacroStatusBanner: View {
    @ObservedObject var macro: InputMacroController
    @State private var hideTask: Task<Void, Never>?

    var body: some View {
        Group {
            if case .capturingAutoTarget = macro.mode {
                banner(L10n.string("Tap the spot (or press the key) to auto click"))
            } else if let message = macro.lastStopMessage {
                banner(message)
            }
        }
        .onChange(of: macro.lastStopMessage) { message in
            if message != nil { scheduleHide() }
        }
        .animation(.easeOut(duration: 0.2), value: macro.mode)
        .allowsHitTesting(false)
    }

    private func banner(_ text: String) -> some View {
        Text(text)
            .font(.footnote.weight(.semibold))
            .foregroundColor(.white)
            .multilineTextAlignment(.center)
            .padding(.horizontal, 12)
            .padding(.vertical, 7)
            .background(Capsule().fill(Color.black.opacity(0.72)))
            .padding(.top, 8)
            .transition(.opacity)
    }

    private func scheduleHide() {
        hideTask?.cancel()
        hideTask = Task { @MainActor in
            try? await Task.sleep(nanoseconds: 2_800_000_000)
            guard !Task.isCancelled else { return }
            macro.lastStopMessage = nil
        }
    }
}

/// Them tab: mo game tu thu vien, mo lai tab dang treo ngam, hoac them file .jar moi.
private struct AddTabSheet: View {
    @EnvironmentObject private var library: GameLibrary
    @EnvironmentObject private var profiles: GameProfileStore
    @EnvironmentObject private var profileTemplates: ProfileTemplateStore
    @ObservedObject var session: EmulatorSession
    @Environment(\.dismiss) private var dismiss

    let currentID: UUID
    let onPick: (Game) -> Void

    @State private var isImporting = false
    @State private var errorMessage: String?
    @ObservedObject private var catalog = GameCatalogStore.shared

    private var jarType: UTType {
        UTType(filenameExtension: "jar") ?? .data
    }

    private var parkedGames: [Game] {
        session.tabOrder.compactMap { id in
            guard session.parkedTabIDs.contains(id) else { return nil }
            return session.runningApplications[id]?.game
        }
    }

    private var openTabIDs: Set<UUID> {
        var ids = Set(session.tabOrder.filter {
            session.runningApplications[$0] != nil && !session.parkedTabIDs.contains($0)
        })
        ids.insert(currentID)
        return ids
    }

    /// Moi game trong thu vien, game vua nhap len dau.
    private var libraryGames: [Game] {
        library.games
            .filter { !session.parkedTabIDs.contains($0.id) }
            .sorted { $0.importedAt > $1.importedAt }
    }

    var body: some View {
        PhoneMENavigationStack {
            List {
                Section {
                    Button {
                        isImporting = true
                    } label: {
                        Label("Add JAR file…", systemImage: "doc.badge.plus")
                    }
                }

                if !catalog.entries.isEmpty {
                    GameCatalogSection(catalog: catalog, onPlay: onPick)
                }

                if !parkedGames.isEmpty {
                    Section {
                        ForEach(parkedGames) { game in
                            row(game, running: true)
                        }
                    } header: {
                        Text("Running in background")
                    }
                }

                Section {
                    ForEach(libraryGames) { game in
                        if openTabIDs.contains(game.id) {
                            duplicateRow(game)
                        } else {
                            row(game, running: session.isRunning(game.id))
                        }
                    }
                } header: {
                    Text("Library")
                } footer: {
                    Text("Every tab is a separate game that keeps running. A copy has its own saved data, so you can log in with another account. Many tabs use more memory; if iOS runs short it may close the app.")
                }
            }
            .navigationTitle("New tab")
#if os(iOS)
            .navigationBarTitleDisplayMode(.inline)
#endif
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button("Cancel") { dismiss() }
                }
            }
            .jarFileImporter(
                isPresented: $isImporting,
                contentTypes: [jarType]
            ) { result in
                do {
                    guard let url = try result.get().first else { return }
                    let game = try library.importJar(from: url)
                    GameProfileDefaults.ensureProfile(
                        for: game,
                        profiles: profiles,
                        templates: profileTemplates
                    )
                    onPick(game)
                } catch {
                    errorMessage = error.localizedDescription
                }
            }
            .alert("Error", isPresented: Binding(
                get: { errorMessage != nil },
                set: { if !$0 { errorMessage = nil } }
            )) {
                Button("OK", role: .cancel) {}
            } message: {
                Text(errorMessage ?? "")
            }
        }
    }

    /// Game dang mo trong tab: tao ban sao (du lieu rieng) roi mo tab moi.
    private func duplicateRow(_ game: Game) -> some View {
        Button {
            do {
                let copy = try library.duplicate(game)
                if profiles.hasProfile(for: game) {
                    // Ban sao dung y cau hinh (ban phim, man hinh) cua game goc.
                    profiles.save(profiles.profile(for: game), for: copy)
                }
                GameProfileDefaults.ensureProfile(
                    for: copy,
                    profiles: profiles,
                    templates: profileTemplates
                )
                onPick(copy)
            } catch {
                errorMessage = error.localizedDescription
            }
        } label: {
            HStack(spacing: 12) {
                GameIconView(iconURL: library.iconURL(for: game))
                    .frame(width: 30, height: 30)
                VStack(alignment: .leading, spacing: 2) {
                    Text(game.title)
                        .font(.headline)
                        .foregroundColor(.primary)
                        .lineLimit(1)
                    Text("Open: tap to open another copy (separate account)")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                        .lineLimit(2)
                }
                Spacer()
                Image(systemName: "plus.square.on.square")
                    .foregroundColor(.accentColor)
            }
        }
    }

    private func row(_ game: Game, running: Bool) -> some View {
        Button {
            onPick(game)
        } label: {
            HStack(spacing: 12) {
                GameIconView(iconURL: library.iconURL(for: game))
                    .frame(width: 30, height: 30)
                VStack(alignment: .leading, spacing: 2) {
                    Text(game.title)
                        .font(.headline)
                        .foregroundColor(.primary)
                        .lineLimit(1)
                    if running {
                        Text("Running")
                            .font(.caption)
                            .foregroundColor(.green)
                    } else if !game.vendor.isEmpty {
                        Text(game.vendor)
                            .font(.caption)
                            .foregroundStyle(.secondary)
                            .lineLimit(1)
                    }
                }
                Spacer()
                Image(systemName: "plus.circle.fill")
                    .foregroundColor(.accentColor)
            }
        }
    }
}

/// Treo man den: man hinh toi han (do sang thap nhat) de tiet kiem pin,
/// game van chay va auto click / phat lai van hoat dong. Cham 2 lan de mo lai.
private struct BlackScreenOverlay: View {
    @ObservedObject var macro: InputMacroController
    let onExit: () -> Void

    @Environment(\.scenePhase) private var scenePhase
    @AppStorage("keepScreenOn") private var keepScreenOn = false
    @State private var savedBrightness: CGFloat?
    @State private var hintOffset = CGSize.zero
    private let mover = Timer.publish(every: 25, on: .main, in: .common).autoconnect()

    var body: some View {
        ZStack {
            Color.black
                .ignoresSafeArea()

            VStack(spacing: 6) {
                Image(systemName: "moon.zzz.fill")
                    .font(.system(size: 22))
                Text("Idling with screen off")
                    .font(.footnote.weight(.semibold))
                Text(statusText)
                    .font(.caption2)
                Text("Double-tap to wake")
                    .font(.caption2)
            }
            .foregroundColor(.white.opacity(0.22))
            .multilineTextAlignment(.center)
            .offset(hintOffset)
        }
        .contentShape(Rectangle())
        .onTapGesture(count: 2) {
            onExit()
        }
#if os(iOS)
        .statusBarHidden(true)
        .onAppear { dimScreen() }
        .onDisappear { restoreScreen() }
        .onChange(of: scenePhase) { phase in
            if phase == .active { dimScreen() } else { restoreBrightnessOnly() }
        }
#endif
        .onReceive(mover) { _ in
            // Doi cho chu de man OLED khong bi luu anh.
            withAnimation(.easeInOut(duration: 1.5)) {
                hintOffset = CGSize(
                    width: CGFloat.random(in: -90...90),
                    height: CGFloat.random(in: -220...220)
                )
            }
        }
    }

    private var statusText: String {
        switch macro.mode {
        case .idle:
            return L10n.string("The game keeps running")
        case .recording:
            return L10n.string("Recording actions")
        case let .playing(_, _, loop, total):
            return L10n.format("Replaying: round %@", total.map { "\(loop)/\($0)" } ?? "\(loop)")
        case .capturingAutoTarget:
            return L10n.string("Auto click: waiting for a tap")
        case let .autoClicking(_, _, _, count):
            return L10n.format("Auto click: %d taps", count)
        }
    }

#if os(iOS)
    private func dimScreen() {
        if savedBrightness == nil {
            savedBrightness = UIScreen.main.brightness
        }
        UIScreen.main.brightness = 0
        UIApplication.shared.isIdleTimerDisabled = true
    }

    private func restoreBrightnessOnly() {
        if let savedBrightness {
            UIScreen.main.brightness = savedBrightness
        }
    }

    private func restoreScreen() {
        restoreBrightnessOnly()
        savedBrightness = nil
        UIApplication.shared.isIdleTimerDisabled = keepScreenOn
    }
#endif
}

private extension Color {
    static var tabBarBackground: Color {
#if os(macOS)
        Color(nsColor: .windowBackgroundColor)
#else
        Color(uiColor: .secondarySystemBackground)
#endif
    }
}

// MARK: - Game co san tren server (tai ve la choi)

/// 1 game trong danh sach tren server.
struct GameCatalogEntry: Codable, Identifiable, Equatable {
    let id: String
    let name: String
    var vendor: String?
    var version: String?
    var description: String?
    /// Link tai file .jar (http hoac https).
    let jar: String
    /// Link anh icon (khong bat buoc).
    var icon: String?
    /// Dung luong de hien thi, vd "21 MB" (khong bat buoc).
    var size: String?
}

private struct GameCatalogDocument: Codable {
    var title: String?
    var games: [GameCatalogEntry]
}

/// Doc danh sach game (file JSON) tu server, tai jar ve de nhap vao thu vien.
@MainActor
final class GameCatalogStore: ObservableObject {
    static let shared = GameCatalogStore()
    static let urlKey = "gameCatalogURL"
    static let defaultURL =
        "https://raw.githubusercontent.com/nookc/army-ios/chay-jar-tu-them/catalog/games.json"
    private static let installedKey = "gameCatalogInstalled"
    private static let versionKey = "gameCatalogInstalledVersion"

    @Published private(set) var entries: [GameCatalogEntry] = []
    @Published private(set) var title: String?
    @Published private(set) var isLoading = false
    @Published private(set) var lastError: String?
    /// Tien do tai (0...1) theo id game dang tai.
    @Published private(set) var progress: [String: Double] = [:]

    private var lastLoaded: Date?
    private var observations: [String: NSKeyValueObservation] = [:]

    enum CatalogError: LocalizedError {
        case badLink
        case http(Int)

        var errorDescription: String? {
            switch self {
            case .badLink: return L10n.string("The game list link is invalid.")
            case let .http(code): return L10n.format("The server answered with error %d.", code)
            }
        }
    }

    private init() {
        if let data = try? Data(contentsOf: Self.cacheURL),
           let document = try? JSONDecoder().decode(GameCatalogDocument.self, from: data) {
            apply(document)
        }
    }

    var catalogLink: String {
        let stored = UserDefaults.standard.string(forKey: Self.urlKey)?
            .trimmingCharacters(in: .whitespacesAndNewlines) ?? ""
        return stored.isEmpty ? Self.defaultURL : stored
    }

    func refreshIfNeeded() async {
        if let lastLoaded, Date().timeIntervalSince(lastLoaded) < 300 { return }
        await refresh()
    }

    func refresh() async {
        guard !isLoading else { return }
        guard let url = URL(string: catalogLink) else {
            lastError = CatalogError.badLink.errorDescription
            return
        }
        isLoading = true
        defer {
            isLoading = false
            lastLoaded = Date()
        }
        do {
            let request = URLRequest(
                url: url,
                cachePolicy: .reloadIgnoringLocalCacheData,
                timeoutInterval: 20
            )
            let (data, response) = try await URLSession.shared.data(for: request)
            if let http = response as? HTTPURLResponse, !(200..<300).contains(http.statusCode) {
                throw CatalogError.http(http.statusCode)
            }
            let document = try JSONDecoder().decode(GameCatalogDocument.self, from: data)
            apply(document)
            try? data.write(to: Self.cacheURL, options: .atomic)
            lastError = nil
        } catch {
            lastError = L10n.format("Could not load the game list: %@", error.localizedDescription)
        }
    }

    private func apply(_ document: GameCatalogDocument) {
        title = document.title
        entries = document.games.filter {
            !$0.id.isEmpty && !$0.name.isEmpty && URL(string: $0.jar) != nil
        }
    }

    // MARK: Game da tai

    func installedGameID(for entry: GameCatalogEntry) -> UUID? {
        let map = UserDefaults.standard.dictionary(forKey: Self.installedKey) as? [String: String]
        return map?[entry.id].flatMap(UUID.init(uuidString:))
    }

    func markInstalled(_ entry: GameCatalogEntry, gameID: UUID) {
        var map = UserDefaults.standard.dictionary(forKey: Self.installedKey) as? [String: String] ?? [:]
        map[entry.id] = gameID.uuidString
        UserDefaults.standard.set(map, forKey: Self.installedKey)
        var versions = UserDefaults.standard.dictionary(forKey: Self.versionKey) as? [String: String] ?? [:]
        versions[entry.id] = entry.version ?? ""
        UserDefaults.standard.set(versions, forKey: Self.versionKey)
    }

    /// Phien ban (theo danh sach tren server) luc nguoi choi tai game ve.
    func installedVersion(for entry: GameCatalogEntry) -> String? {
        let versions = UserDefaults.standard.dictionary(forKey: Self.versionKey) as? [String: String]
        return versions?[entry.id]
    }

    // MARK: Tai jar

    /// Tai file .jar ve thu muc tam, tra ve duong dan file (ten ket thuc .jar).
    func download(_ entry: GameCatalogEntry) async throws -> URL {
        guard let url = URL(string: entry.jar) else { throw CatalogError.badLink }
        progress[entry.id] = 0
        defer {
            progress[entry.id] = nil
            observations[entry.id] = nil
        }

        let folder = FileManager.default.temporaryDirectory
            .appendingPathComponent("catalog-\(UUID().uuidString)", isDirectory: true)
        try FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        let safeName = entry.name
            .components(separatedBy: CharacterSet.alphanumerics.inverted)
            .filter { !$0.isEmpty }
            .joined(separator: "-")
        let destination = folder.appendingPathComponent(
            (safeName.isEmpty ? "game" : safeName) + ".jar"
        )

        return try await withCheckedThrowingContinuation { continuation in
            let task = URLSession.shared.downloadTask(with: url) { temporaryURL, response, error in
                if let error {
                    continuation.resume(throwing: error)
                    return
                }
                if let http = response as? HTTPURLResponse,
                   !(200..<300).contains(http.statusCode) {
                    continuation.resume(throwing: CatalogError.http(http.statusCode))
                    return
                }
                guard let temporaryURL else {
                    continuation.resume(throwing: CatalogError.badLink)
                    return
                }
                do {
                    try FileManager.default.moveItem(at: temporaryURL, to: destination)
                    continuation.resume(returning: destination)
                } catch {
                    continuation.resume(throwing: error)
                }
            }
            let entryID = entry.id
            observations[entryID] = task.progress.observe(\.fractionCompleted) { [weak self] value, _ in
                let fraction = value.fractionCompleted
                Task { @MainActor [weak self] in
                    guard let self, self.progress[entryID] != nil else { return }
                    self.progress[entryID] = fraction
                }
            }
            task.resume()
        }
    }

    private static var cacheURL: URL {
        let base = FileManager.default.urls(for: .cachesDirectory, in: .userDomainMask).first
            ?? FileManager.default.temporaryDirectory
        return base.appendingPathComponent("game-catalog.json")
    }
}

/// Muc "Game co san": bam Tai -> tu tai jar, nhap vao thu vien, vao choi.
private struct GameCatalogSection: View {
    @EnvironmentObject private var library: GameLibrary
    @EnvironmentObject private var profiles: GameProfileStore
    @EnvironmentObject private var profileTemplates: ProfileTemplateStore
    @EnvironmentObject private var session: EmulatorSession
    @ObservedObject var catalog: GameCatalogStore

    let onPlay: (Game) -> Void

    @State private var errorMessage: String?

    var body: some View {
        Section {
            ForEach(catalog.entries) { entry in
                row(entry)
            }
        } header: {
            HStack {
                Text(catalog.title ?? L10n.string("Available games"))
                if catalog.isLoading {
                    ProgressView()
                        .controlSize(.mini)
                }
            }
        } footer: {
            if let error = catalog.lastError {
                Text(error)
            }
        }
        .alert("Error", isPresented: Binding(
            get: { errorMessage != nil },
            set: { if !$0 { errorMessage = nil } }
        )) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(errorMessage ?? "")
        }
    }

    private func installedGame(for entry: GameCatalogEntry) -> Game? {
        guard let id = catalog.installedGameID(for: entry) else { return nil }
        return library.games.first { $0.id == id }
    }

    /// Server tang so "version" cua game -> hien nut Cap nhat.
    private func needsUpdate(_ entry: GameCatalogEntry, _ game: Game) -> Bool {
        guard let version = entry.version?.trimmingCharacters(in: .whitespaces),
              !version.isEmpty else { return false }
        return version != (catalog.installedVersion(for: entry) ?? version)
    }

    private func row(_ entry: GameCatalogEntry) -> some View {
        let installed = installedGame(for: entry)
        return HStack(spacing: 12) {
            catalogIcon(entry, installed: installed)
                .frame(width: 36, height: 36)
                .clipShape(RoundedRectangle(cornerRadius: 8, style: .continuous))

            VStack(alignment: .leading, spacing: 2) {
                Text(entry.name)
                    .font(.headline)
                    .lineLimit(1)
                Text(subtitle(entry))
                    .font(.caption)
                    .foregroundStyle(.secondary)
                    .lineLimit(2)
            }

            Spacer(minLength: 8)

            if let fraction = catalog.progress[entry.id] {
                VStack(spacing: 3) {
                    ProgressView(value: fraction)
                        .frame(width: 64)
                    Text("\(Int(fraction * 100))%")
                        .font(.caption2)
                        .monospacedDigit()
                        .foregroundStyle(.secondary)
                }
            } else if let installed {
                if needsUpdate(entry, installed) {
                    actionButton("Update", prominent: true) {
                        update(entry, game: installed)
                    }
                } else {
                    actionButton("Play", prominent: false) {
                        onPlay(installed)
                    }
                }
            } else {
                actionButton("Download", prominent: true) {
                    install(entry)
                }
            }
        }
        .padding(.vertical, 2)
    }

    private func subtitle(_ entry: GameCatalogEntry) -> String {
        if let description = entry.description, !description.isEmpty {
            return description
        }
        return [entry.vendor, entry.version, entry.size]
            .compactMap { $0 }
            .filter { !$0.isEmpty }
            .joined(separator: " · ")
    }

    @ViewBuilder
    private func catalogIcon(_ entry: GameCatalogEntry, installed: Game?) -> some View {
        if let installed, let local = library.iconURL(for: installed) {
            GameIconView(iconURL: local)
        } else if let link = entry.icon, let url = URL(string: link) {
            AsyncImage(url: url) { image in
                image.resizable().interpolation(.none).scaledToFit()
            } placeholder: {
                Image(systemName: "gamecontroller.fill")
                    .foregroundStyle(.secondary)
            }
        } else {
            Image(systemName: "gamecontroller.fill")
                .font(.system(size: 18))
                .foregroundStyle(.secondary)
        }
    }

    @ViewBuilder
    private func actionButton(
        _ title: LocalizedStringKey,
        prominent: Bool,
        action: @escaping () -> Void
    ) -> some View {
        if prominent {
            Button(title, action: action)
                .buttonStyle(.borderedProminent)
                .controlSize(.small)
        } else {
            Button(title, action: action)
                .buttonStyle(.bordered)
                .controlSize(.small)
        }
    }

    private func install(_ entry: GameCatalogEntry) {
        Task { @MainActor in
            do {
                let file = try await catalog.download(entry)
                defer { try? FileManager.default.removeItem(at: file.deletingLastPathComponent()) }
                let game = try library.importJar(from: file)
                catalog.markInstalled(entry, gameID: game.id)
                GameProfileDefaults.ensureProfile(
                    for: game,
                    profiles: profiles,
                    templates: profileTemplates
                )
                onPlay(game)
            } catch {
                errorMessage = error.localizedDescription
            }
        }
    }

    private func update(_ entry: GameCatalogEntry, game: Game) {
        guard !session.isRunning(game.id) else {
            errorMessage = L10n.format("Exit %@ before updating it.", game.title)
            return
        }
        Task { @MainActor in
            do {
                let file = try await catalog.download(entry)
                defer { try? FileManager.default.removeItem(at: file.deletingLastPathComponent()) }
                try library.reinstall(game, from: file)
                catalog.markInstalled(entry, gameID: game.id)
                if let updated = library.games.first(where: { $0.id == game.id }) {
                    onPlay(updated)
                }
            } catch {
                errorMessage = error.localizedDescription
            }
        }
    }
}
