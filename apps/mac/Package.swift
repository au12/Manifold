// swift-tools-version:5.9
import PackageDescription

// The core has no Apple frameworks, so its tests also run on Linux. The app itself needs a Mac.
var targets: [Target] = [
    .target(name: "ManifoldCore"),
    .testTarget(name: "ManifoldCoreTests", dependencies: ["ManifoldCore"]),
]
#if os(macOS)
targets.append(.executableTarget(name: "Manifold", dependencies: ["ManifoldCore"]))
#endif

let package = Package(name: "Manifold", platforms: [.macOS(.v13)], targets: targets)
