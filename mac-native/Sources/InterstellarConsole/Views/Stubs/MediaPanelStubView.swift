import SwiftUI

/// media-gui.tcl に対応するメディア GUI のフェーズ1骨格シート（フェーズ3で本実装）
struct MediaPanelStubView: View {
    let large: Bool
    let isHostMode: Bool
    let onClose: () -> Void

    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Text("Interstellar Console :: media-gui（骨格）")
                    .font(ISCTheme.bodyFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                Spacer()
                Button("閉じる") {
                    onClose()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 10))
            }

            Text("media-gui.tcl の骨格です。list_sky-image.txt 読込と Sky Image 表示制御はフェーズ3で実装予定です。")
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.textForeground)

            ISCLabelFrame("Sky Image", large: large) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("・画像選択チェックリスト（GET http://localhost:8091/list_sky-image.txt）")
                    Text("・1つだけ表示（Solo）/ 全Off")
                    if isHostMode {
                        Text("・編集（Host モードのみ表示）")
                    }
                }
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.textForeground)
                .frame(maxWidth: .infinity, alignment: .leading)
            }

            ISCLabelFrame("Log", large: large) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("・Sky Image ロード/解除ログ欄")
                    if isHostMode {
                        Text("・フォルダを開く（Host モードのみ表示）")
                    }
                }
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.textForeground)
                .frame(maxWidth: .infinity, alignment: .leading)
            }

            Spacer()
        }
        .padding(12)
        .frame(width: 520, height: 340)
        .background(ISCTheme.background)
        .preferredColorScheme(.dark)
    }
}
