import CoreGraphics
import Foundation
import QuartzCore

/// Loai thao tac gui vao game (phim / cham).
enum J2MEInputKind: Int, Codable, Sendable {
    case key = 0
    case pointer = 1
}

@MainActor
final class EmulatorFrameStore: ObservableObject {
    @Published private(set) var frameSize: CGSize?
    private(set) var frame: PhoneMEFrame?
    private var observers: [UUID: (PhoneMEFrame?) -> Void] = [:]

    @discardableResult
    func observeFrames(
        _ observer: @escaping (PhoneMEFrame?) -> Void
    ) -> UUID {
        let identifier = UUID()
        observers[identifier] = observer
        observer(frame)
        return identifier
    }

    func removeFrameObserver(_ identifier: UUID) {
        observers.removeValue(forKey: identifier)
    }

    fileprivate func update(_ frame: PhoneMEFrame) {
        self.frame = frame
        let nextSize = CGSize(width: frame.width, height: frame.height)
        if frameSize != nextSize {
            frameSize = nextSize
        }
        for observer in observers.values {
            observer(frame)
        }
    }

    fileprivate func reset() {
        frame = nil
        if frameSize != nil {
            frameSize = nil
        }
        for observer in observers.values {
            observer(nil)
        }
    }
}

@MainActor
final class EmulatorFPSStore: ObservableObject {
    @Published private(set) var value: Double = 0

    fileprivate func update(_ value: Double) {
        guard self.value != value else { return }
        self.value = value
    }

    fileprivate func reset() {
        update(0)
    }
}

@MainActor
final class LCDUIImageSlot: ObservableObject {
    @Published private(set) var image: CGImage?

    fileprivate init(image: CGImage? = nil) {
        self.image = image
    }

    fileprivate func update(_ image: CGImage?) {
        if let current = self.image, let image, current === image {
            return
        }
        if self.image == nil, image == nil {
            return
        }
        self.image = image
    }
}

@MainActor
final class LCDUIImageStore: ObservableObject {
    private(set) var images: [Int32: CGImage] = [:]
    private var slots: [Int32: LCDUIImageSlot] = [:]

    subscript(componentID: Int32) -> CGImage? {
        images[componentID]
    }

    func slot(for componentID: Int32) -> LCDUIImageSlot {
        if let slot = slots[componentID] {
            return slot
        }
        let slot = LCDUIImageSlot(image: images[componentID])
        slots[componentID] = slot
        return slot
    }

    fileprivate func merge(_ updates: [Int32: CGImage]) {
        for (componentID, image) in updates {
            if let current = images[componentID], current === image {
                continue
            }
            images[componentID] = image
            slots[componentID]?.update(image)
        }
    }

    fileprivate func replace(with nextImages: [Int32: CGImage]) {
        for componentID in images.keys where nextImages[componentID] == nil {
            slots[componentID]?.update(nil)
        }
        for (componentID, image) in nextImages {
            if let current = images[componentID], current === image {
                continue
            }
            slots[componentID]?.update(image)
        }
        images = nextImages
    }

    fileprivate func reset() {
        images.removeAll(keepingCapacity: true)
        for slot in slots.values {
            slot.update(nil)
        }
        slots.removeAll(keepingCapacity: true)
    }
}

enum EmulatorPresentationMode: Equatable, Sendable {
    case framebuffer
    case nativeLCDUI
}

struct RunningJ2MEApplication: Identifiable, Equatable {
    enum State: Equatable {
        case starting
        case foreground
        case background
        case paused
        case failed
    }

    let game: Game
    var state: State

    var id: UUID { game.id }
}

private struct EmulatorPresentationSnapshot {
    let frame: PhoneMEFrame?
    let presentationMode: EmulatorPresentationMode
    let lcdUI: LCDUIState
    let lcdUIImages: [Int32: CGImage]
}

@MainActor
final class EmulatorSession: ObservableObject {
    @Published private(set) var state: EmulatorState = .idle
    @Published private(set) var presentationMode: EmulatorPresentationMode = .framebuffer
    @Published private(set) var lcdUI: LCDUIState = .empty
    @Published private(set) var currentGame: Game?
    @Published private(set) var runningApplications: [UUID: RunningJ2MEApplication] = [:]
    @Published private(set) var jitStatus = PhoneMECAPI.jitStatus

    let frameStore = EmulatorFrameStore()
    let fpsStore = EmulatorFPSStore()
    let lcdUIImageStore = LCDUIImageStore()
    var frame: PhoneMEFrame? { frameStore.frame }
    var lcdUIImages: [Int32: CGImage] { lcdUIImageStore.images }

