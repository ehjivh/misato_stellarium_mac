// swift-tools-version: 5.9
// Interstellar Console Mac ネイティブ版（Swift Package Manager 構成）

import PackageDescription

let package = Package(
    name: "InterstellarConsole",
    platforms: [
        // macOS 14（Sonoma）以降・Apple Silicon を対象とする
        .macOS(.v14)
    ],
    products: [
        .executable(
            name: "InterstellarConsole",
            targets: ["InterstellarConsole"]
        )
    ],
    targets: [
        // 外部依存は使用せず、Apple 標準フレームワーク（Foundation / SwiftUI / AppKit / Network）のみを利用する
        .executableTarget(
            name: "InterstellarConsole",
            path: "Sources/InterstellarConsole"
        )
    ]
)
