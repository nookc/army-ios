import Combine
import Foundation

#if os(iOS)
import AVFoundation
import CoreLocation
import OSLog
import UIKit

private let backgroundExecutionLogger = Logger(
    subsystem: "dev.phoneme.emulator",
    category: "BackgroundExecution"
)

@MainActor
final class BackgroundExecutionController: NSObject, ObservableObject {
    static let preferenceKey = "keepJ2MERunningInBackground"
    static let methodPreferenceKey = "backgroundKeepAliveMethod"

    /// Cach giu app song khi ra man hinh chinh / khoa man hinh.
    /// - silentAudio: phat am thanh im lang lien tuc (khong can cap quyen,
    ///   khong anh huong nhac cua app khac). Mac dinh.
    /// - location: dung dinh vi do chinh xac thap (can quyen "Luon luon").
    enum Method: String, CaseIterable, Identifiable {
        case silentAudio
        case location

        var id: String { rawValue }

        var title: String {
            switch self {
            case .silentAudio: return L10n.string("Silent audio (no permission)")
            case .location: return L10n.string("Location (Always permission)")
            }
        }
    }

    enum ApplicationPhase: String {
        case active
        case inactive
        case background
    }

    enum Status: Equatable {
        case disabled
        case waitingForApplication
        case readyForBackground
        case requestingPermission
        case alwaysPermissionRequired
        case active
        case denied
        case restricted
        case locationServicesDisabled
        case failed(String)

        var description: String {
            switch self {
            case .disabled:
                return L10n.string("Disabled")
            case .waitingForApplication:
                return L10n.string("Starts when a J2ME application is running")
            case .readyForBackground:
                return L10n.string("Ready for background use")
            case .requestingPermission:
                return L10n.string("Allow Location, then choose Always Allow")
            case .alwaysPermissionRequired:
                return L10n.string("Choose Always in Location Services")
            case .active:
                return L10n.string("Background execution is active")
            case .denied:
                return L10n.string("Location access is denied")
            case .restricted:
                return L10n.string("Location access is restricted")
            case .locationServicesDisabled:
                return L10n.string("Location Services are turned off")
            case .failed(let message):
                return message
            }
        }

        var requiresSystemSettings: Bool {
            switch self {
            case .alwaysPermissionRequired, .denied, .restricted,
                 .locationServicesDisabled:
                return true
            default:
                return false
            }
        }
    }

    @Published private(set) var isEnabled: Bool
    @Published private(set) var method: Method
    @Published private(set) var status: Status
    @Published private(set) var isKeepingAlive = false

    private let locationManager: CLLocationManager
    private var silentPlayer: AVAudioPlayer?
    private var audioObservers: [NSObjectProtocol] = []
    private var runningApplicationCount = 0
    private var applicationPhase: ApplicationPhase = .active
    private var isRequestingAuthorization = false
    private var didRequestAlwaysAuthorization = false

    override init() {
        let defaults = UserDefaults.standard
        let storedValue = defaults.object(
            forKey: Self.preferenceKey
        ) as? Bool
        // Mac dinh BAT: game tiep tuc chay khi tat man hinh / ra ngoai.
        let enabled = storedValue ?? true
        isEnabled = enabled
        method = defaults.string(forKey: Self.methodPreferenceKey)
            .flatMap(Method.init(rawValue:)) ?? .silentAudio
        status = enabled ? .waitingForApplication : .disabled
        locationManager = CLLocationManager()
        super.init()

        locationManager.delegate = self
        locationManager.activityType = .other

        // This feature does not consume location coordinates. Three-kilometre
        // accuracy lets Core Location avoid powering high-accuracy GPS while
        // retaining the continuous background execution contract.
        locationManager.desiredAccuracy = kCLLocationAccuracyThreeKilometers
        locationManager.distanceFilter = 3_000

        // Automatic pauses can end the background execution window until the
        // app is launched again. Keep them disabled for connection stability.
        // Battery usage is limited with coarse accuracy, a large distance
        // filter, and by running Location only while entering/backgrounded.
        locationManager.pausesLocationUpdatesAutomatically = false
        locationManager.allowsBackgroundLocationUpdates = false
        locationManager.showsBackgroundLocationIndicator = true
        observeAudioSession()
    }