    var isPresentingNativeLCDUI: Bool {
        presentationMode == .nativeLCDUI && lcdUI.hasNativeScreen
    }

    /// Thu tu cac tab game (theo luc mo). Tab "an" (parked) van chay ngam.
    @Published private(set) var tabOrder: [UUID] = []
    @Published private(set) var parkedTabIDs: Set<UUID> = []

    typealias InputKind = J2MEInputKind

    /// Nghe moi thao tac nguoi choi gui vao game (de ghi lai / chon diem auto click).
    var inputObserver: ((InputKind, Int32, Int32, Int32) -> Void)?

    /// Goi khi nguoi choi cham xuong man game (dung de dong ban phim iPhone).
    var onUserPointerDown: (() -> Void)?

    /// Toc do game (x1, x2, x5, x10, x20). Ap dung cho moi tab.
    @Published private(set) var speedFactor: Double = 1
    // Tam thoi toi da x5 (loi ho tro toi x50, mo them sau).
    static let speedChoices: [Double] = [1, 2, 3, 5]

    func setSpeed(_ factor: Double) {
        let clamped = min(max(factor, 1), 50)
        phoneme_set_speed_factor(clamped)
        speedFactor = clamped
    }

    private let engine: EmbeddedPhoneMEEngine
    private var presentationSnapshots: [UUID: EmulatorPresentationSnapshot] = [:]

    init(engine: EmbeddedPhoneMEEngine? = nil) {
        let resolvedEngine = engine ?? EmbeddedPhoneMEEngine()
        self.engine = resolvedEngine

        resolvedEngine.onFrame = { [weak self] frame in
            // Framebuffer generations may continue briefly while phoneME is
            // switching Displayables. Only SCREEN_SHOWN is authoritative;
            // otherwise a stale Canvas refresh can cover a native Form/List.
            self?.frameStore.update(frame)
        }
        resolvedEngine.onLCDUIEvents = { [weak self] events in
            guard let self else { return }
            var nextState = self.lcdUI
            var nextImages = self.lcdUIImageStore.images
            var imagesChanged = false
            var nextPresentationMode = self.presentationMode
            for event in events {
                nextState.apply(event)
                if event.arguments.3 == -1004 {
                    imagesChanged = nextImages.removeValue(
                        forKey: event.componentID
                    ) != nil || imagesChanged
                } else if event.kind == 12, event.arguments.3 < 0 {
                    imagesChanged = nextImages.removeValue(
                        forKey: event.arguments.3
                    ) != nil || imagesChanged
                }
                switch event.kind {
                case 1:
                    imagesChanged = !nextImages.isEmpty || imagesChanged
                    nextImages.removeAll(keepingCapacity: true)
                    nextPresentationMode = .framebuffer

                case 4:
                    nextPresentationMode = event.componentType
                        == LCDUIState.ComponentType.canvas.rawValue
                        ? .framebuffer
                        : .nativeLCDUI

                case 5, 6:
                    if !nextState.hasNativeScreen && !nextState.isCanvasVisible {
                        nextPresentationMode = .framebuffer
                    }
                    let filteredImages = nextImages.filter {
                        nextState.items[$0.key] != nil
                    }
                    imagesChanged = filteredImages.count != nextImages.count
                        || imagesChanged
                    nextImages = filteredImages

                case 11:
                    imagesChanged = nextImages.removeValue(
                        forKey: event.componentID
                    ) != nil || imagesChanged
                    let filteredImages = nextImages.filter {
                        !Self.isChoiceImageKey(
                            $0.key,
                            componentID: event.componentID
                        )
                    }
                    imagesChanged = filteredImages.count != nextImages.count
                        || imagesChanged
                    nextImages = filteredImages

                case 13:
                    let filteredImages = nextImages.filter {
                        !Self.isChoiceImageKey(
                            $0.key,
                            componentID: event.componentID
                        )
                    }
                    imagesChanged = filteredImages.count != nextImages.count
                        || imagesChanged
                    nextImages = filteredImages

                default:
                    break
                }
            }

            if nextState.hasNativeScreen {
                nextPresentationMode = .nativeLCDUI
            } else if nextState.isCanvasVisible {
                nextPresentationMode = .framebuffer
            } else if nextPresentationMode == .nativeLCDUI {
                nextPresentationMode = .framebuffer
            }

            if nextState != self.lcdUI {
                self.lcdUI = nextState
            }
            if imagesChanged {
                self.lcdUIImageStore.replace(with: nextImages)
            }
            if nextPresentationMode != self.presentationMode {
                self.presentationMode = nextPresentationMode
            }
        }
        resolvedEngine.onLCDUIImages = { [weak self] images in
            guard let self, !images.isEmpty else { return }
            self.lcdUIImageStore.merge(images)
        }
        resolvedEngine.onStateChange = { [weak self] state in
            guard let self else { return }
            self.state = state
            switch state {
            case .stopped:
                self.resetSessionResources(clearCurrentGame: true)
            case .failed:
                if let currentGame,
                   var application = self.runningApplications[currentGame.id] {
                    application.state = .failed
                    self.runningApplications[currentGame.id] = application
                }
                self.resetSessionResources(clearCurrentGame: false)
            default:
                break
            }
        }
        resolvedEngine.onFPSChange = { [weak self] value in
            self?.fpsStore.update(value)
        }
        resolvedEngine.onApplicationStateChange = { [weak self] gameID, state in
            guard let self else { return }
            switch state {
            case .destroyed:
                self.presentationSnapshots.removeValue(forKey: gameID)
                self.runningApplications.removeValue(forKey: gameID)
                if self.currentGame?.id == gameID {
                    self.resetSessionResources(clearCurrentGame: true)
                }

            case .error:
                self.presentationSnapshots.removeValue(forKey: gameID)
                if var application = self.runningApplications[gameID] {
                    application.state = .failed
                    self.runningApplications[gameID] = application
                }

            case .paused:
                if var application = self.runningApplications[gameID] {
                    application.state = .paused
                    self.runningApplications[gameID] = application
                }

            case .active:
                if var application = self.runningApplications[gameID] {
                    application.state = self.currentGame?.id == gameID
                        ? .foreground
                        : .background
                    self.runningApplications[gameID] = application
                }

            case .none:
                break
            }
        }
        resolvedEngine.onForegroundApplicationChange = { [weak self] gameID in
            guard let self else { return }
            for id in Array(self.runningApplications.keys) {
                guard var application = self.runningApplications[id] else {
                    continue
                }
                if id == gameID {
                    application.state = .foreground
                } else {
                    switch application.state {
                    case .starting, .foreground, .background:
                        application.state = .background
                    case .paused, .failed:
                        break
                    }
                }
                self.runningApplications[id] = application
            }
        }
    }

