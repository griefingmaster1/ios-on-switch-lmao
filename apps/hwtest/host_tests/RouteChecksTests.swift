import HWTestCore
import XCTest

final class RouteChecksTests: XCTestCase {
    func testOnlyAReleaseBuildLeavesAnUnansweredRouteUnchecked() {
        var metrics = Metrics()
        let checks = [("every input written by VIC", false)]
        XCTAssertEqual(RouteChecks.judged(checks, answered: false, release: true, &metrics).count, 0)
        XCTAssertEqual(metrics[RouteChecks.uncheckedKey], .integer(1))
        for (answered, release) in [(true, true), (true, false), (false, false)] {
            XCTAssertEqual(RouteChecks.judged(checks, answered: answered, release: release, &metrics).count, 1)
        }
    }
}