    func setMethod(_ newMethod: Method) {
        guard method != newMethod else { return }
        method = newMethod
        UserDefaults.standard.set(newMethod.rawValue, forKey: Self.methodPreferenceKey)
        isRequestingAuthorization = false
        stopSilentAudio()
        stopLocationUpdates(status: status)
        reevaluate()
    }

    func setEnabled(_ enabled: Bool) {
        guard isEnabled != enabled else {
            reevaluate()
            return
        }

        isEnabled = enabled
        UserDefaults.standard.set(enabled, forKey: Self.preferenceKey)
        if !enabled {
            isRequestingAuthorization = false
        }
        reevaluate()
    }

    func setRunningApplicationCount(_ count: Int) {
        runningApplicationCount = max(0, count)
        reevaluate()
    }

    func setApplicationPhase(_ phase: ApplicationPhase) {
        let previousPhase = applicationPhase
        applicationPhase = phase

        // Returning to active after a permission sheet means the user has
        // finished that interaction. If authorization is still When In Use,
        // reevaluate() will expose the Settings action instead of remaining in
        // a permanent "requesting" state.
        if phase == .active, previousPhase != .active,
           isRequestingAuthorization {
            isRequestingAuthorization = false
        }

        reevaluate()
    }

    func openSystemSettings() {
        guard let url = URL(string: UIApplication.openSettingsURLString) else {
            return
        }
        UIApplication.shared.open(url)
    }

    private func reevaluate() {
        guard isEnabled else {
            stopSilentAudio()
            stopLocationUpdates(status: .disabled)
            return
        }

        if method == .silentAudio {
            // Tat dinh vi neu truoc do dung cach vi tri.
            if locationManager.allowsBackgroundLocationUpdates {
                locationManager.stopUpdatingLocation()
                locationManager.allowsBackgroundLocationUpdates = false
            }
            guard runningApplicationCount > 0 else {
                stopSilentAudio()
                status = .waitingForApplication
                return
            }
            // Bat ngay khi game dang chay (ca luc app dang mo): iOS chi cho
            // bat dau phat am thanh khi app con o tien canh.
            startSilentAudioIfNeeded()
            return
        }
        stopSilentAudio()

        guard CLLocationManager.locationServicesEnabled() else {
            stopLocationUpdates(status: .locationServicesDisabled)
            return
        }

        switch locationManager.authorizationStatus {
        case .authorizedAlways:
            isRequestingAuthorization = false

            guard runningApplicationCount > 0 else {
                stopLocationUpdates(status: .waitingForApplication)
                return
            }

            // Do not consume Location while the app is visible. Arm the
            // low-accuracy session only when iOS starts minimizing the app;
            // .inactive arrives before .background during Home/lock transitions.
            guard applicationPhase != .active else {
                stopLocationUpdates(status: .readyForBackground)
                return
            }

            startLocationUpdatesIfNeeded()

        case .authorizedWhenInUse:
            stopLocationUpdates(
                status: isRequestingAuthorization
                    ? .requestingPermission
                    : .alwaysPermissionRequired
            )
            requestAlwaysAuthorizationIfPossible()

        case .notDetermined:
            stopLocationUpdates(status: .requestingPermission)
            requestWhenInUseAuthorizationIfPossible()

        case .denied:
            isRequestingAuthorization = false
            stopLocationUpdates(status: .denied)

        case .restricted:
            isRequestingAuthorization = false
            stopLocationUpdates(status: .restricted)

        @unknown default:
            isRequestingAuthorization = false
            stopLocationUpdates(
                status: .failed("Unknown location authorization state")
            )
        }
    }