    func prepareApplications(
        _ games: [Game],
        fileURL: (Game) -> URL
    ) {
        let applications = Dictionary(
            uniqueKeysWithValues: games.map { game in
                (game.id, fileURL(game))
            }
        )
        engine.prepareApplications(applications)
    }

    func exportRMS(
        for game: Game,
        jarURL: URL,
        completion: @escaping (Result<Data, Error>) -> Void
    ) {
        engine.exportRMS(
            gameID: game.id,
            jarURL: jarURL,
            completion: completion
        )
    }

    func importRMS(
        from sourceURL: URL,
        for game: Game,
        jarURL: URL,
        completion: @escaping (Result<Void, Error>) -> Void
    ) {
        engine.importRMS(
            from: sourceURL,
            gameID: game.id,
            jarURL: jarURL,
            completion: completion
        )
    }

    func uninstallApplication(
        _ game: Game,
        jarURL: URL,
        removeData: Bool,
        completion: @escaping (Result<Void, Error>) -> Void
    ) {
        engine.uninstallApplication(
            gameID: game.id,
            jarURL: jarURL,
            removeData: removeData,
            completion: completion
        )
    }

    func launch(
        game: Game,
        jarURL: URL,
        artworkURL: URL?,
        profile: GameProfile
    ) {
        let profile = profile.normalized()
        let resumesExistingApplication: Bool
        if let existingApplication = runningApplications[game.id] {
            switch existingApplication.state {
            case .starting, .foreground, .background, .paused:
                resumesExistingApplication = true
            case .failed:
                resumesExistingApplication = false
            }
        } else {
            resumesExistingApplication = false
        }

        currentGame = game
        if !tabOrder.contains(game.id) {
            tabOrder.append(game.id)
        }
        parkedTabIDs.remove(game.id)
        runningApplications[game.id] = RunningJ2MEApplication(
            game: game,
            state: .starting
        )
        fpsStore.reset()
        if !resumesExistingApplication ||
            !restorePresentationSnapshot(for: game.id) {
            resetVisiblePresentation()
        }

        let storedMainClass = game.mainClass.trimmingCharacters(
            in: .whitespacesAndNewlines
        )
        let mainClass = storedMainClass.isEmpty
            ? (try? JarMetadataReader.read(from: jarURL).mainClass)
            : storedMainClass

        guard let mainClass, !mainClass.isEmpty else {
            state = .failed(
                PhoneMECoreError.mainClassMissing.localizedDescription
            )
            return
        }

        engine.launchApplication(
            gameID: game.id,
            jarURL: jarURL,
            mainClass: mainClass,
            mediaTitle: game.title,
            mediaArtist: game.vendor,
            suiteVersion: game.version,
            mediaArtworkPath: artworkURL?.path,
            screenWidth: profile.screenWidth,
            screenHeight: profile.screenHeight,
            frameRateLimit: profile.frameRateLimit,
            framePacingMode: profile.effectiveFramePacingMode,
            heapSizeMegabytes: profile.effectiveHeapSizeMegabytes,
            autoTranslateToVietnamese: profile.isAutoTranslationEnabled,
            translationProvider: TranslationProvider.selected,
            translationSourceLanguage:
                profile.effectiveAutoTranslationSourceLanguage,
            translationTargetLanguage:
                profile.effectiveAutoTranslationTargetLanguage,
            keyUp: profile.keyCode(for: .up),
            keyDown: profile.keyCode(for: .down),
            keyLeft: profile.keyCode(for: .left),
            keyRight: profile.keyCode(for: .right),
            keyFire: profile.keyCode(for: .fire),
            keySoftLeft: profile.keyCode(for: .softLeft),
            keySoftRight: profile.keyCode(for: .softRight)
        )
    }

