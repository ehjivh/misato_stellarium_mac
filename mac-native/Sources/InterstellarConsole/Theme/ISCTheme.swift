import SwiftUI

/// Hex 値（0xRRGGBB）から Color を生成する補助イニシャライザ
extension Color {
    init(hex: UInt32, opacity: Double = 1.0) {
        let red = Double((hex >> 16) & 0xFF) / 255.0
        let green = Double((hex >> 8) & 0xFF) / 255.0
        let blue = Double(hex & 0xFF) / 255.0
        self.init(.sRGB, red: red, green: green, blue: blue, opacity: opacity)
    }
}

/// Tcl 版（local-config.tcl / misato-gui.tcl）の実測値を踏襲したダークテーマ定義
enum ISCTheme {
    // ベース配色
    static let background = Color(hex: 0x000000)
    static let panelBorder = Color(hex: 0x5A5A5A)
    static let labelForeground = Color(hex: 0xFF5050)
    static let textForeground = Color(hex: 0xFF7030)

    // 通常ボタン（仕様書指定: 背景 #383838・文字 #ff6060）
    static let buttonBackground = Color(hex: 0x383838)
    static let buttonForeground = Color(hex: 0xFF6060)
    static let buttonBorder = Color(hex: 0x707070)

    // 選択中タブ（仕様書指定: 背景 #d08000・黒文字）
    static let selectedTabBackground = Color(hex: 0xD08000)
    static let selectedTabForeground = Color(hex: 0x000000)

    // 特殊ボタン
    static let exitButtonBackground = Color(hex: 0x701010)
    static let exitButtonForeground = Color(hex: 0xFF9090)
    static let reloadButtonBackground = Color(hex: 0x203060)
    static let reloadButtonForeground = Color(hex: 0xFF6060)
    static let dateAdjustButtonBackground = Color(hex: 0x383868)
    static let timeAdjustButtonBackground = Color(hex: 0x304830)
    static let pcInfoForeground = Color(hex: 0x50D040)
    static let disabledEntryBackground = Color(hex: 0x1C1C1C)
    static let disabledEntryForeground = Color(hex: 0xD0C040)

    // ブロック見出し / 反転ラベル
    static let sectionBannerBackground = Color(hex: 0x501010)
    static let sectionBannerForeground = Color(hex: 0xFF7070)
    static let invertedLabelBackground = Color(hex: 0xD05050)
    static let invertedLabelForeground = Color(hex: 0x000000)

    // 入力欄
    static let entryBackground = Color(hex: 0x303030)
    static let entryForeground = Color(hex: 0xFFE000)
    static let entryBorder = Color(hex: 0x606060)

    // チェック・フォーカス
    static let checkboxSelected = Color(hex: 0xE0A000)
    static let focusBorder = Color(hex: 0x9A3030)

    // 接続ステータス表示用
    static let statusOK = Color(hex: 0x60D060)
    static let statusWarn = Color(hex: 0xE0A000)
    static let statusError = Color(hex: 0xFF5050)

    /// Normal / Large GUI モードに応じたフォントサイズを返す
    static func bodyFont(large: Bool) -> Font {
        .system(size: large ? 15 : 12, design: .default)
    }

    static func smallFont(large: Bool) -> Font {
        .system(size: large ? 13 : 10, design: .default)
    }

    static func frameTitleFont(large: Bool) -> Font {
        .system(size: large ? 12 : 10, weight: .semibold, design: .default)
    }

    static func codeFont(large: Bool) -> Font {
        .system(size: large ? 13 : 11, design: .monospaced)
    }
}

/// Tcl/Tk の labelframe 風に枠線上辺へタイトルを重ねて描画するコンテナ
struct ISCLabelFrame<Content: View>: View {
    let title: String
    let large: Bool
    let expandsHeight: Bool
    private let content: Content

    init(
        _ title: String,
        large: Bool = false,
        expandsHeight: Bool = false,
        @ViewBuilder content: () -> Content
    ) {
        self.title = title
        self.large = large
        self.expandsHeight = expandsHeight
        self.content = content()
    }