    private func requestWhenInUseAuthorizationIfPossible() {
        guard
            !isRequestingAuthorization,
            applicationPhase == .active,
            UIApplication.shared.applicationState == .active
        else {
            return
        }

        isRequestingAuthorization = true
        status = .requestingPermission
        locationManager.requestWhenInUseAuthorization()
    }

    private func requestAlwaysAuthorizationIfPossible() {
        guard
            !didRequestAlwaysAuthorization,
            !isRequestingAuthorization,
            applicationPhase == .active,
            UIApplication.shared.applicationState == .active
        else {
            return
        }

        // iOS presents the Always option as an upgrade after When In Use has
        // been granted. Calling requestAlwaysAuthorization() directly from the
        // not-determined state can leave the app with only provisional access.
        didRequestAlwaysAuthorization = true
        isRequestingAuthorization = true
        status = .requestingPermission
        locationManager.requestAlwaysAuthorization()
    }

    // MARK: - Am thanh im lang

    private func startSilentAudioIfNeeded() {
        if let player = silentPlayer, player.isPlaying {
            isKeepingAlive = true
            status = .active
            return
        }
        do {
            let session = AVAudioSession.sharedInstance()
            // Cung category voi am thanh game (PhoneMEMediaBridge): playback +
            // tron voi app khac, nen khong tat nhac Spotify / YouTube.
            try session.setCategory(.playback, mode: .default, options: [.mixWithOthers])
            try session.setActive(true)
            let player = try silentPlayer ?? AVAudioPlayer(data: Self.silentWAVData())
            player.numberOfLoops = -1
            player.volume = 0.01
            player.prepareToPlay()
            guard player.play() else {
                throw NSError(
                    domain: "BackgroundExecution",
                    code: 1,
                    userInfo: [NSLocalizedDescriptionKey: L10n.string("Unable to start silent audio")]
                )
            }
            silentPlayer = player
            isKeepingAlive = true
            status = .active
            backgroundExecutionLogger.info(
                "Silent audio keeper started for \(self.runningApplicationCount) J2ME application(s)"
            )
        } catch {
            silentPlayer = nil
            isKeepingAlive = false
            status = .failed(error.localizedDescription)
            backgroundExecutionLogger.error(
                "Silent audio keeper failed: \(error.localizedDescription, privacy: .public)"
            )
        }
    }

    private func stopSilentAudio() {
        guard let player = silentPlayer else { return }
        player.stop()
        silentPlayer = nil
        if method == .silentAudio || !locationManager.allowsBackgroundLocationUpdates {
            isKeepingAlive = false
        }
        backgroundExecutionLogger.info("Silent audio keeper stopped")
    }

    /// Cuoc goi / bao thuc lam dung am thanh, hoac he thong am thanh khoi dong
    /// lai: bat lai am thanh im lang de game khong bi iOS cho ngu.
    private func observeAudioSession() {
        let center = NotificationCenter.default
        let session = AVAudioSession.sharedInstance()
        audioObservers.append(center.addObserver(
            forName: AVAudioSession.interruptionNotification,
            object: session,
            queue: .main
        ) { [weak self] note in
            let raw = note.userInfo?[AVAudioSessionInterruptionTypeKey] as? UInt
            let type = raw.flatMap(AVAudioSession.InterruptionType.init(rawValue:))
            Task { @MainActor [weak self] in
                guard let self else { return }
                if type == .ended {
                    self.silentPlayer?.stop()
                    self.silentPlayer = nil
                    self.reevaluate()
                }
            }
        })
        audioObservers.append(center.addObserver(
            forName: AVAudioSession.mediaServicesWereResetNotification,
            object: session,
            queue: .main
        ) { [weak self] _ in
            Task { @MainActor [weak self] in
                guard let self else { return }
                self.silentPlayer = nil
                // Doi PhoneMEMediaBridge reset xong roi moi bat lai.
                try? await Task.sleep(nanoseconds: 500_000_000)
                self.reevaluate()
            }
        })
    }

