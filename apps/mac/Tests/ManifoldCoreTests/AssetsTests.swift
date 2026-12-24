import XCTest
@testable import ManifoldCore

final class AssetsTests: XCTestCase {
    var root: URL!
    override func setUpWithError() throws {
        root = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try FileManager.default.createDirectory(at: root.appendingPathComponent("js"), withIntermediateDirectories: true)
        try Data("x".utf8).write(to: root.appendingPathComponent("index.html"))
        try Data("x".utf8).write(to: root.appendingPathComponent("js/app.js"))
        try Data("secret".utf8).write(to: root.deletingLastPathComponent().appendingPathComponent("outside.txt"))
    }
    func path(_ s: String) -> String? { Assets(root: root).file(for: URL(string: s)!)?.lastPathComponent }

    func testFindsFiles() {
        XCTAssertEqual(path("manifold://app/"), "index.html")
        XCTAssertEqual(path("manifold://app/js/app.js?v=2"), "app.js")
        XCTAssertNil(path("manifold://app/js"))
        XCTAssertNil(path("manifold://app/nope.js"))
    }
    func testStaysInside() {
        XCTAssertNil(path("manifold://app/../outside.txt"))
        XCTAssertNil(path("manifold://app/js/%2e%2e/%2e%2e/outside.txt"))
        XCTAssertNil(path("manifold://other/index.html"))
        XCTAssertNil(path("https://app/index.html"))
    }
    func testKindsAndNames() {
        XCTAssertEqual(Assets.kind("engine.wasm"), "application/wasm")
        XCTAssertEqual(Assets.kind("app.js"), "text/javascript")
        XCTAssertEqual(Assets.safeName("../a/b:c.wav"), "-a-b-c.wav")
        XCTAssertEqual(Assets.safeName("..."), "manifold.wav")
    }
}
