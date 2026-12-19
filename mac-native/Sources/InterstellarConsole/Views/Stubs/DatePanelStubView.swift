import SwiftUI

/// date-gui.tcl に対応する日時 GUI のフェーズ1骨格シート（フェーズ3で本実装）
struct DatePanelStubView: View {
    let large: Bool
    let onClose: () -> Void

    private let blocks: [(title: String, description: String)] = [
        ("Date Time Info", "スクリーン日時・場所・UTC・太陽の出没・天文薄明・月齢/出入（フェーズ3）"),
        ("Set Date Time", "即送信・SEND・取消・年月日時分秒の +/- 調整（フェーズ3）"),
        ("Planets Rise/Transit/Set", "水〜海の出/南中/没 コンパクト・詳細表示切替（フェーズ3）"),
        ("PC Info", "PC 日付時刻表示および日付/時刻 SET（フェーズ3）"),
        ("Scheduling / Automatic Parameter Adjustment", "薄明/月明/光害制御・朝薄明で太陽系ON（フェーズ3〜4）"),
        ("List of User's Time", "list_start-time.txt 読込・編集・ユーザ時刻プリセット（フェーズ3）")
    ]

    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Text("Interstellar Console :: date-gui（骨格）")
                    .font(ISCTheme.bodyFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                Spacer()
                Button("閉じる") {
                    onClose()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 10))
            }

            Text("date-gui.tcl の全6ブロックを配置した骨格です。実機能はフェーズ3で実装予定です。")
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.textForeground)

            ScrollView {
                VStack(spacing: 6) {
                    ForEach(blocks, id: \.title) { block in
                        ISCLabelFrame(block.title, large: large) {
                            Text(block.description)
                                .font(ISCTheme.smallFont(large: large))
                                .foregroundColor(ISCTheme.textForeground)
                                .frame(maxWidth: .infinity, alignment: .leading)
                        }
                    }
                }
            }
        }
        .padding(12)
        .frame(width: 560, height: 480)
        .background(ISCTheme.background)
        .preferredColorScheme(.dark)
    }
}