    var body: some View {
        ZStack(alignment: .topLeading) {
            content
                .padding(.horizontal, 6)
                .padding(.top, 12)
                .padding(.bottom, 6)
                .frame(
                    maxWidth: .infinity,
                    maxHeight: expandsHeight ? .infinity : nil,
                    alignment: .topLeading
                )
                .background(ISCTheme.background)
                .overlay(
                    Rectangle()
                        .stroke(ISCTheme.panelBorder, lineWidth: 1.5)
                        .padding(.top, 6)
                        .allowsHitTesting(false)
                )

            Text(title)
                .font(ISCTheme.frameTitleFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .padding(.horizontal, 4)
                .background(ISCTheme.background)
                .padding(.leading, 8)
                .allowsHitTesting(false)
        }
    }
}

/// Tcl 版通常ボタン / 選択中ボタン / 特殊ボタンを再現するボタンスタイル
struct ISCButtonStyle: ButtonStyle {
    var background: Color = ISCTheme.buttonBackground
    var foreground: Color = ISCTheme.buttonForeground
    var border: Color = ISCTheme.buttonBorder
    var font: Font = ISCTheme.bodyFont(large: false)
    var horizontalPadding: CGFloat = 6
    var verticalPadding: CGFloat = 3
    var expandsWidth: Bool = false

    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .font(font)
            .foregroundColor(configuration.isPressed ? .black : foreground)
            .lineLimit(1)
            .padding(.horizontal, horizontalPadding)
            .padding(.vertical, verticalPadding)
            .frame(maxWidth: expandsWidth ? .infinity : nil)
            .background(configuration.isPressed ? ISCTheme.selectedTabBackground : background)
            .overlay(
                Rectangle()
                    .stroke(border, lineWidth: 1)
            )
            .contentShape(Rectangle())
    }
}

/// Tcl 版の新ブロック見出し（背景 #501010 / 文字 #ff7070）
struct ISCSectionBanner: View {
    let title: String
    let large: Bool

    init(_ title: String, large: Bool = false) {
        self.title = title
        self.large = large
    }

    var body: some View {
        Text(title)
            .font(ISCTheme.smallFont(large: large))
            .foregroundColor(ISCTheme.sectionBannerForeground)
            .frame(maxWidth: .infinity, alignment: .leading)
            .padding(.horizontal, 4)
            .padding(.vertical, 2)
            .background(ISCTheme.sectionBannerBackground)
    }
}

/// Tcl 版の反転ラベル（背景 #d05050・文字 #000000）
struct ISCInvertedLabel: View {
    let title: String
    let large: Bool

    init(_ title: String, large: Bool = false) {
        self.title = title
        self.large = large
    }

    var body: some View {
        Text(title)
            .font(ISCTheme.smallFont(large: large))
            .foregroundColor(ISCTheme.invertedLabelForeground)
            .padding(.horizontal, 4)
            .padding(.vertical, 1)
            .background(ISCTheme.invertedLabelBackground)
    }
}

/// Tcl 版 Entry 風のダーク入力欄スタイル（背景 #303030・文字 #ffe000）
struct ISCEntryModifier: ViewModifier {
    let large: Bool

    func body(content: Content) -> some View {
        content
            .textFieldStyle(.plain)
            .font(ISCTheme.codeFont(large: large))
            .foregroundColor(ISCTheme.entryForeground)
            .padding(.horizontal, 4)
            .padding(.vertical, 2)
            .background(ISCTheme.entryBackground)
            .overlay(
                Rectangle()
                    .stroke(ISCTheme.entryBorder, lineWidth: 1)
            )
    }
}

extension View {
    /// Tcl 版 Entry 風の見た目へ変換する
    func iscEntryStyle(large: Bool = false) -> some View {
        modifier(ISCEntryModifier(large: large))
    }
}

/// Tcl 版 TCheckbutton 風のチェックボックススタイル（選択中 #e0a000）
struct ISCCheckboxToggleStyle: ToggleStyle {
    var large: Bool = false

    func makeBody(configuration: Configuration) -> some View {
        Button {
            configuration.isOn.toggle()
        } label: {
            HStack(spacing: 4) {
                Rectangle()
                    .fill(configuration.isOn ? ISCTheme.checkboxSelected : ISCTheme.buttonBackground)
                    .frame(width: large ? 13 : 10, height: large ? 13 : 10)
                    .overlay(
                        Rectangle()
                            .stroke(ISCTheme.buttonBorder, lineWidth: 1)
                    )
                configuration.label
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
            }
        }
        .buttonStyle(.plain)
    }
}