    func configureJIT(
        enabled: Bool,
        completion: ((Result<PhoneMECAPI.JITStatus, Error>) -> Void)? = nil
    ) {
        engine.configureJIT(enabled: enabled) { [weak self] result in
            if case let .success(status) = result {
                self?.jitStatus = status
            } else {
                self?.jitStatus = PhoneMECAPI.jitStatus
            }
            completion?(result)
        }
    }

    func refreshJITStatus() {
        engine.refreshJITStatus { [weak self] status in
            self?.jitStatus = status
        }
    }

    func setAutoTranslationConfiguration(
        enabled: Bool,
        sourceLanguage: TranslationSourceLanguage,
        targetLanguage: TranslationTargetLanguage,
        provider: TranslationProvider = .selected,
        for game: Game,
        completion: @escaping (Result<Void, Error>) -> Void
    ) {
        engine.setApplicationTranslation(
            gameID: game.id,
            enabled: enabled,
            provider: provider,
            sourceLanguage: sourceLanguage,
            targetLanguage: targetLanguage,
            completion: completion
        )
    }

    func setFramePacing(
        framesPerSecond: Int,
        mode: GameProfile.FramePacingMode,
        for game: Game,
        completion: @escaping (Result<Void, Error>) -> Void
    ) {
        engine.setApplicationFramePacing(
            gameID: game.id,
            framesPerSecond: framesPerSecond,
            mode: mode,
            completion: completion
        )
    }

    func hideCurrent() {
        guard let currentGame,
              let applicationState = runningApplications[currentGame.id]?.state,
              applicationState != .background else {
            return
        }

        if applicationState == .failed {
            presentationSnapshots.removeValue(forKey: currentGame.id)
            self.currentGame = nil
            state = .idle
            fpsStore.reset()
            return
        }

        // Native LCDUI does not rebuild its entire Form/List hierarchy merely
        // because NAMS assigns the same MIDlet to the foreground again. Retain
        // the last host presentation per application so reopening a hidden
        // native screen never falls back to an empty black framebuffer.
        capturePresentationSnapshot(for: currentGame.id)

        // Detach only the visible Displayable. The MIDlet isolate, network
        // sockets and native audio players stay alive so another J2ME app can
        // become foreground without destroying this one.
        engine.hideCurrentApplication()
        if var application = runningApplications[currentGame.id] {
            application.state = .background
            runningApplications[currentGame.id] = application
        }
        self.currentGame = nil
        state = .idle
        fpsStore.reset()
    }

    func terminateCurrent() {
        guard let currentGame else { return }
        terminate(gameID: currentGame.id)
    }

    func terminate(gameID: UUID) {
        fpsStore.reset()
        engine.terminateApplication(gameID: gameID)
        presentationSnapshots.removeValue(forKey: gameID)
        runningApplications.removeValue(forKey: gameID)
        tabOrder.removeAll { $0 == gameID }
        parkedTabIDs.remove(gameID)
        if currentGame?.id == gameID {
            resetSessionResources(clearCurrentGame: true)
            state = .stopped
        }
    }

    func stop() {
        terminateCurrent()
    }

    func shutdown(
        completion: (@MainActor @Sendable () -> Void)? = nil
    ) {
        engine.stop(completion: completion)
        presentationSnapshots.removeAll(keepingCapacity: false)
        runningApplications.removeAll(keepingCapacity: false)
        tabOrder.removeAll()
        parkedTabIDs.removeAll()
        resetSessionResources(clearCurrentGame: true)
        state = .stopped
    }

