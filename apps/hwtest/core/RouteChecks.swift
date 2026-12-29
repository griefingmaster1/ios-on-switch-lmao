import Foundation

/// Checks of which engine did the work, from counters only debug drivers answer. A release build strips them, so there
/// the pictures alone judge the test and `route_unchecked=` names what was not asked; anywhere else no answer is a
/// failure.
public enum RouteChecks {
    public static let uncheckedKey = "route_unchecked"

    public static func judged(
        _ checks: [(String, Bool)], answered: Bool, release: Bool, _ metrics: inout Metrics
    ) -> [(String, Bool)] {
        guard release && !answered else { return checks }
        metrics.set(uncheckedKey, checks.count)
        return []
    }
}