    /// 1 giay WAV 8 kHz mono 16 bit toan so 0 (im lang).
    private static func silentWAVData() -> Data {
        let sampleRate: UInt32 = 8_000
        let dataSize: UInt32 = sampleRate * 2
        var data = Data()
        func append32(_ value: UInt32) { withUnsafeBytes(of: value.littleEndian) { data.append(contentsOf: $0) } }
        func append16(_ value: UInt16) { withUnsafeBytes(of: value.littleEndian) { data.append(contentsOf: $0) } }
        data.append(contentsOf: Array("RIFF".utf8)); append32(36 + dataSize)
        data.append(contentsOf: Array("WAVE".utf8))
        data.append(contentsOf: Array("fmt ".utf8)); append32(16)
        append16(1); append16(1); append32(sampleRate); append32(sampleRate * 2)
        append16(2); append16(16)
        data.append(contentsOf: Array("data".utf8)); append32(dataSize)
        data.append(Data(count: Int(dataSize)))
        return data
    }

    // MARK: - Dinh vi

    private func startLocationUpdatesIfNeeded() {
        isRequestingAuthorization = false
        guard !isKeepingAlive else {
            status = .active
            return
        }

        locationManager.allowsBackgroundLocationUpdates = true
        locationManager.showsBackgroundLocationIndicator = true
        locationManager.startUpdatingLocation()
        isKeepingAlive = true
        status = .active
        backgroundExecutionLogger.info(
            "Background keeper started during \(self.applicationPhase.rawValue, privacy: .public) for \(self.runningApplicationCount) J2ME application(s)"
        )
    }

    private func stopLocationUpdates(status: Status) {
        locationManager.stopUpdatingLocation()
        locationManager.allowsBackgroundLocationUpdates = false
        if isKeepingAlive, silentPlayer == nil {
            isKeepingAlive = false
            backgroundExecutionLogger.info(
                "Background execution keeper stopped"
            )
        }
        self.status = status
    }
}

extension BackgroundExecutionController: @preconcurrency CLLocationManagerDelegate {
    func locationManagerDidChangeAuthorization(
        _ manager: CLLocationManager
    ) {
        isRequestingAuthorization = false
        guard method == .location else { return }
        reevaluate()
    }

    func locationManager(
        _ manager: CLLocationManager,
        didUpdateLocations locations: [CLLocation]
    ) {
        // The emulator does not consume location data. A location event can be
        // the final signal that provisional Always authorization became
        // permanent, and some iOS versions do not send another authorization
        // callback for that transition.
        if method == .location,
           manager.authorizationStatus == .authorizedAlways,
           status != .active {
            reevaluate()
        }
    }

    func locationManager(
        _ manager: CLLocationManager,
        didFailWithError error: Error
    ) {
        let nsError = error as NSError
        if nsError.domain == kCLErrorDomain,
           nsError.code == CLError.locationUnknown.rawValue {
            return
        }

        backgroundExecutionLogger.error(
            "Location keeper failed: \(error.localizedDescription, privacy: .public)"
        )
        guard method == .location else { return }
        stopLocationUpdates(status: .failed(error.localizedDescription))
    }
}

#else

@MainActor
final class BackgroundExecutionController: ObservableObject {
    static let preferenceKey = "keepJ2MERunningInBackground"

    enum ApplicationPhase {
        case active
        case inactive
        case background
    }

    enum Status: Equatable {
        case disabled

        var description: String { L10n.string("Unavailable") }
        var requiresSystemSettings: Bool { false }
    }

    enum Method: String, CaseIterable, Identifiable {
        case silentAudio
        case location
        var id: String { rawValue }
        var title: String { rawValue }
    }

    @Published private(set) var isEnabled = false
    @Published private(set) var method: Method = .silentAudio
    @Published private(set) var status: Status = .disabled
    @Published private(set) var isKeepingAlive = false

    func setMethod(_ method: Method) {}
    func setEnabled(_ enabled: Bool) {}
    func setRunningApplicationCount(_ count: Int) {}
    func setApplicationPhase(_ phase: ApplicationPhase) {}
    func openSystemSettings() {}
}

#endif