    /// An tab: game van chay ngam (giu ket noi), chi khong hien tren thanh tab.
    func parkTab(_ gameID: UUID) {
        guard runningApplications[gameID] != nil else { return }
        parkedTabIDs.insert(gameID)
    }

    func unparkTab(_ gameID: UUID) {
        parkedTabIDs.remove(gameID)
        if !tabOrder.contains(gameID) {
            tabOrder.append(gameID)
        }
    }

    func resetRuntimeForStorageChange() {
        guard runningApplications.isEmpty else { return }
        engine.resetForStorageChange()
        presentationSnapshots.removeAll(keepingCapacity: true)
        resetSessionResources(clearCurrentGame: true)
        state = .idle
    }

    func isRunning(_ gameID: UUID) -> Bool {
        runningApplications[gameID] != nil
    }

    func isRunningInBackground(_ gameID: UUID) -> Bool {
        runningApplications[gameID]?.state == .background
            || runningApplications[gameID]?.state == .paused
    }

    func suspend() {
        engine.enterBackground()
    }

    func resume() {
        engine.enterForeground()
    }

    func flushRecordStores() {
        engine.flushRecordStores()
    }

    private func capturePresentationSnapshot(for gameID: UUID) {
        presentationSnapshots[gameID] = EmulatorPresentationSnapshot(
            frame: frameStore.frame,
            presentationMode: presentationMode,
            lcdUI: lcdUI,
            lcdUIImages: lcdUIImageStore.images
        )
    }

    @discardableResult
    private func restorePresentationSnapshot(for gameID: UUID) -> Bool {
        guard let snapshot = presentationSnapshots[gameID] else {
            return false
        }

        frameStore.reset()
        if let frame = snapshot.frame {
            frameStore.update(frame)
        }
        presentationMode = snapshot.presentationMode
        lcdUI = snapshot.lcdUI
        lcdUIImageStore.replace(with: snapshot.lcdUIImages)
        return true
    }

    private func resetVisiblePresentation() {
        frameStore.reset()
        lcdUIImageStore.reset()
        lcdUI = .empty
        presentationMode = .framebuffer
    }

    private func resetSessionResources(clearCurrentGame: Bool) {
        if let gameID = currentGame?.id {
            presentationSnapshots.removeValue(forKey: gameID)
        }
        resetVisiblePresentation()
        fpsStore.reset()
        if clearCurrentGame {
            currentGame = nil
        }
    }

    func send(_ key: J2MEKey, pressed: Bool) {
        inputObserver?(.key, key.rawValue, pressed ? 1 : 0, 0)
        engine.sendKey(key, pressed: pressed)
    }

    /// Ma phim bat ky (ky tu go tu ban phim iPhone, phim xoa -8...).
    func sendKeyCode(_ code: Int32, pressed: Bool) {
        inputObserver?(.key, code, pressed ? 1 : 0, 0)
        engine.sendKeyCode(code, pressed: pressed)
    }

    func sendPointer(x: Int32, y: Int32, action: Int32) {
        if action == 1 {
            onUserPointerDown?()
        }
        inputObserver?(.pointer, x, y, action)
        engine.sendPointer(x: x, y: y, action: action)
    }

    /// Bat khi auto click / phat lai dang chay: van gui thao tac duoc khi tat man hinh.
    func setBackgroundInputEnabled(_ enabled: Bool) {
        engine.setBackgroundInputEnabled(enabled)
    }

    /// Gui thao tac tu bo phat lai / auto click (khong bi ghi lai).
    func injectKeyCode(_ code: Int32, pressed: Bool) {
        engine.sendKeyCode(code, pressed: pressed)
    }

    func injectPointer(x: Int32, y: Int32, action: Int32) {
        engine.sendPointer(x: x, y: y, action: action)
    }

    func selectLCDUICommand(_ id: Int32) {
        engine.selectLCDUICommand(id)
    }

    func selectLCDUIListItemCommand(
        componentID: Int32,
        index: Int,
        commandID: Int32
    ) {
        updateLCDUIChoiceSelection(
            componentID: componentID,
            index: index,
            selected: true
        )
        engine.selectLCDUIListItemCommand(
            componentID: componentID,
            index: index,
            commandID: commandID
        )
    }

