// Guru-600 Screen for iPad (5/12/2026): the window is the FM-1's screen, as large as it fits, in whole pixels when it
// can (sharp); a message, in the iPad's language, while no FM-1 is connected. The iPad stays awake while it shows.
import SwiftUI
import UIKit

@main
struct GuruScreenApp: App {
    @StateObject private var link = MirrorLink()
    @Environment(\.scenePhase) private var phase
    var body: some Scene {
        WindowGroup {
            ScreenView(link: link)
                .onAppear { UIApplication.shared.isIdleTimerDisabled = true }
                .onChange(of: phase) { p in
                    if p == .active { link.rescan() } else { link.ask(false) }
                }
        }
    }
}

private let TX: [String: (String, String, String)] = [
    "en": ("Connect the FM-1 by USB", "Guru-600 1.6.0 or later, a USB-C data cable", "Waiting for the screen…"),
    "fr": ("Branchez le FM-1 en USB", "Guru-600 1.6.0 ou plus récent, un câble USB-C de données", "En attente de l'écran…"),
    "de": ("Schließen Sie den FM-1 per USB an", "Guru-600 1.6.0 oder neuer, ein USB-C-Datenkabel", "Warte auf den Bildschirm…"),
    "es": ("Conecte el FM-1 por USB", "Guru-600 1.6.0 o posterior, un cable de datos USB-C", "Esperando la pantalla…"),
    "it": ("Collegate il FM-1 via USB", "Guru-600 1.6.0 o successivo, un cavo dati USB-C", "In attesa dello schermo…"),
    "zh": ("用 USB 连接 FM-1", "Guru-600 1.6.0 或更新版本，USB-C 数据线", "正在等待屏幕…"),
    "ja": ("FM-1 を USB で接続してください", "Guru-600 1.6.0 以降、USB-C データ用ケーブル", "画面を待っています…"),
]
private let T = TX[String((Locale.preferredLanguages.first ?? "en").prefix(2))] ?? TX["en"]!

struct ScreenView: View {
    @ObservedObject var link: MirrorLink
    var body: some View {
        GeometryReader { g in
            ZStack {
                Color.black.ignoresSafeArea()
                if link.frames > 0, let img = picture(link.version) {
                    let scale = UIScreen.main.scale, side = min(g.size.width, g.size.height) * scale
                    let n = side >= 240 ? floor(side / 240) * 240 / scale : side / scale
                    Image(decorative: img, scale: 1)
                        .resizable().interpolation(.none)
                        .frame(width: n, height: n)
                } else {
                    VStack(spacing: 14) {
                        Image("ScreenIcon").resizable().frame(width: 110, height: 110)
                        Text(link.connected ? T.2 : T.0).font(.title2.weight(.semibold)).foregroundColor(.white)
                        Text(T.1).font(.callout).foregroundColor(.gray)
                    }.multilineTextAlignment(.center).padding()
                }
            }
        }
        .statusBarHidden(true)
        .persistentSystemOverlays(.hidden)
    }

    /// The picture as a CGImage (240 x 240), redrawn when the link's version changes
    private func picture(_ v: Int) -> CGImage? {
        let px = link.rgba()
        guard let prov = CGDataProvider(data: Data(px) as CFData) else { return nil }
        return CGImage(width: 240, height: 240, bitsPerComponent: 8, bitsPerPixel: 32, bytesPerRow: 960,
                       space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.noneSkipLast.rawValue),
                       provider: prov, decode: nil, shouldInterpolate: false, intent: .defaultIntent)
    }
}
