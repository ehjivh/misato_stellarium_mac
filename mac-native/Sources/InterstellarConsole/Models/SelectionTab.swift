import Foundation

/// misato-gui.tcl の Selection タブボタン列（.b_tab0〜.b_tab7）に対応するタブ定義
enum SelectionTab: Int, CaseIterable, Identifiable, Sendable {
    /// 一般（.b_tab0: select_general）
    case general = 0
    /// 星座 春（.b_tab1: select_spring）
    case spring = 1
    /// 星座 夏（.b_tab2: select_summer）
    case summer = 2
    /// 星座 秋（.b_tab3: select_autumn）
    case autumn = 3
    /// 星座 冬（.b_tab4: select_winter）
    case winter = 4
    /// 天体（.b_tab5: select_dso）
    case objects = 5
    /// 情報（.b_tab6: select_objinfo）
    case info = 6
    /// 設定（.b_tab7: select_config）
    case config = 7

    var id: Int { rawValue }

    /// Tcl 版 transl.ja.tcl の表示名
    var title: String {
        switch self {
        case .general: return "一般"
        case .spring: return "星座 春"
        case .summer: return "星座 夏"
        case .autumn: return "星座 秋"
        case .winter: return "星座 冬"
        case .objects: return "天体"
        case .info: return "情報"
        case .config: return "設定"
        }
    }

    /// 情報・設定タブは幅を詰める（Tcl 版の pack -expand 0 に準拠）
    var expandsHorizontally: Bool {
        switch self {
        case .info, .config:
            return false
        default:
            return true
        }
    }
}