    func focusLCDUIItem(_ componentID: Int32) {
        if lcdUI.focusedItemID != componentID,
           lcdUI.items[componentID] != nil {
            var nextState = lcdUI
            nextState.focusedItemID = componentID
            for id in nextState.items.keys {
                nextState.items[id]?.isFocused = id == componentID
            }
            lcdUI = nextState
        }
        engine.focusLCDUIItem(componentID)
    }

    func activateLCDUIItem(_ componentID: Int32) {
        engine.activateLCDUIItem(componentID)
    }

    func setLCDUIText(
        componentID: Int32,
        text: String,
        caretPosition: Int
    ) {
        engine.setLCDUIText(
            componentID: componentID,
            text: text,
            caretPosition: caretPosition
        )
    }

    private func updateLCDUIChoiceSelection(
        componentID: Int32,
        index: Int,
        selected: Bool
    ) {
        // Reflect selection immediately instead of waiting for the VM event
        // round-trip. The native event remains authoritative and will correct
        // the state if the MIDlet changes it in response.
        if var item = lcdUI.items[componentID],
           let choiceIndex = item.choices.firstIndex(where: {
               $0.index == index
           }) {
            var changed = false
            if item.type != .multipleChoice && selected {
                for candidateIndex in item.choices.indices
                    where item.choices[candidateIndex].isSelected
                        && candidateIndex != choiceIndex {
                    item.choices[candidateIndex].isSelected = false
                    changed = true
                }
            }
            if item.choices[choiceIndex].isSelected != selected {
                item.choices[choiceIndex].isSelected = selected
                changed = true
            }
            if changed {
                var nextState = lcdUI
                nextState.items[componentID] = item
                lcdUI = nextState
            }
        }
    }

    func setLCDUIChoice(
        componentID: Int32,
        index: Int,
        selected: Bool
    ) {
        updateLCDUIChoiceSelection(
            componentID: componentID,
            index: index,
            selected: selected
        )
        engine.setLCDUIChoice(
            componentID: componentID,
            index: index,
            selected: selected
        )
    }

    func setLCDUIGauge(componentID: Int32, value: Int) {
        engine.setLCDUIGauge(componentID: componentID, value: value)
    }

    private static func isChoiceImageKey(
        _ key: Int32,
        componentID: Int32
    ) -> Bool {
        guard key < 0 else { return false }
        return ((-Int64(key)) >> 8) == Int64(componentID)
    }

    func setLCDUIDate(componentID: Int32, date: Date) {
        engine.setLCDUIDate(componentID: componentID, date: date)
    }

    func setLCDUIScrollPosition(_ position: Int) {
        engine.setLCDUIScrollPosition(position)
    }
}

// MARK: - Ghi thao tac / phat lai / auto click

struct MacroInputEvent: Codable, Equatable {
    /// Thoi diem (giay) tinh tu luc bat dau ghi.
    var t: Double
    var kind: J2MEInputKind
    var a: Int32
    var b: Int32
    var c: Int32
}

struct InputMacro: Codable, Identifiable, Equatable {
    var id = UUID()
    var name: String
    var createdAt = Date()
    var duration: Double
    var events: [MacroInputEvent]
}

@MainActor
final class InputMacroController: ObservableObject {
    enum AutoTarget: Equatable {
        case pointer(x: Int32, y: Int32)
        case key(Int32)
    }

    enum Mode: Equatable {
        case idle
        case recording(gameID: UUID, startedAt: Date)
        case playing(gameID: UUID, macroID: UUID, loop: Int, totalLoops: Int?)
        case capturingAutoTarget(gameID: UUID, interval: Double)
        case autoClicking(gameID: UUID, target: AutoTarget, interval: Double, count: Int)
    }

    static let repeatChoices: [Int?] = [1, 5, 10, 50, nil]
    static let intervalChoices: [Double] = [0.1, 0.2, 0.5, 1, 2, 5, 10]
    private static let maxEvents = 30_000

    @Published private(set) var mode: Mode = .idle {
        didSet {
            let automated: Bool
            switch mode {
            case .playing, .autoClicking: automated = true
            default: automated = false
            }
            if automated != backgroundInputActive {
                backgroundInputActive = automated
                session?.setBackgroundInputEnabled(automated)
            }
        }
    }
    private var backgroundInputActive = false
    @Published private(set) var macros: [InputMacro] = []
    @Published var lastStopMessage: String?

    private weak var session: EmulatorSession?
    private var gameID: UUID?
    private var recordedEvents: [MacroInputEvent] = []
    private var recordingStart: CFTimeInterval = 0
    private var runner: Task<Void, Never>?
    private var heldKeys = Set<Int32>()
    private var pointerHeld: (Int32, Int32)?

    var isBusy: Bool { mode != .idle }

