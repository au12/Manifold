// swift-tools-version:5.9
import PackageDescription

// The core has no Apple frameworks, so its tests also run on Linux. The app itself needs a Mac.
var targets: [Target] = [
    .target(name: "FiringOrderCore"),
    .testTarget(name: "FiringOrderCoreTests", dependencies: ["FiringOrderCore"]),
]
#if os(macOS)
targets.append(.executableTarget(name: "FiringOrder", dependencies: ["FiringOrderCore"]))
#endif

let package = Package(name: "FiringOrder", platforms: [.macOS(.v13)], targets: targets)