    func attach(session: EmulatorSession) {
        self.session = session
        session.inputObserver = { [weak self] kind, a, b, c in
            self?.observe(kind: kind, a: a, b: b, c: c)
        }
    }

    /// Doi sang game khac (doi tab): dung moi viec dang chay cua game cu.
    func bind(gameID: UUID) {
        guard self.gameID != gameID else { return }
        if mode != .idle {
            stop(message: L10n.string("Stopped because the tab changed"))
        }
        self.gameID = gameID
        macros = Self.load(gameID: gameID)
    }

    // MARK: Ghi

    func startRecording() {
        guard let gameID, mode == .idle else { return }
        recordedEvents.removeAll(keepingCapacity: true)
        recordingStart = CACurrentMediaTime()
        mode = .recording(gameID: gameID, startedAt: Date())
    }

    func stopRecording() {
        guard case let .recording(gameID, _) = mode else { return }
        let duration = CACurrentMediaTime() - recordingStart
        mode = .idle
        guard !recordedEvents.isEmpty else {
            lastStopMessage = L10n.string("Nothing was recorded")
            return
        }
        // Nha moi phim / cham con dang giu luc dung ghi, de phat lai khong bi ket phim.
        var held = Set<Int32>()
        var pointer: (Int32, Int32)?
        for event in recordedEvents {
            switch event.kind {
            case .key:
                if event.b != 0 { held.insert(event.a) } else { held.remove(event.a) }
            case .pointer:
                if event.c == 1 || event.c == 3 { pointer = (event.a, event.b) }
                if event.c == 2 { pointer = nil }
            }
        }
        for code in held {
            recordedEvents.append(MacroInputEvent(t: duration, kind: .key, a: code, b: 0, c: 0))
        }
        if let pointer {
            recordedEvents.append(MacroInputEvent(t: duration, kind: .pointer, a: pointer.0, b: pointer.1, c: 2))
        }
        let macro = InputMacro(
            name: L10n.format("Recording %d", macros.count + 1),
            duration: max(duration, recordedEvents.last?.t ?? 0),
            events: recordedEvents
        )
        recordedEvents.removeAll()
        macros.insert(macro, at: 0)
        Self.save(macros, gameID: gameID)
    }

    func delete(_ macro: InputMacro) {
        guard let gameID else { return }
        macros.removeAll { $0.id == macro.id }
        Self.save(macros, gameID: gameID)
    }

    func rename(_ macro: InputMacro, to name: String) {
        guard let gameID, let index = macros.firstIndex(where: { $0.id == macro.id }) else { return }
        let trimmed = name.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty else { return }
        macros[index].name = trimmed
        Self.save(macros, gameID: gameID)
    }

    // MARK: Phat lai

    func play(_ macro: InputMacro, loops: Int?) {
        guard let gameID, mode == .idle, !macro.events.isEmpty else { return }
        mode = .playing(gameID: gameID, macroID: macro.id, loop: 1, totalLoops: loops)
        let events = macro.events
        let duration = max(macro.duration, events.last?.t ?? 0)
        runner = Task { @MainActor [weak self] in
            var loop = 1
            while !Task.isCancelled {
                if let loops, loop > loops { break }
                guard let self else { return }
                self.mode = .playing(gameID: gameID, macroID: macro.id, loop: loop, totalLoops: loops)
                let start = CACurrentMediaTime()
                for event in events {
                    let wait = start + event.t - CACurrentMediaTime()
                    if wait > 0.0005 {
                        try? await Task.sleep(nanoseconds: UInt64(wait * 1_000_000_000))
                    }
                    if Task.isCancelled { return }
                    guard self.canSend(to: gameID) else {
                        self.stop(message: L10n.string("Stopped because the game is no longer open"))
                        return
                    }
                    self.inject(event)
                }
                // Giu dung nhip ca phan cuoi ban ghi roi moi lap lai.
                let tail = start + duration + 0.25 - CACurrentMediaTime()
                if tail > 0 {
                    try? await Task.sleep(nanoseconds: UInt64(tail * 1_000_000_000))
                }
                loop += 1
            }
            guard let self, !Task.isCancelled else { return }
            self.releaseHeld()
            self.mode = .idle
            self.runner = nil
        }
    }

    // MARK: Auto click

    /// Bat dau auto click: lan cham (hoac phim) tiep theo trong game la diem duoc bam lap lai.
    func beginAutoClick(interval: Double) {
        guard let gameID, mode == .idle else { return }
        mode = .capturingAutoTarget(gameID: gameID, interval: interval)
    }

    private func startAutoClick(target: AutoTarget, interval: Double) {
        guard let gameID else { return }
        mode = .autoClicking(gameID: gameID, target: target, interval: interval, count: 0)
        runner = Task { @MainActor [weak self] in
            // Doi nguoi choi nha tay o lan cham chon diem.
            try? await Task.sleep(nanoseconds: 400_000_000)
            var count = 0
            while !Task.isCancelled {
                guard let self else { return }
                guard self.canSend(to: gameID) else {
                    self.stop(message: L10n.string("Stopped because the game is no longer open"))
                    return
                }
                switch target {
                case let .pointer(x, y):
                    self.session?.injectPointer(x: x, y: y, action: 1)
                    try? await Task.sleep(nanoseconds: 45_000_000)
                    if Task.isCancelled { self.session?.injectPointer(x: x, y: y, action: 2); return }
                    self.session?.injectPointer(x: x, y: y, action: 2)
                case let .key(code):
                    self.session?.injectKeyCode(code, pressed: true)
                    try? await Task.sleep(nanoseconds: 45_000_000)
                    self.session?.injectKeyCode(code, pressed: false)
                    if Task.isCancelled { return }
                }
                count += 1
                self.mode = .autoClicking(gameID: gameID, target: target, interval: interval, count: count)
                let rest = max(interval - 0.045, 0.01)
                try? await Task.sleep(nanoseconds: UInt64(rest * 1_000_000_000))
            }
        }
    }

    // MARK: Dung

    func stop(message: String? = nil) {
        runner?.cancel()
        runner = nil
        if case .recording = mode {
            stopRecording()
        }
        releaseHeld()
        mode = .idle
        if let message {
            lastStopMessage = message
        }
    }

    // MARK: Noi bo

    private func canSend(to gameID: UUID) -> Bool {
        guard let session else { return false }
        return session.currentGame?.id == gameID && session.isRunning(gameID)
    }

    private func inject(_ event: MacroInputEvent) {
        guard let session else { return }
        switch event.kind {
        case .key:
            let pressed = event.b != 0
            if pressed { heldKeys.insert(event.a) } else { heldKeys.remove(event.a) }
            session.injectKeyCode(event.a, pressed: pressed)
        case .pointer:
            if event.c == 2 { pointerHeld = nil } else { pointerHeld = (event.a, event.b) }
            session.injectPointer(x: event.a, y: event.b, action: event.c)
        }
    }

    private func releaseHeld() {
        guard let session else { return }
        for code in heldKeys {
            session.injectKeyCode(code, pressed: false)
        }
        heldKeys.removeAll()
        if let held = pointerHeld {
            session.injectPointer(x: held.0, y: held.1, action: 2)
            pointerHeld = nil
        }
    }

    private func observe(kind: J2MEInputKind, a: Int32, b: Int32, c: Int32) {
        switch mode {
        case .recording:
            guard recordedEvents.count < Self.maxEvents else {
                stopRecording()
                lastStopMessage = L10n.string("Recording stopped: it is too long")
                return
            }
            recordedEvents.append(MacroInputEvent(
                t: CACurrentMediaTime() - recordingStart,
                kind: kind, a: a, b: b, c: c
            ))
        case let .capturingAutoTarget(_, interval):
            if kind == .pointer, c == 1 {
                startAutoClick(target: .pointer(x: a, y: b), interval: interval)
            } else if kind == .key, b != 0 {
                startAutoClick(target: .key(a), interval: interval)
            }
        case .autoClicking, .playing:
            // Nguoi choi tu thao tac khi dang chay: van cho qua, khong dung.
            break
        case .idle:
            break
        }
    }

    // MARK: Luu tru (Application Support/macros/<gameID>.json)

    private static func fileURL(gameID: UUID) -> URL? {
        guard let base = FileManager.default.urls(
            for: .applicationSupportDirectory,
            in: .userDomainMask
        ).first else { return nil }
        let folder = base.appendingPathComponent("macros", isDirectory: true)
        try? FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        return folder.appendingPathComponent("\(gameID.uuidString).json")
    }

    private static func load(gameID: UUID) -> [InputMacro] {
        guard let url = fileURL(gameID: gameID),
              let data = try? Data(contentsOf: url),
              let macros = try? JSONDecoder().decode([InputMacro].self, from: data) else {
            return []
        }
        return macros
    }

    private static func save(_ macros: [InputMacro], gameID: UUID) {
        guard let url = fileURL(gameID: gameID) else { return }
        if macros.isEmpty {
            try? FileManager.default.removeItem(at: url)
            return
        }
        if let data = try? JSONEncoder().encode(macros) {
            try? data.write(to: url, options: .atomic)
        }
    }
}
